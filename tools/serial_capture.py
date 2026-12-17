#!/usr/bin/env python3
"""Capture the ESP32's serial log for a fixed time (non-interactive `idf.py monitor`).

Resets the board via the RTS line first (unless --no-reset), so the capture starts at boot.
Needs pyserial: run with the ESP-IDF Python, e.g.
    ~/.espressif/python_env/idf5.5_py3.14_env/bin/python tools/serial_capture.py -t 40

Usage: serial_capture.py [-p PORT] [-t SECONDS] [--no-reset] [-f REGEX]
"""
import argparse
import glob
import re
import sys
import time

import serial


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ports = sorted(glob.glob("/dev/ttyACM*")) + sorted(glob.glob("/dev/ttyUSB*"))
    ap.add_argument("-p", "--port", default=ports[0] if ports else "/dev/ttyACM0",
                    help="default: first /dev/ttyACM* or /dev/ttyUSB* found")
    ap.add_argument("-b", "--baud", type=int, default=115200)
    ap.add_argument("-t", "--seconds", type=float, default=10.0)
    ap.add_argument("--no-reset", action="store_true", help="don't pulse EN before capturing")
    ap.add_argument("-f", "--filter", help="only print lines matching this regex")
    args = ap.parse_args()

    with serial.Serial(args.port, args.baud, timeout=0.2) as port:
        if not args.no_reset:
            # DTR high = BOOT released (run mode); pulse RTS to toggle EN. Works on both the
            # USB-UART bridges and the S3's native USB-Serial/JTAG port.
            port.dtr = False
            port.rts = True
            time.sleep(0.1)
            port.rts = False
        end = time.time() + args.seconds
        data = b""
        while time.time() < end:
            data += port.read(4096)

    pattern = re.compile(args.filter) if args.filter else None
    for line in data.decode(errors="replace").splitlines():
        if pattern is None or pattern.search(line):
            print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main())
