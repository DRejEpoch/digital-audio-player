---
name: flash-and-monitor
description: Build, flash and read logs from the ESP32 board on /dev/ttyUSB0, and decode crash backtraces. Use whenever firmware must run on hardware to be verified, or the user asks to flash, run, test on the board, or check the serial output.
---

# Flash and monitor the ESP32

The bench board can't enter download mode by itself, so every flash needs the user.

## 1. Build first
```sh
cd firmware && . ~/esp/esp-idf/export.sh >/dev/null 2>&1 && idf.py build 2>&1 | grep -E 'error|warning:|binary size|build complete'
```
Fix any error or warning before asking the user to touch the board.

## 2. Ask the user to enter download mode
Say exactly: hold **BOOT**, tap **EN**, release **BOOT**, then reply "ready". Then stop and wait.

## 3. Flash
```sh
firmware/flash.sh 2>&1 | grep -E 'Chip is|verified|Hard reset|rror|Could not'
```
- Three "Hash of data verified" lines = success.
- `No serial data received`: the board isn't in download mode; ask again.
- `Input/output error` or `chip stopped responding`: check `journalctl -k -n 30 | grep -i usb`.
  `urb status: -71` is a physical USB problem: ask the user to replug (another cable or port), then
  re-enter download mode.

## 4. Capture the log
```sh
~/.espressif/python_env/idf5.5_py3.14_env/bin/python tools/serial_capture.py -t 40 \
  -f 'dap:|player:|flac:|mp3:|sink_dac|E \(|W \(|Guru|overflow|Backtrace'
```
Choose `-t` to cover what you need to see (one playlist pass is ~36 s). The tool resets the board
first, so the log starts at boot.

## 5. If it crashed
A boot loop with `Guru Meditation Error` or `Backtrace:` means a crash. Decode the addresses:
```sh
. ~/esp/esp-idf/export.sh >/dev/null 2>&1 && xtensa-esp32-elf-addr2line -pfiaC -e firmware/build/dap.elf <addr> <addr> ...
```
The crash site may only be a symptom: check stack sizes (minimp3 needs ~16 KB) and look for
`stack overflow` in the log.

## 6. Report
Report what the log shows (track formats, decode %, heap, stack headroom, errors) in a short table.
Compare against previous runs: free heap must stay flat across passes (no leak).
