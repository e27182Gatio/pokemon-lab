#include "transfer.h"
#include <cassert>
#include <fstream>
using namespace plbox;
struct Memory: Backend {
 State saved{};
 bool fail=false;
 bool commit(const State& s) override {
  if(fail)return false;
  saved=s;
  return true;
 }
};
int main(int argc,char**argv){
 assert(argc==2);
 uint8_t pk[100];std::ifstream f(argv[1],std::ios::binary);
 assert(f.read((char*)pk,100));
 Pokemon m;assert(!decode(pk,100,m)&&m.shiny&&m.species==158);
 printf("Test record %08X, %s, level %d\n",unsigned(crc32(pk,100)),m.trainer,m.level);
 Memory a,b; Box src(a),dst(b);
 assert(transfer(src,dst,0,true)==Result::Empty);
 assert(!strcmp(src.put(pk,100),"OK STORED"));
 assert(transfer(src,src,0,true)==Result::Invalid);
 b.fail=true;
 assert(transfer(src,dst,0,true)==Result::WriteFailed);
 assert(occupied(a.saved)==1&&occupied(b.saved)==0);
 b.fail=false;
 assert(transfer(src,dst,0,false)==Result::Done);
 assert(occupied(a.saved)==1&&occupied(b.saved)==1);
 assert(transfer(src,dst,0,true)==Result::Duplicate);
 assert(occupied(a.saved)==1);
 dst.state=b.saved=State{};
 a.fail=true;
 assert(transfer(src,dst,0,true)==Result::SourceFailed);
 assert(occupied(a.saved)==1&&occupied(b.saved)==1);
 a.fail=false;
 dst.state=b.saved=State{};
 for(int i=0;i<30;i++){pk[85]=i;assert(!strcmp(dst.put(pk,100),"OK STORED"));}
 assert(transfer(src,dst,0,true)==Result::Full);
 assert(occupied(a.saved)==1);
 dst.state=b.saved=State{};
 assert(transfer(src,dst,0,true)==Result::Done);
 assert(occupied(a.saved)==0&&occupied(b.saved)==1);
 assert(valid(a.saved)&&valid(b.saved));
 assert(!memcmp(b.saved.slots[0].pk,pk,85));
 puts("PASS empty, same bank, failed write, copy, duplicate, source failure, full, move");
}
