#include "GildedCrownDice.h"
#include <cassert>
#include <random>
int main(){
 using namespace CrownDice;
 std::mt19937 rng(42);auto rand=[&](int n){return int(rng()%n);};
 Game g;g.start();assert(!g.score(0,rand));assert(g.roll(rand));int first=g.dice[0];g.toggle(0);
 assert(g.roll(rand));assert(g.dice[0]==first);assert(g.roll(rand));assert(!g.roll(rand));
 for(int c=0;c<Categories;++c){if(c)assert(g.roll(rand));assert(g.score(c,rand));assert(!g.available(c));}
 assert(g.finished);assert(!g.roll(rand));assert(!g.score(0,rand));
 for(int s=0;s<Seats;++s)for(int c=0;c<Categories;++c)assert(g.scores[s][c]>=0);
 assert(Game::points({6,6,6,6,6},4)==35);assert(Game::points({1,2,3,4,6},3)==18);
 assert(Game::points({6,6,4,2,1},0)==12);assert(Game::points({6,6,4,2,1},1)==0);
 g.start();assert(g.rounds==0&&!g.finished&&g.available(0));
 // Hold/release independently after either roll; previews never commit a score.
 auto next=[n=0](int)mutable{return n++%6;};
 g.start();g.toggle(0);assert(!g.held[0]);assert(g.roll(next));
 const auto a=g.dice;g.toggle(0);g.toggle(2);assert(g.roll(next));
 assert(g.dice[0]==a[0]&&g.dice[2]==a[2]);
 assert(g.rolls==2&&g.rounds==0&&g.available(0));
 g.toggle(0);g.toggle(1);const auto b=g.dice;
 assert(g.roll(next));assert(g.dice[1]==b[1]&&g.dice[2]==b[2]);
 assert(g.rolls==3&&!g.roll(next));g.toggle(2);assert(g.held[2]);
 assert(g.score(5,next));assert(!g.available(5)&&g.rolls==0&&g.rounds==1);
 for(bool h:g.held)assert(!h);
 assert(!g.score(0,next));assert(g.roll(next));assert(!g.score(5,next));
 assert(g.score(0,next)); // zero/low scores are valid ledger entries
 assert(g.rounds==2);
 auto overlaps=[](Rect a,Rect b){return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;};
 for(float aspect:{1.f,1.33f,1.777778f,2.4f})for(int i=0;i<5;++i){
  auto r=die(i,aspect),t=dieTarget(i);
  assert(t.hit(r.x,r.y)&&t.hit(r.x+r.w,r.y+r.h));
  assert(t.hit(r.x+r.w/2,.808f));
  assert(!overlaps(t,rollButton())&&!overlaps(t,leaveButton()));
  for(int j=0;j<Categories;++j)assert(!overlaps(t,category(j)));
  for(int j=i+1;j<5;++j)assert(!overlaps(t,dieTarget(j)));
 }
 for(int i=0;i<Categories;++i){auto r=category(i);assert(r.hit(.51f,r.y+r.h/2));}

}

