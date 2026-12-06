# DIY Digital Audio Player

An ESP32-S3 based music player in a 3D-printed L-shaped case that docks a Cayin RU3 USB-C DAC/amp.
See [DESIGN.md](DESIGN.md) for specs, layout, wiring and roadmap.

## Layout

| Path | What |
|---|---|
| `DESIGN.md` | Hardware design, parts list, case layout, roadmap |
| `firmware/` | ESP-IDF firmware |

## Firmware

Requires ESP-IDF v5.5.x installed at `~/esp/esp-idf`.

```sh
cd firmware
. ~/esp/esp-idf/export.sh
idf.py set-target esp32      # esp32s3 for the final board
idf.py build
./flash.sh                   # original ESP32 DevKit: hold BOOT, tap EN, release BOOT first
idf.py -p /dev/ttyUSB0 monitor
```

Current stage: original ESP32 prototype playing a test scale through the built-in DAC (GPIO25/26).
The BOOT button toggles play/pause.

## Development

| | |
|---|---|
| Code style | ESP-IDF style + Doxygen comments, enforced by `.clang-format` / `.clang-tidy`. Full rules in `.claude/CLAUDE.md`. |
| Format | `tools/format.sh` (`--check` to verify only) |
| Lint | `tools/lint.sh`: clang-format check + clang-tidy; any warning fails |
| Serial log | `~/.espressif/python_env/idf5.5_py3.14_env/bin/python tools/serial_capture.py -t 30` |
| Editor | `.editorconfig`; clangd uses the clang-compatible compile database from `tools/lint.sh` (`.clangd`) |
| Claude Code | `.claude/`: project instructions (`CLAUDE.md`) and skills: `verify`, `flash-and-monitor`, `add-audio-format` |

Vendored third-party code (`firmware/components/minimp3`, `firmware/components/dr_flac`) is excluded
from formatting and linting.
