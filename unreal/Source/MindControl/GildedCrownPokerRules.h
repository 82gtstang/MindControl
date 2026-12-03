#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <vector>
namespace GildedCrown {
using Score = std::array<int,6>;
// Cards 0..51: rank = card % 13 + 2, suit = card / 13.
inline Score Five(const std::array<int,5>& cards) {
 int n[15]={}, suits[4]={};
 for(int c:cards){++n[c%13+2];++suits[c/13];}
 bool flush=false; for(int s:suits) flush|=s==5;
 int straight=0;
 for(int h=14;h>=5;--h){bool ok=true;for(int k=0;k<5;++k)ok &= n[h-k==1?14:h-k]>0;if(ok){straight=h;break;}}
 int four=0,three=0,pairCount=0,singleCount=0;
 std::array<int,2> pairs{};
 std::array<int,5> singles{};
 for(int r=14;r>=2;--r){
  if(n[r]==4) four=r;
  else if(n[r]==3) three=r;
  else if(n[r]==2) pairs[pairCount++]=r;
  else if(n[r]==1) singles[singleCount++]=r;
 }
 if(flush&&straight)return {8,straight,0,0,0,0};
 if(four)return {7,four,singles[0],0,0,0};
 if(three&&pairCount)return {6,three,pairs[0],0,0,0};
 if(flush)return {5,singles[0],singles[1],singles[2],singles[3],singles[4]};
 if(straight)return {4,straight,0,0,0,0};
 if(three)return {3,three,singles[0],singles[1],0,0};
 if(pairCount==2)return {2,pairs[0],pairs[1],singles[0],0,0};
 if(pairCount==1)return {1,pairs[0],singles[0],singles[1],singles[2],0};
 return {0,singles[0],singles[1],singles[2],singles[3],singles[4]};
}
inline Score Seven(const std::array<int,7>& cards){
 Score best{};
 for(int a=0;a<7;++a)for(int b=a+1;b<7;++b){
 std::array<int,5> hand{};int j=0;
 for(int i=0;i<7;++i)if(i!=a&&i!=b)hand[j++]=cards[i];
 best=std::max(best,Five(hand));}
 return best;
}
struct Seat {int committed=0;bool folded=false;Score score{};};
// Preconditions: valid cards, nonnegative commitments, at least one live
// eligible seat per contested layer. Uncalled excess is returned.
inline std::array<int,6> Settle(const std::array<Seat,6>& seats,int dealer){
 std::array<int,6> paid{};int previous=0;
 for(;;){int level=0;for(auto& s:seats)if(s.committed>previous&&(!level||s.committed<level))level=s.committed;
 if(!level)break;
 int count=0,last=-1;std::vector<int> winners;Score best{};
 for(int i=0;i<6;++i)if(seats[i].committed>=level){++count;last=i;if(!seats[i].folded){if(winners.empty()||seats[i].score>best){best=seats[i].score;winners.clear();}if(seats[i].score==best)winners.push_back(i);}}
 int pot=(level-previous)*count;previous=level;
 if(count==1){paid[last]+=pot;continue;}
 if(winners.empty()){for(int i=0;i<6;++i)if(seats[i].committed>=level)paid[i]+=pot/count;continue;}
 for(int i:winners)paid[i]+=pot/int(winners.size());
 int odd=pot%int(winners.size());
 for(int k=1;k<=6&&odd;++k){int i=(dealer+k)%6;if(std::find(winners.begin(),winners.end(),i)!=winners.end()){++paid[i];--odd;}}
 }return paid;
}
constexpr int BuyIn=50, SmallBlind=1, BigBlind=2;
}
