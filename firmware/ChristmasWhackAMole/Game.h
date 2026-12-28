#pragma once
#include <stdint.h>

// One update per loop, with a debounced four-bit mask in Q W A S order.
// Window numbers here are 0..8 in reading order. 9 hides all three faces.
// The caller drives the servo when target changes. Each travel entry includes
// settling. Start each game with the physical fork already parked at blank.
class Game {
public:
    // Menu order is also the number of level beeps minus one.
    enum Level : uint8_t {
        corners, allNine, slow, gentle, quick, arcade, expert, survival, duel
    };
    static constexpr uint8_t levels = duel, turns = 18;
    bool untimed() const { return level == corners || level == allNine; }
    bool awaitingLearner() const { return untimed() && stage==Live; }
    uint8_t roundSize() const { return level == corners ? 4 : level <= slow ? 9 : turns; }
    uint8_t level = 0, target = 9, hits = 0, life = 3;
    uint16_t turn = 0, arrived = 0;
    // Lives as this turn and the one before it ended, for the other chest.
    // Sudden death restores life but never rewrites these.
    uint8_t lifeAfter = 3, lifeBefore = 3;
    bool won = false;
    uint32_t score = 0;
    uint16_t travel[10][10] = {};
    void (*event)(char code, uint8_t value) = nullptr;

    void seed(uint32_t value) { rng = value ? value : 1; }
    bool running() const { return stage != Menu && stage != End; }
    bool syncing() const { return stage == Sync; }
    bool dancing() const { return stage == Dance; }
    bool moving() const { return moveMs != 0; }

    const char* phase() const {
        static const char* const labels[] = {
            "menu", "home", "wait", "bait", "feint", "aim", "live", "hold", "back", "sync", "dance", "end"
        };
        return labels[stage];
    }

    void setLevel(uint8_t value) {
        if (!running() && value <= duel) level = value;
    }

    void start(uint32_t now) {
        if (running()) return;
        resetRound();
        refreshMotion(now);
        stage = Home;
        parkForStart(now); // Finish any practice move before returning to blank.
    }

    void stop(uint32_t now) {
        resetRound();
        stage = Menu;
        refreshMotion(now);
        moveTo(now, 9);
    }

    // Head to head only. Both chests call this once each knows how the other
    // ended the same turn. The shared seed keeps every later draw identical.
    void rival(uint32_t now, uint8_t theirLife) {
        if (stage != Sync) return;
        if (!life && !theirLife) {
            life = 1;                  // Out together, so one more life each.
            emit('D', 1);
            enter(Wait, now, 900 + draw(260));
        } else if (!life) {
            stage = End;
            emit('Z', 0);
        } else if (!theirLife) {
            won = true;
            step = 0;
            stage = Dance;
            emit('V', 0);
        } else {
            enter(Wait, now, 350 + draw(260));
        }
    }

    void tick(uint32_t now, uint8_t keys, bool deferPractice=false) {
        keys &= 15;
        const uint8_t pressed = keys & ~held;
        held = keys;
        refreshMotion(now);

        // A delayed tick never backdates a command or steals the player's
        // response time. There is at most one destination change per tick.
        if (!running()) {
            if (chord && now - firstAt >= graceMs && !moving() && !deferPractice) {
                const uint8_t window = decode(chord);
                chord = 0;
                if (window < 9) {
                    stage = Menu;
                    moveTo(now, window);
                    emit('P', window);
                }
            }
            if (!chord || now - firstAt < graceMs) collect(now, pressed);
            return;
        }

        switch (stage) {
        case Home:
            parkForStart(now);
            break;
        case Wait:
            if (now - since >= duration) chooseTarget(now);
            break;
        case Bait:
            if (!moving()) enter(Feint, now, 110 + draw(100));
            break;
        case Feint:
            if (now - since >= duration) {
                moveTo(now, answer);
                stage = Aim;
            }
            break;
        case Aim:
            if (!moving()) {
                enter(Live, now, budget());
                emit('G', answer);
            }
            break;
        case Live:
            if (untimed()) break;
            // Honour an answer that arrived before the deadline even when
            // its chord window closes afterwards. Never add a late key.
            if (now - since >= duration || (chord && now - firstAt >= graceMs))
                finish(now, chord && decode(chord) == answer);
            break;
        case Hold:
            if (!moving() && now - since >= duration) {
                moveTo(now, 9);
                stage = Back;
            }
            break;
        case Back:
            if (!moving() && level == duel) {
                // Report in only now, with the beeps done and the fork parked.
                stage = Sync;
                arrived = turn;
                lifeBefore = lifeAfter;
                lifeAfter = life;
            } else if (!moving()) {
                if (level == survival ? life == 0 : turn >= roundSize()) {
                    stage = End;
                    // W is a perfect round. Survival has no perfect score.
                    emit(level != survival && hits == roundSize() ? 'W' : 'E', hits);
                } else {
                    static const uint16_t base[] = {800,750,700,350,270,200,115,100};
                    static const uint16_t span[] = {180,200,200,260,260,260,285,305};
                    enter(Wait, now, base[level] + draw(span[level]));
                }
            }
            break;
        case Dance: {
            // The winner's face sweeps the windows, then hides.
            static const uint8_t steps[] = {6,8,2,8,6,4,5,4,5,9};
            if (moving()) break;
            if (step < sizeof steps) moveTo(now, steps[step++]);
            else stage = End;
            break;
        }
        default:
            break;
        }
        if (stage == Live) {
            if (untimed()) learn(now, keys, pressed);
            else collect(now, pressed);
        } else if (pressed && (level == expert || level == survival) && (stage == Aim || stage == Bait || stage == Feint))
            finish(now, false);
    }

private:
    enum Stage { Menu, Home, Wait, Bait, Feint, Aim, Live, Hold, Back, Sync, Dance, End };
    Stage stage = Menu;
    uint32_t rng = 1, since = 0, movingSince = 0, moveMs = 0, firstAt = 0;
    uint16_t duration = 0, graceMs = 0, reaction = 0;
    uint8_t held = 0, chord = 0, streak = 0, answer = 9, bag[9] = {}, left = 0, step = 0;

    void resetRound() {
        score = 0;
        life = lifeAfter = lifeBefore = 3;
        won = false;
        arrived = 0;
        hits = turn = streak = chord = left = 0;
        answer = 9;
        // Keep held so a long press cannot become a fresh tap on restart.
    }

    void emit(char code, uint8_t value) const {
        if (event) event(code, value);
    }

    void enter(Stage next, uint32_t now, uint16_t ms) {
        stage = next;
        since = now;
        duration = ms;
    }

    void refreshMotion(uint32_t now) {
        if (now - movingSince >= moveMs) moveMs = 0;
    }

    void moveTo(uint32_t now, uint8_t to) {
        if (to == target) return;
        // Only stop() can interrupt a move. Allow for its remaining travel.
        const uint32_t remaining = moving() ? moveMs - (now - movingSince) : 0;
        moveMs = remaining + travel[target][to];
        movingSince = now;
        target = to;
    }

    void parkForStart(uint32_t now) {
        if (!moving()) moveTo(now, 9);
        if (!moving()) enter(Wait, now, 550);
    }

    static uint8_t decode(uint8_t mask) {
        // Either diagonal (6 or 9) or all four (15) selects the centre.
        // A result of 9 means no valid answer, including every three-key chord.
        static const uint8_t window[] = {9,0,2,1,6,3,4,9,8,4,5,9,7,9,9,4};
        return window[mask];
    }

    // The first two games have no deadline or penalty. A correct answer
    // lands instantly. On All nine, add fingers at leisure while holding
    // the first, or tap in succession. A wrong guess never moves the face.
    void learn(uint32_t now, uint8_t keys, uint8_t pressed) {
        if (level == corners) {
            if (pressed) {
                if (decode(keys) == answer) finish(now, true);
                else emit('T', answer);
            }
            return;
        }
        if (chord && !keys && now-firstAt >= 800) {
            chord = 0;
            emit('T',answer);
        }
        if (!pressed) return;
        // Recover even if a loop tick was delayed between separate taps.
        if (now-firstAt >= 800) chord = 0;
        firstAt = now;
        chord |= keys;
        if (decode(keys) == answer || decode(chord) == answer) finish(now,true);
    }

    void collect(uint32_t now, uint8_t pressed) {
        pressed &= ~chord;
        if (!pressed) return;
        if (!chord) {
            static const uint16_t grace[] = {200,340,500,340,280,230,150,140,340};
            firstAt = now;
            graceMs = grace[level];
        }
        chord |= pressed;
        if (stage == Live) reaction = uint16_t(now - since);
        // Let the rest of a four-finger press land. The first pair can
        // shorten the original window. More keys can never extend it.
        static const uint8_t tail[] = {140,180,220,100,90,85,65,55,100};
        const uint32_t end = now - firstAt + tail[level];
        if ((chord & (chord - 1)) && end < graceMs)
            graceMs = uint16_t(end);
    }

    uint16_t budget() const {
        switch (level) {
        case corners: case allNine: return 0;
        case slow: return 5000;
        case gentle: return 1800;
        case quick: return turn < 17 ? uint16_t(1300 - 20 * turn) : 960;
        case arcade: return turn < 16 ? uint16_t(880 - 20 * turn) : 560;
        case expert: return turn < 17 ? uint16_t(460 - 10 * turn) : 290;
        case duel: return turn < 44 ? uint16_t(1800 - 30 * turn) :
                          turn < 86 ? uint16_t(510 - 5 * (turn - 44)) : 300;
        default:
            if (turn < 23) return uint16_t(540 - 16 * turn);
            return turn < 43 ? uint16_t(172 - 4 * (turn - 23)) : 95;
        }
    }

    // Reproducible xorshift32 for shuffling the game, seeded by the caller.
    uint16_t draw(uint16_t count) {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return uint16_t(rng % count);
    }

    void chooseTarget(uint32_t now) {
        // Draw without replacement. Exclude the last window at a bag boundary.
        if (!left && level == corners) {
            // One tour, a single physical button per target.
            bag[0]=0; bag[1]=2; bag[2]=6; bag[3]=8;
            left=4;
        }
        if (!left) {
            for (uint8_t i = 0; i < 9; ++i) bag[i] = i;
            if (answer < 9) {
                bag[answer] = 8;
                bag[8] = answer;
            }
            left = 9;
        }
        const auto pick = draw(left == 9 && answer < 9 ? 8 : left);
        answer = bag[pick];
        bag[pick] = bag[--left];
        stage = Aim;
        if (level == survival && turn && draw(10) < 3) {
            // Choose a false stop at least 28 degrees away in the drawing.
            static const int8_t angle[] = {26,44,62,-47,-17,13,-62,-32,-2};
            uint8_t options[9], count = 0;
            for (uint8_t i = 0; i < 9; ++i) {
                const int diff = angle[i] - angle[answer];
                if (diff >= 28 || diff <= -28) options[count++] = i;
            }
            if (count) {
                moveTo(now, options[draw(count)]);
                stage = Bait;
                return;
            }
        }
        moveTo(now, answer);
    }

    void finish(uint32_t now, bool caught) {
        if (caught) {
            // No speed bonus on the two untimed levels.
            const uint32_t bonus = untimed() ? 0 : (100u * (duration - reaction) + duration / 2) / duration;
            score += 100 + bonus + 5 * streak;
            if (streak < 10) ++streak;
            if (hits < 255) ++hits;
        } else {
            streak = 0;
            if (level == survival || level == duel) --life;
        }
        if (turn < 65535) ++turn;
        chord = 0;
        // Leave room for the buzz and a beep per life left.
        enter(Hold, now, level <= slow ? 600 : caught ? 155 : level == duel ? 1000 : 345);
        if (!caught && level == duel) emit('B', life);
        else emit(caught ? 'H' : 'M', answer);
    }
};
