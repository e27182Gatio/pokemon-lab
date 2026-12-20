"""USB only. No console connection, no delete command."""
import argparse, pathlib, time, serial, zlib

def query(s,cmd,prefix):
    s.write((cmd+"\n").encode())
    end=time.monotonic()+60
    while time.monotonic()<end:
        line=s.readline().decode("ascii","replace").strip()
        if line.startswith("SD "): print(line)
        if line.startswith("ERR"): raise RuntimeError(line)
        if line.startswith(prefix): return line
        if line.startswith("PK3 "): print(line[:15])
    raise TimeoutError(prefix)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("port")
    p.add_argument("file",nargs="?",type=pathlib.Path)
    p.add_argument("--box",type=int,choices=range(9),default=0)
    p.add_argument("--export",type=int,choices=range(1,31),metavar="SLOT")
    p.add_argument("--out",type=pathlib.Path)
    p.add_argument("--sd",action="store_true",help="Diagnostico de tarjeta sin escribir")
    a=p.parse_args()
    if a.sd and (a.file or a.export or a.out or a.box): p.error("--sd se usa solo")
    if bool(a.export)!=bool(a.out) or (a.export and a.file):
        p.error("Use --export SLOT --out FILE without an input PK3")
    pk=a.file.read_bytes() if a.file else None
    if pk is not None and len(pk) not in (80,100): p.error("Expected PK3 of 80 or 100 bytes")
    with serial.Serial(a.port,115200,timeout=.5,write_timeout=3) as s:
        time.sleep(2.5)
        s.reset_input_buffer()
        print(query(s,"DEVICE","OK GUITION SOLO 1"))
        if a.sd:
            print(query(s,"SDTEST","OK SDTEST"))
            return
        print(query(s,"BANK "+str(a.box),"OK BANK "+str(a.box)))
        if a.export:
            line=query(s,"GET "+str(a.export),"PK3 ").split()
            data=bytes.fromhex(line[3])
            if len(data) not in (80,100) or int(line[1])!=a.export or int(line[2],16)!=zlib.crc32(data):
                raise RuntimeError("Invalid response")
            with a.out.open("xb") as f:
                f.write(data)
            if a.out.read_bytes()!=data: raise RuntimeError("File mismatch")
            print("EXPORTED",a.out,line[2])
        if pk is not None:
            crc="%08X"%(zlib.crc32(pk)&0xffffffff)
            query(s,"HELLO","OK HELLO")
            query(s,"PUT "+crc+" "+pk.hex(),"OK ")
            info=s.readline().decode().strip()
            print(info)
            query(s,"END","OK END")
            slot=int(info.split("slot=")[1].split()[0])
            result=query(s,"GET "+str(slot),"PK3 ").split()
            if int(result[1])!=slot or result[2]!=crc or bytes.fromhex(result[3])!=pk:
                raise RuntimeError("Readback mismatch")
            print("USB READBACK PASS",crc)
        print(query(s,"STATUS","OK STATUS"))
        print(query(s,"LIST","OK LIST"))
if __name__=="__main__":
    try: main()
    except (RuntimeError,TimeoutError,OSError) as e: raise SystemExit("Error USB/SD: "+str(e))
