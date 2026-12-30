#include "StableTrade.h"
#include "StableSites.h"
#include <cassert>
#include <iostream>
using namespace StableTrade;
int main()
{
 for(int i=0;i<TownStables::Count;++i)
 {
  const auto s=TownStables::Location(i);
  const auto counter=s.at(0.,0.), delivery=s.at(TownStables::DeliveryX,0.);
  const int here=TownStables::ShopAt(counter.x,counter.y,s.floor+92.);
  assert(here==i && TownStables::ShopAt(delivery.x,delivery.y,s.floor+92.)==-1);
  Contract c;
  int gold=Price-1;
  assert(c.prompt(here,gold,1,false,false)==Action::Short);
  assert(!c.accept(here,gold,1,true) && gold==Price-1);
  gold=Price;
  assert(c.prompt(here,gold,1,false,false)==Action::Offer);
  assert(!c.accept(here,gold,1,true));
  c.offer(here,2);
  assert(c.prompt(here,gold,2.5,false,false)==Action::Confirm);
  assert(!c.accept(here+1,gold,3,true));
  assert(!c.accept(here,gold,3,false) && gold==Price);
  assert(!c.accept(here,gold,10,true));
  c.offer(here,11);
  c.update(-1,12);
  assert(!c.accept(here,gold,13,true));
  c.offer(here,14);
  --gold;
  assert(!c.accept(here,gold,15,true));
  ++gold;
  assert(c.accept(here,gold,16,true));
  assert(gold==0 && c.owned);
  assert(!c.accept(here,gold,17,true) && gold==0);
  Contract loaded;
  loaded.owned=c.owned;
  for(int j=0;j<TownStables::Count;++j)
   assert(loaded.prompt(j,gold,19,false,false)==Action::Collect);
  assert(loaded.prompt(-1,gold,20,true,false)==Action::Mount);
  assert(loaded.prompt(here,gold,21,true,true)==Action::Dismount);
  assert(loaded.prompt(-1,gold,22,false,false)==Action::None);
  assert(!inReach(delivery.x-counter.x,delivery.y-counter.y,0.));
  assert(inReach(0,132,18) && !inReach(0,132,140) && !inReach(261,0,0));
 }
 std::cout<<"Stable purchases, collection, ownership and saddle prompts passed in "<<TownStables::Count<<" locations.\n";
}
