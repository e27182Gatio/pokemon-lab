#include "protocol.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
using namespace plsim;
struct Memory:Store{
 bool fail=false;int writes=0;std::vector<uint8_t> data;
 bool save(const uint8_t*p,size_t n)override{if(fail)return false;data.assign(p,p+n);writes++;return true;}
};
static std::vector<uint8_t> load(const std::string&p){std::ifstream f(p,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
static std::string frame(const std::vector<uint8_t>&p,bool bad=false){
 char head[20];snprintf(head,sizeof head,"PUT %08X ",unsigned(crc32(p.data(),p.size())^bad));
 std::string s=head;const char*h="0123456789abcdef";for(auto v:p){s+=h[v>>4];s+=h[v&15];}return s;
}
static std::string feed(Session&s,const std::string&str,uint32_t now){std::string r;for(unsigned char c:str)if(auto p=s.feed(c,now))r=p;return r;}
int main(int argc,char**argv){
 assert(argc==2);std::string root=argv[1];int count=0;
 for(int k=0;k<24;k++)for(int shiny=0;shiny<2;shiny++)for(int size:{80,100}){
  auto p=load(root+"/"+std::to_string(k)+"-"+std::to_string(shiny)+"-"+std::to_string(size)+".pk3");
  Pokemon a;assert(!decode(p.data(),p.size(),a));assert(a.species==158&&a.dex==158&&a.pid%24==unsigned(k)&&a.shiny==bool(shiny)&&a.party==(size==100));
  assert(a.xp==3375&&a.iv[0]==31&&a.iv[5]==21&&a.ev[1]==12&&a.moves[2]==55&&!strcmp(a.name,"TOTODILE")&&!strcmp(a.trainer,"SIM"));
  if(size==100)assert(a.level==15&&a.hp==44);count++;
 }
 auto p=load(root+"/7-0-100.pk3"),q=load(root+"/23-1-80.pk3");
 assert(crc32((const uint8_t*)"123456789",9)==0xcbf43926u);
 Memory mem;Session s(mem);
 assert(feed(s,frame(p)+"\n",0)=="ERR NO_SESSION");assert(!s.has);
 assert(feed(s,"HELLO\r\n",0)=="OK HELLO L1-SIM");
 assert(feed(s,frame(p)+"\n",1)=="OK STORED");assert(mem.writes==1&&s.has);
 assert(feed(s,frame(p)+"\n",2)=="OK DUPLICATE"&&mem.writes==1);
 auto bad=p;bad[42]^=1;assert(feed(s,frame(bad)+"\n",3)=="ERR PK_CHECKSUM");
 assert(feed(s,frame(q,true)+"\n",4)=="ERR TRANSPORT_CRC");
 assert(feed(s,"PUT 00000000 00\n",5)=="ERR SIZE");
 auto hexframe=frame(q);hexframe.back()='z';assert(feed(s,hexframe+"\n",6)=="ERR HEX");
 mem.fail=true;assert(feed(s,frame(q)+"\n",7)=="ERR STORAGE");assert(mem.data==p&&mem.writes==1);
 mem.fail=false;
 assert(feed(s,frame(q).substr(0,60),10).empty());
 assert(!s.tick(3009));assert(!strcmp(s.tick(3010),"ERR LINE_TIMEOUT"));assert(!s.active&&mem.data==p);
 assert(feed(s,"remaining bytes\n",3011).empty());assert(feed(s,"HELLO\n",3012)=="OK HELLO L1-SIM");
 assert(!strcmp(s.tick(18012),"ERR LINK_TIMEOUT"));assert(!s.active);
 assert(feed(s,"HELLO\n",18013)=="OK HELLO L1-SIM");assert(feed(s,frame(q)+"\n",18014)=="OK STORED");assert(mem.writes==2&&mem.data==q);
 assert(feed(s,"END\n",18015)=="OK END");assert(!s.active);
 Session restart(mem);assert(restart.restore(mem.data.data(),mem.data.size()));assert(restart.has&&restart.pokemon.shiny&&restart.savedLen==80);
 assert(!restart.restore(bad.data(),bad.size()));assert(restart.pokemon.shiny);
 assert(feed(restart,std::string(260,'x')+"\n",0)=="ERR FRAME");
 assert(feed(restart,"HELLO\n",0)=="OK HELLO L1-SIM");
 // 32-bit millis wrap and disconnect.
 restart.last=0xfffffff0u;assert(!restart.tick(20));assert(!strcmp(restart.tick(15000),"ERR LINK_TIMEOUT"));
 std::cout<<"L1-SIM PASS: "<<count<<" PK3 vectors, all 24 permutations, normal/shiny, 80/100 bytes; CRC, corruption, duplicate, storage failure, line/session timeout, restore, oversized frames and clock wrap\n";
}
