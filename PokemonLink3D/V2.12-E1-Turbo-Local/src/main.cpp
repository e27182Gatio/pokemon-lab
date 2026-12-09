#include "renderer.h"
#if defined(ARDUINO)
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <esp_heap_caps.h>
static constexpr int TFT_CS=10,TFT_DC=9,TFT_MOSI=11,TFT_SCK=12;
static Adafruit_ILI9341 tft(TFT_CS,TFT_DC);
static TurboRenderer renderer;
static uint16_t *colorBuffer=nullptr,*depthBuffer=nullptr;
static int bandRows=0;static bool smooth=true,shiny=false,automatic=true,partial=true,dirty=true;
static float yaw=.76f;static Rect previousBounds;
static uint32_t lastFrame=0,reportAt=0,frames=0,benchFrames=0,benchStart=0;
static uint64_t renderUs=0,transferUs=0,pixelsSent=0,benchRender=0,benchTransfer=0,benchPixels=0;
static bool benchmark=false;
// Test only a reserved PSRAM block, never overwrite live heap; release after checking.
static void testPsram(){
 const size_t n=64*1024;const uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
 if(!psramFound()||!ESP.getPsramSize()){Serial.println("PSRAM TEST: UNAVAILABLE | SRAM fallback active");return;}
 volatile uint32_t *p=(volatile uint32_t*)heap_caps_malloc(n,caps);
 if(!p){Serial.println("PSRAM TEST: ALLOCATION FAILED | SRAM fallback active");return;}
 uint32_t start=micros(),errors=0;
 for(uint32_t pattern=0;pattern<2;pattern++){
  for(size_t i=0;i<n/4;i++)p[i]=(uint32_t)i^(pattern?0xAAAAAAAAu:0x55555555u);
  for(size_t i=0;i<n/4;i++)if(p[i]!=((uint32_t)i^(pattern?0xAAAAAAAAu:0x55555555u)))errors++;
  delay(1);
 }
 heap_caps_free((void*)p);
 Serial.printf("PSRAM TEST: %s | 65536 B | errors=%lu | elapsed=%lu us\n",errors?"FAIL":"PASS",(unsigned long)errors,(unsigned long)(micros()-start));
}
static bool allocateBands(int rows){
 const size_t bytes=(size_t)W*rows*2;const uint32_t caps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT;
 colorBuffer=(uint16_t*)heap_caps_malloc(bytes,caps);depthBuffer=(uint16_t*)heap_caps_malloc(bytes,caps);
 if(colorBuffer&&depthBuffer){bandRows=rows;return true;}
 if(colorBuffer)heap_caps_free(colorBuffer);if(depthBuffer)heap_caps_free(depthBuffer);colorBuffer=depthBuffer=nullptr;return false;
}
static void info(){
 Serial.printf("Flash=%lu B | PSRAM=%lu B | SRAM libre=%lu B | bloque maximo=%lu B\n",(unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getPsramSize(),(unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
 Serial.printf("CPU firmware=%lu MHz | cores=%u | min SRAM=%lu B | PSRAM free=%lu B\n",(unsigned long)ESP.getCpuFreqMHz(),(unsigned)ESP.getChipCores(),(unsigned long)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getFreePsram());
 Serial.printf("TURBO SRAM only: buffers=%u B | rows=%d | workspace=%u B\n",(unsigned)(W*bandRows*4),bandRows,(unsigned)sizeof(TurboRenderer));
}
static void resetReport(){frames=0;renderUs=transferUs=pixelsSent=0;reportAt=millis();benchmark=false;}
static void menu(){Serial.println("g=Gouraud l=Low Poly s=Shiny a=auto +/-=giro r=reset p=parcial/completo f=cuadro i=memoria b=benchmark 45 cuadros t=PSRAM test h=ayuda");}
static void commands(){while(Serial.available()){
 int c=Serial.read();switch(c){
 case 'g':smooth=true;break;case 'l':smooth=false;break;case 's':shiny=!shiny;break;case 'a':automatic=!automatic;break;
 case '+':yaw+=.25f;break;case '-':yaw-=.25f;break;case 'r':yaw=.76f;break;case 'p':partial=!partial;break;case 'f':break;
 case 'i':info();continue;case 't':testPsram();resetReport();continue;case 'h':menu();continue;
 case 'b':resetReport();benchmark=true;benchFrames=0;benchRender=benchTransfer=benchPixels=0;benchStart=millis();yaw=.76f;automatic=true;dirty=true;Serial.printf("BENCH START 45 frames %s %s %s\n",partial?"Partial":"Full",smooth?"Gouraud":"LowPoly",shiny?"Shiny":"Normal");continue;
 default:continue;
 }dirty=true;resetReport();
}}
void setup(){
 Serial.begin(115200);delay(200);Serial.println("TURBO LOCAL BOOT");SPI.begin(TFT_SCK,-1,TFT_MOSI,TFT_CS);
 tft.begin();tft.setRotation(1);tft.fillScreen(BG);
 const int sizes[]={40,20,10};for(int rows:sizes)if(allocateBands(rows))break;
 if(!bandRows){Serial.println("ERROR SRAM allocation");tft.setCursor(10,20);tft.setTextColor(ILI9341_RED);tft.print("ERROR MEMORIA");return;}
 info();testPsram();menu();Serial.printf("TURBO LOCAL READY: %d vertices | %d triangles | %d normals\n",NV,NF,NG);lastFrame=micros();reportAt=millis();
}
void loop(){
 if(!bandRows){delay(250);return;}commands();if(!automatic&&!dirty){delay(20);return;}
 const uint32_t now=micros();float dt=(now-lastFrame)*1e-6f;lastFrame=now;if(dt>.1f)dt=.1f;
 if(automatic)yaw+=benchmark?.096f:dt*.96f;if(yaw>6.283185f||yaw< -6.283185f)yaw=fmodf(yaw,6.283185f);dirty=false;
 uint32_t t=micros();renderer.prepare(yaw,smooth,shiny);const Rect current=renderer.bounds();
 Rect region=partial?unite(previousBounds,current):Rect{0,0,W-1,H-1};uint64_t rUs=(uint32_t)(micros()-t),sUs=0;
 for(int y=region.y0;!region.empty()&&y<=region.y1;y+=bandRows){
  Rect strip{region.x0,y,region.x1,imin(region.y1,y+bandRows-1)};t=micros();renderer.band(strip,colorBuffer,depthBuffer);rUs+=(uint32_t)(micros()-t);
  t=micros();tft.startWrite();tft.setAddrWindow(strip.x0,strip.y0,strip.width(),strip.height());tft.writePixels(colorBuffer,(uint32_t)strip.width()*strip.height(),true,false);tft.endWrite();sUs+=(uint32_t)(micros()-t);
  delay(1);
 }
 previousBounds=current;uint32_t pixels=region.width()*region.height();
 renderUs+=rUs;transferUs+=sUs;pixelsSent+=pixels;frames++;
 if(benchmark){benchFrames++;benchRender+=rUs;benchTransfer+=sUs;benchPixels+=pixels;if(benchFrames==45){
  const uint32_t elapsed=millis()-benchStart;Serial.printf("BENCH 45 | FPS=%.2f | render=%.2f ms | TFT=%.2f ms | pixels/frame=%.0f | %s %s %s\n",elapsed?45000.0/elapsed:0.0,benchRender/45000.0,benchTransfer/45000.0,benchPixels/45.0,partial?"Partial":"Full",smooth?"Gouraud":"LowPoly",shiny?"Shiny":"Normal");benchmark=false;automatic=false;Serial.println("BENCH DONE | paused; a=resume");
 }}
 const uint32_t elapsed=millis()-reportAt;if(elapsed>=2000&&frames){
  Serial.printf("FPS=%.2f | render=%.2f ms | TFT=%.2f ms | pixels=%.0f | caras=%d | %s %s %s | SRAM=%lu B | PSRAM libre=%lu B\n",
   frames*1000.0/elapsed,renderUs/(1000.0*frames),transferUs/(1000.0*frames),pixelsSent/(double)frames,renderer.visibleCount(),smooth?"Gouraud":"LowPoly",shiny?"Shiny":"Normal",partial?"Partial":"Full",(unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getFreePsram());
  frames=0;renderUs=transferUs=pixelsSent=0;reportAt=millis();
 }delay(1);
}
#endif
