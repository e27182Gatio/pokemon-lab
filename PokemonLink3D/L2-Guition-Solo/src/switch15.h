// Switch Link. No radio firmware or console credentials on the Guition.
#include "receipt15.h"
static Receipt15 incoming15;
static int game15=0;
static const char* games15[]={"ZA","FRLG"};
static const char* stages15[]={"Abre switch.py en el Mac","Mac listo. Elige el juego","Seleccion lista para el Mac",
 "Copia verificada en el Mac","Iniciando host local","Radio local en espera",
 "Consola conectada","Archivo recibido en el Mac","PA9 verificado en microSD","Revisar sesion en el Mac"};
static int stage15=0;
static uint32_t last15=0;
static bool linked15=false;
static bool validPA15(const char* path){
 FsFile f=disk.open(path,O_RDONLY);
 if(!f||f.size()!=incoming15.length)return false;
 uint8_t b[344];
 return f.read(b,incoming15.length)==(int)incoming15.length&&!memcmp(b,incoming15.bytes,incoming15.length);
}
static bool store15(){
 if(!mounted||!incoming15.complete())return false;
 if(!disk.exists("/PL15")&&!disk.mkdir("/PL15"))return false;
 char path[32],tmp[32];
 snprintf(path,sizeof path,"/PL15/%08lX.PA9",(unsigned long)incoming15.hash);
 snprintf(tmp,sizeof tmp,"/PL15/%08lX.TMP",(unsigned long)incoming15.hash);
 if(disk.exists(path))return validPA15(path);
 if(disk.exists(tmp)){
  if(!validPA15(tmp))return false;
 }else{
  FsFile f=disk.open(tmp,O_CREAT|O_EXCL|O_WRONLY);
  if(!f||f.write(incoming15.bytes,incoming15.length)!=incoming15.length||!f.sync()||!f.close())return false;
  if(!validPA15(tmp))return false;
 }
 return !disk.exists(path)&&disk.rename(tmp,path)&&validPA15(path);
}
static void draw15(){
 char b[64];auto&r=box.state.slots[selected];Pokemon m{};
 bool ok=stage15<4&&r.len&&!decode(r.pk,r.len,m);
 txt(8,8,MINT,2,"SWITCH LINK");txt(218,12,linked15?MINT:MUTED,1,linked15?"USB ACTIVO":"USB EN ESPERA");
 sendBand(0,32);
 if(ok){
  icon(7,4,m,1,BG);txt(49,3,m.shiny?GOLD:FG,2,nameOf(m.species));
  snprintf(b,sizeof b,"%s%d / %02d   PK3 %08lX",bank?"SD":"IN",bank,selected+1,(unsigned long)crc32(r.pk,r.len));
 }else snprintf(b,sizeof b,"Sesion externa desde el Mac");
 txt(49,26,MUTED,1,b);sendBand(32,44);
 for(int i=0;i<2;i++){
  canvas.fillRoundRect(5+160*i,2,150,39,6,i==game15?MINT:PANEL);
  txt(19+160*i,18,i==game15?BG:FG,1,i?"ROJO F. / VERDE H.":"LEYENDAS Z-A");
 }
 sendBand(76,44);
 txt(9,6,MUTED,1,"ESTADO DEL ENLACE");txt(9,24,FG,1,stages15[stage15]);sendBand(120,42);
 txt(9,10,GOLD,1,stage15==8?"Archivo en /PL15. Original conservado.":game15?"Prepara una copia para el equipo.":"El Mac revisara si admite conversion.");
 sendBand(162,38);
 if(stage15>=4)bottom14("CAJA","Z-A","EN EL MAC");
 else bottom14("VOLVER",game15?"FRLG":"Z-A",stage15==2?"CANCELAR":"PREPARAR");
}
static void tap15(int x,int y){
 if(stage15>=4){if(y>=200&&x<106)view=0;return;}
 if(y>=200&&x<106){view=1;stage15=linked15?1:0;return;}
 if(y>=76&&y<120){game15=x>=160;stage15=linked15?1:0;}
 if(y>=200&&x>=212&&linked15&&box.state.slots[selected].len)
   stage15=stage15==2?1:2;
}
static void drawBox();
static void status15(int s){
 bool redraw=view==8&&(s!=stage15||!linked15);
 linked15=true;last15=millis();stage15=s;
 if(redraw)drawBox();
}
static void tick15(uint32_t now){
 if(linked15&&uint32_t(now-last15)>8000){
  linked15=false;incoming15.clear();
  if(stage15!=3&&stage15!=8&&stage15!=9)stage15=0;
  if(view==8)drawBox();
 }
}
static void cmd15(const char*s){
 if(!ready||active){Serial.println("ERR BUSY");return;}
 if(!strcmp(s,"WAIT")){
  if(view==8&&stage15==2){
   auto&r=box.state.slots[selected];if(!r.len){Serial.println("ERR EMPTY");return;}
   char data[201];tohex(r.pk,r.len,data);
   Serial.printf("PICK %s %d %d %08lX %s\n",games15[game15],bank,selected+1,(unsigned long)crc32(r.pk,r.len),data);
   status15(2);
  }else{status15(1);Serial.println("OK WAIT");}
  return;
 }
 if(!strcmp(s,"PING")){status15(stage15);Serial.println("OK PING");return;}
 if(!strncmp(s,"STATE ",6)&&strlen(s)==7&&s[6]>='3'&&s[6]<='9'){
  int n=s[6]-'0';
  if(n==8){Serial.println("ERR RESERVED");return;}
  if(n>=4&&n<=7&&(view!=8||game15!=0)){
   view=8;game15=0;moving=-1;confirming=false;invalidate();
   stage15=-1;
  }
  status15(n);Serial.println("OK STATE");return;
 }
 unsigned n;char h[9]={},extra;
 uint32_t c;
 if(sscanf(s,"START %u %8s %c",&n,h,&extra)==2&&strlen(h)==8&&hex32(h,c)){
  incoming15.clear();
  if(!mounted||!incoming15.start(n,c)){Serial.println("ERR SD_OR_SIZE");return;}
  status15(7);Serial.println("OK START");return;
 }
 if(!strncmp(s,"DATA ",5)){
  char *end;unsigned long off=strtoul(s+5,&end,10);
  if(end==s+5||*end!=' '||off>344||!incoming15.append(off,end+1)){Serial.println("ERR BLOCK");return;}
  status15(7);Serial.printf("OK DATA %u\n",incoming15.used);return;
 }
 if(!strcmp(s,"SAVE")){
  bool ok=store15();uint32_t hash=incoming15.hash;incoming15.clear();
  status15(ok?8:9);
  if(ok)Serial.printf("OK SAVED %08lX\n",(unsigned long)hash);else Serial.println("ERR SAVE");
  return;
 }
 Serial.println("ERR PL15");
}
