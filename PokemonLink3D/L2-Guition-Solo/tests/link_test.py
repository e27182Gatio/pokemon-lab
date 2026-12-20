import pathlib, sys, tempfile
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"L2-SIM-Dual/scripts"))
import link, sim_client
a=pathlib.Path(sys.argv[1]).read_bytes()
b=sim_client.make_pk3("pikachu", False,100,1)
class Port:
    def __init__(self):
        self.rows={(1,1):a,(2,1):a,(2,2):b}
        self.pending=[]
        self.active=False
    def write(self,line):
        words=line.decode().split()
        cmd=words[0]
        if cmd=="BANK":
            self.bank=int(words[1]);reply="OK BANK "+words[1]
        elif cmd=="HELLO":
            self.active=True;reply="OK HELLO"
        elif cmd=="END":
            self.active=False;reply="OK END"
        elif cmd=="STATUS":reply=f"OK STATUS bank={self.bank}"
        elif cmd=="GET":
            assert self.active
            v=self.rows[self.bank,int(words[1])]
            reply=f"PK3 {words[1]} {link.crc(v)} {v.hex()}"
        elif cmd=="PUT":
            assert self.active
            data=bytes.fromhex(words[2])
            assert words[1]==link.crc(data)
            reply="OK DUPLICATE" if (self.bank,1) in self.rows else "OK STORED"
            self.rows[self.bank,1]=data
            reply+="\nINFO slot=1"
        else: raise AssertionError()
        self.pending.extend(reply.splitlines())
    def readline(self):return (self.pending.pop(0)+"\n").encode()
port=Port()
with tempfile.TemporaryDirectory() as tmp:
    folder=pathlib.Path(tmp)/"plan"
    try: link.prepare(port,folder,(1,1),(2,1))
    except ValueError: pass
    else: raise AssertionError("duplicate allowed")
    link.prepare(port,folder,(2,2),(1,1))
    cmd=link.host_command(folder,pathlib.Path(tmp))
    assert pathlib.Path(cmd[-1]).read_bytes()==a
    assert cmd[cmd.index("--slot")+1]=="1"
    (folder/"recibido.ek3").write_bytes(b)
    assert link.put(port,3,b)==1 and port.rows[3,1]==b and port.rows[1,1]==a
    assert link.put(port,3,b)==1
    try:link.host_command(folder,pathlib.Path(tmp))
    except FileExistsError:pass
    else:raise AssertionError("overwrite")
    assert not port.active
print("PASS simulated USB, offer, receive, duplicate and overwrite protection")
