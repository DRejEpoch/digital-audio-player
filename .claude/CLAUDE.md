# DIY Digital Audio Player

ESP32-S3 music player in a 3D-printed case that docks a Cayin RU3 USB-C DAC/amp. The ESP32 reads
music, decodes it and streams PCM to the RU3 over USB audio. Hardware design, parts, wiring and
roadmap: `DESIGN.md`.

## Current state
- **Board on the bench:** original ESP32 (ESP32-D0WD-V3, 8 MB flash) on `/dev/ttyUSB0` via CP2102N.
  It has **no USB host**, so it prototypes everything except the RU3 link. Audio goes out of the
  built-in 8-bit DAC (GPIO25/26).
- **Target:** ESP32-S3-DevKitC-1 N8R8 (ordered), RU3 wired to GPIO19 (D-) / GPIO20 (D+).
- **Firmware:** plays embedded MP3/FLAC test clips in a loop (`firmware/main/assets/`). SD card,
  USB audio sink and UI are next.

## Layout
| Path | What |
|---|---|
| `firmware/main/` | Project code: `main.c`, `player.*`, `decoder.*`, `dec_*.c`, `audio_sink*`, `tone.*` |
| `firmware/components/{minimp3,dr_flac}/` | **Vendored** single-header decoders: never edit the headers |
| `firmware/partitions.csv`, `sdkconfig.defaults` | 3 MB app slot; build config (delete `sdkconfig` to re-apply defaults) |
| `tools/` | `format.sh`, `lint.sh`, `clang_tidy_db.py`, `serial_capture.py` |
| `firmware/flash.sh` | Flash helper for the manual-reset board |

## Architecture
`player_play()` picks a `decoder_t` by magic bytes (`decoder_find()`), opens the `audio_sink_t` at
the track's sample rate, then loops decoder `read()` → sink `write()`. Everything between them is
**interleaved stereo int16**. The sink's blocking `write()` paces playback. New formats implement
`decoder_t`; new outputs (the RU3 USB sink) implement `audio_sink_t`.

## Commands
ESP-IDF v5.5.6 lives in `~/esp/esp-idf`. Source it in the same command: `. ~/esp/esp-idf/export.sh >/dev/null 2>&1 && ...`
- Build: `cd firmware && idf.py build`
- Format: `tools/format.sh` (check only: `--check`)
- Lint: `tools/lint.sh` (clang-format check + clang-tidy, warnings fail)
- Flash + logs: see the `flash-and-monitor` skill. **Flashing needs the user** to press buttons.

## Code style
ESP-IDF style, enforced by `.clang-format` and `.clang-tidy`; run `tools/lint.sh` before
finishing. Rules the tools can't fully enforce:
- **Naming:** `snake_case`; `UPPER_CASE` macros; types end in `_t`; file-static globals start
  with `s_`; each file's log tag is `static const char *TAG`; public functions are prefixed with
  their module (`player_`, `decoder_`, `audio_sink_`).
- **Braces** on every `if`/`for`/`while` body. Function braces on their own line.
- **Errors:** return `esp_err_t`; log with `ESP_LOGE` where the error is detected; release
  anything acquired before returning an error.
- **Memory:** no allocation in the audio loop. Large buffers are `static`, not on the stack.
- **Includes:** own header, then `<C library>`, then FreeRTOS/ESP-IDF, then project/third-party,
  each group separated by a blank line.

## Documentation
Doxygen, written to explain *why* and contracts, not to restate code:
- Every file starts with `/** @file name @brief ... */`, plus detail if the file needs it.
- Public functions and types in headers: `@brief`, `@param`, `@return` (document the error codes).
- Static functions in `.c` files: a doc comment only when the behaviour isn't obvious.
- Struct members and file-static variables: trailing `/**< ... */` when the meaning isn't obvious.
- Use `@warning` for hazards (e.g. stack usage) and `@todo` for planned work.
- Don't comment what the code already says.

## Gotchas (learned the hard way)
- **minimp3 uses ~16 KB of stack per decode call.** The player task has 24 KB; an 8 KB stack
  overflowed and crashed in the UART driver. `CONFIG_FREERTOS_WATCHPOINT_END_OF_STACK` now
  catches overflows cleanly.
- **The board's auto-reset into download mode doesn't work:** the user must hold BOOT, tap EN,
  release BOOT. Flash at 115200 baud (`flash.sh` does). A flaky cable shows as `urb status -71` in
  the kernel log.
- **The Bash tool runs zsh:** `"$VAR:s=..."` is a zsh modifier. Write `"${VAR}:s=..."`.
- `pkill -f <pattern>` kills the shell running it if the pattern is in its own command line.
- The build is `-Og` (debug); the decoders compile at `-O2` through their component CMake.

## Working with the user
- Ask before committing. Messages: imperative subject line, a body explaining why, and the
  co-author trailer.
- Hardware advice must protect the RU3 (expensive). Stage power work: verify voltages with a
  multimeter before connecting it.
