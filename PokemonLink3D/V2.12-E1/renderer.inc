// Portable RGB565 rasterizer; no Arduino dependency, no allocations in a frame.
static constexpr int W=320,H=240;
static constexpr uint16_t BG=0x10A4;
struct Projected { float x,y,q; };
class Renderer {
  static float lo(float a,float b){return a<b?a:b;}
  static float hi(float a,float b){return a>b?a:b;}
  static int limit(int x,int a,int b){return x<a?a:x>b?b:x;}
  static float max0(float x){return x>0?x:0;}
  static uint8_t shade(float x){return (uint8_t)limit((int)(x*55.f+.5f),0,63);}
  static uint16_t rgb(float r,float g,float b){
    return (uint16_t)((limit((int)(r+.5f),0,255)>>3)<<11 |
                      (limit((int)(g+.5f),0,255)>>2)<<5 |
                      (limit((int)(b+.5f),0,255)>>3));
  }
  static void rotated(const Vec16 &v,float inv,float ca,float sa,float cp,float sp,float &x,float &y,float &z){
    float a=v.x*inv,b=v.y*inv,c=v.z*inv;
    x=a*ca+c*sa;float zz=-a*sa+c*ca;y=b*cp-zz*sp;z=b*sp+zz*cp;
  }
  static float light(float x,float y,float z,bool smooth){
    const float key=max0(-.251f*x+.552f*y+.795f*z);
    if(!smooth)return .58f+.42f*key;
    const float fill=max0(.871f*x+.218f*y+.438f*z),rim=max0(.225f*y-.974f*z);
    return lo(1.12f,.43f+.52f*key+.15f*fill+.09f*rim);
  }
  Projected points[NV];
  uint8_t normalShade[NG],flatShade[NF];
  uint16_t colors[10][64];
  bool smooth_=true;
 public:
  void prepare(float yaw,bool smooth,bool shiny){
    smooth_=smooth;const float ca=cosf(yaw),sa=sinf(yaw),cp=cosf(.08f),sp=sinf(.08f);
    for(int i=0;i<NV;i++){
      float x,y,z;rotated(VERTICES[i],1.f/16384.f,ca,sa,cp,sp,x,y,z);
      const float q=1.f/(1.f-.09f*z);points[i]={160.f+55.f*x*q,122.f-55.f*y*q,q};
    }
    if(smooth)for(int i=0;i<NG;i++){float x,y,z;rotated(NORMALS[i],1.f/32767.f,ca,sa,cp,sp,x,y,z);normalShade[i]=shade(light(x,y,z,true));}
    else for(int i=0;i<NF;i++){float x,y,z;rotated(FACE_NORMALS[i],1.f/32767.f,ca,sa,cp,sp,x,y,z);flatShade[i]=shade(light(x,y,z,false));}
    for(int m=0;m<10;m++)for(int s=0;s<64;s++){
      const float l=s/55.f;const uint8_t *c=PALETTES[shiny?1:0][m];
      colors[m][s]=rgb(c[0]*l,c[1]*l,c[2]*l);
    }
  }
  // Inverse depth is affine in screen space; larger q is nearer. 0 is empty.
  static void raster(const Projected &a,const Projected &b,const Projected &c,
      float s0,float s1,float s2,const uint16_t *lut,int y0,int rows,uint16_t *color,uint16_t *depth){
    const float den=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
    if(den>=-1e-7f)return; // winding after Y inversion; back-face culling
    int xmin=limit((int)ceilf(lo(a.x,lo(b.x,c.x))-.5f),0,W-1);
    int xmax=limit((int)floorf(hi(a.x,hi(b.x,c.x))-.5f),-1,W-1);
    int ymin=limit((int)ceilf(lo(a.y,lo(b.y,c.y))-.5f),y0,y0+rows);
    int ymax=limit((int)floorf(hi(a.y,hi(b.y,c.y))-.5f),y0-1,y0+rows-1);
    if(xmin>xmax||ymin>ymax)return;
    const float du=(b.y-c.y)/den,dv=(c.y-a.y)/den;
    const float qu=a.q-c.q,qv=b.q-c.q,su=s0-s2,sv=s1-s2;
    for(int y=ymin;y<=ymax;y++){
      float u=((b.y-c.y)*(xmin+.5f-c.x)+(c.x-b.x)*(y+.5f-c.y))/den;
      float v=((c.y-a.y)*(xmin+.5f-c.x)+(a.x-c.x)*(y+.5f-c.y))/den;
      int p=(y-y0)*W+xmin;
      for(int x=xmin;x<=xmax;x++,p++,u+=du,v+=dv){
        const float w=1.f-u-v;if(u<0.f||v<0.f||w<0.f)continue;
        const uint16_t q=(uint16_t)limit((int)((c.q+qu*u+qv*v)*32768.f+.5f),1,65535);
        if(q<=depth[p])continue;
        depth[p]=q;
        const int s=limit((int)(s2+su*u+sv*v+.5f),0,63);
        color[p]=lut[s];
      }
    }
  }
  void band(int y0,int rows,uint16_t *color,uint16_t *depth)const{
    if(y0<0||rows<1||y0+rows>H)return;
    for(int i=0;i<W*rows;i++)color[i]=BG;
    memset(depth,0,(size_t)W*rows*sizeof(uint16_t));
    for(int i=0;i<NF;i++){
      const Tri &f=TRIANGLES[i];const Corner &c=CORNERS[i];
      const Projected &a=points[f.a],&b=points[f.b],&v=points[f.c];
      if(hi(a.y,hi(b.y,v.y))<y0||lo(a.y,lo(b.y,v.y))>=y0+rows)continue;
      float s0,s1,s2;if(smooth_){s0=normalShade[c.a];s1=normalShade[c.b];s2=normalShade[c.c];}
      else{s0=s1=s2=flatShade[i];}
      raster(a,b,v,s0,s1,s2,colors[f.material],y0,rows,color,depth);
    }
  }
};
#if defined(PL3D_HOST_TEST)
#include <vector>
#include <cassert>
#include <cstdio>
#include <algorithm>
static Renderer testRenderer;
static std::vector<uint16_t> frame(float yaw,bool smooth,bool shiny,int rows){
  std::vector<uint16_t> result(W*H),color(W*rows),depth(W*rows);
  testRenderer.prepare(yaw,smooth,shiny);
  for(int y=0;y<H;y+=rows){int n=std::min(rows,H-y);testRenderer.band(y,n,color.data(),depth.data());
    std::copy_n(color.begin(),W*n,result.begin()+y*W);}
  return result;
}
int main(){
  assert(NV==1143&&NF==2282);
  for(int i=0;i<NF;i++){assert(TRIANGLES[i].a<NV&&TRIANGLES[i].b<NV&&TRIANGLES[i].c<NV&&TRIANGLES[i].material<10);assert(CORNERS[i].a<NG&&CORNERS[i].b<NG&&CORNERS[i].c<NG);}
  for(float angle:{0.f,.76f,1.57f,3.14f,4.71f})for(bool smooth:{false,true})for(bool shiny:{false,true}){
    auto full=frame(angle,smooth,shiny,H);
    assert(std::count_if(full.begin(),full.end(),[](uint16_t x){return x!=BG;})>2000);
    assert(full==frame(angle,smooth,shiny,40));assert(full==frame(angle,smooth,shiny,20));
  }
  auto flat=frame(.76f,false,false,H),smooth=frame(.76f,true,false,H),shiny=frame(.76f,true,true,H);
  assert(flat!=smooth&&shiny!=smooth);
  // Synthetic overlapping triangles: independent of painter's order.
  std::vector<uint16_t> c(W*H,BG),z(W*H,0);uint16_t red[64],green[64];
  std::fill_n(red,64,0xf800);std::fill_n(green,64,0x07e0);
  Renderer::raster({10,10,1.2f},{10,40,1.2f},{40,10,1.2f},20,20,20,green,0,H,c.data(),z.data());
  Renderer::raster({10,10,.8f},{10,40,.8f},{40,10,.8f},20,20,20,red,0,H,c.data(),z.data());
  assert(c[15*W+15]==0x07e0);assert(z[15*W+15]>35000);
  std::fill(c.begin(),c.end(),BG);std::fill(z.begin(),z.end(),0);
  Renderer::raster({10,10,.8f},{10,40,.8f},{40,10,.8f},20,20,20,red,0,H,c.data(),z.data());
  Renderer::raster({10,10,1.2f},{10,40,1.2f},{40,10,1.2f},20,20,20,green,0,H,c.data(),z.data());
  assert(c[15*W+15]==0x07e0);
  printf("PASS: 60 complete frames; band equivalence, RGB565 palettes, Gouraud, Z-buffer. Renderer workspace %zu bytes.\n",sizeof(Renderer));
}
#endif
