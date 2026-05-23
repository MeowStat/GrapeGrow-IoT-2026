"""
Tap the local broker and assert the 7-field wire format is intact.

Run after (or alongside) replay_telemetry.py:
  python scripts/verify_gateway_wrap.py --timeout 10 --device test_esp32

Exit 0 on success, non-zero on assertion failure or timeout.
"""
import argparse
import json
import sys
import time

import paho.mqtt.client as mqtt

DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 1883

REQUIRED_FIELDS = {
    "temperature",
    "humidity",
    "vineyard_state",
    "pump_status",
    "fan_status",
    "anomaly_label",
    "anomaly_score",
}


def main() -> int:
    p = argparse.ArgumentParser(description="Verify 7-field wire format on local broker")
    p.add_argument("--device", default="test_esp32",
                   help="Device ID segment in the topic (default: test_esp32)")
    p.add_argument("--timeout", type=float, default=10.0,
                   help="Seconds to wait for a message (default: 10)")
    p.add_argument("--host", default=DEFAULT_HOST, help="Broker host (default: 127.0.0.1)")
    p.add_argument("--port", type=int, default=DEFAULT_PORT, help="Broker port (default: 1883)")
    args = p.parse_args()

    seen = []  # list of (topic, parsed_payload_or_None)

    def on_message(client, userdata, msg):
        raw = msg.payload.decode(errors="replace")
        try:
            payload = json.loads(raw)
            seen.append((msg.topic, payload))
            print(f"  [{msg.topic}] {raw[:120]}{'...' if len(raw) > 120 else ''}")
        except json.JSONDecodeError as e:
            print(f"  non-JSON on {msg.topic}: {e}")
            seen.append((msg.topic, None))

    client = mqtt.Client(client_id="verify_tap")
    client.on_message = on_message
    client.connect(args.host, args.port, keepalive=30)
    client.subscribe(f"devices/{args.device}/telemetry", qos=1)
    client.subscribe(f"devices/__gateway_out__/+/telemetry", qos=1)
    client.loop_start()

    print(f"Listening on broker {args.host}:{args.port} for {args.timeout}s ...")
    deadline = time.time() + args.timeout
    while time.time() < deadline and not seen:
        time.sleep(0.1)

    client.loop_stop()
    client.disconnect()

    # Filter to inbound device messages only (exclude gateway mirror topics)
    inbound = [
        payload
        for topic, payload in seen
        if f"{args.device}/telemetry" in topic
        and "__gateway_out__" not in topic
        and payload is not None
    ]

    if not inbound:
        print(f"FAIL: no message received on devices/{args.device}/telemetry "
              f"within {args.timeout}s")
        return 1

    msg = inbound[0]
    actual = set(msg.keys())
    missing = REQUIRED_FIELDS - actual
    extra = actual - REQUIRED_FIELDS

    if missing:
        print(f"FAIL: missing required fields: {sorted(missing)}")
        return 1
    if extra:
        print(f"FAIL: unexpected extra fields (wire contract broken): {sorted(extra)}")
        return 1

    print(f"OK — 7-field wire format verified for device '{args.device}'")
    return 0


if __name__ == "__main__":
    sys.exit(main())
