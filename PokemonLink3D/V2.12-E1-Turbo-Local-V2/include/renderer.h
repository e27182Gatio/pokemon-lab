#pragma once
#include "totodile_model.h"
// E1 Turbo: Q4 screen coordinates, integer edge tests and Q8 depth/light gradients.
// Projection and lighting stay floating point per vertex/normal, never per pixel.
static constexpr int W=320,H=240;
static constexpr uint16_t BG=0x10A4;
struct Rect {
 int x0=0,y0=0,x1=-1,y1=-1;
 bool empty()const{return x0>x1||y0>y1;}
 int width()const{return empty()?0:x1-x0+1;}
 int height()const{return empty()?0:y1-y0+1;}
};
static Rect unite(Rect a,Rect b){
 if(a.empty())return b;if(b.empty())return a;
 return {a.x0<b.x0?a.x0:b.x0,a.y0<b.y0?a.y0:b.y0,a.x1>b.x1?a.x1:b.x1,a.y1>b.y1?a.y1:b.y1};
}
static int imin(int a,int b){return a<b?a:b;}
static int imax(int a,int b){return a>b?a:b;}
static int clipi(int a,int l,int h){return imin(imax(a,l),h);}
static int ceil16(int a){return a>=0?(a+15)/16:a/16;}
static int floor16(int a){return a>=0?a/16:(a-15)/16;}
struct P4 {int16_t x,y;uint16_t q;};
struct FaceBox {uint16_t id;int16_t x0,y0,x1,y1;};
class TurboRenderer {
 P4 points[NV];FaceBox visible[NF];int count_=0;Rect bounds_;
 uint8_t shades[NG>NF?NG:NF];
 uint16_t colors[10][64];int lastPalette=-1;
 bool smooth_=true;
 static float pos(float x){return x>0?x:0;}
 static uint8_t shade(float x){return (uint8_t)clipi((int)(x*55.f+.5f),0,63);}
 static float light(float x,float y,float z,bool smooth){
  float k=pos(-.251f*x+.552f*y+.795f*z);
  if(!smooth)return .58f+.42f*k;
  float a=.43f+.52f*k+.15f*pos(.871f*x+.218f*y+.438f*z)+.09f*pos(.225f*y-.974f*z);
  return a<1.12f?a:1.12f;
 }
 static void rotate(const Vec16 &v,float inv,float ca,float sa,float cp,float sp,float &x,float &y,float &z){
  float a=v.x*inv,b=v.y*inv,c=v.z*inv;x=a*ca+c*sa;float zz=-a*sa+c*ca;y=b*cp-zz*sp;z=b*sp+zz*cp;
 }
 static uint16_t rgb(float r,float g,float b){
  return (uint16_t)((clipi((int)(r+.5f),0,255)>>3)<<11|(clipi((int)(g+.5f),0,255)>>2)<<5|(clipi((int)(b+.5f),0,255)>>3));
 }
 // Positive inside for clockwise screen winding (Y down).
 static int32_t edge(const P4 &a,const P4 &b,int x,int y){
  return (int32_t)(b.y-a.y)*(x-a.x)-(int32_t)(b.x-a.x)*(y-a.y);
 }
 static int64_t divRound(int64_t a,int32_t b){
  // The narrow division is hardware-friendly on Xtensa; identical rounding.
  if(a>=-2147483647LL+b/2&&a<=2147483647LL-b/2){const int32_t v=(int32_t)a;return v>=0?(v+b/2)/b:-((-v+b/2)/b);}
  return a>=0?(a+b/2)/b:-((-a+b/2)/b);
 }
 template<typename T> static void pixels(int x0,int x1,int32_t e0,int32_t e1,int32_t e2,int32_t dx0,int32_t dx1,int32_t dx2,T q,T l,T dq,T dl,uint16_t *color,uint16_t *depth,const uint16_t *lut){
  for(int x=x0;x<=x1;x++,e0+=dx0,e1+=dx1,e2+=dx2,q+=dq,l+=dl,color++,depth++){
   if((e0|e1|e2)<0)continue;
   const T z=(q+128)>>8;if(z<=*depth)continue;
   *depth=(uint16_t)(z>65535?65535:z);
   const T s=(l+128)>>8;*color=lut[s<0?0:s>63?63:(int)s];
  }
 }
 public:
 // 24 strips cover a 240-line display with the minimum 10-line buffer.
 static constexpr int MAX_STRIPS=24;
 static constexpr size_t INDEX_BYTES=(size_t)NF*MAX_STRIPS*sizeof(uint16_t);
 struct BandPlan {
  Rect region{};int rows=0,n=0;uint16_t counts[MAX_STRIPS]={};
  uint16_t *ids=nullptr;
 };
 void buildPlan(BandPlan &p,Rect region,int rows,uint16_t *storage)const{
  p.region=region;p.rows=rows;p.n=0;p.ids=nullptr;memset(p.counts,0,sizeof(p.counts));
  if(!storage||region.empty()||rows<10)return;
  int n=(region.height()+rows-1)/rows;if(n>MAX_STRIPS)return;
  p.n=n;p.ids=storage;
  for(int j=0;j<count_;j++){
   const FaceBox &v=visible[j];if(v.y1<region.y0||v.y0>region.y1||v.x1<region.x0||v.x0>region.x1)continue;
   int a=(imax(v.y0,region.y0)-region.y0)/rows,b=(imin(v.y1,region.y1)-region.y0)/rows;
   for(int k=a;k<=b;k++)storage[(size_t)k*NF+p.counts[k]++]=(uint16_t)j;
  }
 }
 int visibleCount()const{return count_;}
 Rect bounds()const{return bounds_;}
 void prepare(float yaw,bool smooth,bool shiny){
  smooth_=smooth;float ca=cosf(yaw),sa=sinf(yaw),cp=cosf(.08f),sp=sinf(.08f);
  for(int i=0;i<NV;i++){float x,y,z;rotate(VERTICES[i],1.f/16384.f,ca,sa,cp,sp,x,y,z);float q=1.f/(1.f-.09f*z);
   points[i]={(int16_t)lroundf((160.f+55.f*x*q)*16.f),(int16_t)lroundf((122.f-55.f*y*q)*16.f),(uint16_t)clipi((int)(q*32768.f+.5f),1,65535)};
  }
  int n=smooth?NG:NF;for(int i=0;i<n;i++){float x,y,z;rotate(smooth?NORMALS[i]:FACE_NORMALS[i],1.f/32767.f,ca,sa,cp,sp,x,y,z);shades[i]=shade(light(x,y,z,smooth));}
  if(lastPalette!=(int)shiny){lastPalette=shiny;for(int m=0;m<10;m++)for(int s=0;s<64;s++){float l=s/55.f;const uint8_t *c=PALETTES[shiny?1:0][m];colors[m][s]=rgb(c[0]*l,c[1]*l,c[2]*l);}}
  count_=0;bounds_=Rect{};
  for(int i=0;i<NF;i++){const Tri &f=TRIANGLES[i];const P4 &a=points[f.a],&b=points[f.b],&c=points[f.c];
   if(edge(a,b,c.x,c.y)<=0)continue;
   Rect r{imax(0,ceil16(imin(a.x,imin(b.x,c.x))-8)),imax(0,ceil16(imin(a.y,imin(b.y,c.y))-8)),imin(W-1,floor16(imax(a.x,imax(b.x,c.x))-8)),imin(H-1,floor16(imax(a.y,imax(b.y,c.y))-8))};
   if(r.empty())continue;
   visible[count_++]={(uint16_t)i,(int16_t)r.x0,(int16_t)r.y0,(int16_t)r.x1,(int16_t)r.y1};bounds_=unite(bounds_,r);
  }
 }
 static void raster(const P4 &a,const P4 &b,const P4 &c,int s0,int s1,int s2,const uint16_t *lut,Rect box,Rect region,uint16_t *color,uint16_t *depth){
  const int32_t area=edge(a,b,c.x,c.y);if(area<=0)return;
  const int x0=imax(box.x0,region.x0),x1=imin(box.x1,region.x1),y0=imax(box.y0,region.y0),y1=imin(box.y1,region.y1);
  if(x0>x1||y0>y1)return;
  const int32_t ex0=(c.y-b.y)*16,ex1=(a.y-c.y)*16,ex2=-ex0-ex1;
  const int32_t ey0=(b.x-c.x)*16,ey1=(c.x-a.x)*16,ey2=-ey0-ey1;
  // Anchor at the original triangle box: partial and full frames are bit-identical.
  const int px=box.x0*16+8,py=box.y0*16+8;
  const int32_t e0=edge(b,c,px,py),e1=edge(c,a,px,py);
  const int qa=(int)a.q-c.q,qb=(int)b.q-c.q,la=s0-s2,lb=s1-s2;
  const int64_t dqX=divRound(((int64_t)qa*ex0+(int64_t)qb*ex1)*256,area),dqY=divRound(((int64_t)qa*ey0+(int64_t)qb*ey1)*256,area);
  const int64_t dlX=divRound(((int64_t)la*ex0+(int64_t)lb*ex1)*256,area),dlY=divRound(((int64_t)la*ey0+(int64_t)lb*ey1)*256,area);
  const int64_t qBase=(int64_t)c.q*256+divRound(((int64_t)qa*e0+(int64_t)qb*e1)*256,area);
  const int64_t lBase=(int64_t)s2*256+divRound(((int64_t)la*e0+(int64_t)lb*e1)*256,area);
  const int64_t qStart=qBase+dqX*(x0-box.x0)+dqY*(y0-box.y0),lStart=lBase+dlX*(x0-box.x0)+dlY*(y0-box.y0);
  // Common case uses 32-bit accumulators. Extreme thin triangles fall back to int64.
  const auto abs64=[](int64_t v){return v<0?-v:v;};
  const bool fast=abs64(qStart)+abs64(dqX)*(x1-x0+1)+abs64(dqY)*(y1-y0+1)<2147483000LL&&abs64(lStart)+abs64(dlX)*(x1-x0+1)+abs64(dlY)*(y1-y0+1)<2147483000LL;
  int32_t row0=e0+ex0*(x0-box.x0)+ey0*(y0-box.y0),row1=e1+ex1*(x0-box.x0)+ey1*(y0-box.y0),row2=area-row0-row1;
  int64_t qRow=qStart,lRow=lStart;
  const int stride=region.width();
  for(int y=y0;y<=y1;y++,row0+=ey0,row1+=ey1,row2+=ey2,qRow+=dqY,lRow+=dlY){
   const int k=(y-region.y0)*stride+x0-region.x0;
   if(fast)pixels<int32_t>(x0,x1,row0,row1,row2,ex0,ex1,ex2,(int32_t)qRow,(int32_t)lRow,(int32_t)dqX,(int32_t)dlX,color+k,depth+k,lut);
   else pixels<int64_t>(x0,x1,row0,row1,row2,ex0,ex1,ex2,qRow,lRow,dqX,dlX,color+k,depth+k,lut);
  }
 }
 void band(Rect region,uint16_t *color,uint16_t *depth,const BandPlan *plan=nullptr,int index=-1)const{
  if(region.empty()||region.x0<0||region.y0<0||region.x1>=W||region.y1>=H)return;
  const int n=region.width()*region.height();for(int i=0;i<n;i++)color[i]=BG;memset(depth,0,(size_t)n*2);
  const bool indexed=plan&&plan->ids&&index>=0&&index<plan->n&&region.x0==plan->region.x0&&region.x1==plan->region.x1&&region.y0==plan->region.y0+index*plan->rows&&region.y1==imin(plan->region.y1,region.y0+plan->rows-1);
  const int count=indexed?plan->counts[index]:count_;
  for(int j=0;j<count;j++){const FaceBox &v=visible[indexed?plan->ids[(size_t)index*NF+j]:j];if(v.y1<region.y0||v.y0>region.y1||v.x1<region.x0||v.x0>region.x1)continue;
   const Tri &f=TRIANGLES[v.id];const Corner &c=CORNERS[v.id];int s0,s1,s2;if(smooth_){s0=shades[c.a];s1=shades[c.b];s2=shades[c.c];}else s0=s1=s2=shades[v.id];
   raster(points[f.a],points[f.b],points[f.c],s0,s1,s2,colors[f.material],{v.x0,v.y0,v.x1,v.y1},region,color,depth);
  }
 }
};
