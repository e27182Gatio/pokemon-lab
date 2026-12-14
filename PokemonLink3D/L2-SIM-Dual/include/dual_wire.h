#pragma once
#include "protocol.h"
namespace pldual {
using namespace plsim;
static constexpr size_t LINE_CAP=320;
static inline bool hex32(const char*s,uint32_t &v){v=0;for(int i=0;i<8;i++){if(!s[i])return false;int h=hex(s[i]);if(h<0)return false;v=(v<<4)|h;}return true;}
struct Line {
 char data[LINE_CAP]={};size_t used=0;bool discard=false;uint32_t start=0;
 void reset(){used=0;discard=false;}
 void tick(uint32_t now){if(used&&uint32_t(now-start)>=1000){used=0;discard=true;}}
 const char* feed(uint8_t c,uint32_t now){
  if(c=='\r')return nullptr;
  if(c=='\n'){if(discard){reset();return nullptr;}if(!used)return nullptr;data[used]=0;used=0;return data;}
  if(discard)return nullptr;
  if(c<32||c>126||used>=sizeof(data)-1){used=0;discard=true;return nullptr;}
  if(!used)start=now;data[used++]=char(c);return nullptr;
 }
};
static inline bool request(const char*s,uint32_t &seq){return strlen(s)==10&&s[0]=='Q'&&s[1]==' '&&hex32(s+2,seq);}
static inline void query(char*out,uint32_t seq){snprintf(out,11,"Q %08X",unsigned(seq));}
// S seq active event payload CRC32. CRC covers ASCII body up to space before CRC.
static inline bool encode(const Session&s,uint32_t seq,char*out,size_t cap){
 int n=snprintf(out,cap,"S %08X %d %s ",unsigned(seq),int(s.active),s.event);
 if(n<0||size_t(n)>=cap)return false;size_t pos=n;
 const char*h="0123456789abcdef";
 if(s.has){if(pos+s.savedLen*2+10>=cap)return false;for(size_t i=0;i<s.savedLen;i++){out[pos++]=h[s.saved[i]>>4];out[pos++]=h[s.saved[i]&15];}}
 else{if(pos+11>=cap)return false;out[pos++]='-';}
 uint32_t crc=crc32((const uint8_t*)out,pos);
 snprintf(out+pos,cap-pos," %08X",unsigned(crc));return true;
}
struct Snapshot{
 bool has=false,active=false;uint8_t pk[100]={};size_t len=0;Pokemon pokemon{};char event[32]="WAITING";
};
static inline bool parse(const char*s,uint32_t expected,Snapshot &out){
 size_t n=strlen(s);if(n<25||n>=LINE_CAP||s[0]!='S'||s[1]!=' '||s[10]!=' '||s[12]!=' '||(s[11]!='0'&&s[11]!='1'))return false;
 uint32_t seq,c;if(!hex32(s+2,seq)||seq!=expected||s[n-9]!=' '||!hex32(s+n-8,c)||c!=crc32((const uint8_t*)s,n-9))return false;
 Snapshot a{};a.active=s[11]=='1';
 const char*p=s+13,*sep=strchr(p,' ');if(!sep||sep==p||size_t(sep-p)>=sizeof(a.event))return false;
 for(const char*q=p;q<sep;q++)if(!((*q>='A'&&*q<='Z')||*q=='_'))return false;
 memcpy(a.event,p,sep-p);a.event[sep-p]=0;p=sep+1;size_t plen=(s+n-9)-p;
 if(plen==1&&*p=='-'){out=a;return true;}
 if(plen!=160&&plen!=200)return false;
 a.len=plen/2;if(!unhex(p,a.len,a.pk)||decode(a.pk,a.len,a.pokemon))return false;
 a.has=true;out=a;return true;
}
// Unsigned difference handles millis rollover; reject a stale timestamp
// (negative signed modular delta) rather than declaring an instant timeout.
static inline bool elapsed(uint32_t now,uint32_t then,uint32_t interval){
 uint32_t delta=now-then;return delta<0x80000000u&&delta>=interval;
}
struct TouchLatch {
 bool held=false,releasing=false;uint32_t releasedAt=0;
 bool update(bool down,uint32_t now){
  if(down){releasing=false;if(held)return false;held=true;return true;}
  if(!held)return false;
  if(!releasing){releasing=true;releasedAt=now;}
  else if(elapsed(now,releasedAt,80)){held=false;releasing=false;}
  return false;
 }
};
struct DisplayLink {
 Snapshot snap{};bool online=false,pending=false;uint32_t seq=0,sent=0,last=0;
 explicit DisplayLink(uint32_t seed=0):seq(seed){}
 bool due(uint32_t now)const{return !pending||elapsed(now,sent,700);}
 uint32_t poll(uint32_t now){pending=true;sent=now;return ++seq;}
 bool accept(const char*s,uint32_t now){Snapshot a;if(!pending||!parse(s,seq,a))return false;snap=a;online=true;pending=false;last=now;return true;}
 bool tick(uint32_t now){if(online&&elapsed(now,last,3000)){online=false;return true;}return false;}
};
}
