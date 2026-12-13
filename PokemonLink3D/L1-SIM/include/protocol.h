#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

namespace plsim {
static constexpr size_t MAX_PK=100;
static inline uint16_t u16(const uint8_t*p){return uint16_t(p[0])|uint16_t(p[1])<<8;}
static inline uint32_t u32(const uint8_t*p){return uint32_t(u16(p))|uint32_t(u16(p+2))<<16;}
static inline uint32_t crc32(const uint8_t*p,size_t n){
 uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((0u-(c&1))&0xedb88320u);}return ~c;
}
static constexpr const char* ORDER[24]={"GAEM","GAME","GEAM","GEMA","GMAE","GMEA","AGEM","AGME","AEGM","AEMG","AMGE","AMEG","EGAM","EGMA","EAGM","EAMG","EMGA","EMAG","MGAE","MGEA","MAGE","MAEG","MEGA","MEAG"};
struct Pokemon{
 uint16_t species=0,dex=0,item=0,checksum=0,hp=0,maxhp=0,moves[4]={};
 uint32_t pid=0,otid=0,xp=0;uint8_t level=0,nature=0,ev[6]={},iv[6]={};
 bool shiny=false,party=false,egg=false;char name[11]={},trainer[8]={};
};
static inline void name(const uint8_t*p,size_t n,char*out){
 size_t i=0;for(;i<n&&p[i]!=0xff;i++){uint8_t c=p[i];out[i]=c>=0xbb&&c<=0xd4?'A'+c-0xbb:c>=0xd5&&c<=0xee?'a'+c-0xd5:c>=0xa1&&c<=0xaa?'0'+c-0xa1:c==0?' ':'?';}out[i]=0;
}
static inline const char* decode(const uint8_t*p,size_t n,Pokemon &v){
 if(n!=80&&n!=100)return "SIZE";
 Pokemon a{};a.pid=u32(p);a.otid=u32(p+4);uint32_t key=a.pid^a.otid;
 uint8_t raw[48];for(int i=0;i<48;i++)raw[i]=p[32+i]^uint8_t(key>>(8*(i%4)));
 uint32_t sum=0;for(int i=0;i<48;i+=2)sum+=u16(raw+i);
 a.checksum=u16(p+28);if(uint16_t(sum)!=a.checksum)return "PK_CHECKSUM";
 if((p[19]&1)||!(p[19]&2))return "PK_FLAGS";
 const char* order=ORDER[a.pid%24];const uint8_t *g=nullptr,*at=nullptr,*e=nullptr,*m=nullptr;
 for(int i=0;i<4;i++){const uint8_t*q=raw+i*12;switch(order[i]){case 'G':g=q;break;case 'A':at=q;break;case 'E':e=q;break;case 'M':m=q;break;}}
 a.species=u16(g);if(a.species>=1&&a.species<=251)a.dex=a.species;
 else if(a.species>=277&&a.species<=411)a.dex=a.species-25; // internal Hoenn order differs from national order; do not label as National Dex below
 else return "SPECIES";
 if(a.species>=277)a.dex=0; // avoid incorrect mapping of Hoenn indices
 a.item=u16(g+2);a.xp=u32(g+4);a.nature=a.pid%25;
 for(int i=0;i<4;i++)a.moves[i]=u16(at+i*2);
 uint32_t ivs=u32(m+4);for(int i=0;i<6;i++){a.ev[i]=e[i];a.iv[i]=(ivs>>(5*i))&31;}
 a.egg=(ivs>>30)&1;if(a.egg||(p[19]&4))return "EGG_UNSUPPORTED";
 a.shiny=((a.pid&65535)^(a.pid>>16)^(a.otid&65535)^(a.otid>>16))<8;
 name(p+8,10,a.name);name(p+20,7,a.trainer);
 a.party=n==100;if(a.party){a.level=p[84];a.hp=u16(p+86);a.maxhp=u16(p+88);if(a.level<1||a.level>100||!a.maxhp||a.hp>a.maxhp)return "PARTY_FIELDS";}
 v=a;return nullptr;
}
static inline const char* speciesName(uint16_t s){switch(s){case 158:return "TOTODILE";case 6:return "CHARIZARD";case 25:return "PIKACHU";case 1:return "BULBASAUR";case 4:return "CHARMANDER";case 7:return "SQUIRTLE";default:return "POKEMON";}}
static inline int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
static inline bool unhex(const char*s,size_t n,uint8_t*p){for(size_t i=0;i<n;i++){int a=hex(s[i*2]),b=hex(s[i*2+1]);if(a<0||b<0)return false;p[i]=uint8_t(a*16+b);}return true;}
struct Store {
 virtual bool save(const uint8_t*,size_t)=0;
 virtual ~Store()=default;
};
struct Session {
 static constexpr uint32_t SESSION_MS=15000,LINE_MS=3000;
 bool active=false,has=false,discard=false;uint32_t last=0,lineAt=0;
 uint8_t saved[MAX_PK]={};size_t savedLen=0;Pokemon pokemon{};
 char line[240]={};size_t used=0;
 const char* event="WAITING";Store &store;
 explicit Session(Store&s):store(s){}
 bool restore(const uint8_t*p,size_t n){Pokemon a;if(decode(p,n,a))return false;memcpy(saved,p,n);savedLen=n;pokemon=a;has=true;event="RESTORED";return true;}
 void resetLink(){active=false;used=0;discard=false;}
 const char* tick(uint32_t now){
  if(used&&uint32_t(now-lineAt)>=LINE_MS){resetLink();discard=true;event="LINE_TIMEOUT";return "ERR LINE_TIMEOUT";}
  if(active&&uint32_t(now-last)>=SESSION_MS){resetLink();event="LINK_TIMEOUT";return "ERR LINK_TIMEOUT";}
  return nullptr;
 }
 const char* command(const char*s,uint32_t now){
  if(!strcmp(s,"HELLO")){active=true;last=now;event="CONNECTED";return "OK HELLO L1-SIM";}
  if(!strcmp(s,"STATUS"))return has?"OK STATUS STORED":"OK STATUS EMPTY";
  if(!strcmp(s,"END")){resetLink();event="DISCONNECTED";return "OK END";}
  if(!active)return "ERR NO_SESSION";
  last=now;
  if(!strcmp(s,"PING"))return "OK PONG";
  if(strncmp(s,"PUT ",4))return "ERR COMMAND";
  // PUT <8 hex CRC32> <160 or 200 hex chars>
  const char*q=s+4;if(strlen(q)<10||q[8]!=' ')return "ERR FRAME";
  uint32_t expected=0;for(int i=0;i<8;i++){int h=hex(q[i]);if(h<0)return "ERR FRAME";expected=expected*16+h;}
  q+=9;size_t len=strlen(q);if(len!=160&&len!=200)return "ERR SIZE";
  uint8_t candidate[MAX_PK];len/=2;if(!unhex(q,len,candidate))return "ERR HEX";
  if(crc32(candidate,len)!=expected){event="CRC_ERROR";return "ERR TRANSPORT_CRC";}
  Pokemon a;const char* error=decode(candidate,len,a);
  if(error){event=error;if(!strcmp(error,"PK_CHECKSUM"))return "ERR PK_CHECKSUM";if(!strcmp(error,"SPECIES"))return "ERR SPECIES";if(!strcmp(error,"PARTY_FIELDS"))return "ERR PARTY_FIELDS";if(!strcmp(error,"EGG_UNSUPPORTED"))return "ERR EGG_UNSUPPORTED";return "ERR PK_FLAGS";}
  if(has&&savedLen==len&&!memcmp(saved,candidate,len)){event="ALREADY_STORED";return "OK DUPLICATE";}
  if(!store.save(candidate,len)){event="STORAGE_ERROR";return "ERR STORAGE";}
  restore(candidate,len);event="STORED";return "OK STORED";
 }
 const char* feed(uint8_t byte,uint32_t now){
  if(byte=='\r')return nullptr;
  if(byte=='\n'){if(discard){discard=false;used=0;return nullptr;}if(!used)return nullptr;line[used]=0;used=0;return command(line,now);}
  if(discard)return nullptr;
  if(byte<32||byte>126||used>=sizeof(line)-1){resetLink();discard=true;event="FRAME_ERROR";return "ERR FRAME";}
  if(!used)lineAt=now;line[used++]=char(byte);return nullptr;
 }
};
}
