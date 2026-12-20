#include <Arduino.h>
#include <esp_netif.h>
#include <esp_wifi_default.h>
#include <lwip/sockets.h>
#include <mbedtls/md.h>
#include <Preferences.h>
#include <esp_system.h>
#include "transfer.h"
#include "directory.h"
using namespace plbox;
static Preferences prefs;static bool ready=false;
#include <SPI.h>
#include <SdFat.h>
static SdFs disk;
static int bank=0,side=-1;
static bool mounted=false;
static State internal, candidate, scratch;
static char notice[48]="";
static void pathFor(char* path,int n,int which){
 snprintf(path,32,"/PL12/B%02d%c.BIN",n,'A'+which);
}
static int readImage(int n,int which,State &st){
 char path[32];pathFor(path,n,which);
 if(!disk.exists(path))return 0;
 FsFile f=disk.open(path,O_RDONLY);uint32_t hash;
 if(!f||f.size()!=sizeof(State)+4||f.read((uint8_t*)&hash,4)!=4||
 f.read((uint8_t*)&st,sizeof st)!=sizeof st||hash!=crc32((uint8_t*)&st,sizeof st)||!valid(st))return -1;
 return 1;
}
static bool sdCommit(const State &st,int bank,int& side){
 if(!mounted||!valid(st))return false;
 if(!disk.exists("/PL12")&&!disk.mkdir("/PL12"))return false;
 if(side>=0&&(readImage(bank,side,scratch)!=1||scratch.revision+1!=st.revision))return false;
 int dst=side==0?1:0;
 char path[32];pathFor(path,bank,dst);
 if(side<0&&(disk.exists(path)||readImage(bank,1,scratch)!=0))return false;
 FsFile f=disk.open(path,O_WRONLY|O_CREAT|O_TRUNC);uint32_t hash=crc32((const uint8_t*)&st,sizeof st);
 if(!f||f.write((uint8_t*)&hash,4)!=4||f.write((const uint8_t*)&st,sizeof st)!=sizeof st)return false;
 if(!f.sync()||!f.close())return false;
 if(readImage(bank,dst,scratch)!=1||memcmp(&scratch,&st,sizeof st))return false;
 side=dst;return true;
}
class Flash:public Backend{
 int &bank,&side;
 public: Flash(int& b,int& s):bank(b),side(s){}
 public:bool commit(const State&s)override{
  if(!ready)return false;
  if(bank)return sdCommit(s,bank,side);
  // One CRC-protected snapshot: inventory and event ring are committed together.
  static uint8_t bytes[sizeof(State)+4],back[sizeof(State)+4];
  uint32_t c=crc32((const uint8_t*)&s,sizeof s);memcpy(bytes,&c,4);memcpy(bytes+4,&s,sizeof s);
  return prefs.putBytes("box",bytes,sizeof bytes)==sizeof bytes&&prefs.getBytes("box",back,sizeof back)==sizeof back&&!memcmp(bytes,back,sizeof bytes);
 }
} flash(bank,side);
static Box box(flash);

static int moving=-1,target=0,targetSide=-1;
static bool moveMode=false,confirming=false;
static Flash otherFlash(target,targetSide);
static Box other(otherFlash);
static bool loadOther(){
 if(!ready||target==bank||target<0||target>8)return false;
 targetSide=-1;
 if(!target){other.state=internal;return valid(internal);}
 if(!mounted)return false;
 int a=readImage(target,0,candidate),b=readImage(target,1,scratch);
 if(a<0||b<0)return false;
 if(a||b)targetSide=(a&&(!b||candidate.revision>=scratch.revision))?0:1;
 other.state=targetSide<0?State{}:(targetSide?scratch:candidate);
 return true;
}
static int firstFree(){
 for(int i=0;i<SLOTS;i++)if(!other.state.slots[i].len)return i;
 return -1;
}
static int planned=-1;
static void executeTransfer(int from){
 if(bank && (side<0||readImage(bank,side,scratch)!=1||memcmp(&scratch,&box.state,sizeof(State)))){
  strcpy(notice,"Origen cambio. Vuelve a abrir la caja");return;
 }
 if(!loadOther() || firstFree()!=planned){strcpy(notice,"Destino cambio o no disponible");return;}
 auto result=transfer(box,other,from,moveMode);
 if(!target)internal=other.state;
 if(result==Result::Done)
  snprintf(notice,sizeof notice,"%s a %s%d / %02d - verificado",moveMode?"Movido":"Copiado",target?"SD":"IN",target,other.slot+1);
 else strcpy(notice,message(result));
 Serial.printf("TRANSFER %s\n",notice);
}

static bool switchBox(int n){
 if(!ready||n<0||n>8||(!mounted&&n))return false;
 if(!bank)internal=box.state;
 int pick=-1;
 if(n){
  int a=readImage(n,0,candidate),b=readImage(n,1,scratch);
  if(a==1||b==1)pick=(a==1&&(b!=1||candidate.revision>=scratch.revision))?0:1;
  else if(a<0||b<0)return false;
  if(pick==1)candidate=scratch;
  if(pick<0)candidate=State{};
  box.state=candidate;
 }else box.state=internal;
 bank=n;side=pick;box.slot=-1;moving=-1;notice[0]=0;return true;
}
static void relocate(int dest){
 if(moving<0||moving>=30||dest<0||dest>=30||!box.state.slots[moving].len)return;
 if(box.state.slots[dest].len){strcpy(notice,"Ocupada: elige otra casilla libre");return;}
 candidate=box.state;
 candidate.slots[dest]=candidate.slots[moving];
 candidate.slots[moving]=Record{};
 candidate.revision++;
 if(!flash.commit(candidate)){strcpy(notice,"Error al guardar. Revisa memoria.");return;}
 box.state=candidate;moving=-1;strcpy(notice,"Guardado y verificado");
}
static Line hostLine;
static bool active=false;static uint32_t last=0;
static void response(Stream&out,const char*s){out.println(s);}
static void record(Stream&out,int i){
 if(i<0||i>=SLOTS||!box.state.slots[i].len){out.println("ERR EMPTY");return;}
 auto&r=box.state.slots[i];char data[201];tohex(r.pk,r.len,data);
 out.printf("PK3 %d %08lX %s\n",i+1,(unsigned long)crc32(r.pk,r.len),data);
}
static bool slotArg(const char*s,int&i){char*end;long v=strtol(s,&end,10);if(end==s||*end||v<1||v>SLOTS)return false;i=int(v)-1;return true;}
static void command(const char*s){
 if(!strcmp(s,"HELLO")){active=true;last=millis();Serial.println("OK HELLO L2-SIM");return;}
 if(!strcmp(s,"END")){active=false;Serial.println("OK END");return;}
 if(!strcmp(s,"STATUS")){Serial.printf("OK STATUS count=%d revision=%lu bank=%d\n",occupied(box.state),(unsigned long)box.state.revision,bank);return;}
 if(!strcmp(s,"LIST")){for(int i=0;i<SLOTS;i++)if(box.state.slots[i].len)record(Serial,i);Serial.println("OK LIST");return;}
 if(!strcmp(s,"HISTORY")){for(int k=0;k<box.state.count;k++){auto&e=box.state.events[(box.state.head+HISTORY-1-k)%HISTORY];Serial.printf("EVENT %lu %s slot=%u species=%u crc=%08lX\n",(unsigned long)e.serial,e.kind==1?"IN":"OUT",e.slot+1,e.species,(unsigned long)e.crc);}Serial.println("OK HISTORY");return;}
 if(!strcmp(s,"REBOOT")){if(active){Serial.println("ERR SESSION_ACTIVE");return;}Serial.println("OK REBOOT");Serial.flush();prefs.end();delay(50);ESP.restart();return;}
 int i;if(!strncmp(s,"GET ",4)&&slotArg(s+4,i)){record(Serial,i);return;}
 if(!active){Serial.println("ERR NO_SESSION");return;}last=millis();
 if(strncmp(s,"PUT ",4)||strlen(s)<13||s[12]!=' '){Serial.println("ERR COMMAND");return;}
 uint32_t c;if(!hex32(s+4,c)){Serial.println("ERR FRAME");return;}
 size_t n=strlen(s+13);uint8_t p[100];if((n!=160&&n!=200)||!unhex(s+13,n/2,p)){Serial.println("ERR SIZE");return;}
 if(crc32(p,n/2)!=c){Serial.println("ERR TRANSPORT_CRC");return;}
 Pokemon mon;const char*err=decode(p,n/2,mon);if(err){Serial.printf("ERR %s\n",err);return;}
 const char*r=box.put(p,n/2);Serial.println(r);if(!strncmp(r,"OK ",3))Serial.printf("INFO slot=%d count=%d species=%u shiny=%d crc=%08lX\n",box.slot+1,occupied(box.state),mon.species,mon.shiny,(unsigned long)c);
}

#include <SPI.h>
#include <Adafruit_ST7789.h>
SPIClass screenBus(HSPI);
Adafruit_ST7789 lcd(&screenBus,15,2,-1);
int selected=0;
#include <Wire.h>

#include "assets_generated.h"
class CrystalCanvas:public GFXcanvas16{
 public:CrystalCanvas():GFXcanvas16(320,48){}
 void fillRoundRect(int16_t x,int16_t y,int16_t w,int16_t h,int16_t,uint16_t color){
  fillRect(x,y,w,h,color);drawRect(x,y,w,h,0x3210);
 }
 void drawRoundRect(int16_t x,int16_t y,int16_t w,int16_t h,int16_t,uint16_t c){drawRect(x,y,w,h,c);drawRect(x+1,y+1,w-2,h-2,c);}
};
static CrystalCanvas canvas;
static uint16_t BG=0xF7DF,FG=0x1086,MINT=0x0292,GOLD=0x920B,MUTED=0x426C,PANEL=0xCF5F;
static int phase=0,rx0=0,ry0=0;
static int view=0,orient=-1,inv=0,bgr=0;
static bool touch=false;
static char card[51]="Sin tarjeta";
static void txt(int x,int y,uint16_t c,int size,const char* s){
 canvas.setCursor(x,y);canvas.setTextSize(size);canvas.setTextColor(c);canvas.print(s);
}
static uint32_t bands[240]={};
static uint8_t heights[240]={};
static void invalidate(){memset(heights,0,sizeof heights);}
static void sendBand(int y,int h){
 // Only transfer changed strips over SPI. Invalidate after direct LCD writes.
 uint32_t hash=2166136261u;
 for(int i=0;i<320*h;i++)hash=(hash^canvas.getBuffer()[i])*16777619u;
 if(heights[y]==h && bands[y]==hash){canvas.fillScreen(BG);return;}
 heights[y]=h;bands[y]=hash;
 lcd.drawRGBBitmap(0,y,canvas.getBuffer(),320,h);
 canvas.fillScreen(BG);
}
static int dex(uint16_t s){return s<412?pgm_read_word(&species_to_dex[s]):0;}
static const char* nameOf(uint16_t s){int d=dex(s);return d?species_names[d]:"Desconocido";}

static void drawDex(int x,int y,int d,bool shiny,int scale=1){
 if(!d)return;
 static_assert(sizeof(SpriteAsset)==544,"SD atlas format");
 SpriteAsset a;uint32_t checksum=0;
 FsFile f;
 if(mounted)f=disk.open("/PL17/ATLAS.BIN",O_RDONLY);
 if(!f||f.size()!=423056||!f.seekSet(((d-1)*2+int(shiny))*548)||
    f.read(&a,sizeof a)!=sizeof a||f.read(&checksum,4)!=4||crc32((const uint8_t*)&a,sizeof a)!=checksum){
   char label[12];snprintf(label,sizeof label,"#%03d",d);
   txt(x+3,y+11,shiny?GOLD:MINT,1,label);return;
 }
 for(int j=0;j<32;j++)for(int i=0;i<32;i++){
  int v=a.pix[j*16+i/2];v=i%2?v&15:v>>4;
  if(v)canvas.fillRect(x+scale*i,y+scale*j,scale,scale,a.pal[v]);
 }
}
static void icon(int x,int y,Pokemon&m,int scale,uint16_t){drawDex(x,y,dex(m.species),m.shiny,scale);}
static void colors(){
 lcd.invertDisplay(inv);
 uint8_t m=0xA0|(bgr?8:0);
 lcd.sendCommand(0x36,&m,1);
}
#include "browse.h"
#include "switch15.h"
#include "radio16.h"
#include "files17.h"
#include "usb18.h"
#include "library19.h"
#include "crystal20.h"
#include "bridge21.h"
#include "wireless23.h"
static void drawBox(){
 if(!canvas.getBuffer())return;
 static int lastView=-1,lastCard=-1;
 if(view!=lastView){invalidate();lastView=view;}
 char b[80];auto& st=box.state;int page=selected/15;
 canvas.fillScreen(BG);canvas.setTextWrap(false);
 if(!ready){txt(8,6,GOLD,2,"ERROR NVS");sendBand(0,32);return;}
 if(view==10&&files17::library)lib19::za(0);
 if(!mounted&&view!=3){
  txt(32,12,FG,2,"INSERTA LA MICROSD");sendBand(0,40);
  for(int y=40;y<240;y+=40){if(y==80)txt(14,12,MINT,1,"Apaga, inserta la tarjeta y reinicia.");sendBand(y,40);}return;
 }
 if(view==1||view==14){
  if(lastCard!=view)crystal::begin(view==14);
 }
 lastCard=view;
 if(view==20){wifi23::draw();return;}
 if(view==18||view==19){bridge21::draw();return;}
 if(view==12||view==1||view>=14){crystal::draw();return;}
 if(view==0||view==13){lib19::grid(view==13);return;}
 if(view==10||view==11){files17::draw();return;}
 if(view==9){radio16::draw();return;}
 if(view==8){draw15();return;}
 if(view>=5){draw14();return;}
 if(view==3){
  lcd.fillScreen(BG);
  lcd.setTextSize(1);lcd.setTextColor(FG);lcd.setCursor(60,115);lcd.print("Toca el centro de la cruz amarilla");
  int x=phase?297:22;lcd.drawFastHLine(x-15,22,31,GOLD);lcd.drawFastVLine(x,7,31,GOLD);return;
 }
 snprintf(b,sizeof b,"V2.3.0 %s%d %02d/30",bank?"SD":"IN",bank,occupied(st));txt(6,8,MINT,2,b);
 txt(237,10,MUTED,1,touch?(orient<0?"SIN CALIBRAR":"TACTIL OK"):"SOLO BOOT");
 sendBand(0,32);
 auto&r=st.slots[selected];Pokemon m{};
 bool ok=r.len&&!decode(r.pk,r.len,m);
 if(view==4){
  txt(10,6,FG,2,ok?nameOf(m.species):"Sin datos");
  snprintf(b,sizeof b,"Origen %s%d / %02d   %s",bank?"SD":"IN",bank,selected+1,ok&&m.shiny?"SHINY":"");
  txt(10,30,GOLD,1,b);sendBand(32,44);
  for(int row=0;row<3;row++){
   for(int col=0;col<3;col++){
    int k=row*3+col,x=col*106;
    bool disabled=k==bank||(k&&!mounted);
    canvas.fillRoundRect(x+3,2,101,34,5,k==target?MINT:PANEL);
    snprintf(b,sizeof b,"%s%d",k?"SD":"IN",k);
    txt(x+32,12,disabled?MUTED:k==target?BG:FG,2,b);
   }
   sendBand(76+38*row,38);
  }
  if(confirming)snprintf(b,sizeof b,"Confirmar %s a %s%d / %02d",moveMode?"traslado":"copia",target?"SD":"IN",target,planned+1);
  else snprintf(b,sizeof b,"%s",*notice?notice:"Elige caja. Se usara la primera casilla libre.");
  txt(6,1,GOLD,1,b);sendBand(190,10);
  const char* actions[]={"VOLVER",moveMode?"MOVER":"COPIAR",confirming?"CONFIRMAR":"REVISAR"};
  for(int j=0;j<3;j++){canvas.fillRoundRect(2+j*106,2,102,36,5,PANEL);txt(24+j*106,16,j==2?GOLD:MINT,1,actions[j]);}
  sendBand(200,40);return;
 }
 {
  txt(10,5,FG,2,"Diagnostico");txt(10,30,MINT,1,card);sendBand(32,44);
  for(int i=0;i<3;i++){canvas.fillRect(8+i*104,1,96,20,i==0?0xf800:i==1?0x07e0:0x001f);txt(12+i*104,27,FG,1,i==0?"ROJO":i==1?"VERDE":"AZUL");}sendBand(76,44);
  txt(8,4,FG,1,"Toca para ajustar:");txt(8,22,MINT,1,"INVERTIR        RGB/BGR       CALIBRAR");sendBand(120,40);
  canvas.fillRoundRect(7,1,306,36,5,PANEL);txt(56,14,MINT,1,"RADIO WI-FI   /   MEDIR RENDIMIENTO");sendBand(160,40);
 }
 const char*labels[3][3]={{page?"01 - 15":"16 - 30",moving>=0?"CANCELAR":"CAJAS","AJUSTES"},{"CAJA","SIGUIENTE","MOVER"},{"CAJA","PROBAR SD","COLOR"}};
 for(int j=0;j<3;j++){canvas.fillRoundRect(2+j*106,2,102,36,5,PANEL);txt(21+j*106,16,MINT,1,labels[view][j]);}sendBand(200,40);
}

static unsigned attempts=0;
static void probeSD(bool show=false){
 if(bank)return;
 ++attempts;
 mounted=false;
 for(unsigned mhz: {4u,2u,1u}){
  snprintf(card,sizeof card,"Prueba %u: leyendo SD a %u MHz...",attempts,mhz);
  if(show){drawBox();delay(300);}
  Serial.printf("SD TRY=%u SPI=%uMHz CS=5 SCK=18 MISO=19 MOSI=23\n",attempts,mhz);
  SPI.begin(18,19,23,5);
  if(!disk.cardBegin(SdSpiConfig(5,SHARED_SPI,SD_SCK_MHZ(mhz),&SPI))){
   snprintf(card,sizeof card,"#%u SPI fallo %uMHz cod=%02X dato=%02X",attempts,mhz,disk.sdErrorCode(),disk.sdErrorData());
  }else{
   unsigned mib=disk.card()->sectorCount()/2048;
   Serial.printf("SD CARD=%uMiB\n",mib);
   if(!disk.volumeBegin()){
    snprintf(card,sizeof card,"#%u SD %uMiB: fallo volumen %uMHz",attempts,mib,mhz);
   }else{
    FsFile root=disk.open("/",O_RDONLY);
    if(root && root.isDirectory()){
     root.close();
     unsigned type=disk.fatType();
     snprintf(card,sizeof card,"#%u OK %s %uMiB %uMHz",attempts,type==64?"exFAT":type==32?"FAT32":"FAT16",mib,mhz);
     mounted=true;
    }else snprintf(card,sizeof card,"#%u SD fallo al abrir raiz %uMHz",attempts,mhz);
   }
  }
  Serial.printf("SD %s\n",card);
  if(mounted)return;
 }
}
static void settings(int k){
 if(k==2){if(touch){phase=0;view=3;}return;}
 if(k==0)inv=!inv;else bgr=!bgr;
 colors();prefs.putUChar("color",inv+2*bgr);
}
static void nextSlot(){
 for(int d=1;d<=30;d++){int k=(selected+d)%30;if(box.state.slots[k].len){selected=k;break;}}
}
static void tap(int x,int y,int dx=0,int dy=0,unsigned duration=0){
 if(!ready)return;
 if(view==3){
  if(!phase){rx0=x;ry0=y;phase=1;}
  else if(max(abs(x-rx0),abs(y-ry0))>160){
   bool swap=abs(y-ry0)>abs(x-rx0);
   orient=int(swap)|((swap?ry0:rx0)>150?2:0)|((swap?rx0:ry0)>110?4:0);
   prefs.putUChar("orient",orient);phase=0;view=0;
  }
 }else{
  if(orient<0){view=3;phase=0;drawBox();return;}
  if(orient&1){int t=x;x=y;y=t;}
  if(orient&2)x=319-x;
  if(orient&4)y=239-y;
  if(x<0||x>=320||y<0||y>=240)return;
  int k=min(2,x/106);
  if(!mounted)return;
  if(view==20){if(k==0&&y>=200)wifi23::stop();}
  else if((view==17&&crystal::mon.za&&k==1&&y>=200)||(view==12&&x<140&&y>=200))wifi23::start();
  else if(view==18||view==19){bridge21::tap(x,y,dx,dy,duration);wifi23::resume();}
  else if(view==0||view==1||view>=12)crystal::gesture(x,y,dx,dy,duration);
  else if(abs(dx)>32||abs(dy)>32)return;
  else if(view==10&&y<40&&x>=160)lib19::za(0);
  else if(view==10&&y>=200&&!k)view=12;
  else if(view==10||view==11){files17::tap(x,y);if(view==0&&files17::item.type==files17::Pa9)lib19::za(0);}
  else if(view==9){radio16::tapRadio(k,y);if(view==0)view=12;}
  else if(view==2&&y>=160&&y<200){
   if(!linked15){view=9;moving=-1;notice[0]=0;}
  }
  else if(view==8)tap15(x,y);
  else if(view>=5)tap14(x,y);
  else if(view==4){
   if(y>=200){
    if(k==0){view=1;notice[0]=0;}
    else if(k==1){moveMode=!moveMode;confirming=false;notice[0]=0;}
    else if(!confirming){
     if(!loadOther())strcpy(notice,"Caja no disponible. Revisa SD");
     else if((planned=firstFree())<0)strcpy(notice,"Caja llena. Elige otra");
     else confirming=true;
    }else{executeTransfer(selected);view=0;confirming=false;}
   }else if(y>=76&&y<190){
    int t=(y-76)/38*3+k;
    confirming=false;notice[0]=0;
    if(t!=bank&&(!t||mounted))target=t;
    else {target=-1;strcpy(notice,"Elige otra caja disponible");}
   }
  }else if(view==1&&y>=166&&y<200&&x<150){
   view=8;stage15=linked15?1:0;
  }else if(view==1&&y>=166&&y<200&&x>=153){
   if(!mounted){view=0;strcpy(notice,"Ajustes > Probar SD");}
   else{target=bank?0:1;view=4;moveMode=confirming=false;notice[0]=0;}
  }else if(y>=200){
   if(k==0)view=view==2?12:0;
   else if(view==1){if(k==1)nextSlot();else {moving=selected;notice[0]=0;view=0;}}
   else if(k==1){switchBox(0);selected=0;probeSD(true);}else settings(0);
  }else if(view==2&&y>=120&&y<160)settings(k);
  else return;
 }
 drawBox();
}
static void pollPanel(uint32_t now){
 static uint32_t poll=0,press=0,change=0;static int prev=HIGH,stable=HIGH;static bool held=false;
 int key=digitalRead(0);if(prev!=key){change=now;prev=key;}
 if(now-change>40&&stable!=key){stable=key;if(!key)press=now;
 else if(ready&&!bridge21::waiting()){
  if(view==20)wifi23::stop();
  else if(view==9)radio16::tapRadio(now-press>=650?0:2,210);
  else if(now-press>=4000&&view==0&&!linked15){moving=-1;view=9;}
  else if(now-press>=2200&&view==0){
   if(mounted&&switchBox((bank+1)%9))selected=0;
   else strcpy(notice,"Revisa SD. Ajustes > Probar SD");
  }else if(now-press>=650){moving=-1;notice[0]=0;if(view)view=0;else view=box.state.slots[selected].len?1:2;}
  else if(view==0)selected=(selected+1)%30;
  else if(view==1){nextSlot();crystal::begin(false);}
  else if(view==2)settings(0);
  else view=0;
  drawBox();
 }}
 if(!touch||now-poll<22)return;
 poll=now;Wire.beginTransmission(0x15);Wire.write(2);
 if(Wire.endTransmission(false)||Wire.requestFrom((uint8_t)0x15,(size_t)5,true)!=5)return;
 int n=Wire.read()&15,x=(Wire.read()&15)<<8;x|=Wire.read();
 int y=(Wire.read()&15)<<8;y|=Wire.read();
 static int sx,sy,ex,ey,initial;static uint32_t down;
 if(!n){
  if(held&&initial==view){
   int dx=ex-sx,dy=ey-sy;
   if(orient&1){int t=dx;dx=dy;dy=t;}
   if(orient&2)dx=-dx;
   if(orient&4)dy=-dy;
   tap(sx,sy,dx,dy,now-down);
  }
  held=false;return;
 }
 if(n!=1){initial=-1;held=true;return;}
 ex=x;ey=y;
 if(n==1&&!held){
  held=true;
  Serial.printf("TOUCH raw=%d,%d view=%d\n",x,y,view);
  sx=x;sy=y;initial=view;down=now;
 }
}
void setup(){
 Serial.begin(115200);
 ready=prefs.begin("plsolo1",false);bool restored=false;
 if(ready&&prefs.isKey("box")){
  static uint8_t bytes[sizeof(State)+4];static State s{};
  if(prefs.getBytesLength("box")==sizeof bytes&&prefs.getBytes("box",bytes,sizeof bytes)==sizeof bytes&&u32(bytes)==crc32(bytes+4,sizeof(State))){memcpy(&s,bytes+4,sizeof s);if(valid(s)){box.state=s;restored=true;}}
  if(!restored)ready=false; // fail closed, no overwrite on corrupted storage
 }
 pinMode(0,INPUT_PULLUP);
 screenBus.begin(14,-1,13,15);lcd.init(240,320,SPI_MODE0);lcd.setRotation(1);SPI.begin(18,19,23,5);
 pinMode(5,OUTPUT);digitalWrite(5,HIGH);
 Wire.begin(33,32,100000);Wire.setTimeOut(15);
 delay(150);Wire.beginTransmission(0x15);touch=Wire.endTransmission()==0;
 if(ready){
  int c=prefs.getUChar("color",0);inv=c&1;bgr=(c>>1)&1;
  orient=prefs.getUChar("orient",255);if(orient>7)orient=-1;
 }
 colors();probeSD();if(mounted)usb18::recover();Serial.printf("V2.3.0 TOUCH=%d %s\n",touch,card);
 
 pinMode(27,OUTPUT);digitalWrite(27,HIGH);
 for(int i=0;i<SLOTS;i++)if(box.state.slots[i].len){selected=i;break;}
 crystal::init();
 if(ready&&orient>=0)view=15;
 drawBox();
 Serial.printf("L2 SOLO READY | NVS=%s | restored=%d | count=%d | reset_reason=%d\n",ready?"OK":"FAIL",restored,occupied(box.state),int(esp_reset_reason()));
}
void loop(){
 uint32_t now=millis();hostLine.tick(now);tick15(now);
 if(active&&elapsed(now,last,15000)){active=false;Serial.println("ERR LINK_TIMEOUT");}
 if(usb18::busy&&elapsed(now,usb18::stamp,20000))usb18::stop();
 if(!active&&!usb18::busy)pollPanel(now);
 if((view==1||view==14)&&!active&&!usb18::busy&&crystal::anim){
  unsigned t=now-crystal::anim;
  int lift=t<100?1:t<220?5:t<330?1:t<420?3:0;
  if(t>=420)crystal::anim=0;
  if(lift!=crystal::bounce){crystal::bounce=lift;drawBox();}
 }
 bridge21::tick(millis());
 wifi23::tick(millis());
 radio16::tick();
 while(Serial.available())if(auto s=hostLine.feed(Serial.read(),millis())){
  if(wifi23::on){Serial.println("ERR CLOSE_WIFI");continue;}
  if(!strcmp(s,"CRYSTAL INFO")){
   Serial.printf("OK CRYSTAL chip=%s flash=%u ram=%u psram=%u assets=%u radio=PASSIVE ldn=0 bridge=23\n",ESP.getChipModel(),unsigned(ESP.getFlashChipSize()),unsigned(ESP.getFreeHeap()),unsigned(ESP.getPsramSize()),unsigned(crystal::loaded));continue;
  }
  if((bridge21::waiting()||!strncmp(s,"BRIDGE ",7))&&bridge21::command(s))continue;
  if(crystal::export9(s))continue;
  if(!strncmp(s,"FS18 ",5)){
   if(!mounted||active||linked15||radio16::phase==radio16::Running)Serial.println("ERR BUSY_OR_SD");
   else usb18::command18(s+5);
   continue;
  }
  if(usb18::busy){Serial.println("ERR USB_BUSY");continue;}
  if(!strncmp(s,"PROBE22 ",8)){radio16::probe(s+8);continue;}
  if(!strcmp(s,"RADIO")){radio16::report();continue;}
  if(!strcmp(s,"RADIO STOP")){
   if(radio16::phase==radio16::Running){radio16::finish(radio16::Cancelled);drawBox();}
   Serial.println("OK RADIO STOP");continue;
  }
  if(!strcmp(s,"RADIO TEST")){
   if(!ready||active||linked15||radio16::phase==radio16::Running){Serial.println("ERR BUSY");continue;}
   moving=-1;view=9;radio16::start();drawBox();Serial.println("OK RADIO TEST");continue;
  }
  if(radio16::phase==radio16::Running&&strcmp(s,"VERSION")&&strcmp(s,"DEVICE")&&strcmp(s,"STATUS")){
   Serial.println("ERR RADIO_BUSY");continue;
  }
  if(!strcmp(s,"HELLO")||!strcmp(s,"END"))files17::length=files17::offset=0;
  if(!strncmp(s,"I17 ",4)){files17::usb(s+4);continue;}
  if(!strncmp(s,"PL15 ",5)){
   if(view>=9&&view!=12&&view!=15){Serial.println("ERR CLOSE_PANEL");continue;}
   cmd15(s+5);continue;
  }
  if(!strcmp(s,"BOXES")||!strncmp(s,"FIND ",5)){
   if(active||!ready||(view>=5&&view!=12&&view!=15)){Serial.println("ERR BUSY");continue;}
   if(!strcmp(s,"BOXES"))report14(0,false,true);
   else if(!strcmp(s+5,"SHINY"))report14(0,true,false);
   else{
    int id=atoi(s+5);
    if(strlen(s+5)>3||strspn(s+5,"0123456789")!=strlen(s+5)||id<1||id>386)Serial.println("ERR DEX");
    else report14(id,false,false);
   }
   continue;
  }
  if(!strncmp(s,"COPY ",5)){
   int from=-1,dest=-1;char hexcrc[9]={},extra=0;uint32_t expected=0;
   if(active||!ready||sscanf(s+5,"%d %d %8s %c",&from,&dest,hexcrc,&extra)!=3||
      from<1||from>SLOTS||dest<0||dest>8||dest==bank||strlen(hexcrc)!=8||!hex32(hexcrc,expected)){
    Serial.println("ERR COPY_ARGS");continue;
   }
   auto& item=box.state.slots[from-1];
   if(!item.len||crc32(item.pk,item.len)!=expected){Serial.println("ERR STALE");continue;}
   target=dest;moveMode=confirming=false;moving=-1;view=0;selected=from-1;
   if(!loadOther()||(planned=firstFree())<0){Serial.println("ERR DESTINATION");drawBox();continue;}
   executeTransfer(selected);drawBox();
   Serial.println(!strncmp(notice,"Copiado",7)?"OK COPY":"ERR COPY");continue;
  }
  if(!strcmp(s,"VERSION")){Serial.printf("OK VERSION 2.3.0 bank=%d storage=%s sd=%d touch=%d orient=%d\n",bank,bank?"SD":"NVS",mounted,touch,orient);continue;}
  if(!strcmp(s,"CALIBRATE")&&!active&&ready&&touch){settings(2);drawBox();Serial.println("OK CALIBRATE");continue;}
  if(!strcmp(s,"DEVICE")){Serial.println(ready?"OK GUITION SOLO 1":"ERR NVS");continue;}
  if(!strcmp(s,"SDTEST")){
   if(active||!switchBox(0)){Serial.println("ERR BUSY");continue;}
   selected=0;view=2;probeSD(true);drawBox();
   Serial.println(mounted?"OK SDTEST":"ERR SDTEST");continue;
  }
  if(!strncmp(s,"BANK ",5)){
   if(active||strlen(s)!=6||!switchBox(s[5]-'0')){Serial.println(!mounted&&s[5]!='0'?"ERR BANK SD sin montar; usa --sd":"ERR BANK");continue;}
   selected=0;view=0;drawBox();Serial.printf("OK BANK %d\n",bank);continue;
  }
  auto rev=box.state.revision;command(s);
  if(rev!=box.state.revision){view=0;moving=-1;notice[0]=0;selected=box.slot;drawBox();}
 }
 delay(1);
}
