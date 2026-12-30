#include "PokerTrim.h"
#include <cassert>
#include <iostream>
int main()
{
 int n=0;
 for(float w:{10.f,28.f,50.f,90.f,340.f,720.f,1560.f})
 for(float h:{12.f,18.f,38.f,60.f,154.f,240.f,810.f,1200.f})
 for(float s:{.65f,1.f,1.8f,2.4f})
 {
  int tiles=0;
  PokerTrim::edge(w,h,s,[&](float x,float y,float dx,float dy,int u,int v,int du,int dv)
  {
   assert(x>=0 && y>=0 && dx>0 && dy>0 && x+dx<=w+.01f && y+dy<=h+.01f);
   assert(u>=0 && v>=0 && u+du<=400 && v+dv<=128);
   assert(u+du<=70 || u>=330 || v+dv<=20 || v>=108);
   ++tiles;
  });
  assert(tiles>=8 && tiles<=12);
  ++n;
 }
 std::cout<<n<<" gold menu border layouts passed\n";
}
