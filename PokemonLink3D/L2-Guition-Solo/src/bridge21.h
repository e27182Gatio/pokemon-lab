#pragma once
// Crystal owns UART0 at all times. Offer checks never commit to SD.
namespace bridge21 {
static files17::Item pending;
static unsigned started;
static const char*result="IDLE";
static bool waiting(){return view==18;}
static void finish(const char*status){
 result=status;view=19;
 memset(pending.bytes,0,sizeof pending.bytes);
}
static void tick(unsigned now){
 if(waiting()&&uint32_t(now-started)>=90000){finish("TIMEOUT");drawBox();}
}
static void tap(int x,int y,int dx,int dy,unsigned ms){
 if(view==19){if(y>=200){if(x<106)lib19::za(0);else view=12;}return;}
 if(!waiting())return;
 if(abs(dx)>=42&&abs(dx)>abs(dy)){
  crystal::screen=(crystal::screen+(dx<0?1:3))%4;return;
 }
 if(y<200||abs(dx)>24||abs(dy)>24||ms>2000||uint32_t(millis()-started)<500)return;
 if(x<106){finish("CANCELLED");return;}
 if(x<212)return;
 if(!mounted||pending.raw!=crc32(pending.bytes,pending.size)||pending.check()){
  finish("INVALID");return;
 }
 auto status=pending.store();
 finish(!strcmp(status,"OK STORED")?"STORED":!strcmp(status,"OK DUPLICATE")?"DUPLICATE":"ERROR");
}
static void draw(){
 if(waiting()){crystal::detail();return;}
 char line[56];
 txt(12,10,MINT,2,"CRYSTAL USB");sendBand(0,40);
 txt(12,9,FG,2,crystal::mon.name);sendBand(40,40);
 const char*label=!strcmp(result,"STORED")?"Guardado en el banco PA9":
  !strcmp(result,"DUPLICATE")?"Ya estaba en tu banco":
  !strcmp(result,"CANCELLED")?"Cancelado sin guardar":
  !strcmp(result,"TIMEOUT")?"Tiempo agotado sin guardar":
  !strcmp(result,"MATCH")?"Ida y vuelta USB verificada":"Error de verificacion";
 txt(12,12,GOLD,1,label);sendBand(80,40);
 snprintf(line,sizeof line,"CRC32 %08lX   %u bytes",(unsigned long)pending.raw,pending.size);
 txt(12,10,FG,1,line);sendBand(120,40);
 txt(12,12,MUTED,1,"Operacion local. Switch sin enlace.");sendBand(160,40);
 bottom14("BANCO PA9","","MENU");
}
static bool command(const char*s){
 using namespace files17;
 if(!strcmp(s,"BRIDGE STATUS")){
  Serial.printf("OK BRIDGE %s %08lX\n",result,(unsigned long)pending.raw);return true;
 }
 if(!strcmp(s,"BRIDGE CANCEL")){
  if(waiting()){finish("CANCELLED");drawBox();}
  Serial.println("OK CANCEL");return true;
 }
 if(waiting()){Serial.println("ERR REVIEW_PENDING");return true;}
 bool trial=!strcmp(s,"BRIDGE CHECK");
 if(!trial&&strcmp(s,"BRIDGE REVIEW"))return false;
 if(!ready||!mounted||!active||linked15||usb18::busy||usbType!=Pa9||
    (length!=328&&length!=344)||length!=offset||crc32(usbData,length)!=expectedCRC){
  Serial.println("ERR BRIDGE_FRAME");return true;
 }
 Item input;input.type=Pa9;input.size=length;memcpy(input.bytes,usbData,length);
 length=offset=0;
 if(input.check()){Serial.println("ERR INVALID_PA9");return true;}
 if(trial){
  if(view!=17||!crystal::mon.za||!lib19::read9(lib19::pick)||
   item.size!=input.size||memcmp(item.bytes,input.bytes,input.size)||crystal::mon.crc!=input.raw){
   Serial.println("ERR MISMATCH");return true;
  }
 }
 pending=input;item=input;active=false;moving=-1;
 crystal::selectTrade=false;crystal::screen=0;crystal::anim=0;crystal::bounce=0;crystal::rear=false;
 crystal::select(true,true);
 if(trial)finish("MATCH");
 else{view=18;result="PENDING";started=millis();}
 drawBox();
 Serial.printf("OK BRIDGE %s %08lX\n",result,(unsigned long)pending.raw);
 return true;
}
}
