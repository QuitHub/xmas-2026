// From xmas-2026: c++ -std=c++17 -Wall -Wextra -Werror tests/game.cpp -o /tmp/game && /tmp/game
#include <cassert>
#include <cstring>
#include <iostream>
#include "../firmware/ChristmasWhackAMole/Game.h"

static constexpr uint8_t buttons[] = {1,3,2,5,15,10,4,12,8};
static char lastEvent;
static uint8_t lastValue;
static unsigned cues, ends;

struct Rig {
    Game game;
    uint32_t clock;
    explicit Rig(unsigned level = 0, uint32_t start = 0) : clock(start) {
        game.seed(3);
        game.setLevel(uint8_t(level));
        lastEvent = 0;
        cues = ends = 0;
        game.event = [](char code, uint8_t value) {
            lastEvent = code;
            lastValue = value;
            if (code == 'G') ++cues;
            if (code == 'E' || code == 'W') ++ends;
        };
        for (auto& row : game.travel) for (auto& t : row) t = 400;
    }
    bool at(const char* name) const { return std::strcmp(game.phase(), name) == 0; }
    void tick(unsigned ms, unsigned mask = 0) {
        clock += ms;
        game.tick(clock, uint8_t(mask));
    }
    void until(const char* name) {
        for (int i = 0; i < 1000 && !at(name); ++i) tick(7);
        assert(at(name));
    }
};

static void practice() {
    Rig r(Game::gentle, UINT32_MAX - 10);
    auto& g = r.game;
    assert(!g.running() && g.level == Game::gentle && g.target == 9);
    for (unsigned i = 0; i < 9; ++i) {
        r.tick(1, buttons[i]);
        r.tick(340);
        assert(g.target == i && lastEvent == 'P' && lastValue == i);
        r.tick(800);
        assert(r.at("menu") && g.target == i && g.score == 0);
    }
    r.tick(1, 2);
    r.tick(20);
    r.tick(150, 4); // Second diagonal entered with separate taps.
    r.tick(99);
    assert(g.target == 8);
    r.tick(1);
    assert(g.target == 4);
    r.tick(400);
    lastEvent = 0;
    r.tick(1, 3);
    r.tick(15, 7);
    r.tick(380);
    assert(g.target == 4 && !lastEvent); // Three presses cannot select an edge.

    r.tick(1, 1);
    r.tick(340, 1);
    assert(g.moving() && g.target == 0);
    g.start(r.clock);
    r.tick(399, 1);
    assert(g.running() && g.target == 0);
    r.tick(1, 1);
    assert(g.target == 9 && g.moving());
    r.tick(400, 1);
    assert(r.at("wait"));
    r.tick(550, 1);
    r.tick(400, 1);
    r.tick(500, 1);
    assert(r.at("live") && !g.turn); // No repeated press from the held key.
    g.stop(r.clock);
    assert(!g.running() && g.target == 9 && r.at("menu"));
}

static void fourKeys() {
    const unsigned expected[] = {9,0,2,1,6,3,4,9,8,4,5,9,7,9,9,4};
    const unsigned grace[] = {340,280,230,150,140}, tail[] = {100,90,85,65,55};
    const unsigned limit[] = {1800,1300,880,460,540};
    for (unsigned l=0; l<Game::levels-Game::gentle; ++l) {
        for (unsigned keys=0; keys<16; ++keys) {
            Rig r(l+Game::gentle);
            r.tick(1, keys);
            r.tick(grace[l], keys);
            assert(r.game.target == expected[keys]);
            assert(lastEvent == (expected[keys]==9 ? 0 : 'P'));
            lastEvent = 0;
            r.tick(800, keys);
            r.tick(800);
            assert(!lastEvent); // Holding and releasing never repeats a chord.
        }
        // First target is centre. Test each cutoff and the millisecond before.
        for (unsigned cutoff=0; cutoff<3; ++cutoff) {
            for (unsigned late=0; late<2; ++late) {
                Rig r(l+Game::gentle, UINT32_MAX - 1000);
                r.game.seed(49);
                r.game.start(r.clock);
                r.until("live");
                assert(r.game.target == 4);
                const unsigned first = cutoff==2 ? limit[l]-45 : 1;
                const unsigned gap = cutoff==1 ? grace[l]-35 : 15;
                const unsigned end = cutoff==0 ? first+gap+tail[l] :
                                     cutoff==1 ? first+grace[l] : limit[l];
                r.tick(first, 1);
                r.tick(gap, 3);
                r.tick(10, 7);
                r.tick(end-first-gap-10-1+late, 15);
                if (!late) {
                    assert(r.at("live"));
                    r.tick(1, 15);
                }
                assert(r.at("hold") && r.game.turn==1);
                assert(r.game.hits == 1-late && lastEvent == (late ? 'M' : 'H'));
            }
        }
    }
}

static void perfectRound(unsigned level) {
    Rig r(level, UINT32_MAX - 660);
    auto& g = r.game;
    g.start(r.clock);
    g.setLevel(Game::survival);
    assert(g.level == level);
    unsigned seen = 0, previous = 9;
    for (unsigned i = 0; i < 18; ++i) {
        r.until("live");
        assert(g.target < 9 && g.target != previous && !g.moving());
        assert(cues == i + 1 && lastEvent == 'G' && lastValue == g.target);
        seen |= 1u << g.target;
        previous = g.target;
        r.tick(143, buttons[g.target]);
        r.tick(360);
        assert(lastEvent == 'H' && g.turn == i + 1 && g.hits == g.turn);
        if (i % 9 == 8) { assert(seen == 511); seen = 0; }
    }
    r.until("end");
    assert(!g.running() && g.target == 9 && lastEvent == 'W' && lastValue == 18);
    r.tick(30000);
    assert(ends == 1);
    g.setLevel(Game::survival);
    g.start(r.clock);
    assert(!g.hits && !g.turn && !g.score && g.running() && g.life == 3 && g.level == Game::survival);
}

static void nearlyPerfect() {
    Rig r(Game::gentle);
    auto& g = r.game;
    g.start(r.clock);
    for (unsigned i = 0; i < 18; ++i) {
        r.until("live");
        if (i) r.tick(143, buttons[g.target]);
        r.until("hold");
    }
    r.until("end");
    assert(lastEvent == 'E' && lastValue == 17); // One miss means no fanfare.
}

static void deadlines() {
    Rig r(Game::survival, UINT32_MAX - 1000);
    auto& g = r.game;
    g.start(r.clock);
    r.tick(5000); // A missed tick cannot cause a cue at the start of travel.
    assert(r.at("aim") && g.moving() && cues == 0);
    r.tick(399);
    assert(cues == 0);
    r.tick(1000);
    assert(r.at("live") && cues == 1);
    r.tick(539, buttons[g.target]);
    r.tick(1);
    assert(g.score == 100 && g.hits == 1 && g.life == 3);
    r.until("live");
    r.tick(262, buttons[g.target]);
    r.tick(265);
    assert(g.score == 255); // Half the second budget plus a two-hit streak.
    r.until("live");
    r.tick(508, buttons[g.target]); // Exactly on the next deadline.
    assert(g.life == 2 && lastEvent == 'M');
    r.until("live");
    r.tick(10, 7); // Three keys are always a miss.
    r.tick(55);
    assert(g.life == 1);
    r.until("live");
    r.tick(5000);
    assert(g.life == 0 && g.hits == 2);
    r.until("end");
    assert(ends == 1 && lastValue == 2);
}

static void earlyPress() {
    for (unsigned level = Game::gentle; level < Game::levels; ++level) {
        Rig r(level);
        auto& g = r.game;
        g.start(r.clock);
        r.until("aim");
        r.tick(10, 1);
        r.tick(350);
        if (level < Game::expert) {
            assert(!g.turn && r.at("aim"));
        } else {
            assert(g.turn == 1 && lastEvent == 'M' && r.at("hold"));
            assert(g.target != 9 && g.moving()); // Longer travel than early miss feedback.
        }
        g.stop(r.clock);
        assert(g.target == 9 && !g.running());
    }
}

static void survival() {
    Rig r(Game::survival);
    auto& g = r.game;
    g.start(r.clock);
    unsigned decoys = 0;
    for (unsigned i = 0; i < 60; ++i) {
        for (unsigned n = 0; !r.at("live"); ++n) {
            assert(n < 1000 && cues == i);
            r.tick(8);
            if (r.at("bait")) {
                ++decoys;
                assert(i > 0);
                r.until("feint");
                assert(cues == i && !g.moving());
            }
        }
        r.tick(94, buttons[g.target]);
        r.tick(150);
        assert(g.hits == i + 1 && g.life == 3);
    }
    assert(decoys && cues == 60);
}

static void starterRounds() {
    // Every corner once. No hurry and no penalty for guessing incorrectly.
    // Cover very long waits, the clock rolling over, and held/re-tapped keys.
    for (unsigned seed=1;seed<=120;++seed) {
        Rig r(Game::corners, UINT32_MAX-6000);
        auto& g=r.game;
        g.seed(seed); g.start(r.clock);
        unsigned seen=0;
        for (unsigned i=0;i<4;++i) {
            r.until("live");
            auto t=g.target;
            assert(t==0||t==2||t==6||t==8);
            seen|=1u<<t;
            r.tick(240000);
            for (unsigned j=0;j<3;++j) {
                r.tick(30,t==0?8:1); r.tick(50);
                assert(r.at("live") && g.turn==i && g.target==t && lastEvent=='T');
            }
            r.tick(300,buttons[t]);
            assert(g.turn==i+1 && g.hits==i+1 && r.at("hold"));
            r.tick(550,buttons[t]);
            assert(g.hits==i+1);
        }
        r.until("end");
        assert(lastEvent=='W' && seen==325 && g.score==430 && g.life==3);
    }
    for (unsigned seed=1;seed<=80;++seed) {
        Rig r(Game::allNine);
        auto& g=r.game;
        g.seed(seed); g.start(r.clock);
        unsigned seen=0;
        for (unsigned i=0;i<9;++i) {
            r.until("live");
            auto t=g.target;
            seen |= 1u<<t;
            r.tick(420000);
            r.tick(20,7);r.tick(25);r.tick(900);
            assert(lastEvent=='T' && r.at("live") && g.turn==i);
            unsigned mask=0;
            for(unsigned b=1;b<=8;b*=2) if (buttons[t]&b) {
                if(seed%2) {
                    mask|=b;
                    r.tick(50,mask); // Some children add fingers one at a time.
                    if (g.turn==i) r.tick(5500,mask);
                } else {
                    r.tick(50,b); r.tick(400); // Others tap one after another.
                }
            }
            r.tick(5);
            assert(g.turn==i+1 && g.hits==i+1);
        }
        r.until("end");
        assert(seen==511 && lastEvent=='W' && g.life==3);
    }
    Rig r(Game::slow);
    auto& g=r.game;
    g.start(r.clock);
    for(unsigned i=0;i<9;++i) {
        r.until("live");
        r.tick(4999,i%2==0?buttons[g.target]:0);
        assert(g.turn==i);
        r.tick(1);
        assert(g.turn==i+1 && g.hits==i/2+1);
    }
    r.until("end");
    assert(lastEvent=='E' && g.hits==5 && g.life==3);
}

int main() {
    starterRounds();
    practice();
    fourKeys();
    for (unsigned i = 0; i < 4; ++i) perfectRound(i+Game::gentle);
    nearlyPerfect();
    deadlines();
    earlyPress();
    survival();
    std::cout << "Game tests passed\n";
}
