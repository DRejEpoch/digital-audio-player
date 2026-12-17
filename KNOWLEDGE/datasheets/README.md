# Datasheets and schematics

Saved 2026-12-07. Each file is the manufacturer's (or a distributor's) copy, unmodified.

| File | What | Why we need it | Source |
|---|---|---|---|
| `esp32-s3-devkitc-1_v1.1_schematic.pdf` | DevKitC-1 v1.1 schematic | USB/power path (D1, D7), auto-reset circuit, header pinout | [Espressif](https://dl.espressif.com/dl/schematics/SCH_ESP32-S3-DevKitC-1_V1.1_20221130.pdf) |
| `esp32-s3-devkitc-1_v1.0_schematic.pdf` | DevKitC-1 v1.0 schematic | Same circuit, larger and easier to read | [Espressif](https://dl.espressif.com/dl/SCH_ESP32-S3-DEVKITC-1_V1_20210312C.pdf) |
| `esp32-s3_datasheet.pdf` | ESP32-S3 chip datasheet v2.2 | Pins, USB OTG / Serial-JTAG, electrical limits | [Espressif](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf) |
| `esp32-s3-wroom-1_datasheet.pdf` | ESP32-S3-WROOM-1/1U module v1.8 | The module on the DevKit; N8R8 variant, footprint for a future PCB | [Espressif](https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf) |
| `esp32_datasheet.pdf` | Original ESP32 datasheet v5.3 | The prototype board's chip (DAC, no USB host) | [Espressif](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf) |
| `1n5819hw_diode.pdf` | 1N5819HW Schottky (Diodes Inc.) | D1/D7 on the DevKit: VF 0.32 V @ 0.1 A, 0.45 V @ 1 A | [Diodes Inc.](https://www.diodes.com/assets/Datasheets/ds30217.pdf) |
| `tp4056_datasheet.pdf` | TP4056 1 A Li-ion charger | Charging module (power stage 3) | [SparkFun mirror](https://dlnmh9ip6v2uc.cloudfront.net/datasheets/Prototyping/TP4056.pdf) |
| `dw01a_datasheet.pdf` | DW01A battery protection IC | Protection on the TP4056 module | [Fortune Semi](https://www.ic-fortune.com/upload/Download/DW01A-DS-10_EN.pdf) |
| `mt3608_datasheet.pdf` | MT3608 2 A boost converter | 5 V for the S3 and RU3 (power stage 3) | [Olimex mirror](https://www.olimex.com/Products/Breadboarding/BB-PWR-3608/resources/MT3608.pdf) |

## Not saved (read online)
| Document | Link | Why not saved |
|---|---|---|
| ESP32-S3 Technical Reference Manual | [Espressif](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf) | ~1,500 pages; register-level detail |
| DevKitC-1 user guide | [Espressif docs](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) | Web page |
| CP2102N datasheet | [Silicon Labs](https://www.silabs.com/documents/public/data-sheets/cp2102n-datasheet.pdf) | Site refused the download (HTTP 403) |
| USB Audio Class 2.0 spec | [usb.org](https://www.usb.org/document-library/usb-audio-devices-rev-30-and-adopters-agreement) (Audio Device Class docs) | Behind usb.org's document library |
| USB Type-C spec (CC / Rp values) | [usb.org](https://www.usb.org/document-library/usb-type-cr-cable-and-connector-specification-release-24) | Large zip |
| Cayin RU3 | See `DESIGN.md` §1 for spec sources | No official datasheet published |
