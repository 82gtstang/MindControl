#include "SkillAnimation.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <set>

namespace
{
 using SpellAnimation::V;
 using SpellAnimation::Frame;
 constexpr V Torso{1.65f,0,1.05f},Palm{.28f,.31f,1.19f};

 bool same(V a,V b){return a.x==b.x && a.y==b.y && a.z==b.z;}
 void inspect(const Frame& frame)
 {
  assert(frame.size()<=180);
  for(const auto& s:frame)
  {
   for(V p:{s.a,s.b})
    assert(std::abs(p.x)<32 && std::abs(p.y)<32 && std::abs(p.z)<6);
   assert(s.radius>0 && s.radius<.8f);
   for(float c:{s.tint.x,s.tint.y,s.tint.z})assert(c>=0 && c<=1);
  }
 }

 // Centimetre precision, deliberately ignoring tint, brightness and line
 // width. Recolouring one animation must not inflate the number of motions.
 using Trace=std::vector<int>;
 Trace geometry(const Frame& frame)
 {
  Trace path{int(frame.size())};
  for(const auto& s:frame)
   for(V p:{s.a,s.b})
    for(float x:{p.x,p.y,p.z})path.push_back(int(std::lround(x*100)));
  return path;
 }
}

int main()
{
 using SkillAnimation::sample;
 using SkillAnimation::Duration;
 Frame frame,again;
 std::set<Trace> previews,contacts;
 std::size_t peak=0;
 for(int i=0;i<CryptSkills::Count;++i)
  for(int tier=0;tier<3;++tier)
  {
   const bool move=i==int(CryptSkills::Id::Slide) || i==int(CryptSkills::Id::Roll);
   Trace preview,combat;
   std::set<Trace> motion;
   for(int tick=1;tick<90;++tick)
   {
    const float age=tick/60.f;
    sample(frame,i,tier,age,Torso,{},Palm);
    inspect(frame);
    peak=std::max(peak,frame.size());
    if(tick>=6 && tick<=75)assert(!frame.empty());
    if(move)
    {
     // Travel effects are local to the feet, with no combat hit flash or
     // dependence on another character's position or a held weapon.
     sample(again,i,tier,age,{-20,8,2},{},{-.6f,0,.9f});
     assert(geometry(again)==geometry(frame));
     const V origin{3,-4,1};
     sample(again,i,tier,age,Torso,origin,Palm);
     assert(again.size()==frame.size() && frame.size()<=48);
     for(std::size_t k=0;k<frame.size();++k)
     {
      const auto& s=frame[k];
      assert(same(again[k].a,origin+s.a) && same(again[k].b,origin+s.b));
      for(V p:{s.a,s.b})assert(p.z>0.f && p.z<(i==int(CryptSkills::Id::Slide)?.25f:1.1f));
      assert(s.tint.x<.5f && s.tint.y<.5f && s.tint.z<.5f);
     }
    }
    else if(tick==27)
    {
     bool lit=false;
     for(const auto& s:frame)
      if(same(s.a,s.b) && s.radius>.08f && s.tint.y>.9f && s.tint.z>.9f)lit=true;
     assert(lit);
    }
    if(tick%9==0)
    {
     // Sample the same age from a reused, unrelated playback buffer.
     sample(again,i,tier,.95f,{0,-14,1},{},{});
     inspect(again);
     sample(again,i,tier,age,Torso,{},Palm);
     assert(frame.size()==again.size());
     for(std::size_t k=0;k<frame.size();++k)
     {
      const auto& a=frame[k];const auto& b=again[k];
      assert(same(a.a,b.a) && same(a.b,b.b) && same(a.tint,b.tint) && a.radius==b.radius);
     }
     const auto path=geometry(frame);
     motion.insert(path);
     preview.insert(preview.end(),path.begin(),path.end());
     if(age>=SkillAnimation::Contact)combat.insert(combat.end(),path.begin(),path.end());
    }
   }
   assert(motion.size()>=7);
   assert(previews.insert(preview).second && contacts.insert(combat).second);
   for(V target:{V{},V{0,0,1},V{-1.8f,.23f,1.1f},V{1,-19,2}})
   {
    sample(frame,i,tier,SkillAnimation::Contact,target,{},{});
    assert(!frame.empty());
    inspect(frame);
   }
   for(float age:{-1.f,0.f,Duration,Duration+1.f,std::numeric_limits<float>::quiet_NaN()})
   {
    sample(frame,i,tier,.45f,Torso,{},Palm);
    sample(frame,i,tier,age,Torso,{},Palm);
    assert(frame.empty());
   }
  }
 for(int i:{-1,0,CryptSkills::Count})
  for(int tier:{-1,0,3})
  {
   sample(frame,0,0,.45f,Torso,{},Palm);
   sample(frame,i,tier,.45f,Torso,{},Palm);
   assert(frame.empty()==(i!=0 || tier!=0));
  }
 assert(previews.size()==CryptSkills::Count*3 && contacts.size()==CryptSkills::Count*3);
 std::cout<<previews.size()<<" distinct skill previews and impact sequences, peak "<<peak<<" strokes\n";
}
