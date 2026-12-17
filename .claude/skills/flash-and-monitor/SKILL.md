---
name: flash-and-monitor
description: Build, flash and read logs from the ESP32-S3 (or the old original ESP32), and decode crash backtraces. Use whenever firmware must run on hardware to be verified, or the user asks to flash, run, test on the board, or check the serial output.
---

# Flash and monitor the board

The ESP32-S3 resets into download mode by itself, so flashing it needs no help from the user.
The old original ESP32 does need them (step 2b).

## 1. Build first
```sh
cd firmware && . ~/esp/esp-idf/export.sh >/dev/null 2>&1 && idf.py build 2>&1 | grep -E 'error|warning:|binary size|build complete'
```
Fix any error or warning before flashing. Check the target with
`grep '^CONFIG_IDF_TARGET=' firmware/sdkconfig`.

## 2. Find the board
```sh
ls /dev/ttyACM* /dev/ttyUSB* 2>/dev/null; lsusb | grep -iE 'espressif|303a|silicon labs|wch'
```
- `303a:1001 Espressif USB JTAG/serial` on `/dev/ttyACM0`: the S3's native USB port (GPIO19/20).
- A USB-UART bridge (CP210x / CH34x) on `/dev/ttyUSB0` or `/dev/ttyACM0`: the S3's **UART** port,
  or the old ESP32.
- Once the firmware runs USB host on GPIO19/20 (the RU3 link), the native port disappears: the user
  must move the cable to the **UART** port.

## 2b. Old original ESP32 only
Ask the user to hold **BOOT**, tap **EN**, release **BOOT**, then reply "ready". Then stop and
wait, and flash with `MANUAL_RESET=1 BAUD=115200` in front of the command below.

## 3. Flash
```sh
firmware/flash.sh 2>&1 | grep -E 'Chip is|verified|Hard reset|rror|Could not'
```
Set `PORT=` if more than one serial device is connected.
- Three "Hash of data verified" lines = success.
- `No serial data received`: the board isn't in download mode (old ESP32: ask again).
- `Input/output error` or `chip stopped responding`: check `journalctl -k -n 30 | grep -i usb`.
  `urb status: -71` is a physical USB problem: ask the user to replug (another cable or port).

## 4. Capture the log
```sh
~/.espressif/python_env/idf5.5_py3.14_env/bin/python tools/serial_capture.py -t 40 \
  -f 'dap:|player:|flac:|mp3:|sink_|esp_psram|E \(|W \(|Guru|overflow|Backtrace|rst:'
```
Choose `-t` to cover what you need to see (one playlist pass is ~36 s). The tool picks the first
serial port (`-p` to override) and resets the board first, so the log starts at boot.

## 5. If it crashed
A boot loop with `Guru Meditation Error` or `Backtrace:` means a crash. Decode the addresses with
the toolchain for the target (`xtensa-esp32s3-elf-` or, for the old board, `xtensa-esp32-elf-`):
```sh
. ~/esp/esp-idf/export.sh >/dev/null 2>&1 && xtensa-esp32s3-elf-addr2line -pfiaC -e firmware/build/dap.elf <addr> <addr> ...
```
The crash site may only be a symptom: check stack sizes (minimp3 needs ~16 KB) and look for
`stack overflow` in the log.

## 6. Report
Report what the log shows (track formats, decode %, peak/RMS from `sink_null`, heap, stack
headroom, errors) in a short table. Compare against previous runs: free heap must stay flat
across passes (no leak).
