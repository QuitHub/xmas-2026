#pragma once
#include "Game.h"
#include "Link.h"
#include "Profile.h"
#include <string.h>

// The loop owns this object. Network handlers can only send requests and read
// snapshots. IO supplies the real PWM / storage / sound, or a laptop stand-in.
template<class IO> class Box {
public:
    explicit Box(IO& port) : link(port), io(port) {}
    Game game;
    Link<IO> link;
    uint32_t revision = 1;
    uint32_t best[Game::levels] = {}; // Loaded at boot, saved when beaten.
    uint8_t keys = 0;
    uint16_t pulse = 0;
    bool muted = false;

    void load(const Profile& p) {
        if (!p.problem()) { saved = p; ready = true; }
    }
    bool calibrated() const { return ready; }
    // Ready for local practice without energising the motor. Calibration,
    // network access and an explicit lock retain their physical interlocks.
    void offerPractice() {
        if (mode!=Locked || !ready) return;
        prepareGame();
        walkUp=true;
    }
    bool practiceReady() const { return walkUp && mode==Locked && !link.pairing; }
    bool waiting() const { return queued; }
    uint32_t bestScore() const { return game.level<Game::levels ? best[game.level] : 0; }
    bool armed() const { return mode == Play; }
    bool editing() const { return mode == Teach; }
    const Profile& profile() const { return editing() ? draft : saved; }
    const char* phase() const {
        switch (mode) {
            case Locked: return link.pairing ? "pairing" : "locked";
            case Confirm: return "confirm";
            case Teach: return "calibration";
            case Play: return queued ? "ready" : game.phase();
            default: return "fault";
        }
    }
    // A live phone is required only during setup. Polls never move the arm.
    void seen(uint32_t now) { lastSeen = now; }
    void fail() {
        disarm();
        mode = Fault;
        io.sound('X',0);
    }

    // A null result means success. Only successful edits advance the revision.
    const char* command(uint32_t now, uint32_t rev, const char* cmd, int v) {
        if (mode == Fault) return "Hardware fault. Unplug and check the box.";
        if (!strcmp(cmd,"off")) { disarm(); return nullptr; }
        if (rev != revision) return "The box changed. Check it and try again.";
        if (!strcmp(cmd,"mute") && mode==Play && (v==0 || v==1)) {
            muted = v;
            io.sound('Q',0);
        } else if (!strcmp(cmd,"cancel") && (mode==Teach || mode==Confirm)) {
            disarm();
            return nullptr;
        } else if (!strcmp(cmd,"begin") && mode==Locked) {
            if (!released || raw || keys) return "Release all six buttons first.";
            walkUp=false;
            resetGame();
            mode=Confirm;
            link.cancel();
            lastSeen=lastInput=now;
            suppress=false;
        } else if (!strcmp(cmd,"pair") && mode==Locked) {
            if (!link.startPairing(now)) return "Could not start the radio.";
            if (walkUp) prepareGame();
            control=0;
            suppress=true;
            feedback('R',0);
        } else if (!strcmp(cmd,"clear") && mode==Locked) {
            // Motor off. Wipe test scores before handing the box over.
            const uint32_t none[Game::levels] = {};
            if (!io.storeBest(none)) return "Could not clear the scores. Try again.";
            memcpy(best,none,sizeof best);
            feedback('S',0);
        } else if (mode==Teach) {
            if (now-lastSeen>=30000 || now-lastInput>=300000) {
                disarm(); return "Setup timed out. Start again.";
            }
            if (suppress || raw || keys) return "Release the buttons before adjusting.";
            if (!strcmp(cmd,"step") && (v==5 || v==-5 || v==10 || v==-10)) {
                if (now-lastStep < 65) return "Wait for the shaft to settle.";
                int next=int(pulse)+v;
                if (next<Profile::minPulse || next>Profile::maxPulse) return "Outside the pulse limits.";
                if (!drive(uint16_t(next))) return "PWM failed. Disconnect power.";
                lastStep=now;
            } else if (!strcmp(cmd,"mark") && v>=0 && v<10) {
                if (now-lastStep<120) return "Wait for the shaft to settle.";
                draft.stops[v]=pulse;
            } else if (!strcmp(cmd,"speed") && v>=100 && v<=400) {
                draft.speed=uint16_t(v);
            } else if (!strcmp(cmd,"settle") && v>=20 && v<=300) {
                draft.settle=uint16_t(v);
            } else if (!strcmp(cmd,"save")) {
                if (const char* why=draft.problem()) return why;
                // Power down the signal before writing flash, even if NVS fails.
                disarm();
                if (!io.store(draft)) return "Save failed. Check storage before using.";
                load(draft);
                feedback('S',0);
                return nullptr;
            } else return "Invalid setup command.";
        } else if (mode==Play) {
            if (!strcmp(cmd,"stop")) {
                halt(now);
                if (!follow()) return "Servo fault. Unplug.";
            } else if (!strcmp(cmd,"start") && !game.running() && !queued) {
                if (raw || keys || parking) return "Release the buttons and wait for Blank.";
                if (!settled(now)) return "Just finishing. Try again.";
                go(now);
                if (!follow()) return "Servo fault. Unplug.";
            } else if (!strcmp(cmd,"level") && !game.running() && !queued && v>=0 && v<=top()) {
                if (!settled(now)) return "Just finishing. Try again.";
                matched=false;
                game.setLevel(uint8_t(v));
                feedback('L',v+1);
            } else return "Wait for the menu or stop the round.";
        } else return "That action is unavailable. Check the box.";
        lastInput=now;
        ++revision;
        return nullptr;
    }

    void tick(uint32_t now, uint8_t sample) {
        sample &= 63;
        network(now);
        if (!sampled || raw!=sample) { raw=sample; rawAt=now; sampled=true; }
        if (!released) {
            if (!raw && now-rawAt>=100) {
                released=true;
                if (practiceReady()) feedback('A',0);
            }
            return;
        }
        if (mode==Fault) return;
        if (mode==Play && !game.running() && now-lastInput>=90000) {
            disarm();
            offerPractice();
            return;
        }
        if ((mode==Confirm && now-lastInput>=30000) ||
            (mode==Teach && (now-lastSeen>=30000 || now-lastInput>=300000))) {
            disarm();
            return;
        }

        const bool changed = keys!=raw && now-rawAt>=14;
        if (changed) {
            singleHold = (keys==0 && raw==six);
            keys=raw;
            heldAt=now;
            if (mode==Play) lastInput=now;
        }
        if (suppress) {
            if (!keys && !raw) suppress=false;
            return;
        }
        if (mode==Teach) {
            if (keys & six) disarm();
            return;
        }
        if (mode==Confirm) {
            if (holding(now,six,1000) && singleHold) {
                draft=saved;
                mode=Teach;
                lastInput=lastStep=now;
                suppress=true;
                ++revision;
                if (drive(1500)) feedback('S',0);
            }
            return;
        }
        if (holding(now,rightPair,2000)) {
            if (mode==Locked) {
                suppress=true;
                control=0;
                if (walkUp) prepareGame();
                const bool ok=io.openPhone();
                // Signal hotspot status even if no calibration exists.
                feedback(ok?'S':'X',0);
                ++revision;
            } else disarm();
            return;
        }
        if (mode==Locked) {
            if (!practiceReady() && changed && keys && !(keys & (keys-1))) {
                for (int i=0;i<6;++i) if (keys==(1u<<i)) feedback('K',i+1);
            }
            // Hold all four play buttons on both chests to introduce them.
            if (holding(now,four,2000)) {
                suppress=true;
                control=0;
                if (walkUp) prepareGame();
                feedback(link.startPairing(now)?'R':'X',0);
                ++revision;
                return;
            }
            if (!practiceReady()) {
                if (ready && holding(now,six,1000) && singleHold) enable(now);
                return;
            }
        }
        // Release the servo if a learner wanders off. Keep the exact same
        // target, turn and score until a new local press, even across wrap.
        if (mode==Play && game.awaitingLearner() && (resting || now-lastInput>=90000)) {
            if (!resting) { io.detach(); pulse=0; resting=true; }
            if (!changed || !keys) return;
            resting=false;
        }

        // Wait for the initial move to Blank before offering free play.
        if (parking) {
            if (now-parkAt < parkMs) return;
            parking=false;
            if (!game.running() && !queued) feedback('S',0);
        }
        // On release, either control can act alone. A two-button hold or slide
        // between controls consumes both and cannot accidentally start a round.
        if (changed && keys) {
            if (keys==three || keys==six) {
                if (!control) control=keys;
                else if (control!=keys) control=255;
            } else if (control || (keys & rightPair)) control=255;
        }
        if (changed && keys==0) {
            const uint8_t tap=control;
            control=0;
            if (tap==three && !game.running() && !queued && settled(now)) {
                matched=false;
                game.setLevel((game.level+1)%(top()+1));
                feedback('L',game.level+1);
                ++revision;
            }
            if (tap==six) {
                if (practiceReady()) {
                    enable(now);
                    if (armed()) go(now);
                    return;
                }
                if (game.running() || queued) halt(now);
                else if (settled(now)) go(now);
                ++revision;
            }
        }
        const bool playing=game.running();
        const uint8_t logical=(keys & 3) | ((keys >> 1) & 12);
        // Defer the very first four-button chord until release so the
        // two-second pairing gesture cannot move the fork.
        game.tick(now, (keys & rightPair) ? 0 : logical, practiceReady() && keys==four);
        if (mode==Locked) {
            if (game.target==9) return;
            // A valid, debounced local practice chord supplies the first
            // target directly. No trip to Blank or discarded first press.
            walkUp=false;
            mode=Play;
            lastInput=now;
            ++revision;
        }
        versus(now);
        if (playing && !game.running()) {
            endedAt=now;
            if (game.level<Game::levels && game.score>best[game.level]) {
                best[game.level]=game.score;
                // The fork is parked and PWM runs in hardware during the write.
                // If it fails, the score still lasts until power-off.
                io.storeBest(best);
            }
            lastInput=now;
            ++revision;
        }
        follow();
    }

    void feedback(char code, uint8_t value) {
        if (!muted || code=='G') io.sound(code,value);
    }
private:
    enum Mode { Locked, Confirm, Teach, Play, Fault };
    static constexpr uint8_t three=4, six=32, rightPair=three|six, four=27;
    IO& io;
    Mode mode=Locked;
    bool walkUp=false, resting=false;
    bool singleHold=false, ready=false, released=false, sampled=false, suppress=false, parking=false;
    uint8_t raw=0,control=0;
    uint32_t heldAt=0, rawAt=0, lastSeen=0, lastInput=0, lastStep=0, parkAt=0;
    uint16_t parkMs=0;
    Profile saved,draft;

    // Head to head. queued is set while this player waits for the other.
    bool queued=false, matched=false, joined=false;
    uint32_t nonce=0, match=0, matchAt=0, endedAt=0;

    uint8_t top() const { return link.linked ? Game::duel : Game::survival; }
    // Let the other chest hear the result before this one moves on.
    bool settled(uint32_t now) const { return !matched || now-endedAt>=1500; }
    static uint32_t combine(uint32_t a, uint32_t b) { return a==b ? 1 : a^b; }

    void go(uint32_t now) {
        matched=false;
        if (game.level!=Game::duel) { game.start(now); feedback('J',0); return; }
        if (!link.linked) { feedback('X',0); return; }
        nonce=io.randomSeedValue();
        queued=true;
        feedback('R',0);
    }
    void halt(uint32_t now) {
        resting=false;
        queued=matched=false;
        game.stop(now);
        io.sound('Q',0);
    }
    uint32_t lastInvite=0;
    bool invited=false;
    void network(uint32_t now) {
        if (mode==Fault) return;
        Packet mine;
        if (mode==Play) {
            mine.stage = queued ? Packet::Ready : matched ? Packet::Match : Packet::Idle;
            if (mine.stage) mine.nonce=nonce;
            if (matched) {
                mine.match=match;
                mine.turn=game.arrived;
                mine.life=game.lifeAfter;
                mine.lifeBefore=game.lifeBefore;
                mine.hits=game.hits;
            }
        }
        link.say(mine);
        const bool waitingBefore=link.near(now) && link.theirs.stage==Packet::Ready;
        const auto event=link.tick(now);
        // A request is only a sound. It cannot unlock, start play or move the fork.
        if (mode==Locked && link.internet && !waitingBefore && link.near(now) &&
            link.theirs.stage==Packet::Ready && (!invited || now-lastInvite>=30000)) {
            feedback('R',0);
            invited=true;
            lastInvite=now;
        }
        if (event!=Link<IO>::Nothing) {
            feedback(event==Link<IO>::Paired?'Y':'X',0);
            ++revision;
        }
    }
    void versus(uint32_t now) {
        const Packet& p=link.theirs;
        if (queued && link.near(now)) {
            const uint32_t both=combine(nonce,p.nonce);
            if (p.stage==Packet::Ready || (p.stage==Packet::Match && p.match==both)) {
                queued=joined=false;
                matched=true;
                match=both;
                matchAt=now;
                game.seed(match);
                game.start(now);
                ++revision;
            }
        }
        if (!matched || !game.running() || game.dancing()) return;
        const bool same = p.stage==Packet::Match && p.match==match;
        if (same) {
            joined=true;
            matchAt=link.theirsAt;
            // A chest can be one turn ahead, never two, as each waits here.
            if (p.turn==game.turn) game.rival(now,p.life);
            else if (p.turn==game.turn+1) game.rival(now,p.lifeBefore);
        }
        if ((joined && !same) || now-matchAt>=3000) {
            halt(now);          // The other player stopped or was unplugged.
            feedback('X',0);
            ++revision;
        }
    }

    bool holding(uint32_t now,uint8_t mask,uint32_t duration) const {
        return raw==mask && keys==mask && now-heldAt>=duration && now-rawAt>=duration;
    }
    void disarm() {
        io.detach();
        io.sound('Q',0);
        pulse=0;
        if (mode==Play || walkUp) resetGame();
        walkUp=resting=false;
        queued=matched=false;
        link.cancel();
        suppress=true;
        control=0;
        mode=Locked;
        parking=false;
        ++revision;
    }
    bool drive(uint16_t us) {
        if (us==pulse) return true;
        if (us < Profile::minPulse || us > Profile::maxPulse || !io.drive(us)) {
            fail();
            return false;
        }
        pulse=us;
        return true;
    }
    bool follow() { return drive(saved.stops[game.target]); }
    void resetGame() {
        const auto callback=game.event;
        const uint8_t difficulty=game.level;
        game=Game();
        game.event=callback;
        game.setLevel(difficulty);
    }
    void prepareGame() {
        resetGame();
        game.seed(io.randomSeedValue());
        for (int a=0;a<10;++a) for (int b=0;b<10;++b)
            game.travel[a][b]=saved.travelMs(a,b);
    }
    void enable(uint32_t now) {
        link.cancel();
        prepareGame();
        walkUp=false;
        mode=Play;
        suppress=parking=true;
        parkAt=lastInput=now;
        parkMs=uint16_t(3*saved.speed+saved.settle+100);
        ++revision;
        if (follow()) io.sound('Q',0);
    }
};
