"""Prueba local Guition -> Mac -> Guition. Sin conexión a Switch."""
import argparse
from pathlib import Path
import time
import zlib
import serial
from solo import query
from backup import status

def read_pk(port, slot, crc):
    row = query(port, f"GET {slot}", "PK3 ").split()
    if len(row) != 4 or row[1:3] != [str(slot), crc]:
        raise ValueError("Casilla o CRC inesperado")
    data = bytes.fromhex(row[3])
    if len(data) not in (80, 100) or f"{zlib.crc32(data):08X}" != crc:
        raise ValueError("PK3 incompleto o alterado")
    return data

def run(port, source, slot, dest, crc, output):
    if source == dest:
        raise ValueError("Elige otra caja")
    query(port, "DEVICE", "OK GUITION SOLO 1")
    try:
        query(port, f"BANK {source}", f"OK BANK {source}")
        before = status(port, source)
        data = read_pk(port, slot, crc)
        if status(port, source) != before:
            raise ValueError("Cambio de origen")
        with output.open("xb") as f:
            f.write(data)
        if output.read_bytes() != data:
            raise ValueError("Error en copia local")
        print("Copia local verificada", output)
        query(port, f"BANK {dest}", f"OK BANK {dest}")
        query(port, "HELLO", "OK HELLO")
        if status(port, dest)[1]:
            raise ValueError("Destino ocupado. Se conserva el respaldo local.")
        query(port, f"PUT {crc} {data.hex()}", "OK ")
        info = port.readline().decode().strip()
        if not info.startswith("INFO slot=1 ") or status(port, dest)[1] != 1:
            raise ValueError("Revisa destino antes de repetir")
        if read_pk(port, 1, crc) != data:
            raise ValueError("La copia difiere")
    finally:
        query(port, "END", "OK END")
    query(port, f"BANK {source}", f"OK BANK {source}")
    if status(port, source) != before or read_pk(port, slot, crc) != data:
        raise ValueError("Revisa el origen")
    print("USB PASS", crc, "bytes", len(data), "destino", dest, "casilla 1")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("port")
    p.add_argument("source", type=int, choices=range(9))
    p.add_argument("slot", type=int, choices=range(1,31))
    p.add_argument("dest", type=int, choices=range(9))
    p.add_argument("crc")
    p.add_argument("output", type=Path)
    a = p.parse_args()
    try:
        with serial.Serial(a.port,115200,timeout=.5,write_timeout=3) as port:
            time.sleep(3)
            port.reset_input_buffer()
            run(port,a.source,a.slot,a.dest,a.crc.upper(),a.output)
    except (ValueError,RuntimeError,OSError,TimeoutError) as exc:
        raise SystemExit(f"Prueba detenida: {exc}. Revisa ambas cajas antes de reintentar.")
