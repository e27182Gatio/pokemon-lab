import sys,pathlib,tempfile,unittest,uuid,json,hashlib
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT));sys.path.insert(0,str(ROOT.parent/"L2-SIM-Dual/scripts"))
import sim_client as sim
from pk3 import decode,crc
from server import Receiver,Link,digest,GAMES
CAT=json.loads((ROOT/"catalog.json").read_text())
class FakeLink:
    def __init__(self):self.slots={1:sim.make_pk3("totodile"),2:sim.make_pk3("pikachu",True,80,23),3:sim.make_pk3("charizard",True)};self.fail=False;self.removes=0
    def list(self):return list(self.slots.items())
    def get(self,s):return self.slots[s]
    def remove(self,s,p):
        self.removes+=1
        if self.fail:raise TimeoutError("ACK lost")
        assert self.slots[s]==p;del self.slots[s]
class Serial:
    def __init__(self,reply):self.reply=reply;self.buf=bytearray();self.cmd=""
    def reset_input_buffer(self):self.buf.clear()
    def write(self,b):self.cmd=b.decode().strip();self.buf.extend(self.reply(self.cmd).encode())
    def read(self,n):r=bytes(self.buf[:n]);del self.buf[:n];return r
    def __enter__(self):return self
    def __exit__(self,*a):pass
class Test(unittest.TestCase):
    def test_decode(self):
        for i in range(24):
            for shiny in (False,True):
                for size in (80,100):
                    p=sim.make_pk3("totodile",shiny,size,i);d=decode(p,CAT)
                    self.assertEqual((d["dex"],d["shiny"],d["size"],d["crc"]),(158,shiny,size,crc(p)))
                    self.assertEqual(d["level"],15 if size==100 else None)
        p=bytearray(sim.make_pk3());p[42]^=1
        with self.assertRaises(ValueError):decode(p,CAT)
    def test_uart(self):
        p=sim.make_pk3();line=f"PK3 1 {crc(p)} {p.hex()}\n"
        def reply(cmd):return {"LIST":line+"OK LIST\n","GET 1":line,"END":"OK END\n",f"SEND 1 {crc(p)} CONFIRM":"OK SENT_SIM\n"}[cmd]
        l=Link();l.open=lambda:Serial(reply)
        self.assertEqual(l.list(),[(1,p)]);self.assertEqual(l.get(1),p);l.remove(1,p)
        with self.assertRaises(ValueError):l.parse(f"PK3 1 00000000 {p.hex()}")
    def test_receipts(self):
        with tempfile.TemporaryDirectory() as tmp:
            db=pathlib.Path(tmp)/"test.db";link=FakeLink();r=Receiver(db,link,CAT)
            def request(slot,game="frlg",mode="copy"):return dict(id=str(uuid.uuid4()),slot=slot,game=game,mode=mode,sha256=digest(link.slots[slot]))
            self.assertEqual(len(r.inventory()),3)
            q=request(1);out=r.receive(q);self.assertEqual(out["state"],"received");self.assertIn(1,link.slots)
            self.assertEqual(r.receive(q),out);self.assertEqual(len(r.history()),1)
            q=request(2,"za");out=r.receive(q);self.assertEqual((out["state"],out["target_format"],out["pokemon"]["format"]),("preview","PA9","PK3"))
            q=request(2,"za","move")
            with self.assertRaises(ValueError):r.receive(q)
            q=request(2);q["sha256"]="bad"
            with self.assertRaises(ValueError):r.receive(q)
            q=request(3,"frlg","move");p=link.slots[3];out=r.receive(q);self.assertEqual(out["state"],"received");self.assertNotIn(3,link.slots);self.assertEqual(r.download(q["id"]),p)
            self.assertEqual(r.receive(q),out);self.assertEqual(link.removes,1)
            q=request(2,"frlg","move");link.fail=True;out=r.receive(q);self.assertEqual(out["state"],"uncertain");self.assertIn(2,link.slots);self.assertEqual(r.download(q["id"]),link.slots[2])
            r.db.close();r=Receiver(db,link,CAT);self.assertEqual(len(r.history()),4);r.db.close()
            self.assertEqual(len(GAMES),7)
if __name__=="__main__":unittest.main()
