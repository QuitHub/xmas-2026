#pragma once
#include <stdint.h>
#include <string.h>

// What one chest tells the other. State is repeated rather than acknowledged,
// so a lost packet only costs a few milliseconds. Both chests need the same
// firmware. Change the version whenever this layout changes.
struct __attribute__((packed)) Packet {
    static constexpr uint32_t mark = 0x47525542;
    enum Kind : uint8_t { Pair = 1, State = 2 };
    enum Stage : uint8_t { Idle, Ready, Match };
    uint32_t magic = mark;
    uint8_t version = 1, kind = State;
    uint8_t heard[6] = {};  // Pair only. The chest this one can hear.
    uint8_t stage = Idle, life = 3, lifeBefore = 3, hits = 0;
    uint16_t turn = 0;
    uint32_t nonce = 0, match = 0;
};

// Pairing and the latest news from the partner. IO supplies the radio.
template<class IO> class Link {
public:
    enum Event { Nothing, Paired, Failed };
    explicit Link(IO& port) : io(port) {}
    bool linked = false, pairing = false, internet = false;
    Packet theirs;
    uint32_t theirsAt = 0;

    void load(const uint8_t mac[6]) { memcpy(partner,mac,6); linked=true; fresh=false; }
    // Called only at boot. No radio MAC or pairing traffic goes over the internet.
    void useRelay() {
        memset(partner,0,6);
        internet=linked=true;
        fresh=false;
    }
    bool near(uint32_t now) const { return linked && fresh && now-theirsAt<2000; }

    bool startPairing(uint32_t now) {
        if (internet || !io.openLink()) return false;
        io.address(self);
        memset(heard,0,6);
        pairing=true;
        tail=false;
        pairAt=now;
        beaconAt=now-150;
        return true;
    }
    void cancel() { pairing=false; }

    void say(const Packet& next) {
        if (memcmp(&next,&mine,sizeof mine)) { mine=next; dirty=true; }
    }

    Event tick(uint32_t now) {
        Event event=Nothing;
        uint8_t from[6];
        Packet p;
        while (io.receive(from,p)) {
            if (p.magic!=Packet::mark || p.version!=Packet().version) continue;
            if (p.kind==Packet::State && linked && !memcmp(from,partner,6)) {
                theirs=p;
                theirsAt=now;
                fresh=true;
            } else if (p.kind==Packet::Pair && pairing && memcmp(from,self,6)) {
                memcpy(heard,from,6);
                if (memcmp(p.heard,self,6)) continue;
                // Each has now heard the other. Keep calling for a moment so
                // the other chest learns that too.
                pairing=false;
                if (!io.storePartner(from)) { event=Failed; continue; }
                load(from);
                tail=true;
                tailAt=now;
                event=Paired;
            }
        }
        if (pairing && now-pairAt>=30000) { pairing=false; event=Failed; }
        if (tail && now-tailAt>=3000) tail=false;
        if ((pairing || tail) && now-beaconAt>=150) {
            static const uint8_t everyone[6]={255,255,255,255,255,255};
            Packet call;
            call.kind=Packet::Pair;
            memcpy(call.heard,heard,6);
            io.send(everyone,call);
            beaconAt=now;
        }
        const bool idle=mine.stage==Packet::Idle;
        const unsigned period=internet ? (idle?1000u:400u) : (idle?500u:40u);
        if (linked && (dirty || now-sentAt>=period)) {
            io.send(partner,mine);
            sentAt=now;
            dirty=false;
        }
        return event;
    }
private:
    IO& io;
    Packet mine;
    uint8_t partner[6]={}, self[6]={}, heard[6]={};
    bool fresh=false, dirty=false, tail=false;
    uint32_t pairAt=0, tailAt=0, beaconAt=0, sentAt=0;
};
