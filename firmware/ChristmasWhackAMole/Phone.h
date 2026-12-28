#pragma once
#include <Arduino.h>
#include <esp_random.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "Profile.h"
#include "Internet.h"
#include "Panel.h"
#include "Options.h"
#if XMAS_LOCAL_UPDATE
#include "GameUpdate.h"
#endif

// WebServer can wait for a slow client. Only the HTTP task calls it. Queues
// copy by value so no String or pointer into an HTTP request reaches the motor.
class Phone {
    struct Request {
        uint32_t id, time, rev;
        char name[12];
        int value;
        bool network;
        Internet settings;
    };
    struct Result {
        uint32_t id;
        const char* error; // Only points to a static diagnostic string
    };
    struct View {
        const char* phase;
        bool ready, armed, muted, paired, near, won, practice;
        uint8_t level, hits, life, target, keys, theirLife, theirHits;
        uint16_t turn, pulse;
        uint32_t score, best, rev;
        Profile profile;
        bool home, remote;
        char identity;
    };

    Preferences* prefs=nullptr;
    Internet settings{};
    WebServer http{IPAddress(192,168,4,1),80};
    DNSServer dns; // Answers every name, so phones open the page on joining.
    QueueHandle_t requests=nullptr, results=nullptr, views=nullptr, polls=nullptr;
    char ssid[24]{}, password[17]{}, token[33]{};
    uint32_t nextId=0, lastPublish=0, lastPrint=0;
    bool active=false, routes=false;

    // Called from the game loop while disarmed. Enable the radio before
    // drawing random bytes. This network never joins a home LAN.
    bool credentials(Preferences& store) {
        WiFi.persistent(false);
        // Keep the station side up. The link to the other chest uses it.
        if (!WiFi.enableSTA(true)) return false;
        // Persist a random network label rather than broadcasting any part of the chip ID.
        uint32_t suffix=store.getUInt("ap_tag",0);
        if (!suffix) {
            do { suffix=esp_random() & 0xffffffu; } while (!suffix);
            if (store.putUInt("ap_tag",suffix)!=sizeof suffix) return false;
        }
        snprintf(ssid,sizeof ssid,"XmasBox-%06lX",(unsigned long)suffix);
        static const char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        if (!store.getString("wifi_key",password,sizeof password) || strlen(password)!=16) {
            for (int i=0;i<16;++i) password[i]=alphabet[esp_random()%32];
            password[16]=0;
            if (store.putString("wifi_key",password)!=16) return false;
        }
        for (int i=0;i<32;++i) token[i]=alphabet[esp_random()%32];
        return WiFi.enableAP(true) && WiFi.softAP(ssid,password,1,0,1);
    }
    bool headers() {
        http.sendHeader("Cache-Control","no-store");
        http.sendHeader("X-Frame-Options","DENY");
        http.sendHeader("X-Content-Type-Options","nosniff");
        const String host=http.hostHeader();
        if (host=="192.168.4.1" || host=="192.168.4.1:80") return true;
        http.send(400,"text/plain","Use http://192.168.4.1/");
        return false;
    }
    // A phone checking for internet lands here and offers to open the page.
    void redirect() {
        http.sendHeader("Cache-Control","no-store");
        http.sendHeader("Location","http://192.168.4.1/");
        http.send(302,"text/plain","Open http://192.168.4.1/");
    }
    bool ours() { const String h=http.hostHeader(); return h=="192.168.4.1" || h=="192.168.4.1:80"; }
    static const char* flag(bool b) { return b ? "true" : "false"; }
    void state() {
        if (!headers()) return;
        View s{};
        if (!xQueuePeek(views,&s,0)) { http.send(503,"text/plain","Starting"); return; }
        uint32_t now=millis();
        xQueueOverwrite(polls,&now);
        char json[1100];
        const auto* p=s.profile.stops;
        const int n=snprintf(json,sizeof json,
            "{\"relayAvailable\":%s,\"home\":%s,\"remote\":%s,\"identity\":\"%c\",\"phase\":\"%s\",\"ready\":%s,\"armed\":%s,\"muted\":%s,"
            "\"paired\":%s,\"near\":%s,\"won\":%s,\"practice\":%s,\"theirLife\":%d,\"theirHits\":%d,"
            "\"level\":%d,\"hits\":%d,\"turn\":%d,\"life\":%d,\"target\":%d,"
            "\"keys\":%d,\"pulse\":%d,\"score\":%lu,\"best\":%lu,\"rev\":%lu,"
            "\"speed\":%d,\"settle\":%d,\"token\":\"%s\","
            "\"stops\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]}",
            flag(relayConfigured),flag(s.home),flag(s.remote),s.identity?s.identity:'-',s.phase,flag(s.ready),flag(s.armed),flag(s.muted),
            flag(s.paired),flag(s.near),flag(s.won),flag(s.practice),s.theirLife,s.theirHits,s.level,s.hits,
            s.turn,s.life,s.target,s.keys,s.pulse,(unsigned long)s.score,
            (unsigned long)s.best,(unsigned long)s.rev,s.profile.speed,s.profile.settle,
            token,p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9]);
        if (n<=0 || n>=int(sizeof json)) { http.send(500,"text/plain","State error"); return; }
        http.send(200,"application/json",json);
    }
    template<size_t N> bool field(const char* name,char (&out)[N]) {
        const String v=http.arg(name);
        if (v.length()>=N || v.length()!=strlen(v.c_str())) return false;
        v.toCharArray(out,N);
        return true;
    }
    void command(bool network=false) {
        if (!headers()) return;
        if (http.arg("token")!=token) { http.send(403,"text/plain","Reload the page."); return; }
        const String cmd=http.arg("cmd"), val=http.arg("v"), rev=http.arg("rev");
        Request r{};
        r.id=++nextId; r.time=millis();
        r.rev=uint32_t(strtoul(rev.c_str(),nullptr,10));
        r.value=int(val.toInt());
        r.network=network;
        if (network && (!field("ssid",r.settings.ssid) ||
            !field("password",r.settings.password) || !field("key",r.settings.key))) {
            http.send(400,"text/plain","Check the length of the network name, password and code.");
            return;
        }
        if (!cmd.length() || cmd.length()>=sizeof r.name || cmd.length()!=strlen(cmd.c_str()) ||
            val.length()>4 || String(r.value)!=val || String(r.rev)!=rev) {
            http.send(400,"text/plain","Invalid command."); return;
        }
        cmd.toCharArray(r.name,sizeof r.name);
        if (!xQueueSend(requests,&r,0)) { http.send(409,"text/plain","Busy. Check the box."); return; }
        Result result{};
        while (millis()-r.time<900) {
            if (xQueueReceive(results,&result,pdMS_TO_TICKS(30)) && result.id==r.id) {
                http.send(result.error?409:200,"text/plain",result.error?result.error:"ok");
                return;
            }
        }
        http.send(503,"text/plain","No confirmation. Check position before the next step.");
    }
    template<class Controller> const char* configure(Controller& box,const Request& r) {
        if (strcmp(box.phase(),"locked") || box.pulse || box.keys || r.rev!=box.revision)
            return "Lock the box and finish pairing before changing Wi-Fi.";
        Internet next=settings;
        if (const char* why=next.change(r.name,r.settings)) return why;
        if (prefs->putBytes("internet",&next,sizeof next)!=sizeof next)
            return "Settings not saved. Check storage.";
        settings=next;
        ++box.revision;
        return nullptr;
    }
    static void serve(void* context) {
        Phone& self=*static_cast<Phone*>(context);
        self.dns.start(53,"*",WiFi.softAPIP());
        self.http.begin();
        for (;;) { self.dns.processNextRequest(); self.http.handleClient(); delay(2); }
    }
    void printAccess() {
        Serial.printf("Box Wi-Fi: %s    Password: %s    http://192.168.4.1/\n",ssid,password);
        lastPrint=millis();
    }
public:
#if XMAS_LOCAL_UPDATE
    void runUpdater(Preferences& store) {
        if (credentials(store) && WiFi.mode(WIFI_AP)) {
            GameUpdate updater;
            updater.serve(http,token);
        }
        ESP.restart();
        for (;;) delay(100);
    }
#endif
    bool open(Preferences& store,const Internet& saved) {
        if (active) { printAccess(); return true; }
        prefs=&store;
        settings=saved;
        if (!requests) requests=xQueueCreate(1,sizeof(Request));
        if (!results) results=xQueueCreate(1,sizeof(Result));
        if (!views) views=xQueueCreate(1,sizeof(View));
        if (!polls) polls=xQueueCreate(1,sizeof(uint32_t));
        if (!requests || !results || !views || !polls) return false;
        if (!routes) {
            http.on("/",HTTP_GET,[this](){
                if (!ours()) { redirect(); return; }
                if (headers()) http.send_P(200,"text/html; charset=utf-8",PANEL);
            });
            http.on("/state",HTTP_GET,[this](){state();});
            http.on("/cmd",HTTP_POST,[this](){command();});
            if (relayConfigured) http.on("/network",HTTP_POST,[this](){command(true);});
            http.onNotFound([this](){redirect();});
            routes=true;
        }
        if (!credentials(store) || xTaskCreate(serve,"xmas-phone",8192,this,1,nullptr)!=pdPASS) {
            WiFi.enableAP(false);
            return false;
        }
        active=true;
        printAccess();
        return true;
    }
    // Called by the game loop. Only it can approve moves or save a profile.
    template<class Controller> void service(Controller& box, uint32_t now) {
        if (!active) return;
        uint32_t seen;
        if (xQueueReceive(polls,&seen,0)) box.seen(now);
        Request r{};
        const bool received=xQueueReceive(requests,&r,0);
        Result result{};
        if (received) {
            // A request can arrive between the loop's clock sample and poll.
            now=millis();
            result.id=r.id;
            result.error=now-r.time>250 ? "Expired. Check the box." :
                r.network ? configure(box,r) : box.command(now,r.rev,r.name,r.value);
        }
        if (received || now-lastPublish>=25) {
            const auto& g=box.game;
            const auto& other=box.link.theirs;
            View view{box.phase(),box.calibrated(),box.armed(),box.muted,
                      box.link.linked,box.link.near(now),g.won,box.practiceReady(),
                      g.level,g.hits,g.life,g.target,box.keys,other.life,other.hits,
                      g.turn,box.pulse,g.score,box.bestScore(),box.revision,box.profile(),
                      bool(settings.ssid[0]),bool(settings.enabled),settings.key[0]};
            xQueueOverwrite(views,&view);
            lastPublish=now;
        }
        if (received) xQueueOverwrite(results,&result);
        if (!box.pulse && now-lastPrint>=6000 && Serial) printAccess();
    }
};
