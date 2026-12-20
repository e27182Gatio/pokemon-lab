// Read-only scan. Do not switch the active bank or change the transfer target.
static Directory14 directory14;
static int number14=0,offset14=0;
static bool rare14=false;
static void scan14(){
 auto& d=directory14;d.clear();
 d.add(0,bank?internal:box.state,dex);
 if(!mounted)return;
 for(int n=1;n<=8;n++){
  int a=readImage(n,0,candidate),b=readImage(n,1,scratch);
  if(a<0||b<0)continue;
  if(a==0&&b==0)candidate=State{};
  d.add(n,(b&&(!a||scratch.revision>candidate.revision))?scratch:candidate,dex);
  yield();
 }
}
static void bottom14(const char* left,const char* middle,const char* right){
 const char* labels[]={left,middle,right};
 for(int i=0;i<3;i++){
  canvas.fillRoundRect(2+106*i,2,102,36,6,PANEL);
  txt(i*106+53-3*strlen(labels[i]),16,i==2?GOLD:MINT,1,labels[i]);
 }
 sendBand(200,40);
}
static void results14(){
 directory14.filter(number14,rare14);offset14=0;view=6;
}
static void draw14(){
 auto& d=directory14;char b[60];
 if(view==5){
  snprintf(b,sizeof b,"CAJAS  %d",d.count);txt(7,8,MINT,2,b);
  snprintf(b,sizeof b,"DEX %d/386   * %d",d.unique,d.stars);txt(182,12,GOLD,1,b);
  sendBand(0,32);
  for(int row=0;row<3;row++){
   for(int c=0;c<3;c++){
    int n=row*3+c,x=c*106;
    canvas.fillRoundRect(x+3,1,101,45,5,PANEL);
    if(n==bank)canvas.drawRoundRect(x+3,1,101,45,5,MINT);
    snprintf(b,sizeof b,"%s%d",n?"SD":"IN",n);txt(x+12,7,d.readable[n]?FG:MUTED,2,b);
    if(d.readable[n]){
     snprintf(b,sizeof b,"*%d",d.rare[n]);txt(x+67,10,GOLD,1,b);
     snprintf(b,sizeof b,"%02d/30",d.used[n]);txt(x+12,29,MUTED,1,b);
     canvas.fillRect(x+51,30,42,5,BG);canvas.fillRect(x+51,30,d.used[n]*42/30,5,MINT);
    }else txt(x+12,29,GOLD,1,mounted?"REVISAR":"SIN SD");
   }
   sendBand(32+48*row,48);
  }
  txt(8,7,MUTED,1,"Toca una caja  |  * shiny  |  Solo cajas legibles");sendBand(176,24);
  bottom14("VOLVER","BUSCAR #","SHINY");return;
 }
 if(view==7){
  snprintf(b,sizeof b,"DEX #%03d",number14);txt(8,8,MINT,2,b);
  txt(148,12,GOLD,1,number14?species_names[number14]:"0 = todas las especies");sendBand(0,32);
  for(int row=0;row<4;row++){
   for(int c=0;c<3;c++){
    int i=3*row+c;
    canvas.fillRoundRect(3+106*c,2,100,38,5,PANEL);
    snprintf(b,sizeof b,"%d",(i+1)%10);
    if(i==9||i==11)txt(31+106*c,16,MUTED,1,i==9?"LIMPIAR":"BORRAR");
    else txt(47+106*c,13,FG,2,b);
   }
   sendBand(32+42*row,42);
  }
  bottom14("CAJAS",rare14?"SOLO SHINY":"TODOS","BUSCAR");return;
 }
 snprintf(b,sizeof b,"%s  %d",rare14?"SHINY":"RESULTADOS",d.found);
 txt(6,9,MINT,2,b);snprintf(b,sizeof b,"%d / %d",offset14/4+1,max(1,(d.found+3)/4));
 txt(253,12,MUTED,1,b);sendBand(0,32);
 for(int j=0;j<4;j++){
  if(offset14+j<d.found){
   auto e=d.rows[d.matches[offset14+j]];
   canvas.fillRoundRect(3,1,314,39,5,PANEL);
   snprintf(b,sizeof b,"%s%d / %02d",e.bank?"SD":"IN",e.bank,e.slot+1);
   txt(11,9,MINT,1,b);snprintf(b,sizeof b,"#%03d",e.number());txt(11,23,MUTED,1,b);
   txt(82,13,e.shiny()?GOLD:FG,2,species_names[e.number()]);
   if(e.shiny())txt(293,12,GOLD,2,"*");
  }else if(!d.found&&!j)txt(10,16,FG,1,"Sin resultados en las cajas legibles");
  sendBand(32+42*j,42);
 }
 bottom14("CAJAS","ANTERIOR","SIGUIENTE");
}
static void tap14(int x,int y){
 int k=min(2,x/106);auto& d=directory14;
 if(y<32)return;
 if(view==5){
  if(y>=200){
   number14=0;rare14=k==2;
   if(!k)view=0;else if(k==1)view=7;else results14();
  }else if(y<176){
   int n=3*((y-32)/48)+k;
   if(d.readable[n]&&switchBox(n)){selected=0;view=0;}
  }
 }else if(view==7){
  if(y>=200){if(!k)view=5;else if(k==1)rare14=!rare14;else results14();}
  else{
   int i=(y-32)/42*3+k;
   if(i==9)number14=0;else if(i==11)number14/=10;
   else {int v=number14*10+(i+1)%10;if(v<=386)number14=v;}
  }
 }else if(y>=200){
  if(!k)view=5;else if(k==1)offset14=max(0,offset14-4);
  else if(offset14+4<d.found)offset14+=4;
 }else{
  int i=offset14+(y-32)/42;if(i>=d.found)return;
  auto e=d.rows[d.matches[i]];view=0;
  if(switchBox(e.bank)){
   selected=e.slot;auto&r=box.state.slots[selected];
   if(r.len&&crc32(r.pk,r.len)==e.crc){view=1;return;}
  }
  strcpy(notice,"Cambios en caja. Repite la busqueda");
 }
}
static void report14(int number,bool shiny,bool summary){
 Directory14& d=directory14;scan14();
 if(summary){
  for(int i=0;i<9;i++)Serial.printf("BOX %d available=%d count=%d shiny=%d\n",i,d.readable[i],d.used[i],d.rare[i]);
  Serial.printf("OK BOXES count=%d species=%d shiny=%d\n",d.count,d.unique,d.stars);return;
 }
 d.filter(number,shiny);
 for(int i=0;i<d.found;i++){
  auto e=d.rows[d.matches[i]];
  Serial.printf("MATCH bank=%d slot=%d dex=%d name=%s shiny=%d crc=%08lX\n",e.bank,e.slot+1,e.number(),species_names[e.number()],e.shiny(),(unsigned long)e.crc);
 }
 Serial.printf("OK FIND count=%d\n",d.found);
}
