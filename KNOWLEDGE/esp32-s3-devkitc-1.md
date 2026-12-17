# ESP32-S3-DevKitC-1 N8R8 (7Semi)

The target controller. A 7Semi copy of Espressif's ESP32-S3-DevKitC-1, bought from Robocraze.
Photos: `images/ESP32-S3_front.jpeg`, `images/ESP32-S3_back.jpeg`.
Reference: `datasheets/esp32-s3-devkitc-1_v1.1_schematic.pdf` (and v1.0), Espressif's
[user guide v1.1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html).

## Chip (measured 2026-12-07, `esptool flash_id`)
| | |
|---|---|
| Chip | ESP32-S3 (QFN56), revision v0.2, 40 MHz crystal |
| PSRAM | 8 MB **octal**, inside the package ("Embedded PSRAM 8MB (AP_3v3)"), runs at 80 MHz |
| Flash | 8 MB quad, 3.3 V (manufacturer 0xC8 = GigaDevice) |
| MAC | cc:68:c7:a5:45:e0 |
| CPU | 2 × Xtensa LX7 at 240 MHz; **single-precision FPU only** (`double` is software) |

ESP-IDF settings that match: `CONFIG_SPIRAM=y`, `CONFIG_SPIRAM_MODE_OCT=y`,
`CONFIG_SPIRAM_SPEED_80M=y` (`firmware/sdkconfig.defaults.esp32s3`). Boot log confirms
"Found 8MB PSRAM device … memory test OK", 8189 KB free.

## The two USB-C sockets
| Label | Goes to | Shows up on the PC as |
|---|---|---|
| **UART** | CP2102 USB-serial chip → UART0 (GPIO43/44) | `10c4:ea60` Silicon Labs CP210x, `/dev/ttyUSB0` |
| **USB** | Straight to the chip's GPIO19 (D−) / GPIO20 (D+) | `303a:1001` Espressif USB JTAG/serial, `/dev/ttyACM0` |

- GPIO19/20 are shared by two on-chip controllers: the **USB-Serial/JTAG** controller (default at
  boot; flashing and logs) and the **USB OTG** controller (what talks to the RU3). When the firmware
  installs the USB host, the USB-Serial/JTAG link to the PC disappears, so **use the UART socket
  for flashing and logs during USB-host work** (datasheet: `esp32-s3_datasheet.pdf` §2, "USB_D+/- –
  by default, connected to the USB Serial/JTAG Controller").
- GPIO19/20 are *also* on header J3 (pin 20 = GPIO19, pin 19 = GPIO20). Anything plugged into the
  USB socket is electrically on the same wires as anything wired to those header pins, so never use
  both at once.

## Power path: the USB socket does NOT supply 5 V out (schematic + measured)
**Schematic** (v1.0 and v1.1, sheet 2, "ESP USB"):
```
J4 (USB socket) VBUS ──►|── VCC_5V  (board's 5 V rail = header J1 pin 21 "5V")
                   D7: 1N5819HW-7-F Schottky
J2 (UART socket) VBUS ──►|── VCC_5V
                   D1: 1N5819HW-7-F Schottky
VCC_5V → U2 SGM2212-3.3 LDO → 3V3
```
Each socket can only feed power **into** the board; the diodes stop the two sockets' 5 V lines
from being tied together. Consequence: **the USB socket cannot power a device**. A USB host must
supply VBUS, so the USB socket alone can't host the RU3, even though its data lines work.

**Measured 2026-12-07:** board powered from the UART socket; a USB-C OTG adapter (C male → A
female) in the USB socket, then an A-to-C data cable to the RU3: the RU3 stayed dark and the
host firmware saw nothing. Same with a phone in place of the RU3 (no charging, not detected).

Ways to get VBUS to a device (see `usb-host-ru3.md`):
1. A USB-A breakout wired to header pins 5V / GND / GPIO19 / GPIO20, with the USB socket left
   empty.
2. Bridge D7 with solder (gives ≈ 4.7 V out: the UART socket's 5 V minus D1's drop). Afterwards
   never connect the USB socket to a PC while the UART socket is also plugged in.
3. An OTG adapter with a charging input, fed from a separate charger.

**"Enable VBUS" advice found online** means one of three things; check which applies before acting:
- A **solder pad labelled "USB-OTG"** (or "IN-OUT") on some copy boards (e.g. YD-ESP32-S3) that
  bypasses the diode: the same as option 2. Espressif's schematic has none, and **the 7Semi board
  has none either** (both sides checked in the photos, 2026-12-07).
- A **GPIO-controlled power switch** on boards designed for USB host work (e.g. Espressif's
  ESP32-S3-USB-OTG). The DevKitC has none: no GPIO touches VBUS in its schematic.
- **Nothing in software** can do it on this board: the S3's pins are 3.3 V and can't source VBUS.
  The PHY's internal OTG settings are handled by `usb_host_install()`.

Diode drop (`datasheets/1n5819hw_diode.pdf`): VF max 0.32 V at 0.1 A, 0.45 V at 1 A. The 5V
header pin is therefore ≈ 4.6–4.7 V when powered through a socket.

## Flashing (measured 2026-12-07)
- **USB socket (native USB-Serial/JTAG):** esptool resets into download mode by itself. Flashing
  1.8 MB took 12 s. No buttons needed.
- **UART socket (CP2102):** auto-reset into download mode **fails** on this 7Semi board: esptool
  reports `Invalid head of packet (0x49)`, which is the app's log text ("I (…)"): the chip
  never entered the bootloader. The schematic has the standard two-transistor DTR/RTS circuit
  (Q1/Q2 L8050), so the copy board probably differs or misbehaves there. **Unverified why.** One
  difference we know of: 7Semi fitted the older **CP2102**, where Espressif uses the CP2102N.
  Workaround: hold BOOT, tap RST, release BOOT, then `MANUAL_RESET=1 firmware/flash.sh`.
- A plain RTS pulse **does** reset the chip through the UART socket (log shows `rst:0x1
  (POWERON)`), so `tools/serial_capture.py` can restart the board to capture a boot log.
- The console prints on both sockets (`CONFIG_ESP_CONSOLE_UART` primary, USB-Serial/JTAG
  secondary, the ESP-IDF default for the S3).

## Header pins we use
| Pin | Header | Use |
|---|---|---|
| 5V | J1 pin 21 | VCC_5V rail: power in, or ≈ 4.7 V out to a USB device's VBUS |
| GND | J1 pin 22, J3 pins 1/21/22 | |
| GPIO19 | J3 pin 20 | USB D− |
| GPIO20 | J3 pin 19 | USB D+ |
| GPIO0 | J3 pin 14, BOOT button | Play/pause button in the firmware |
| GPIO48 | (RGB LED, via R17) | Addressable LED (SK68xx) on the board |

## What the 7Semi copy looks like (photos, 2026-12-07)
- Module: genuine Espressif **ESP32-S3-WROOM-1**, marked **MCN8R8** (8 MB flash, 8 MB PSRAM).
- USB-serial chip: Silicon Labs **CP2102** (marked "CP2102 D0145R"), not the CP2102N of Espressif's
  design. The PC agrees: `Product: CP2102 USB to UART Bridge Controller`.
- Two USB-C sockets on the right-hand end; RST and BOOT buttons beside them. Which socket is UART
  and which is USB: read the silkscreen. Probably the one by BOOT is UART (**unverified**: the photo
  shows the PC cable there while the PC saw the CP2102).
- **No USB-OTG / IN-OUT solder pads** anywhere. The pads beside the sockets on the back are the
  sockets' mounting tabs.
- Blue power LED (red in Espressif's schematic); RGB LED on GPIO48.
- Header labels, with the sockets on the right:
  - top row, left → right: GND, TX, RX, 1, 2, 42, 41, 40, 39, 38, 37, 36, 35, 0, 45, 48, 47, 21,
    **20, 19, GND**, GND;
  - bottom row, left → right: 3V3, 3V3, RST, 4, 5, 6, 7, 15, 16, 17, 18, 8, 3, 46, 9, 10, 11, 12,
    13, 14, **5V, GND**.
  The pins a USB-A breakout needs (GPIO20, GPIO19, GND, 5V) are all at the socket end.
