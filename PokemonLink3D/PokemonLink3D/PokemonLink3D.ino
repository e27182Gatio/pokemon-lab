#include <Arduino.h>
#include <TFT_eSPI.h>
#include <algorithm>
#include <math.h>
#include "mesh.h"
TFT_eSPI tft;
TFT_eSprite screen(&tft);
constexpr size_t NV=sizeof(verts)/sizeof(verts[0]), NF=sizeof(faces)/sizeof(faces[0]);
struct Point {float x,y,z; int sx,sy;};
struct Draw {float z; uint16_t i,color;};
Point pt[NV]; Draw queue3d[NF];
float yaw=.88f; bool talking=false, autoRotate=true, shiny=false, headOnly=false; unsigned long last=0; int fps=0;
uint16_t rgb(int r,int g,int b){return screen.color565(r,g,b);}
void renderHead(float a,float mouth,float blink,float bob){
 const float ca=cosf(a),sa=sinf(a),cp=.985f,sp=.17f;
 for(size_t i=0;i<NV;i++){
  Vertex v=verts[i]; if(v.jaw){float a=mouth*.30f,dy=v.y-.48f,dz=v.z+.35f;v.y=.48f+dy*cosf(a)-dz*sinf(a);v.z=-.35f+dy*sinf(a)+dz*cosf(a);}  v.y-=headOnly?.95f:.10f;
  float x=v.x*ca+v.z*sa,z=-v.x*sa+v.z*ca,y=v.y*cp-z*sp; z=v.y*sp+z*cp;
  float k=(headOnly?55.f:39.f)/(1.f-z*.085f); pt[i]={x,y,z,int(160+x*k),int(105-y*k+bob)};
 }
 size_t count=0;
 for(size_t i=0;i<NF;i++){
  const Face &f=faces[i];if(headOnly&&f.body)continue;Point a=pt[f.a],b=pt[f.b],c=pt[f.c];
  float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
  float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
  if(nz<=0)continue; float len=sqrtf(nx*nx+ny*ny+nz*nz);if(len<.00001f)continue;
  float light=.55f+.45f*fmaxf(0,(-.25f*nx+.55f*ny+.8f*nz)/len);
  int r=f.r,g=f.g,bcol=f.bcol;
  if(blink<.28f&&verts[f.a].blink){if(verts[f.a].blink==2){r=16;g=19;bcol=29;}else{r=28;g=177;bcol=215;}}
  if(shiny && bcol>150 && g>130 && r<70){r=55;g=200;bcol=157;}
  if(shiny && r==236 && g==64 && bcol==71){r=62;g=100;bcol=225;}
  queue3d[count++]={(a.z+b.z+c.z)/3,(uint16_t)i,rgb(r*light,g*light,bcol*light)};
 }
 std::sort(queue3d,queue3d+count,[](const Draw& a,const Draw& b){return a.z<b.z;});
 for(size_t j=0;j<count;j++){const Face& f=faces[queue3d[j].i];auto a=pt[f.a],b=pt[f.b],c=pt[f.c];screen.fillTriangle(a.sx,a.sy,b.sx,b.sy,c.sx,c.sy,queue3d[j].color);}
}
void panel(int x,int y,int w,int h){screen.fillRoundRect(x,y,w,h,3,rgb(21,27,67));screen.drawRoundRect(x,y,w,h,3,rgb(120,113,225));}
void label(const char* s,int x,int y,uint16_t c=TFT_WHITE){screen.setTextColor(c);screen.setTextSize(1);screen.setCursor(x,y);screen.print(s);}
void drawUI(){
 panel(2,2,316,17);label("POKEMON LINK PRO / 3D",8,7);screen.setCursor(255,7);screen.print(fps);screen.print(" FPS");
 const char* menu[]={"Hablar","Interactuar","Entrenar","Cuidar","Datos","Ajustes"};
 for(int i=0;i<6;i++){panel(3,30+i*25,74,21);label(menu[i],8,37+i*25);}
 panel(241,30,76,44);label("TOTODILE",246,36);label("Nv.15 Agua",246,48);label(shiny?"Shiny demo":"Alegre",246,60);
 panel(241,79,76,101);label("IV DEMO",246,84);const char* n[]={"PS","ATQ","DEF","AT.E","DE.E","VEL"};
 for(int i=0;i<6;i++){label(n[i],246,98+i*13);screen.fillRect(272,99+i*13,23,5,rgb(65,210,145));label("31",299,97+i*13);}
 panel(3,187,314,35);label(talking?"Totodile: Puedo hablar!":"Totodile: Hola, entrenador!",10,195);label("Que haremos hoy?",10,207);
 label("L/R giro | T voz | S shiny | A auto | H vista",4,229,rgb(180,180,235));
}
void setup(){
 Serial.begin(115200); tft.init();tft.setRotation(1);tft.fillScreen(TFT_BLACK);
 if(tft.width()!=320 || tft.height()!=240){Serial.println("Configura LCD 320x240 en TFT_eSPI");while(true)delay(1000);}
 screen.setColorDepth(16);if(!screen.createSprite(320,240)){Serial.println("No hay RAM para framebuffer. Activa PSRAM si existe.");while(true)delay(1000);}
 Serial.printf("Vertices: %u Triangulos: %u\n",(unsigned)NV,(unsigned)NF);
}
void loop(){
 while(Serial.available()){char c=Serial.read();if(c=='L'||c=='l'){autoRotate=false;yaw-=.20f;}if(c=='R'||c=='r'){autoRotate=false;yaw+=.20f;}if(c=='T'||c=='t')talking=!talking;if(c=='S'||c=='s')shiny=!shiny;if(c=='A'||c=='a')autoRotate=!autoRotate;if(c=='H'||c=='h')headOnly=!headOnly;}
 unsigned long now=millis();if(now-last<33)return; if(last)fps=1000/(now-last);last=now;float t=now/1000.f;if(autoRotate)yaw=.88f+sinf(t*.7f)*.55f;
 float phase=fmodf(t,4.1f),blink=phase>3.9f?fmaxf(.04f,fabsf(phase-4.f)*10.f):1.f;
 screen.fillSprite(rgb(15,13,43));screen.fillEllipse(160,headOnly?166:174,headOnly?39:30,5,rgb(50,34,99));
 renderHead(yaw,talking?.4f+.35f*sinf(t*15.f):.12f,blink,sinf(t*2.f)*1.5f);drawUI();screen.pushSprite(0,0);
}
