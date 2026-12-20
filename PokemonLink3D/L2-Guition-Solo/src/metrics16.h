#pragma once
#include <stdint.h>
namespace radio16 {
struct Metrics {
 uint32_t before=0,low=0,after=0,largest=0,elapsed=0,peakGap=0,last=0,started=0;
 unsigned visible=0,used=0,channel[14]={};
 int strongest=-128;
 void begin(uint32_t now,uint32_t heap){
  *this=Metrics{};
  before=low=heap;started=last=now;
 }
 void sample(uint32_t now,uint32_t heap){
  if(heap<low)low=heap;
  if(now-last>peakGap)peakGap=now-last;
  elapsed=now-started;last=now;
 }
 void add(unsigned ch,int signal){
  if(ch<1||ch>14)return;
  ++channel[ch-1];++used;
  if(signal>strongest)strongest=signal;
 }
 unsigned bar(int i)const{
  unsigned top=1;
  for(auto n:channel)if(n>top)top=n;
  return (channel[i]*39+top-1)/top;
 }
 bool expired(uint32_t now)const{return now-started>=12000u;}
};
}
