#include "sketch.ino"
#include <vector>
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <chrono>
#include <cmath>
namespace reference {
#include "renderer.inc"
}
static TurboRenderer turbo;
static reference::Renderer original;
static std::vector<uint16_t> oldFrame(float a,bool sm,bool sh,int rows=40){
 std::vector<uint16_t> result(W*H),c(W*rows),z(W*rows);
 original.prepare(a,sm,sh);for(int y=0;y<H;y+=rows){int n=std::min(rows,H-y);original.band(y,n,c.data(),z.data());std::copy_n(c.begin(),W*n,result.begin()+y*W);}return result;
}
static void paint(std::vector<uint16_t>& screen,Rect region,int rows){
 std::vector<uint16_t> c(W*rows),z(W*rows);
 for(int y=region.y0;!region.empty()&&y<=region.y1;y+=rows){
  Rect r{region.x0,y,region.x1,std::min(region.y1,y+rows-1)};turbo.band(r,c.data(),z.data());
  for(int j=0;j<r.height();j++)std::copy_n(c.begin()+j*r.width(),r.width(),screen.begin()+(y+j)*W+r.x0);
 }
}
static std::vector<uint16_t> newFrame(float a,bool sm,bool sh,int rows=40){
 turbo.prepare(a,sm,sh);std::vector<uint16_t> screen(W*H,BG);paint(screen,{0,0,W-1,H-1},rows);return screen;
}
int main(){
 assert(NV==1143&&NF==2282);
 for(int i=0;i<NF;i++){assert(TRIANGLES[i].a<NV&&TRIANGLES[i].b<NV&&TRIANGLES[i].c<NV&&TRIANGLES[i].material<10);assert(CORNERS[i].a<NG&&CORNERS[i].b<NG&&CORNERS[i].c<NG);}
 double minIoU=1,maxMAE=0;uint64_t sumArea=0;int comparisons=0,frames=0;
 for(bool sm:{false,true})for(bool sh:{false,true}){
  std::vector<uint16_t> screen(W*H,BG);Rect prev;
  for(int k=0;k<24;k++){
   float angle=.76f+k*6.283185f/24.f;auto ref=oldFrame(angle,sm,sh),full=newFrame(angle,sm,sh,H);
   assert(full==newFrame(angle,sm,sh,40));assert(full==newFrame(angle,sm,sh,20));assert(full==newFrame(angle,sm,sh,10));
   Rect current=turbo.bounds(),region=unite(prev,current);paint(screen,region,40);assert(screen==full);prev=current;
   if(sm&&!sh)sumArea+=region.width()*region.height();
   int inter=0,uni=0;double error=0;
   for(int i=0;i<W*H;i++){bool a=ref[i]!=BG,b=full[i]!=BG;if(a||b)uni++;if(a&&b){inter++;int p=ref[i],q=full[i];error+=std::abs((p>>11)-(q>>11))*255.0/31+std::abs(((p>>5)&63)-((q>>5)&63))*255.0/63+std::abs((p&31)-(q&31))*255.0/31;}}
   assert(uni>2000&&inter>0);double iou=(double)inter/uni,mae=error/(3*inter);minIoU=std::min(minIoU,iou);maxMAE=std::max(maxMAE,mae);
   assert(iou>.96&&mae<12);comparisons++;frames+=5;
  }
 }
 // Verify depth order at identical projected coverage and Gouraud gradient.
 std::vector<uint16_t> c(W*H,BG),z(W*H,0);uint16_t red[64],green[64],gradient[64];std::fill_n(red,64,0xf800);std::fill_n(green,64,0x07e0);for(int i=0;i<64;i++)gradient[i]=(uint16_t)i;
 Rect r{0,0,W-1,H-1},box{10,10,39,39};
 P4 a{160,160,40000},b{160,640,40000},d{640,160,40000};P4 aa{160,160,26000},bb{160,640,26000},dd{640,160,26000};
 TurboRenderer::raster(a,b,d,20,20,20,green,box,r,c.data(),z.data());TurboRenderer::raster(aa,bb,dd,20,20,20,red,box,r,c.data(),z.data());assert(c[15*W+15]==0x07e0);
 std::fill(c.begin(),c.end(),BG);std::fill(z.begin(),z.end(),0);
 TurboRenderer::raster(aa,bb,dd,20,20,20,red,box,r,c.data(),z.data());TurboRenderer::raster(a,b,d,20,20,20,green,box,r,c.data(),z.data());assert(c[15*W+15]==0x07e0);
 std::fill(z.begin(),z.end(),0);TurboRenderer::raster(a,b,d,0,60,30,gradient,box,r,c.data(),z.data());assert(c[15*W+15]!=c[25*W+15]);
 assert(newFrame(.76f,false,false)!=newFrame(.76f,true,false));assert(newFrame(.76f,true,false)!=newFrame(.76f,true,true));
 using clock=std::chrono::steady_clock;uint64_t checksum=0;std::vector<uint16_t> screen(W*H,BG),col(W*40),dep(W*40);
 auto t=clock::now();for(int k=0;k<45;k++){original.prepare(.76f+k*.096f,true,false);for(int y=0;y<H;y+=40){original.band(y,40,col.data(),dep.data());checksum+=col[123];}}double oldMs=std::chrono::duration<double,std::milli>(clock::now()-t).count()/45;
 t=clock::now();Rect prev;uint64_t sent=0;for(int k=0;k<45;k++){turbo.prepare(.76f+k*.096f,true,false);Rect curr=turbo.bounds(),region=unite(prev,curr);prev=curr;sent+=region.width()*region.height();for(int y=region.y0;y<=region.y1;y+=40){Rect r{region.x0,y,region.x1,std::min(region.y1,y+39)};turbo.band(r,col.data(),dep.data());checksum+=col[123];}}double newMs=std::chrono::duration<double,std::milli>(clock::now()-t).count()/45;
 printf("TURBO PASS: %d reference comparisons, %d turbo frames, partial/full exact, Z-buffer and Gouraud OK\n",comparisons,frames);
 printf("METRICS minIoU=%.6f maxMAE=%.4f pixels/frame=%.1f reduction=%.2f%% workspace=%zu bytes\n",minIoU,maxMAE,sent/45.0,100*(1-sent/(45.0*W*H)),sizeof(TurboRenderer));
 printf("HOST ONLY old=%.4f ms turbo=%.4f ms speedup=%.3fx checksum=%llu\n",oldMs,newMs,oldMs/newMs,(unsigned long long)checksum);
}
