#include "SkillAttack.h"
#include "SkillAnimation.h"
#include <cassert>
#include <iostream>

using namespace MeleeMovement;
static bool near(double a,double b){return std::abs(a-b)<.0001;}
static double weight(const Travel& move,double t)
{
 if(t<=move.start || t>=move.end)return 0.;
 if(t<move.peak)return (t-move.start)/(move.peak-move.start);
 if(t>move.brake)return (move.end-t)/(move.end-move.brake);
 return 1.;
}
int main()
{
 static_assert(SkillBook::index(2,0)==int(Id::Slide) && SkillBook::index(2,1)==int(Id::Roll));
 static_assert(SkillBook::rows(2)==8 && SkillBook::index(2,7)==int(Id::Balance));
 static_assert(SkillBook::index(2,8)==-1 && SkillBook::rows(6)==0);
 const Heading facing{1.,0.};
 for(int yaw=0;yaw<360;yaw+=15)
 {
  const double angle=yaw*std::acos(-1.)/180.;
  const Heading view{std::cos(angle),std::sin(angle)};
  for(int i=0;i<8;++i)
  {
   const double axis=i*std::acos(-1.)/4.;
   for(double strength:{.07,.3,1.})
   {
    const auto h=direction(strength*std::sin(axis),strength*std::cos(axis),view,{-500.,0.},facing);
    assert(near(h.x,std::cos(angle+axis)) && near(h.y,std::sin(angle+axis)));
   }
  }
  const auto still=direction(.02,.02,view,{0,0},facing);
  const auto moving=direction(0,0,view,{0,-175},facing);
  assert(near(still.x,1.) && near(still.y,0.) && near(moving.x,0.) && near(moving.y,-1.));
 }
 CryptSkills::Training earned;
 const auto& trial=CryptSkills::Effective(earned,true);
 for(Id id:{Id::Slide,Id::Roll})
 {
  const Travel move=motion(id);
  assert(move.cost>0.f && trial.Fraction(id)==.25f);
  assert(!SwordSlot::isBow(int(id)) && !SwordSlot::isSword(int(id)));
  for(int fps:{15,24,30,60,90,120})
  {
   double distance=0;
   for(int f=0;f<move.duration*fps;++f)
    distance+=move.speed()*weight(move,double(f)/fps/move.duration)/fps;
   assert(std::abs(distance-move.distance)<move.distance*.025);
  }
  for(int tier=0;tier<3;++tier)
  {
   SwordSlot::Sequence seq;
   assert(seq.action.assign(trial,int(id),tier));
   assert(!seq.takeContact(1.5f,SkillAnimation::Contact));
  }
 }
 std::cout<<"Slide and Roll: eight directions at 24 camera angles, idle and velocity fallbacks, six frame rates, no melee hits\n";
}
