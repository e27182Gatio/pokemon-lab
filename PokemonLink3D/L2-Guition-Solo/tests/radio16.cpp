// Device-independent test of the production controller with deterministic driver and SD doubles.
#include <cstdint>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fcntl.h>
using esp_err_t=int;
using esp_event_base_t=int;
enum {ESP_OK,ESP_ERR_INVALID_STATE,ESP_ERR_NO_MEM,ESP_FAIL,ESP_ERR_TIMEOUT,
 WIFI_EVENT,WIFI_EVENT_SCAN_DONE,WIFI_STORAGE_RAM,WIFI_MODE_STA,WIFI_SCAN_TYPE_PASSIVE,
 MALLOC_CAP_INTERNAL=1,MALLOC_CAP_8BIT=2};
struct wifi_init_config_t {int nvs_enable=1;};
#define WIFI_INIT_CONFIG_DEFAULT() {}
struct wifi_event_sta_scan_done_t{int status;};
struct wifi_scan_config_t{int scan_type; struct {int passive;}scan_time;bool show_hidden;};
struct wifi_ap_record_t{int primary,rssi;};
static uint32_t clockMs=0,available=180000;
uint32_t millis(){return clockMs;}
int heap_caps_get_free_size(int){return available;}
int heap_caps_get_largest_free_block(int){return 60000;}
const char* esp_err_to_name(int){return "error";}
static bool busy=false,driver=false,eventOn=false;
static int total=0,scanError=0;
static void (*notify)(void*,int,int32_t,void*)=nullptr;
int esp_event_loop_create_default(){return ESP_OK;}
int esp_event_handler_register(int,int,decltype(notify) fn,void*){assert(!eventOn);eventOn=true;notify=fn;return ESP_OK;}
int esp_event_handler_unregister(int,int,decltype(notify)){assert(eventOn);eventOn=false;return ESP_OK;}
int esp_wifi_init(wifi_init_config_t* c){assert(!c->nvs_enable&&!driver);driver=true;return ESP_OK;}
int esp_wifi_set_storage(int s){assert(s==WIFI_STORAGE_RAM);return ESP_OK;}
int esp_wifi_set_mode(int s){assert(s==WIFI_MODE_STA);return ESP_OK;}
int esp_wifi_start(){assert(driver);busy=true;available-=50000;return ESP_OK;}
int esp_wifi_stop(){assert(busy);busy=false;return ESP_OK;}
int esp_wifi_deinit(){assert(!busy&&driver);driver=false;available+=50000;return ESP_OK;}
int esp_wifi_scan_start(wifi_scan_config_t*c,bool block){
 assert(c->scan_type==WIFI_SCAN_TYPE_PASSIVE&&c->scan_time.passive==180&&!block);
 return scanError;
}
void esp_wifi_scan_stop(){}
void esp_wifi_clear_ap_list(){}
int esp_wifi_scan_get_ap_num(uint16_t*n){*n=total;return ESP_OK;}
int esp_wifi_scan_get_ap_records(uint16_t*n,wifi_ap_record_t*p){
 assert(*n<=64);for(unsigned i=0;i<*n;i++)p[i]={i%2?6:1,-40-int(i)};
 return ESP_OK;
}
int esp_random(){return 1234;}
static std::string store;
struct FsFile{
 bool ok; size_t size(){return store.size();}
 operator bool()const{return ok;}
 size_t write(const char*d,int n){store.assign(d,n);return n;}
 int read(char*d,int n){memcpy(d,store.data(),n);return n;}
 bool sync(){return true;}bool close(){return true;}
};
struct Disk {
 bool exists(const char*){return true;}
 bool mkdir(const char*){return true;}
 FsFile open(const char* p,int flags){
  assert(!strncmp(p,"/PL16/",6));
  return {!(flags&O_EXCL)||store.empty()};
 }
}disk;
struct {int getCpuFreqMHz(){return 240;}}ESP;
struct { template<class...A>void printf(const char*,A...){}
 void print(const char*){}void println(){} }Serial;
struct {template<class...A>void fillRoundRect(A...){}
 template<class...A>void fillRect(A...){} }canvas;
int MINT,FG,MUTED,GOLD,PANEL,view=9;
bool mounted=true;
void invalidate(){}
void txt(int,int,int,int,const char*){}
void sendBand(int y,int h){assert(h<=48&&y+h<=240);}
void bottom14(const char*,const char*,const char*){}
static void drawBox();
#include "radio16.h"
static void drawBox(){radio16::draw();}
static void done(int n,int status=0){
 total=n;clockMs+=1500;wifi_event_sta_scan_done_t ev{status};
 notify(nullptr,0,0,&ev);radio16::tick();
 assert(!busy&&!driver&&!eventOn);
}
int main(){
 using namespace radio16;
 draw();start();draw();assert(busy);
 probe("00");assert(!probes);
 probe(std::string(72,'B').c_str());assert(probes==1);
 done(100);probe(std::string(72,'0').c_str());assert(probes==1);
 assert(phase==Finished&&stats.used==64&&stats.visible==100);
 assert(stats.strongest==-40&&stats.channel[5]==32&&stats.bar(5)==39);
 assert(stats.before==stats.after&&stats.low==130000);
 tapRadio(1,220);draw();assert(detail);assert(save());
 auto original=store;
 assert(!save()&&store==original&&store.find("100,64,-40,32,")!=std::string::npos);
 start();done(0);assert(phase==Finished&&stats.used==0&&stats.bar(5)==0);
 start();tapRadio(2,208);assert(phase==Cancelled&&!busy&&!driver);
 start();done(0,1);assert(phase==Failed);
 clockMs=0xfffffff0;start();clockMs+=12000;tick();
 assert(phase==Failed&&error==ESP_ERR_TIMEOUT&&!busy&&!eventOn);
 scanError=ESP_FAIL;start();assert(phase==Failed&&!busy&&!driver);
 scanError=0;start();tapRadio(0,210);assert(view==0&&!busy&&!driver);
 assert(samples==2&&peaks[0]==-40&&peaks[1]==-128);
 for(int i=0;i<18;i++){start();done(10);draw();}
 assert(samples==16&&peaks[0]==-40&&peaks[15]==-40);
 puts("PASS V1.6 passive scan, statistics, bounded sample, CSV, duplicate, timeout, errors and cancellation");
}
