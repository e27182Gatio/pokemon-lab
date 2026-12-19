#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include "inventory.h"
using namespace plbox;
static Preferences prefs;static bool ready=false;
class Flash:public Backend{
 public:bool commit(const State&s)override{
  if(!ready)return false;
  // One CRC-protected snapshot: inventory and event ring are committed together.
  static uint8_t bytes[sizeof(State)+4],back[sizeof(State)+4];
  uint32_t c=crc32((const uint8_t*)&s,sizeof s);memcpy(bytes,&c,4);memcpy(bytes+4,&s,sizeof s);
  return prefs.putBytes("box",bytes,sizeof bytes)==sizeof bytes&&prefs.getBytes("box",back,sizeof back)==sizeof back&&!memcmp(bytes,back,sizeof bytes);
 }
} flash;
static Box box(flash);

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
 if(!strcmp(s,"STATUS")){Serial.printf("OK STATUS count=%d revision=%lu\n",occupied(box.state),(unsigned long)box.state.revision);return;}
 if(!strcmp(s,"LIST")){for(int i=0;i<SLOTS;i++)if(box.state.slots[i].len)record(Serial,i);Serial.println("OK LIST");return;}
 if(!strcmp(s,"HISTORY")){for(int k=0;k<box.state.count;k++){auto&e=box.state.events[(box.state.head+HISTORY-1-k)%HISTORY];Serial.printf("EVENT %lu %s slot=%u species=%u crc=%08lX\n",(unsigned long)e.serial,e.kind==1?"IN":"OUT_SIM",e.slot+1,e.species,(unsigned long)e.crc);}Serial.println("OK HISTORY");return;}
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
void drawBox(){
 auto &st=box.state;
 const uint16_t bg=0x08E5, mint=0x56D6;
 lcd.fillScreen(bg);
 lcd.setTextWrap(false);
 lcd.setTextColor(mint);lcd.setTextSize(2);lcd.setCursor(12,12);
 lcd.printf("POKEMON LINK    %02d/30",occupied(st));
 if(!ready){lcd.setCursor(12,60);lcd.print("NVS ERROR");return;}
 for(int i=0;i<SLOTS;i++){
  int x=10+(i%10)*30,y=44+30*(i/10);
  lcd.fillRoundRect(x,y,26,26,4,st.slots[i].len?mint:0x21EB);
  if(i==selected)lcd.drawRoundRect(x-1,y-1,28,28,5,0xFF60);
  lcd.setCursor(x+7,y+9);lcd.setTextSize(1);
  lcd.setTextColor(st.slots[i].len?bg:0xBDF7);lcd.printf("%02d",i+1);
 }
 auto &r=st.slots[selected];lcd.setTextSize(2);lcd.setTextColor(0xFFFF);lcd.setCursor(12,150);
 if(r.len){
  Pokemon m{};if(decode(r.pk,r.len,m)){lcd.print("PK3 ERROR");return;}
  lcd.printf("#%03u %s%s",m.species,m.species==158?"Totodile ":"",m.shiny?"SHINY":"");
  lcd.setCursor(12,178);lcd.printf("CRC %08lX",(unsigned long)crc32(r.pk,r.len));
 }else lcd.print("Casilla libre");
 lcd.setCursor(12,218);lcd.setTextSize(1);lcd.setTextColor(mint);
 lcd.print("USB 115200    BOOT: siguiente    L2 SOLO");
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
 screenBus.begin(14,-1,13,15);lcd.init(240,320,SPI_MODE0);lcd.setRotation(1);lcd.invertDisplay(false);
 pinMode(27,OUTPUT);digitalWrite(27,HIGH);
 for(int i=0;i<SLOTS;i++)if(box.state.slots[i].len){selected=i;break;}
 drawBox();
 Serial.printf("L2 SOLO READY | NVS=%s | restored=%d | count=%d | reset_reason=%d\n",ready?"OK":"FAIL",restored,occupied(box.state),int(esp_reset_reason()));
}
void loop(){
 uint32_t now=millis();hostLine.tick(now);
 if(active&&elapsed(now,last,15000)){active=false;Serial.println("ERR LINK_TIMEOUT");}
 static uint32_t changed=0;static int prev=HIGH,stable=HIGH;
 int key=digitalRead(0);if(key!=prev){changed=now;prev=key;}
 if(now-changed>40 && stable!=key){stable=key;if(!key){selected=(selected+1)%SLOTS;drawBox();}}
 while(Serial.available())if(auto s=hostLine.feed(Serial.read(),millis())){
  if(!strcmp(s,"DEVICE")){Serial.println(ready?"OK GUITION SOLO 1":"ERR NVS");continue;}
  auto rev=box.state.revision;command(s);
  if(rev!=box.state.revision){selected=box.slot;drawBox();}
 }
 delay(1);
}
