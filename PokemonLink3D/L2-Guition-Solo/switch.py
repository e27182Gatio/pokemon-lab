"""Switch Link 2.2.0. Local USB, optional external Legends Z-A host."""
import argparse
import contextlib
import datetime
import hashlib
import json
import os
from pathlib import Path
import secrets
import subprocess
import sys
import time
import zlib
import serial

ROOT = Path(__file__).resolve().parent
DEFAULT = Path.home() / "Documents" / "PokemonLink-Sesiones"


def crc(data):
    return f"{zlib.crc32(data):08X}"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def save(path, data):
    with path.open("xb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    if path.read_bytes() != data:
        raise RuntimeError(f"Error de lectura en {path}")


def event(folder, action, **fields):
    item = {"hora": datetime.datetime.now().astimezone().isoformat(), "evento": action, **fields}
    with (folder / "historial.jsonl").open("a", encoding="utf8") as f:
        f.write(json.dumps(item, ensure_ascii=False) + "\n")
    print(action, *fields.values(), flush=True)


def request(port, command, *prefixes):
    port.write((command+"\n").encode("ascii"))
    end = time.monotonic()+6
    while time.monotonic() < end:
        line = port.readline().decode("ascii", "replace").strip()
        if line.startswith("ERR"):
            raise RuntimeError(line)
        if line.startswith(prefixes):
            return line
    raise TimeoutError(f"Sin respuesta a {command.split()[0]}. Revisa el puerto y la V2.2.0.")


def state(port, n):
    if request(port, f"PL15 STATE {n}", "OK STATE") != "OK STATE":
        raise RuntimeError("Estado no confirmado")


@contextlib.contextmanager
def board(device):
    with serial.Serial(device, 115200, timeout=.4, write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        version = request(port, "VERSION", "OK VERSION ")
        if version.split()[2] != "2.2.0":
            raise RuntimeError("Instala Guition Solo 2.2.0")
        print(version)
        try:
            yield port
        except BaseException:
            with contextlib.suppress(Exception):
                state(port, 9)
            raise


def unpack(line):
    parts = line.split()
    if len(parts)!=6 or parts[0]!="PICK" or parts[1] not in ("ZA","FRLG"):
        raise ValueError("Selección inválida")
    _,game,b,s,check,raw = parts
    b,s,data = int(b),int(s),bytes.fromhex(raw)
    if not (0<=b<=8 and 1<=s<=30 and len(data) in (80,100) and check==crc(data)):
        raise ValueError("CRC, posición o tamaño incorrectos")
    return game,b,s,data


def pick(port, folder):
    if folder.exists():
        raise FileExistsError("Usa una carpeta de sesión nueva")
    print("En la Guition abre la ficha, toca SWITCH LINK, elige el juego y pulsa PREPARAR.",flush=True)
    while True:
        line = request(port,"PL15 WAIT","OK WAIT","PICK ")
        if line.startswith("PICK "):
            break
        time.sleep(.35)
    game,b,s,data = unpack(line)
    if request(port,"PL15 WAIT","OK WAIT","PICK ")!=line:
        raise RuntimeError("La selección cambió. Repite la preparación.")
    folder.mkdir(parents=True,exist_ok=False)
    save(folder/"origen.pk3",data)
    info = dict(game=game,bank=b,slot=s,crc=crc(data),sha256=sha(data))
    save(folder/"plan.json",json.dumps(info,indent=2).encode())
    event(folder,"PREPARADO",**info)
    state(port,3)
    print("Copia local en",folder)
    if game=="FRLG":
        print("Para intercambiar con acompañante usa link.py preparar según README.md.")
    return info


def source(folder):
    meta=json.loads((folder/"plan.json").read_text())
    data=(folder/"origen.pk3").read_bytes()
    if meta["game"]!="ZA" or sha(data)!=meta["sha256"] or crc(data)!=meta["crc"]:
        raise ValueError("El plan no es Z-A o el original cambió")
    return data


def project(host):
    py=host/(".venv/Scripts/python.exe" if os.name=="nt" else ".venv/bin/python")
    script=host/"bin/za_host.py"
    if not py.is_file() or not script.is_file():
        raise RuntimeError("Falta el proyecto externo PokeLDN con su .venv y bin/za_host.py")
    code=script.read_text()
    if not all(flag in code for flag in ("--offer-out","--trade-offer","--code","--hold-after-trade","save_received")):
        raise RuntimeError("Versión del host Z-A incompatible")
    return py,script


def environment():
    env=dict(os.environ, POKELDN_ALLOW_ILLEGAL="0", POKELDN_HOME_TRACKER="empty")
    env.pop("POKELDN_RADIO",None)
    return env


def validate(host,folder):
    source(folder)
    py,_=project(host)
    if (folder/"oferta.pa9").exists():
        raise FileExistsError("Ya hay una oferta. No se sobrescribirá.")
    subprocess.run([str(py),str(ROOT/"za_check.py"),str(folder/"origen.pk3"),str(folder/"oferta.pa9")],
                   check=True,cwd=host,env=environment(),timeout=150)
    data=(folder/"oferta.pa9").read_bytes()
    if len(data) not in (328,344):
        raise ValueError("PA9 fuera de tamaño")
    save(folder/"oferta.sha256",sha(data).encode())
    event(folder,"VALIDADO_LOCAL",crc=crc(data))


def archive(port,data):
    if len(data) not in (328,344):
        raise ValueError("Tamaño PA9 incorrecto")
    h=crc(data)
    request(port,f"PL15 START {len(data)} {h}","OK START")
    for i in range(0,len(data),80):
        block=data[i:i+80]
        answer=request(port,f"PL15 DATA {i} {block.hex()}","OK DATA ")
        if answer!=f"OK DATA {i+len(block)}":
            raise RuntimeError("Desfase en envío a la SD")
    if request(port,"PL15 SAVE","OK SAVED ")!="OK SAVED "+h:
        raise RuntimeError("CRC de retorno incorrecto")
    return f"/PL15/{h}.PA9"


def receive(port,folder):
    data=(folder/"recibido.pa9").read_bytes()
    if not (folder/"recibido.sha256").exists() and (folder/"host.sha256").exists():
        if sha(data)!=(folder/"host.sha256").read_text().strip():
            raise ValueError("El archivo del host cambió")
        if input("Comprueba el intercambio en el juego. Para archivar escribe RECIBIDO: ")!="RECIBIDO":
            return
        save(folder/"recibido.sha256",sha(data).encode())
        event(folder,"CONFIRMADO_USUARIO")
    if sha(data)!=(folder/"recibido.sha256").read_text().strip():
        raise ValueError("Recepción pendiente o archivo modificado")
    state(port,7)
    path=archive(port,data)
    event(folder,"SD_VERIFICADA",archivo=path)


def check_ports(a,b):
    def key(x):
        return os.path.realpath(x).replace("/dev/tty.","/dev/cu.")
    if not b.startswith("/dev/") or key(a)==key(b) or os.path.samefile(a,b):
        raise ValueError("La radio y la Guition requieren puertos físicos diferentes")


def run_host(cmd,host,env,port,folder):
    # Keep the Mac-side receipts even if the display cable is unplugged mid-trade.
    import queue,threading
    messages=queue.Queue()
    def reader(stream):
        for line in stream:
            messages.put(line.strip())
        messages.put(None)
    with subprocess.Popen(cmd,cwd=host,env=env,stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT,text=True,errors="replace") as proc:
        threading.Thread(target=reader,args=(proc.stdout,),daemon=True).start()
        last=time.monotonic()
        try:
            while True:
                try:
                    line=messages.get(timeout=.4)
                    if line is None:
                        break
                    print(line,flush=True)
                    stage=None
                    if line.startswith("[za-host] hosting code "):
                        stage=5
                    elif line.startswith("[za-host] a console is seated at "):
                        stage=6
                    elif line.startswith("[za-host] the console at ") and " left;" in line:
                        stage=5
                    if stage:
                        event(folder,"RADIO_EN_ESPERA" if stage==5 else "CONSOLA_CONECTADA")
                        if port:
                            try: state(port,stage)
                            except (OSError,RuntimeError): port=None
                except queue.Empty:
                    pass
                if port and time.monotonic()-last>2:
                    try:request(port,"PL15 PING","OK PING")
                    except (OSError,RuntimeError):port=None
                    last=time.monotonic()
        except KeyboardInterrupt:
            proc.terminate()
            raise
        return proc.wait()


def trade(port,host,folder,radio):
    py,script=project(host)
    check_ports(port.port,radio)
    source(folder)
    offer=folder/"oferta.pa9"
    if sha(offer.read_bytes())!=(folder/"oferta.sha256").read_text().strip():
        raise ValueError("Oferta modificada")
    if (folder/"intento").exists() or any(folder.glob("recibido*.pa9")):
        raise RuntimeError("Sesión ya usada. Revisa la partida y crea un plan nuevo.")
    print((folder/"oferta.json").read_text())
    print("Intercambio real con efectos en la partida. Comprueba el Pokémon y la otra consola.")
    if input("Para iniciar escribe INTERCAMBIAR: ")!="INTERCAMBIAR":
        return
    code=f"{secrets.randbelow(100000000):08d}"
    out=folder/"recibido.pa9"
    env=environment()
    env["POKELDN_RADIO"]="esp32:"+radio
    cmd=[str(py),"-u",str(script),"--code",code,"--trade-offer",str(offer),
         "--offer-out",str(out),"--hold-after-trade","3","--seconds","300"]
    save(folder/"intento",b"Revisa la partida antes de repetir.\n")
    event(folder,"INICIO_HOST")
    print("Código local",code,". Espera a que el host esté listo antes de buscar en Z-A.",flush=True)
    state(port,4)
    result=run_host(cmd,host,env,port,folder)
    if result or not out.is_file() or len(list(folder.glob("recibido*.pa9")))!=1:
        raise RuntimeError("Intercambio sin verificar. Revisa la partida y los archivos del Mac.")
    data=out.read_bytes()
    if len(data) not in (328,344):
        raise ValueError("Respuesta incompleta. Se conserva en el Mac.")
    event(folder,"ARCHIVO_HOST",crc=crc(data))
    save(folder/"host.sha256",sha(data).encode())
    with contextlib.suppress(OSError,RuntimeError):
        state(port,7)
    if input("Si el juego confirma el intercambio escribe RECIBIDO para archivar: ")=="RECIBIDO":
        save(folder/"recibido.sha256",sha(data).encode())
        event(folder,"CONFIRMADO_USUARIO")
        receive(port,folder)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port",default="/dev/cu.usbserial-110")
    p.add_argument("--host",type=Path,default=Path.home()/"Documents/pokeldn")
    subs=p.add_subparsers(dest="action",required=True)
    for action in ("preparar","validar","za","guardar","historial"):
        sub=subs.add_parser(action)
        sub.add_argument("sesion")
        if action=="za":sub.add_argument("--radio",required=True)
    args=p.parse_args()
    if Path(args.sesion).name!=args.sesion or args.sesion in ("","..","."):
        p.error("Usa un nombre de sesión, por ejemplo prueba01")
    folder=DEFAULT/args.sesion
    host=args.host.expanduser().resolve()
    if args.action=="historial":
        print((folder/"historial.jsonl").read_text())
        return
    try:
        if args.action=="validar":
            validate(host,folder)
            return
        with board(args.port) as port:
            if args.action=="preparar":pick(port,folder)
            elif args.action=="guardar":receive(port,folder)
            else:trade(port,host,folder,args.radio)
    except (Exception,KeyboardInterrupt):
        if folder.is_dir() and args.action!="preparar":
            event(folder,"REVISAR",fase=args.action)
        raise


if __name__=="__main__":
    try:
        main()
    except (OSError,RuntimeError,ValueError,KeyError,subprocess.SubprocessError,EOFError) as error:
        sys.exit(f"Switch Link detenido: {error}")
