#pragma once
namespace wifi23 {
static bool on=false, initialized=false;
static esp_netif_t *iface=nullptr;
static int fd=-1;
static char name[24],key[17];
static files17::Item offer;
static uint32_t last,low,count,review,refresh;
static const char* state="LISTO";
static void draw(){
 char b[52];
 txt(10,10,MINT,2,"CRYSTAL WI-FI");sendBand(0,40);
 txt(10,10,FG,2,on?name:"ERROR DE RED");sendBand(40,40);
 txt(10,10,GOLD,2,on?key:"Cierra y reintenta");sendBand(80,40);
 snprintf(b,sizeof b,"PA9 %08lX   %s",(unsigned long)offer.raw,state);
 txt(10,12,FG,1,offer.size?b:"Solo recepcion PA9");
 if(!offer.size)txt(165,12,GOLD,1,state);
 sendBand(120,40);
 snprintf(b,sizeof b,"Paquetes %lu   RAM min %lu B",(unsigned long)count,(unsigned long)low);
 txt(10,6,MINT,1,b);txt(10,23,MUTED,1,"192.168.4.1   Cierre tras 5 min sin uso");sendBand(160,40);
 bottom14("CERRAR","","");
}
static void stop(){
 if(fd>=0)lwip_close(fd);
 fd=-1;
 if(initialized){esp_wifi_stop();esp_wifi_deinit();}
 if(iface)esp_netif_destroy_default_wifi(iface);
 iface=nullptr;initialized=on=false;
 memset(key,0,sizeof key);offer.size=0;view=12;
}
static bool setupAP(){
 auto e=esp_netif_init();if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE)return false;
 e=esp_event_loop_create_default();if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE)return false;
 iface=esp_netif_create_default_wifi_ap();if(!iface)return false;
 wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();cfg.nvs_enable=0;
 if(esp_wifi_init(&cfg)!=ESP_OK)return false;
 initialized=true;
 if(esp_wifi_set_storage(WIFI_STORAGE_RAM)||esp_wifi_set_mode(WIFI_MODE_AP))return false;
 snprintf(name,sizeof name,"Crystal-%04X",unsigned(esp_random()&65535));
 snprintf(key,sizeof key,"%08X%08X",unsigned(esp_random()),unsigned(esp_random()));
 wifi_config_t ap={};
 memcpy(ap.ap.ssid,name,strlen(name));ap.ap.ssid_len=strlen(name);
 memcpy(ap.ap.password,key,16);ap.ap.authmode=WIFI_AUTH_WPA2_PSK;
 ap.ap.channel=6;ap.ap.max_connection=1;
 if(esp_wifi_set_config(WIFI_IF_AP,&ap)||esp_wifi_start())return false;
 fd=lwip_socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
 sockaddr_in addr={};addr.sin_family=AF_INET;addr.sin_port=htons(42323);
 return fd>=0&&lwip_bind(fd,(sockaddr*)&addr,sizeof addr)==0;
}
static void start(){
 if(active||linked15||usb18::busy||radio16::phase==radio16::Running)return;
 offer.size=0;
 if(view==17){
  if(!lib19::read9(lib19::pick)||files17::item.raw!=crystal::mon.crc)return;
  offer=files17::item;
 }
 review=count=0;state="LISTO";moving=-1;
 if(!setupAP())stop();else on=true;
 low=radio16::heap();refresh=last=millis();view=20;
}
static void resume(){
 if(on&&view==19){view=20;state=bridge21::result;last=millis();}
}
static bool sign23(uint8_t*p,int n,uint8_t*out){
 auto md=mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
 return md&&mbedtls_md_hmac(md,(uint8_t*)key,16,p,n,out)==0;
}
static uint8_t data[420],reply[420];
static void tick(uint32_t now){
 if(!on)return;
 if(view==19){resume();drawBox();return;}
 if(now-last>=300000&&view==20){stop();drawBox();return;}
 auto h=radio16::heap();if(h<low)low=h;
 if(view==20&&now-refresh>=1000){refresh=now;drawBox();}
 sockaddr_in from={};socklen_t len=sizeof from;
 int n=lwip_recvfrom(fd,data,sizeof data,MSG_DONTWAIT,(sockaddr*)&from,&len);
 if(n<44||n>388||memcmp(data,"C23",3))return;
 n-=32;uint8_t mac[32],diff=0;
 if(!sign23(data,n,mac))return;
 for(int i=0;i<32;i++)diff|=mac[i]^data[n+i];
 if(diff)return;
 uint32_t id,sum;memcpy(&id,data+4,4);memcpy(&sum,data+8,4);
 if(!id||crc32(data+12,n-12)!=sum)return;
 ++count;last=now;
 const char*status="INVALID";int size=0;
 char op=data[3];
 if(op=='P'&&n==12)status="READY";
 else if(op=='G'&&n==12){
  status=offer.size?"DATA":"EMPTY";size=offer.size;memcpy(reply+36,offer.bytes,size);
 }else if(op=='E'&&offer.size&&n==12+offer.size&&!memcmp(data+12,offer.bytes,offer.size))status="MATCH";
 else if((op=='S'||op=='U')&&review==id)status=bridge21::result;
 else if(op=='S')status="UNKNOWN";
 else if(op=='U'&&(n==340||n==356)){
  if(view==18)status="BUSY";
  else{
   files17::Item in;in.type=files17::Pa9;in.size=n-12;memcpy(in.bytes,data+12,in.size);
   if(!in.check()&&in.raw==sum){
    review=id;bridge21::pending=files17::item=in;
    crystal::selectTrade=false;crystal::screen=crystal::anim=crystal::bounce=0;crystal::rear=false;
    crystal::select(true,true);view=18;bridge21::started=millis();
    status=bridge21::result="PENDING";drawBox();
   }
  }
 }
 memcpy(reply,data,8);reply[0]='R';
 sum=crc32(reply+36,size);memcpy(reply+8,&sum,4);
 memcpy(reply+12,&low,4);memcpy(reply+16,&count,4);
 memset(reply+20,0,16);strncpy((char*)reply+20,status,15);
 if(sign23(reply,36+size,reply+36+size))lwip_sendto(fd,reply,68+size,0,(sockaddr*)&from,len);
}
}
