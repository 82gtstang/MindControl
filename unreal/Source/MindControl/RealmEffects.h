#pragma once

// "Magic and fire" on the graphics page. 0 is Low, 2 is High.
namespace RealmEffects
{
inline int Detail=2;

// Seconds between two updates of a spell, a fuse, smoke or a cannon flash.
inline float Beat() {return Detail==0?1.f/15.f:Detail==1?1.f/22.f:1.f/30.f;}

// How many of a cloud's puffs to draw.
inline int Some(int count) {return Detail==0?(count+1)/2:Detail==1?(count*3+3)/4:count;}

// Drop loose sparks, which are strokes that start and end at one point, and
// make the rest a little bigger. Beams, rings and trails keep their shape.
// A star is a glow and its core, so sparks go in pairs.
template<class Strokes> void Thin(Strokes& strokes)
{
 if(Detail>=2)return;
 int spark=0;
 typename Strokes::size_type at=0;
 for(auto& stroke:strokes)
 {
  const auto &a=stroke.a,&b=stroke.b;
  const float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z;
  if(x*x+y*y+z*z<1e-8f)
  {
   const int pair=spark++/2;
   if(Detail==0?pair%2==1:pair%4==3)continue;
   stroke.radius*=Detail==0?1.25f:1.08f;
  }
  strokes[at++]=stroke;
 }
 strokes.erase(strokes.begin()+static_cast<typename Strokes::difference_type>(at),strokes.end());
}
}
