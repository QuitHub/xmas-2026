#pragma once
#include <stdint.h>
#include <string.h>
#include "Link.h"

// One atomic NVS record. Optional relay configuration.
// Nothing from this struct is sent to the status page apart from flags and A/B.
struct Internet {
    char key[29]{}; // A- or B- followed by 26 base32 characters
    char ssid[33]{}, password[64]{};
    uint8_t enabled=0;

    static bool validKey(const char* code) {
        if (strlen(code)!=28 || (code[0]!='A' && code[0]!='B') || code[1]!='-') return false;
        return strspn(code+2,"ABCDEFGHIJKLMNOPQRSTUVWXYZ234567")==26;
    }
    bool valid() const {
        if (key[28] || ssid[32] || password[63] || enabled>1) return false;
        if (*key && !validKey(key)) return false;
        if (*ssid ? strlen(password)<8 : *password!=0) return false;
        return !enabled || (*ssid && *key);
    }
    // Apply only to a copy. Empty fields leave existing details untouched.
    const char* change(const char* action, const Internet& input) {
        if (!strcmp(action,"forget")) {
            enabled=0;
            memset(ssid,0,sizeof ssid);
            memset(password,0,sizeof password);
        } else if (!strcmp(action,"erase")) {
            *this=Internet{};
        } else if (!strcmp(action,"local")) {
            enabled=0;
        } else if (!strcmp(action,"save")) {
            if (*input.key) {
                if (!validKey(input.key)) return "Check the box code. It starts with A- or B-.";
                memcpy(key,input.key,sizeof key);
            }
            if (*input.ssid || *input.password) {
                if (!*input.ssid || strlen(input.password)<8)
                    return "Enter the network name and a password of 8 to 63 bytes.";
                memcpy(ssid,input.ssid,sizeof ssid);
                memcpy(password,input.password,sizeof password);
            }
            if (!*key) return "Enter this box's code first.";
            if (!*ssid && !*input.key) return "Enter the home Wi-Fi details.";
            enabled=*ssid!=0;
        } else return "Unknown network setting.";
        return valid() ? nullptr : "Check the network details.";
    }
};

// The relay carries a fixed format, never a native struct, address, command or
// calibration. Both clocks sync before TLS. Live packets expire within seconds.
namespace Wire {
    constexpr unsigned size=20;
    inline void put(uint8_t* dst,uint32_t n) {
        for (unsigned i=0;i<4;i++) dst[i]=uint8_t(n>>(8*i));
    }
    inline uint32_t get(const uint8_t* src) {
        uint32_t n=0;
        for (unsigned i=0;i<4;i++) n|=uint32_t(src[i])<<(8*i);
        return n;
    }
    inline void encode(uint8_t* dst,const Packet& p,uint32_t now) {
        dst[0]='D'; dst[1]=1; dst[2]=p.stage; dst[3]=p.life;
        dst[4]=p.lifeBefore; dst[5]=p.hits;
        dst[6]=uint8_t(p.turn); dst[7]=uint8_t(p.turn>>8);
        put(dst+8,p.nonce); put(dst+12,p.match); put(dst+16,now);
    }
    inline bool decode(const uint8_t* src,int len,uint32_t now,Packet& out) {
        if (len!=int(size) || src[0]!='D' || src[1]!=1) return false;
        const int64_t age=int64_t(now)-get(src+16);
        if (age < -2 || age>2 || src[2]>Packet::Match || src[3]>3 || src[4]>3) return false;
        Packet p;
        p.stage=src[2]; p.life=src[3]; p.lifeBefore=src[4]; p.hits=src[5];
        p.turn=uint16_t(src[6]) | uint16_t(src[7])<<8;
        p.nonce=get(src+8); p.match=get(src+12);
        if ((p.stage==Packet::Match)!=(p.match!=0)) return false;
        if (p.stage!=Packet::Match && (p.turn || p.hits || p.life!=3 || p.lifeBefore!=3)) return false;
        if (p.stage==Packet::Idle && p.nonce) return false;
        out=p;
        return true;
    }
}
