from pathlib import Path
import sys, tempfile
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import switch as sw
sample=Path(sys.argv[1]).read_bytes()
class Board:
    port="/dev/null"
    def __init__(self):
        self.states=[]
        self.data=b""
    def write(self,raw):
        line=raw.decode().strip().split()
        assert line[0]=="PL15"
        cmd=line[1]
        if cmd=="WAIT": self.response=f"PICK ZA 1 1 {sw.crc(sample)} {sample.hex()}"
        elif cmd=="STATE":
            self.states.append(int(line[2]))
            self.response="OK STATE"
        elif cmd=="START":
            self.data=b""
            self.response="OK START"
        elif cmd=="DATA":
            assert int(line[2])==len(self.data)
            self.data+=bytes.fromhex(line[3])
            self.response=f"OK DATA {len(self.data)}"
        elif cmd=="SAVE": self.response="OK SAVED "+sw.crc(self.data)
        elif cmd=="PING":self.response="OK PING"
        else:raise AssertionError(cmd)
    def readline(self):return self.response.encode()

def rejects(f,*args):
    try:f(*args)
    except (ValueError,FileExistsError,RuntimeError):return
    raise AssertionError("Unexpected acceptance")

rejects(sw.check_ports,"/dev/null","/dev/null")
rejects(sw.unpack,"PICK ZA 1 1 00000000 "+sample.hex())
port=Board()
rejects(sw.archive,port,sample)
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    folder=root/"test"
    sw.pick(port,folder)
    assert sw.source(folder)==sample
    rejects(sw.pick,port,folder)
    for d in [".venv/bin","bin","pokeldn"]:(root/d).mkdir(parents=True)
    (root/".venv/bin/python").symlink_to(sys.executable)
    (root/"pokeldn/__init__.py").touch()
    (root/"pokeldn/pokemon.py").write_text("""
import base64
class Service:
    allow_illegal=False
    def import_file(self,game,path):
        assert game=="za"
        return dict(legal=True,data=base64.b64encode(b"A"*344))
SERVICE=Service()
def summary(reply):return "TEST ONLY"
def validate(game,data):assert len(data)==344
""")
    (root/"bin/za_host.py").write_text("""
# --hold-after-trade save_received
import sys,os,pathlib
assert os.environ['POKELDN_RADIO']=='esp32:/dev/zero'
assert len(sys.argv[sys.argv.index('--code')+1])==8
assert pathlib.Path(sys.argv[sys.argv.index('--trade-offer')+1]).read_bytes()==b"A"*344
print('[za-host] hosting code TEST')
print('[za-host] a console is seated at TEST')
pathlib.Path(sys.argv[sys.argv.index('--offer-out')+1]).write_bytes(b"R"*344)
""")
    sw.validate(root,folder)
    with patch("builtins.input",return_value="CANCELAR"):
        sw.trade(port,root,folder,"/dev/zero")
    assert not (folder/"intento").exists()
    with patch("builtins.input",side_effect=["INTERCAMBIAR","RECIBIDO"]):
        sw.trade(port,root,folder,"/dev/zero")
    assert port.states==[3,4,5,6,7,7] and port.data==b"R"*344
    rejects(sw.trade,port,root,folder,"/dev/zero")
    (folder/"recibido.pa9").write_bytes(b"z"*344)
    rejects(sw.receive,port,folder)
    (folder/"origen.pk3").write_bytes(b"x"*100)
    rejects(sw.source,folder)
print("PASS simulated board, validation adapter and radio host, cancel, receipt, stale, repeated session")
