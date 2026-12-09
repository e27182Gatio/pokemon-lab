#include "renderer.h"
#if defined(ARDUINO)
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

static constexpr int TFT_CS=10,TFT_DC=9,TFT_MOSI=11,TFT_SCK=12;
static constexpr uint32_t SRAM_CAP=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
static constexpr uint32_t PSRAM_CAP=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
static Adafruit_ILI9341 tft(TFT_CS,TFT_DC);
static TurboRenderer renderer;
static TurboRenderer::BandPlan plan;
static uint16_t *indexStorage=nullptr;
struct Buffers {uint16_t *color=nullptr,*depth=nullptr;};
static Buffers slots[2];
static int bandRows=0,workerCore=-1;
static TaskHandle_t worker=nullptr;
static QueueHandle_t jobs=nullptr,results=nullptr;
struct Job {Rect region;int index;};
struct Result {uint32_t renderUs;};
static bool dualReady=false,dual=false,indexed=true,smooth=true,shiny=false,automatic=true,partial=true,dirty=true;
static float yaw=.76f;static Rect previousBounds;
static uint32_t previousTime=0,reportAt=0,frames=0;
struct Timings {uint32_t wall=0,prepare=0,mainRender=0,workerRender=0,spi=0,wait=0,pixels=0;};
struct Totals {
 uint64_t wall=0,prepare=0,mainRender=0,workerRender=0,spi=0,wait=0,pixels=0;uint32_t n=0;
 void add(const Timings &t){wall+=t.wall;prepare+=t.prepare;mainRender+=t.mainRender;workerRender+=t.workerRender;spi+=t.spi;wait+=t.wait;pixels+=t.pixels;n++;}
};
static Totals live,bench[2];static bool benchmark=false,compare=false,comparePending=false;static int benchPhase=0;
static bool beforeDual=false;
static void releaseBuffers(Buffers &b){if(b.color)heap_caps_free(b.color);if(b.depth)heap_caps_free(b.depth);b={};}
static bool alloc(Buffers &b,int rows){
 size_t bytes=(size_t)W*rows*2;b.color=(uint16_t*)heap_caps_malloc(bytes,SRAM_CAP|MALLOC_CAP_DMA);b.depth=(uint16_t*)heap_caps_malloc(bytes,SRAM_CAP);
 if(b.color&&b.depth)return true;releaseBuffers(b);return false;
}
static void testPsram(){
 const size_t n=64*1024;if(!psramFound()||!ESP.getPsramSize()){Serial.println("PSRAM TEST: UNAVAILABLE");return;}
 volatile uint32_t *p=(volatile uint32_t*)heap_caps_malloc(n,PSRAM_CAP);if(!p){Serial.println("PSRAM TEST: ALLOCATION FAILED");return;}
 uint32_t start=micros(),errors=0;
 for(uint32_t pattern=0;pattern<2;pattern++){for(size_t i=0;i<n/4;i++)p[i]=(uint32_t)i^(pattern?0xAAAAAAAAu:0x55555555u);
 for(size_t i=0;i<n/4;i++)if(p[i]!=((uint32_t)i^(pattern?0xAAAAAAAAu:0x55555555u)))errors++;delay(1);}
 heap_caps_free((void*)p);Serial.printf("PSRAM TEST: %s | 65536 B | errors=%lu | elapsed=%lu us\n",errors?"FAIL":"PASS",(unsigned long)errors,(unsigned long)(micros()-start));
}
// Only this task owns slot 1 while rendering; main owns TFT and slot 0.
// Queue copies descriptors; renderer/plan immutable until the result is received.
static void renderWorker(void*){
 Job job;for(;;){if(xQueueReceive(jobs,&job,portMAX_DELAY)==pdTRUE){
  uint32_t t=micros();renderer.band(job.region,slots[1].color,slots[1].depth,&plan,job.index);
  Result result{(uint32_t)(micros()-t)};xQueueSend(results,&result,portMAX_DELAY);
 }}
}
static void startWorker(){
 if(ESP.getChipCores()<2||!alloc(slots[1],bandRows))return;
 jobs=xQueueCreate(1,sizeof(Job));results=xQueueCreate(1,sizeof(Result));workerCore=1-xPortGetCoreID();
 if(jobs&&results&&xTaskCreatePinnedToCore(renderWorker,"pl3d-render",4096,nullptr,1,&worker,workerCore)==pdPASS){dualReady=true;dual=true;return;}
 if(jobs)vQueueDelete(jobs);if(results)vQueueDelete(results);jobs=results=nullptr;releaseBuffers(slots[1]);workerCore=-1;
}
static void info(){
 Serial.printf("CPU=%lu MHz | cores=%u | loop core=%d | worker core=%d | dual=%s\n",(unsigned long)ESP.getCpuFreqMHz(),(unsigned)ESP.getChipCores(),xPortGetCoreID(),workerCore,dualReady?"READY":"UNAVAILABLE");
 Serial.printf("Flash=%lu B | PSRAM=%lu B | SRAM libre=%lu B | min SRAM=%lu B | max block=%lu B | PSRAM libre=%lu B\n",(unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getPsramSize(),(unsigned long)heap_caps_get_free_size(SRAM_CAP),(unsigned long)heap_caps_get_minimum_free_size(SRAM_CAP),(unsigned long)heap_caps_get_largest_free_block(SRAM_CAP),(unsigned long)ESP.getFreePsram());
 Serial.printf("BUFFERS=%u B | rows=%d | workspace=%u B | PSRAM index=%u B | index=%s\n",(unsigned)(W*bandRows*4*(dualReady?2:1)),bandRows,(unsigned)sizeof(TurboRenderer),(unsigned)(indexStorage?TurboRenderer::INDEX_BYTES:0),indexed&&indexStorage?"ON":"OFF");
}
static const char* mode(){return dual?"Dual":"Mono";}
static void menu(){Serial.println("b=45 cuadros | c=45 Mono + 45 Dual | m=Mono/Dual | k=index ON/OFF | a=rotacion | f=cuadro | p=parcial/completo | g/l=calidad | s=shiny | +/-=giro | r=reset | i=memoria | t=PSRAM | h=ayuda");}
static void resetLive(){live={};reportAt=millis();}
static void cancelBench(){benchmark=compare=comparePending=false;resetLive();}
static void startBench(bool both){
 cancelBench();if(both&&!dualReady){Serial.println("COMPARE unavailable: no worker");return;}
 compare=both;beforeDual=dual;benchPhase=0;bench[0]={};bench[1]={};if(both)dual=false;benchmark=true;automatic=true;dirty=true;
 yaw=.76f;previousBounds={};tft.fillScreen(BG);
 Serial.printf("BENCH START %s | %s %s %s | index=%s\n",mode(),smooth?"Gouraud":"LowPoly",shiny?"Shiny":"Normal",partial?"Partial":"Full",indexed&&indexStorage?"ON":"OFF");
}
static void commands(){while(Serial.available()){
 int c=Serial.read();switch(c){
 case 'i':info();continue;case 'h':menu();continue;case 't':cancelBench();testPsram();continue;
 case 'b':startBench(false);continue;case 'c':startBench(true);continue;
 case 'm':if(!dualReady){Serial.println("Mono only");continue;}cancelBench();dual=!dual;break;
 case 'k':cancelBench();indexed=!indexed;break;case 'g':cancelBench();smooth=true;break;case 'l':cancelBench();smooth=false;break;
 case 's':cancelBench();shiny=!shiny;break;case 'a':cancelBench();automatic=!automatic;previousTime=micros();break;
 case '+':cancelBench();yaw+=.25f;break;case '-':cancelBench();yaw-=.25f;break;case 'r':cancelBench();yaw=.76f;break;
 case 'p':cancelBench();partial=!partial;break;case 'f':cancelBench();break;default:continue;
 }dirty=true;
}}
static void sendStrip(Rect r,Buffers &b,Timings &t){
 uint32_t start=micros();tft.startWrite();tft.setAddrWindow(r.x0,r.y0,r.width(),r.height());tft.writePixels(b.color,(uint32_t)r.width()*r.height(),true,false);tft.endWrite();t.spi+=(uint32_t)(micros()-start);
}
static Timings draw(){
 Timings t;uint32_t frameStart=micros();renderer.prepare(yaw,smooth,shiny);Rect current=renderer.bounds();
 Rect region=partial?unite(previousBounds,current):Rect{0,0,W-1,H-1};
 renderer.buildPlan(plan,region,bandRows,indexed?indexStorage:nullptr);t.prepare=(uint32_t)(micros()-frameStart);
 int n=region.empty()?0:(region.height()+bandRows-1)/bandRows;
 auto strip=[&](int j){int y=region.y0+j*bandRows;return Rect{region.x0,y,region.x1,imin(region.y1,y+bandRows-1)};};
 for(int j=0;j<n;){
  Rect a=strip(j);bool pair=dual&&dualReady&&j+1<n;Job job{};
  if(pair){job={strip(j+1),j+1};xQueueSend(jobs,&job,portMAX_DELAY);}
  uint32_t start=micros();renderer.band(a,slots[0].color,slots[0].depth,&plan,j);t.mainRender+=(uint32_t)(micros()-start);
  sendStrip(a,slots[0],t);
  if(pair){Result result{};start=micros();xQueueReceive(results,&result,portMAX_DELAY);t.wait+=(uint32_t)(micros()-start);t.workerRender+=result.renderUs;sendStrip(job.region,slots[1],t);j+=2;}else j++;
  delay(1);
 }
 previousBounds=current;t.pixels=region.width()*region.height();t.wall=(uint32_t)(micros()-frameStart);return t;
}
static void printStats(const char* label,const Totals &x){
 if(!x.n)return;double k=1000.0*x.n;
 Serial.printf("%s | %s | FPS=%.2f | wall=%.2f ms | prep=%.2f ms | main=%.2f ms | worker=%.2f ms | TFT=%.2f ms | wait=%.2f ms | pixels/frame=%.0f | %s %s %s | index=%s | SRAM=%lu B\n",label,mode(),x.wall?1000000.0*x.n/x.wall:0.0,x.wall/k,x.prepare/k,x.mainRender/k,x.workerRender/k,x.spi/k,x.wait/k,x.pixels/(double)x.n,smooth?"Gouraud":"LowPoly",shiny?"Shiny":"Normal",partial?"Partial":"Full",indexed&&indexStorage?"ON":"OFF",(unsigned long)heap_caps_get_free_size(SRAM_CAP));
}
void setup(){
 Serial.begin(115200);delay(200);Serial.println("TURBO LOCAL V2 BOOT");
 SPI.begin(TFT_SCK,-1,TFT_MOSI,TFT_CS);tft.begin();tft.setRotation(1);tft.fillScreen(BG);
 const int sizes[]={40,20,10};for(int rows:sizes)if(alloc(slots[0],rows)){bandRows=rows;break;}
 if(!bandRows){Serial.println("ERROR SRAM allocation");return;}
 testPsram();if(psramFound())indexStorage=(uint16_t*)heap_caps_malloc(TurboRenderer::INDEX_BYTES,PSRAM_CAP);
 startWorker();info();menu();Serial.printf("TURBO LOCAL V2 READY: %d vertices | %d triangles | %d normals\n",NV,NF,NG);
 previousTime=micros();resetLive();
}
void loop(){
 if(!bandRows){delay(250);return;}commands();
 if(comparePending){comparePending=false;benchPhase=1;dual=true;yaw=.76f;previousBounds={};tft.fillScreen(BG);Serial.println("BENCH START Dual");}
 if(!automatic&&!dirty){previousTime=micros();delay(20);return;}
 uint32_t now=micros();float dt=(uint32_t)(now-previousTime)*1e-6f;previousTime=now;if(dt>.25f)dt=.25f;
 if(benchmark)yaw=.76f+bench[benchPhase].n*.096f;
 else if(automatic)yaw+=dt*.96f;
 if(yaw>6.283185f||yaw< -6.283185f)yaw=fmodf(yaw,6.283185f);dirty=false;
 Timings t=draw();live.add(t);
 if(benchmark){Totals &x=bench[benchPhase];x.add(t);if(x.n==45){
  printStats("BENCH 45",x);
  if(compare&&benchPhase==0){comparePending=true;}
  else {if(compare){double ratio=bench[1].wall?(double)bench[0].wall/bench[1].wall:0;Serial.printf("COMPARE 45+45 | Mono/Dual speedup=%.3fx\n",ratio);dual=beforeDual;}
   benchmark=compare=false;automatic=false;Serial.println("BENCH DONE | paused; a=resume");}
 }}
 if(millis()-reportAt>=2000){printStats("LIVE",live);resetLive();}
 delay(1);
}
#endif
