#!/usr/bin/env python3
"""Local-only Switch virtual receiver for unchanged L2-SIM firmware."""
import argparse, datetime, hashlib, json, pathlib, re, secrets, sqlite3, threading, time, uuid, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit
from pk3 import decode,crc
ROOT=pathlib.Path(__file__).resolve().parent
GAMES={"frlg":("Rojo Fuego / Verde Hoja","PK3"),"lgpe":("Let's Go Pikachu / Eevee","PB7"),"swsh":("Espada / Escudo","PK8"),"bdsp":("Diamante Brillante / Perla Reluciente","PB8"),"pla":("Leyendas Pokémon: Arceus","PA8"),"sv":("Escarlata / Púrpura","PK9"),"za":("Leyendas Pokémon: Z-A","PA9")}
def digest(p):return hashlib.sha256(p).hexdigest()
class Link:
    def __init__(self,port=4000):self.port=port
    def open(self):
        import serial
        return serial.serial_for_url(f"rfc2217://127.0.0.1:{self.port}",baudrate=115200,timeout=.25)
    def lines(self,ser,cmd,end,timeout=20):
        ser.reset_input_buffer();ser.write((cmd+"\n").encode("ascii"))
        deadline=time.monotonic()+timeout;buf=bytearray();records=[]
        while time.monotonic()<deadline:
            ch=ser.read(1)
            if not ch:continue
            if ch==b"\n":
                line=buf.decode("ascii",errors="replace").strip();buf.clear()
                if not line:continue
                if line.startswith("ERR "):raise RuntimeError(line)
                if end(line):return records,line
                records.append(line)
                if len(records)>100:raise RuntimeError("Demasiadas respuestas UART")
            elif len(buf)<512:buf.extend(ch)
            else:raise RuntimeError("Respuesta UART demasiado larga")
        raise TimeoutError("Sin respuesta del ESP32-S3. Mantén Wokwi visible.")
    def parse(self,line):
        parts=line.split()
        if len(parts)!=4 or parts[0]!="PK3":raise ValueError("Respuesta PK3 inválida")
        slot=int(parts[1]);p=bytes.fromhex(parts[3])
        if not 1<=slot<=30 or len(p) not in (80,100) or crc(p)!=parts[2].upper():raise ValueError("CRC/slot UART incorrecto")
        return slot,p
    def list(self):
        with self.open() as ser:
            lines,_=self.lines(ser,"LIST",lambda s:s=="OK LIST")
            rows=[self.parse(s) for s in lines if s.startswith("PK3 ")]
            if len({i for i,p in rows})!=len(rows):raise ValueError("Casillas duplicadas")
            return rows
    def get(self,slot):
        with self.open() as ser:
            _,line=self.lines(ser,f"GET {slot}",lambda s:s.startswith("PK3 "))
            i,p=self.parse(line)
            if i!=slot:raise ValueError("Casilla inesperada")
            return p
    def remove(self,slot,p):
        with self.open() as ser:
            self.lines(ser,"END",lambda s:s=="OK END")
            self.lines(ser,f"SEND {slot} {crc(p)} CONFIRM",lambda s:s=="OK SENT_SIM")
class Receiver:
    def __init__(self,db,link,catalog):
        self.link=link;self.catalog=catalog;self.lock=threading.Lock()
        self.db=sqlite3.connect(db,check_same_thread=False)
        self.db.execute("PRAGMA journal_mode=WAL");self.db.execute("PRAGMA synchronous=FULL")
        self.db.execute("CREATE TABLE IF NOT EXISTS receipts(id TEXT PRIMARY KEY,game TEXT,slot INTEGER,mode TEXT,state TEXT,created TEXT,pk BLOB,detail TEXT)")
        # A process interrupted after saving bytes but before ACK cannot prove removal.
        self.db.execute("UPDATE receipts SET state='uncertain',detail='Reinicio antes de confirmar salida; copia preservada.' WHERE state='pending'")
        self.db.commit()
    def row(self,r):
        id,game,slot,mode,state,created,p,detail=r
        return dict(id=id,game=game,game_name=GAMES[game][0],target_format=GAMES[game][1],slot=slot,mode=mode,state=state,created=created,detail=detail,pokemon=decode(p,self.catalog),sha256=digest(p))
    def history(self):
        with self.lock:return [self.row(r) for r in self.db.execute("SELECT * FROM receipts ORDER BY rowid DESC LIMIT 100")]
    def inventory(self):
        with self.lock:return [dict(slot=i,sha256=digest(p),pokemon=decode(p,self.catalog)) for i,p in self.link.list()]
    def receive(self,req):
        game=req.get("game");slot=req.get("slot");mode=req.get("mode");rid=req.get("id")
        if game not in GAMES or type(slot)!=int or not 1<=slot<=30 or mode not in ("copy","move"):raise ValueError("Selección inválida")
        if not isinstance(rid,str) or not re.fullmatch(r"[0-9a-f-]{36}",rid):raise ValueError("ID inválido")
        if game!="frlg" and mode!="copy":raise ValueError("Perfil moderno: solo vista de prueba PK3, sin eliminar origen")
        with self.lock:
            previous=self.db.execute("SELECT * FROM receipts WHERE id=?",(rid,)).fetchone()
            if previous:
                if previous[1:4]!=(game,slot,mode) or digest(previous[6])!=req.get("sha256"):raise ValueError("ID ya usado para otra operación")
                return self.row(previous)
            p=self.link.get(slot);decode(p,self.catalog)
            if digest(p)!=req.get("sha256"):raise ValueError("Casilla cambió: actualiza el inventario")
            state="preview" if game!="frlg" else "received" if mode=="copy" else "pending"
            detail="PK3 original conservado; no es un registro del juego moderno." if state=="preview" else "Copia virtual validada." if state=="received" else "Copia durable; salida por confirmar."
            self.db.execute("INSERT INTO receipts VALUES(?,?,?,?,?,?,?,?)",(rid,game,slot,mode,state,datetime.datetime.now(datetime.timezone.utc).isoformat(),p,detail));self.db.commit()
            if mode=="move":
                try:self.link.remove(slot,p);state="received";detail="OK SENT_SIM confirmado por ESP32-S3."
                except Exception as e:state="uncertain";detail=f"Copia conservada; salida no confirmada: {e}"
                self.db.execute("UPDATE receipts SET state=?,detail=? WHERE id=?",(state,detail,rid));self.db.commit()
            return self.row(self.db.execute("SELECT * FROM receipts WHERE id=?",(rid,)).fetchone())
    def download(self,rid):
        with self.lock:
            r=self.db.execute("SELECT pk FROM receipts WHERE id=?",(rid,)).fetchone()
            if not r:raise ValueError("Recibo inexistente")
            return r[0]
def serve(receiver,port):
    token=secrets.token_urlsafe(32)
    class Handler(BaseHTTPRequestHandler):
        def out(self,code,body,content="application/json",extra=None):
            if not isinstance(body,bytes):body=json.dumps(body,ensure_ascii=False).encode()
            self.send_response(code);self.send_header("Content-Type",content);self.send_header("Content-Length",str(len(body)));self.send_header("Cache-Control","no-store")
            self.send_header("X-Content-Type-Options","nosniff");self.send_header("Content-Security-Policy","default-src 'self'; style-src 'self'; script-src 'self'; img-src 'self'; frame-ancestors 'none'; base-uri 'none'")
            for k,v in (extra or {}).items():self.send_header(k,v)
            self.end_headers();self.wfile.write(body)
        def local(self):
            return self.headers.get("Host") in (f"127.0.0.1:{port}",f"localhost:{port}")
        def do_GET(self):
            if not self.local():return self.out(403,{"error":"Host no permitido"})
            path=urlsplit(self.path).path
            try:
                if path=="/api/config":return self.out(200,{"token":token,"games":GAMES})
                if path=="/api/history":return self.out(200,receiver.history())
                if path=="/api/inventory":return self.out(200,receiver.inventory())
                if re.fullmatch(r"/api/pk3/[0-9a-f-]{36}",path):
                    rid=path.split("/")[-1];return self.out(200,receiver.download(rid),"application/octet-stream",{"Content-Disposition":f'attachment; filename="{rid}.pk3"'})
                files={"/":"index.html","/app.js":"app.js","/style.css":"style.css"}
                if path in files:
                    p=ROOT/"web"/files[path];return self.out(200,p.read_bytes(),{".html":"text/html; charset=utf-8",".js":"text/javascript; charset=utf-8",".css":"text/css; charset=utf-8"}[p.suffix])
                if re.fullmatch(r"/sprites/(shiny/)?[0-9]{1,3}\.png",path):
                    p=ROOT/"web"/path[1:];return self.out(200,p.read_bytes(),"image/png")
                return self.out(404,{"error":"No encontrado"})
            except FileNotFoundError:return self.out(404,{"error":"Recurso ausente"})
            except Exception as e:return self.out(503,{"error":str(e)})
        def do_POST(self):
            if not self.local() or self.headers.get("Origin") not in (f"http://127.0.0.1:{port}",f"http://localhost:{port}") or self.headers.get("X-Link-Token")!=token:return self.out(403,{"error":"Solicitud no autorizada"})
            if self.path!="/api/receive":return self.out(404,{"error":"No encontrado"})
            try:
                n=int(self.headers.get("Content-Length","0"))
                if not 1<=n<=4096:raise ValueError("Longitud inválida")
                req=json.loads(self.rfile.read(n));return self.out(200,receiver.receive(req))
            except ValueError as e:return self.out(400,{"error":str(e)})
            except Exception as e:return self.out(503,{"error":str(e)})
    return ThreadingHTTPServer(("127.0.0.1",port),Handler)
def main():
    p=argparse.ArgumentParser();p.add_argument("--port",type=int,default=8765);p.add_argument("--link-port",type=int,default=4000);p.add_argument("--db",type=pathlib.Path,default=ROOT/"switch-received.sqlite3");p.add_argument("--no-browser",action="store_true");a=p.parse_args()
    catalog=json.loads((ROOT/"catalog.json").read_text());r=Receiver(a.db,Link(a.link_port),catalog)
    with serve(r,a.port) as http:
        url=f"http://127.0.0.1:{a.port}/";print("L3-SIM Universal | "+url+" | solo localhost",flush=True)
        if not a.no_browser:webbrowser.open(url)
        try:http.serve_forever()
        except KeyboardInterrupt:pass
if __name__=="__main__":main()
