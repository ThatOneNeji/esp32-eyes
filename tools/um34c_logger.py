#!/usr/bin/env python3
"""
Log power readings from a UM34C USB meter over Bluetooth and estimate battery life.

Usage:
    python3 tools/um34c_logger.py                      # default meter address, 1 s interval
    python3 tools/um34c_logger.py -d 120 -o run.csv     # 2 minutes, also write CSV
    python3 tools/um34c_logger.py --battery-mah 1200    # battery used for the runtime estimate

The meter must be paired with this computer first (bluetoothctl pair <addr>, PIN 1234).
Stop with Ctrl+C; a summary is printed at the end.

Protocol: send 0xF0 over RFCOMM channel 1, the meter replies with a 130-byte big-endian record.
"""

import argparse
import csv
import socket
import struct
import sys
import time

DEFAULT_ADDR = "00:16:A6:00:08:B3"
REQUEST = b"\xf0"
RECORD_LEN = 130


def read_record(sock):
    sock.send(REQUEST)
    buf = b""
    while len(buf) < RECORD_LEN:
        chunk = sock.recv(RECORD_LEN - len(buf))
        if not chunk:
            raise ConnectionError("meter closed the connection")
        buf += chunk
    voltage = struct.unpack_from(">H", buf, 2)[0] / 100.0     # V
    current = struct.unpack_from(">H", buf, 4)[0] / 1000.0    # A
    power = struct.unpack_from(">I", buf, 6)[0] / 1000.0      # W
    temp_c = struct.unpack_from(">H", buf, 10)[0]
    return voltage, current, power, temp_c


def fmt_hours(h):
    if h == float("inf"):
        return "n/a"
    return f"{int(h)}h {int((h % 1) * 60):02d}m"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-a", "--addr", default=DEFAULT_ADDR, help="meter Bluetooth address")
    ap.add_argument("-i", "--interval", type=float, default=1.0, help="seconds between readings")
    ap.add_argument("-d", "--duration", type=float, default=0, help="stop after N seconds (0 = until Ctrl+C)")
    ap.add_argument("-o", "--csv", help="also write readings to this CSV file")
    ap.add_argument("--battery-mah", type=float, default=1200, help="battery capacity for the estimate")
    ap.add_argument("--usable", type=float, default=0.8,
                    help="fraction of rated capacity actually usable (default 0.8)")
    args = ap.parse_args()

    sock = socket.socket(socket.AF_BLUETOOTH, socket.SOCK_STREAM, socket.BTPROTO_RFCOMM)
    sock.settimeout(5)
    print(f"Connecting to UM34C at {args.addr} ...", file=sys.stderr)
    sock.connect((args.addr, 1))

    writer = None
    csv_file = None
    if args.csv:
        csv_file = open(args.csv, "w", newline="")
        writer = csv.writer(csv_file)
        writer.writerow(["elapsed_s", "voltage_v", "current_ma", "power_mw", "temp_c"])

    start = time.monotonic()
    last = start
    mah = 0.0
    mwh = 0.0
    peak_ma = 0.0
    min_ma = float("inf")
    n = 0

    print(f"{'time':>7} {'V':>6} {'mA':>7} {'mW':>7} {'avg mA':>7} {'peak mA':>8}")
    try:
        while True:
            v, a, w, t = read_record(sock)
            now = time.monotonic()
            if n == 0:
                first = now  # integrate from the first reading, not from connect time
            dt_h = (now - last) / 3600.0 if n else 0.0
            last = now
            ma, mw = a * 1000, w * 1000
            mah += ma * dt_h
            mwh += mw * dt_h
            peak_ma = max(peak_ma, ma)
            min_ma = min(min_ma, ma)
            n += 1
            elapsed = now - start
            span_h = (now - first) / 3600.0
            avg_ma = mah / span_h if span_h > 0 else ma
            print(f"{elapsed:7.1f} {v:6.2f} {ma:7.1f} {mw:7.0f} {avg_ma:7.1f} {peak_ma:8.1f}")
            if writer:
                writer.writerow([f"{elapsed:.2f}", f"{v:.2f}", f"{ma:.1f}", f"{mw:.0f}", t])
            if args.duration and elapsed >= args.duration:
                break
            time.sleep(max(0.0, args.interval - (time.monotonic() - now)))
    except KeyboardInterrupt:
        pass
    finally:
        sock.close()
        if csv_file:
            csv_file.close()

    elapsed = time.monotonic() - start
    span_h = (last - first) / 3600.0 if n else 0.0
    if n < 2 or span_h <= 0:
        print("Not enough readings for a summary.")
        return
    avg_ma = mah / span_h
    avg_mw = mwh / span_h
    usable = args.battery_mah * args.usable
    hours = usable / avg_ma if avg_ma > 0 else float("inf")
    print()
    print(f"Readings:        {n} over {elapsed:.0f} s")
    print(f"Current:         avg {avg_ma:.1f} mA, min {min_ma:.1f} mA, peak {peak_ma:.1f} mA")
    print(f"Power (at USB):  avg {avg_mw:.0f} mW")
    print(f"Estimated runtime on {args.battery_mah:.0f} mAh LiPo "
          f"({args.usable:.0%} usable = {usable:.0f} mAh): ~{fmt_hours(hours)}")


if __name__ == "__main__":
    main()
