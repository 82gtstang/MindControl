#include "CoopPackets.h"
#include <cassert>
#include <limits>
#include <iostream>
using namespace CoopNet;
static bool accept(const std::vector<Byte>& bytes,bool host)
{
 Frame f;
 return decode(bytes.data(),bytes.size(),host,f);
}
int main()
{
 Frame world,guest;
 world.player={-2031098.f,1355.f,123,177,82,.45f,Byte(Motion::Sword),Torch};
 world.doors=Floor|Stone;
 world.breaches=bit(29)|bit(9);
 world.states[3]=2;world.counts[3]=1;
 world.objectives=objective(30);
 for(int i=0;i<49;++i)world.foes.push_back({Word(1000+i),{12,33,99,0,35,.55f,0,1}});
 auto data=encode(world);
 assert(data.size()<2048 && !accept(data,true));
 assert(decode(data.data(),data.size(),false,guest));
 assert(guest.player.x==world.player.x && guest.doors==5 && guest.objectives==16);
 assert(guest.foes.size()==49 && guest.foes.back().at.hp==35 && guest.foes.back().id==1048);
 for(size_t n=0;n<data.size();++n)assert(!decode(data.data(),n,false,guest));
 data.push_back(0);assert(!accept(data,false));
 world.foes.back().id=1000;assert(!accept(encode(world),false));
 world.foes.clear();world.player.hp=std::numeric_limits<float>::quiet_NaN();
 assert(!accept(encode(world),false));
 world.player.hp=50;world.player.clip=125;assert(!accept(encode(world),false));
 world.player.clip=0;world.kind=Kind::Guest;
 assert(accept(encode(world),true) && !accept(encode(world),false));
 for(Kind k:{Kind::Strike,Kind::Hurt,Kind::Use})
 {
  Frame action;
  action.kind=k;action.target=10;action.effect=1;action.rating=30;
  const bool host=k!=Kind::Hurt;
  assert(accept(encode(action),host) && !accept(encode(action),!host));
  action.effect=77;assert(!accept(encode(action),host));
  action.effect=1;action.target=0xffffffff;assert(!accept(encode(action),host));
 }
 assert(!bit(-1) && !bit(32) && !objective(15));
 std::cout<<"Co-op world, motion, combat and malformed packet tests passed\n";
}
