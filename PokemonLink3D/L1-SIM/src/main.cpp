#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Preferences.h>
#include "protocol.h"
using namespace plsim;
static Adafruit_ILI9341 tft(10,9);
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
static constexpr uint16_t BG=0x10a4,FG=0xffff,GREEN=0x47e8,BLUE=0x5dff,GRAY=0x9cf3,YELLOW=0xffe0;
static void text(int x,int y,uint16_t c,int size,const char*s){tft.setCursor(x,y);tft.setTextColor(c);tft.setTextSize(size);tft.print(s);}
static void icon(const Pokemon &p){
 // Original schematic pixel-style icons (not game sprites); generic for other species.
 uint16_t c=p.shiny?GREEN:BLUE;
 if(p.species==158){tft.fillRoundRect(12,72,72,43,9,c);tft.fillRoundRect(42,53,55,38,7,c);tft.fillTriangle(15,89,4,108,26,112,c);tft.fillTriangle(25,72,34,58,43,72,p.shiny?BLUE:ILI9341_RED);tft.fillCircle(70,64,7,FG);tft.fillCircle(72,64,3,BG);tft.fillRect(75,82,20,4,FG);tft.fillRect(34,113,13,15,c);tft.fillRect(62,113,13,15,c);}
 else if(p.species==25){c=p.shiny?0xfd20:YELLOW;tft.fillCircle(54,91,32,c);tft.fillTriangle(25,73,20,48,46,67,c);tft.fillTriangle(63,65,88,47,85,76,c);tft.fillCircle(43,85,4,BG);tft.fillCircle(66,85,4,BG);tft.fillCircle(33,97,6,ILI9341_RED);tft.fillCircle(76,97,6,ILI9341_RED);}
 else if(p.species==6){c=p.shiny?0x4208:0xfd20;tft.fillTriangle(14,60,45,84,8,110,BLUE);tft.fillTriangle(94,60,63,84,99,110,BLUE);tft.fillRoundRect(35,76,40,52,10,c);tft.fillRoundRect(44,55,43,35,7,c);tft.fillCircle(72,65,4,FG);tft.fillTriangle(36,111,13,115,20,131,c);tft.fillCircle(13,114,7,ILI9341_RED);}
 else {tft.fillCircle(54,89,33,FG);tft.fillCircle(54,89,30,ILI9341_RED);tft.fillRect(24,89,60,27,FG);tft.fillRect(24,85,60,7,BG);tft.fillCircle(54,89,9,BG);tft.fillCircle(54,89,5,FG);}
}
static void render(){
 tft.fillScreen(BG);tft.fillRect(0,0,320,28,0x1c6a);text(8,7,FG,2,"POKEMON LINK L1-SIM");
 text(8,34,session.active?GREEN:GRAY,1,session.active?"ENLACE SERIAL SIMULADO":"SIN SESION - MODO SIMULADO");
 if(session.has){
  const Pokemon&p=session.pokemon;icon(p);char b[72];
  text(110,53,FG,2,speciesName(p.species));
  snprintf(b,sizeof b,"ID %u  %s",unsigned(p.species),p.shiny?"SHINY":"NORMAL");text(110,75,p.shiny?YELLOW:GREEN,2,b);
  snprintf(b,sizeof b,"Nombre: %s",p.name);text(110,99,FG,1,b);
  snprintf(b,sizeof b,"OT: %s  XP: %lu",p.trainer,(unsigned long)p.xp);text(110,112,FG,1,b);
  if(p.party)snprintf(b,sizeof b,"Nivel %u  HP %u/%u",p.level,p.hp,p.maxhp);else snprintf(b,sizeof b,"Caja: 80 B (sin nivel directo)");
  text(110,125,FG,1,b);
  snprintf(b,sizeof b,"IV: %u %u %u %u %u %u",p.iv[0],p.iv[1],p.iv[2],p.iv[3],p.iv[4],p.iv[5]);text(10,150,FG,1,b);
  snprintf(b,sizeof b,"EV: %u %u %u %u %u %u",p.ev[0],p.ev[1],p.ev[2],p.ev[3],p.ev[4],p.ev[5]);text(10,165,FG,1,b);
  snprintf(b,sizeof b,"Mov: %u %u %u %u   Nat: %u",p.moves[0],p.moves[1],p.moves[2],p.moves[3],p.nature);text(10,180,FG,1,b);
  snprintf(b,sizeof b,"PK3 CHECKSUM %04X | NVS",p.checksum);text(10,195,GREEN,1,b);
 }else{text(15,72,FG,2,"ESPERANDO PK3");text(15,104,GRAY,1,"Envia un registro desde el Mac.");text(15,120,GRAY,1,"HELLO / PUT / END");}
 tft.fillRect(0,214,320,26,0x2104);text(8,221,YELLOW,1,session.event);
}
static void reply(const char*r){if(!r)return;Serial.println(r);if(!strncmp(r,"OK STATUS",9)){if(session.has)Serial.printf("INFO species=%u shiny=%d bytes=%u crc=%08lX\n",session.pokemon.species,session.pokemon.shiny,(unsigned)session.savedLen,(unsigned long)crc32(session.saved,session.savedLen));}else if(strcmp(r,"OK PONG"))render();}
void setup(){
 Serial.begin(115200);SPI.begin(12,-1,11,10);tft.begin();tft.setRotation(1);
 nvs=prefs.begin("plsim",false);
 if(nvs){size_t len=prefs.getBytesLength("pk3");uint8_t buf[104];if((len==84||len==104)&&prefs.getBytes("pk3",buf,len)==len&&u32(buf)==crc32(buf+4,len-4))session.restore(buf+4,len-4);}
 render();Serial.printf("L1-SIM READY | NVS=%s | restored=%d | Flash=%lu | PSRAM=%lu\n",nvs?"OK":"FAIL",session.has,(unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getPsramSize());
}
void loop(){
 reply(session.tick(millis()));while(Serial.available()){int c=Serial.read();if(c>=0)reply(session.feed(uint8_t(c),millis()));}delay(1);
}
