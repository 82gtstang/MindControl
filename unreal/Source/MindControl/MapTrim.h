#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Atlas design 01. Keep the inner rule at the old rim. The recessed strip
// and second rule grow outward, leaving all map coordinates unchanged.
namespace MapTrim
{
 enum class Metal { Recess, Light, Gold };
 template<class Bar,class Gem>
 void rectangle(float x,float y,float w,float h,float scale,Bar bar,Gem gem)
 {
  if(w<12.f || h<12.f || scale<=0.f)return;
  const float radius=std::clamp(std::min(w,h)*.024f,5.f*scale,12.f*scale);
  const float line=std::max(1.f,std::round(radius*.15f));
  const float gap=std::max(1.f,std::round(radius*.36f));
  const float extra=line+gap;
  const auto rule=[&](float offset,float t,Metal top,Metal bottom)
  {
   const float l=x-offset,u=y-offset,a=w+2*offset,b=h+2*offset;
   bar(l,u,a,t,top);
   bar(l,u+b-t,a,t,bottom);
   bar(l,u+t,t,b-2*t,top);
   bar(l+a-t,u+t,t,b-2*t,bottom);
  };
  rule(gap,gap,Metal::Recess,Metal::Recess);
  rule(extra,line,Metal::Light,Metal::Gold);
  rule(0.f,line,Metal::Gold,Metal::Light);
  for(int i=0;i<3;i++)
   for(int j=0;j<3;j++)
    if(i!=1 || j!=1)
     gem(x-gap*.5f+i*(w+gap)*.5f,y-gap*.5f+j*(h+gap)*.5f,radius);
 }

 // Four bevels and a glint baked just once per HUD, shared by all eight
 // finials and by the round town compass. Output is sRGB BGRA.
 inline constexpr int Side=48;
 inline void jewel(std::uint8_t* pixels)
 {
  for(int j=0;j<Side;++j)
   for(int i=0;i<Side;++i)
   {
    const float x=(2*i+1-Side)/float(Side),y=(2*j+1-Side)/float(Side);
    const float u=std::abs(x),v=std::abs(y),d=u+v+.64f*u*v;
    const bool left=x<0.f,top=y<0.f;
    std::uint32_t tint=top?(left?0xfff8bf:0xffbf36):(left?0xfdae25:0x994008);
    if(d>.93f)tint=0x3f2208;
    else if(d>.77f)tint=(top||left)?0xffe493:0xde871b;
    else if(std::min(u,v)<.046f || d<.16f)tint=0xfffbdd;
    *pixels++=std::uint8_t(tint);
    *pixels++=std::uint8_t(tint>>8);
    *pixels++=std::uint8_t(tint>>16);
    *pixels++=std::uint8_t(255.f*std::clamp((1.f-d)*16.f,0.f,1.f));
   }
 }
}
