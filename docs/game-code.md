# Follow a press

In [the sketch](../firmware/ChristmasWhackAMole/ChristmasWhackAMole.ino), Arduino runs `setup()` once and `loop()` repeatedly. Each pass samples switches, advances the game, handles phone requests and services sound. No move blocks the loop.

1. Press all four left buttons. [Board](../firmware/ChristmasWhackAMole/Board.h) reads the active-low switches as bits 0, 1, 3 and 4. Together they give `0x1B`.
2. [Box](../firmware/ChristmasWhackAMole/Box.h) waits for 14 ms of stable input. It handles the right pair separately and packs the other four bits into `0x0F`.
3. [Game](../firmware/ChristmasWhackAMole/Game.h) combines fresh presses. Mask 15 selects index 4, the centre. Masks 6 and 9 are diagonal shortcuts. Three keys miss. A *target* of 9 means Blank.
4. In practice the face stays visible for the next experiment. In a round the last distinct press sets reaction time. Holding a key never repeats it.
5. The box sends the measured pulse from `stops[4]`. [Profile](../firmware/ChristmasWhackAMole/Profile.h) estimates when motion will finish from angular distance and the saved timing. There is no position sensor.

On timed levels the first press opens the combination window. The second can shorten it. Further presses never extend it, and the turn deadline always wins.

| Level | Turn | From first press | From second |
| --- | --- | --- | --- |
| Slow | 5,000 ms | 500 ms | 220 ms |
| Gentle | 1,800 ms | 340 ms | 100 ms |
| Quick | 1,300–960 ms | 280 ms | 90 ms |
| Arcade | 880–560 ms | 230 ms | 85 ms |
| Expert | 460–290 ms | 150 ms | 65 ms |
| Survival | 540–95 ms | 140 ms | 55 ms |
| Head to head | 1,800–300 ms | 340 ms | 100 ms |

[Phone](../firmware/ChristmasWhackAMole/Phone.h) serves [the control page](../firmware/ChristmasWhackAMole/Panel.h) from flash. A separate task exchanges copies of commands and snapshots with the loop. Only the loop controls the motor. The box owns its fixed-size saved and draft profiles. Calibration, local access details and the best score for each level persist in flash. A best score is written only when beaten.

**Corners** waits for one correct button per corner, four catches in total. **All nine** also has no timeout and accepts a sequence of taps. **Slow** allows five seconds per target. The earlier browser prototypes predate these three levels.

## Two chests

[Radio](../firmware/ChristmasWhackAMole/Radio.h) sends short messages directly between the boards with ESP-NOW on channel 1. [Link](../firmware/ChristmasWhackAMole/Link.h) handles pairing and remembers the partner in flash. A paired chest keeps its radio on, so it uses more power. Both chests need the same firmware.

Neither chest is in charge. Each ready tap makes a random number. Both chests combine the two into one seed, so they draw the same windows in the same order. After every turn each chest parks its fork, reports its lives and waits for the other. That keeps them in step despite lost messages. Each chest judges its own player from its own chirp, so radio delay never costs anyone a catch.

If one chest stops, locks or goes quiet for three seconds, the other ends the match without a winner. A match can only start on a chest that someone has woken by hand. The nearby ESP-NOW messages are unencrypted.
