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
 for(int i=0;i<5;++i){auto r=die(i);assert(r.hit(r.x+r.w/2,r.y+r.h/2));}
}
