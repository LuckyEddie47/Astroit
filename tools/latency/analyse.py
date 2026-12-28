# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only

"""Summarise results.csv: per condition and controller, round-trip statistics in ms."""
import csv
import statistics as st
import sys
from collections import OrderedDict, defaultdict

path = sys.argv[1]
data = OrderedDict()
fails = defaultdict(int)
for label, target, _, val in csv.reader(open(path)):
    key = (label, target)
    data.setdefault(key, [])
    if val == "fail":
        fails[key] += 1
    else:
        data[key].append(float(val))


def pct(q, p):
    return q[min(len(q) - 1, int(round(p * (len(q) - 1))))]


print(f"{'condition':<12}{'target':<7}{'n':>5}{'fail':>5}{'min':>7}{'median':>8}{'mean':>7}"
      f"{'p95':>7}{'p99':>7}{'max':>8}{'>50ms':>7}")
for target in ("ocs", "mount"):
    for (label, t), v in data.items():
        if t != target or not v:
            continue
        q = sorted(v)
        print(f"{label:<12}{t:<7}{len(q):>5}{fails[(label, t)]:>5}{q[0]:>7.1f}{st.median(q):>8.1f}"
              f"{st.mean(q):>7.1f}{pct(q, .95):>7.1f}{pct(q, .99):>7.1f}{q[-1]:>8.1f}"
              f"{sum(x > 50 for x in q):>7}")
    print()
