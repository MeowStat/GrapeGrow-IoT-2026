"""
Replay a golden MQTT payload (Phase 02 fixture) to the local broker.
Mimics the firmware's coreiot_local_task publish cadence.

Usage:
  python scripts/replay_telemetry.py --record normal
  python scripts/replay_telemetry.py --record critical --loop --interval 5
"""
import argparse
import os
import sys
import time

import paho.mqtt.client as mqtt

GOLDEN_DIR = os.path.join(os.path.dirname(__file__), "..", "test", "golden")
DEFAULT_TOPIC = "devices/test_esp32/telemetry"
DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 1883


def load_payload(record: str) -> str:
    path = os.path.join(GOLDEN_DIR, f"{record}.json")
    with open(path) as f:
        return f.read().strip()


def main() -> int:
    p = argparse.ArgumentParser(description="Replay golden MQTT payload to local broker")
    p.add_argument("--record", choices=["normal", "critical"], default="normal",
                   help="Which golden fixture to publish (default: normal)")
    p.add_argument("--loop", action="store_true",
                   help="Publish repeatedly at --interval cadence")
    p.add_argument("--interval", type=float, default=5.0,
                   help="Seconds between publishes when --loop is set (default: 5)")
    p.add_argument("--host", default=DEFAULT_HOST, help="Broker host (default: 127.0.0.1)")
    p.add_argument("--port", type=int, default=DEFAULT_PORT, help="Broker port (default: 1883)")
    p.add_argument("--topic", default=DEFAULT_TOPIC, help="MQTT topic to publish to")
    args = p.parse_args()

    try:
        payload = load_payload(args.record)
    except FileNotFoundError as e:
        print(f"ERROR: golden fixture not found — {e}")
        print("Run `pio test -e native` first to generate test/golden/*.json")
        return 1

    print(f"Loaded '{args.record}' payload ({len(payload)} bytes):")
    print(f"  {payload[:120]}{'...' if len(payload) > 120 else ''}")

    client = mqtt.Client(client_id="replay_test_esp32")
    client.connect(args.host, args.port, keepalive=30)
    client.loop_start()

    try:
        while True:
            result = client.publish(args.topic, payload, qos=1)
            result.wait_for_publish(timeout=5)
            print(f"published (mid={result.mid}) → {args.topic}")
            if not args.loop:
                break
            time.sleep(args.interval)
    except KeyboardInterrupt:
        print("\nInterrupted.")
    finally:
        client.loop_stop()
        client.disconnect()

    return 0


if __name__ == "__main__":
    sys.exit(main())
