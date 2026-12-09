#include "renderer.h"
#include <vector>
#include <thread>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <chrono>
namespace baseline {
#include "baseline.inc"
}
static TurboRenderer engine;
static baseline::TurboRenderer original;
static std::vector<uint16_t> idx(TurboRenderer::INDEX_BYTES/sizeof(uint16_t));
static std::vector<uint16_t> baselineFrame(float a,bool smooth,bool shiny){
 original.prepare(a,smooth,shiny);std::vector<uint16_t> c(W*H),z(W*H);
 original.band({0,0,W-1,H-1},c.data(),z.data());return c;
}
struct Strip {Rect r;std::vector<uint16_t> c,z;};
static void paint(std::vector<uint16_t>& screen,Rect region,int rows,bool cache,bool dual){
 if(region.empty())return;
 TurboRenderer::BandPlan plan;engine.buildPlan(plan,region,rows,cache?idx.data():nullptr);
 const int n=(region.height()+rows-1)/rows;
 auto make=[&](int j){int y=region.y0+j*rows;Rect r{region.x0,y,region.x1,imin(region.y1,y+rows-1)};int n=r.width()*r.height();return Strip{r,std::vector<uint16_t>(n),std::vector<uint16_t>(n)};};
 auto render=[&](Strip &s,int j){engine.band(s.r,s.c.data(),s.z.data(),&plan,j);};
 auto copy=[&](const Strip &s){for(int y=0;y<s.r.height();y++)std::copy_n(s.c.begin()+y*s.r.width(),s.r.width(),screen.begin()+(s.r.y0+y)*W+s.r.x0);};
 for(int j=0;j<n;){
  auto a=make(j);
  if(dual&&j+1<n){auto b=make(j+1);std::thread worker([&]{render(b,j+1);});render(a,j);copy(a);worker.join();copy(b);j+=2;}
  else{render(a,j);copy(a);j++;}
 }
}
int main(){
 assert(NV==1143&&NF==2282&&NG==1937);
 int checked=0,variants=0;
 for(bool smooth:{false,true})for(bool shiny:{false,true}){
  std::vector<uint16_t> p(W*H,BG);Rect prev;
  for(int k=0;k<24;k++){
   float a=.76f+k*6.283185f/24.f;auto ref=baselineFrame(a,smooth,shiny);engine.prepare(a,smooth,shiny);
   assert(engine.visibleCount()>0);
   for(int rows:{10,20,40})for(bool indexed:{false,true})for(bool dual:{false,true}){
    std::vector<uint16_t> c(W*H,BG);paint(c,{0,0,W-1,H-1},rows,indexed,dual);assert(c==ref);variants++;
   }
   Rect current=engine.bounds();paint(p,unite(prev,current),40,true,true);assert(p==ref);prev=current;checked++;
  }
 }
 // Compare exact framebuffer for changing shading/palette and reverse rotations.
 std::vector<uint16_t> p(W*H,BG);Rect prev;
 for(int k=0;k<12;k++){float a=.76f-k*.53f;bool smooth=k%2,shiny=(k/2)%2;auto ref=baselineFrame(a,smooth,shiny);engine.prepare(a,smooth,shiny);Rect r=engine.bounds();paint(p,unite(prev,r),20,true,true);assert(p==ref);prev=r;}
 // Verify PSRAM index capacity and counts for maximum 24 strips.
 TurboRenderer::BandPlan plan;engine.buildPlan(plan,{0,0,W-1,H-1},10,idx.data());assert(plan.n==24);for(int i=0;i<plan.n;i++)assert(plan.counts[i]<=NF);
 printf("V2 PASS: %d reference poses; %d full-frame variants; 108 partial frames; exact RGB565; concurrent strips; PSRAM index %zu B\n",checked,variants,TurboRenderer::INDEX_BYTES);
}
