#include "CryptAbilities.h"
#include <cassert>
#include <climits>
#include <set>
#include <string>
#include <iostream>

int main()
{
 using namespace CryptSkills;
 static_assert(static_cast<int>(Id::Siphon)==29 && static_cast<int>(Id::Cleave)==30);
 static_assert(static_cast<int>(Id::Slide)==36 && static_cast<int>(Id::Roll)==37 && Count==38);
 constexpr Id moves[]={Id::Cleave,Id::Riposte,Id::Flurry,Id::SplitShot,Id::PiercingShot,Id::ArrowRain};
 assert(std::string(Schools[0])=="Sword" && std::string(Schools[1])=="Bow");
 for(int n=0;n<Rows;++n)
 {
  const int id=30+n;
  assert(Tracks[id].Skill==moves[n] && Book[id].Step==.6f);
  assert(std::string(Tracks[id].Trigger).find(n<3?"Sword / ":"Bow / ")==0);
 }
 // Original and weapon-era saves both keep their earned ranks. Newly
 // appended moves start untrained after a restore, even after a trial.
 int previous[36]={};
 for(int i=0;i<36;++i)previous[i]=i%10;
 for(int size:{30,36})
 {
  Training migrated=Effective(Training{},true);
  migrated.Restore(99,previous,size);
  for(int i=0;i<Count;++i)assert(migrated.Ranks[i]==(i<size?previous[i]:0));
 }
 for(Id move:{Id::Slide,Id::Roll})
 {
  const auto& tiers=Tracks[static_cast<int>(move)].Tiers;
  assert(tiers[0].Kind==Effect::Stamina && tiers[0].Amount==3.f);
  assert(tiers[1].Kind==Effect::Guard && tiers[1].Amount==.25f);
  assert(tiers[2].Kind==Effect::Guard && tiers[2].Amount==(move==Id::Slide?.40f:.45f));
  assert(Effective(Training{},true).Fraction(move)==.25f);
 }
 std::set<std::string> abilities;
 for(int i=0;i<Count;++i)
 {
  Training build;
  const auto key=static_cast<Id>(i);
  for(const auto& power:Tracks[i].Tiers)
  {
   assert(power.Amount>0 && power.Description[0] && power.Name[0]);
   assert(abilities.insert(power.Name).second);
  }
  for(int step=0;step<=100;++step)
  {
   const int rank=step<=50?step:100-step;
   if(step) assert(build.Change(99,i,step<=50?1:-1));
   Training loaded;
   loaded.Restore(99,build.Ranks,Count);
   for(const auto* state:{&build,&loaded})
   {
    int n=0;
    Trigger(*state,key,[&](const Ability& a){ assert(&a==&Tracks[i].Tiers[n]); ++n; });
    assert(n==(rank>=10)+(rank>=25)+(rank>=50));
    Trigger(*state,static_cast<Id>((i+1)%Count),[](const Ability&){ assert(false); });
   }
  }
 }
 assert(abilities.size()==Count*3);
 std::cout<<abilities.size()<<" unlocks, refunds and rank restores passed\n";
 Training earned;
 for(int i=0;i<10;++i) assert(earned.Change(5,0,1));
 int fired=0;
 for(int i=0;i<Count;++i)
 {
  const auto& trial=Effective(earned,true);
  assert(trial.Ranks[i]==MaxRank);
  Trigger(trial,static_cast<Id>(i),[&](const Ability& power){
   assert(&power==&Tracks[i].Tiers[fired%3]);
   ++fired;
  });
 }
 assert(fired==Count*3 && earned.Available(5)==2);
 Training saved;
 saved.Restore(5,earned.Ranks,Count);
 assert(saved.Change(5,1,1));
 assert(Effective(saved,true).Ranks[1]==MaxRank);
 assert(Effective(saved,false).Ranks[0]==10 && Effective(saved,false).Ranks[1]==1);
 assert(Effective(saved,false).Available(5)==1 && earned.Ranks[1]==0);
 std::cout<<"Temporary ranks activate all "<<fired<<" powers without spending saved points\n";
 int level=1,xp=0,total=0;
 Training t;
 assert(!t.Change(1,0,1) && !t.Change(1,0,-1));
 for(int l=1;l<99;++l)
 {
  total+=Need(l);
  Award(level,xp,Need(l)-1);
  assert(level==l && xp==Need(l)-1);
  Award(level,xp,1);
  assert(level==l+1 && xp==0 && t.Available(level)==l*3);
 }
 assert(total<=10*(35*3+150+220));
 Award(level,xp,INT_MAX);
 assert(level==99 && xp==0 && t.Available(level)==294);
 level=1;
 Award(level,xp,150);
 assert(level==5 && xp==29 && t.Available(level)==12);
 Award(level,xp,-1);
 assert(level==5 && xp==29);
 RestoreLevel(level,xp,2,5,true);
 assert(level==4 && xp==15);
 RestoreLevel(level,xp,100,75,true);
 assert(level==99 && xp==0);
 RestoreLevel(level,xp,0,INT_MAX,false);
 assert(level==1 && xp==29);
 RestoreLevel(level,xp,45,14,false);
 assert(level==45 && xp==14);
 std::set<std::string> names;
 for(int i=0;i<Count;++i)
 {
  assert(names.insert(Book[i].Name).second && Book[i].Effect[0]);
  for(int n=1;n<=50;++n)
  {
   assert(t.Change(level,i,1));
   assert(t.Value(static_cast<Id>(i))==Book[i].Step*n);
  }
  assert(!t.Change(level,i,1));
  Training copy;
  copy.Restore(level,t.Ranks,Count);
  assert(copy.Ranks[i]==50 && copy.Available(level)==82);
  for(int n=50;n>0;--n) assert(t.Change(level,i,-1));
  assert(!t.Change(level,i,-1));
 }
 assert(!t.Change(99,-1,1) && !t.Change(99,Count,1) && !t.Change(99,0,2));
 int invalid[]={-8,INT_MAX,44,70,5};
 t.Restore(20,invalid,5);
 assert(t.Ranks[0]==0 && t.Ranks[1]==50 && t.Ranks[2]==7 && t.Available(20)==0);
 assert(!t.Change(20,3,1) && t.Change(20,1,-1) && t.Change(20,3,1));
 t.Restore(20,nullptr,0);
 assert(t.Available(20)==57);
 std::cout<<names.size()<<" skills, "<<total<<" XP to level 99, progression checks passed\n";
}
