# DIY Digital Audio Player

An ESP32-S3 based music player in a 3D-printed L-shaped case that docks a Cayin RU3 USB-C DAC/amp.
See [DESIGN.md](DESIGN.md) for specs, layout, wiring and roadmap.

## Layout

| Path | What |
|---|---|
| `DESIGN.md` | Hardware design, parts list, case layout, roadmap |
| `firmware/` | ESP-IDF firmware |
| `KNOWLEDGE/` | Findings and learnings (measured facts, pitfalls), plus saved datasheets and schematics |

## Firmware

Requires ESP-IDF v5.5.x installed at `~/esp/esp-idf`.

```sh
cd firmware
. ~/esp/esp-idf/export.sh
idf.py build                 # targets the ESP32-S3 by default
./flash.sh                   # finds the port and resets the board itself
idf.py -p /dev/ttyACM0 monitor
```

Current stage: the ESP32-S3 decodes embedded MP3/FLAC clips in a loop through a silent "null"
sink that keeps real-time pace and logs each track's level, until the RU3 USB sink exists. The
BOOT button toggles play/pause.

The original ESP32 still works, with audio from its built-in DAC (GPIO25/26):
`idf.py set-target esp32`, then `MANUAL_RESET=1 BAUD=115200 ./flash.sh` after holding BOOT,
tapping EN and releasing BOOT.

## Development

| | |
|---|---|
| Code style | ESP-IDF style + Doxygen comments, enforced by `.clang-format` / `.clang-tidy`. Full rules in `.claude/CLAUDE.md`. |
| Format | `tools/format.sh` (`--check` to verify only) |
| Lint | `tools/lint.sh`: clang-format check + clang-tidy; any warning fails |
| Serial log | `~/.espressif/python_env/idf5.5_py3.14_env/bin/python tools/serial_capture.py -t 30` |
| Symbol navigation | clangd. Every build writes `firmware/build/clangd/compile_commands.json` (project + ESP-IDF sources), which `.clangd` points clangd at. Build once after cloning. |
| Editor | `.editorconfig` for whitespace and encoding |
| Claude Code | `.claude/`: project instructions (`CLAUDE.md`) and skills: `verify`, `flash-and-monitor`, `add-audio-format` |

Vendored third-party code (`firmware/components/minimp3`, `firmware/components/dr_flac`) is excluded
from formatting and linting.

### Symbol navigation (clangd) instead of ctags/cscope

Any editor with an LSP client works. For Neovim with LazyVim: enable the `lang.clangd` extra
(`:LazyExtras`), and if Mason can't install clangd, set `servers.clangd.mason = false` to use the
system one. Then:

| cscope / ctags | LazyVim (clangd) |
|---|---|
| jump to definition (`Ctrl-]`) | `gd`, back with `Ctrl-o` |
| find callers / references (`:cs find c` / `s`) | `gr` |
| find symbol (`:cs find g`) | `<leader>sS` (workspace), `<leader>ss` (this file) |
| switch .c / .h | `<leader>ch` |
| call hierarchy | `:lua vim.lsp.buf.incoming_calls()` / `outgoing_calls()` |
| type info / docs | `K` (shows the Doxygen comments) |
| rename everywhere | `<leader>cr` |

clangd indexes in the background (cached in `.cache/clangd`, git-ignored). Navigation into ESP-IDF
implementations works once the first index pass finishes.
