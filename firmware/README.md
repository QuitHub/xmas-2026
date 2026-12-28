# QT Py ESP32-S2

[ChristmasWhackAMole.ino](ChristmasWhackAMole/ChristmasWhackAMole.ino) and its headers form one Arduino sketch. This is a public reference build of the Wild Rally 2 software. The two physical boxes may have different software revisions.

## Build

| Setting | Value |
| --- | --- |
| Platform | Espressif Arduino-ESP32 3.3.5 |
| Board | Adafruit QT Py ESP32-S2 |
| USB CDC on boot | Enabled |
| USB DFU on boot | Disabled |
| Upload mode | Internal USB |
| Partition scheme | Minimal SPIFFS with OTA, 1.9 MB application |
| Partition table | Keep [partitions.csv](ChristmasWhackAMole/partitions.csv) with the sketch |

Run these from the repository root. The first uses C++17, Node.js and Python 3. The second uses Arduino CLI and the pinned core. Both stop before upload.

```sh
sh tests/check.sh
sh tests/compile-qtpy.sh
```

## Public configuration

Use a separate board for experiments. This build uses a different settings namespace, random access point label and update identifier. Original calibration and pairing records will not load. Changing the partition table can overwrite existing firmware and data.

- The phone panel runs locally. The board generates its own access details. Keep serial output and any labels private.
- The optional internet client has no configured server. The panel hides the internet form in this configuration. Relay infrastructure and commissioning material are excluded.
- The local updater is disabled in [Options.h](ChristmasWhackAMole/Options.h). Its file marker checks compatibility only. It does not authenticate a firmware image.
- [The browser prototypes](../simulator/) run independently. Their early artwork and level menus differ from the physical builds.

## Open setup

Disconnect external power and the servo before connecting the board for USB programming. Start with the motor disconnected. For a newly programmed board, use Serial Monitor at 115200 baud and send `w` with the box locked. Join the board’s own network using the locally printed details. Check the [pin map](../docs/pins.csv) and verify the switch positions on the actual control deck before [calibration](../docs/calibration.md).

## Controls

The pin map gives the rectangular deck layout. On the other deck the switches sit in different positions.

| Switch | Action |
| --- | --- |
| 1, 2, 4, 5 | The four corners. Adjacent pairs select edges. Either diagonal or all four selects the centre. |
| 3 | Change level between rounds |
| 6 | Start or stop a round |

After calibration, a normal boot with all buttons released offers practice. A local press starts movement. The starter levels are Corners (four catches), All nine (nine catches) and Slow (five seconds per target). The first two wait for a correct answer.
