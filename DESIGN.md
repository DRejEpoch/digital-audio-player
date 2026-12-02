# DIY Digital Audio Player: ESP32-S3 dock for the Cayin RU3

A small 3D-printed L-shaped case holds an ESP32-S3, a microSD card, a battery and the power
electronics. The Cayin RU3 USB-C DAC/amp docks into the notch of the L, and together they form
one rectangle. The ESP32-S3 reads music from the SD card, decodes it and streams it to the RU3
over USB audio (UAC2). The RU3 handles D/A conversion and headphone amplification.

---

## 1. Cayin RU3 specs (from retailer/distributor/review sources, Dec 2026)

| Spec | Value |
|---|---|
| DAC chip | ESS ES9069Q (single) |
| Input | USB-C |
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
[Headfonics](https://headfonics.com/?p=79859).

---

## 2. Choosing the controller

| Chip | Can it drive the RU3? |
|---|---|
| Original ESP32 (e.g. the ESP32-D0WD-V3 DevKit on hand) | **No.** It has no USB host/OTG port. Use it to prototype the SD card, decoding and UI. |
| **ESP32-S3** | **Yes, probably.** Full-speed USB-OTG host. UAC2 host driver: [averyy/usb_host_uac2](https://components.espressif.com/components/averyy/usb_host_uac2/versions/0.2.0/readme) (ESP-IDF ≥ 5.4). Espressif's own [usb_host_uac](https://components.espressif.com/components/espressif/usb_host_uac/versions/1.2.0/readme) supports UAC 1.0 only. |
| ESP32-P4 | High-speed USB, but no UAC2 host driver confirmed. |
| Raspberry Pi Zero 2 W | **Fallback.** UAC2 works natively on Linux. Costs: higher power draw, ~15 s boot, larger case. |

**Why GPIO can't stand in for USB:**
- I2S on GPIO is fine for an external DAC, but the RU3 has no I2S input.
- Software (bit-banged) USB host on GPIO manages low-speed (1.5 Mbps) only. USB audio needs
  full-speed isochronous transfers, which aren't allowed at low speed.
- A MAX3421E SPI USB host chip would work electrically, but no UAC driver exists for it on the ESP32.

**Full-speed bandwidth limit:** about 1 MB/s isochronous, so stereo up to about **24-bit/96 kHz**.
192 kHz files and DSD need converting.

**Board chosen:** 7Semi ESP32-S3-DevKitC-1 **N8R8** (8 MB flash, 8 MB PSRAM, dual USB-C).
- Check whether the native "USB" port outputs 5 V. Espressif's DevKitC-1 doesn't by default;
  bridge the `USB-OTG` solder jumper or use an OTG Y-cable.
- In the final build the RU3 gets 5 V straight from the power module, so this only affects bench tests.

---

## 3. Bill of materials

| Part | Notes | ~Cost |
|---|---|---|
| ESP32-S3-DevKitC-1 N8R8 | Ordered | ₹ |
| USB-C OTG adapter / C-to-C OTG cable | For the first RU3 bench test | |
| **microSD breakout** | Plain 3.3 V type, no level shifter, so 4-bit SDMMC works | |
| **LiPo 803040** (8 × 30 × 40 mm, ~1000 mAh) | Must have protection circuit (PCM) | |
| **Power module** | IP5306 (charge + 5 V boost), or TP4056 USB-C + MT3608 boost | |
| **USB-C male plug breakout** | The plug the RU3 docks onto | |
| USB-C female (charging) | Often built into the power module | |
| Slide switch | Main power | |
| 5 × tactile buttons | Play/pause, next, prev, vol+, vol− | |
| 0.96" OLED (optional) | Track info | |
| 26–28 AWG silicone wire | Internal wiring | |
| *(prototype only)* PCM5102A I2S DAC | To hear audio from the original ESP32 before the S3 arrives | |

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
- **IP5306 quirk:** it switches 5 V off at light load (e.g. while paused). If that happens, use TP4056 + MT3608.
- **Battery life (realistic):** ~0.8–1 W total, so 1000 mAh gives **≈ 3.5–4.5 h** in STD mode, less in HYP.
  A ~16 mm-thick case fits a bigger battery under the board, for 6 h+.
- **Remove the pin headers** from the dev board to save thickness.

---

## 6. Measure when the parts arrive

- [ ] Where the RU3's USB-C port sits on its end face (centred? height from the bottom?)
- [ ] Whether the RU3 has side buttons or a mode switch that must stay reachable
- [ ] ESP32-S3 board thickness with headers removed
- [ ] Exact battery and power-module dimensions

---

## 7. Roadmap

1. **Prototype on the original ESP32 (now):** ESP-IDF setup, firmware skeleton, audio pipeline,
   SD card, MP3/FLAC decoding, buttons. Audio out via the built-in 8-bit DAC (GPIO25/26) or a PCM5102A over I2S.
2. **Go/no-go:** ESP32-S3 + RU3 with the UAC2 host example playing a sine wave.
3. **Port** the player to the S3, replacing I2S output with USB audio.
4. **Power:** battery → module → 5 V rail. Measure draw and runtime.
5. **Case:** parametric OpenSCAD model from real measurements, then test prints.
6. *(optional)* Custom KiCad PCB with a bare ESP32-S3 module so the arm matches the RU3's 11 mm.

**Fallback if step 2 fails:** Raspberry Pi Zero 2 W as the controller. Same case concept.
