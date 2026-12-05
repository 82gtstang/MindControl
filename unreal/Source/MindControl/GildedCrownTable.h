#pragma once
#include "GildedCrownBetting.h"
#include "GildedCrownPokerRules.h"
namespace GildedCrown {
struct Table {
 BettingRound round;
 std::array<std::array<int,2>,6> hole{};
 std::array<int,5> board{};
 int dealer=0, street=0;
 bool complete=false;
 std::array<int,6> payout{};
 // Record accepted actions before Advance resets street contributions.
 std::array<int,6> lastAction{};
 std::array<int,6> lastAmount{};
 template<class Random> void Start(Random random,int button,int playerStack){
  round=BettingRound{}; round.seats[0].stack=playerStack;
  dealer=button%6;street=0;complete=false;payout.fill(0);lastAction.fill(0);lastAmount.fill(0);
  std::array<int,52> deck{};for(int i=0;i<52;++i)deck[i]=i;
  for(int i=51;i>0;--i)std::swap(deck[i],deck[random(i+1)]);
  int k=0;for(int j=0;j<2;++j)for(int i=0;i<6;++i)hole[i][j]=deck[k++];
  for(int i=0;i<5;++i)board[i]=deck[k++];
  round.BeginStreet(dealer,true);Advance();
 }
 void Advance(){
  while(round.finished&&!complete){
   int live=0;for(auto& s:round.seats)live+=!s.folded;
   if(live==1||street==3){
    std::array<Seat,6> results{};
    for(int i=0;i<6;++i){auto& s=round.seats[i];results[i]={s.total,s.folded,Seven({hole[i][0],hole[i][1],board[0],board[1],board[2],board[3],board[4]})};}
    payout=Settle(results,dealer);for(int i=0;i<6;++i)round.seats[i].stack+=payout[i];
    complete=true;break;
   }
   ++street;round.BeginStreet(dealer,false);
  }
 }
 bool Act(int seat,Action action,int target=0){
  if(complete||seat<0||seat>=6)return false;
  const int before=round.seats[seat].street;
  if(!round.Apply(seat,action,target))return false;
  lastAction[seat]=action==Action::Fold?1:action==Action::Check?2:action==Action::Call?3:4;
  lastAmount[seat]=action==Action::RaiseTo?round.seats[seat].street:round.seats[seat].street-before;
  Advance();return true;
 }
 int VisibleCards()const{return street==0?0:street+2;}
 template<class Random> double Equity(int seat,int opponents,Random& random) const {
  const int visible=VisibleCards();
  std::array<bool,52> known{};
  for(int card:hole[seat]) known[card]=true;
  for(int i=0;i<visible;++i) known[board[i]]=true;
  std::array<int,52> pool{};
  int available=0;
  for(int card=0;card<52;++card) if(!known[card]) pool[available++]=card;

  constexpr int samples=72;
  double share=0.;
  for(int sample=0;sample<samples;++sample){
   auto remaining=pool;
   int next=0;
   auto draw=[&](){
    const int pick=next+random(available-next);
    std::swap(remaining[next],remaining[pick]);
    return remaining[next++];
   };
   std::array<int,7> cards{hole[seat][0],hole[seat][1]};
   for(int i=0;i<5;++i) cards[i+2]=i<visible?board[i]:draw();
   const auto ours=Seven(cards);
   int tied=1;
   for(int opponent=0;opponent<opponents;++opponent){
    cards[0]=draw();
    cards[1]=draw();
    const auto theirs=Seven(cards);
    if(theirs>ours){tied=0;break;}
    if(theirs==ours) ++tied;
   }
   if(tied) share+=1./tied;
  }
  return share/samples;
 }
 template<class Random> void NPC(Random random){
  const int seat=round.actor;
  if(complete||seat<=0) return;
  const auto& player=round.seats[seat];
  const int due=std::min(player.stack,std::max(0,round.current-player.street));
  const int maximumContribution=player.total+player.stack;
  int opponents=0,pot=0,opponentsWithChips=0;
  for(int i=0;i<6;++i){
   const auto& other=round.seats[i];
   pot+=std::min(other.total,maximumContribution);
   if(i==seat||other.folded) continue;
   ++opponents;
   if(other.stack>0) ++opponentsWithChips;
  }
  if(!opponents) return;
  const int first=(dealer+(street==0?3:1))%6;
  const int position=(seat-first+6)%6;
  const double equity=Equity(seat,opponents,random);
  const double odds=due?double(due)/(pot+due):0.;
  // Tight seats value a margin over pot odds. Late position permits closer calls.
  constexpr std::array<double,6> caution{0.,.07,.045,.085,.035,.06};
  const double margin=caution[seat]-.006*position;
  const double fairShare=1./(opponents+1);
  const double callThreshold=std::max(odds+margin,fairShare*(street==0?.55:.42));
  if(due>0&&equity<callThreshold){Act(seat,Action::Fold);return;}

  const bool value=equity>std::max(fairShare+.19,odds+.19);
  const bool bluff=street>0&&due==0&&position>=3&&opponentsWithChips<=2&&
   equity>=fairShare*.52&&random(100)<(seat==4?13:6);
  if((value||bluff)&&opponentsWithChips){
   const int raise=std::max(round.minRaise,(pot+due)*(value?2:1)/3);
   const int target=std::min(player.street+player.stack,round.current+raise);
   if(Act(seat,Action::RaiseTo,target)) return;
  }
  Act(seat,due?Action::Call:Action::Check);
 }
};
}
