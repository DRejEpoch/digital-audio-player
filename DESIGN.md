# DIY Digital Audio Player: ESP32-S3 dock for the Cayin RU3

A small 3D-printed L-shaped case holds an ESP32-S3, a microSD card, a battery and the power
electronics. The Cayin RU3 USB-C DAC/amp docks into the notch of the L, and together they form
one rectangle. The ESP32-S3 reads music from the SD card, decodes it and streams it to the RU3
over USB audio (UAC2, or UAC 1.0 as a fallback). The RU3 handles D/A conversion and headphone
amplification.

**Status (Dec 2026):** ESP32-S3-DevKitC-1 N8R8 on the bench, running the MP3 + FLAC player
(output: a silent paced sink until the RU3 USB sink exists). Next: the RU3 go/no-go test.

---

## 1. Cayin RU3 specs (from retailer/distributor/review sources, Dec 2026)

| Spec | Value |
|---|---|
| DAC chip | ESS ES9069Q (single) |
| USB audio processor | SPV5068 (RISC-V dual-core) |
| Input | USB-C |
| USB audio class | **UAC 2.0 and UAC 1.0**; switch in the Cayin Control app |
| PCM | up to 32-bit / 768 kHz |
| DSD | native DSD512 |
| MQA | not mentioned in any source (probably unsupported) |
| Power modes | STD (lower power/heat), HYP (Hyper, max output) |
| Size / weight | 60 × 25.4 × 11 mm, 24 g |

| Output | 3.5 mm SE | 4.4 mm BAL |
|---|---|---|
| Max power (HYP, 32 Ω) | 180 mW + 180 mW | 560 mW + 560 mW |
| THD+N (32 Ω, 1 kHz) | 0.0018 % @ 1.0 Vrms | 0.0015 % @ 2.0 Vrms |
| SNR | 115 dB (one source: 111 dB) | 117 dB |
| Output impedance | 0.6–0.7 Ω (sources differ) | 1.2 Ω |

Sources: [Apos Audio](https://apos.audio/products/cayin-ru3-portable-usb-dac-amp),
[Bloom Audio](https://bloomaudio.com/collections/portable-dac-amp-combos/products/cayin-ru3),
[Phileweb](https://www.phileweb.com/sp/news/d-av/202512/24/64188.html),
[Moonstar Reviews](https://moonstarreviews.net/cayin-ru3-review/),
[Headfonics](https://headfonics.com/?p=79859),
[Apos RU3 announcement](https://apos.audio/blogs/news/new-cayin-ru3-dongle-dac-amp) (chips, UAC modes).

---

## 2. Choosing the controller

| Chip | Can it drive the RU3? |
|---|---|
| Original ESP32 (e.g. the ESP32-D0WD-V3 DevKit on hand) | **No.** It has no USB host/OTG port. Use it to prototype the SD card, decoding and UI. |
| **ESP32-S3** ✅ **chosen** | **Probably.** Full-speed USB-OTG host. UAC2 host driver: [averyy/usb_host_uac2](https://components.espressif.com/components/averyy/usb_host_uac2/versions/0.2.0/readme) (ESP-IDF ≥ 5.4, S3 only, tested only with a miniDSP 2x4 HD). Espressif's own [usb_host_uac](https://components.espressif.com/components/espressif/usb_host_uac/versions/1.2.0/readme) supports UAC 1.0, which the RU3 also offers. |
| ESP32-P4 | High-speed USB, but the UAC2 driver above is S3-only; it would need porting. |
| Raspberry Pi Zero 2 W | **Considered, not chosen.** High-speed USB, UAC2 and DSD work natively on Linux. Costs: ~0.7–1.2 W draw (about half the battery life), ~15–30 s boot, SD-card corruption risk on sudden power loss. |

**Why GPIO can't stand in for USB:**
- I2S on GPIO is fine for an external DAC, but the RU3 has no I2S input.
- Software (bit-banged) USB host on GPIO manages low-speed (1.5 Mbps) only. USB audio needs
  full-speed isochronous transfers, which aren't allowed at low speed.
- A MAX3421E SPI USB host chip would work electrically, but no UAC driver exists for it on the ESP32.

**Full-speed bandwidth limit (realistic ceiling: 48 kHz / 24-bit):**
- The UAC2 driver's largest playback packet is **600 bytes per 1 ms frame** (360 if duplex is enabled).
- 48 kHz × 2 ch × 4-byte samples = 384 B/ms ✅. 96 kHz × 2 × 4 = 768 B/ms ❌. 96 kHz would only fit
  (576 B/ms) if the RU3 offers a 3-byte (packed 24-bit) format, which isn't known.
- DSD is not possible. Hi-res files must be resampled to 48 kHz on the ESP32.
- **44.1 kHz caveat:** the driver doesn't support *implicit* feedback on asynchronous endpoints. If the RU3
  uses implicit feedback, 44.1 kHz may fail and everything would be resampled to 48 kHz. Test both rates first.

**Fallback ladder if the RU3 misbehaves on the S3:**
1. Switch the RU3 to **UAC 1.0** in the Cayin app and use Espressif's official `usb_host_uac` (same hardware).
2. Raspberry Pi Zero 2 W as the controller (same case concept, bigger battery).

**Board chosen:** 7Semi ESP32-S3-DevKitC-1 **N8R8** (8 MB flash, 8 MB PSRAM, dual USB-C).
- The board's own USB ports are **not** used for the RU3. The bench and final wiring both connect the RU3
  through GPIO19/20 (see §5). Confirmed 2026-12-07: the board's USB socket can't power a device (diode
  D7 on its VBUS), so an OTG adapter plugged into it leaves the RU3 dark. Details:
  `KNOWLEDGE/esp32-s3-devkitc-1.md`.

---

## 3. Bill of materials

Rough Indian retail prices (Robocraze, Robu.in and similar), Dec 2026.

### Stage A: bench test with the RU3
| Part | Notes | ~₹ |
|---|---|---|
| ESP32-S3-DevKitC-1 N8R8 (7Semi) | 8 MB flash, 8 MB PSRAM, dual USB-C | 700–950 |
| USB **data** cable for the board | Flashing and logs | 150–250 |
| **USB-A female breakout, 4 pins** (VBUS, D−, D+, GND) | The RU3's connection point; no CC resistors needed | 32 |
| USB-C female breakout with D+/D− (spare) | Only usable as a host with 56 kΩ CC→VBUS resistors (see §5) | 32 |
| 2 × 56 kΩ resistors | Spare, for the USB-C breakout | few |
| USB-A male → USB-C male **data** cable, short | Breakout to RU3. Its C end has the 56 kΩ host resistor built in. | 100–200 |
| Breadboard (830) + jumper wires (M-M, M-F) | | 180–300 |
| microSD module + microSD card (8–32 GB, FAT32) | Plain 3.3 V module preferred (SDMMC); the common level-shifter module works over SPI from 5 V | 350–550 |
| 6×6 mm tactile buttons | Play/pause, next, prev, vol+, vol− | 40–80 |

### Stage B: portable / final build
| Part | Notes | ~₹ |
|---|---|---|
| LiPo 1S ~1000 mAh (e.g. 803040) **with protection PCB**, JST lead | | 250–400 |
| TP4056 USB-C charger **with protection** (DW01 + 8205, 6 pads) | Not the 4-pad version | 30–60 |
| MT3608 boost converter | Set to 5.0–5.1 V **before** connecting anything | 50–80 |
| Slide switch | Between battery and boost input | 10–20 |
| 2 × 100 kΩ resistors | Battery-voltage divider into an ADC pin | few |
| USB-C **male** plug breakout | The plug the RU3 docks onto; needs 56 kΩ CC→VBUS | |
| 0.96" SSD1306 I2C OLED (optional) | Track info | 200–300 |
| 26–28 AWG silicone wire | Internal wiring | |
| *(premium alternative)* Adafruit PowerBoost 1000C | Replaces TP4056 + MT3608; load sharing, low-battery output | 1,500+ |

### Tools
| Tool | ~₹ |
|---|---|
| Temperature-controlled soldering iron kit | 500–1,200 |
| Digital multimeter | 400–800 |
| Wire stripper, flush cutters | 150–300 |

---

## 4. Physical layout

### Top view (headphone jacks pointing up)

```
          ◄──────────── ~56 mm ────────────►
        ┌──────────────┬───────────────────┐  ▲
        │ ◯3.5   ◯4.4  │  [ 0.96" OLED ]   │  │
        │              │                   │  │
        │   Cayin RU3  │   ESP32-S3 board  │ ▸ buttons
        │   60 × 25.4  │   (headers off,   │ ▸ on this
        │              │    wires soldered)│ ▸ edge
        │  ▼ slides    │                   │  │  ~100 mm
        │    down      │                   │  │
        ├─[ USB-C ♂ ]──┴───────────────────┤  │
        │  [power module]     [microSD]    │  │  ← foot of the L
        │  [ LiPo 803040 ~1000 mAh       ] │  │
        └──[USB-C ♀ charge]───[switch]─────┘  ▼
```

- **Arm (right):** holds the ESP32-S3 board lying flat. The board is ~25.5 mm wide, the same as the RU3.
  The OLED goes on the face and the buttons on the outer edge.
- **Foot (bottom, full width):** holds the male USB-C plug facing up into the RU3's slot, plus the battery,
  power module and SD card. The SD slot and charge port go on the bottom edge.
- **Target size:** ~56 × 100 × 13 mm.

### Side section

```
        RU3 side                 arm side
   ┌────────────────┐  ┌─────────────────────┐
   │   RU3  11 mm   │  │ OLED / ESP32 ~5-6mm │  13 mm
   ├────────────────┤  │                     │
   │▓▓ 2 mm floor ▓▓│  │                     │
   └────────────────┴──┴─────────────────────┘
```

- **2 mm floor under the RU3:** the notch is a pocket, not a fully open L. The floor carries the RU3's
  weight and any knocks, so the USB-C connectors don't. Without it, a drop would snap the plug or damage the RU3's port.
- **Retention:** the RU3 slides down onto the plug and is held by a flexible printed tab or friction ridges at the open
  top corner.

---

## 5. Electrical design

```
 USB-C ♀ (charge) ──► Power module (IP5306 / TP4056+MT3608) ◄──► LiPo 1S
                              │
                            5 V rail ──────────────┬──────────────────┐
                              │                    │                  │
                     [slide switch]          ESP32-S3 5V pin     USB-C ♂ VBUS ──► RU3
                                             (on-board LDO→3.3V)      │
                                                   │                  │
                                    GPIO19 (D−) ───┼──── twisted ─────┤
                                    GPIO20 (D+) ───┘     pair, short  │
                                                                     GND
   ESP32-S3 ── SDMMC 4-bit ──► microSD
            ── GPIO ─────────► 5 buttons (internal pull-ups)
            ── I2C ──────────► OLED
```

- **Skip the board's USB ports:** wire the male plug's D−/D+ straight to GPIO19/20 and feed its
  VBUS from the 5 V rail. Keep the board's UART USB-C reachable through a hole for flashing.
- **USB-C host signalling (CC):** the male USB-C plug the RU3 docks onto must tell the RU3 a host is
  attached: a **56 kΩ resistor from CC to VBUS**. Most breakouts are wired the other way (5.1 kΩ to GND,
  "I'm a device"), so remove those if fitted.
- **Power module:** TP4056 (with protection) + MT3608 chosen over the IP5306, which switches 5 V off at
  light load (e.g. while paused).
- **Battery monitor:** 2 × 100 kΩ divider from battery+ to an ADC pin, so the firmware can show the level
  and stop cleanly before the protection board cuts power.
- **Battery life (realistic):** ~0.8–1 W total, so 1000 mAh gives **≈ 3.5–4.5 h** in STD mode, less in HYP.
  A ~16 mm-thick case fits a bigger battery under the board, for 6 h+.
- **Remove the pin headers** from the dev board to save thickness.

### Bench wiring (Stage A)

```
USB-A breakout          ESP32-S3 DevKitC
  VBUS / 5V  ─────────  5V pin        (option 1 only, see below)
  D−         ─────────  GPIO19
  D+         ─────────  GPIO20
  GND        ─────────  GND
USB-A breakout ══ A-to-C data cable ══ RU3 ── headphones
```
Keep D+/D− short (< 10 cm) and twisted together.

- **Option 1, shared power (start here):** board powered from the PC via its UART USB port; breakout
  VBUS from the board's 5V pin. Use the RU3's **STD** mode on the bench (HYP at high volume can exceed
  what a PC port supplies).
- **Option 2, separate RU3 power** (if the RU3 drops out under load): breakout VBUS from a phone charger
  through the spare USB-C breakout. **Join all grounds**, and **do not** connect the board's 5V pin to
  that rail: two 5 V sources tied together can back-feed the PC's USB port.

No Y-splitter is needed with either option.

---

## 6. Power plan (staged, to protect the RU3)

| Stage | Power source | Battery circuitry? |
|---|---|---|
| 1. Bench | PC USB | None |
| 2. Portable test | Phone power bank into the board's UART port | None |
| 3. Build the power module | LiPo + TP4056 + MT3608, tested **alone** with nothing valuable attached | Yes |
| 4. Integrate | Verified module feeds the S3 and the RU3 | Yes |

Rules:
1. Battery with a protection PCB; TP4056 module with protection (DW01 + 8205).
2. Set the MT3608 to 5.0–5.1 V with a multimeter **before** connecting any load (they often ship set much higher).
3. Load-test with the S3 alone first; plug in the RU3 only after the voltage holds under load.
4. Power switch between battery and boost **input** (the MT3608 doesn't fully turn off by itself).
5. Don't charge unattended until the build is trusted; use JST connectors, not bare wires.

---

## 7. Measure when the parts arrive

- [ ] Where the RU3's USB-C port sits on its end face (centred? height from the bottom?)
- [ ] Whether the RU3 has side buttons or a mode switch that must stay reachable
- [ ] ESP32-S3 board thickness with headers removed
- [ ] Exact battery and power-module dimensions

---

## 8. Roadmap

1. ✅ **Prototype on the original ESP32:** ESP-IDF v5.5.6 setup, firmware skeleton, swappable audio sink,
   MP3 (minimp3) and FLAC (dr_flac) decoding from flash. Measured decode load on one 240 MHz core:
   MP3 128k 9.7 %, FLAC 16/44.1 7.9 %, FLAC 24/48 10.8 %.
1b. ✅ **Player running on the ESP32-S3** (N8R8: 8 MB flash, 8 MB octal PSRAM), output through a
   silent real-time "null" sink. Decode load on one 240 MHz core: MP3 128k 8.0 %,
   FLAC 16/44.1 6.2 %, FLAC 24/48 8.0 %. Flashes over the native USB port with no button presses.
2. **Go/no-go:** ESP32-S3 + RU3 with the UAC2 host example playing a sine wave, at **both 44.1 and 48 kHz**.
   If it fails, switch the RU3 to UAC 1.0 and try Espressif's `usb_host_uac`.
3. **Port** the player to the S3: a USB audio sink in place of the DAC sink; FLAC at full 24-bit;
   resampling to 48 kHz where needed.
4. **SD card** playback, file browser, buttons (and optional OLED).
5. **Power** in the four stages of §6. Measure draw and runtime.
6. **Case:** parametric OpenSCAD model from real measurements, then test prints.
7. *(optional)* Custom KiCad PCB with a bare ESP32-S3 module so the arm matches the RU3's 11 mm.
