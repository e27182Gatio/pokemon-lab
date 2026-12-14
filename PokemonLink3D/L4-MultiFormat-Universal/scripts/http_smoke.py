"""Exercise real local HTTP handler with original L2 bytes, no Wokwi needed."""
import pathlib,sys,time,json,urllib.request,urllib.error,hashlib
root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/"L2-SIM-Dual/scripts"))
import sim_client as sim
base="http://127.0.0.1:8766"
for i in range(60):
    try:
        with urllib.request.urlopen(base+"/api/config",timeout=2) as r:cfg=json.load(r)
        break
    except OSError:time.sleep(1)
else:raise RuntimeError("Local server not ready")
assert len(cfg["profiles"])==7
p=sim.make_pk3("charizard",True,100,0)
def inspect(data,game="frlg",token=cfg["token"]):
    req=urllib.request.Request(base+f"/api/inspect?format=pk3&game={game}",data=data,headers={"Origin":base,"Content-Type":"application/octet-stream","X-Link-Token":token})
    with urllib.request.urlopen(req,timeout=30) as r:return json.load(r)
x=inspect(p);assert x["pokemon"]["dex"]==6 and x["pokemon"]["shiny"] and x["integrity"]
assert x["sha256"]==hashlib.sha256(p).hexdigest() and x["target"]["native"]
x=inspect(p,"za");assert not x["target"]["native"] and x["target"]["format"]=="pa9" and x["realTrade"] is False
try:inspect(p,token="invalid")
except urllib.error.HTTPError as e:assert e.code==403
else:raise AssertionError("unauthorized POST accepted")
q=bytearray(p);q[42]^=1
try:inspect(q)
except urllib.error.HTTPError as e:assert e.code==400
else:raise AssertionError("corrupt PK3 accepted")
for path in ("/","/app.js","/sprites/6.png","/sprites/shiny/6.png"):
    with urllib.request.urlopen(base+path,timeout=10) as r:assert r.status==200 and len(r.read())>0
print("L4 HTTP PASS: real L2 PK3, ZA target, SHA256, auth, corruption, UI and sprites")
