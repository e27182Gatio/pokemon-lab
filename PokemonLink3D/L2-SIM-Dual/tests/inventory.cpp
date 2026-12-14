#include "inventory.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <iostream>
using namespace plbox;
struct Memory:Backend{State saved{};bool fail=false;int writes=0;bool commit(const State&s)override{if(fail)return false;saved=s;writes++;return true;}};
int main(int argc,char**argv){
 assert(argc==31);Memory m;Box b(m);std::vector<std::vector<uint8_t>> v;
 for(int i=1;i<argc;i++){std::ifstream f(argv[i],std::ios::binary);v.emplace_back(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());auto&p=v.back();assert(!strcmp(b.put(p.data(),p.size()),"OK STORED"));assert(b.slot==i-1);}
 assert(occupied(b.state)==30&&valid(b.state));assert(m.writes==30);
 auto&p=v[0];assert(!strcmp(b.put(p.data(),p.size()),"OK DUPLICATE")&&m.writes==30);
 // Full test uses a different valid record (party tail outside checksum).
 auto q=p;q[85]^=1;assert(!strcmp(b.put(q.data(),q.size()),"ERR FULL"));
 assert(!strcmp(b.remove(0,crc32(p.data(),p.size())^1),"ERR STALE"));
 m.fail=true;assert(!strcmp(b.remove(0,crc32(p.data(),p.size())),"ERR STORAGE")&&occupied(b.state)==30);m.fail=false;
 assert(!strcmp(b.remove(0,crc32(p.data(),p.size())),"OK SENT_SIM")&&occupied(b.state)==29);
 assert(!strcmp(b.put(q.data(),q.size()),"OK STORED")&&occupied(b.state)==30);
 assert(b.state.count==32&&b.state.revision==32&&valid(m.saved));
 Box r(m);r.state=m.saved;assert(occupied(r.state)==30&&r.state.revision==32);
 char wire[LINE_CAP];Catalog cat;assert(catalog(r.state,77,wire,sizeof wire));assert(parseCatalog(wire,77,cat));assert(cat.revision==32&&cat.species[0]==158);
 assert(catalog(r.state,78,wire,sizeof wire));wire[30]^=1;assert(!parseCatalog(wire,78,cat));
 assert(catalog(r.state,79,wire,sizeof wire));assert(!parseCatalog(wire,78,cat));
 for(int k=0;k<5;k++){assert(!strcmp(r.remove(0,crc32(q.data(),q.size())),"OK SENT_SIM"));assert(!strcmp(r.put(q.data(),q.size()),"OK STORED"));}
 assert(r.state.count==32&&r.state.revision==42&&valid(r.state));
 std::cout<<"L2 INVENTORY PASS: 30 slots, duplicate, full, stale CRC, failed write, simulated outbound, history ring, restore, catalog CRC and sequence\n";
}
