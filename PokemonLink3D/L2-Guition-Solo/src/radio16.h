#pragma once
#ifdef ESP_PLATFORM
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_heap_caps.h>
#endif
#include <atomic>
#include "metrics16.h"

namespace radio16 {
enum Phase {Idle,Running,Finished,Failed,Cancelled};
static Phase phase=Idle;
static Metrics stats;
static bool initialized=false,powered=false,registered=false;
static std::atomic<int> result{0};
static const char* step="";
static esp_err_t error=ESP_OK;
static char logLabel[50]="";
static uint32_t displayed=0;
static unsigned runId=0;
static uint32_t heap();
static unsigned probes=0;
static void probe(const char*data){
 size_t n=strlen(data);
 if(n!=72||strspn(data,"0123456789ABCDEF")!=n){Serial.printf("ERR PROBE\n");return;}
 if(phase==Running)++probes;
 Serial.printf("OK PROBE %s %u %u %u %u\n",data,runId,unsigned(phase==Running),unsigned(heap()),probes);
}
static bool detail=false;
static uint32_t heap(){return heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
static void completed(void*,esp_event_base_t,int32_t,void* arg){
 auto* e=static_cast<wifi_event_sta_scan_done_t*>(arg);
 result.store(e&&e->status==0?1:-1);
}
static void report(){
 Serial.printf("RADIO state=%s run=%u total=%u sample=%u rssi=%d ms=%lu gap_ms=%lu free_before=%lu min_sample=%lu free_after=%lu max_block=%lu cpu_mhz=%u error=%d\n",
  phase==Running?"SCAN":phase==Finished?"DONE":phase==Failed?"FAIL":phase==Cancelled?"STOP":"IDLE",
  runId,stats.visible,stats.used,stats.used?stats.strongest:0,(unsigned long)stats.elapsed,
  (unsigned long)stats.peakGap,(unsigned long)stats.before,(unsigned long)stats.low,
  (unsigned long)stats.after,(unsigned long)stats.largest,ESP.getCpuFreqMHz(),int(error));
 if(phase==Finished){
  Serial.print("CHANNELS");for(int i=0;i<14;i++)Serial.printf(" %d=%u",i+1,stats.channel[i]);
  Serial.println();
 }
}
static int peaks[16]={};
static unsigned samples=0;
static void finish(Phase target,const char* where="",esp_err_t code=ESP_OK){
 step=where;error=code;
 stats.sample(millis(),heap());
 if(registered){
  esp_err_t e=esp_event_handler_unregister(WIFI_EVENT,WIFI_EVENT_SCAN_DONE,completed);
  if(e==ESP_OK)registered=false;
  else{target=Failed;step="Evento";error=e;}
 }
 if(powered){
  if(target!=Finished)esp_wifi_scan_stop();
  esp_wifi_clear_ap_list();
  esp_err_t e=esp_wifi_stop();
  if(e==ESP_OK)powered=false;
  else{target=Failed;step="Apagado";error=e;}
 }
 if(initialized&&!powered){
  esp_err_t e=esp_wifi_deinit();
  if(e==ESP_OK)initialized=false;
  else{target=Failed;step="Liberar radio";error=e;}
 }
 stats.after=heap();
 stats.largest=heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 if(target==Finished){
  if(samples==16){memmove(peaks,peaks+1,15*sizeof(int));--samples;}
  peaks[samples++]=stats.used?stats.strongest:-128;
 }
 phase=target;report();
}
static void start(){
 if(phase==Running)return;
 if(initialized||powered||registered){finish(Failed,"Reinicia",ESP_ERR_INVALID_STATE);return;}
 probes=0;++runId;logLabel[0]=0;detail=false;
 stats.begin(millis(),heap());phase=Running;result.store(0);
 step="Eventos";error=ESP_OK;
 static bool eventLoopReady=false;
 if(!eventLoopReady){
  auto e=esp_event_loop_create_default();
  if(e!=ESP_OK&&e!=ESP_ERR_INVALID_STATE){finish(Failed,step,e);return;}
  eventLoopReady=true;
 }
 auto check=[](esp_err_t e,const char* at){
  if(e==ESP_OK)return true;
  finish(Failed,at,e);return false;
 };
 wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
 init.nvs_enable=0;
 if(!check(esp_wifi_init(&init),"Inicio"))return;
 initialized=true;
 if(!check(esp_wifi_set_storage(WIFI_STORAGE_RAM),"RAM")||
    !check(esp_wifi_set_mode(WIFI_MODE_STA),"Modo STA")||
    !check(esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_SCAN_DONE,completed,nullptr),"Evento"))return;
 registered=true;
 if(!check(esp_wifi_start(),"Encender"))return;
 powered=true;
 wifi_scan_config_t scan{};
 scan.scan_type=WIFI_SCAN_TYPE_PASSIVE;
 scan.scan_time.passive=180;
 scan.show_hidden=true;
 if(!check(esp_wifi_scan_start(&scan,false),"Escaneo"))return;
 stats.sample(millis(),heap());displayed=millis();
}
static void collect(){
 uint16_t n=0;
 auto e=esp_wifi_scan_get_ap_num(&n);
 if(e!=ESP_OK){finish(Failed,"Conteo",e);return;}
 stats.visible=n;
 if(n){
  if(n>64)n=64;
  auto* list=static_cast<wifi_ap_record_t*>(calloc(n,sizeof(wifi_ap_record_t)));
  if(!list){finish(Failed,"Muestra",ESP_ERR_NO_MEM);return;}
  stats.sample(millis(),heap());
  e=esp_wifi_scan_get_ap_records(&n,list);
  if(e==ESP_OK)for(int i=0;i<n;i++)stats.add(list[i].primary,list[i].rssi);
  free(list);
  if(e!=ESP_OK){finish(Failed,"Lectura",e);return;}
 }
 finish(Finished);
}
static void tick(){
 if(phase!=Running)return;
 auto now=millis();
 stats.sample(now,heap());
 int flag=result.exchange(0);
 if(flag==1)collect();
 else if(flag<0)finish(Failed,"Barrido",ESP_FAIL);
 else if(stats.expired(now))finish(Failed,"Tiempo",ESP_ERR_TIMEOUT);
 else if(now-displayed<250)return;
 displayed=now;
 if(view==9)drawBox();
}
static bool save(){
 if(phase!=Finished||!mounted)return false;
 if(!disk.exists("/PL16")&&!disk.mkdir("/PL16"))return false;
 char path[32],data[480];
 snprintf(path,sizeof path,"/PL16/%08lX.CSV",(unsigned long)esp_random());
 int len=snprintf(data,sizeof data,
  "run,ms,gap_ms,cpu_mhz,before_B,min_sample_B,after_B,largest_B,ap_total,sampled,rssi_dBm,ch1,ch2,ch3,ch4,ch5,ch6,ch7,ch8,ch9,ch10,ch11,ch12,ch13,ch14\n"
  "%u,%lu,%lu,%u,%lu,%lu,%lu,%lu,%u,%u,",runId,(unsigned long)stats.elapsed,
  (unsigned long)stats.peakGap,ESP.getCpuFreqMHz(),(unsigned long)stats.before,
  (unsigned long)stats.low,(unsigned long)stats.after,(unsigned long)stats.largest,stats.visible,stats.used);
 if(stats.used)len+=snprintf(data+len,sizeof(data)-len,"%d",stats.strongest);
 for(auto n:stats.channel)len+=snprintf(data+len,sizeof(data)-len,",%u",n);
 data[len++]='\n';
 FsFile f=disk.open(path,O_WRONLY|O_CREAT|O_EXCL);
 if(!f||f.write(data,len)!=size_t(len)||!f.sync()||!f.close())return false;
 char back[480];FsFile g=disk.open(path,O_RDONLY);
 if(!g||g.size()!=size_t(len)||g.read(back,len)!=len||memcmp(data,back,len))return false;
 snprintf(logLabel,sizeof logLabel,"Guardado %s",path);
 Serial.printf("OK RADIO FILE %s\n",path);return true;
}
static void draw(){
 static int previous=-1;
 int layout=2*int(phase)+int(detail);
 if(previous!=layout){invalidate();previous=layout;}
 char b[62];
 txt(8,9,MINT,2,"RADIO 2.4 GHz");
 txt(202,12,powered?GOLD:MUTED,1,powered?"RX PASIVA":"RADIO APAGADA");sendBand(0,32);
 if(phase==Running){
  snprintf(b,sizeof b,"Escucha   USB %u",probes);txt(10,8,FG,2,b);sendBand(32,42);
  canvas.fillRoundRect(10,8,298,11,5,PANEL);
  canvas.fillRoundRect(10+(stats.elapsed/6)%235,8,60,11,5,MINT);
  snprintf(b,sizeof b,"%lu ms   RAM libre %lu KiB",(unsigned long)stats.elapsed,(unsigned long)(heap()/1024));
  txt(10,29,MUTED,1,b);sendBand(74,42);
  txt(10,17,FG,1,"Sin asociarse a redes ni guardar nombres.");sendBand(116,42);
  txt(10,12,MUTED,1,"Puedes detener la prueba en cualquier momento.");sendBand(158,42);
  bottom14("VOLVER","EN CURSO","DETENER");return;
 }
 if(phase==Finished&&!detail){
  snprintf(b,sizeof b,"OK  %u AP   RAM %lu KiB  %lu ms  USB %u",stats.visible,(unsigned long)(stats.after/1024),(unsigned long)stats.elapsed,probes);
  txt(8,6,MINT,1,b);txt(8,26,FG,1,"AP / CANAL");
  if(stats.used)snprintf(b,sizeof b,"PICO %d dBm",stats.strongest);else strcpy(b,"SIN MUESTRAS");
  txt(169,26,GOLD,1,b);sendBand(32,42);
  for(int i=0;i<14;i++){
   int h=stats.bar(i);
   canvas.fillRect(7+i*10,2,7,39,PANEL);
   if(h)canvas.fillRect(7+i*10,41-h,7,h,MINT);
  }
  for(int i=0;i<16;i++){
   canvas.fillRect(169+i*9,2,6,39,PANEL);
   if(unsigned(i)<samples&&peaks[i]>-100){
    int h=(100+peaks[i])*39/100;if(h>39)h=39;if(!h)h=1;
    canvas.fillRect(169+i*9,41-h,6,h,GOLD);
   }
  }
  sendBand(74,46);
  txt(7,1,MUTED,1,"1    4    7    10    14");
  txt(169,1,MUTED,1,"-100 a 0 dBm / 16 tests");
  snprintf(b,sizeof b,"Min RAM %lu KiB   CPU %u MHz   Test %u",(unsigned long)(stats.low/1024),ESP.getCpuFreqMHz(),runId);
  txt(8,20,FG,1,b);sendBand(120,38);
 }else if(phase==Finished){
  const char* names[]={"RAM antes","RAM minima medida","RAM al finalizar","Bloque mayor al final"};
  uint32_t values[]={stats.before,stats.low,stats.after,stats.largest};
  for(int i=0;i<3;i++){
   int start=i*2;
   if(i<2)for(int j=0;j<2;j++){
    int n=start+j;txt(9,5+j*20,MUTED,1,names[n]);
    snprintf(b,sizeof b,"%lu B",(unsigned long)values[n]);txt(211,5+j*20,MINT,1,b);
   }else{
    snprintf(b,sizeof b,"CPU %u MHz   Pausa maxima %lu ms",ESP.getCpuFreqMHz(),(unsigned long)stats.peakGap);
    txt(9,7,FG,1,b);txt(9,25,MUTED,1,"Toca para volver a los canales");
   }
   sendBand(32+42*i,42);
  }
 }else{
  txt(9,9,phase==Failed?GOLD:FG,2,phase==Failed?"Error de radio":phase==Cancelled?"Prueba detenida":"Prueba autonoma");sendBand(32,42);
  if(phase==Failed)snprintf(b,sizeof b,"%s   %s",step,esp_err_to_name(error));
  else snprintf(b,sizeof b,"Escaneo Wi-Fi pasivo   |   Sin Mac");
  txt(9,12,FG,1,b);sendBand(74,42);
  snprintf(b,sizeof b,"CPU %u MHz     RAM libre %lu KiB",ESP.getCpuFreqMHz(),(unsigned long)(heap()/1024));
  txt(9,8,MINT,1,b);txt(9,26,MUTED,1,"Sin conexion a Internet ni intercambio.");sendBand(116,42);
 }
 canvas.fillRoundRect(6,3,308,33,5,PANEL);
 txt(15,16,phase==Finished?MINT:MUTED,1,phase==Finished?(*logLabel?logLabel:mounted?"GUARDAR INFORME CSV EN SD":"Sin SD. Resultados en pantalla"):"Pulsa INICIAR para medir la radio");
 sendBand(158,42);
 bottom14("VOLVER",phase==Finished?(detail?"CANALES":"MEMORIA"):"",phase==Finished?"REPETIR":"INICIAR");
}
static void tapRadio(int key,int y){
 if(y>=200&&key==0){
  if(phase==Running)finish(Cancelled);
  view=0;return;
 }
 if(y>=200&&key==2){
  if(phase==Running)finish(Cancelled);else start();
 }else if(phase==Finished){
  if(y>=158&&y<200){
   if(!mounted||!save())strcpy(logLabel,"Error al guardar. Revisa la SD");
  }else if(y>=32)detail=!detail;
 }
}
}
