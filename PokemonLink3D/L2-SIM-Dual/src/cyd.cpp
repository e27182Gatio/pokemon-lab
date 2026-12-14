#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <esp_system.h>
#include "inventory.h"
#include "assets_generated.h"
using namespace plbox;
static SPIClass lcdSPI(HSPI);
static Adafruit_ILI9341 tft(&lcdSPI,2,15,-1);
static HardwareSerial radio(2);
static Line incoming,debugLine;static TouchLatch latch;
static Catalog cache{};
static bool online=false,pending=false,body=true,bar=true,buttons=true,touchOK=false,force=true;
static uint32_t seq=0,sent=0,last=0,accepted=0,rejected=0,tx=0,lastDraw=0;
static int page=0,view=0,selected=-1; // 0 box, 1 detail, 2 history
static char wanted='Q',expected='Q';
static Pokemon mon{};static bool hasDetail=false;static uint32_t detailCRC=0,detailRev=0,histRev=0;
static char history[116]="-";
static constexpr uint16_t BG=0x10a4,FG=0xffff,GREEN=0x47e8,GRAY=0x9cf3,YELLOW=0xffe0,FRAME=0x34cc;
static void text(int x,int y,uint16_t c,int size,const char*s){tft.setCursor(x,y);tft.setTextColor(c);tft.setTextSize(size);tft.print(s);}
static int dex(uint16_t s){return s<412?pgm_read_word(&species_to_dex[s]):0;}
static const char* nameOf(uint16_t s){int d=dex(s);return d?species_names[d]:"Desconocido";}
static void sprite(int x,int y,uint16_t species,bool shiny,int scale=1){
 int d=dex(species);if(!d)return;
 const SpriteAsset& a=sprite_assets[(d-1)*2+int(shiny)];
 uint16_t row[64];tft.startWrite();
 for(int yy=0;yy<32;yy++){
  for(int xx=0;xx<32;xx++){uint8_t v=pgm_read_byte(&a.pix[yy*16+xx/2]);v=xx%2?v&15:v>>4;uint16_t c=v?pgm_read_word(&a.pal[v]):BG;for(int k=0;k<scale;k++)row[xx*scale+k]=c;}
  for(int k=0;k<scale;k++){tft.setAddrWindow(x,y+yy*scale+k,32*scale,1);tft.writePixels(row,32*scale,true);}
 }
 tft.endWrite();
}
static void button(int x,const char*s){tft.fillRoundRect(x,210,102,28,5,FRAME);text(x+8,220,FG,1,s);}
static void drawButtons(){
 tft.fillRect(0,210,320,30,BG);
 if(view==0){button(2,"ANTERIOR");button(109,"SIGUIENTE");button(216,"HISTORIAL");}
 else{button(2,"CAJA");button(109,"ACTUALIZAR");button(216,view==1?"SALIDA SIM":"HISTORIAL");}
}
static void drawBar(){
 tft.fillRect(0,28,320,20,BG);int n=0;for(auto s:cache.species)n+=s!=0;char b[64];
 snprintf(b,sizeof b,"%s | %d/30 | TX:%lu RX:%lu E:%lu",online?"UART OK":"OFFLINE",n,(unsigned long)tx,(unsigned long)accepted,(unsigned long)rejected);text(4,34,online?GREEN:YELLOW,1,b);
 tft.fillRect(0,192,320,17,BG);snprintf(b,sizeof b,"CAJA %d/2 | REV %lu | %s",page+1,(unsigned long)cache.revision,touchOK?"TOUCH OK":"SIN TOUCH");text(5,196,GRAY,1,b);
}
static unsigned field(const char*s,int n){unsigned v=0;for(int i=0;i<n;i++){int h=hex(s[i]);if(h<0)return 0;v=v*16+h;}return v;}
static void drawBody(){
 tft.fillRect(0,48,320,144,BG);
 if(view==0){
  for(int i=0;i<15;i++){int k=page*15+i,x=(i%5)*64,y=48+(i/5)*48;char b[8];
   tft.drawRoundRect(x+1,y+1,62,46,4,cache.species[k]?FRAME:0x3186);
   snprintf(b,sizeof b,"%02d",k+1);text(x+4,y+4,GRAY,1,b);
   if(cache.species[k]){sprite(x+16,y+7,cache.species[k],cache.shiny[k]);if(cache.shiny[k])text(x+51,y+4,YELLOW,1,"*");}
   else text(x+26,y+20,GRAY,1,"+");
  }
 }else if(view==1){
  if(!hasDetail){text(8,60,FG,2,"CARGANDO FICHA");text(8,88,GRAY,1,"Consultando ESP32-S3");return;}
  sprite(8,52,mon.species,mon.shiny,2);char b[80];
  snprintf(b,sizeof b,"%02d %s %s",selected+1,nameOf(mon.species),mon.shiny?"*":"");text(78,53,FG,1,b);
  snprintf(b,sizeof b,"OT:%s  %s",mon.trainer,mon.party?"Equipo":"Caja");text(78,66,GRAY,1,b);
  if(mon.party)snprintf(b,sizeof b,"Nv %u HP %u/%u",mon.level,mon.hp,mon.maxhp);else snprintf(b,sizeof b,"EXP %lu",(unsigned long)mon.xp);text(78,79,FG,1,b);
  snprintf(b,sizeof b,"Nat: %s",nature_names[mon.nature]);text(78,92,GREEN,1,b);
  for(int i=0;i<4;i++){unsigned m=mon.moves[i];snprintf(b,sizeof b,"%d. %s",i+1,m<=354?move_names[m]:"Desconocido");text(78,106+i*13,FG,1,b);}
  snprintf(b,sizeof b,"IV %u %u %u %u %u %u",mon.iv[0],mon.iv[1],mon.iv[2],mon.iv[3],mon.iv[4],mon.iv[5]);text(8,161,GRAY,1,b);
  snprintf(b,sizeof b,"EV %u %u %u %u %u %u | CRC %08lX",mon.ev[0],mon.ev[1],mon.ev[2],mon.ev[3],mon.ev[4],mon.ev[5],(unsigned long)detailCRC);text(8,175,GRAY,1,b);
 }else{
  text(8,53,FG,2,"HISTORIAL");
  if(!strcmp(history,"-")){text(8,85,GRAY,1,"Sin operaciones");return;}
  size_t n=strlen(history);for(size_t i=0;i<n/23;i++){const char*p=history+i*23;char b[70];snprintf(b,sizeof b,"%lu %s #%02u %s",(unsigned long)field(p,8),p[14]=='1'?"ENTRADA":"SALIDA SIM",field(p+8,2),nameOf(field(p+10,4)));text(8,80+i*20,FG,1,b);}
 }
}
static void status(){
 Serial.printf("UI STATUS online=%d revision=%lu page=%d view=%d slot=%d accepted=%lu rejected=%lu touch=%d\n",online,(unsigned long)cache.revision,page+1,view,selected+1,(unsigned long)accepted,(unsigned long)rejected,touchOK);
}
static void mode(int v){view=v;hasDetail=false;body=buttons=bar=true;force=true;wanted=v==1?'G':v==2?'H':'Q';}
static void choose(int i){if(i<0||i>=SLOTS||!cache.species[i])return;selected=i;mode(1);}
static void action(int x,int y){
 if(y>=210){int k=x/107;if(view==0){if(k==0){page=0;body=bar=true;}else if(k==1){page=1;body=bar=true;}else mode(2);}
 else if(k==0)mode(0);else if(k==1){force=true;wanted=view==1?'G':'H';}else if(view==1&&hasDetail){Serial.printf("EXPORT REQUEST slot=%d crc=%08lX (confirm in host)\n",selected+1,(unsigned long)detailCRC);tft.fillRect(0,192,320,17,BG);text(4,196,YELLOW,1,"Confirma salida en terminal Mac");}return;}
 if(view==0&&y>=48&&y<192)choose(page*15+((y-48)/48)*5+x/64);
}
static bool touch(int&x,int&y){
 if(!touchOK)return false;Wire.beginTransmission(0x38);Wire.write(0x02);if(Wire.endTransmission(false)!=0)return false;if(Wire.requestFrom(uint8_t(0x38),uint8_t(5))!=5)return false;
 uint8_t n=Wire.read(),xh=Wire.read(),xl=Wire.read(),yh=Wire.read(),yl=Wire.read();if(!(n&15))return false;
 x=((yh&15)<<8)|yl;y=239-(((xh&15)<<8)|xl);return x>=0&&x<320&&y>=0&&y<240;
}
static bool receive(char*s){
 if(!pending)return false;
 if(expected=='Q'){
  Catalog a;if(!parseCatalog(s,seq,a))return false;
  bool changed=memcmp(a.species,cache.species,sizeof a.species)||memcmp(a.shiny,cache.shiny,sizeof a.shiny);
  if(changed&&view==0)body=true;
  if(a.revision!=cache.revision&&view!=0){wanted=view==1?'G':'H';force=true;}
  cache=a;return true;
 }
 if(!verify(s))return false;
 uint32_t got,rev;if(strlen(s)<20||!hex32(s+2,got)||got!=seq)return false;
 if(expected=='G'){
  if(s[0]!='R'||s[10]!=' '||s[13]!=' '||s[22]!=' '||!hex32(s+14,rev))return false;
  int i=(s[11]-'0')*10+s[12]-'0'-1;if(i!=selected||i<0||i>=SLOTS||view!=1)return false;
  const char*p=s+23;size_t n=strlen(p);if(n==1&&*p=='-'){mode(0);return true;}
  uint8_t raw[100];Pokemon a;if((n!=160&&n!=200)||!unhex(p,n/2,raw)||decode(raw,n/2,a))return false;
  uint32_t c=crc32(raw,n/2);if(!hasDetail||detailCRC!=c||detailRev!=rev)body=true;mon=a;hasDetail=true;detailCRC=c;detailRev=rev;return true;
 }
 if(expected=='H'&&s[0]=='H'&&view==2&&s[10]==' '&&s[19]==' '&&hex32(s+11,rev)){
  const char*p=s+20;size_t n=strlen(p);if(n>=sizeof history||((n!=1||*p!='-')&&(n%23!=0||n>115)))return false;
  if(n!=1)for(size_t i=0;i<n;i++)if(hex(p[i])<0)return false;
  if(strcmp(history,p)||histRev!=rev){strcpy(history,p);histRev=rev;body=true;}return true;
 }
 return false;
}
void setup(){
 Serial.begin(115200);radio.setRxBufferSize(1024);radio.begin(115200,SERIAL_8N1,35,22);seq=esp_random();
 lcdSPI.begin(14,12,13,15);tft.begin();tft.setRotation(1);tft.setTextWrap(false);Wire.begin(32,33);Wire.setTimeOut(20);Wire.beginTransmission(0x38);touchOK=Wire.endTransmission()==0;
 tft.fillScreen(BG);tft.fillRect(0,0,320,28,0x1c6a);text(8,7,FG,2,"POKEMON LINK L2-SIM");Serial.println("L2-SIM CYD READY");
}
void loop(){
 uint32_t now=millis();incoming.tick(now);debugLine.tick(now);
 while(radio.available())if(const char*s=incoming.feed(radio.read(),millis())){
  char line[LINE_CAP];strcpy(line,s);if(receive(line)){accepted++;pending=false;online=true;last=millis();bar=true;}else{rejected++;bar=true;}
 }
 now=millis();if(online&&elapsed(now,last,3000)){online=false;bar=true;}
 if((force||elapsed(now,sent,700))&&(!pending||elapsed(now,sent,700))){
  expected=wanted;wanted='Q';char q[24];if(expected=='G')snprintf(q,sizeof q,"G %08lX %02d",(unsigned long)++seq,selected+1);else snprintf(q,sizeof q,"%c %08lX",expected,(unsigned long)++seq);
  radio.println(q);pending=true;force=false;sent=millis();tx++;bar=true;
 }
 int x=0,y=0;if(latch.update(touch(x,y),millis()))action(x,y);
 while(Serial.available())if(const char*s=debugLine.feed(Serial.read(),millis())){
  if(!strcmp(s,"STATUS"))status();else if(!strcmp(s,"BOX"))mode(0);else if(!strcmp(s,"HISTORY"))mode(2);else if(!strncmp(s,"SELECT ",7))choose(atoi(s+7)-1);
 }
 now=millis();if(elapsed(now,lastDraw,100)){
  if(body){drawBody();body=false;}if(bar){drawBar();bar=false;}if(buttons){drawButtons();buttons=false;}lastDraw=millis();
 }
 delay(10);
}
