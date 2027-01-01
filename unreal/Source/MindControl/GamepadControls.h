#pragma once

#include "CoopMenu.h"
#include "GunnerLoad.h"
#include "QuickSpells.h"
#include "TravelMap.h"

namespace HeroPad
{
// Outside the touch finger range and distinct from mouse map/weapon gestures.
inline constexpr int Pointer=101, Aim=102, Attack=103, Port=104, Starboard=105;

// Some Android drivers supply an axis, others a button, some both. Combine
// them before dispatch so one squeeze can never start two attacks.
struct Trigger
{
 bool held=false,blocked=false;
 int update(bool digital,float value)
 {
  if(blocked)
  {
   if(!digital && value<.22f)blocked=false;
   return 0;
  }
  const bool down=digital || value>=(held?.22f:.42f);
  if(held==down)return 0;
  held=down;
  return down?1:-1;
 }
 void cancel(){held=false;blocked=true;}
};

enum class BowAction { Ignore, Draw, Shoot, Release };
inline BowAction bowAction(int edge,int owner,bool leftHeld,float cooldown)
{
 // LT owns the sight across multiple shots. RT alone owns a single draw.
 if(edge>0 && owner==Aim && leftHeld && cooldown<=0.f)return BowAction::Shoot;
 if(edge>0 && owner<0 && !leftHeld)return BowAction::Draw;
 if(edge<0 && owner==Attack)return BowAction::Release;
 return BowAction::Ignore;
}

struct Cursor
{
 // Normalized coordinates survive rotation and fold/unfold viewport changes.
 double x=.5,y=.5;
 bool active=false,pressed=false;
 void center(CoopUI::Box box,double width,double height)
 {
  x=(box.x+box.w*.5)/width;
  y=(box.y+box.h*.5)/height;
 }
 void nudge(double dx,double dy,double aspect)
 {
  x=std::clamp(x+dx/aspect,0.,1.);
  y=std::clamp(y+dy,0.,1.);
 }
 bool move(double right,double up,double seconds,double aspect,double speed)
 {
  const double length=std::hypot(right,up);
  if(!(length>.16) || !std::isfinite(length) || !(aspect>0.))return false;
  const double strength=(std::min(length,1.)-.16)/.84;
  const double step=speed*strength*strength*std::clamp(seconds,0.,.06)/length;
  nudge(right*step,-up*step,aspect);
  return true;
 }
};

inline void map(TravelMap::Gesture& gesture,bool below,bool local)
{
 using TravelMap::Page;
 if(gesture.page!=Page::Closed){gesture.reset();return;}
 // View toggles a pinned map. The touch hold timer remains independent.
 gesture.page=below?Page::Dungeon:local?Page::Town:Page::Realm;
 gesture.owner=-1;
}

inline int nextSpell(const SpellShortcuts::Bar& bar,int selected,int level)
{
 const int current=bar.find(selected);
 for(int i=1;i<=SpellShortcuts::Count;++i)
 {
  const int id=bar.at((current+i)%SpellShortcuts::Count);
  if(SpellShortcuts::learned(id,level))return id;
 }
 return -1;
}

// A second bumper tap completes the ram stroke. The gunner still has to
// load, ram and hold through the fuse, with normal per-bank cooldowns.
inline void releaseBank(GunnerLoad::Controls& guns,int side)
{
 const bool ram=guns.step(side)==GunnerLoad::Step::Ram;
 guns.release(side<0?Port:Starboard,0.,ram?-1.:0.);
}
}
