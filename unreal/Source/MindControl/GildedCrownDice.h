#pragma once
#include <array>
#include <algorithm>
namespace CrownDice {
inline constexpr int Seats=4, Categories=6;
inline constexpr const char* Labels[Categories]={"Twin runes","Three runes","Four runes","Trail","Crown","Treasure"};
// Shared pip pattern for the world dice and touch HUD.
inline constexpr bool pip(int face,int x,int y) {
 const bool center=x==0&&y==0,corner=x!=0&&y!=0,diagonal=corner&&x==y;
 switch(face){case 1:return center;case 2:return diagonal;case 3:return center||diagonal;
 case 4:return corner;case 5:return center||corner;case 6:return x!=0;default:return false;}
}
struct Game {
 std::array<int,5> dice{};
 std::array<bool,5> held{};
 std::array<std::array<int,Categories>,Seats> scores{};
 int rolls=0, rounds=0;
 bool finished=false;
 void start(){ for(auto& s:scores)s.fill(-1); dice.fill(0);held.fill(false);rolls=rounds=0;finished=false; }
 static int points(const std::array<int,5>& values,int category){
  int freq[7]={},sum=0;for(int v:values){if(v<1||v>6)return 0;++freq[v];sum+=v;}
  if(category<3){int n=category+2;for(int v=6;v>0;--v)if(freq[v]>=n)return n*v;return 0;}
  if(category==3){for(int v=1;v<=3;++v)if(freq[v]&&freq[v+1]&&freq[v+2]&&freq[v+3])return 18;return 0;}
  if(category==4){for(int v=1;v<=6;++v)if(freq[v]==5)return 35;return 0;}
  return category==5?sum:0;
 }
 template<class R> bool roll(R random){
  if(finished||rolls>=3)return false;
  for(int i=0;i<5;++i)if(!held[i])dice[i]=random(6)+1;
  ++rolls;return true;
 }
 void toggle(int i){if(!finished&&rolls>0&&rolls<3&&i>=0&&i<5)held[i]=!held[i];}
 int total(int s)const{int x=0;for(int v:scores[s])if(v>=0)x+=v;return x;}
 bool available(int c)const{return c>=0&&c<Categories&&scores[0][c]<0;}
 template<class R> bool score(int category,R random){
  if(finished||rolls==0||!available(category))return false;
  scores[0][category]=points(dice,category);
  // Distinct virtual opponents take their own turns, holding the most common face.
  for(int s=1;s<Seats;++s){
   std::array<int,5> d{};for(auto& v:d)v=random(6)+1;
   for(int r=0;r<2;++r){
    int count[7]={};for(int v:d)++count[v];
    int best=1;for(int v=2;v<=6;++v)if(count[v]>count[best]||(s%2==0&&count[v]==count[best]))best=v;
    for(auto& v:d)if(v!=best)v=random(6)+1;
   }
   int best=-1;
   for(int c=0;c<Categories;++c)if(scores[s][c]<0&&(best<0||points(d,c)>points(d,best)))best=c;
   if(best>=0)scores[s][best]=points(d,best);
  }
  ++rounds;finished=rounds==Categories;rolls=0;held.fill(false);dice.fill(0);return true;
 }
};
// Normalized controls shared by input and rendering; landscape layout.
struct Rect { float x,y,w,h; bool hit(float u,float v)const{return u>=x&&u<=x+w&&v>=y&&v<=y+h;} };
inline Rect die(int i,float aspect=1.777778f){
 const float w=std::min(.105f,.135f/aspect),h=w*aspect;
 return {.26f+i*.12f-w*.5f,.642f+(.135f-h)*.5f,w,h};
}
inline Rect dieTarget(int i){return {.26f+i*.12f-.058f,.635f,.116f,.187f};}
// The full score row is a touch target, shared by the HUD and input.
inline Rect category(int i){return {.116f,.226f+i*.056f,.768f,.056f};}
inline Rect rollButton(){return {.125f,.846f,.47f,.082f};}
inline Rect leaveButton(){return {.615f,.846f,.26f,.082f};}
}


