"""Verify the phone's status request without sending a drive command."""
from contextlib import closing
import json
import sys
import time

import websocket

request = {
    "op": "call_service",
    "id": "startup",
    "service": "/rosapi/subscribers",
    "args": {"topic": "/cmd_vel"},
}

for _ in range(20):
    try:
        with closing(websocket.create_connection("ws://127.0.0.1:9090", timeout=2)) as ws:
            ws.send(json.dumps(request))
            reply = json.loads(ws.recv())
            values = reply.get("values")
            if isinstance(values, dict) and "/driver" in values.get("subscribers", []):
                sys.exit(0)
            error = reply
    except (OSError, websocket.WebSocketException) as exc:
        error = exc
    time.sleep(1)

sys.exit(f"Driver unavailable through rosbridge: {error}")
