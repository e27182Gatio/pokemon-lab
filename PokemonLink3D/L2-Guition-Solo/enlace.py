"""Copia local de un PA9 seleccionado en Guition. Nunca modifica el banco."""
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

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--puerto',default='/dev/cu.usbserial-110')
    p.add_argument('--destino',type=Path,default=Path('EXPORT'))
    p.add_argument('--diagnostico',action='store_true',help='Comprobar USB, firmware, RAM y radio pasiva')
    args=p.parse_args()
    with serial.Serial(args.puerto,115200,timeout=1,write_timeout=3) as port:
        time.sleep(3)
        port.reset_input_buffer()
        v=query(port,'VERSION','OK VERSION ')
        if v.split()[2]!='2.0.0' or 'sd=1' not in v.split():
            raise RuntimeError('Necesitas V2.0.0 y la microSD montada.')
        if args.diagnostico:
            print(v)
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
        print('En la Guition toca INTERCAMBIO, selecciona un PA9 y abre DETALLES.')
        input('Cuando veas COPIA USB LISTA, pulsa Enter aquí. ')
        print('Copia verificada en el Mac',receive(port,args.destino))
        print('El original sigue en la tarjeta. No se contactó con la Switch.')
if __name__=='__main__':
    try:main()
    except (RuntimeError,ValueError,OSError) as e:raise SystemExit(str(e))
