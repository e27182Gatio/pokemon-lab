"""Pack the existing L2 atlas into individually verifiable SD records."""
from pathlib import Path
import re, struct, zlib

def pack():
    header = Path("../L2-SIM-Dual/include/assets_generated.h").read_text()
    entries = header.split("sprite_assets[772] PROGMEM={", 1)[1].split("};", 1)[0]
    packed = bytearray()
    for line in entries.splitlines():
        if not line.strip():
            continue
        values = list(map(int, re.findall(r"\d+", line)))
        record = struct.pack("<16H512B", *values)
        packed += record + struct.pack("<I", zlib.crc32(record))
    if len(packed) != 772*548:
        raise ValueError("Atlas incompleto")
    path = Path("PL17/ATLAS.BIN")
    path.parent.mkdir(exist_ok=True)
    path.write_bytes(packed)
    print("PASS", path, len(packed), "bytes")

if __name__ == "__main__":
    pack()
