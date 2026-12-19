"""USB only. No console connection, no delete command."""
import argparse, pathlib, time, serial, zlib

def query(s,cmd,prefix):
    s.write((cmd+"\n").encode())
    end=time.monotonic()+8
    while time.monotonic()<end:
        line=s.readline().decode("ascii","replace").strip()
        if line.startswith("ERR"): raise RuntimeError(line)
        if line.startswith(prefix): return line
        if line.startswith("PK3 "): print(line[:15])
    raise TimeoutError(prefix)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("port")
    p.add_argument("file",nargs="?",type=pathlib.Path)
    a=p.parse_args()
    pk=a.file.read_bytes() if a.file else None
    if pk is not None and len(pk) not in (80,100): p.error("Expected PK3 of 80 or 100 bytes")
    with serial.Serial(a.port,115200,timeout=.5,write_timeout=3) as s:
        time.sleep(2.5)
        s.reset_input_buffer()
        print(query(s,"DEVICE","OK GUITION SOLO 1"))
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
if __name__=="__main__":main()
