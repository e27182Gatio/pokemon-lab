"""Importación local de archivos individuales de Pokémon Link V2.1."""
import argparse
from pathlib import Path
import sys
import time
import zlib
import serial
from solo import query

SIZES={".pk3":(80,100),".ek3":(80,100),".pa9":(328,344)}

def crc(data):
    return f"{zlib.crc32(data):08X}"

def files(inputs):
    for path in inputs:
        if path.is_dir():
            for item in sorted(path.iterdir()):
                if item.is_file() and not item.name.startswith(".") and item.suffix.lower() in SIZES:
                    yield item
        else:
            yield path

def load(path):
    ext=path.suffix.lower()
    if ext not in SIZES:
        raise ValueError("Formato no admitido. Usa .pk3, .ek3 o .pa9")
    if path.stat().st_size not in SIZES[ext]:
        raise ValueError("Tamaño incorrecto")
    data=path.read_bytes()
    if len(data) not in SIZES[ext]:
        raise ValueError("El archivo cambió")
    if ext==".pa9":
        if data[4:6]!=bytes(2) or (sum(int.from_bytes(data[i:i+2],"little") for i in range(8,328,2))&65535)!=int.from_bytes(data[6:8],"little"):
            raise ValueError("Checksum PA9 incorrecto")
    return ext,data

def send(port,ext,data):
    h=crc(data)
    query(port,f"I17 BEGIN {ext} {len(data)} {h}","OK BEGIN")
    for i in range(0,len(data),80):
        block=data[i:i+80]
        ack=query(port,f"I17 DATA {i} {block.hex()}","OK DATA ")
        if ack!=f"OK DATA {i+len(block)}":
            raise RuntimeError("Posición de bloque incorrecta")
    answer=query(port,"I17 SAVE","OK ").split()
    if len(answer)!=5 or answer[1] not in ("STORED","DUPLICATE") or answer[2]!=h:
        raise RuntimeError("Respuesta de almacenamiento inválida")
    slot=int(answer[4])
    if ext==".pa9":
        if slot or answer[3]!=h:
            raise RuntimeError("CRC de retorno PA9 incorrecto")
        where=f"/PL15/{h}.PA9"
    else:
        if not 1<=slot<=30:raise RuntimeError("Posición incorrecta")
        reply=query(port,f"GET {slot}","PK3 ").split()
        if len(reply)!=4 or int(reply[1])!=slot or reply[2]!=answer[3]:
            raise RuntimeError("Respuesta de lectura distinta")
        stored=bytes.fromhex(reply[3])
        expected=80 if ext==".pk3" and len(data)==100 and not any(data[80:]) else len(data)
        if len(stored)!=expected or crc(stored)!=answer[3] or (ext==".ek3" and stored!=data):
            raise RuntimeError("La verificación del PK3 falló")
        where=f"casilla {slot}, CRC banco {answer[3]}"
    return ("Ya existía" if answer[1]=="DUPLICATE" else "Guardado"),where

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("archivos",type=Path,nargs="+")
    p.add_argument("--puerto",default="/dev/cu.usbserial-110")
    p.add_argument("--caja",type=int,choices=range(9),help="Destino para PK3 y EK3. 0 interna, 1 a 8 SD.")
    p.add_argument("--listar",action="store_true",help="Solo inventario local, sin abrir el puerto")
    a=p.parse_args()
    entries=[]
    for path in files(a.archivos):
        ext,data=load(path)
        if ext!=".pa9" and a.caja is None and not a.listar:
            p.error("Indica --caja para la tercera generación")
        dest="Banco PA9" if ext==".pa9" else f"Caja {a.caja}" if a.caja is not None else "PK3"
        print(path.name, len(data),"bytes",crc(data),"→",dest)
        entries.append((path,ext,data))
    if not entries:raise ValueError("No hay archivos compatibles")
    if a.listar:return
    with serial.Serial(a.puerto,115200,timeout=.5,write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        version=query(port,"VERSION","OK VERSION ")
        if version.split()[2]!="2.1.0":raise RuntimeError("Instala V2.1.0")
        bank=a.caja if a.caja is not None else 0
        if (bank or any(ext==".pa9" for _,ext,_ in entries)) and "sd=1" not in version.split():
            raise RuntimeError("Se requiere la microSD montada")
        query(port,f"BANK {bank}",f"OK BANK {bank}")
        print(query(port,"STATUS","OK STATUS "))
        if input("Se usarán casillas libres. Escribe IMPORTAR para confirmar: ")!="IMPORTAR":return
        for path,ext,data in entries:
            query(port,"HELLO","OK HELLO")
            try:
                if f"bank={bank}" not in query(port,"STATUS","OK STATUS ").split():
                    raise RuntimeError("Cambió la caja. Se detuvo la carga")
                print(path.name,*send(port,ext,data))
            finally:
                query(port,"END","OK END")
        print("Archivos verificados:",len(entries))

if __name__=="__main__":
    try:main()
    except (ValueError,RuntimeError,OSError,EOFError) as e:
        sys.exit(f"Carga detenida. Los archivos ya guardados se conservan. {e}")
