#!/usr/bin/env bash
# Build and flash the firmware.
#
# Environment:
#   PORT          serial port (default: first /dev/ttyACM* or /dev/ttyUSB* found)
#   BAUD          flash baud rate (default 460800; ignored by the S3's native USB port)
#   MANUAL_RESET  set to 1 for the original ESP32 DevKit, whose auto-reset doesn't work.
#                 Before running: hold BOOT, tap EN, release BOOT. Use BAUD=115200 with it.
set -e
cd "$(dirname "$0")"
. ~/esp/esp-idf/export.sh >/dev/null
idf.py build
cd build

if [ -z "$PORT" ]; then
    PORT=$(ls /dev/ttyACM* /dev/ttyUSB* 2>/dev/null | head -n1)
    [ -n "$PORT" ] || { echo "no serial port found; set PORT" >&2; exit 1; }
fi
before=default_reset
[ "${MANUAL_RESET:-0}" = 1 ] && before=no_reset

# flasher_args.json pins the chip type the build was made for, so esptool refuses a mismatch.
chip=$(python -c 'import json; print(json.load(open("flasher_args.json"))["extra_esptool_args"]["chip"])')
python -m esptool --chip "$chip" -p "$PORT" -b "${BAUD:-460800}" \
    --before "$before" --after hard_reset write_flash @flash_args
