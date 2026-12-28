// Public reference build. Read firmware/README.md before use.
// Use the supplied partition map. This build has a separate calibration store.
#if !defined(ARDUINO_ADAFRUIT_QTPY_ESP32S2)
#error "Choose Adafruit QT Py ESP32-S2 under Tools > Board."
#elif !defined(ARDUINO_PARTITION_min_spiffs)
#error "Choose Tools > Partition Scheme > Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)."
#endif

// Christmas Whack-a-Mole for Adafruit QT Py ESP32-S2, Arduino-ESP32 3.3.5.
// Upload with the servo plug AND external supply disconnected.
// Read firmware/README.md before powering a mechanism. No motion on boot is
// requested, but a servo can twitch at power-up even with its signal low.
#include "Board.h"
#include "Box.h"

Board board;
Box<Board> box(board);

void setup() {
    Serial.begin(115200);
    Profile profile;
    if (!board.begin(profile)) {
        box.fail();
        Serial.println("Setup failed. Check NVS, PWM and board selection.");
        return;
    }
    box.load(profile);
    board.loadBest(box.best);
    board.startNetwork(box.link);
    box.game.event=[](char code,uint8_t value) { box.feedback(code,value); };
    box.offerPractice();
    Serial.println("Send w or hold 3+6 for phone access. Release all buttons first.");
}

void loop() {
    // Read the USB password even before fitting the switches. This command
    // can only start Wi-Fi while locked and can never enable the servo.
    if (Serial.available() && Serial.read()=='w' && !strcmp(box.phase(),"locked")) {
        if (!board.openPhone()) Serial.println("Could not start phone access.");
    }
    box.tick(millis(),board.buttons());
    static uint8_t logged=0;
    if (logged!=box.keys) {
        logged=box.keys;
        if (!box.pulse && Serial) Serial.printf("Key mask 0x%02X\n",unsigned(logged));
    }
    board.phone.service(box,millis());
    board.tick(millis());
    delay(1);
}
