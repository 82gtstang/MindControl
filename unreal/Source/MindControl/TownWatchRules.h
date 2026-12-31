#pragma once
#include <algorithm>
#include <cmath>

// Engine-independent decisions, with distances in world centimetres and
// deadlines in game seconds. A single blast may hit multiple townsfolk.
namespace TownWatch
{
enum class Duty { Patrol, Investigate, Fight, Return };
constexpr float MaxHP(bool guard) { return guard ? 120.f : 40.f; }
constexpr float Armor(bool guard) { return guard ? 18.f : 0.f; }
constexpr double HelpRadius=3600., Leash=4600., RecoverTime=60.;
constexpr int Responders=3;
constexpr double sq(double x) {return x*x;}
constexpr bool Nearby(double range2,double dz)
{
 return range2<=sq(HelpRadius) && std::abs(dz)<=360.;
}
constexpr bool InReach(double range2,double dz,bool sight,bool sentry)
{
 return sight && (sentry ? range2<=sq(1950.) : range2<=sq(172.) && std::abs(dz)<115.);
}
struct Response
{
 Duty duty=Duty::Patrol;
 double until=0.,nextAttack=0.,lastSeen=0.,reported=-100.,windup=0.;
 bool warned=false;
 bool Escalates(double now,bool guardHit,bool witnessed) const
 {
  return guardHit || (duty==Duty::Investigate && now<until && witnessed && now-reported>.35);
 }
 void Alert(double now,bool fight)
 {
  if(duty==Duty::Fight && !fight) return;
  if(duty!=Duty::Investigate) warned=false;
  if(duty!=Duty::Fight) {nextAttack=now+.65;windup=0.;}
  duty=fight?Duty::Fight:Duty::Investigate;
  if(fight) lastSeen=now;
  until=now+(fight?22.:18.);
  reported=now;
 }
 void StandDown()
 {
  duty=Duty::Return;
  windup=0.;
 }
 // Losing sight freezes the last known position. A search must end.
 void Update(double now,double distanceFromPost2,bool seesTarget,bool canPursue)
 {
  if(duty==Duty::Patrol || duty==Duty::Return) return;
  if(now>=until || distanceFromPost2>sq(Leash) || !canPursue) {StandDown();return;}
  if(duty!=Duty::Fight) return;
  if(seesTarget) lastSeen=now;
  else if(now-lastSeen>4.) StandDown();
 }
 bool Swing(double now,bool reachable)
 {
  if(duty!=Duty::Fight || !reachable) {windup=0.;return false;}
  if(now<nextAttack) return false;
  if(windup==0.) {windup=now+.35;return false;}
  if(now<windup) return false;
  windup=0.; nextAttack=now+1.35;
  return true;
 }
};
}
