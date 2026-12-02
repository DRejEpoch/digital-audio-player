#!/usr/bin/env bash
# Flash helper for the original ESP32 DevKit, whose auto-reset into download mode doesn't work.
# Before running: hold BOOT, tap EN, release BOOT. After flashing, press EN to run.
set -e
cd "$(dirname "$0")"
. ~/esp/esp-idf/export.sh >/dev/null
idf.py build
cd build
python -m esptool --chip esp32 -p "${PORT:-/dev/ttyUSB0}" -b "${BAUD:-115200}" \
  --before no_reset --after hard_reset write_flash @flash_args
