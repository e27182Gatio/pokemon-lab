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
static HardwareSerial panel(1);
static Line hostLine,panelLine;
static bool active=false,enabled=true,bad=false;static uint32_t last=0;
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
 if(!strcmp(s,"DUAL OFF")){enabled=false;Serial.println("OK DUAL OFF");return;}
 if(!strcmp(s,"DUAL ON")){enabled=true;Serial.println("OK DUAL ON");return;}
 if(!strcmp(s,"DUAL BAD")){bad=true;Serial.println("OK DUAL BAD");return;}
 int i;if(!strncmp(s,"GET ",4)&&slotArg(s+4,i)){record(Serial,i);return;}
 // Export/commit is host-only, requires exact current slot CRC and explicit confirmation.
 if(!strncmp(s,"SEND ",5)){
  unsigned idx=0;char hexbuf[9]={},confirm[16]={},extra=0;
  if(sscanf(s+5,"%u %8s %15s %c",&idx,hexbuf,confirm,&extra)!=3||idx<1||idx>SLOTS||strlen(hexbuf)!=8||strcmp(confirm,"CONFIRM")){Serial.println("ERR CONFIRM");return;}
  uint32_t c;if(!hex32(hexbuf,c)){Serial.println("ERR CRC");return;}
  if(active){Serial.println("ERR SESSION_ACTIVE");return;}
  Serial.println(box.remove(idx-1,c));return;
 }
 if(!active){Serial.println("ERR NO_SESSION");return;}last=millis();
 if(strncmp(s,"PUT ",4)||strlen(s)<13||s[12]!=' '){Serial.println("ERR COMMAND");return;}
 uint32_t c;if(!hex32(s+4,c)){Serial.println("ERR FRAME");return;}
 size_t n=strlen(s+13);uint8_t p[100];if((n!=160&&n!=200)||!unhex(s+13,n/2,p)){Serial.println("ERR SIZE");return;}
 if(crc32(p,n/2)!=c){Serial.println("ERR TRANSPORT_CRC");return;}
 Pokemon mon;const char*err=decode(p,n/2,mon);if(err){Serial.printf("ERR %s\n",err);return;}
 const char*r=box.put(p,n/2);Serial.println(r);if(!strncmp(r,"OK ",3))Serial.printf("INFO slot=%d count=%d species=%u shiny=%d crc=%08lX\n",box.slot+1,occupied(box.state),mon.species,mon.shiny,(unsigned long)c);
}
static void handlePanel(const char*s){
 if(!enabled)return;
 uint32_t seq;char msg[LINE_CAP];
 if(request(s,seq)){if(!catalog(box.state,seq,msg,sizeof msg))return;}
 else if(strlen(s)==10&&s[0]=='H'&&s[1]==' '&&hex32(s+2,seq)){
  int n=snprintf(msg,sizeof msg,"H %08lX %08lX ",(unsigned long)seq,(unsigned long)box.state.revision);
  int kmax=min(int(box.state.count),5);for(int k=0;k<kmax;k++){auto&e=box.state.events[(box.state.head+HISTORY-1-k)%HISTORY];n+=snprintf(msg+n,sizeof msg-n,"%08lX%02X%04X%1X%08lX",(unsigned long)e.serial,e.slot+1,e.species,e.kind,(unsigned long)e.crc);}
  if(!kmax)strcat(msg,"-");if(!seal(msg,sizeof msg))return;
 }
 else if(strlen(s)==13&&s[0]=='G'&&s[1]==' '&&s[10]==' '&&hex32(s+2,seq)){
  int i;if(!slotArg(s+11,i))return;auto&r=box.state.slots[i];char data[201];if(r.len)tohex(r.pk,r.len,data);else strcpy(data,"-");
  snprintf(msg,sizeof msg,"R %08lX %02d %08lX %s",(unsigned long)seq,i+1,(unsigned long)box.state.revision,data);if(!seal(msg,sizeof msg))return;
 }else return;
 if(bad){msg[strlen(msg)-1]=msg[strlen(msg)-1]=='0'?'1':'0';bad=false;}panel.println(msg);
}
void setup(){
 Serial.begin(115200);panel.setRxBufferSize(1024);panel.begin(115200,SERIAL_8N1,18,17);
 ready=prefs.begin("plbox2",false);bool restored=false;
 if(ready&&prefs.isKey("box")){
  static uint8_t bytes[sizeof(State)+4];State s{};
  if(prefs.getBytesLength("box")==sizeof bytes&&prefs.getBytes("box",bytes,sizeof bytes)==sizeof bytes&&u32(bytes)==crc32(bytes+4,sizeof(State))){memcpy(&s,bytes+4,sizeof s);if(valid(s)){box.state=s;restored=true;}}
  if(!restored)ready=false; // fail closed, no overwrite on corrupted storage
 }
 Serial.printf("L2-SIM LINK READY | NVS=%s | restored=%d | count=%d | reset_reason=%d\n",ready?"OK":"FAIL",restored,occupied(box.state),int(esp_reset_reason()));
}
void loop(){
 uint32_t now=millis();hostLine.tick(now);panelLine.tick(now);
 if(active&&elapsed(now,last,15000)){active=false;Serial.println("ERR LINK_TIMEOUT");}
 while(Serial.available())if(auto s=hostLine.feed(Serial.read(),millis()))command(s);
 while(panel.available())if(auto s=panelLine.feed(panel.read(),millis()))handlePanel(s);
 delay(1);
}
