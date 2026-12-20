#pragma once
#include "formats17.h"
namespace files17 {
enum Type {None,Pk3,Ek3,Pa9};
static Type typeOf(const char* s){
 auto x=strrchr(s,'.');
 if(!x)return None;
 if(!strcasecmp(x,".pk3"))return Pk3;
 if(!strcasecmp(x,".ek3"))return Ek3;
 if(!strcasecmp(x,".pa9"))return Pa9;
 return None;
}
struct Item {
 Type type=None;
 uint8_t bytes[344]{};
 unsigned size=0;
 uint32_t raw=0;
 Pokemon p{};
 Info9 z{};
 const char* check(){
  raw=crc32(bytes,size);
  if(type==Pa9)return inspect9(bytes,size,z);
  if(type==Pk3&&size==100){
   static const uint8_t zeros[20]={};
   if(!memcmp(bytes+80,zeros,20))size=80;
  }
  if(type==Pk3||type==Ek3)return normalize3(bytes,size,type==Ek3,p);
  return "FORMAT";
 }
 const char* store(){
  if(type==Pa9){
   char path[32];snprintf(path,sizeof path,"/PL15/%08lX.PA9",(unsigned long)raw);
   bool dup=disk.exists(path);
   incoming15.start(size,raw);memcpy(incoming15.bytes,bytes,size);incoming15.used=size;
   bool saved=store15();incoming15.clear();
   if(!saved)return "ERR STORAGE";
   return dup?"OK DUPLICATE":"OK STORED";
  }
  return box.put(bytes,size);
 }
};
static Item item;
static bool library=false;
static unsigned page=0,count=0;
static char names[4][256],message[50];
static int chosen=0;
static char labels[4][45];
static const char* read(int j);
static bool validFile=false;
static const char* folder(){return library?"/PL15":"/IMPORT";}
static void list(){
 count=0;message[0]=0;validFile=false;
 if(!mounted){strcpy(message,"Sin SD. Abre Ajustes > Probar SD");return;}
 if(!disk.exists(folder())){
  strcpy(message,library?"Banco PA9 vacio":"Crea /IMPORT en la raiz de la SD");return;
 }
 FsFile dir=disk.open(folder(),O_RDONLY);
 if(!dir||!dir.isDirectory()){strcpy(message,"No se pudo leer la carpeta");return;}
 FsFile f;
 while(f.openNext(&dir,O_RDONLY)){
  char name[256]={};
  if(!f.isDirectory()&&f.getName(name,sizeof name)&&name[0]!='.'&&strlen(name)<255){
   Type type=typeOf(name);
   if(type!=None&&(!library||type==Pa9)){
    if(count>=page*4&&count<page*4+4)strcpy(names[count%4],name);
    ++count;
   }
  }
  f.close();
  if((count&31)==0)yield();
 }
 dir.close();
 if(library)for(unsigned j=0;j<4&&page*4+j<count;j++){
  const char* err=read(j);
  if(err)snprintf(labels[j],sizeof labels[j],"%.12s  %.20s",names[j],err);
  else snprintf(labels[j],sizeof labels[j],"%s%-12s ID %04u   %.8s",item.z.shiny?"*":" ",item.z.label,item.z.species,names[j]);
 }
 if(!count)strcpy(message,library?"Banco PA9 vacio":"Copia .pk3, .ek3 o .pa9 en /IMPORT");
}
static void open(bool za){
 view=10;library=za;page=0;moving=-1;list();
}
static const char* read(int j){
 char path[272];snprintf(path,sizeof path,"%s/%s",folder(),names[j]);
 FsFile f=disk.open(path,O_RDONLY);
 if(!f||f.isDirectory())return "LECTURA";
 if(f.size()>344||!f.size())return "SIZE";
 item=Item{};item.type=typeOf(names[j]);item.size=f.size();
 if(f.read(item.bytes,item.size)!=(int)item.size)return "LECTURA";
 auto e=item.check();if(e)return e;
 if(library&&strlen(names[j])==12){
  uint32_t hash;
  if(hex32(names[j],hash)&&hash!=item.raw)return "CRC NOMBRE";
 }
 return nullptr;
}
static void draw(){
 char b[64];
 if(view==10){
  for(int i=0;i<2;i++){
   canvas.fillRoundRect(4+i*160,2,152,35,5,library==bool(i)?MINT:PANEL);
   txt(43+i*160,15,library==bool(i)?BG:FG,1,i?"BANCO PA9":"IMPORTAR SD");
  }
  sendBand(0,40);
  for(int j=0;j<4;j++){
   if(page*4+j<count){
    canvas.fillRoundRect(5,1,310,36,5,PANEL);
    snprintf(b,sizeof b,"%.37s",library?labels[j]:names[j]);txt(12,15,FG,1,b);
    txt(282,15,GOLD,1,typeOf(names[j])==Pa9?"PA9":"G3");
   }else if(j==0)txt(8,13,GOLD,1,message);
   sendBand(40+j*38,38);
  }
  snprintf(b,sizeof b,"%u/%u    %u archivos    Destino G3 %s%d",page+1,count?(count+3)/4:1,count,bank?"SD":"IN",bank);
  txt(10,0,MUTED,1,b);sendBand(192,8);
  bottom14("CAJA",page?"ANTERIOR":"",count>(page+1)*4?"SIGUIENTE":"");return;
 }
 txt(9,8,MINT,2,library?"Banco PA9":"Vista previa");sendBand(0,32);
 txt(9,10,FG,1,names[chosen]);sendBand(32,28);
 if(validFile){
  bool za=item.type==Pa9;
  if(za){
   txt(10,4,GOLD,2,*item.z.label?item.z.label:"PA9");
   snprintf(b,sizeof b,"ID interno %u   Forma %u   %s%s",item.z.species,item.z.form,item.z.shiny?"SHINY ":"",item.z.egg?"HUEVO":"");
   txt(10,29,MINT,1,b);
  }else{
   icon(9,4,item.p,1,BG);txt(56,3,FG,2,nameOf(item.p.species));
   snprintf(b,sizeof b,"#%03d   OT %s   %s",dex(item.p.species),item.p.trainer,item.p.shiny?"SHINY":"");
   txt(56,28,GOLD,1,b);
  }
  sendBand(60,44);
  snprintf(b,sizeof b,"%u bytes    CRC origen %08lX",item.size,(unsigned long)item.raw);
  txt(10,6,MUTED,1,b);
  if(za)snprintf(b,sizeof b,"PA9   /PL15   %s",item.z.level?"Equipo":"Caja");
  else snprintf(b,sizeof b,"Destino %s%d   Ocupadas %d/30",bank?"SD":"IN",bank,occupied(box.state));
  txt(10,24,FG,1,b);sendBand(104,42);
 }else{
  txt(8,12,GOLD,2,"Archivo rechazado");sendBand(60,44);
  txt(8,10,FG,1,"El archivo original permanece en la tarjeta.");sendBand(104,42);
 }
 txt(9,10,GOLD,1,message);sendBand(146,30);
 txt(9,5,MUTED,1,"La integridad no demuestra legalidad.");sendBand(176,24);
 bottom14("VOLVER","CAJA",validFile&&!library?"IMPORTAR":"");
}
static void tap(int x,int y){
 int k=min(2,x/106);
 if(view==10){
  if(y<40)open(x>=160);
  else if(y>=200){
   if(k==0)view=0;
   else if(k==1&&page){--page;list();}
   else if(k==2&&count>(page+1)*4){++page;list();}
  }else if(y<192){
   int j=(y-40)/38;
   if(page*4+j>=count)return;
   chosen=j;auto e=read(j);validFile=!e;view=11;
   snprintf(message,sizeof message,"%s",e?e:library?"Checksum correcto":"Confirma el destino antes de importar");
  }
  return;
 }
 if(y<200)return;
 if(k==0){view=10;list();return;}
 if(k==1){view=0;return;}
 if(!validFile||library)return;
 auto expected=item.raw;
 if(read(chosen)||item.raw!=expected){validFile=false;strcpy(message,"El archivo cambio. Vuelve a abrirlo.");return;}
 const char* result=item.store();
 if(strncmp(result,"OK ",3)){snprintf(message,sizeof message,"%s",result);return;}
 bool dup=!strcmp(result,"OK DUPLICATE");
 if(item.type==Pa9)strcpy(notice,dup?"Ya existe en Banco PA9":"Guardado y verificado en Banco PA9");
 else{
  selected=box.slot;
  snprintf(notice,sizeof notice,"%s %s%d / %02d",dup?"Ya existe en":"Importado en",bank?"SD":"IN",bank,selected+1);
 }
 view=0;
}
static unsigned length=0,offset=0;
static uint32_t expectedCRC=0;
static Type usbType=None;
static uint8_t usbData[344];
static void usb(const char* s){
 if(!ready||!active||linked15){Serial.println("ERR SESSION");return;}
 last=millis();
 char kind[5]={},hash[9]={},extra;unsigned n;
 if(!strncmp(s,"BEGIN ",6)){
  length=offset=0;
  if(sscanf(s+6,"%4s %u %8s %c",kind,&n,hash,&extra)!=3||strlen(hash)!=8||!hex32(hash,expectedCRC)){
   Serial.println("ERR FRAME");return;
  }
  usbType=typeOf(kind);
  if(usbType==None||(usbType==Pa9?(!mounted||(n!=328&&n!=344)):(n!=80&&n!=100))){
   Serial.println("ERR SIZE_OR_SD");return;
  }
  length=n;Serial.println("OK BEGIN");return;
 }
 if(!strncmp(s,"DATA ",5)){
  char* end;unsigned long pos=strtoul(s+5,&end,10);
  if(!length||end==s+5||*end!=' '||pos!=offset){Serial.println("ERR OFFSET");return;}
  size_t chars=strlen(end+1);
  if(!chars||chars>192||chars%2||offset+chars/2>length||!unhex(end+1,chars/2,usbData+offset)){
   Serial.println("ERR BLOCK");return;
  }
  offset+=chars/2;Serial.printf("OK DATA %u\n",offset);return;
 }
 if(strcmp(s,"SAVE")||!length||length!=offset||crc32(usbData,length)!=expectedCRC){
  Serial.println("ERR SIZE_CRC");return;
 }
 Item input;input.type=usbType;input.size=length;
 memcpy(input.bytes,usbData,length);length=offset=0;
 if(auto e=input.check()){Serial.printf("ERR %s\n",e);return;}
 auto result=input.store();
 if(strncmp(result,"OK ",3)){Serial.println(result);return;}
 if(input.type!=Pa9){selected=box.slot;view=0;moving=-1;notice[0]=0;drawBox();}
 else{open(true);drawBox();}
 Serial.printf("%s %08lX %08lX %d\n",result,(unsigned long)input.raw,(unsigned long)crc32(input.bytes,input.size),input.type==Pa9?0:box.slot+1);
}
}
