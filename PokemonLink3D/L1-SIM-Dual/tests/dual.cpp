#include "dual_wire.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
using namespace pldual;
struct Mem:Store{bool save(const uint8_t*,size_t)override{return true;}};
int main(int argc,char**argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> p{std::istreambuf_iterator<char>(f),{}};assert(p.size()==100);
 Mem mem;Session s(mem);DisplayLink d(42);char msg[LINE_CAP],q[11];uint32_t seq=d.poll(0),got;
 query(q,seq);assert(request(q,got)&&got==seq);assert(!request("Q 0000000Z",got));
 assert(encode(s,seq,msg,sizeof msg)&&d.accept(msg,1)&&d.online&&!d.snap.has);
 assert(s.restore(p.data(),p.size()));s.active=true;s.event="STORED";
 seq=d.poll(700);assert(encode(s,seq,msg,sizeof msg));
 std::string valid=msg;assert(d.accept(valid.c_str(),701));assert(d.snap.has&&d.snap.len==100&&d.snap.pokemon.shiny);
 assert(!d.accept(valid.c_str(),702)); // duplicate response
 seq=d.poll(1400);assert(encode(s,seq,msg,sizeof msg));msg[strlen(msg)-1]^=1;
 assert(!d.accept(msg,1401)&&d.snap.has);assert(!d.accept(valid.c_str(),1402)); // stale sequence
 assert(!d.tick(3700));assert(d.tick(3701)&&!d.online&&d.snap.has);
 seq=d.poll(4200);assert(encode(s,seq,msg,sizeof msg)&&d.accept(msg,4201)&&d.online);
 // Valid outer CRC but corrupted inner PK3 must be rejected.
 s.saved[42]^=1;seq=d.poll(4900);assert(encode(s,seq,msg,sizeof msg));assert(!d.accept(msg,4901));assert(d.snap.pk[42]==p[42]);s.saved[42]^=1;
 Line line;assert(!line.feed('S',1));line.tick(1001);assert(!line.feed('Q',1002));assert(!line.feed('\n',1003));
 const char* r=nullptr;for(char ch:std::string("Q 00000001\n"))r=line.feed(ch,1004);assert(r&&request(r,got)&&got==1);
 for(int i=0;i<400;i++)line.feed('a',2000);assert(!line.feed('\n',2001));
 std::cout<<"DUAL PASS: empty/valid, CRC, inner checksum, duplicate, stale sequence, timeout, reconnect, truncated and oversized UART lines\n";
}
