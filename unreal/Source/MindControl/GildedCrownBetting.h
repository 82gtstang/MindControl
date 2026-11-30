#pragma once
#include <array>
#include <algorithm>
namespace GildedCrown {
enum class Action { Fold, Check, Call, RaiseTo };
struct BettingSeat { int stack=50, street=0, total=0; bool folded=false, pending=true; int lastActedBet=-1; };
struct BettingRound {
 std::array<BettingSeat,6> seats{};
 int current=0, minRaise=2, actor=-1;
 bool finished=false;
 void Pay(int i,int amount){auto& s=seats[i];s.stack-=amount;s.street+=amount;s.total+=amount;}
 bool Active(int i) const {return !seats[i].folded&&seats[i].stack>0;}
 void Advance(int from){
  int live=0, able=0;for(int i=0;i<6;++i){live+=!seats[i].folded;able+=Active(i);}
  actor=-1;
  if(live>1)for(int k=1;k<=6;++k){int i=(from+k)%6;auto& s=seats[i];if(Active(i)&&(s.street<current||(able>1&&s.pending))){actor=i;break;}}
  finished=actor<0;
 }
 void BeginStreet(int dealer,bool preflop){
  current=0;minRaise=2;finished=false;
  for(auto& s:seats){s.street=0;s.pending=true;s.lastActedBet=-1;}
  if(preflop){int sb=(dealer+1)%6,bb=(dealer+2)%6;Pay(sb,std::min(1,seats[sb].stack));Pay(bb,std::min(2,seats[bb].stack));current=2;Advance(bb);}
  else Advance(dealer);
 }
 bool Apply(int i,Action action,int target=0){
  if(finished||i!=actor||i<0||i>=6||!Active(i))return false;
  auto& s=seats[i];int due=std::max(0,current-s.street);
  if(action==Action::Fold)s.folded=true;
  else if(action==Action::Check){if(due)return false;}
  else if(action==Action::Call){if(!due)return false;Pay(i,std::min(due,s.stack));}
  else if(action==Action::RaiseTo){
   if(target<=current||target-s.street>s.stack)return false;
   if(s.lastActedBet>=0&&current-s.lastActedBet<minRaise)return false;
   bool opponent=false;for(int j=0;j<6;++j)if(j!=i&&Active(j))opponent=true;
   if(!opponent)return false;
   int increment=target-current;
   bool full=increment>=minRaise;
   if(!full&&target-s.street!=s.stack)return false;
   Pay(i,target-s.street);current=target;
   if(full){minRaise=increment;for(int j=0;j<6;++j)if(j!=i&&Active(j)){seats[j].pending=true;seats[j].lastActedBet=-1;}}
  }else return false;
  s.pending=false;s.lastActedBet=current;Advance(i);return true;
 }
};
}
