#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_mac.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "Link.h"

// ESP-NOW sends short messages straight between the two boards on channel 1,
// the same channel as the phone hotspot. No router or internet is involved.
// The Wi-Fi task only copies into a queue. The game loop reads it.
class Radio {
    struct Frame { uint8_t from[6]; Packet packet; };
    static inline QueueHandle_t inbox=nullptr;
    bool active=false;

    static void received(const esp_now_recv_info_t* info, const uint8_t* data, int size) {
        if (size!=int(sizeof(Packet))) return;
        Frame frame;
        memcpy(frame.from,info->src_addr,6);
        memcpy(&frame.packet,data,sizeof(Packet));
        xQueueSend(inbox,&frame,0);
    }
public:
    bool open() {
        if (active) return true;
        if (!inbox) inbox=xQueueCreate(8,sizeof(Frame));
        WiFi.persistent(false);
        if (!inbox || !WiFi.enableSTA(true)) return false;
        WiFi.setSleep(false);
        // The chests sit side by side. Low power keeps supply peaks down.
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
        if (!(WiFi.getMode() & WIFI_AP) &&
            esp_wifi_set_channel(1,WIFI_SECOND_CHAN_NONE)!=ESP_OK) return false;
        if (esp_now_init()!=ESP_OK) return false;
        if (esp_now_register_recv_cb(received)!=ESP_OK) { esp_now_deinit(); return false; }
        return active=true;
    }
    void address(uint8_t mac[6]) { esp_read_mac(mac,ESP_MAC_WIFI_STA); }
    void send(const uint8_t mac[6], const Packet& packet) {
        if (!active) return;
        if (!esp_now_is_peer_exist(mac)) {
            esp_now_peer_info_t peer{};
            memcpy(peer.peer_addr,mac,6);
            peer.ifidx=WIFI_IF_STA;
            if (esp_now_add_peer(&peer)!=ESP_OK) return;
        }
        esp_now_send(mac,reinterpret_cast<const uint8_t*>(&packet),sizeof packet);
    }
    bool receive(uint8_t from[6], Packet& packet) {
        Frame frame;
        if (!active || !xQueueReceive(inbox,&frame,0)) return false;
        memcpy(from,frame.from,6);
        packet=frame.packet;
        return true;
    }
};
