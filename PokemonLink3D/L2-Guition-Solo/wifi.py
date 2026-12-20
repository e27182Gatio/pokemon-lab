"""Crystal 2.3. Transferencia local con la Guition."""
import argparse, csv, getpass, hmac, secrets, socket, struct, time, zlib
from pathlib import Path

def crc(data):
    return zlib.crc32(data) & 0xffffffff

def transaction():
    return secrets.randbelow(0xffffffff)+1

class Crystal:
    def __init__(self,key,addr=('192.168.4.1',42323)):
        self.key=key
        self.sock=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
        self.sock.connect(addr)
        self.sock.settimeout(.7)
    def request(self,op,payload=b'',tid=None,tries=8):
        tid=tid or transaction()
        msg=b'C23'+op+struct.pack('<II',tid,crc(payload))+payload
        msg+=hmac.digest(self.key,msg,'sha256')
        for attempt in range(tries):
            try:
                self.sock.send(msg)
                response=self.sock.recv(1024)
            except OSError:
                time.sleep(.15)
                continue
            raw,mac=response[:-32],response[-32:]
            if len(raw)<36 or raw[:8]!=b'R'+msg[1:8]: continue
            if not hmac.compare_digest(mac,hmac.digest(self.key,raw,'sha256')): continue
            check,ram,num,status=struct.unpack_from('<III16s',raw,8)
            if crc(raw[36:])!=check: continue
            return status.rstrip(b'\0').decode(),raw[36:],ram,num,attempt
        raise TimeoutError('Sin respuesta válida. Revisa la red Crystal y la clave actual.')
    def receive(self,path):
        payload=path.read_bytes()
        if len(payload) not in (328,344): raise ValueError('Se espera un PA9 de 328 o 344 bytes.')
        tid=transaction()
        print('Revisa en la Guition y toca GUARDAR o CANCELAR.',flush=True)
        status=self.request(b'U',payload,tid)[0]
        limit=time.monotonic()+105
        while status=='PENDING' and time.monotonic()<limit:
            time.sleep(.5)
            try: status=self.request(b'S',tid=tid,tries=2)[0]
            except TimeoutError: continue
        if status not in ('STORED','DUPLICATE'):
            raise ValueError('Estado '+status+'. Comprueba la caja antes de reintentar.')
        print('Guardado' if status=='STORED' else 'Ya existía, sin duplicar',f'{crc(payload):08X}')
    def export(self,cycles):
        report=None
        try:
            if cycles>1:
                path=Path('Crystal-WiFi-'+time.strftime('%Y%m%d-%H%M%S')+'.csv')
                report=path.open('x',newline='')
                writer=csv.writer(report)
                writer.writerow(['ciclo','ms_ida_vuelta','ram_min_B','paquetes','reintentos','crc32'])
                print('Informe',path.resolve())
            first=None
            for i in range(cycles):
                begin=time.monotonic()
                status,data,_,_,retry=self.request(b'G')
                if status!='DATA' or len(data) not in (328,344):
                    raise ValueError('Abre INTERCAMBIO, selecciona un PA9 y toca WI-FI en COPIA USB LISTA.')
                if first is not None and first!=data: raise ValueError('Cambió el PA9.')
                status,_,ram,num,extra=self.request(b'E',data)
                if status!='MATCH': raise ValueError('La Guition no confirmó la copia.')
                ms=round((time.monotonic()-begin)*1000,2)
                digest=f'{crc(data):08X}'
                if first is None:
                    first=data
                    dest=Path('EXPORT')/(digest+'.pa9')
                    dest.parent.mkdir(exist_ok=True)
                    if not dest.exists():
                        with dest.open('xb') as f: f.write(data)
                    if dest.read_bytes()!=data: raise ValueError('Archivo local distinto. Se conservó sin cambios.')
                    print('Copia verificada',dest.resolve())
                if report:
                    writer.writerow([i+1,ms,ram,num,retry+extra,digest])
                    report.flush()
                print(f'{i+1}/{cycles} | ida y vuelta idéntica | {ms} ms | RAM mínima {ram} B | reintentos {retry+extra}')
                if cycles>1: time.sleep(.1)
        finally:
            if report: report.close()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    group=parser.add_mutually_exclusive_group()
    group.add_argument('--prueba',action='store_true',help='Exporta y verifica sin escribir en la tarjeta')
    group.add_argument('--recibir',type=Path,metavar='ARCHIVO.pa9',help='Recibir en la Guition')
    group.add_argument('--banco',type=int,metavar='N',help='2 a 1000 ciclos con informe CSV')
    args=parser.parse_args()
    if args.banco is not None and not 2<=args.banco<=1000: parser.error('Usa entre 2 y 1000 ciclos.')
    key=getpass.getpass('Clave Wi-Fi de la pantalla (16 caracteres): ').strip().upper()
    if len(key)!=16 or any(x not in '0123456789ABCDEF' for x in key): parser.error('Clave inválida')
    c=Crystal(key.encode())
    try:
        if c.request(b'P')[0]!='READY': raise ValueError('Guition sin confirmar')
        if args.recibir: c.receive(args.recibir)
        else: c.export(args.banco or 1)
    finally: c.sock.close()

if __name__=='__main__':
    try: main()
    except (OSError,ValueError) as exc: raise SystemExit(str(exc))
