#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <esp_system.h>
#include "dual_wire.h"
using namespace plsim;
using namespace pldual;
// Simulation only: FT6206 capacitive surrogate, not physical XPT2046 driver.
static SPIClass lcdSPI(HSPI);
static Adafruit_ILI9341 tft(&lcdSPI,2,15,-1);
static HardwareSerial radio(2);
static DisplayLink panelLink;
static Line incoming,debugLine;
static bool detail=false,forcePoll=true,bodyDirty=true,statusDirty=true,buttonsDirty=true,touchOK=false;
static TouchLatch touchLatch;
static uint32_t polls=0;
static uint32_t lastPoll=0,accepted=0,rejected=0,lastDraw=0;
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

static void button(int x,const char*s){tft.fillRoundRect(x,210,150,28,5,0x3470);text(x+12,220,FG,1,s);}
static void renderBody(){
 tft.fillRect(0,48,320,130,BG);
 const auto&s=panelLink.snap;
 if(s.has){
  const Pokemon&p=s.pokemon;char b[72];
  if(!detail){icon(p);text(110,53,FG,2,speciesName(p.species));snprintf(b,sizeof b,"ID %u  %s",p.species,p.shiny?"SHINY":"NORMAL");text(110,75,p.shiny?YELLOW:GREEN,2,b);
   snprintf(b,sizeof b,"Nombre: %s",p.name);text(110,99,FG,1,b);snprintf(b,sizeof b,"OT: %s  XP: %lu",p.trainer,(unsigned long)p.xp);text(110,112,FG,1,b);
   if(p.party)snprintf(b,sizeof b,"Nivel %u  HP %u/%u",p.level,p.hp,p.maxhp);else snprintf(b,sizeof b,"Caja: 80 B");text(110,125,FG,1,b);
   snprintf(b,sizeof b,"PK3 %04X | CRC %08lX",p.checksum,(unsigned long)crc32(s.pk,s.len));text(10,153,GREEN,1,b);
  }else{
   text(10,55,FG,2,"DETALLES PK3");
   snprintf(b,sizeof b,"IV HP/ATK/DEF/SPE/SPA/SPD:");text(10,83,GRAY,1,b);
   snprintf(b,sizeof b,"%u %u %u %u %u %u",p.iv[0],p.iv[1],p.iv[2],p.iv[3],p.iv[4],p.iv[5]);text(10,96,FG,2,b);
   text(10,119,GRAY,1,"EV HP/ATK/DEF/SPE/SPA/SPD:");
   snprintf(b,sizeof b,"%u %u %u %u %u %u",p.ev[0],p.ev[1],p.ev[2],p.ev[3],p.ev[4],p.ev[5]);text(10,132,FG,2,b);
   snprintf(b,sizeof b,"Mov: %u %u %u %u | Nat: %u",p.moves[0],p.moves[1],p.moves[2],p.moves[3],p.nature);text(10,160,FG,1,b);
  }
 }else if(detail){text(15,60,FG,2,"DETALLES PK3");text(15,96,YELLOW,1,"Aun no hay Pokemon recibido.");text(15,115,GRAY,1,"Envia un PK3 desde el Mac.");}
 else{text(15,72,FG,2,"ESPERANDO PK3");text(15,104,GRAY,1,"El ESP32-S3 recibe desde el Mac.");}
}
static void renderStatus(){
 const auto&s=panelLink.snap;
 tft.fillRect(0,28,320,20,BG);
 text(8,34,panelLink.online?GREEN:YELLOW,1,!panelLink.online?(s.has?"UART SIN ENLACE - DATOS ANTIGUOS":"UART SIN ENLACE - SIN PK3"):s.active?"UART OK | SESION SIM ACTIVA":"UART OK | SIN SESION SIM");
 tft.fillRect(0,178,320,30,BG);
 text(8,181,panelLink.online?GREEN:YELLOW,1,panelLink.online?s.event:"OFFLINE / REINTENTO AUTOMATICO");
 char b[64];snprintf(b,sizeof b,"TX:%lu RX:%lu ERR:%lu T:%s",(unsigned long)polls,(unsigned long)accepted,(unsigned long)rejected,touchOK?"OK":"NO");
 text(8,195,GRAY,1,b);
}
static void renderButtons(){button(5,"ACTUALIZAR");button(165,detail?"FICHA":"DETALLES");}
static void renderChanges(){
 if(bodyDirty){renderBody();bodyDirty=false;}
 if(statusDirty){renderStatus();statusDirty=false;}
 if(buttonsDirty){renderButtons();buttonsDirty=false;}
}
// FT6206 register 0x02: count and first X/Y coordinates.
static bool readTouch(int &x,int &y){
 if(!touchOK)return false;
 Wire.beginTransmission(0x38);Wire.write(0x02);if(Wire.endTransmission(false)!=0)return false;
 if(Wire.requestFrom(uint8_t(0x38),uint8_t(5))!=5)return false;
 uint8_t n=Wire.read(),xh=Wire.read(),xl=Wire.read(),yh=Wire.read(),yl=Wire.read();
 if(!(n&15))return false;
 int rx=((xh&15)<<8)|xl,ry=((yh&15)<<8)|yl;
 // Landscape rotation 1; Wokwi FT6206 native portrait coordinates.
 x=ry;y=239-rx;return x>=0&&x<320&&y>=0&&y<240;
}
static void action(bool details){
 if(details){detail=!detail;bodyDirty=true;buttonsDirty=true;}
 else{forcePoll=true;statusDirty=true;}
 Serial.printf("UI %s\n",details?"DETAIL":"REFRESH");
}
static void status(){
 Serial.printf("UI STATUS online=%d has=%d species=%u shiny=%d crc=%08lX detail=%d accepted=%lu rejected=%lu touch=%d\n",panelLink.online,panelLink.snap.has,panelLink.snap.pokemon.species,panelLink.snap.pokemon.shiny,(unsigned long)(panelLink.snap.has?crc32(panelLink.snap.pk,panelLink.snap.len):0),detail,(unsigned long)accepted,(unsigned long)rejected,touchOK);
}
void setup(){
 Serial.begin(115200);radio.setRxBufferSize(1024);radio.begin(115200,SERIAL_8N1,35,22);
 panelLink.seq=esp_random();
 lcdSPI.begin(14,12,13,15);tft.begin();tft.setRotation(1);tft.setTextWrap(false);
 Wire.begin(32,33);Wire.setTimeOut(20);Wire.beginTransmission(0x38);touchOK=Wire.endTransmission()==0;
 tft.fillScreen(BG);tft.fillRect(0,0,320,28,0x1c6a);text(8,7,FG,2,"POKEMON LINK DUAL");
 renderChanges();Serial.println("L1-SIM DUAL CYD READY | FIX1");status();
}
void loop(){
 uint32_t now=millis();incoming.tick(now);debugLine.tick(now);
 while(radio.available()){
  const char*s=incoming.feed(uint8_t(radio.read()),millis());
  if(s){Snapshot prior=panelLink.snap;bool was=panelLink.online;
   if(panelLink.accept(s,millis())){
    accepted++;statusDirty=true;
    const auto& cur=panelLink.snap;
    bool changed=prior.has!=cur.has||prior.len!=cur.len||memcmp(prior.pk,cur.pk,cur.len)!=0;
    if(changed)bodyDirty=true;
    if(!was||changed||prior.active!=cur.active||strcmp(prior.event,cur.event))status();
   }else{rejected++;statusDirty=true;Serial.println("UI ERR FRAME");}
  }
 }
 // Read the clock AFTER UART acceptance; last may be newer than loop entry.
 now=millis();
 if(panelLink.tick(now)){statusDirty=true;status();}
 if(forcePoll||((uint32_t(now-lastPoll)>=700)&&panelLink.due(now))){
  char q[11];query(q,panelLink.poll(now));radio.println(q);lastPoll=now;forcePoll=false;polls++;statusDirty=true;
 }
 int x=0,y=0;bool down=readTouch(x,y);
 if(touchLatch.update(down,millis())){Serial.printf("UI TOUCH x=%d y=%d\n",x,y);if(y>=210)action(x>=160);}
 while(Serial.available()){
  if(const char*s=debugLine.feed(uint8_t(Serial.read()),millis())){
   if(!strcmp(s,"STATUS"))status();else if(!strcmp(s,"REFRESH"))action(false);else if(!strcmp(s,"DETAIL"))action(true);
  }
 }
 now=millis();
 if((bodyDirty||statusDirty||buttonsDirty)&&elapsed(now,lastDraw,100)){renderChanges();lastDraw=millis();}delay(10);
}
