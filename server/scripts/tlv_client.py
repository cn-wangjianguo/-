#!/usr/bin/env python3
import argparse
import socket
import struct
import sys
from urllib.parse import urlencode, parse_qs


TYPES = {
    "register": 1,
    "login": 3,
    "cameras": 10,
    "ptz": 12,
    "records": 20,
    "record-start": 22,
    "record-stop": 24,
    "kitchen-report": 30,
    "kitchen": 32,
    "logs": 40,
    "heartbeat": 90,
}


def request(host, port, msg_type, fields):
    body = urlencode(fields).encode("utf-8")
    packet = struct.pack("!II", msg_type, len(body)) + body
    with socket.create_connection((host, port), timeout=8) as sock:
        sock.sendall(packet)
        header = sock.recv(8)
        if len(header) != 8:
            raise RuntimeError("short response header")
        resp_type, length = struct.unpack("!II", header)
        chunks = []
        remaining = length
        while remaining:
            chunk = sock.recv(remaining)
            if not chunk:
                raise RuntimeError("connection closed during response")
            chunks.append(chunk)
            remaining -= len(chunk)
        return resp_type, b"".join(chunks).decode("utf-8", errors="replace")


def main():
    parser = argparse.ArgumentParser(description="SmartHomeMonitor TLV test client")
    parser.add_argument("command", choices=sorted(TYPES))
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8000)
    parser.add_argument("--username", default="demo")
    parser.add_argument("--password", default="demo123")
    parser.add_argument("--token", default="")
    parser.add_argument("--camera-id", default="1")
    parser.add_argument("--direction", default="s")
    parser.add_argument("--seconds", default="15")
    args = parser.parse_args()

    fields = {}
    if args.command in {"register", "login"}:
        fields = {"username": args.username, "password": args.password}
    elif args.command == "heartbeat":
        fields = {}
    else:
        fields["token"] = args.token

    if args.command == "ptz":
        fields.update({"camera_id": args.camera_id, "channel": "0", "speed": "5", "direction": args.direction})
    elif args.command in {"records", "record-stop"}:
        fields.update({"camera_id": args.camera_id, "channel": "0"})
    elif args.command == "record-start":
        fields.update({"camera_id": args.camera_id, "channel": "0", "seconds": args.seconds})
    elif args.command == "kitchen-report":
        fields.update({
            "device_id": "kitchen-001",
            "device_name": "厨房环境传感器",
            "temperature": "26.5",
            "humidity": "50",
            "smoke": "0.01",
            "gas": "0.01",
            "flame": "0",
            "water_level": "70",
            "status": "normal",
        })
    elif args.command == "logs":
        fields["limit"] = "20"

    resp_type, body = request(args.host, args.port, TYPES[args.command], fields)
    print("type:", resp_type)
    print("raw:", body)
    print("fields:", {k: v[-1] for k, v in parse_qs(body).items()})


if __name__ == "__main__":
    sys.exit(main())
