import os,sys,tempfile,threading,socket,hmac,struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from wifi import Crystal,crc
key=b'0123456789ABCDEF'
payload=bytes(range(164))*2
s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
s.bind(('127.0.0.1',0))
def simulate():
    for i in range(10):
        m,a=s.recvfrom(512)
        assert hmac.compare_digest(hmac.digest(key,m[:-32],'sha256'),m[-32:])
        op=m[3:4]
        data=payload if op==b'G' else b''
        if op in (b'U',b'E'):assert m[12:-32]==payload
        status={b'G':b'DATA',b'E':b'MATCH',b'U':b'PENDING',b'S':b'DUPLICATE',b'P':b'READY'}[op]
        if i==0:continue
        raw=b'R'+m[1:8]+struct.pack('<III16s',crc(data)+(i==1),85000,i,status)+data
        s.sendto(raw+hmac.digest(key,raw,'sha256'),a)
threading.Thread(target=simulate,daemon=True).start()
c=Crystal(key,s.getsockname())
assert c.request(b'P')[4]==2
with tempfile.TemporaryDirectory() as d:
    old=os.getcwd()
    os.chdir(d)
    c.export(2)
    f=next(Path('EXPORT').glob('*'))
    assert f.read_bytes()==payload and len(next(Path('.').glob('*.csv')).read_text().splitlines())==3
    c.receive(f)
    os.chdir(old)
c.sock.close()
s.close()
print('PASS WiFi UDP loss, CRC, transfer, CSV and duplicate')
