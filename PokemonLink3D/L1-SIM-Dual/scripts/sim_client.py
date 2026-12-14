#!/usr/bin/env python3
"""Synthetic Gen III records and local RFC2217 L1-SIM client. Never contacts a Switch."""
import argparse
import itertools
import struct
import time
import zlib
from pathlib import Path

ORDER = tuple("".join(p) for p in itertools.permutations("GAEM"))
SPECIES = {"totodile": (158, 15), "pikachu": (25, 15), "charizard": (6, 36)}
URL = "rfc2217://127.0.0.1:4000"

def text(s, n):
    encoded = bytes(0xbb + ord(c) - ord("A") for c in s.upper()[:n])
    return encoded.ljust(n, b"\xff")

def make_pk3(species="totodile", shiny=False, size=100, permutation=0):
    """Encrypted synthetic record, NOT a legality-checked Pokémon."""
    if size not in (80, 100) or not 0 <= permutation < 24:
        raise ValueError("size 80/100 and permutation 0..23 required")
    sid, level = SPECIES[species]
    pid = 0x12345660 + permutation
    # 0x12345660 divisible by 24? Choose residue explicitly.
    pid += (permutation - pid % 24) % 24
    tid = 12345
    secret = (pid & 65535) ^ (pid >> 16) ^ tid ^ (0 if shiny else 0x4000)
    ot = tid | secret << 16
    g = bytearray(12)
    struct.pack_into("<HHI", g, 0, sid, 0, level**3)
    g[9] = 70
    a = bytearray(12)
    struct.pack_into("<4H", a, 0, 10, 45, 55, 0)
    a[8:12] = bytes((35, 40, 25, 0))
    e = bytes((0, 12, 8, 4, 6, 10)) + bytes(6)
    m = bytearray(12)
    m[1] = 1
    # Origin code 4 = FireRed; illustrative only.
    struct.pack_into("<H", m, 2, level | (4 << 7) | (4 << 11))
    iv = sum(v << (5*i) for i, v in enumerate((31, 29, 27, 25, 23, 21)))
    struct.pack_into("<I", m, 4, iv)
    blocks = dict(G=g, A=a, E=e, M=m)
    raw = b"".join(blocks[k] for k in ORDER[pid % 24])
    checksum = sum(struct.unpack("<24H", raw)) & 65535
    pk = bytearray(size)
    struct.pack_into("<II", pk, 0, pid, ot)
    pk[8:18] = text(species, 10)
    pk[18:20] = bytes((2, 2))
    pk[20:27] = text("SIM", 7)
    struct.pack_into("<H", pk, 28, checksum)
    key = struct.pack("<I", pid ^ ot)
    pk[32:80] = bytes(v ^ key[i % 4] for i, v in enumerate(raw))
    if size == 100:
        pk[84:86] = bytes((level, 255))
        hp = 112 if species == "charizard" else 44
        struct.pack_into("<7H", pk, 86, hp, hp, 32, 30, 25, 29, 28)
    return bytes(pk)

def crc(pk):
    return zlib.crc32(pk) & 0xffffffff

def frame(pk, wrong_crc=False):
    return f"PUT {crc(pk) ^ int(wrong_crc):08X} {pk.hex()}"

def open_serial(port):
    import serial
    return serial.serial_for_url(f"rfc2217://127.0.0.1:{port}", baudrate=115200,
                                 timeout=0.25)

def wait_reply(ser, prefix, timeout=60):
    end = time.monotonic() + timeout
    pending = bytearray()
    while time.monotonic() < end:
        part = ser.read(1)
        if not part:
            continue
        if part == b"\n":
            line = pending.decode("ascii", errors="replace").strip()
            pending.clear()
            if line:
                print(line, flush=True)
            if line.startswith(prefix):
                return line
            if line.startswith(("OK ", "ERR ")):
                # A stale timeout may be queued before reconnect. Only tolerate it
                # while waiting for the new handshake or a status query.
                if line in ("ERR LINE_TIMEOUT", "ERR LINK_TIMEOUT") and prefix in ("OK HELLO", "OK STATUS", "OK END"):
                    continue
                if prefix == "OK END" and line.startswith("ERR "):
                    continue  # flush a truncated prior frame before END
                raise RuntimeError("Unexpected reply: " + line)
        elif len(pending) < 4096:
            pending.extend(part)
    raise TimeoutError("No expected reply; keep Wokwi tab visible and check port")

def command(ser, msg, expected):
    ser.write((msg + "\n").encode("ascii"))
    return wait_reply(ser, expected)

def hello(ser):
    # Clear any incomplete frame left by a prior interrupted host.
    ser.reset_input_buffer()
    ser.write(b"\nEND\n")
    wait_reply(ser, "OK END")
    command(ser, "HELLO", "OK HELLO L1-SIM")

def query(ser):
    result = command(ser, "STATUS", "OK STATUS")
    if result == "OK STATUS STORED":
        return wait_reply(ser, "INFO ")
    return "EMPTY"

def suite(ser):
    hello(ser)
    pk = make_pk3("totodile", False, 100, 7)
    command(ser, frame(pk), "OK ")
    info = query(ser)
    assert f"crc={crc(pk):08X}" in info
    command(ser, frame(pk), "OK DUPLICATE")
    corrupt = bytearray(pk); corrupt[42] ^= 1
    command(ser, frame(corrupt), "ERR PK_CHECKSUM")
    command(ser, frame(pk, True), "ERR TRANSPORT_CRC")
    command(ser, "PUT 00000000 1234", "ERR SIZE")
    assert query(ser) == info
    pk = make_pk3("pikachu", True, 80, 23)
    command(ser, frame(pk), "OK STORED")
    info = query(ser)
    assert "species=25 shiny=1 bytes=80" in info
    assert f"crc={crc(pk):08X}" in info
    command(ser, "END", "OK END")
    command(ser, frame(pk), "ERR NO_SESSION")
    print("SUITE PASS: valid, duplicate, checksum, CRC, size, preservation, shiny 80 B, closed session")

def persistence(ser):
    """Check current stored record, restart only S3, and compare the full INFO line."""
    ser.reset_input_buffer()
    ser.write(b"\nEND\n")
    wait_reply(ser, "OK END")
    before = query(ser)
    if before == "EMPTY":
        raise RuntimeError("Send a test Pokemon before running persistence")
    command(ser, "REBOOT", "OK REBOOT")
    boot = wait_reply(ser, "L1-SIM DUAL LINK READY", timeout=90)
    if "restored=1" not in boot or "NVS=OK" not in boot or "FIX2" not in boot:
        raise RuntimeError("Restore not confirmed: " + boot)
    after = query(ser)
    if before != after:
        raise RuntimeError(f"Stored record changed: {before!r} -> {after!r}")
    print("NVS PERSISTENCE PASS: reboot, restored=1, identical INFO and CRC")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("command", choices=("send", "generate", "suite", "status", "disconnect", "persistence"))
    p.add_argument("--species", choices=SPECIES, default="totodile")
    p.add_argument("--shiny", action="store_true")
    p.add_argument("--size", type=int, choices=(80, 100), default=100)
    p.add_argument("--permutation", type=int, choices=range(24), default=0)
    p.add_argument("--output", type=Path, default=Path("sample.pk3"))
    p.add_argument("--port", type=int, default=4000)
    args = p.parse_args()
    pk = make_pk3(args.species, args.shiny, args.size, args.permutation)
    if args.command == "generate":
        args.output.write_bytes(pk)
        print("Synthetic PK3:", args.output, len(pk), f"CRC={crc(pk):08X}")
        return
    if not 1 <= args.port <= 65535:
        p.error("invalid port")
    try:
        with open_serial(args.port) as ser:
            if args.command == "suite":
                suite(ser)
            elif args.command == "persistence":
                persistence(ser)
            elif args.command == "status":
                # STATUS may be queried without opening a new session.
                ser.reset_input_buffer()
                ser.write(b"\n")  # clear discard mode after an interrupted frame
                query(ser)
            else:
                hello(ser)
                if args.command == "send":
                    result = command(ser, frame(pk), "OK ")
                    if result not in ("OK STORED", "OK DUPLICATE"):
                        raise RuntimeError(result)
                    query(ser)
                    command(ser, "END", "OK END")
                else:
                    ser.write(frame(pk)[:60].encode("ascii"))
                    ser.flush()
                    print("Host closing during incomplete PUT; wait for LINE_TIMEOUT on TFT/serial, then reconnect.")
    except (Exception,) as exc:
        p.exit(1, f"L1-SIM ERROR: {exc}\n")

if __name__ == "__main__":
    main()
