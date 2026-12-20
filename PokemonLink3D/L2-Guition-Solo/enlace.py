"""Crystal USB. --prueba compara sin escribir. --recibir requiere GUARDAR en la Guition."""
import argparse, time, zlib
from pathlib import Path
import serial
from solo import query

def receive(port,folder):
    header=query(port,'CRYSTAL OFFER','OK PA9 ').split()
    if len(header)!=4:
        raise ValueError('Respuesta incompleta')
    raw=bytes.fromhex(header[3])
    crc=f'{zlib.crc32(raw):08X}'
    if len(raw) not in (328,344) or crc!=header[2]:
        raise ValueError('Longitud o CRC incorrecto')
    if raw[4:6]!=bytes(2) or sum(int.from_bytes(raw[i:i+2],'little') for i in range(8,328,2))%65536!=int.from_bytes(raw[6:8],'little'):
        raise ValueError('Checksum PA9 incorrecto')
    folder.mkdir(exist_ok=True,parents=True)
    dest=folder/(crc+'.pa9')
    if not dest.exists():
        with dest.open('xb') as f:f.write(raw)
    if dest.read_bytes()!=raw:
        raise ValueError('Hay otro archivo con el mismo nombre. No se sobrescribió.')
    return dest

def stage(port, path, trial=False):
    from cargar import load
    ext,data=load(path)
    if ext!='.pa9':raise ValueError('Selecciona un archivo .pa9')
    crc=f"{zlib.crc32(data):08X}"
    query(port,'HELLO','OK HELLO')
    try:
        query(port,f'I17 BEGIN .pa9 {len(data)} {crc}','OK BEGIN')
        for pos in range(0,len(data),80):
            block=data[pos:pos+80]
            if query(port,f'I17 DATA {pos} {block.hex()}','OK DATA ')!=f'OK DATA {pos+len(block)}':
                raise RuntimeError('Error de bloque')
        op='CHECK' if trial else 'REVIEW'
        state='MATCH' if trial else 'PENDING'
        reply=query(port,'BRIDGE '+op,'OK BRIDGE ')
        if reply!=f'OK BRIDGE {state} {crc}':
            raise RuntimeError('Respuesta de la placa inesperada')
        return crc
    except BaseException:
        port.write(b'\nBRIDGE CANCEL\nEND\n')
        raise

def review(port,path):
    crc=stage(port,path)
    print('Revisa el PA9 en la Guition. Desliza para ver los datos y toca GUARDAR o CANCELAR.')
    try:
        end=time.monotonic()+97
        while time.monotonic()<end:
            time.sleep(.5)
            answer=query(port,'BRIDGE STATUS','OK BRIDGE ').split()
            if len(answer)!=4 or answer[3]!=crc:raise RuntimeError('Cambió la sesión')
            status=answer[2]
            if status=='PENDING':continue
            if status in ('STORED','DUPLICATE','CANCELLED','TIMEOUT'):
                print({'STORED':'Guardado y verificado','DUPLICATE':'Ya existía, sin duplicar','CANCELLED':'Cancelado','TIMEOUT':'Tiempo agotado'}[status],crc)
                return
            raise RuntimeError('Fallo al guardar. Comprueba la microSD.')
        raise TimeoutError('Sin confirmación de la placa')
    except BaseException:
        port.write(b'BRIDGE CANCEL\n')
        raise

def inspect_host(host,port):
    from serial.tools import list_ports
    from switch import project
    print('Puerto Crystal', port)
    try:
        project(host.expanduser())
        print('El proyecto local contiene el intérprete y los marcadores esperados por switch.py.')
    except (OSError,RuntimeError) as e:
        print('Proyecto local',str(e))
    others=[]
    for dev in list_ports.comports():
        if dev.vid is None:continue
        print(f'{dev.device}  USB {dev.vid:04X}:{dev.pid:04X}' if dev.pid is not None else dev.device)
        if dev.device.replace('/tty.','/cu.')!=port.replace('/tty.','/cu.'):others.append(dev.device)
    print('Otros puertos USB serie detectados',len(others))
    print('Crystal usa UART0. El flujo heredado necesita otra radio compatible.')
    print('Esta revisión no instala firmware, no inicia PokéLDN y no certifica LDN.')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--puerto',help='Puerto de la placa, por ejemplo COM3')
    p.add_argument('--destino',type=Path,default=Path('EXPORT'))
    modes=p.add_mutually_exclusive_group()
    modes.add_argument('--prueba',action='store_true',help='Ida y vuelta sin escritura en la SD')
    modes.add_argument('--recibir',type=Path,help='Enviar un PA9 al banco tras confirmación táctil')
    p.add_argument('--host',type=Path,default=Path.home()/'Documents/pokeldn')
    modes.add_argument('--diagnostico',action='store_true',help='Comprobar USB, firmware, RAM y radio pasiva')
    modes.add_argument('--banco',type=int,choices=range(1,21),metavar='N',help='1 a 20 barridos con eco USB y CSV')
    args=p.parse_args()
    from banco22 import port_name,measure
    args.puerto=port_name(args.puerto)
    with serial.Serial(args.puerto,115200,timeout=1,write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        v=query(port,'VERSION','OK VERSION ')
        if v.split()[2]!='2.3.0' or 'sd=1' not in v.split():
            raise RuntimeError('Necesitas V2.3.0 y la microSD montada.')
        if args.banco:
            print(query(port,'CRYSTAL INFO','OK CRYSTAL '))
            measure(port,args.banco)
            return
        if args.diagnostico:
            print(v)
            inspect_host(args.host,args.puerto)
            print(query(port,'CRYSTAL INFO','OK CRYSTAL '))
            print(query(port,'RADIO TEST','OK RADIO TEST'))
            timeout=time.monotonic()+25
            while time.monotonic()<timeout:
                row=port.readline().decode('ascii','replace').strip()
                if row.startswith(('ERR','RADIO state=FAIL','RADIO state=STOP')):raise RuntimeError(row)
                if row.startswith('RADIO state=DONE'):print(row)
                if row.startswith('CHANNELS '):
                    print(row)
                    print('Barrido pasivo completado. No identifica la Switch ni prueba LDN.')
                    return
            raise RuntimeError('Tiempo de espera de radio agotado')
        if args.recibir:
            review(port,args.recibir)
            return
        print('En la Guition toca INTERCAMBIO, selecciona un PA9 y abre DETALLES.')
        input('Cuando veas COPIA USB LISTA, pulsa Enter aquí. ')
        dest=receive(port,args.destino)
        print('Copia verificada en el equipo',dest)
        if args.prueba:
            print('Ida y vuelta USB idéntica, CRC32',stage(port,dest,True))
        print('El original sigue en la tarjeta. No se contactó con la Switch.')
if __name__=='__main__':
    try:main()
    except (RuntimeError,ValueError,OSError,KeyError) as e:raise SystemExit(str(e))
