"""Administrador de microSD de Guition Solo 2.1 por USB."""
import argparse
from pathlib import Path
import re
import time
import zlib
import serial
from solo import query

def remote(path):
    if len(path)>96 or not re.fullmatch(r'/[A-Za-z0-9_.-]{1,48}(/[A-Za-z0-9_.-]{1,48})*',path) or any(x.startswith('.') or x.endswith('.') for x in path.split('/')):
        raise ValueError("Ruta inválida. Usa /USB o /IMPORT y nombres sencillos sin espacios.")
    return path

def upload(port,file,dest):
    remote(dest)
    if file.stat().st_size>8388608:
        raise ValueError("Máximo 8 MiB por archivo")
    data=file.read_bytes()
    crc=f"{zlib.crc32(data):08X}"
    if dest=='/PL17/ATLAS.BIN' and (len(data)!=423056 or crc!='5931E198'):
        raise ValueError("ATLAS.BIN no corresponde a esta versión")
    reply=query(port,f"FS18 PUT {len(data)} {crc} {dest}","OK ")
    if reply=="OK SAME":
        print(dest,"ya está verificado",crc)
        return
    if reply!="OK READY":
        raise RuntimeError(reply)
    try:
        for i in range(0,len(data),120):
            block=data[i:i+120]
            if query(port,f"FS18 DATA {i} {block.hex()}","OK DATA ")!=f"OK DATA {i+len(block)}":
                raise RuntimeError("Bloque incorrecto")
            if i%12000==0:
                print(f"\r{dest} {100*i//len(data)}%",end="",flush=True)
        if query(port,"FS18 SAVE","OK SAVED ")!="OK SAVED "+crc:
            raise RuntimeError("CRC recibido incorrecto")
    except BaseException:
        port.write(b"\nFS18 CANCEL\n")
        raise
    print(f"\r{dest} 100% verificado CRC {crc}")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--puerto',default='/dev/cu.usbserial-110')
    sub=p.add_subparsers(dest='accion',required=True)
    sub.add_parser('sprites')
    sub.add_parser('cristal')
    for op in ('listar','crear'):
        sub.add_parser(op).add_argument('ruta')
    a=sub.add_parser('subir')
    a.add_argument('archivo',type=Path)
    a.add_argument('ruta',help='Ruta completa de destino, incluido el nombre')
    a=p.parse_args()
    with serial.Serial(a.puerto,115200,timeout=.5,write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        v=query(port,'VERSION','OK VERSION ').split()
        if v[2]!='2.2.0' or 'sd=1' not in v:
            raise RuntimeError("Se requiere V2.2.0 con microSD montada")
        query(port,'FS18 CANCEL','OK CANCEL')
        if a.accion=='cristal':
            root=Path(__file__).resolve().parent
            query(port,'FS18 MKDIR /USB','OK MKDIR')
            for rel in ['PL17/ATLAS.BIN','USB/DEX20.BIN','USB/CRYS20.BIN']:
                upload(port,root/rel,'/'+rel)
            print('Recursos verificados. Reiniciando la Guition.')
            query(port,'REBOOT','OK REBOOT')
        elif a.accion=='sprites':
            upload(port,Path(__file__).resolve().parent/'PL17/ATLAS.BIN','/PL17/ATLAS.BIN')
        elif a.accion=='crear':
            print(query(port,'FS18 MKDIR '+remote(a.ruta),'OK MKDIR'))
        elif a.accion=='subir':
            path=remote(a.ruta)
            if not path.startswith(('/USB/','/IMPORT/')):
                raise ValueError("Usa /USB/ o /IMPORT/")
            query(port,'FS18 MKDIR '+path.rsplit('/',1)[0],'OK MKDIR')
            upload(port,a.archivo,path)
        else:
            port.write(('FS18 LIST '+remote(a.ruta)+'\n').encode())
            deadline=time.monotonic()+30
            while time.monotonic()<deadline:
                line=port.readline().decode('ascii','replace').strip()
                if line=='OK LIST':return
                if line.startswith('ERR'):raise RuntimeError(line)
                if line.startswith('ITEM '):
                    print(line[5:])
                    deadline=time.monotonic()+30
            raise TimeoutError("Sin respuesta del directorio")

if __name__=='__main__':
    try:main()
    except (ValueError,RuntimeError,OSError) as e:
        raise SystemExit(f"Operación detenida. {e}")
