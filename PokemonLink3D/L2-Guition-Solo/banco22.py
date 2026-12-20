"""Prueba local de USB serie mientras la Guition realiza barridos pasivos."""
import csv
import os
from pathlib import Path
from statistics import median
import time
from serial.tools import list_ports

def port_name(port):
    if port:
        return port
    candidates=[p.device for p in list_ports.comports() if (p.vid,p.pid)==(0x1a86,0x7523)]
    if len(candidates)==1:
        return candidates[0]
    if os.name!='nt' and not candidates:
        return '/dev/cu.usbserial-110'
    raise RuntimeError('Indica --puerto COM3 con el puerto real de la Guition. Detectados '+str(candidates))

def fields(line):
    return dict(p.split('=',1) for p in line.split() if '=' in p)

def scan(port):
    seq=0
    times=[]
    run=None
    report=None
    channels=None
    port.write(b'RADIO TEST\n')
    limit=time.monotonic()+18
    sent=None
    started=False
    while time.monotonic()<limit:
        if started and sent is None and report is None:
            seq+=1
            token=f'{seq:08X}'+os.urandom(32).hex().upper()
            sent=time.monotonic()
            port.write(f'PROBE22 {token}\n'.encode())
        line=port.readline().decode('ascii','replace').strip()
        if line.startswith(('ERR','RADIO state=STOP','RADIO state=FAIL')):
            raise RuntimeError(line)
        if line=='OK RADIO TEST':
            started=True
        elif line.startswith('OK PROBE '):
            chunks=line.split()
            if sent is None or len(chunks)!=7 or chunks[2]!=token:
                raise RuntimeError('Eco USB distinto del mensaje enviado')
            current,active,ram,count=map(int,chunks[3:])
            if run is not None and current!=run:
                raise RuntimeError('El barrido cambio durante la prueba')
            run=current
            if active:
                times.append((time.monotonic()-sent)*1000)
            if count!=len(times):
                raise RuntimeError('Secuencia de respuestas incompleta')
            sent=None
            time.sleep(.085)
        elif line.startswith('RADIO state=DONE '):
            report=fields(line)
        elif line.startswith('CHANNELS '):
            channels=fields(line)
        if report is not None and channels is not None and sent is None:
            if not times or str(run)!=report.get('run') or report.get('error')!='0':
                raise RuntimeError('No se comprobo USB durante el barrido')
            result={key:int(report[key]) for key in ('run','total','sample','ms','free_before','min_sample','free_after','max_block','gap_ms')}
            result.update(usb_ok=len(times),mediana_ms=round(median(times),2),max_ms=round(max(times),2))
            result.update({f'canal_{i}':int(channels[str(i)]) for i in range(1,15)})
            return result
        if sent is not None and time.monotonic()-sent>2:
            break
    raise TimeoutError('Tiempo agotado esperando al ESP32')

def measure(port,cycles):
    path=Path('Crystal-USB-'+time.strftime('%Y%m%d-%H%M%S')+'.csv')
    with path.open('x',encoding='utf-8',newline='') as f:
        print('Informe local',path)
        for i in range(cycles):
            try:
                r=scan(port)
            except BaseException:
                port.write(b'RADIO STOP\n')
                raise
            if not i:
                out=csv.DictWriter(f,fieldnames=list(r))
                out.writeheader()
            out.writerow(r)
            f.flush()
            print(f"{i+1}/{cycles} | USB {r['usb_ok']} ecos correctos | mediana {r['mediana_ms']} ms | RAM minima {r['min_sample']} B")
            if i+1<cycles:time.sleep(.6)
    print('USB y barrido pasivo simultaneos verificados. LDN sin probar.')
