"""Guition USB <-> Mac. Gen III party records in stored format (.ek3).
The separate, optional FRLG host owns the console connection.
"""
import argparse
import contextlib
import json
from pathlib import Path
import subprocess
import time
import zlib
import serial
from solo import query


def crc(data):
    return f"{zlib.crc32(data):08X}"


def parse_slot(value):
    try:
        bank, slot = map(int, value.split("/"))
        if 0 <= bank <= 8 and 1 <= slot <= 30:
            return bank, slot
    except ValueError:
        pass
    raise argparse.ArgumentTypeError("Usa banco/casilla, por ejemplo 1/1")


def read_slot(port, slot):
    line = query(port, f"GET {slot}", "PK3 ").split()
    if len(line) != 4 or int(line[1]) != slot:
        raise ValueError("Casilla o respuesta incorrecta")
    data = bytes.fromhex(line[3])
    if len(data) != 100 or crc(data) != line[2]:
        raise ValueError("Se necesita un registro de equipo de 100 bytes con CRC correcto")
    return data


@contextlib.contextmanager
def session(port, bank):
    query(port, f"BANK {bank}", f"OK BANK {bank}")
    query(port, "HELLO", "OK HELLO")
    try:
        if f"bank={bank}" not in query(port, "STATUS", "OK STATUS").split():
            raise RuntimeError("Banco activo incorrecto")
        yield
    finally:
        query(port, "END", "OK END")


def get(port, position):
    bank, slot = position
    with session(port, bank):
        return read_slot(port, slot)


def put(port, bank, data):
    if len(data) != 100:
        raise ValueError("Se requieren 100 bytes")
    with session(port, bank):
        answer = query(port, f"PUT {crc(data)} {data.hex()}", "OK ")
        if answer not in ("OK STORED", "OK DUPLICATE"):
            raise RuntimeError(answer)
        info = port.readline().decode("ascii").strip()
        if not info.startswith("INFO "):
            raise RuntimeError("Registro pendiente de verificar. Consulta LIST antes de repetir.")
        slot = int(dict(x.split("=") for x in info.split()[1:])["slot"])
        if not 1 <= slot <= 30 or read_slot(port, slot) != data:
            raise RuntimeError("Lectura distinta. Revisa LIST antes de repetir.")
        print(answer, f"banco={bank} casilla={slot} CRC={crc(data)}. Lectura verificada.")
        return slot


def prepare(port, folder, partner, offer):
    a, b = get(port, partner), get(port, offer)
    if a[:8] == b[:8]:
        raise ValueError("Usa dos Pokémon distintos. Una copia del mismo individuo no sirve.")
    folder.mkdir(parents=True, exist_ok=False)
    entries = []
    for name, pos, data in [("equipo.ek3", partner, a), ("oferta.ek3", offer, b)]:
        path = folder / name
        with path.open("xb") as output:
            output.write(data)
        if path.read_bytes() != data:
            raise RuntimeError("Error al verificar el archivo")
        entries.append(dict(file=name, bank=pos[0], slot=pos[1], crc=crc(data)))
    (folder / "plan.json").write_text(json.dumps(entries, indent=2))
    print("Equipo preparado en", folder, "Oferta", offer, crc(b), "Sin intercambio todavía.")


def host_command(folder, project):
    project, folder = project.resolve(), folder.resolve()
    files = [folder / name for name in ("equipo.ek3", "oferta.ek3")]
    plan = json.loads((folder / "plan.json").read_text())
    if len(plan) != 2:
        raise ValueError("Plan incompleto")
    for entry, f in zip(plan, files):
        if f.name != entry["file"] or f.stat().st_size != 100 or crc(f.read_bytes()) != entry["crc"]:
            raise ValueError("Los archivos cambiaron después de preparar la oferta")
    out = folder / "recibido.ek3"
    if out.exists():
        raise FileExistsError("Ya existe una recepción. Revisa la carpeta.")
    return [str(project / ".venv/bin/python"), str(project / "bin/frlg_trade_host.py"),
            "--live", "--slot", "1", "--trades", "1", "--out-format", "ek3",
            "--out-size", "100", "-o", str(out), *map(str, files)]


def trade(folder, project):
    cmd = host_command(folder, project)
    script = Path(cmd[1])
    if not script.is_file() or not Path(cmd[0]).is_file():
        raise RuntimeError("Falta el host externo FRLG o su entorno virtual")
    text = script.read_text()
    if any(flag not in text for flag in ("--out-format", "--out-size", "--slot", "--trades", "ek3")):
        raise RuntimeError("Versión de host incompatible")
    if (folder / "intento.txt").exists():
        raise RuntimeError("Ya hubo un intento. Comprueba la consola y usa un plan nuevo.")
    print("Intercambio real. Se ofrecerá oferta.ek3 con CRC", crc((folder/"oferta.ek3").read_bytes()))
    if input("Confirma el equipo y la radio separada. Escribe INTERCAMBIAR para seguir: ") != "INTERCAMBIAR":
        return
    with (folder/"intento.txt").open("x") as log:
        log.write("Comprueba el resultado en el juego antes de repetir.\n")
    subprocess.run(cmd, cwd=project, check=True)
    path = folder/"recibido.ek3"
    if not path.is_file() or path.stat().st_size != 100:
        raise RuntimeError("Sin recepción completa. Verifica el juego antes de repetir.")
    print("Archivo recibido en el Mac", path, crc(path.read_bytes()))
    print("Verifica el intercambio en el juego antes de importar.")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", default="/dev/cu.usbserial-110")
    sub = p.add_subparsers(dest="action", required=True)
    check = sub.add_parser("probar")
    check.add_argument("position", type=parse_slot)
    prep = sub.add_parser("preparar")
    prep.add_argument("folder", type=Path)
    prep.add_argument("partner", type=parse_slot)
    prep.add_argument("offer", type=parse_slot)
    live = sub.add_parser("intercambiar")
    live.add_argument("folder", type=Path)
    live.add_argument("project", type=Path)
    receive = sub.add_parser("recibir")
    receive.add_argument("folder", type=Path)
    receive.add_argument("bank", type=int, choices=range(9))
    args = p.parse_args()
    if args.action == "intercambiar":
        return trade(args.folder, args.project)
    with serial.Serial(args.port, 115200, timeout=1, write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        query(port, "DEVICE", "OK GUITION SOLO 1")
        if args.action == "preparar":
            prepare(port, args.folder, args.partner, args.offer)
        elif args.action == "recibir":
            put(port, args.bank, (args.folder/"recibido.ek3").read_bytes())
        else:
            data = get(port, args.position)
            if get(port, args.position) != data:
                raise RuntimeError("Las dos lecturas difieren")
            print("USB OK", args.position, crc(data), "Dos lecturas iguales. Sin escritura ni conexión a Switch.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, RuntimeError, KeyError, OSError, subprocess.CalledProcessError) as e:
        raise SystemExit(f"Enlace detenido: {e}")
