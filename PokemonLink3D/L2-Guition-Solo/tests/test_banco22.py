import sys,pathlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]))
import banco22 as b
class Port:
    def __init__(self,bad=False):
        self.bad=bad
        self.q=[]
    def write(self,data):
        if data==b'RADIO TEST\n':
            self.q.append(b'OK RADIO TEST\n')
            self.n=0
            return
        tag=data.split()[1]
        assert len(tag)==72
        if self.bad:tag=b'X'*72
        self.n+=1
        if self.n==2:
            self.q.append(b'RADIO state=DONE run=3 sample=0 total=0 ms=2500 free_before=123 min_sample=44 free_after=123 max_block=88 gap_ms=33 error=0\n')
            self.q.append(('CHANNELS '+' '.join(f'{k}=0' for k in range(1,15))+'\n').encode())
        self.q.append(b'OK PROBE '+tag+f' 3 {int(self.n==1)} 100 1\n'.encode())
    def readline(self):return self.q.pop(0)
assert b.scan(Port())['usb_ok']==1
try:b.scan(Port(True))
except RuntimeError:pass
else:raise AssertionError()
assert b.port_name('COM13')=='COM13'
print('PASS concurrent scan, crossed end-of-scan reply, mismatch rejection and COM port')
