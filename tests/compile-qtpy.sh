#!/bin/sh
# From xmas-2026 run  sh tests/compile-qtpy.sh
# Clean compile of the game. No board, port, Wi-Fi or upload required.
#
# One-time setup if you need Arduino CLI or the pinned Espressif platform
# https://docs.arduino.cc/arduino-cli/installation/
# On macOS with Homebrew run  brew install arduino-cli
# Installing a different core version may replace the one used by your IDE.
# Run these commands yourself, once, in the CLI environment you intend to use.
#
#   index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
#   arduino-cli core update-index --additional-urls "$index"
#   arduino-cli core install esp32:esp32@3.3.5 --additional-urls "$index"
#
# Board options match the Adafruit QT Py ESP32-S2 on Arduino-ESP32 3.3.5.
# Internal USB, USB CDC enabled, USB DFU disabled, Minimal SPIFFS with OTA.
# https://github.com/espressif/arduino-esp32/blob/3.3.5/boards.txt
set -eu
CDPATH='' cd "$(dirname "$0")/.."

if ! command -v arduino-cli >/dev/null 2>&1; then
    echo 'Install Arduino CLI first. See the setup notes in tests/compile-qtpy.sh.' >&2
    exit 127
fi

index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
cores=$(arduino-cli core list --no-color --additional-urls "$index")
version=$(printf '%s\n' "$cores" | awk '$1 == "esp32:esp32" {print $2; exit}')
if [ "$version" != '3.3.5' ]; then
    echo "Expected esp32:esp32@3.3.5, found ${version:-no installed core}." >&2
    echo 'See the setup notes in tests/compile-qtpy.sh.' >&2
    exit 1
fi

board='esp32:esp32:adafruit_qtpy_esp32s2:CDCOnBoot=cdc,UploadMode=cdc,DFUOnBoot=default,PartitionScheme=min_spiffs'
echo "Compiling Christmas Whack-a-Mole for $board on core $version"
arduino-cli compile --clean --additional-urls "$index" --fqbn "$board" firmware/ChristmasWhackAMole
echo 'Game compiled. Physical tests are still required.'
