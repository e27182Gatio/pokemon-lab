#include "directory.h"
#include <cassert>
#include <fstream>
using namespace plbox;
int main(int argc,char**argv){
 assert(argc==2);
 State s;
 Record r;r.len=100;assert(std::ifstream(argv[1],std::ios::binary).read((char*)r.pk,100));
 auto dex=[](uint16_t n){return int(n);};
 Directory14 d;d.clear();
 for(auto&v:s.slots)v=r;
 for(int i=0;i<=8;i++)assert(d.add(i,s,dex));
 assert(!d.add(0,s,dex)&&d.unique==1&&d.stars==270);
 d.filter(158,true);assert(d.found==270&&d.rows[d.matches[269]].slot==29);
 d.filter(1,false);assert(!d.found);
 d.clear();s.slots[0].pk[40]^=1;
 assert(!d.add(1,s,dex)&&!d.readable[1]&&!d.count);
 assert(d.add(0,State{},dex)&&d.readable[0]);
 puts("PASS directory 270, shiny, unique, empty, invalid");
}
