# Tooling learnings

## ESP-IDF
- ESP-IDF v5.5.6 in `~/esp/esp-idf`, Python 3.14 env `~/.espressif/python_env/idf5.5_py3.14_env`.
- `firmware/flash.sh` finds the port, reads the chip type from the build's `flasher_args.json`,
  and flashes. `MANUAL_RESET=1` for boards whose auto-reset fails.

## Reading esptool errors
| Error | Meaning |
|---|---|
| `No serial data received` | Chip not in download mode (old ESP32: do the BOOT/EN buttons) |
| `Invalid head of packet (0x49)` | The **app** is running and printing ("I" = 0x49 starts every log line): the reset into download mode didn't happen |
| `Input/output error`, `chip stopped responding` + `urb status -71` in `journalctl -k` | Physical USB problem: cable or port |

## Editor: clangd instead of ctags/cscope
- ESP-IDF's `compile_commands.json` is for Xtensa GCC; clangd can't use it directly (GCC-only
  flags, `@response` files, no clang target for Xtensa, newlib headers not found).
- `tools/clang_compile_db.py` rewrites it for clang (target i686, newlib `-isystem`, GCC-only flags
  dropped); every build writes the result to `firmware/build/clangd/`, and `.clangd` points there.
  ~900 files including ESP-IDF itself, so go-to-definition reaches into IDF.
- clangd's index can lag right after adding a component (e.g. `usb`): errors like
  "'usb/usb_host.h' file not found" vanish after the next build regenerates the database.
- Neovim/LazyVim: Mason couldn't reach GitHub to install clangd, so the system `/usr/bin/clangd` is
  used (`~/.config/nvim/lua/plugins/clangd.lua`, `mason = false`).

## Shell gotchas (the Bash tool runs zsh)
- `"$VAR:s=..."` is a zsh modifier, not text: write `"${VAR}:s=..."`. Got wrong once, and ffmpeg
  wrote an endless 368 MB file.
- `pkill -f <pattern>` kills the shell running it if the pattern appears in its own command line.
- An unmatched glob is an error in zsh (`ls /dev/ttyUSB*` with no such file prints "no matches
  found").
