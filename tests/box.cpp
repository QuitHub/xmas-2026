// c++ -std=c++17 -Wall -Wextra -Werror tests/box.cpp -o /tmp/xmas-box && /tmp/xmas-box
#include <cassert>
#include <cstring>
#include <iostream>
#include <deque>
#include <algorithm>
#include <array>
#include "../firmware/ChristmasWhackAMole/Box.h"
#include "../firmware/ChristmasWhackAMole/Internet.h"

// Synthetic data for exercising validation. Never use these numbers on a motor.
static Profile fixture(bool reverse = false) {
    Profile p;
    const int angle[] = {26, 44, 62, -47, -17, 13, -62, -32, -2, 35};
    for (int i = 0; i < 10; ++i)
        p.stops[i] = uint16_t(1500 + (reverse ? -10 : 10) * angle[i]);
    return p;
}

struct FakeIO {
    unsigned drives = 0, stores = 0, phones = 0, sounds[128] = {};
    uint16_t output = 0;
    uint8_t value = 0;
    char last = 0;
    bool storageOK = true, motorOK = true, hotspotOK = true;
    Profile flash;
    bool drive(uint16_t us) {
        assert(us >= Profile::minPulse && us <= Profile::maxPulse);
        ++drives;
        if (motorOK) output = us;
        return motorOK;
    }
    void detach() { output = 0; }
    bool store(const Profile& p) {
        assert(!output && !p.problem());
        ++stores;
        if (storageOK) flash = p;
        return storageOK;
    }
    uint32_t scores[Game::levels] = {};
    unsigned scoreStores = 0;
    bool storeBest(const uint32_t (&best)[Game::levels]) {
        ++scoreStores;
        if (storageOK) std::memcpy(scores, best, sizeof scores);
        return storageOK;
    }
    // A stand-in for the radio. Two chests share one Air.
    struct Air* air = nullptr;
    uint8_t mac[6] = {2,0,0,0,0,1}, partner[6] = {};
    unsigned partnerStores = 0;
    bool radioOK = true;
    std::deque<std::pair<std::array<uint8_t,6>, Packet>> inbox;
    uint32_t nonce = 42;
    unsigned time=0, sent=0;
    struct RelayFrame { unsigned due; std::array<uint8_t,Wire::size> bytes; };
    std::deque<RelayFrame> relay;
    bool openLink() { return radioOK; }
    void address(uint8_t* out) { std::memcpy(out, mac, 6); }
    bool storePartner(const uint8_t* m) { ++partnerStores; std::memcpy(partner, m, 6); return storageOK; }
    void send(const uint8_t* to, const Packet& p);
    bool receive(uint8_t* from, Packet& p) {
        if (!relay.empty() && relay.front().due<=time) {
            auto f=relay.front(); relay.pop_front();
            std::memset(from,0,6);
            return Wire::decode(f.bytes.data(),f.bytes.size(),1800000000u+time/1000,p);
        }
        if (inbox.empty()) return false;
        std::memcpy(from, inbox.front().first.data(), 6);
        p = inbox.front().second;
        inbox.pop_front();
        return true;
    }
    void sound(char code, uint8_t v) {
        ++sounds[unsigned(code)];
        last = code;
        value = v;
    }
    bool openPhone() { ++phones; return hotspotOK; }
    uint32_t randomSeedValue() { return nonce++; }
};
struct Air {
    FakeIO* ends[2] = {};
    unsigned loss = 0, rng = 7;   // Percentage of packets dropped.
    bool cut = false;
    unsigned latency = 0;
};
void FakeIO::send(const uint8_t* to, const Packet& p) {
    if (!air || air->cut) return;
    ++sent;
    for (auto* end : air->ends) {
        if (air->latency && end!=this) {
            assert(p.kind==Packet::State);
            RelayFrame f{end->time+air->latency,{}};
            Wire::encode(f.bytes.data(),p,1800000000u+time/1000);
            end->relay.push_back(f);
            continue;
        }
        if (end == this || (to[0] != 255 && std::memcmp(to, end->mac, 6))) continue;
        air->rng = air->rng * 1103515245u + 12345u;
        if ((air->rng >> 16) % 100 < air->loss) continue;
        std::array<uint8_t,6> from;
        std::memcpy(from.data(), mac, 6);
        end->inbox.push_back({from, p});
    }
}

static constexpr uint8_t three = 4, six = 32, pair = three | six;
static Box<FakeIO>* active;

struct Rig {
    FakeIO io;
    Box<FakeIO> box{io};
    uint32_t now;
    explicit Rig(uint32_t time = 0) : now(time) {
        active = &box;
        box.game.event = [](char c, uint8_t v) { active->feedback(c, v); };
    }

    bool at(const char* phase) const { return !std::strcmp(box.phase(), phase); }
    void wait(unsigned ms, uint8_t sample = 0) {
        for (unsigned i = 0; i < ms; ++i) {
            ++io.time;
            box.tick(++now, sample);
            assert(box.pulse == io.output);
            if (!box.armed() && !box.editing()) assert(!io.output);
        }
    }
    void until(const char* phase) {
        for (int i = 0; i < 6000 && !at(phase); ++i) wait(1);
        assert(at(phase));
    }
    void tap(uint8_t sample) { wait(25, sample); wait(25); }
    void ok(const char* cmd, int value = 0) {
        const uint32_t rev = box.revision;
        const char* error = box.command(now, rev, cmd, value);
        if (error) std::cerr << cmd << ": " << error << '\n';
        assert(!error && box.revision == rev + 1);
    }
    void reject(const char* cmd, int value = 0) {
        const uint32_t rev = box.revision;
        const auto drives = io.drives;
        assert(box.command(now, rev, cmd, value));
        assert(box.revision == rev && io.drives == drives);
    }
    void teach() {
        wait(120);
        ok("begin");
        wait(1015, six);
        assert(box.editing() && box.pulse == 1500);
        wait(150);
    }
    void arm() {
        if (!box.calibrated()) box.load(fixture());
        wait(120);
        wait(1015, six);
        assert(box.armed() && box.pulse == box.profile().stops[9]);
        wait(25);
        reject("start"); // Still parking at Blank.
        wait(1600);
        assert(at("menu") && !box.game.running());
    }
};

static void profiles() {
    assert(Profile().problem());
    for (bool reverse : {false, true}) {
        const auto p = fixture(reverse);
        assert(!p.problem());
        assert(p.travelMs(2, 6) == 435 && p.travelMs(6, 2) == 435);
        for (int i = 0; i < 10; ++i) {
            assert(!p.travelMs(i, i));
            for (int invalid : {0, 745, 2255, 1499}) {
                Profile copy = p;
                copy.stops[i] = uint16_t(invalid);
                assert(copy.problem());
            }
        }
        Profile bad = p;
        bad.stops[9] = bad.stops[0];
        assert(bad.problem());
        bad.stops[9] = uint16_t(bad.stops[0] + (reverse ? -5 : 5));
        assert(bad.problem());
        bad.stops[9] = uint16_t(bad.stops[0] + (reverse ? -10 : 10));
        assert(!bad.problem());
        std::swap(bad.stops[1], bad.stops[2]);
        assert(bad.problem());
    }
    Profile p = fixture();
    p.version = 2; assert(p.problem());
    p.version = 1; p.speed = 99; assert(p.problem());
    p.speed = 401; assert(p.problem());
    p.speed = 400; p.settle = 19; assert(p.problem());
    p.settle = 301; assert(p.problem());
    p.settle = 300; assert(!p.problem());
}

static void physicalGate() {
    Rig r;
    r.box.load(Profile());
    assert(!r.box.calibrated());
    r.wait(3000, six); // Stuck at boot.
    r.reject("begin");
    r.wait(100);
    r.reject("begin");
    r.wait(1);
    r.wait(13, 1);
    r.wait(20);
    assert(!r.io.sounds['K']);
    for (int i = 0; i < 6; ++i) {
        r.tap(1u << i);
        assert(r.io.last == 'K' && r.io.value == i + 1);
    }
    r.wait(2500, six);
    assert(!r.io.drives); // No calibration saved yet.
    r.wait(20);
    r.box.load(fixture());
    r.wait(2014, pair);
    assert(!r.io.phones && !r.io.drives);
    r.wait(1000, pair);
    assert(r.io.phones == 1 && !r.io.drives);
    r.wait(2000, six); // Sliding off a pair cannot arm the motor.
    r.wait(20);
    r.wait(25, pair); r.wait(1500, six); r.wait(20);
    assert(!r.io.drives);
    r.io.hotspotOK = false;
    r.wait(2050, pair);
    assert(r.at("locked") && r.io.last == 'X' && !r.io.drives);
    r.wait(20);
    r.ok("begin");
    r.reject("mute", 1);
    r.reject("step", 10);
    r.reject("start");
    r.wait(800, six); r.wait(5); r.wait(900, six);
    assert(r.at("confirm") && !r.io.drives); // Brief raw glitch resets hold.
    r.wait(110, six);
    assert(r.at("calibration") && r.io.drives == 1);
    r.wait(200, six);
    r.reject("step", 10); // No motion while the confirmation key is held.
    r.wait(25);
    r.wait(1, six);
    r.reject("step", 10);
    r.wait(2000, six);
    assert(r.at("locked") && !r.io.output && !r.io.stores);
}

static void teachAndSave() {
    Rig r(UINT32_MAX - 2500);
    r.teach();
    r.reject("step", 20);
    r.reject("speed", 401);
    r.reject("settle", 19);
    r.reject("mark", -1);
    r.reject("mark", 10);
    r.reject("save"); // Incomplete profile.
    const auto rev = r.box.revision;
    r.ok("step", 5);
    r.wait(64);
    r.reject("step", -5);
    r.wait(1);
    assert(r.box.command(r.now, rev, "step", 5)); // Retried request.
    assert(r.box.pulse == 1505);
    r.ok("step", -5);
    r.wait(119);
    r.reject("mark", 0);
    r.wait(1);
    r.ok("speed", 180);
    r.ok("settle", 100);
    auto move = [&](int goal) {
        for (int steps=0; steps<200 && r.box.pulse != goal; ++steps) {
            r.box.seen(r.now);
            r.ok("step", goal > r.box.pulse ? 10 : -10);
            r.wait(65);
        }
        assert(r.box.pulse == goal);
        r.wait(55);
    };
    move(Profile::minPulse); r.reject("step", -5);
    move(Profile::maxPulse); r.reject("step", 5);
    const auto reference = fixture(true);
    for (int i = 0; i < 10; ++i) {
        move(reference.stops[i]);
        r.ok("mark", i);
    }
    r.ok("save");
    assert(r.io.stores == 1 && r.box.calibrated() && r.at("locked"));
    assert(r.io.flash.speed == 180 && r.io.flash.settle == 100);
    for (int i = 0; i < 10; ++i) assert(r.io.flash.stops[i] == reference.stops[i]);

    r.teach(); r.ok("speed", 240); r.ok("cancel");
    assert(r.box.profile().speed == 180 && r.io.stores == 1);
    r.teach(); r.ok("speed", 250); r.io.storageOK = false;
    assert(r.box.command(r.now, r.box.revision, "save", 0));
    assert(r.at("locked") && !r.io.output && r.box.profile().speed == 180);
    r.arm();
    assert(r.box.game.travel[2][6] == r.io.flash.travelMs(2,6));
}

static void timeouts() {
    Rig r(UINT32_MAX - 20000);
    r.wait(110);
    r.ok("begin");
    r.wait(29999);
    assert(r.at("confirm"));
    r.wait(1);
    assert(r.at("locked") && !r.io.drives);
    r.teach();
    r.box.seen(r.now);
    r.wait(29999);
    assert(r.box.editing());
    r.wait(1);
    assert(r.at("locked") && !r.io.output);
    r.teach();
    for (int i = 0; i < 15; ++i) { r.box.seen(r.now); r.wait(20000); }
    assert(r.at("locked") && !r.io.stores); // Polls alone cannot keep it moving.
    r.arm();
    r.wait(90000);
    assert(r.at("locked") && !r.io.output);
}

static void practiceAndPlay() {
    Rig r(UINT32_MAX - 5000);
    r.arm();
    // Printed positions in row order, encoded on the actual SIX input pins.
    const uint8_t keys[] = {1, 3, 2, 9, 17, 18, 8, 24, 16};
    for (uint8_t window = 0; window < 9; ++window) {
        r.tap(keys[window]); r.wait(850);
        assert(r.io.last == 'P' && r.io.value == window);
        assert(r.box.pulse == r.box.profile().stops[window]);
    }
    r.tap(2); r.tap(8); r.wait(500);
    assert(r.box.game.target == 4 && r.io.sounds['P'] == 10);
    // Physical buttons 1, 2, 4 and 5 arriving in a stagger, then held.
    r.wait(20, 1); r.wait(25, 3); r.wait(40, 11); r.wait(800, 27); r.wait(100);
    assert(r.box.game.target == 4 && r.io.sounds['P'] == 11);
    assert(r.box.pulse == r.box.profile().stops[4] && r.box.game.level == 0);
    r.wait(25, three); r.wait(35, six); r.wait(25);
    assert(!r.box.game.running() && r.box.game.level == 0);
    const auto rev = r.box.revision;
    r.tap(three);
    assert(r.box.game.level == 1 && r.box.revision == rev + 1);
    r.ok("level", Game::gentle);
    r.tap(six);
    assert(r.box.game.running());
    r.reject("start");
    r.reject("level", 1);
    for (int i = 0; i < 18; ++i) {
        r.until("live");
        r.tap(r.box.game.target==4 ? 27 : keys[r.box.game.target]);
        r.until("hold");
        assert(r.box.game.hits == i + 1);
    }
    r.until("end");
    assert(r.box.best[Game::gentle] && r.box.best[Game::gentle] == r.box.game.score);
    assert(r.io.sounds['G'] == 18 && r.io.sounds['H'] == 18 && r.io.sounds['W'] == 1 && !r.io.sounds['E']);
    assert(r.io.scoreStores == 1 && r.io.scores[Game::gentle] == r.box.best[Game::gentle]);
    r.reject("clear"); // Only while locked.
    r.ok("mute", 1);
    r.ok("start");
    r.until("live");
    assert(r.io.sounds['G'] == 19); // Timing cue still audible.
    r.tap(keys[r.box.game.target]);
    r.until("hold");
    assert(r.io.sounds['H'] == 18);
    r.ok("stop");
    assert(r.box.armed() && r.box.game.target == 9 && r.box.best[Game::gentle] > 0);
    r.ok("start");
    r.until("live");
    assert(!r.box.command(r.now, rev, "off", 0)); // Off is never blocked by stale revision.
    assert(!r.io.output && !r.box.armed() && !r.box.game.running());
    r.arm();
    r.tap(six);
    assert(r.box.game.running());
    r.tap(six);
    assert(r.at("menu"));
    r.wait(2015, pair);
    assert(r.at("locked") && r.box.best[Game::gentle] && !r.io.output);
    r.wait(50);
    assert(r.io.scoreStores == 1); // Stopped rounds never write.
    r.io.storageOK = false;
    r.reject("clear");
    assert(r.box.best[Game::gentle]);
    r.io.storageOK = true;
    r.ok("clear");
    assert(!r.box.best[Game::gentle] && !r.io.scores[Game::gentle] && r.box.calibrated());
}

struct Two {
    Air air;
    Rig a, b{77777};              // Their clocks never agree.
    explicit Two(unsigned loss = 0) {
        air.loss = loss;
        air.ends[0] = &a.io; air.ends[1] = &b.io;
        a.io.air = b.io.air = &air;
        b.io.mac[5] = 2; b.io.nonce = 9000;
        a.box.load(fixture()); b.box.load(fixture(true));
    }
    void wait(unsigned ms, uint8_t ka = 0, uint8_t kb = 0) {
        for (unsigned i = 0; i < ms; ++i) {
            active = &a.box; a.wait(1, ka);
            active = &b.box; b.wait(1, kb);
        }
    }
    void pairUp() {
        wait(120);
        wait(2100, 27, 27);
        wait(3500);
        assert(a.box.link.linked && b.box.link.linked && !a.box.link.pairing && !b.box.link.pairing);
        assert(!std::memcmp(a.io.partner, b.io.mac, 6) && !std::memcmp(b.io.partner, a.io.mac, 6));
        assert(a.io.sounds['Y'] == 1 && b.io.sounds['Y'] == 1 && !a.io.drives);
    }
    void arm() {
        wait(1015, six, six);
        wait(1700);
        for (int i = 0; i < Game::duel; ++i) { wait(25, three, three); wait(25); }
        assert(a.box.game.level == Game::duel && b.box.game.level == Game::duel);
    }
    // Play with chosen misses. Returns once either side is out of the match.
    // missA(turn) and missB(turn) say which turns each player ignores.
    template<class A, class B> unsigned play(A missA, B missB, unsigned limit = 200) {
        static const uint8_t keys[] = {1, 3, 2, 9, 27, 18, 8, 24, 16};
        unsigned worst = 0;
        struct { int target = -1; unsigned at = 0; } cue[2][300];
        for (unsigned t = 0; t < limit * 5000; ++t) {
            auto &ga = a.box.game, &gb = b.box.game;
            if (!ga.running() && !gb.running()) return worst;
            const bool la = a.at("live"), lb = b.at("live");
            if (la && cue[0][ga.turn].target < 0) cue[0][ga.turn] = {ga.target, t};
            if (lb && cue[1][gb.turn].target < 0) cue[1][gb.turn] = {gb.target, t};
            const auto &x = cue[0][ga.turn], &y = cue[1][ga.turn];
            if (x.target >= 0 && y.target >= 0) {
                assert(x.target == y.target); // Same face, same order.
                worst = std::max(worst, x.at > y.at ? x.at - y.at : y.at - x.at);
            }
            wait(1, la && !missA(ga.turn) ? keys[ga.target] : 0, lb && !missB(gb.turn) ? keys[gb.target] : 0);
        }
        assert(!"The match never ended");
        return 0;
    }
    void ready() {
        wait(25, six); wait(200);
        assert(a.at("ready") && !a.box.game.running());
        wait(25, 0, six); wait(100);
        assert(a.box.game.running() && b.box.game.running());
    }
};

static void pairing() {
    { Rig r; r.wait(120); r.box.load(fixture()); r.wait(2100, 27);
      assert(r.at("pairing") && r.io.last == 'R');
      r.wait(30100); assert(r.at("locked") && r.io.last == 'X' && !r.box.link.linked); }
    { Rig r; r.wait(120); r.io.radioOK = false; r.wait(2100, 27);
      assert(r.at("locked") && r.io.last == 'X'); r.reject("pair"); }
    { Rig r; r.arm(); for (int i = 0; i < Game::levels; ++i) r.tap(three);
      assert(r.box.game.level == 0); r.reject("level", Game::duel); } // No match level alone.
    for (unsigned loss : {0u, 30u, 60u}) { Two t(loss); t.pairUp(); }
    Two t; // One chest calls for a while before the other joins.
    t.wait(120); t.wait(2100, 27, 0); t.wait(9000);
    assert(!t.a.box.link.linked && !t.b.box.link.linked);
    t.wait(2100, 0, 27); t.wait(500);
    assert(t.a.box.link.linked && t.b.box.link.linked);
}

static void headToHead() {
    for (unsigned loss : {0u, 20u, 50u}) {
        Two t(loss);
        t.pairUp(); t.arm(); t.ready();
        // B ignores turns 2, 5 and 9. A only misses turn 4.
        const unsigned skew = t.play([](unsigned n) { return n == 4; },
                                     [](unsigned n) { return n == 2 || n == 5 || n == 9; });
        std::cout << "Loss " << loss << "% => chirps within " << skew << " ms\n";
        assert(skew < (loss == 50 ? 500 : 200));
        auto &ga = t.a.box.game, &gb = t.b.box.game;
        assert(ga.won && !gb.won && ga.turn == 10 && gb.turn == 10);
        assert(ga.life == 2 && !gb.life && ga.target == 9 && gb.target == 9);
        assert(t.a.io.sounds['V'] == 1 && t.b.io.sounds['Z'] == 1 && t.b.io.sounds['B'] == 3);
        assert(!t.a.io.scoreStores && !t.b.io.scoreStores);
        t.wait(1600);
        t.ready(); // Rematch with fresh lives.
        assert(ga.life == 3 && gb.life == 3 && !ga.turn && !ga.won);
        // Both lose their last life on turn 6, then A misses in sudden death.
        t.play([](unsigned n) { return n == 1 || n == 3 || n == 6 || n == 8; },
               [](unsigned n) { return n == 0 || n == 2 || n == 6; });
        assert(gb.won && !ga.won && ga.turn == 9 && gb.life == 1);
        assert(t.a.io.sounds['D'] == 1 && t.b.io.sounds['D'] == 1);
    }
}

static void broken() {
    Two t;
    t.pairUp(); t.arm();
    t.wait(25, six); t.wait(200); assert(t.a.at("ready"));
    t.wait(25, six); t.wait(25); assert(t.a.at("menu")); // Tap again to give up waiting.
    t.ready(); t.wait(3000);
    t.wait(25, 0, six); t.wait(100);                     // B stops. A follows at once.
    assert(t.b.at("menu") && t.a.at("menu") && t.a.io.last == 'X');
    t.ready(); t.wait(2000);
    t.air.cut = true;                                    // B is unplugged.
    t.wait(3200);
    assert(t.a.at("menu") && t.b.at("menu") && !t.a.box.game.won);
    t.air.cut = false; t.wait(600);
    assert(t.a.box.link.near(t.a.now));
    t.wait(25, six); t.wait(91000);
    assert(t.a.at("locked") && !t.a.io.output);          // Waiting alone still locks.
}

static void internetMatch() {
    Two t;
    t.air.latency=125;
    t.a.box.link.useRelay(); t.b.box.link.useRelay();
    t.wait(5100);
    assert(t.a.io.sent==5 && t.b.io.sent==6 && !t.a.io.drives); // B starts at 77777 ms.
    assert(t.b.box.link.near(t.b.now));
    t.a.reject("pair");
    t.wait(1015,six); t.wait(1700);
    for(int i=0;i<Game::duel;++i){ t.wait(25,three); t.wait(25); }
    t.wait(25,six); t.wait(1600);
    assert(t.a.at("ready") && t.b.at("locked"));
    assert(!t.b.io.drives && t.b.io.sounds['R']==1);
    t.wait(1015,0,six); t.wait(1700);
    for(int i=0;i<Game::duel;++i){ t.wait(25,0,three); t.wait(25); }
    t.wait(25,0,six); t.wait(400);
    assert(t.a.box.game.running() && t.b.box.game.running());
    t.play([](unsigned n){return n==4;},[](unsigned n){return n==2 || n==5 || n==9;});
    assert(t.a.box.game.won && !t.b.box.game.won);
    assert(t.a.box.game.turn==10 && t.b.box.game.turn==10);
    t.wait(2200);
    t.wait(25,six,six); t.wait(1000);
    assert(t.a.box.game.running() && t.b.box.game.running());
    t.air.cut=true; t.wait(3500);
    assert(t.a.at("menu") && t.b.at("menu") && !t.a.box.game.won);
    t.air.cut=false; t.wait(1400);
    assert(t.a.box.link.near(t.a.now) && t.b.box.link.near(t.b.now));
}

static void motorFault() {
    Rig r;
    r.teach();
    r.io.motorOK = false;
    assert(r.box.command(r.now, r.box.revision, "step", 10));
    assert(r.at("fault") && !r.io.output);
    r.reject("begin");
    r.wait(2500, six);
    assert(r.at("fault") && !r.io.output);
    Rig q;
    q.arm();
    q.io.motorOK = false;
    q.tap(1); q.wait(500);
    assert(q.at("fault") && !q.io.output && !q.box.game.running());
}

static void walkUpPlay() {
    const uint8_t keys[]={1,3,2,9,27,18,8,24,16};
    { Rig r; r.box.offerPractice();r.wait(250);
      assert(!r.box.practiceReady() && !r.io.drives && !r.io.sounds['A']);
      r.tap(six); r.tap(1);r.wait(2500);assert(!r.io.drives); }

    // A held control at power-up, or a bouncing switch, must never move it.
    for (uint8_t mask=0;mask<64;mask++) {
        Rig r; r.box.load(fixture());r.box.offerPractice();
        r.wait(2600,mask);r.wait(140);
        assert(r.io.sounds['A']==1 && !r.io.drives && r.box.practiceReady());
        r.reject("start"); r.reject("level",2);
        r.wait(13,1);r.wait(350);assert(!r.io.drives);
        r.tap(six);assert(r.box.game.running() && r.io.output);
        r.until("live");r.tap(six);assert(!r.box.game.running() && r.at("menu"));
    }
    for (unsigned t=0;t<9;t++) {
        Rig r; r.box.load(fixture());r.box.offerPractice();r.wait(150);
        r.tap(keys[t]);r.wait(500);
        assert(r.at("menu") && r.io.drives==1 && r.box.game.target==t);
        assert(r.io.output==r.box.profile().stops[t] && r.io.sounds['P']==1);
        r.wait(90500);
        assert(r.box.practiceReady() && !r.io.output);
        r.tap(keys[8-t]);r.wait(500);
        assert(r.at("menu") && r.box.game.target==8-t);
    }
    { Rig r; r.box.load(fixture());r.box.offerPractice();r.wait(150);
      r.wait(150,three);r.wait(2400,pair);r.wait(80,six);r.wait(100);
      assert(!r.io.drives && r.box.practiceReady() && r.io.phones==1);
      r.tap(three);assert(r.io.last=='L' && r.io.value==2 && !r.io.drives);
      r.tap(six);r.until("live");assert(r.box.game.level==Game::allNine);
      r.tap(six);r.wait(2300,pair);r.wait(120);
      assert(!r.box.practiceReady() && !r.io.output);
      r.tap(1);r.tap(six);r.wait(500);assert(!r.io.output); }
    { Rig r; r.box.load(fixture());r.box.offerPractice();r.wait(150);
      r.wait(2300,27);r.wait(100);assert(r.at("pairing") && !r.io.drives);
      r.wait(31000);assert(!r.io.drives && r.box.practiceReady()); }
    { Rig r(UINT32_MAX-10000);r.box.load(fixture());r.box.offerPractice();
      r.wait(160);r.tap(six);
      for (unsigned i=0;i<4;++i) {
          r.until("live");
          const auto target=r.box.game.target;
          assert(target==0 || target==2 || target==6 || target==8);
          r.tap(target==0?16:1);r.wait(180000);
          assert(r.at("live") && r.box.game.turn==i && r.box.game.target==target && !r.io.output);
          r.tap(keys[target]);
          assert(r.at("hold") && r.box.game.hits==i+1);
      }
      r.until("end");assert(r.io.sounds['W']==1 && r.io.scoreStores==1);
      r.tap(six);assert(r.box.game.running() && !r.box.game.turn); }
    { Rig r; r.box.load(fixture());r.box.offerPractice();r.wait(150);
      r.tap(three);r.tap(three);assert(r.box.game.level==Game::slow);
      r.tap(six);r.until("live");r.wait(4999);assert(!r.box.game.turn);
      r.wait(1);assert(r.box.game.turn==1); }
}

int main() {
    walkUpPlay();
    profiles();
    physicalGate();
    teachAndSave();
    timeouts();
    practiceAndPlay();
    pairing();
    headToHead();
    internetMatch();
    broken();
    motorFault();
    std::cout << "Box and profile tests passed\n";
}
