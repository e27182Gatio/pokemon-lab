from pathlib import Path
import struct
root=Path(__file__).resolve().parents[1]
build=root/".pio/build/n16r8"
data=(build/"firmware.merged.bin").read_bytes()
assert 0x10000<len(data)<=16*1024*1024
assert data[0]==0xe9 and data[0x10000]==0xe9, "Missing ESP bootloader or application"
assert data[0x8000:0x8002]==b"\xaa\x50", "Missing partition table"
assert (build/"firmware.elf").read_bytes()[:4]==b"\x7fELF"
parts=[]
for p in range(0x8000,0x9000,32):
 magic,kind,sub,offset,size,label,flags=struct.unpack_from("<HBBII16sI",data,p)
 if magic!=0x50aa:break
 parts.append((label.rstrip(b"\x00").decode(),offset,size))
assert ("factory",0x10000,0x600000) in parts and ("coredump",0xff0000,0x10000) in parts
print(f"LOCAL IMAGE PASS: {len(data)} bytes; bootloader=0x0 partitions=0x8000 app=0x10000; {len(parts)} partitions")
