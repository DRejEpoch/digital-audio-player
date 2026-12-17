# Firmware learnings

## Decode load (measured: one 240 MHz core, `-Og` build, decoders at `-O2`)
Share of one core spent decoding, over a whole track (the rest of the time the player waits on
the sink).

| Clip | Original ESP32 (2026-12) | ESP32-S3 (2026-12-07) |
|---|---|---|
| MP3 128 kb/s, 44.1 kHz | 9.7 % | 8.0 % |
| FLAC 16-bit / 44.1 kHz | 7.9 % | 6.2 % |
| FLAC 24-bit / 48 kHz | 10.8 % | 8.0 % |

Lots of headroom for USB audio, resampling and UI on the same chip.

Memory on the S3: free heap 8,727,947 bytes (internal + PSRAM), flat across passes (no leak);
player-task stack headroom 5,968 bytes of 24 KB.

## Pitfalls hit
- **minimp3 puts ~16 KB on the stack per decode call.** An 8 KB player task overflowed and
  crashed *in the UART driver* (a misleading backtrace). Fixed with a 24 KB stack and
  `CONFIG_FREERTOS_WATCHPOINT_END_OF_STACK=y`, which turns any future overflow into a clear
  "stack overflow" panic.
- **The S3's FPU is single-precision.** `double` maths is emulated in software; keep it out of
  per-sample loops (the null sink sums squares in `uint64_t` for this reason).
- **Embedded clips outgrew the default 1 MB app partition.** `firmware/partitions.csv` gives a
  3 MB app slot.
- **ESP-IDF resolves component dependencies before it loads sdkconfig.** In a component's
  CMakeLists, `if(CONFIG_...)` works for choosing *sources* but not for `REQUIRES`: a dependency
  added only inside such an `if` is silently missing ("driver/dac_continuous.h: No such file").
  Require the component unconditionally; on targets without the hardware it builds nothing.
- **Changing target:** `CONFIG_IDF_TARGET` in `sdkconfig.defaults` picks the default board;
  target-only options go in `sdkconfig.defaults.<target>`. Delete `sdkconfig` (or run
  `idf.py set-target`) to re-apply defaults.
- A single `bool` write is atomic on Xtensa (ESP32 and S3), so a `volatile bool` is enough for the
  pause flag shared between two tasks.

## Formats
- MP3: minimp3 (CC0), vendored unmodified in `firmware/components/minimp3`.
- FLAC: dr_flac (public domain / MIT-0) from mackron/dr_libs, vendored unmodified. The copy
  says `v0.13.5 - TBD`, i.e. taken from the development branch, not a tagged release.
- Both decode to 16-bit for now; keeping 24-bit for the RU3 is a `@todo` in `dec_flac.c`.
