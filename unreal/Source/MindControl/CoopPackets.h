#pragma once
#include "CoopFraming.h"
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

// Bounded, versioned application messages shared by nearby and online play.
// Never send actor pointers, object paths, save files or native struct padding.
namespace CoopNet
{
using Byte=std::uint8_t;
using Word=std::uint32_t;
constexpr Byte Version=CoopFraming::Version;
constexpr int Quests=5,MaxEnemies=96;
inline constexpr Byte NoShip=255;
constexpr int ShipCount=8;
enum class Kind : Byte { World=1, Guest, Strike, Hurt, Use, Volley };
enum class Action : Byte { Talk, Collect, Passage, Stone, Shelf, FirePort, FireStarboard };
enum class Motion : Byte { Idle, Walk, Run, Leap, Swim, Float, Attack, Sword, Cast, Sit, Ride };
enum Flags : Byte { Veiled=1,Torch=2,Aboard=4 };
enum Doors : Byte { Floor=1,Shelf=2,Stone=4,Locked=8 };
struct Pose
{
 float x=0,y=0,z=0,yaw=0,hp=0,phase=0;
 Byte clip=0,flags=0;
};
struct Enemy
{
 Word id=0;
 Pose at;
};
// Only the host sends ship poses, reload clocks and accepted trajectories.
// A guest can request a particular cannon bank, never an origin or velocity.
struct Vessel
{
 float x=0,y=0,z=0,yaw=0;
 Byte claimed=0;
};
struct Voyage
{
 Byte ship=NoShip,dock=NoShip;
 float left=0,right=0;
 Vessel fleet[ShipCount]{};
};
struct Shot
{
 float x=0,y=0,z=0,vx=0,vy=0,vz=0;
};
constexpr size_t VoyageBytes=10+17*ShipCount;
constexpr size_t EnemyBytes=30;
constexpr size_t WorldBytes=47+2*Quests+VoyageBytes;
static_assert(WorldBytes+MaxEnemies*EnemyBytes<=4096);
struct Frame
{
 Kind kind=Kind::World;
 Pose player;
 Byte weapon=0;
 Word breaches=0,objectives=0,cleared=0;
 Byte doors=0,states[Quests]={},counts[Quests]={},issuers[Quests]={};
 float minutes=0;
 std::vector<Enemy> foes;
 Word target=0;
 float rating=0,dex=0;
 Byte effect=0;
 Voyage sea;
 Shot shots[2]{};
};
inline Word bit(int index) {return index>=0 && index<32 ? Word(1)<<index : 0;}
inline Word objective(int id)
{
 switch(id)
 {
  case 10:case 11:case 12:return bit(id-10);
  case 20:case 30:case 40:return bit(id/10+1);
  default:return 0;
 }
}
struct Writer
{
 std::vector<Byte> bytes;
 void put(Byte value){bytes.push_back(value);}
 void put32(Word value){for(int i=0;i<4;++i)put(Byte(value>>(8*i)));}
 void real(float value){Word temp;static_assert(sizeof(value)==4);std::memcpy(&temp,&value,4);put32(temp);}
 void pose(const Pose& p)
 {
  real(p.x); real(p.y); real(p.z); real(p.yaw); real(p.hp); real(p.phase); put(p.clip); put(p.flags);
 }
};
inline std::vector<Byte> encode(const Frame& f)
{
 if(f.foes.size()>MaxEnemies)return {};
 Writer w;
 w.bytes.reserve(f.kind==Kind::World?WorldBytes+f.foes.size()*EnemyBytes:64);
 w.put(Version);w.put(Byte(f.kind));
 if(f.kind==Kind::World || f.kind==Kind::Guest)
 {
  w.pose(f.player);w.put(f.weapon);
  if(f.kind==Kind::World)
  {
   w.put32(f.breaches);w.put32(f.objectives);w.put32(f.cleared);w.put(f.doors);w.real(f.minutes);
   for(int i=0;i<Quests;++i){// Low two bits retain the quest state. Zero origin means a direct job.
    if(f.states[i]>2 || f.issuers[i]>9 || (!f.states[i] && f.issuers[i]))return {};
    w.put(Byte(f.states[i]|(f.issuers[i]<<2)));w.put(f.counts[i]);}
   w.put(Byte(f.foes.size()));
   for(const auto& foe:f.foes){w.put32(foe.id);w.pose(foe.at);}
   w.put(f.sea.ship);w.put(f.sea.dock);
   w.real(f.sea.left);w.real(f.sea.right);
   for(const auto& v:f.sea.fleet)
   {
    w.real(v.x);w.real(v.y);w.real(v.z);w.real(v.yaw);w.put(v.claimed);
   }
  }
 }
 else
 {
  w.put32(f.target);w.put(f.effect);
  if(f.kind==Kind::Volley)
  {
   for(const auto& s:f.shots)
   {
    w.real(s.x);w.real(s.y);w.real(s.z);w.real(s.vx);w.real(s.vy);w.real(s.vz);
   }
  }
  else if(f.kind!=Kind::Use){w.real(f.rating);w.real(f.dex);}
 }
 return w.bytes;
}
struct Reader
{
 const Byte* data;
 size_t left;
 bool ok=true;
 Byte get(){if(!left){ok=false;return 0;}--left;return *data++;}
 Word get32(){Word value=0;for(int i=0;i<4;++i)value|=Word(get())<<(8*i);return value;}
 float real(float low,float high)
 {
  const Word temp=get32();
  float value;
  std::memcpy(&value,&temp,4);
  if(!std::isfinite(value) || value<low || value>high)ok=false;
  return value;
 }
 void position(float& x,float& y,float& z)
 {
  x=real(-5000000,5000000);y=real(-5000000,5000000);z=real(-500000,500000);
 }
 Pose pose(bool player)
 {
  Pose p;
  position(p.x,p.y,p.z);
  p.yaw=real(-360,360);p.hp=real(0,player?100:5000);p.phase=real(0,1);
  p.clip=get();p.flags=get();
  if(p.clip>(player?Byte(Motion::Ride):8) || p.flags>(player?7:1))ok=false;
  return p;
 }
};
inline bool decode(const Byte* bytes,size_t length,bool asHost,Frame& f)
{
 if(!bytes || length<2 || length>4096)return false;
 Reader r{bytes,length};
 if(r.get()!=Version)return false;
 f.kind=Kind(r.get());
 if(asHost ? (f.kind!=Kind::Guest && f.kind!=Kind::Strike && f.kind!=Kind::Use) :
             (f.kind!=Kind::World && f.kind!=Kind::Hurt && f.kind!=Kind::Volley))return false;
 if(f.kind==Kind::World || f.kind==Kind::Guest)
 {
  f.player=r.pose(true); f.weapon=r.get();
  if(!r.ok || f.weapon>4)return false;
  if(f.kind==Kind::World)
  {
   f.breaches=r.get32(); f.objectives=r.get32(); f.cleared=r.get32();
   f.doors=r.get(); f.minutes=r.real(0,1.e10f);
   if(f.doors>15 || f.objectives>63 || f.cleared>1023 || f.breaches>=bit(30))return false;
   for(int i=0;i<Quests;++i)
   {
    const Byte record=r.get();
    f.states[i]=record&3;f.issuers[i]=record>>2;f.counts[i]=r.get();
    if(f.issuers[i]>9 || (!f.states[i] && f.issuers[i]))return false;
    if(f.states[i]>2 || f.counts[i]>(i<2?3:1))return false;
   }
   const int count=r.get();
   if(!r.ok || count>MaxEnemies || r.left!=size_t(count)*EnemyBytes+VoyageBytes)return false;
   f.foes.clear();f.foes.reserve(count);
   for(int i=0;i<count;++i)
   {
    Enemy enemy;
    enemy.id=r.get32();enemy.at=r.pose(false);
    if(!r.ok || enemy.id>2000)return false;
    for(const auto& seen:f.foes)if(seen.id==enemy.id)return false;
    f.foes.push_back(enemy);
   }
   auto& sea=f.sea;
   sea.ship=r.get();sea.dock=r.get();
   if((sea.ship!=NoShip && sea.ship>=ShipCount) || (sea.dock!=NoShip && sea.dock>=12))return false;
   sea.left=r.real(0,3);sea.right=r.real(0,3);
   for(auto& v:sea.fleet)
   {
    r.position(v.x,v.y,v.z);
    v.yaw=r.real(-360,360);v.claimed=r.get();
    if(!r.ok || v.claimed>1)return false;
   }
  }
 }
 else
 {
  f.target=r.get32(); f.effect=r.get();
  if(f.target>2000)return false;
  if(f.kind==Kind::Use)
  {
   if(f.effect>Byte(Action::FireStarboard))return false;
   if(f.effect>=Byte(Action::FirePort) && f.target>=ShipCount)return false;
  }
  else if(f.kind==Kind::Volley)
  {
   if(f.target>=ShipCount || f.effect>1)return false;
   for(auto& s:f.shots)
   {
    r.position(s.x,s.y,s.z);
    s.vx=r.real(-20000,20000);s.vy=r.real(-20000,20000);s.vz=r.real(-20000,20000);
   }
  }
  else
  {
   f.rating=r.real(0,500);f.dex=r.real(0,500);
   if(f.effect>3)return false;
  }
 }
 return r.ok && r.left==0;
}
}
