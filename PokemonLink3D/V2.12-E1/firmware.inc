#if defined(ARDUINO)
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <esp_heap_caps.h>
static constexpr int TFT_CS=10,TFT_DC=9,TFT_MOSI=11,TFT_SCK=12;
static Adafruit_ILI9341 tft(TFT_CS,TFT_DC);
static Renderer renderer;
static uint16_t *colorBuffer=nullptr,*depthBuffer=nullptr;
static int bandRows=0;static bool inPsram=false;
static bool smooth=true,shiny=false,automatic=true;
static float yaw=.76f;static uint32_t previous=0,reportAt=0,frames=0;
static uint64_t renderUs=0,transferUs=0;
static bool allocateBands(int rows,uint32_t caps){
 const size_t bytes=(size_t)W*rows*sizeof(uint16_t);
 colorBuffer=(uint16_t*)heap_caps_malloc(bytes,caps);
 depthBuffer=(uint16_t*)heap_caps_malloc(bytes,caps);
 if(colorBuffer&&depthBuffer){bandRows=rows;return true;}
 if(colorBuffer)heap_caps_free(colorBuffer);if(depthBuffer)heap_caps_free(depthBuffer);
 colorBuffer=depthBuffer=nullptr;return false;
}
static void info(){
 Serial.printf("Flash=%lu B | PSRAM=%lu B | libre PSRAM=%lu B | SRAM interna libre=%lu B\n",
 (unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getPsramSize(),(unsigned long)ESP.getFreePsram(),
 (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
 Serial.printf("RGB565 + Z16: %u B | franja=%d | ubicacion=%s | workspace=%u B\n",
 (unsigned)(2*W*bandRows*sizeof(uint16_t)),bandRows,inPsram?"PSRAM":"SRAM",(unsigned)sizeof(Renderer));
}
static void menu(){
 Serial.println("Comandos: g=Gouraud, l=Low Poly, s=Normal/Shiny, a=auto, r=reset, +/-=giro, i=memoria");
}
static void commands(){
 while(Serial.available()){
  switch(Serial.read()){
   case 'g':smooth=true;break;case 'l':smooth=false;break;
   case 's':shiny=!shiny;break;case 'a':automatic=!automatic;break;
   case 'r':yaw=.76f;break;case '+':yaw+=.25f;break;case '-':yaw-=.25f;break;case 'i':info();break;
   case 'h':menu();break;default:break;
  }
 }
}
void setup(){
 Serial.begin(115200);SPI.begin(TFT_SCK,-1,TFT_MOSI,TFT_CS);
 tft.begin();tft.setRotation(1);tft.fillScreen(ILI9341_BLACK);
 tft.setTextColor(ILI9341_CYAN);tft.setTextSize(2);tft.setCursor(10,10);tft.println("Pokemon Link 3D E1");
 if(psramFound())inPsram=allocateBands(H,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(!inPsram){const int choices[]={40,20,10};for(int rows:choices)if(allocateBands(rows,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))break;}
 if(!bandRows){tft.setCursor(10,40);tft.setTextColor(ILI9341_RED);tft.println("ERROR MEMORIA");Serial.println("ERROR: sin memoria para RGB565/Z16");return;}
 info();menu();Serial.printf("E1 READY: %d vertices, %d triangulos, %d grupos de normales\n",NV,NF,NG);
 previous=micros();reportAt=millis();
}
void loop(){
 if(!bandRows){delay(250);return;}
 commands();const uint32_t now=micros();float dt=(now-previous)*1e-6f;previous=now;if(dt>.1f)dt=.1f;
 if(automatic)yaw+=dt*.96f;if(yaw>6.283185f||yaw< -6.283185f)yaw=fmodf(yaw,6.283185f);
 uint32_t t=micros();renderer.prepare(yaw,smooth,shiny);renderUs+=(uint32_t)(micros()-t);
 for(int y=0;y<H;y+=bandRows){const int rows=(H-y<bandRows)?H-y:bandRows;
  t=micros();renderer.band(y,rows,colorBuffer,depthBuffer);renderUs+=(uint32_t)(micros()-t);
  t=micros();tft.drawRGBBitmap(0,y,colorBuffer,W,rows);transferUs+=(uint32_t)(micros()-t);
 }
 frames++;
 const uint32_t elapsed=millis()-reportAt;
 if(elapsed>=2000&&frames){Serial.printf("FPS=%.2f | render=%.2f ms | TFT=%.2f ms | %s | %s | SRAM=%lu B | PSRAM libre=%lu B\n",
  frames*1000.0/elapsed,renderUs/(1000.0*frames),transferUs/(1000.0*frames),
  smooth?"Gouraud":"Low Poly",shiny?"Shiny":"Normal",(unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned long)ESP.getFreePsram());
  frames=0;renderUs=transferUs=0;reportAt=millis();
 }
 delay(1);
}
#endif
