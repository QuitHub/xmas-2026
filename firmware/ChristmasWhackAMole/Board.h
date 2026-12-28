#pragma once
#include "Game.h"
#include "Phone.h"
#include "Radio.h"
#include "Relay.h"
#include "Sound.h"

static_assert(A0==18 && A1==17 && A2==9 && A3==8 &&
              SDA==7 && SCL==6 && MOSI==35 && SCK==36,
              "Select the Adafruit QT Py ESP32-S2.");
constexpr uint8_t pins[] = {A0,A1,SDA,A2,A3,SCL};

// Enter setup with a software restart so the phone server can never be
// listening on a household LAN. The request lasts for just one boot.
static RTC_NOINIT_ATTR volatile uint32_t setupRequest;
class Board {
    Preferences nvs;
    bool connected=false;
    Sound audio;
    Radio radio;
    Relay relay;
    Internet config{};
    bool online=false;
    static constexpr uint32_t setupMagic=0x4455454c;
public:
    Phone phone;

    bool begin(Profile& profile) {
        for (const auto pin : pins) pinMode(pin,INPUT_PULLUP);
        detach();
        if (!audio.begin() || !nvs.begin("xmas-box-v1",false)) return false;
        if (nvs.getBytesLength("profile")==sizeof(Profile)) {
            Profile read{};
            if (nvs.getBytes("profile",&read,sizeof read)==sizeof read && !read.problem())
                profile=read;
        }
        return true;
    }
    void startNetwork(Link<Board>& link) {
        const bool setupBoot=esp_reset_reason()==ESP_RST_SW && setupRequest==setupMagic;
        setupRequest=0;
#if XMAS_LOCAL_UPDATE
        // Only a physical hold on startup can enter the isolated updater.
        if (buttons()==4) {
            const uint32_t since=millis();
            while (buttons()==4 && millis()-since<2000) delay(10);
            if (millis()-since>=2000 && buttons()==4) {
                detach();
                audio.play('S',0);
                for (unsigned i=0;i<150;++i) { audio.tick(millis()); delay(2); }
                phone.runUpdater(nvs);
            }
        }
#endif
        if (relayConfigured && nvs.getBytesLength("internet")==sizeof config) {
            if (nvs.getBytes("internet",&config,sizeof config)!=sizeof config || !config.valid())
                config=Internet{};
        }
        online=relayConfigured && config.enabled && !setupBoot;
        if (online) {
            if (relay.start(config)) link.useRelay();
            else Serial.println("Internet setup failed. Solo play is available.");
        } else {
            uint8_t partner[6];
            if (loadPartner(partner) && openLink()) link.load(partner);
            if (setupBoot) openPhone();
        }
    }
    bool store(const Profile& profile) {
        if (profile.problem() || nvs.putBytes("profile",&profile,sizeof profile)!=sizeof profile)
            return false;
        Profile read{};
        return nvs.getBytes("profile",&read,sizeof read)==sizeof read &&
               !memcmp(&read,&profile,sizeof read);
    }
    void loadBest(uint32_t (&best)[Game::levels]) {
        // The original levels and starter scores have separate records.
        readScores("best",best+Game::gentle,Game::levels-Game::gentle);
        readScores("starters",best,Game::gentle);
    }
    bool storeBest(const uint32_t (&best)[Game::levels]) {
        constexpr size_t oldBytes=(Game::levels-Game::gentle)*sizeof(uint32_t);
        constexpr size_t newBytes=Game::gentle*sizeof(uint32_t);
        return nvs.putBytes("best",best+Game::gentle,oldBytes)==oldBytes &&
               nvs.putBytes("starters",best,newBytes)==newBytes;
    }
private:
    void readScores(const char* key,uint32_t* out,size_t n) {
        const size_t bytes=n*sizeof(uint32_t);
        uint32_t read[Game::levels]{};
        if (nvs.getBytesLength(key)==bytes && nvs.getBytes(key,read,bytes)==bytes)
            memcpy(out,read,bytes);
    }
public:
    bool loadPartner(uint8_t mac[6]) {
        return nvs.getBytesLength("partner")==6 && nvs.getBytes("partner",mac,6)==6;
    }
    bool storePartner(const uint8_t mac[6]) { return nvs.putBytes("partner",mac,6)==6; }
    bool openLink() { return !online && radio.open(); }
    void address(uint8_t mac[6]) { radio.address(mac); }
    void send(const uint8_t mac[6], const Packet& p) { if (online) relay.send(p); else radio.send(mac,p); }
    bool receive(uint8_t mac[6], Packet& p) {
        if (!online) return radio.receive(mac,p);
        memset(mac,0,6);
        return relay.receive(p);
    }
    bool openPhone() {
        if (online) {
            setupRequest=setupMagic;
            ESP.restart();
            return false;
        }
        return phone.open(nvs,config);
    }
    uint32_t randomSeedValue() { return esp_random() ^ micros(); }
    void sound(char code, uint8_t value) { audio.play(code,value); }
    void tick(uint32_t now) { audio.tick(now); }

    uint8_t buttons() {
        uint8_t mask=0;
        for (uint8_t i=0;i<6;++i) if (digitalRead(pins[i])==LOW) mask |= 1u<<i;
        return mask;
    }
    bool drive(uint16_t us) {
        if (us<Profile::minPulse || us>Profile::maxPulse) return false;
        if (!connected) connected=ledcAttachChannel(MOSI,50,14,0);
        // 50 Hz at 14 bits, rounded to the closest count.
        return connected && ledcWrite(MOSI,(uint32_t(us)*16384u+10000u)/20000u);
    }
    void detach() {
        if (connected) ledcDetach(MOSI);
        connected=false;
        pinMode(MOSI,OUTPUT);
        digitalWrite(MOSI,LOW);
    }
};
