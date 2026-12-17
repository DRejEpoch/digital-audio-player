# Original ESP32 DevKit (first prototype board)

Used before the S3 arrived; still supported (`idf.py set-target esp32`).
Datasheet: `datasheets/esp32_datasheet.pdf`.

## Facts (measured with esptool)
| | |
|---|---|
| Chip | ESP32-D0WD-V3, dual core, 240 MHz |
| Flash | 8 MB, no PSRAM |
| USB-serial | CP2102N → `/dev/ttyUSB0` |
| Audio out | Built-in 8-bit DAC, GPIO25 (CH1) / GPIO26 (CH2) |

## Learnings
- **No USB host/OTG at all** (datasheet). It can never drive the RU3; it was only for
  prototyping decoding, the player and (later) the SD card.
- **Auto-reset into download mode doesn't work** on this board: esptool says "No serial data
  received". Hold BOOT, tap EN, release BOOT, then flash with `--before no_reset`
  (`MANUAL_RESET=1 BAUD=115200 firmware/flash.sh`).
- **Flaky cable / port:** errors like `Input/output error` or "chip stopped responding" during
  flashing, with `urb status -71` in `journalctl -k`, were a physical USB problem; replugging and
  dropping to 115200 baud fixed it.
- **8-bit DAC** is fine to hear that decoding works, not for listening. Feed GPIO25 through a
  10 µF capacitor into a powered speaker or amp; it can't drive headphones.
- The DAC uses the **APLL** clock so 44.1 kHz and 48 kHz come out accurate.
