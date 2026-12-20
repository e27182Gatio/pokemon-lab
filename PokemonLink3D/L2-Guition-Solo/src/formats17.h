#pragma once
#include "inventory.h"
namespace files17 {
using namespace plbox;
// Guition stores the Gen III in-game representation. PKHeX also exports
// the four canonical Growth, Attacks, EV and Misc blocks in .pk3 files.
inline const char* normalize3(uint8_t* bytes,size_t len,bool storedOnly,Pokemon& mon){
 if(len!=80&&len!=100)return "SIZE";
 if(!storedOnly){
  uint16_t checksum=0;
  for(int i=32;i<80;i+=2)checksum+=u16(bytes+i);
  if(checksum==u16(bytes+28)){
   uint8_t tmp[100];memcpy(tmp,bytes,len);
   uint32_t pid=u32(bytes),key=pid^u32(bytes+4);
   const char* order=ORDER[pid%24];
   const char* canonical="GAEM";
   for(int i=0;i<4;i++){
    const int block=strchr(canonical,order[i])-canonical;
    for(int j=0;j<12;j++)
     tmp[32+12*i+j]=bytes[32+12*block+j]^uint8_t(key>>(8*(j%4)));
   }
   auto err=decode(tmp,len,mon);
   if(!err){memcpy(bytes,tmp,len);return nullptr;}
   if(!decode(bytes,len,mon))return nullptr;
   return err;
  }
 }
 return decode(bytes,len,mon);
}
struct Info9{
 uint16_t species=0;
 uint8_t form=0,level=0;
 bool shiny=false,egg=false;
 char label[13]={};
};
// Plain PKHeX PA9 stored/party. Other formats share these lengths.
// Validate layout and checksum, without asserting provenance or legality.
inline const char* inspect9(const uint8_t* p,size_t n,Info9& v){
 if(n!=328&&n!=344)return "SIZE";
 if(u16(p+4))return "SANITY";
 uint16_t sum=0;
 for(int i=8;i<328;i+=2)sum+=u16(p+i);
 if(sum!=u16(p+6))return "CHECKSUM";
 unsigned species=u16(p+8);
 if(!species||species>1025)return "SPECIES";
 if(p[32]>24||p[33]>24||p[35]>1)return "FIELDS";
 if(n==344&&p[328]>100)return "LEVEL";
 v=Info9{};v.species=species;v.form=p[36];v.level=n==344?p[328]:0;
 v.egg=(u32(p+140)>>30)&1;
 v.shiny=(u16(p+12)^u16(p+14)^u16(p+28)^u16(p+30))<16;
 for(int i=0;i<12;i++){
  auto c=u16(p+88+2*i);if(!c||c==0xffff)break;
  v.label[i]=c>=32&&c<=126?char(c):'?';
 }
 return nullptr;
}
}
