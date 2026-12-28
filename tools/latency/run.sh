#!/bin/bash
# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only
# Runs the automatic latency conditions in order: idle, monitor polling, 10/25/50 MQTT
# commands per second, idle again. See README.md.
# Usage: tools/latency/run.sh MQTT_USER MQTT_PASSWORD [OUT_DIR]
# Writes OUT_DIR/results.csv (raw round trips) and OUT_DIR/loads.txt (MQTT load sent).
set -u
D=$(cd "$(dirname "$0")" && pwd)            # this script's folder
REPO=$(cd "$D/../.." && pwd)                # repo root, for the monitor binary
HOST=${LATENCY_SSH_HOST:-obsy}              # machine on the controllers' network, running the broker
U=$1; P=$2; OUT=${3:-$D/out}
N=300; GAP=0.2; LOADSECS=66
mkdir -p "$OUT"; : > "$OUT/results.csv"; : > "$OUT/loads.txt"
pause() { timeout "$1" tail -f /dev/null; }

measure() { ssh -o BatchMode=yes "$HOST" "python3 -I - $1 $N $GAP" < "$D/measure.py" >> "$OUT/results.csv"; }

cond_load() {   # label rate
  ( ssh -o BatchMode=yes "$HOST" "python3 -I - $2 $LOADSECS $U $P" < "$D/loadgen.py" | sed "s/^/$1: /" >> "$OUT/loads.txt" ) &
  pause 3; measure "$1"; wait
}

echo "$(date +%T) A idle";        measure A_idle
echo "$(date +%T) B monitor";     ( cd "$REPO" && QT_QPA_PLATFORM=offscreen timeout $LOADSECS ./build/src/main/observatory-monitor >/dev/null 2>&1 ) &
                                  pause 3; measure B_monitor; wait; echo "B_monitor: monitor polling" >> "$OUT/loads.txt"
echo "$(date +%T) C1 10/s";       cond_load C1_10ps 10
echo "$(date +%T) C2 25/s";       cond_load C2_25ps 25
echo "$(date +%T) C3 50/s";       cond_load C3_50ps 50
echo "$(date +%T) A2 idle again"; measure A2_idle
echo "$(date +%T) done. Summary: python3 -I $D/analyse.py $OUT/results.csv"
