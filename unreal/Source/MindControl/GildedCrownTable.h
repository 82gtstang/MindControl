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
 template<class Random> void Start(Random random,int button,int playerStack){
  round=BettingRound{}; round.seats[0].stack=playerStack;
  dealer=button%6;street=0;complete=false;payout.fill(0);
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
 bool Act(int seat,Action action,int target=0){if(complete||!round.Apply(seat,action,target))return false;Advance();return true;}
 int VisibleCards()const{return street==0?0:street+2;}
 template<class Random> void NPC(Random random){
  int i=round.actor;if(complete||i<=0)return;
  auto& s=round.seats[i];int due=round.current-s.street;
  bool strong=hole[i][0]%13==hole[i][1]%13||hole[i][0]%13+hole[i][1]%13>17;
  if(street>0){std::array<int,5> hand{hole[i][0],hole[i][1],board[0],board[1],board[2]};strong=Five(hand)[0]>=1;}
  if(strong&&random(5)==0&&Act(i,Action::RaiseTo,round.current+round.minRaise))return;
  if(due>0&&due>4&&!strong&&random(3)==0){Act(i,Action::Fold);return;}
  Act(i,due>0?Action::Call:Action::Check);
 }
};
}
