#include "SpellAnimation.h"
#include <iostream>
#include <cassert>
#include <set>

int main()
{
 using namespace SpellAnimation;
 V hits[8]={{4.8f,0,1.17f},{6.55f,1.55f,1.17f},{6.3f,-1.65f,1.17f}};
 for(int i=3;i<8;++i)hits[i]=radial(i*2.39f,6.f,1.17f);
 Frame frame;
 std::set<int> signatures;
 for(int spell=0;spell<Spellcraft::SpellCount;++spell)
 {
  size_t peak=0;
  int samples=0;
  for(int j=-1;j<115;++j)
  {
   const float t=j/60.f;
   sample(frame,spell,t,hits,spell==Spellcraft::Tempest?3:2);
   if(j<0 || t>=Duration)assert(frame.empty());
   peak=std::max(peak,frame.size());
   for(auto seg:frame)
   {
    for(auto v:{seg.a,seg.b})assert(std::abs(v.x)<15 && std::abs(v.y)<15 && std::abs(v.z)<8);
    for(auto c:{seg.tint.x,seg.tint.y,seg.tint.z})assert(c>=0 && c<=1);
    assert(seg.radius>0 && seg.radius<2);
   }
   samples+=int(frame.size());
  }
  std::cout<<Spellcraft::Spells[spell].name<<" peak "<<peak<<" strokes\n";
  assert(samples>800 && peak<Limit && signatures.insert(samples).second);
  if(Spellcraft::targeted(spell)){sample(frame,spell,.4f);assert(frame.empty());}
 }
 for(int i=0;i<120;++i){sample(frame,Spellcraft::Tempest,i/60.f,hits,8);assert(frame.size()<Limit);}
}
