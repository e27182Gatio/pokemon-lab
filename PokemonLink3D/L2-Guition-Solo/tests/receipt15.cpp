#include "receipt15.h"
#include <cassert>
using namespace plbox;
int main(){
 Receipt15 r;uint8_t data[344];char raw[193];
 for(int i=0;i<344;i++)data[i]=i%256;
 assert(!r.start(100,0)&&!r.start(354,0)&&!r.complete());
 for(unsigned n=328;n<=344;n+=16){
  auto c=crc32(data,n);
  for(int bad=0;bad<2;bad++){
   assert(r.start(n,c^bad));
   assert(!r.append(1,"00")&&!r.append(0,"0")&&!r.append(0,"xx"));
   for(unsigned k=0;k<n;k+=80){
    unsigned size=n-k>80?80:n-k;tohex(data+k,size,raw);
    assert(!r.complete()&&r.append(k,raw)&&!r.append(k,raw));
   }
   assert(!r.append(n,"00")&&r.complete()==!bad);
   r.clear();assert(!r.complete());
  }
 }
 puts("PASS PL15 receipt sizes, offsets, truncation, invalid hex, overflow, CRC");
}
