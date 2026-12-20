import sys, pathlib, struct, subprocess
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"L2-SIM-Dual/scripts"))
import cargar, sim_client
class Port:
    def __init__(self):
        self.p=subprocess.Popen([sys.argv[1]],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
    def write(self,data):
        self.p.stdin.write(data)
        self.p.stdin.flush()
    def readline(self):
        r=self.p.stdout.readline()
        assert r
        return r

def rejected(ext,data):
    try:cargar.send(port,ext,data)
    except RuntimeError:return
    raise AssertionError("Accepted invalid record")

port=Port()
for i in range(24):
    n=80 if i%2 else 100
    stored=sim_client.make_pk3("totodile",True,n,i)
    plain=bytearray(stored)
    pid,ot=struct.unpack_from("<II",stored)
    key=struct.pack("<I",pid^ot)
    for j,b in enumerate(sim_client.ORDER[pid%24]):
        pos=32+12*"GAEM".index(b)
        plain[pos:pos+12]=bytes(v^key[k%4] for k,v in enumerate(stored[32+j*12:44+j*12]))
    assert cargar.send(port,".pk3",plain)[0]=="Guardado"
    assert cargar.send(port,".ek3",stored)[0]=="Ya existía"
    if n==80:assert cargar.send(port,".pk3",plain+bytes(20))[0]=="Ya existía"
    plain[43]^=1
    rejected(".pk3",plain)
for n in [328,344]:
    p=bytearray(n)
    struct.pack_into("<HH",p,6,158,158)
    assert cargar.send(port,".pa9",p)[0]=="Guardado"
    assert cargar.send(port,".pa9",p)[0]=="Ya existía"
    p[12]^=1
    rejected(".pa9",p)
rejected(".pa9",bytes(328))
rejected(".pk3",bytes(344))
port.write(b"PA9\n")
assert port.readline().strip()==b"OK PA9"
port.p.stdin.close()
assert port.p.wait()==0
print("PASS USB Python/C++ PK3 and EK3 all 24 orders, duplicates, PA9, wrong size, checksum, SD change")

import sd
port=Port()
def check(cmd,reply):
    port.write((cmd+"\n").encode())
    result=port.readline().decode().strip()
    assert result==reply,(result,reply)

check("SEED","OK")
check("RESTORE","OK")
for end,state in [("CANCEL","OK CANCEL"),("SAVE","ERR SAVE"),("DATA 9 aa","ERR BLOCK")]:
    check("FS18 PUT 423056 5931E198 /PL17/ATLAS.BIN","OK READY")
    check("FS18 DATA 0 ff","OK DATA 1")
    check("FS18 "+end,state)
    check("CHECK","OK")
check("FS18 PUT 1 00000000 /USB/a","OK READY")
check("FS18 DATA 0 01","OK DATA 1")
check("FS18 SAVE","ERR SAVE")
for path in ("/USB/../PL15/a","/PL15/a","/IMPORT//a","/PL12/x"):
    check("FS18 PUT 1 00000000 "+path,"ERR PATH")
check("FS18 MKDIR /USB","OK MKDIR")
sd.upload(port,pathlib.Path("sd.py"),"/USB/TEST.TXT")
check("FS18 PUT 1 00000000 /USB/TEST.TXT","ERR EXISTS")
atlas=pathlib.Path("PL17/ATLAS.BIN")
if atlas.exists():
    for _ in range(2):
        sd.upload(port,atlas,"/PL17/ATLAS.BIN")
port.p.stdin.close()
assert port.p.wait()==0
print("PASS USB18 cancel, recovery, CRC, paths, file and atlas")

import enlace,tempfile
port=Port()
p=bytearray(344)
struct.pack_into("<HH",p,6,158,158)
assert cargar.send(port,".pa9",p)[0]=="Guardado"
check("PICK20","OK PICK")
with tempfile.TemporaryDirectory() as t:
    dest=enlace.receive(port,pathlib.Path(t))
    assert dest.read_bytes()==p
    assert enlace.receive(port,pathlib.Path(t))==dest
check("CLOSE20","OK CLOSE")
check("CRYSTAL OFFER","ERR SELECT_PA9")
port.p.stdin.close()
assert port.p.wait()==0
print("PASS V2 PA9 host export, exact match, repeat, closed view")
port=Port()
with tempfile.TemporaryDirectory() as t:
    file=pathlib.Path(t)/"sample.pa9"
    data=bytearray(328)
    struct.pack_into("<HH",data,6,158,158)
    file.write_bytes(data)
    for key,status,n in [('DECLINE','CANCELLED',0),('WAIT','TIMEOUT',0),('ACCEPT','STORED',1),('ACCEPT','DUPLICATE',1)]:
        crc=enlace.stage(port,file)
        check('BRIDGE STATUS','OK BRIDGE PENDING '+crc)
        check('CRYSTAL OFFER','ERR REVIEW_PENDING')
        check(key,'OK')
        check('BRIDGE STATUS','OK BRIDGE '+status+' '+crc)
        check('COUNT','COUNT '+str(n))
    check('PICK20','OK PICK')
    assert enlace.stage(port,enlace.receive(port,pathlib.Path(t)),True)==crc
    check('COUNT','COUNT 1')
port.p.stdin.close()
assert port.p.wait()==0
print("PASS 2.1 review, cancel, timeout, stored, duplicate and exact USB loopback")
