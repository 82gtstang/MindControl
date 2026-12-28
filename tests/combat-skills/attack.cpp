#include "SkillAttack.h"
#include "SkillAnimation.h"
#include <cassert>
#include <iostream>
int main()
{
 using namespace SwordSlot;
 using namespace CryptSkills;
 Training earned;
 const auto& build=Effective(earned,true);
 for(int i=0;i<Count;++i)
 {
  const Skill id=static_cast<Skill>(i);
  assert(range(id,build)>0 && multiplier(id)>0 && aimCosine(id)>=-1 && aimCosine(id)<1);
  if(SkillBook::isMagic(i))continue;
  for(int tier=0;tier<TierCount;++tier)
   for(int fps:{1,5,15,30,60,120})
   {
    Sequence seq;
    assert(seq.action.assign(build,i,tier));
    assert(seq.active() && !seq.action.available(earned));
    int contacts=0;
    for(int f=0;f<=fps*2;++f)
    {
     const float t=float(f)/fps;
     while(seq.takeContact(t,SkillAnimation::Contact))
     {
      assert(t>=.45f+.2f*contacts);
      ++contacts;
     }
    }
    assert(contacts==(MeleeMovement::isMove(i)?0:id==Skill::Flurry?3:1));
    seq.reset();
    assert(!seq.active() && !seq.takeContact(1.f,SkillAnimation::Contact));
   }
 }
 for(int i=int(Skill::Cleave);i<=int(Skill::ArrowRain);++i)
 {
  assert(isSword(i)==(i<=int(Skill::Flurry)));
  assert(isBow(i)==(i>=int(Skill::SplitShot)));
 }
 assert(secondary(Skill::Cleave,1,.16,0,0,0));
 assert(!secondary(Skill::Cleave,1,-.1,0,0,0));
 assert(!secondary(Skill::Riposte,1,1,1,0,0));
 assert(!secondary(Skill::Flurry,1,1,1,0,0));
 assert(secondary(Skill::SplitShot,2,.8,0,0,0));
 assert(!secondary(Skill::SplitShot,3,.99,0,0,0));
 assert(!secondary(Skill::SplitShot,1,-.9,0,0,0));
 assert(secondary(Skill::PiercingShot,2,1,500,64*64,0));
 assert(!secondary(Skill::PiercingShot,1,1,500,66*66,0));
 assert(!secondary(Skill::PiercingShot,1,1,-10,0,0));
 assert(secondary(Skill::ArrowRain,3,0,0,0,274*274));
 assert(!secondary(Skill::ArrowRain,3,0,0,0,276*276));
 std::cout<<(Count-Rows)*TierCount<<" attack bindings at six frame rates, three Flurry contacts, cone, fan, line and radius passed\n";
}
