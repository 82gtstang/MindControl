#pragma once
#include "Spellcraft.h"
#include <cstdint>
#include <cstring>
#include <vector>

// Orthographic inspection of the same indexed, UV-mapped triangles as the
// world herb. Independent of the world camera, mobile HDR and scene lighting.
// Static miniatures render once. Only the selected plant changes its pose.
namespace HerbPortrait
{
 struct V
 {
  float x,y,z;
  V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
  V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
  V operator*(float k)const{return {x*k,y*k,z*k};}
  float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
  V unit()const{return *this*(1.f/std::sqrt(std::max(1.e-12f,dot(*this))));}
 };
 struct Vertex{V pos,n;float u,v;};
 static_assert(sizeof(Vertex)==32);
 struct Mesh
 {
  std::vector<Vertex> verts;
  std::vector<uint16_t> indices;
 };
 class Album
 {
  static constexpr int Width=512,Height=1024;
  Mesh meshes[Spellcraft::Wood];
  std::vector<uint8_t> texels;
  std::vector<float> depth;
  std::vector<Vertex> projected;
  bool ready=false;
 public:
  bool load(const uint8_t* data,size_t length)
  {
   ready=false;
   constexpr size_t bytes=Width*Height*6;
   if(!data || length<8+bytes || std::memcmp(data,"MCBK0001",8)!=0)return false;
   texels.assign(data+8,data+8+bytes);
   size_t at=8+bytes;
   for(auto& mesh:meshes)
   {
    if(length-at<8)return false;
    uint32_t nv=0,ni=0;
    std::memcpy(&nv,data+at,4);std::memcpy(&ni,data+at+4,4);at+=8;
    if(!nv || nv>4096 || !ni || ni>6000 || ni%3 || length-at<32*nv+2*ni)return false;
    mesh.verts.resize(nv);mesh.indices.resize(ni);
    std::memcpy(mesh.verts.data(),data+at,32*nv);at+=32*nv;
    std::memcpy(mesh.indices.data(),data+at,2*ni);at+=2*ni;
    for(auto k:mesh.indices)if(k>=nv)return false;
    float bottom=10.f,top=-10.f;
    for(const auto& pt:mesh.verts)
    {
     if(!(pt.pos.dot(pt.pos)<16 && pt.n.dot(pt.n)<4 && pt.u>=0 && pt.u<=1 && pt.v>=0 && pt.v<=1))return false;
     bottom=std::min(bottom,pt.pos.y);top=std::max(top,pt.pos.y);
    }
    float r2=0.f;
    for(auto& pt:mesh.verts)
    {
     pt.pos.y-=(bottom+top)*.5f;
     r2=std::max(r2,pt.pos.dot(pt.pos));
    }
    if(r2<1.e-8f)return false;
    const float k=.484f/std::sqrt(r2);
    for(auto& pt:mesh.verts)pt.pos=pt.pos*k;
   }
   ready=at==length;
   return ready;
  }

  // Output is straight-alpha BGRA8 with the origin at top left.
  bool render(int kind,int side,float yaw,float pitch,uint8_t* outBGRA)
  {
   if(!ready || !outBGRA || kind<0 || kind>=Spellcraft::Wood || side<16 || side>768 ||
      !std::isfinite(yaw) || !std::isfinite(pitch))return false;
   const auto& mesh=meshes[kind];
   const float c=std::cos(yaw),s=std::sin(yaw),a=std::cos(.25f+pitch),b=std::sin(.25f+pitch);
   const auto rotate=[&](V p)
   {
    const float z=p.z*c-p.x*s;
    return V{p.x*c+p.z*s,z*b-p.y*a,p.y*b+z*a};
   };
   projected.resize(mesh.verts.size());
   for(size_t i=0;i<projected.size();++i)
   {
    auto& v=projected[i];
    v=mesh.verts[i];v.n=rotate(v.n);v.pos=rotate(v.pos);
    v.pos.x=(v.pos.x+.5f)*side-.5f;v.pos.y=(v.pos.y+.5f)*side-.5f;
   }
   std::memset(outBGRA,0,size_t(side)*side*4);
   depth.assign(size_t(side)*side,-1.f);
   for(size_t t=0;t<mesh.indices.size();t+=3)
   {
    const auto& p=projected[mesh.indices[t]];
    const auto& q=projected[mesh.indices[t+1]];
    const auto& r=projected[mesh.indices[t+2]];
    const V e=q.pos-p.pos,f=r.pos-p.pos;
    const float area=e.x*f.y-e.y*f.x;
    if(std::abs(area)<.0001f)continue;
    const float inv=1.f/area;
    const int x0=std::max(0,int(std::min({p.pos.x,q.pos.x,r.pos.x})));
    const int x1=std::min(side-1,int(std::max({p.pos.x,q.pos.x,r.pos.x})));
    const int y0=std::max(0,int(std::min({p.pos.y,q.pos.y,r.pos.y})));
    const int y1=std::min(side-1,int(std::max({p.pos.y,q.pos.y,r.pos.y})));
    const float du=q.u-p.u,dv=q.v-p.v,gu=r.u-p.u,gv=r.v-p.v;
    // glTF normal map Y points toward decreasing V.
    const float sign=du*gv-dv*gu>=0.f?1.f:-1.f;
    const V tangent=(V{e.x/side,e.y/side,e.z}*gv-V{f.x/side,f.y/side,f.z}*dv).unit()*sign;
    const V across=(V{e.x/side,e.y/side,e.z}*gu-V{f.x/side,f.y/side,f.z}*du).unit()*sign;
    for(int y=y0;y<=y1;++y)
    {
     const float dy=y-p.pos.y;
     for(int x=x0;x<=x1;++x)
     {
      const float dx=x-p.pos.x, u=(dx*f.y-dy*f.x)*inv,v=(dy*e.x-dx*e.y)*inv,w=1.f-u-v;
      if(u<-.00001f || v<-.00001f || w<-.00001f)continue;
      const float z=p.pos.z+u*e.z+v*f.z;
      const int pixel=y*side+x;
      if(z<depth[pixel])continue;
      depth[pixel]=z;
      const int tx=std::clamp(int((p.u+u*du+v*gu)*Width),0,Width-1);
      const int ty=std::clamp(int((p.v+u*dv+v*gv)*Height),0,Height-1);
      const auto* color=&texels[(ty*Width+tx)*6];
      const V n=(p.n*w+q.n*u+r.n*v+tangent*((color[3]-127.5f)*.007f)+across*((color[4]-127.5f)*.007f)).unit();
      const float key=std::max(0.f,n.dot({-.44f,-.60f,.67f}));
      const float rim=std::max(0.f,n.dot({.79f,-.51f,-.33f}));
      const float luminosity=.67f+.50f*key+.19f*rim;
      auto* dest=outBGRA+pixel*4;
      for(int j=0;j<3;++j)dest[j]=uint8_t(std::min(255.f,color[2-j]*luminosity+rim*rim*25.f));
      dest[3]=255;
     }
    }
   }
   return true;
  }
 };
}
