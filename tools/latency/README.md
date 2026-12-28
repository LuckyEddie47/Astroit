# Controller latency test

Measures whether the MQTT plugin slows the controllers' LX200 command port (9999) down.
It times read-only queries on port 9999 of both controllers while the MQTT load is varied.

**Only read-only queries are ever sent.** `measure.py` and `loadgen.py` each refuse any
command that isn't in their `ALLOWED` list: `:GR# :GD# :GZ# :GA# :Gm# :DZ# :RS#`. They
query the mount with `:GR#` and the OCS controller with `:DZ#`. Keep it that way: this
runs against real hardware.

## Files

| File | Runs on | What it does |
|---|---|---|
| `measure.py` | the SSH host | Times queries on both controllers at once. Prints CSV `label,target,seq,rtt_ms` |
| `loadgen.py` | the SSH host | Publishes queries to both `<id>/cmd` topics at a fixed rate through the local broker |
| `run.sh` | this machine | Runs conditions A, B, C1–C3 and A′ over SSH (about 7 minutes) |
| `analyse.py` | this machine | Summarises a results CSV: median, 95th/99th percentile, max, count over 50 ms |

Controller addresses and MQTT topics are constants at the top of `measure.py`
(`TARGETS`: 192.168.7.211 mount, 192.168.7.210 OCS) and `loadgen.py` (`TARGETS`:
`OnStepG11/cmd`, `Triangulum/cmd`).

## Running

The scripts are piped over SSH and not copied to the host. The host needs `python3` and
`mosquitto_pub`; the default host is `obsy` (override with `LATENCY_SSH_HOST`).

Before starting, close the controllers' web pages and disconnect INDI/KStars, so nothing
else queries them during the test.

```bash
tools/latency/run.sh <mqtt-user> <mqtt-password> [out-dir]     # default out-dir: tools/latency/out
python3 -I tools/latency/analyse.py tools/latency/out/results.csv
```

Condition B runs the monitor from `build/`, so build it first.

### Broker-stopped condition (manual)

This needs `sudo` on the broker host, so it isn't in `run.sh`:

1. On the host: `sudo systemctl stop mosquitto`
2. Time 2½ minutes at 20 queries/s (faster sampling, so short stalls are caught):
   ```bash
   ssh obsy "python3 -I - D_broker_stopped 3000 0.05" < tools/latency/measure.py > tools/latency/out/results_d.csv
   python3 -I tools/latency/analyse.py tools/latency/out/results_d.csv
   ```
3. On the host: `sudo systemctl start mosquitto`. Both plugins reconnect within about a minute.

## Results, 2026-12-27

300 queries per condition (3,000 for the broker-stopped run); times in ms.

| Condition | OCS median | OCS max | Mount median | Mount max |
|---|---|---|---|---|
| Idle | 2.0 | 7.8 | 7.5 | 16.9 |
| Monitor polling | 1.9 | 2.5 | 6.2 | 13.7 |
| 10 MQTT cmd/s | 2.2 | 2.9 | 7.1 | 27.8 |
| 25 MQTT cmd/s | 2.0 | 2.6 | 5.8 | 21.2 |
| 50 MQTT cmd/s | 2.1 | 2.5 | 6.1 | 9.8 |
| Idle again | 2.1 | 2.5 | 8.0 | 31.5 |
| Broker stopped | 2.2 | **170.6** | 5.8 | 47.2 |

No measurable effect while connected. With the broker stopped, the OCS controller
(Teensy + W5500) stalled once for 170 ms, which matches the plugin's blocking W5x00
connect (`MQTT_ETHERNET_CONNECT_TIMEOUT`, 200 ms).

## Results, 2026-12-28: OCS with a 15 ms W5x00 connect timeout

The OCS controller reflashed with the MQTT plugin from `mqtt_robustness` commit `e17c898`,
which lowers `MQTT_ETHERNET_CONNECT_TIMEOUT` from 200 ms to 15 ms. The mount firmware
was unchanged. Queries at 20/s; times in ms.

| Condition | Queries | OCS median | OCS p99 | OCS max | Mount median | Mount max |
|---|---|---|---|---|---|---|
| Broker stopped during the run | 3,000 | 2.1 | 11.6 | **23.5** | 6.3 | 49.4 |
| Connected, after the broker restarted | 1,200 | 2.1 | 2.4 | 20.2 | 7.1 | 53.1 |

Losing the broker now holds up the OCS command port for about 24 ms at most, down from
170 ms. That fits the new limit: up to 15 ms to close the dead connection plus up to 15 ms
for the immediate reconnect, on top of the normal 2 ms reply. Latency while connected is
unchanged. The mount's occasional 40–50 ms replies are Wi-Fi noise, as in the earlier runs.

The broker-stopped run also showed an 11.5 ms OCS reply once a second, both before and
after the broker stopped, and it ended on its own about 75 s after the broker stopped. It
didn't appear in the connected run on the same firmware, so it was most likely another
client querying the OCS (for example its web page), not the plugin. That wasn't confirmed.
