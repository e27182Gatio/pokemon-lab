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
