# Driving the Cayin RU3 over USB

The RU3 is the player's DAC/amp. RU3 specs and sources: `DESIGN.md` §1. Chosen approach and fallback
ladder: `DESIGN.md` §2.

## RU3 facts that matter for the host
- **Bus-powered, no battery.** It runs entirely from the host's VBUS. No VBUS = no lights, no
  enumeration (seen 2026-12-07).
- Offers **UAC 2.0 and UAC 1.0**, switched in the Cayin Control app (source: Apos announcement,
  see DESIGN.md). Internals: ESS ES9069Q DAC, SPV5068 USB audio processor.
- STD and HYP (Hyper) power modes. Use **STD** on the bench: HYP at high volume can draw more than
  a PC USB port, through the board's diode, supplies.

## What a USB host must provide
1. **VBUS 5 V.** The ESP32-S3 DevKit's USB socket can't (diode D7, see
   `esp32-s3-devkitc-1.md`). Supply it from the 5V header pin through a USB-A breakout on the
   bench, and from the boost converter in the final build.
2. **D+/D− on GPIO20/GPIO19.** Full speed (12 Mbps). Short (< 10 cm), twisted wires.
3. **USB-C host identification (CC).** A USB-C device only accepts a host that pulls CC up:
   56 kΩ from CC to VBUS on the host side. An **A-to-C cable has this resistor in its C plug**,
   which is why the bench setup uses a USB-A socket + A-to-C cable. The final build's male USB-C
   plug needs its own 56 kΩ.

### Cheap power check
Plug a phone in place of the RU3 with the same cable. If the phone doesn't show "charging", there
is no VBUS, and no device will work. Harmless to the phone.

## Bench setups tried
| Date | Setup | Result |
|---|---|---|
| 2026-12-07 | OTG adapter (C male → A female) in the DevKit's USB socket, A-to-C data cable, RU3 | **Fails:** no VBUS (D7), RU3 dark, nothing enumerates. Phone the same. |
| next | USB-A breakout: VBUS→5V pin, GND, D−→GPIO19, D+→GPIO20; USB socket empty | To test |

## Firmware probe (`firmware/main/usb_probe.c`)
Installs the ESP-IDF USB host library (no external component needed) and logs every device that
connects: VID:PID, strings, interfaces/alt settings, endpoints (sync type and usage:
async/adaptive, data/feedback/implicit-feedback), the Audio Class version, and the sample rates.
UAC2 devices don't list rates in their descriptors, so the probe sends a RANGE request
(`bmRequestType 0xA1, bRequest 0x02, wValue 0x0100, wIndex clock<<8 | AC interface`) to each
clock source. Look for `usb:` lines in the log.

"USB host ready on GPIO19/20; waiting for a device" followed by silence = nothing is pulling D+
up: no power, a charge-only cable, or broken data wires.

## Driver landscape (sources: Espressif component registry, Dec 2026)
| Driver | Class | Notes |
|---|---|---|
| [averyy/usb_host_uac2](https://components.espressif.com/components/averyy/usb_host_uac2/versions/0.2.0/readme) v0.2.0 | UAC2 | S3 only, ESP-IDF ≥ 5.4. Tested only with a miniDSP 2x4 HD. Largest playback packet 600 B/ms (360 with duplex). **No implicit feedback** on async endpoints. |
| [espressif/usb_host_uac](https://components.espressif.com/components/espressif/usb_host_uac/versions/1.2.0/readme) v1.2.0 | UAC1 only | Official. Use with the RU3 switched to UAC 1.0. |

## Bandwidth at full speed
One USB frame = 1 ms. Bytes per frame = rate × channels × bytes per sample / 1000.
| Format | B/ms | Fits 600 B/ms? |
|---|---|---|
| 44.1 kHz / 16-bit stereo | 176.4 | ✅ |
| 48 kHz / 24-bit in 4-byte slots | 384 | ✅ |
| 96 kHz / 24-bit in 4-byte slots | 768 | ❌ |
| 96 kHz / 24-bit in 3-byte slots | 576 | ✅, only if the RU3 offers 3-byte slots (**unverified**) |

So the realistic ceiling is **48 kHz / 24-bit**; DSD is impossible; hi-res files get resampled.
**44.1 kHz risk:** if the RU3 uses implicit feedback, the UAC2 driver can't keep 44.1 kHz in sync;
fall back to UAC1, or resample to 48 kHz. The probe's endpoint lines answer this.

## Open questions (answer them with the probe)
- [ ] Does the RU3 enumerate on the S3 at full speed? In UAC2 or UAC1 mode?
- [ ] Which sample rates and slot sizes does it offer at full speed?
- [ ] Sync type of its OUT endpoint, and is there an explicit feedback endpoint?
- [ ] Current draw at STD vs HYP (USB meter), for the battery budget.
