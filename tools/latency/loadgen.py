# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only

"""Publish read-only query commands to both controllers over MQTT at a fixed rate.

Usage: python3 loadgen.py RATE_PER_SECOND DURATION_SECONDS USERNAME PASSWORD
Runs on obsy against the local broker. Prints how many commands were sent per topic.
"""
import subprocess
import sys
import time

ALLOWED = {":GR#", ":GD#", ":GZ#", ":GA#", ":Gm#", ":DZ#", ":RS#"}   # get / status only
TARGETS = [("OnStepG11/cmd", ":GR#"), ("Triangulum/cmd", ":DZ#")]

rate, duration, user, pw = float(sys.argv[1]), float(sys.argv[2]), sys.argv[3], sys.argv[4]
for _, cmd in TARGETS:
    if cmd not in ALLOWED:
        raise SystemExit(f"refusing to send {cmd!r}: not in the read-only list")

pubs = []
for topic, cmd in TARGETS:
    p = subprocess.Popen(["mosquitto_pub", "-h", "localhost", "-u", user, "-P", pw,
                          "-t", topic, "-q", "1", "-l"], stdin=subprocess.PIPE, text=True)
    pubs.append((topic, cmd, p))

sent = {topic: 0 for topic, _, _ in pubs}
gap = 1.0 / rate
start = nxt = time.perf_counter()
while time.perf_counter() - start < duration:
    for topic, cmd, p in pubs:
        p.stdin.write(cmd + "\n")
        p.stdin.flush()
        sent[topic] += 1
    nxt += gap
    time.sleep(max(0.0, nxt - time.perf_counter()))

for _, _, p in pubs:
    p.stdin.close()
    p.wait(timeout=10)
elapsed = time.perf_counter() - start
print(", ".join(f"{t}: {n} sent ({n / elapsed:.1f}/s)" for t, n in sent.items()), flush=True)
