#pragma once
#include <algorithm>

// The Raise cell of T_PokerReference occupies x=1536..1935, y=0..127.
// Sample only the metalwork. Preserve the terminal diamonds at any aspect
// ratio and extend the straight sections independently of their corners.
namespace PokerTrim
{
template<class Draw>
void edge(float width,float height,float scale,Draw draw)
{
 if(width<3 || height<3 || scale<=0)return;
 const float t=std::min({scale*.49f,width/266.f,height/133.f});
 const float c=70*t,d=46*t,tip=18*t,mid=height*.5f;
 draw(c,0.f,width-2*c,18*t,70,1,260,18);
 draw(c,height-18*t,width-2*c,18*t,70,109,260,18);
 for(int i=0;i<2;++i)
 {
  const int sx=i?330:0,side=i?369:0;
  const float x=i?width-c:0.f,a=i?width-31*t:0.f;
  draw(x,0.f,c,d,sx,1,70,46);
  draw(x,height-d,c,d,sx,81,70,46);
  draw(a,mid-tip,31*t,2*tip,side,46,31,36);
  const float straight=mid-tip-d;
  if(straight>.01f)
  {
   draw(a,d,31*t,straight,side,46,31,1);
   draw(a,mid+tip,31*t,straight,side,81,31,1);
  }
 }
}
}
