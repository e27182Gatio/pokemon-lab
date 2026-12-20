#pragma once
#include "inventory.h"
namespace plbox {
struct Receipt15 {
 uint8_t bytes[344]{};
 unsigned length=0,used=0;
 uint32_t hash=0;
 void clear(){length=used=hash=0;}
 bool start(unsigned n,uint32_t c){
  clear();if(n!=328&&n!=344)return false;
  length=n;hash=c;return true;
 }
 bool append(unsigned offset,const char* hexdata){
  size_t n=strlen(hexdata);
  if(!length||offset!=used||!n||n%2||n>192||n/2>length-used)return false;
  if(!unhex(hexdata,n/2,bytes+used))return false;
  used+=n/2;return true;
 }
 bool complete()const{return length&&used==length&&crc32(bytes,used)==hash;}
};
}
