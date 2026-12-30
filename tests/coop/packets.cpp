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
static void seaPackets()
{
 static_assert(Version==2 && ShipCount==8 && NoShip==255);
 Frame world,copy;
 assert(world.sea.ship==NoShip && world.sea.dock==NoShip);
 assert(encode(world).size()==WorldBytes && accept(encode(world),false));
 for(int i=0;i<MaxEnemies;++i)world.foes.push_back({Word(i),{}});
 world.sea.ship=7;world.sea.dock=11;
 world.sea.left=2.6f;world.sea.right=.25f;
 for(int i=0;i<ShipCount;++i)world.sea.fleet[i]={1000.f*i,-820.f*i,-50,21.f*i,Byte(i%2)};
 auto bytes=encode(world);
 assert(bytes.size()==WorldBytes+EnemyBytes*MaxEnemies && bytes.size()<=4096);
 assert(decode(bytes.data(),bytes.size(),false,copy));
 assert(copy.sea.ship==7 && copy.sea.dock==11 && copy.sea.left==2.6f && copy.sea.right==.25f);
 for(int i=0;i<ShipCount;++i)
 {
  const auto& v=copy.sea.fleet[i];
  assert(v.x==1000.f*i && v.y==-820.f*i && v.z==-50 && v.yaw==21.f*i && v.claimed==i%2);
 }
 bytes[0]=1;assert(!accept(bytes,false));
 world.foes.push_back({100,{}});
 assert(encode(world).empty());
 world.foes.clear();
 const auto rejects=[&](Voyage bad){Frame f;f.sea=bad;assert(!accept(encode(f),false));};
 Voyage bad;
 bad.ship=8;rejects(bad);
 bad={};bad.dock=12;rejects(bad);
 bad={};bad.left=-.01f;rejects(bad);
 bad={};bad.right=3.1f;rejects(bad);
 bad={};bad.fleet[3].yaw=361;rejects(bad);
 bad={};bad.fleet[2].z=std::numeric_limits<float>::infinity();rejects(bad);
 bad={};bad.fleet[7].claimed=2;rejects(bad);

 for(int ship=0;ship<ShipCount;++ship)for(Byte bank:{Byte(0),Byte(1)})
 {
  Frame request;
  request.kind=Kind::Use;request.target=Word(ship);
  request.effect=Byte(bank?Action::FireStarboard:Action::FirePort);
  bytes=encode(request);
  assert(bytes.size()==7 && accept(bytes,true) && !accept(bytes,false));
  request.target=ShipCount;assert(!accept(encode(request),true));
  Frame volley;
  volley.kind=Kind::Volley;volley.target=Word(ship);volley.effect=bank;
  volley.shots[0]={2000000,-40000,333,150,-5600,1300};
  volley.shots[1]={1999010,-40000,333,-500,-5700,1500};
  bytes=encode(volley);
  assert(bytes.size()==55 && !accept(bytes,true));
  assert(decode(bytes.data(),bytes.size(),false,copy));
  assert(copy.kind==Kind::Volley && copy.effect==bank && copy.target==Word(ship));
  assert(copy.shots[0].x==2000000 && copy.shots[0].vy==-5600 && copy.shots[1].vz==1500);
  for(size_t n=0;n<bytes.size();++n)assert(!decode(bytes.data(),n,false,copy));
  bytes.push_back(0);assert(!accept(bytes,false));
  volley.effect=2;assert(!accept(encode(volley),false));
  volley.effect=bank;volley.target=ShipCount;assert(!accept(encode(volley),false));
  volley.target=Word(ship);
  for(float v:{-20001.f,20001.f,std::numeric_limits<float>::quiet_NaN()})
  {
   volley.shots[1].vx=v;assert(!accept(encode(volley),false));
  }
  volley.shots[1].vx=20000.f;assert(accept(encode(volley),false));
  volley.shots[0].x=5000001.f;assert(!accept(encode(volley),false));
 }
 // A guest cannot smuggle a fleet snapshot into a pose message.
 world.kind=Kind::Guest;
 bytes=encode(world);
 assert(bytes.size()==29 && accept(bytes,true));
 bytes.resize(bytes.size()+VoyageBytes);assert(!accept(bytes,true));
}
int main()
{
 seaPackets();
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
 std::cout<<"Co-op world, crew, volleys, motion, combat and malformed packet tests passed\n";
}
