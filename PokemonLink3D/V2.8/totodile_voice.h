#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>
namespace toto {
struct VoiceEnvelope {
 float angle=0.f;
 void reset(){angle=0.f;}
 float step(float rms,float seconds){
  if(!isfinite(rms)||!isfinite(seconds)||seconds<=0.f)return angle;
  const float x=fmaxf(0.f,fminf(1.f,(rms-.012f)/(.18f-.012f)));
  const float target=33.f*powf(x,.65f),tau=target>angle?.035f:.085f;
  angle+=(target-angle)*(1.f-expf(-seconds/tau));return angle;
 }
 float pcm16(const int16_t* samples,size_t count,uint32_t sampleRate,uint8_t channels=1){
  if(!samples||!count||!sampleRate||!channels||count%channels)return angle;
  double sum=0;for(size_t i=0;i<count;i++){float x=samples[i]/32768.f;sum+=x*x;}
  return step(sqrtf(float(sum/count)),float(count/channels)/sampleRate);
 }
};
}
