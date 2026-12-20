#pragma once
namespace lib19 {
static unsigned page=0,total=0;
static int pick=-1;
static char paths[12][256];
static bool available=false;
static void za(unsigned requested){
 view=13;moving=-1;pick=-1;page=requested;total=0;
 memset(paths,0,sizeof paths);available=mounted;
 if(!mounted||!disk.exists("/PL15"))return;
 FsFile dir=disk.open("/PL15",O_RDONLY),f;
 if(!dir||!dir.isDirectory()){available=false;return;}
 while(f.openNext(&dir,O_RDONLY)){
  char name[256]={};
  if(!f.isDirectory()&&f.getName(name,sizeof name)&&name[0]!='.'&&files17::typeOf(name)==files17::Pa9){
   if(total/12==page)strcpy(paths[total%12],name);
   total++;
  }
  f.close();yield();
 }
}
static bool read9(int i){
 using namespace files17;
 if(i<0||i>=12||!*paths[i])return false;
 library=true;chosen=0;strcpy(names[0],paths[i]);
 const char*e=files17::read(0);
 validFile=!e;
 snprintf(files17::message,sizeof files17::message,"%s",e?e:"Checksum correcto");
 return validFile;
}
static void tile(int x,int w,const char*label,int kind){
 canvas.fillRoundRect(x+4,2,w-8,42,6,PANEL);
 int a=x+15;
 if(kind<2){
  canvas.drawRoundRect(a,11,23,24,3,kind?GOLD:MINT);
  canvas.fillRect(a+5,12,13,8,kind?GOLD:MINT);
  canvas.fillRect(a+5,26,13,4,FG);
 }else if(kind==2){
  for(int i=0;i<3;i++)canvas.fillRect(a+i*8,27-i*6,5,7+i*6,MINT);
 }else{
  canvas.fillRect(a,15,23,17,MINT);canvas.fillRect(a,11,10,5,MINT);
  canvas.fillRect(a+3,19,17,2,BG);
 }
 txt(x+47,18,FG,1,label);
}
static void menu(){
 txt(10,9,MINT,2,"POKEMON LINK");txt(250,12,GOLD,1,"V1.9.0");sendBand(0,32);
 tile(0,160,"GBA / PK3",0);tile(160,160,"Z-A / PA9",1);sendBand(32,48);
 tile(0,160,"IMPORTAR",3);tile(160,160,"RADIO",2);sendBand(80,48);
 tile(0,160,"BANCOS PK3",3);tile(160,160,"AJUSTES",0);sendBand(128,48);
 txt(10,9,mounted?MINT:GOLD,1,mounted?"microSD lista":"Sin microSD");sendBand(176,24);
 txt(10,12,MUTED,1,"Intercambio con Switch pendiente");sendBand(200,40);
}
static int pages(){
 int last=selected;
 for(int i=29;i>last;i--)if(box.state.slots[i].len){last=i;break;}
 return moving>=0?3:last/12+1;
}
static void grid(bool z){
 char b[72],summary[60]={};
 int p=z?int(page):selected/12,n=z?int((total+11)/12):pages();
 if(!n)n=1;
 if(z)snprintf(b,sizeof b,"Z-A  /  PA9     Caja %d/%d    %u archivos",p+1,n,total);
 else snprintf(b,sizeof b,"GBA  /  PK3   %s%d   Caja %d/%d    %d/30",bank?"SD":"IN",bank,p+1,n,occupied(box.state));
 txt(8,12,MINT,1,b);sendBand(0,32);
 bool has=z?pick>=0:box.state.slots[selected].len!=0;
 for(int row=0;row<3;row++){
  for(int col=0;col<4;col++){
   int i=row*4+col,k=p*12+i,x=col*56;
   bool focus=z?pick==i:k==selected;
   if(!z&&k>=30){txt(x+22,19,MUTED,1,"-");continue;}
   canvas.fillRoundRect(x+2,1,52,45,5,PANEL);
   if(focus)canvas.drawRoundRect(x+2,1,52,45,5,MINT);
   snprintf(b,sizeof b,"%02d",z?i+1:k+1);txt(x+5,4,MUTED,1,b);
   if(z){
    if(!*paths[i])continue;
    if(!read9(i)){txt(x+16,21,GOLD,1,"ERR");if(focus)strcpy(summary,"Revisar archivo");continue;}
    auto&v=files17::item.z;
    if(v.species<=386&&!v.form&&!v.egg)drawDex(x+12,11,v.species,v.shiny);
    else{
     snprintf(b,sizeof b,v.egg?"HUEVO":"#%04u",v.species);
     txt(x+9,19,FG,1,b);if(!v.egg){snprintf(b,sizeof b,"%.7s",v.label);txt(x+5,32,MUTED,1,b);}
    }
    if(v.shiny)txt(x+43,4,GOLD,1,"*");
    if(focus)snprintf(summary,sizeof summary,"%.12s  ID %u  Forma %u %s",v.label,v.species,v.form,v.shiny?"SHINY":"");
   }else{
    auto&r=box.state.slots[k];Pokemon m{};
    if(r.len&&!decode(r.pk,r.len,m)){
     icon(x+12,11,m,1,PANEL);if(m.shiny)txt(x+43,4,GOLD,1,"*");
     if(focus)snprintf(summary,sizeof summary,"%s %s",nameOf(m.species),m.shiny?"SHINY":"");
    }
   }
  }
  const char*act=row==0?"DETALLES":row==1?(z?"IMPORTAR":moving>=0?"CANCELAR":"MOVER"):(z?"ACTUALIZAR":"COPIAR");
  canvas.fillRoundRect(227,2,90,43,5,PANEL);
  txt(240,18,(has||row&&(z||moving>=0))?MINT:MUTED,1,act);
  sendBand(32+row*48,48);
 }
 const char*hint=z?(!available?"Revisa microSD":!total?"Banco vacio. Importa un PA9":*summary?summary:"Selecciona un Pokemon"):
 (*notice?notice:moving>=0?"Elige destino libre":*summary?summary:"Casilla libre");
 txt(7,7,FG,1,hint);sendBand(176,24);
 bottom14(p?"ANTERIOR":"","JUEGOS",p+1<n?"SIGUIENTE":"");
}
static void tap(int x,int y){
 if(linked15)return;
 int key=min(2,x/106);
 if(view==12){
  if(y<32||y>=176)return;
  notice[0]=0;moving=-1;
  switch((y-32)/48*2+(x>=160)){
   case 0:view=0;break;
   case 1:za(0);break;
   case 2:files17::open(false);break;
   case 3:view=9;break;
   case 4:scan14();view=5;break;
   case 5:view=2;break;
  }
  return;
 }
 if(view==14){if(y>=200&&key<2)za(page);return;}
 bool z=view==13;
 if(y>=200){
  if(key==1){view=12;moving=-1;notice[0]=0;return;}
  int p=(z?int(page):selected/12)+(key==0?-1:1);
  if(p<0)return;
  if(z){if(unsigned(p)*12<total)za(p);}
  else if(p<pages()){selected=p*12;notice[0]=0;}
  return;
 }
 if(y<32||y>=176)return;
 int row=(y-32)/48;
 if(x<224){
  int i=row*4+x/56;
  if(z){pick=*paths[i]?i:-1;return;}
  int k=selected/12*12+i;if(k>=30)return;
  notice[0]=0;
  if(moving>=0){relocate(k);if(moving>=0)return;}
  selected=k;return;
 }
 if(z){
  if(!row&&pick>=0){read9(pick);view=14;}
  if(row==1)files17::open(false);
  if(row==2)za(page);
  return;
 }
 if(moving>=0){if(row==1){moving=-1;notice[0]=0;}return;}
 if(!box.state.slots[selected].len)return;
 if(!row)view=1;
 if(row==1){moving=selected;notice[0]=0;}
 if(row==2&&mounted){target=bank?0:1;view=4;moveMode=confirming=false;notice[0]=0;}
}
}
