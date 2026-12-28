# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only

"""Time read-only query round trips on both controllers' port 9999 at once.

Usage: python3 measure.py LABEL [N] [GAP_SECONDS]
Prints CSV rows: label,target,seq,rtt_ms   (rtt_ms is "fail" for a timeout or drop)
"""
import socket
import sys
import threading
import time

ALLOWED = {":GR#", ":GD#", ":GZ#", ":GA#", ":Gm#", ":DZ#", ":RS#"}   # get / status only
TARGETS = [("mount", "192.168.7.211", ":GR#"), ("ocs", "192.168.7.210", ":DZ#")]

lock = threading.Lock()


def connect(host):
    s = socket.create_connection((host, 9999), timeout=2)
    s.settimeout(2)
    return s


def run(label, name, host, cmd, n, gap):
    if cmd not in ALLOWED:
        raise SystemExit(f"refusing to send {cmd!r}: not in the read-only list")
    s = connect(host)
    nxt = time.perf_counter()
    for i in range(n):
        t0 = time.perf_counter()
        s.sendall(cmd.encode())
        buf = b""
        try:
            while not buf.endswith(b"#"):
                chunk = s.recv(64)
                if not chunk:
                    raise OSError("closed")
                buf += chunk
            val = f"{(time.perf_counter() - t0) * 1000:.3f}"
        except OSError:
            val = "fail"
            try:
                s.close()
                s = connect(host)
            except OSError:
                pass
        with lock:
            print(f"{label},{name},{i},{val}", flush=True)
        nxt += gap
        time.sleep(max(0.0, nxt - time.perf_counter()))
    s.close()


if __name__ == "__main__":
    label = sys.argv[1]
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 300
    gap = float(sys.argv[3]) if len(sys.argv) > 3 else 0.2
    threads = [threading.Thread(target=run, args=(label, nm, h, c, n, gap)) for nm, h, c in TARGETS]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
