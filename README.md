# Christmas Whack-a-Mole

<!-- This section is for the maker to write. Keep both story markers in place. See EDITING.md. -->
<!-- story:start -->

<!-- story:end -->

## Hardware

Two folding games, December 2026. Each has one servo, a three-armed fork, nine windows and six switches.

| Physical build | Construction details |
| --- | --- |
| White case | Reused MacBook Pro box and accessory tray, foam board deck, clear washers under the small buttons, plywood behind the USB-C socket |
| Smaller case | Plywood deck, clear front cover and buttons positioned to nest in the lid openings when closed |

## Project files

| Part | Files |
| --- | --- |
| Mechanism | [Interactive drawing](index.html) · [Early A4 patterns](docs/patterns.pdf) |
| Electronics | [QT Py ESP32-S2 pin map](docs/pins.csv) · [Calibration](docs/calibration.md) |
| Game | [Arduino sketch](firmware/ChristmasWhackAMole/) · [Build notes](firmware/README.md) · [Button logic](docs/game-code.md) |
| Phone | [Wild Rally 2 score and setup page](firmware/ChristmasWhackAMole/Panel.h) |
| Prototypes | [Solo](simulator/index.html) · [Two players](simulator/duel.html) |
| Checks | [Host tests](tests/check.sh) · [Board compilation](tests/compile-qtpy.sh) |

Open `index.html` from a downloaded copy to explore the mechanism. The browser games and paper patterns are earlier design studies. The two finished cases used different layouts.

**Public build.** Based on the Wild Rally 2 source from 28 December. Four Corners waits for four correct catches. The reference firmware uses fresh settings. Internet play and phone uploads are off by default. Keep it separate from the original devices.

**AI assistance.** Planning, drawings, software, tests, technical references, repository preparation and the interactive page involved AI.

[Editing the project page](EDITING.md)
