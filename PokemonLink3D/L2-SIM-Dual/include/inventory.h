#pragma once
#include "dual_wire.h"
namespace plbox {
using namespace plsim;
using namespace pldual;
constexpr int SLOTS=30, HISTORY=32;
struct Record{uint8_t len=0,pk[100]={};};
struct Event{uint32_t serial=0,crc=0;uint16_t species=0;uint8_t slot=0,kind=0;};
struct State{
 uint32_t magic=0x32424c50,revision=0;
 Record slots[SLOTS]{};
 Event events[HISTORY]{};
 uint8_t head=0,count=0;
};
static inline int occupied(const State&s){int n=0;for(auto&r:s.slots)n+=r.len!=0;return n;}
static inline bool valid(const State&s){
 if(s.magic!=0x32424c50||s.head>=HISTORY||s.count>HISTORY)return false;
 for(auto&r:s.slots){Pokemon p;if(r.len&&decode(r.pk,r.len,p))return false;}
 for(int i=0;i<s.count;i++){auto&e=s.events[(s.head+HISTORY-1-i)%HISTORY];if(e.slot>=SLOTS||e.kind<1||e.kind>2)return false;}
 return true;
}
struct Backend{virtual bool commit(const State&)=0;virtual ~Backend()=default;};
struct Box {
 State state{};Backend& backend;int slot=-1;explicit Box(Backend&b):backend(b){}
 void log(State&s,int i,int kind,const Record&r){
  Pokemon p;decode(r.pk,r.len,p);s.revision++;
  s.events[s.head]={s.revision,crc32(r.pk,r.len),p.species,uint8_t(i),uint8_t(kind)};
  s.head=(s.head+1)%HISTORY;if(s.count<HISTORY)s.count++;
 }
 const char* put(const uint8_t*p,size_t n){
  Pokemon mon;if(decode(p,n,mon))return "ERR PK3";
  int free=-1;for(int i=0;i<SLOTS;i++){auto&r=state.slots[i];if(!r.len&&free<0)free=i;if(r.len==n&&!memcmp(r.pk,p,n)){slot=i;return "OK DUPLICATE";}}
  if(free<0)return "ERR FULL";
  State next=state;auto&r=next.slots[free];r.len=n;memcpy(r.pk,p,n);log(next,free,1,r);
  if(!backend.commit(next))return "ERR STORAGE";
  state=next;slot=free;return "OK STORED";
 }
 const char* remove(int i,uint32_t crc){
  if(i<0||i>=SLOTS||!state.slots[i].len)return "ERR EMPTY";
  auto&r=state.slots[i];if(crc32(r.pk,r.len)!=crc)return "ERR STALE";
  State next=state;log(next,i,2,r);next.slots[i]=Record{};
  if(!backend.commit(next))return "ERR STORAGE";
  state=next;slot=-1;return "OK SENT_SIM";
 }
};
static inline bool seal(char*s,size_t cap){size_t n=strlen(s);if(n+10>cap)return false;snprintf(s+n,cap-n," %08X",unsigned(crc32((const uint8_t*)s,n)));return true;}
static inline bool verify(char*s){size_t n=strlen(s);uint32_t crc;if(n<10||s[n-9]!=' '||!hex32(s+n-8,crc)||crc!=crc32((const uint8_t*)s,n-9))return false;s[n-9]=0;return true;}
static inline void tohex(const uint8_t*p,size_t n,char*out){const char*h="0123456789abcdef";for(size_t i=0;i<n;i++){out[2*i]=h[p[i]>>4];out[2*i+1]=h[p[i]&15];}out[n*2]=0;}
struct Catalog{
 uint32_t revision=0;uint16_t species[SLOTS]={};bool shiny[SLOTS]={};
};
static inline bool catalog(const State&s,uint32_t seq,char*out,size_t cap){
 // 30 fixed four-hex-digit entries: internal species and shiny flag bit 15.
 int n=snprintf(out,cap,"B %08X %08X ",unsigned(seq),unsigned(s.revision));if(n!=20||cap<151)return false;
 for(auto&r:s.slots){Pokemon p;unsigned v=0;if(r.len&&!decode(r.pk,r.len,p))v=p.species|(p.shiny?0x8000:0);snprintf(out+n,cap-n,"%04X",v);n+=4;}
 return seal(out,cap);
}
static inline bool parseCatalog(char*s,uint32_t seq,Catalog&out){
 if(!verify(s)||strlen(s)!=140||s[0]!='B'||s[1]!=' '||s[10]!=' '||s[19]!=' ')return false;
 uint32_t got,rev;if(!hex32(s+2,got)||got!=seq||!hex32(s+11,rev))return false;
 Catalog a{};a.revision=rev;for(int i=0;i<SLOTS;i++){unsigned v=0;for(int j=0;j<4;j++){int h=hex(s[20+i*4+j]);if(h<0)return false;v=v*16+h;}a.species[i]=v&0x7fff;a.shiny[i]=v&0x8000;if(a.species[i]>411||(a.species[i]==0&&a.shiny[i]))return false;}out=a;return true;
}
}
