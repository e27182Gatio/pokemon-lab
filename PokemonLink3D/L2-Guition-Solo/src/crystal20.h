#pragma once
// Read-only display model. Assets live on the SD, never in the PK3 banks.
namespace crystal {
struct Mon {
 unsigned id=0,d=0,form=0,level=0,ability=0,nature=0,origin=0,location=0;
 uint32_t pid=0,ot=0,xp=0,crc=0,next=0;
 uint16_t moves[4]={},hp=0,maxhp=0;
 uint8_t iv[6]={},ev[6]={},pp[4]={},maxpp[4]={},t1=0,t2=0;
 char name[24]={},trainer[16]={},at[24]={},names[4][24]={};
 bool shiny=false,egg=false,za=false;
} mon;
static uint32_t lastArt=0,anim=0;
static int screen=0,bounce=0,gamePage=0;
static bool rear=false,loaded=false,selectTrade=false;
static uint8_t art[1600];
static int cached=-1;
static const char*types[]={"-","NORMAL","LUCHA","VOLADOR","VENENO","TIERRA","ROCA","BICHO","FANTASMA","ACERO","FUEGO","AGUA","PLANTA","ELECTR.","PSIQUICO","HIELO","DRAGON","SINIESTRO","HADA"};
static bool readAt(FsFile&f,uint32_t pos,void*out,int n){
 return f&&f.seekSet(pos)&&f.read(out,n)==n;
}
static void init(){
 lastArt=prefs.getUInt("lastArt",0);
 if(!mounted)return;
 FsFile f=disk.open("/USB/DEX20.BIN",O_RDONLY);
 uint16_t colors[6];
 if(f&&f.size()==70939&&readAt(f,70927,colors,12)){
  BG=colors[0];FG=colors[1];MINT=colors[2];GOLD=colors[3];MUTED=colors[4];PANEL=colors[5];
  loaded=disk.exists("/USB/CRYS20.BIN");
 }
}
static bool loadArt(int d,bool shiny,bool back){
 if(d<1||d>251)return false;
 int key=d-1+251*(shiny+2*back);
 if(key==cached)return true;
 cached=-1;uint32_t c;
 FsFile f=disk.open("/USB/CRYS20.BIN",O_RDONLY);
 if(!readAt(f,key*1604,art,1600)||f.read(&c,4)!=4||c!=crc32(art,1600))return false;
 cached=key;return true;
}
static void portrait(int x,int top,int y,int h,int d,bool shiny,bool back=false,int size=112){
 if(!d||d>386){if(top+46>=y&&top+46<y+h)txt(x+19,top+46-y,FG,2,d?"#ID":"PK");return;}
 bool full=loadArt(d,shiny,back);
 if(!full){drawDex(x+(size-96)/2,top+(size-96)/2-y,d,shiny,3);return;}
 int scale=size/56;
 for(int j=0;j<56;j++){
  int b=top+j*scale-y;if(b>=h||b+scale<=0)continue;
  for(int i=0;i<56;i++){
   int v=art[32+j*28+i/2];v=(i&1)?v&15:v>>4;
   if(v)canvas.fillRect(x+i*scale,b,scale,scale,u16(art+v*2));
  }
 }
}
static void remember(unsigned d,bool shiny){
 uint32_t token=d|(unsigned(shiny)<<16);
 if(token!=lastArt){lastArt=token;prefs.putUInt("lastArt",token);}
}
static void data(){
 auto&m=mon;
 FsFile f=disk.open("/USB/DEX20.BIN",O_RDONLY);
 uint8_t entry[32]={};
 if(m.id<=1025&&readAt(f,m.id*32,entry,32)){
  memcpy(m.name,entry,23);m.d=u16(entry+24);m.t1=entry[27];m.t2=entry[28];
  uint32_t levels[100];
  if(entry[26]>=1&&entry[26]<=6&&readAt(f,66624+(entry[26]-1)*400,levels,400)){
   if(!m.level){m.level=1;while(m.level<100&&levels[m.level]<=m.xp)m.level++;}
   if(m.level<100&&levels[m.level]>m.xp)m.next=levels[m.level]-m.xp;
  }
 }
 if(!*m.name)snprintf(m.name,24,"ID %u",m.id);
 if(!m.za){
  uint8_t meta[4]={};
  if(readAt(f,69379+4*m.id,meta,4)){
   m.ability=meta[m.ability&1];m.t1=meta[2]==0?1:meta[2]<=8?meta[2]+1:meta[2];
   m.t2=meta[3]<=8?meta[3]+1:meta[3];
  }
 }
 if(m.ability&&m.ability<384)readAt(f,57408+m.ability*24,m.at,23);
 for(int j=0;j<4;j++){
  auto id=m.moves[j];
  if(!id){strcpy(m.names[j],"-");continue;}
  if(id<1024)readAt(f,32832+id*24,m.names[j],23);
  if(!*m.names[j])snprintf(m.names[j],24,"#%u",id);
  if(!m.za&&id<=354){uint8_t base=0;readAt(f,69024+id,&base,1);m.maxpp[j]=base+base*m.maxpp[j]/5;}
 }
 if(m.form||m.egg){m.t1=m.t2=0;}
}
static bool select(bool z,bool staged=false){
 mon=Mon{};auto&m=mon;m.za=z;
 if(z){
  if(!staged&&!lib19::read9(lib19::pick))return false;
  auto&p=files17::item;auto b=p.bytes;
  m.id=p.z.species;m.level=p.z.level;m.form=p.z.form;m.egg=p.z.egg;m.shiny=p.z.shiny;m.crc=p.raw;
  m.pid=u32(b+28);m.ot=u32(b+12);m.xp=u32(b+16);m.nature=b[32];m.ability=u16(b+20);
  m.origin=b[206];m.location=u16(b+290);m.hp=u16(b+138);
  if(p.size==344)m.maxhp=u16(b+330);
  for(int i=0;i<4;i++){m.moves[i]=u16(b+114+i*2);m.pp[i]=b[122+i];}
  for(int i=0;i<6;i++){m.iv[i]=(u32(b+140)>>(5*i))&31;m.ev[i]=b[38+i];}
  for(int i=0;i<12;i++){auto c=u16(b+248+i*2);if(!c)break;m.trainer[i]=c<127&&c>=32?c:'?';}
 }else{
  auto&r=box.state.slots[selected];Pokemon p{};
  if(!r.len||decode(r.pk,r.len,p))return false;
  m.d=m.id=dex(p.species);m.level=p.level;m.shiny=p.shiny;m.crc=crc32(r.pk,r.len);m.pid=p.pid;m.ot=p.otid;m.xp=p.xp;
  m.nature=p.nature;m.hp=p.hp;m.maxhp=p.maxhp;strcpy(m.trainer,p.trainer);
  memcpy(m.moves,p.moves,8);memcpy(m.iv,p.iv,6);memcpy(m.ev,p.ev,6);
  const char*order=plsim::ORDER[p.pid%24];uint8_t raw[48];uint32_t key=p.pid^p.otid;
  for(int i=0;i<48;i++)raw[i]=r.pk[32+i]^uint8_t(key>>(8*(i%4)));
  for(int i=0;i<4;i++){
   auto b=raw+12*i;
   if(order[i]=='A')memcpy(m.pp,b+8,4);
   if(order[i]=='G')for(int j=0;j<4;j++)m.maxpp[j]=(b[8]>>(2*j))&3;
   if(order[i]=='M'){m.ability=b[7]>>7;m.location=b[1];m.origin=(u16(b+2)>>7)&15;}
  }
 }
 data();if(!staged)remember(m.egg||m.form?0:m.d,m.shiny);return true;
}
static void begin(bool za){
 if(!select(za)){view=za?13:0;return;}
 rear=false;screen=0;bounce=0;anim=millis();view=za?14:1;
}
static void frame(int y,int h,int top,int end){
 for(int off:{3,5})canvas.drawRect(off,top-y+off-3,320-2*off,end-top-2*(off-3),off==3?FG:MINT);
}
static void detail(){
 auto&m=mon;char b[70];
 for(int y=0;y<120;y+=40){
  frame(y,40,1,119);
  portrait(9,5-bounce,y,40,m.egg||m.form?0:m.d,m.shiny,rear);
  if(!y){
   txt(128,9,FG,2,m.egg?"HUEVO":m.name);
   snprintf(b,sizeof b,"N.%03u   NV %u   %s",m.d,m.level,m.shiny?"* SHINY":"");txt(128,29,GOLD,1,b);
  }else if(y==40){
   snprintf(b,sizeof b,"PUNTOS EXP   %lu",(unsigned long)m.xp);txt(128,7,FG,1,b);
   snprintf(b,sizeof b,"SIG. NIVEL   %lu",(unsigned long)m.next);txt(128,23,MINT,1,m.level==100?"NIVEL MAXIMO":b);
  }else{
   snprintf(b,sizeof b,"%s   %s  %s",m.za?"PA9":"PK3",m.t1<19?types[m.t1]:"-",m.t2<19&&m.t2!=m.t1?types[m.t2]:"");txt(128,4,FG,1,b);
   const char*pages[]={"1/4  DATOS","2/4  MOVIMIENTOS","3/4  ESTADISTICAS","4/4  ORIGEN"};
   txt(128,21,MINT,1,pages[screen]);
  }
  sendBand(y,40);
 }
 for(int y=120;y<200;y+=40){
  frame(y,40,121,200);
  for(int j=0;j<2;j++){
   int i=(y-120)/20+j;
   if(screen==0){
    if(i==0)snprintf(b,sizeof b,"ENTRENADOR  %.12s     ID %05u",m.trainer,unsigned(m.ot&65535));
    if(i==1)snprintf(b,sizeof b,"NATURALEZA  %s",nature_names[m.nature]);
    if(i==2)snprintf(b,sizeof b,"HABILIDAD   %.23s",*m.at?m.at:"--");
    if(i==3)snprintf(b,sizeof b,"FORMA %u    %s",m.form,m.d<=251&&!m.form&&!m.egg?"MANTEN PARA GIRAR":"DESLIZA PARA VER MAS");
   }else if(screen==1){
    if(!m.moves[i])strcpy(b,"-");
    else if(m.za)snprintf(b,sizeof b,"%-23.23s   MOV. %u",m.names[i],m.moves[i]);
    else snprintf(b,sizeof b,"%-23.23s   PP  %u/%u",m.names[i],m.pp[i],m.maxpp[i]);
   }else if(screen==2){
    if(!i)strcpy(b,"       PS    ATQ   DEF   VEL   AT.E  DE.E");
    else if(i<3){auto v=i==1?m.iv:m.ev;snprintf(b,sizeof b,"%s  %5u %5u %5u %5u %5u %5u",i==1?"IV":"EV",v[0],v[1],v[2],v[3],v[4],v[5]);}
    else if(m.maxhp)snprintf(b,sizeof b,"PS   %u / %u",m.hp,m.maxhp);else strcpy(b,"PS DE EQUIPO  --");
   }else{
    if(!i)snprintf(b,sizeof b,"PID %08lX     SID %05u",(unsigned long)m.pid,unsigned(m.ot>>16));
    if(i==1)snprintf(b,sizeof b,"CRC32 %08lX    %s",(unsigned long)m.crc,m.za?"PA9":"PK3");
    if(i==2)snprintf(b,sizeof b,"JUEGO ID %u   LUGAR ID %u",m.origin,m.location);
    if(i==3)strcpy(b,"INTEGRIDAD OK    LEGALIDAD NO EVALUADA");
   }
   txt(14,7+j*19,i&1?MINT:FG,1,b);
  }
  sendBand(y,40);
 }
 if(view==18)bottom14("CANCELAR","REVISAR","GUARDAR");
 else bottom14("VOLVER","INTERCAMBIO",m.za?"JUEGOS":"COPIAR");
}
static const char*gameNames[]={"ROJO FUEGO / VERDE HOJA","RUBI / ZAFIRO / ESMERALDA","LET'S GO PIKACHU / EEVEE","ESPADA / ESCUDO","DIAMANTE B. / PERLA R.","LEYENDAS ARCEUS","ESCARLATA / PURPURA","LEYENDAS Z-A"};
static const char*formats[]={"PK3","PK3","PB7","PK8","PB8","PA8","PK9","PA9"};
static void games(){
 txt(10,10,MINT,2,"JUEGOS");txt(166,13,FG,1,"DESLIZA PARA CAMBIAR");sendBand(0,32);
 for(int i=0;i<4;i++){
  int n=gamePage*4+i;bool ok=n<2||n==7;
  canvas.drawRect(4,2,312,39,ok?MINT:MUTED);
  txt(12,16,ok?FG:MUTED,1,gameNames[n]);txt(178,16,MINT,1,formats[n]);txt(229,16,ok?GOLD:MUTED,1,ok?"ABRIR":"PENDIENTE");sendBand(32+i*42,42);
 }
 bottom14("VOLVER",gamePage?"2 / 2":"1 / 2","DESLIZA");
}
static void menu(bool welcome){
 const char*labels[]={"JUEGOS","INTERCAMBIO","IMPORTAR","BANCOS PK3","RADIO","AJUSTES"};
 int d=lastArt&65535;
 for(int y=0;y<240;y+=40){
  canvas.drawRect(3,3-y,314,234,FG);canvas.drawRect(5,5-y,310,230,MINT);
  if(!y)txt(23,13,MINT,2,"POKEMON LINK CRYSTAL");
  if(welcome){
   if(d)portrait(104,51,y,40,d,lastArt>>16);
   else if(y==80)txt(75,14,FG,2,"CRYSTAL  2.3");
   if(y==160)txt(93,16,GOLD,1,loaded?"TOCA PARA COMENZAR":"FALTAN RECURSOS SD");
   if(y==200)txt(91,12,MUTED,1,loaded?"GUITION    V2.3.0":"python sd.py cristal");
  }else{
   if(d)portrait(17,60,y,40,d,lastArt>>16);
   else if(y==80)txt(24,6,MINT,2,"CRYSTAL");
   if(y==160){char b[24];snprintf(b,sizeof b,"N.%03u  %s",d,(lastArt>>16)?"* SHINY":"");txt(23,23,GOLD,1,d?b:"POKEMON LINK");}
   if(y==200)txt(16,13,MINT,2,"WI-FI");
   for(int i=0;i<6;i++){
    int t=39+i*32-y;
    canvas.drawRect(141,t,169,30,MINT);canvas.fillTriangle(149,t+10,149,t+20,155,t+15,GOLD);
    txt(162,t+8,FG,2,labels[i]);
   }
  }
  sendBand(y,40);
 }
}
static void exchange(){
 auto&m=mon;char b[70];
 txt(12,10,MINT,2,"INTERCAMBIO");sendBand(0,36);
 txt(12,9,FG,2,m.name);sendBand(36,40);
 snprintf(b,sizeof b,"%s   CRC %08lX",m.za?"PA9":"PK3",(unsigned long)m.crc);
 txt(12,8,FG,1,b);txt(12,25,MINT,1,m.za?"COPIA USB LISTA PARA EL MAC":"PREPARAR CON SWITCH LINK");sendBand(76,42);
 txt(12,11,GOLD,1,"SWITCH 2   SIN ENLACE");sendBand(118,42);
 txt(12,11,FG,1,"El original permanece en su caja.");sendBand(160,40);
 bottom14("VOLVER",m.za?"WI-FI":"SWITCH LINK","MENU");
}
static void draw(){
 if(view==15||view==12)menu(view==15);
 else if(view==16)games();
 else if(view==17)exchange();
 else detail();
}
static void gesture(int x,int y,int dx,int dy,unsigned duration){
 if(linked15)return;
 bool slide=abs(dx)>=42&&abs(dx)>abs(dy);
 if(slide){
  if(view==1||view==14)screen=(screen+(dx<0?1:3))%4;
  else if(view==16)gamePage=1-gamePage;
  else if(view==0||view==13)lib19::tap(dx<0?280:30,218);
  return;
 }
 if(abs(dx)>24||abs(dy)>24)return;
 if(view==15){view=12;return;}
 if(view==12){
  if(x<141||y<39||y>=231)return;
  selectTrade=false;moving=-1;notice[0]=0;
  switch((y-39)/32){
   case 0:view=16;gamePage=0;break;
   case 1:selectTrade=true;lib19::za(0);break;
   case 2:files17::open(false);break;
   case 3:scan14();view=5;break;
   case 4:view=9;break;
   case 5:view=2;break;
  }
  return;
 }
 if(view==16){
  if(y>=200){view=12;return;}
  if(y<32)return;
  int n=gamePage*4+(y-32)/42;
  if(n<2)view=0;
  if(n==7)lib19::za(0);
  return;
 }
 if(view==17){
  if(y>=200){if(x<106)view=mon.za?14:1;else if(x>=212)view=12;else if(!mon.za){view=8;stage15=0;}}
  return;
 }
 if(view==1||view==14){
  if(x<124&&y<120){
   if(duration>=550&&mon.d<=251)rear=!rear;
   anim=millis();return;
  }
  if(y<200)return;
  if(x<106){if(view==14)lib19::za(lib19::page);else view=0;}
  else if(x<212)view=17;
  else if(view==14)view=12;
  else if(mounted){target=bank?0:1;view=4;moveMode=confirming=false;notice[0]=0;}
  return;
 }
 if(view==0||view==13){
  bool za=view==13;
  lib19::tap(x,y);
  if(x<224&&y>=32&&y<176&&moving<0){
   if(za&&lib19::pick>=0)select(true);
   if(!za&&box.state.slots[selected].len)select(false);
  }
  if(view==1||view==14){
   begin(za);
   if(selectTrade&&view==14)view=17;
   selectTrade=false;
  }
  if(view==12)selectTrade=false;
 }
}
static bool export9(const char*s){
 if(strcmp(s,"CRYSTAL OFFER"))return false;
 if(view!=17||!mon.za||!mounted||active||linked15||usb18::busy||
   !lib19::read9(lib19::pick)||files17::item.raw!=mon.crc){Serial.println("ERR SELECT_PA9");return true;}
 auto&p=files17::item;
 char data[689];tohex(p.bytes,p.size,data);
 Serial.printf("OK PA9 %08lX %s\n",(unsigned long)p.raw,data);return true;
}
}
