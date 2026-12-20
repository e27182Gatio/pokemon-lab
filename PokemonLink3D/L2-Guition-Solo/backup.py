"""Read-only export of PK3 records from GUITION SOLO 1.2.1 and 1.3.0."""
import argparse
import json
import pathlib
import time
import zlib
import serial
from solo import query

def status(port, bank):
    fields = dict(x.split("=") for x in query(port, "STATUS", "OK STATUS ").split()[2:])
    if int(fields["bank"]) != bank:
        raise RuntimeError("Cambió el banco activo")
    return int(fields["revision"]), int(fields["count"])

def export_bank(port, bank, root):
    query(port, f"BANK {bank}", f"OK BANK {bank}")
    revision, count = status(port, bank)
    entries = []
    for slot in range(1, 31):
        if len(entries) == count:
            break
        try:
            parts = query(port, f"GET {slot}", "PK3 ").split()
        except RuntimeError as exc:
            if str(exc) == "ERR EMPTY":
                continue
            raise
        if len(parts) != 4 or int(parts[1]) != slot:
            raise RuntimeError("Respuesta incompleta")
        data = bytes.fromhex(parts[3])
        crc = f"{zlib.crc32(data):08X}"
        if len(data) not in (80, 100) or parts[2].upper() != crc:
            raise RuntimeError(f"CRC incorrecto en {bank}/{slot}")
        file = root / f"B{bank:02d}_S{slot:02d}_{crc}.pk3"
        with file.open("xb") as output:
            output.write(data)
        if file.read_bytes() != data:
            raise RuntimeError("Error al verificar el archivo")
        entries.append({"slot": slot, "crc": crc, "file": file.name})
    if status(port, bank) != (revision, count) or len(entries) != count:
        raise RuntimeError("La caja cambió o faltan registros")
    print(f"Banco {bank}, revisión {revision}, {count} PK3 verificados")
    return {"bank": bank, "revision": revision, "records": entries}

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("port")
    parser.add_argument("folder", type=pathlib.Path)
    parser.add_argument("--box", type=int, choices=range(9))
    args = parser.parse_args()
    args.folder.mkdir(parents=True, exist_ok=False)
    with serial.Serial(args.port, 115200, timeout=.5, write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        query(port, "DEVICE", "OK GUITION SOLO 1")
        banks = range(9) if args.box is None else [args.box]
        records = [export_bank(port, b, args.folder) for b in banks]
    with (args.folder / "index.json").open("x") as output:
        json.dump(records, output, indent=2)
    print("Respaldo completado", args.folder)

if __name__ == "__main__":
    main()
