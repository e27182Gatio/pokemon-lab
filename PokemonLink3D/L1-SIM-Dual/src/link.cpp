#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include "dual_wire.h"
using namespace plsim;
using namespace pldual;
static Preferences prefs;
static bool nvs=false;
class FlashStore:public Store{
 public:bool save(const uint8_t*p,size_t n)override{
  if(!nvs)return false;
  // One NVS blob, includes size (blob length) and whole-record CRC. Only ACK after readback.
  uint8_t buf[104];uint32_t c=crc32(p,n);for(int i=0;i<4;i++)buf[i]=uint8_t(c>>(i*8));memcpy(buf+4,p,n);
  if(prefs.putBytes("pk3",buf,n+4)!=n+4)return false;
  uint8_t back[104];return prefs.getBytes("pk3",back,n+4)==n+4&&!memcmp(buf,back,n+4);
 }
} store;
static Session session(store);

static HardwareSerial panel(1);
static Line incoming;
static bool enabled=true,corruptNext=false;
static uint32_t replies=0;
static void reply(const char*r){
 if(!r)return;Serial.println(r);
 if(!strncmp(r,"OK STATUS",9)&&session.has)Serial.printf("INFO species=%u shiny=%d bytes=%u crc=%08lX\n",session.pokemon.species,session.pokemon.shiny,(unsigned)session.savedLen,(unsigned long)crc32(session.saved,session.savedLen));
}
// Diagnostic controls are on host UART only, not on panel UART.
static bool diagnostic(const char*s){
 if(!strcmp(s,"REBOOT")){
  if(session.active){Serial.println("ERR SESSION_ACTIVE");return true;}
  Serial.println("OK REBOOT");Serial.flush();
  if(nvs)prefs.end();
  delay(50);ESP.restart();return true;
 }
 if(!strcmp(s,"DUAL OFF")){enabled=false;Serial.println("OK DUAL OFF");return true;}
 if(!strcmp(s,"DUAL ON")){enabled=true;Serial.println("OK DUAL ON");return true;}
 if(!strcmp(s,"DUAL BAD")){corruptNext=true;Serial.println("OK DUAL BAD");return true;}
 if(!strcmp(s,"DUAL STATUS")){Serial.printf("OK DUAL STATUS enabled=%d replies=%lu\n",enabled,(unsigned long)replies);return true;}
 return false;
}
void setup(){
 Serial.begin(115200);panel.setRxBufferSize(1024);panel.begin(115200,SERIAL_8N1,18,17);
 nvs=prefs.begin("plsim",false);
 if(nvs&&prefs.isKey("pk3")){size_t len=prefs.getBytesLength("pk3");uint8_t buf[104];if((len==84||len==104)&&prefs.getBytes("pk3",buf,len)==len&&u32(buf)==crc32(buf+4,len-4))session.restore(buf+4,len-4);}
 Serial.printf("L1-SIM DUAL LINK READY | NVS=%s | restored=%d | Flash=%lu | PSRAM=%lu | FIX2 | reset_reason=%d\n",nvs?"OK":"FAIL",session.has,(unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getPsramSize(),int(esp_reset_reason()));
}
void loop(){
 uint32_t now=millis();reply(session.tick(now));incoming.tick(now);
 while(Serial.available()){
  int c=Serial.read();if(c<0)break;
  if(c=='\n'&&session.used&&!session.discard){session.line[session.used]=0;if(diagnostic(session.line)){session.used=0;continue;}}
  reply(session.feed(uint8_t(c),millis()));
 }
 while(panel.available()){
  const char*s=incoming.feed(uint8_t(panel.read()),millis());uint32_t seq;
  if(s&&enabled&&request(s,seq)){
   char response[LINE_CAP];if(encode(session,seq,response,sizeof response)){
    if(corruptNext){size_t n=strlen(response);response[n-1]=response[n-1]=='0'?'1':'0';corruptNext=false;}
    panel.println(response);replies++;
   }
  }
 }
 delay(1);
}
