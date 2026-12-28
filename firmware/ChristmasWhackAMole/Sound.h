#pragma once
#include <Arduino.h>

// A short pattern can be interrupted by the next input. No note ever sleeps
// the game loop. Channel 2 is independent of the servo (channel 0).
class Sound {
    struct Note { uint16_t hz, ms; };
    Note notes[24]{};
    uint8_t used=0, next=0;
    uint32_t at=0;
    bool enabled=false;
    void add(uint16_t hz, uint16_t ms) {
        if (used<24) notes[used++]={hz,ms};
    }
    void count(unsigned n, uint16_t hz) {
        for (unsigned i=0;i<n && used<23;++i) { add(hz,75); add(0,85); }
    }
    // Little pitch slides made on the piezo. Each point is scheduled by
    // tick(), so a new catch or cue can always interrupt the previous sound.
    void slide(int from,int to,unsigned steps,uint16_t ms) {
        for (int i=0;i<int(steps);++i)
            add(uint16_t(from+(to-from)*i/(int(steps)-1)),ms);
    }
    void pop(int pitch) {
        slide(pitch,pitch*2,5,10);
        add(0,26);
    }
    void peek(uint8_t window) {
        if (window>=9) return;
        const int p=680+(window%3)*185;
        switch (window/3) {
            case 0: pop(p); pop(p+320); break;                // water bubbles
            case 1: slide(p,p+940,7,9); slide(p+940,p,7,10); break; // ghost
            default: slide(p+420,p-230,6,8); add(0,28); pop(p); break; // bounce
        }
    }
public:
    bool begin() {
        enabled=ledcAttachChannel(SCK,2000,8,2);
        return enabled && ledcWrite(SCK,0);
    }
    void play(char code, uint8_t value) {
        if (!enabled) return;
        ledcWrite(SCK,0);
        used=next=0;
        switch(code) {
            case 'K': count(value,2110); break;       // Locked, input test
            case 'L':                                 // One separate pip per level
                for (unsigned i=0;i<value && i<9;++i) { add(1250+i*100,76); add(0,78); }
                break;
            case 'A': slide(620,1780,8,13); add(0,42); pop(1140); break;
            case 'J': pop(620); pop(880); pop(1210); break;
            case 'P': peek(value); break;
            case 'G': add(3250,72); break;            // Only the GO cue survives quiet mode
            case 'H': pop(740+int(value%3)*120); slide(1400,2690,7,10); break;
            case 'T': slide(800,590,4,11); slide(590,1150,5,13); break; // try again
            case 'M': slide(1480,550,9,13); slide(550,770,5,12); break;
            case 'S': add(1568,70); add(0,50); add(2093,95); break;
            case 'X': add(520,300); break;
            case 'R': add(1319,80); add(0,60); add(1319,80); break;  // Ready, waiting
            case 'Y': add(1047,80); add(1568,80); add(0,60); add(1047,80); add(1568,160); break; // Paired
            case 'B':                                 // Lost a life. One beep per life left
                slide(1250,480,9,18); add(0,140); count(value,2350);
                break;
            case 'D': for (int i=0;i<3;++i) { add(1175,70); add(1760,70); } break; // Sudden death
            case 'Z': add(1047,160); add(880,160); add(659,380); break; // Lost the match
            case 'V':                                 // Won the match
            case 'W':                                 // Perfect round
                pop(640); pop(895); pop(1180);
                slide(1550,2840,6,24);
                break;
            case 'E':
                // A falling pair for zero. Count catches in fives and ones.
                if (!value) { add(1070,180); add(600,250); break; }
                if (value>=35) { add(1047,90); add(1568,90); add(2093,200); break; }
                count(value/5,1070); add(0,160); count(value%5,2350);
                break;
            default: break;                           // 'Q' clears the queue
        }
        at=millis();
        tick(at);
    }
    void tick(uint32_t now) {
        if (!enabled || !used || int32_t(now-at)<0) return;
        if (next==used) { ledcWrite(SCK,0); used=0; return; }
        Note n=notes[next++];
        if (n.hz) ledcWriteTone(SCK,n.hz);
        else ledcWrite(SCK,0);
        at=now+n.ms;
    }
};
