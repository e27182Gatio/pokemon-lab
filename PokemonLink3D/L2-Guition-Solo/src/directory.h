#pragma once
#include "inventory.h"
namespace plbox {
struct Entry {
 uint32_t crc;
 uint16_t id;
 uint8_t bank,slot;
 bool shiny() const{return id&0x8000;}
 int number()const{return id&0x7fff;}
};
struct Directory14 {
 Entry rows[9*SLOTS];
 uint16_t matches[9*SLOTS];
 int count=0,found=0,stars=0,unique=0;
 uint8_t seen[387]{},used[9]{},rare[9]{};
 bool readable[9]{};
 void clear(){
  count=found=stars=unique=0;
  memset(seen,0,sizeof seen);memset(used,0,sizeof used);
  memset(rare,0,sizeof rare);memset(readable,0,sizeof readable);
 }
 bool add(int n,const State& state,int (*dex)(uint16_t)){
  if(n<0||n>=9||readable[n]||!valid(state))return false;
  int start=count;
  for(int i=0;i<SLOTS;i++){
   auto&r=state.slots[i];if(!r.len)continue;
   Pokemon p;
   if(decode(r.pk,r.len,p)){count=start;return false;}
   int d=dex(p.species);
   if(d<1||d>386){count=start;return false;}
   rows[count++]={crc32(r.pk,r.len),uint16_t(d|(p.shiny?0x8000:0)),uint8_t(n),uint8_t(i)};
  }
  for(int i=start;i<count;i++){
   int d=rows[i].number();
   if(!seen[d]){seen[d]=1;unique++;}
   if(rows[i].shiny()){stars++;rare[n]++;}
  }
  readable[n]=true;used[n]=count-start;return true;
 }
 void filter(int d,bool shiny){
  found=0;
  for(int i=0;i<count;i++)
   if((!d||rows[i].number()==d)&&(!shiny||rows[i].shiny()))matches[found++]=i;
 }
};
}
