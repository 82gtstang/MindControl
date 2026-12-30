#pragma once
#include <cmath>

namespace StableTrade
{
inline constexpr int Price=20;
inline constexpr double Reach=260.;
inline constexpr float Canter=1120.f;
enum class Action { None, Offer, Confirm, Collect, Mount, Dismount, Short };
struct Contract
{
 bool owned=false;
 int desk=-1;
 double expires=0.;
 void cancel(){desk=-1;expires=0.;}
 void update(int here,double now)
 {
  if(here!=desk || now>=expires)cancel();
 }
 Action prompt(int here,int gold,double now,bool beside,bool riding) const
 {
  if(riding)return Action::Dismount;
  if(owned && beside)return Action::Mount;
  if(here<0)return Action::None;
  if(owned)return Action::Collect;
  if(gold<Price)return Action::Short;
  return desk==here && now<expires?Action::Confirm:Action::Offer;
 }
 void offer(int here,double now){desk=here;expires=now+8.;}
 // Revalidate on delivery. A failed spawn cannot consume the player's money.
 bool accept(int here,int& gold,double now,bool delivered)
 {
  if(!delivered || prompt(here,gold,now,false,false)!=Action::Confirm)return false;
  gold-=Price;
  owned=true;
  cancel();
  return true;
 }
};
inline bool inReach(double dx,double dy,double dz)
{
 return std::abs(dz)<85. && dx*dx+dy*dy<=Reach*Reach;
}
}
