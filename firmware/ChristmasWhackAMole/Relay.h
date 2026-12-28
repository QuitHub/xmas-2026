#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <mqtt_client.h>
#include <esp_crt_bundle.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <atomic>
#include <time.h>
#include "Internet.h"
#include "Options.h"

// A one-element mailbox in each direction. Reconnection, DNS, TLS and
// potentially blocking publishes never run in the button / servo loop.
class Relay {
    struct Snapshot { Packet packet; uint32_t at; };
    QueueHandle_t incoming=nullptr, outgoing=nullptr;
    Internet config{};
    esp_mqtt_client_handle_t client=nullptr;
    std::atomic<bool> subscribed{false};
    const char* mine=nullptr;
    const char* other=nullptr;

    static void event(void* context,esp_event_base_t,int32_t id,void* data) {
        Relay& self=*static_cast<Relay*>(context);
        const auto e=static_cast<esp_mqtt_event_handle_t>(data);
        if (id==MQTT_EVENT_CONNECTED) {
            esp_mqtt_client_subscribe(e->client,self.other,0);
        } else if (id==MQTT_EVENT_SUBSCRIBED) {
            // An MQTT 3.1.1 SUBACK contains one granted QoS or rejection (0x80).
            if (e->data_len && e->data && uint8_t(e->data[0])==0x80) return;
            self.subscribed=true;
            Serial.println("Internet match relay connected.");
        } else if (id==MQTT_EVENT_DISCONNECTED) {
            self.subscribed=false;
            xQueueReset(self.incoming);
            Serial.println("Relay disconnected. Retrying.");
        } else if (id==MQTT_EVENT_DATA && self.subscribed && !e->retain &&
                   e->current_data_offset==0 && e->total_data_len==e->data_len &&
                   e->topic && e->topic_len==int(strlen(self.other)) &&
                   !memcmp(e->topic,self.other,e->topic_len)) {
            Snapshot s{};
            if (Wire::decode(reinterpret_cast<const uint8_t*>(e->data),e->data_len,
                             uint32_t(time(nullptr)),s.packet)) {
                s.at=millis();
                xQueueOverwrite(self.incoming,&s);
            }
        }
    }
    bool connectBroker() {
        const bool a=config.key[0]=='A';
        mine=a?"xmas-demo/v1/a":"xmas-demo/v1/b";
        other=a?"xmas-demo/v1/b":"xmas-demo/v1/a";
        esp_mqtt_client_config_t c{};
        c.broker.address.uri=XMAS_RELAY_URI;
        c.broker.verification.crt_bundle_attach=esp_crt_bundle_attach;
        c.credentials.client_id=c.credentials.username=a?"player-a":"player-b";
        c.credentials.authentication.password=config.key+2;
        c.session.protocol_ver=MQTT_PROTOCOL_V_3_1_1;
        c.session.keepalive=25;
        c.network.timeout_ms=5000;
        c.network.reconnect_timeout_ms=5000;
        c.task.priority=2;
        c.task.stack_size=8192;
        client=esp_mqtt_client_init(&c);
        if (!client) return false;
        if (esp_mqtt_client_register_event(client,MQTT_EVENT_ANY,event,this)==ESP_OK &&
            esp_mqtt_client_start(client)==ESP_OK) return true;
        esp_mqtt_client_destroy(client);
        client=nullptr;
        return false;
    }
    void run() {
        WiFi.persistent(false);
        WiFi.setAutoReconnect(true);
        WiFi.begin(config.ssid,config.password);
        uint32_t retry=millis();
        bool clockStarted=false;
        for (;;) {
            if (WiFi.status()!=WL_CONNECTED) {
                if (millis()-retry>=30000) { WiFi.reconnect(); retry=millis(); }
            } else if (!clockStarted) {
                configTime(0,0,"time.cloudflare.com","pool.ntp.org");
                clockStarted=true;
                Serial.println("Home Wi-Fi connected. Waiting for time and relay.");
            } else if (!client && time(nullptr)>1704067200 && !connectBroker()) {
                Serial.println("Relay unavailable. Retrying.");
                delay(5000);
            }
            Snapshot s{};
            if (xQueueReceive(outgoing,&s,pdMS_TO_TICKS(200)) && subscribed &&
                millis()-s.at<500) {
                uint8_t bytes[Wire::size];
                Wire::encode(bytes,s.packet,uint32_t(time(nullptr)));
                // QoS 0, clean session, no retained messages or queued requests.
                esp_mqtt_client_publish(client,mine,reinterpret_cast<const char*>(bytes),
                                        sizeof bytes,0,0);
            }
        }
    }
public:
    bool start(const Internet& saved) {
        if (!relayConfigured || !saved.valid() || !saved.enabled) return false;
        config=saved;
        incoming=xQueueCreate(1,sizeof(Snapshot));
        outgoing=xQueueCreate(1,sizeof(Snapshot));
        return incoming && outgoing && xTaskCreate([](void* p){static_cast<Relay*>(p)->run();},
                  "duel-wifi",6144,this,1,nullptr)==pdPASS;
    }
    void send(const Packet& packet) {
        const Snapshot s{packet,millis()};
        if (outgoing && subscribed) xQueueOverwrite(outgoing,&s);
    }
    bool receive(Packet& packet) {
        Snapshot s{};
        if (!incoming || !xQueueReceive(incoming,&s,0) || millis()-s.at>=500) return false;
        packet=s.packet;
        return true;
    }
};
