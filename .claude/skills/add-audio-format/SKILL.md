---
name: add-audio-format
description: Add support for a new audio file format (e.g. WAV, AAC, Opus) to the firmware's decoder framework. Use when the user asks to play a new file type.
---

# Add an audio format

Formats plug into `decoder_t` (`firmware/main/decoder.h`). Read that header first: it defines the
contract (stereo int16 output, `DECODER_MAX_FRAMES`, error codes).

## Steps
1. **Pick a decoder library.** Prefer a single-file, permissively licensed C library with no
   required heap churn (as with minimp3 and dr_flac). Check its stack use: the player task has
   24 KB, of which minimp3 already needs ~16 KB at peak.
2. **Vendor it** as `firmware/components/<lib>/`:
   - the unmodified header(s) and its LICENSE;
   - `<lib>.c` that defines the implementation macro once (copy `components/dr_flac/dr_flac.c`);
   - `CMakeLists.txt` compiling at `-O2` with the library's warnings relaxed (copy dr_flac's);
   - `.clang-format` with `DisableFormat: true` (copy dr_flac's).
3. **Write `firmware/main/dec_<format>.c`** implementing probe / open / read / close:
   - `probe` checks magic bytes only, cheaply;
   - `open` fills `track_info_t` and returns `ESP_ERR_INVALID_ARG` / `ESP_ERR_NOT_SUPPORTED`;
   - `read` returns interleaved stereo int16 (duplicate mono; reject >2 channels for now);
   - state in `static` variables, released in `close`.
   Document it as the other `dec_*.c` files are (see the Documentation rules in CLAUDE.md).
4. **Register it:** `extern const decoder_t decoder_<format>;` in `decoder.h`, and add it to
   `s_decoders` in `decoder.c`. Put strict-magic formats before loose ones (MP3 is loosest).
5. **Build files:** add the source to `firmware/main/CMakeLists.txt` `SRCS` and the component to
   `REQUIRES`.
6. **Test clip:** generate a short clip with ffmpeg into `firmware/main/assets/`, add it to
   `EMBED_FILES` and the playlist in `main.c`, and record the command in `assets/README.md`.
   Use `${EXPR}` braces in zsh (see Gotchas in CLAUDE.md). Keep clips short: the app slot is 3 MB.
7. **Verify:** run the `verify` skill, then `flash-and-monitor`. Confirm the format line, the decode
   %, and that free heap stays flat across passes.
