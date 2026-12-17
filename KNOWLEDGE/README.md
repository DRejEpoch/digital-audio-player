# Knowledge base

What we've found out while building the player: measured facts, things that went wrong and why,
and the reference documents behind them. `DESIGN.md` says what we're building; this folder records
what we've *learned*, so the same question never has to be worked out twice.

| File | What's in it |
|---|---|
| [esp32-s3-devkitc-1.md](esp32-s3-devkitc-1.md) | The S3 board: chip details, ports, power path (why its USB socket gives no 5 V), header pins, flashing |
| [usb-host-ru3.md](usb-host-ru3.md) | Driving the RU3 over USB: power, cables, CC resistors, UAC drivers, bandwidth, test log |
| [esp32-original.md](esp32-original.md) | The original ESP32 prototype board and its quirks |
| [firmware.md](firmware.md) | Firmware measurements and pitfalls: decode load, stack, FPU, ESP-IDF build behaviour |
| [tooling.md](tooling.md) | Toolchain, editor (clangd), flashing errors and shell gotchas |
| [datasheets/](datasheets/README.md) | Saved datasheets and schematics, with sources |
| `images/` | Photos of our own hardware (board front and back) |

## How entries are written
- Every finding says **how we know**: *measured* (on our hardware, with the date), *datasheet* /
  *schematic* (with the file), or *source* (a web page, linked). Unverified beliefs are marked
  **unverified**.
- When a finding turns out wrong, correct it in place and say what changed; don't leave both.
- Dates are absolute (YYYY-MM-DD).
