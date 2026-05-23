# Phase 03 — LocalBrokerMQTT Integration Scripts

End-to-end broker replay verification without an ESP32. Publishes Phase 02 golden fixtures to a local MQTT broker and verifies the 7-field wire format.

## Prerequisites

- Python 3.8.5 (miniconda env used by TinyMQTT)
- `pip install paho-mqtt==1.6.1`
- TinyBroker and TinyGateway running (see **Stack Setup** below)
- Phase 02 golden fixtures present at `test/golden/normal.json` and `test/golden/critical.json`
  (run `pio test -e native` to generate them if missing)

## Stack Setup

**If the stack is already running (e.g., on WSL2):** skip this section — go straight to [Running the Tests](#running-the-tests).

To start TinyBroker + TinyGateway manually:

```bash
# From the LocalBrokerMQTT directory (clone: https://github.com/MeowStat/LocalBrokerMQTT)
python TinyBroker.py &
# Wait for port 1883 to open, then:
python TinyGateway.py &
```

> **CoreIOT token:** TinyGateway reads the device token from `include/secrets.h`
> (`COREIOT_TOKEN`). If the token is absent or expired, TinyGateway will fail to
> connect upstream. TC-INT-01..03 and TC-INT-05..06 still pass (local broker only);
> TC-INT-04 (ThingsBoard dashboard screenshot) must be skipped.

## Running the Tests

Open two terminals (both inside WSL2 if the broker is there, or from Windows if ports are forwarded).

**Terminal 1 — start the verifier first:**
```bash
python scripts/verify_gateway_wrap.py --timeout 10 --device test_esp32
```

**Terminal 2 — replay a golden record:**
```bash
python scripts/replay_telemetry.py --record normal
```

Expected output (Terminal 1):
```
Listening on broker 127.0.0.1:1883 for 10s ...
  [devices/test_esp32/telemetry] {"temperature":27.20,...}
OK — 7-field wire format verified for device 'test_esp32'
```

### Replay options

| Flag | Description |
|---|---|
| `--record normal` | Publish the NORMAL golden fixture (default) |
| `--record critical` | Publish the CRITICAL golden fixture |
| `--loop --interval 5` | Repeat every 5 s (firmware-like cadence) |
| `--host <ip>` | Override broker host (default: `127.0.0.1`) |
| `--port <n>` | Override broker port (default: `1883`) |

### All 4 anomaly labels (TC-INT-06)

The golden fixtures cover `Normal` and `Heat Stress`. To cover all 4 labels, publish the critical fixture with `anomaly_label` variants manually or edit `test/golden/critical.json` in place before replaying.

## Test Case Checklist

| TC | Description | How to run |
|---|---|---|
| TC-INT-01 | Stack starts (broker on 1883, gateway connects upstream) | Check process logs |
| TC-INT-02 | Replay normal → subscriber sees identical payload | `replay --record normal` + verify |
| TC-INT-03 | `verify_gateway_wrap.py` exits 0 | See above |
| TC-INT-04 | ThingsBoard dashboard shows new entry within 5 s | Manual screenshot → `docs/evidence/` |
| TC-INT-05 | Replay critical → end-to-end works under alert | `replay --record critical` + verify |
| TC-INT-06 | One record per anomaly label | Replay + inspect payload |
| TC-INT-07 | Block upstream → gateway logs reconnect, local broker stays up | `sudo iptables -A OUTPUT -p tcp --dport 1883 -j DROP` (WSL2) |
| TC-INT-08 | Kill replay mid-publish → no broker/gateway crash | Ctrl+C during `--loop` replay |

## WSL2 Notes

- Run scripts **inside WSL2** when the broker is there — `127.0.0.1:1883` resolves correctly.
- From Windows host, find the WSL2 IP with `wsl hostname -I` and pass it via `--host <wsl-ip>`,
  or set up a port proxy: `netsh interface portproxy add v4tov4 listenport=1883 connectaddress=<wsl-ip> connectport=1883`.

## Troubleshooting

| Symptom | Fix |
|---|---|
| `Connection refused` on port 1883 | TinyBroker is not running — start it or check the WSL2 IP |
| `ModuleNotFoundError: paho` | `pip install paho-mqtt` |
| `FileNotFoundError: test/golden/normal.json` | Run `pio test -e native` to generate fixtures |
| Gateway not connecting upstream | Check `COREIOT_TOKEN` in `include/secrets.h`; skip TC-INT-04 if expired |
| `hbmqtt` won't install | Pin to `hbmqtt==0.9.6 websockets==8.1` on Python 3.8.5 (miniconda) |
