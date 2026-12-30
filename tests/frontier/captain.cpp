#include "CaptainWarning.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
 using namespace CaptainWarning;
 Encounter cue;
 assert(cue.frame()==-1);
 for(int i=0;i<500;++i)cue.advance(false,400.,.05);
 assert(cue.frame()==-1 && !cue.openingSide(0.,12000.,false));
 cue.advance(true,(Notice+1.)*(Notice+1.),.03);
 assert(cue.frame()==-1);
 cue.advance(true,Notice*Notice,.16);
 assert(cue.frame()==0);
 for(int hz:{15,30,60,90,120})
 {
  Encounter duel;
  const double step=1./hz;
  for(int tick=0;tick<hz*3;++tick)
  {
   const double gap=Notice-2756.*tick*step;
   duel.advance(true,gap*gap,step);
   assert(duel.frame()>=0 && duel.frame()<Tiles*Tiles);
   assert(!duel.openingSide(0.,9000.,false));
  }
  duel.advance(true,81000000.,step+.0001);
  assert(duel.frame()==-1);
  assert(!duel.openingSide(0.,9000.,true));
  assert(!duel.openingSide(0.,NavalPlan::Range+1.,false));
  assert(!duel.openingSide(13000.,1300.,false));
  assert(duel.openingSide(-600.,9000.,false)==1);
  assert(duel.openingSide(600.,-9000.,false)==-1);
  duel.fired=true;
  duel.advance(true,Lose*Lose,.05);
  duel.advance(true,9000.,.05);
  assert(duel.frame()==-1 && !duel.openingSide(0.,9000.,false));
  duel.advance(true,Lose*Lose+1.,.05);
  duel.advance(true,1000.,.05);
  assert(duel.frame()==0 && !duel.fired);
  duel.advance(false,1000.,.05);
  assert(duel.frame()==-1);
 }
 cue.advance(true,0.,400.);
 assert(cue.age<=.1);
 cue.advance(true,std::numeric_limits<double>::infinity(),.01);
 assert(cue.frame()==-1);
 std::cout<<"Captain gesture, quiet boarding, range, stun and opening volley passed.\n";
}
