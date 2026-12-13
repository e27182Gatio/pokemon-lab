#!/usr/bin/env python3
"""L1: readiness and USB handshake only. No trade, RF scan or flash."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import importlib

ROOT = Path(__file__).resolve().parent
LOCK = json.loads((ROOT / "upstream.json").read_text())

def validate_checkout(path):
    path = Path(path).resolve()
    result = subprocess.run(["git", "-C", str(path), "rev-parse", "HEAD"], capture_output=True, text=True, check=True)
    if result.stdout.strip() != LOCK["revision"]:
        raise RuntimeError("Upstream revision differs from upstream.json; use the documented checkout")
    result = subprocess.run(["git", "-C", str(path), "status", "--porcelain", "--untracked-files=no"], capture_output=True, text=True, check=True)
    if result.stdout.strip():
        raise RuntimeError("Tracked upstream files modified; use a clean checkout")
    if not (path / "pokeldn/ldn/esp32.py").is_file():
        raise RuntimeError("PokeLDN radio API missing")
    return path

def probe(open_radio, port):
    # open_serial performs HELLO and checks the protocol version itself.
    # Keep the current rate; don't send channel/AP/STA or trade commands.
    radio = open_radio(port, fast_baud=0, check_protocol=True)
    try:
        info = radio.info
        target = str(info.target)
        if target != LOCK["target"]:
            raise RuntimeError("Unexpected radio target: " + target)
        status = radio.status()
        if not isinstance(status, str) or not status.strip():
            raise RuntimeError("Empty radio STATUS")
        return {"state": "RADIO_READY", "target": target, "protocol": info.version,
                "status_received": True, "switch_detected": False, "trade_validated": False}
    finally:
        radio.close()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["status", "ports", "probe"])
    parser.add_argument("--upstream", type=Path, default=ROOT.parent.parent.parent / "pokeldn")
    parser.add_argument("--port", help="Explicit serial device, e.g. /dev/cu.usbmodem1234")
    args = parser.parse_args()
    if args.command == "status":
        print(json.dumps({"phase": "L1", "state": "HOST_ADAPTER_READY", **LOCK,
            "radio_tested": False, "switch_detected": False, "trade_validated": False}, indent=2))
        return 0
    try:
        if args.command == "ports":
            from serial.tools import list_ports
            for p in list_ports.comports():
                print(p.device, p.description)
            return 0
        if not args.port:
            parser.error("probe requires explicit --port; select your own idle ESP32-S3")
        if not (args.port.startswith("/dev/cu.") or args.port.startswith("/dev/ttyUSB") or args.port.startswith("/dev/ttyACM")):
            parser.error("Specify a local macOS/Linux serial device")
        upstream = validate_checkout(args.upstream)
        # Load only the pinned external checkout, never a similarly named PyPI module.
        sys.path.insert(0, str(upstream))
        module = importlib.import_module("pokeldn.ldn.esp32")
        if not Path(module.__file__).resolve().is_relative_to(upstream):
            raise RuntimeError("Wrong radio module origin")
        print(json.dumps(probe(module.Radio.open_serial, args.port), indent=2))
        return 0
    except Exception as exc:
        print("L1 ERROR:", exc, file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())
