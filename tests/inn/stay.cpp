#include "StagStay.h"
#include <cassert>
#include <iostream>

int main()
{
 using namespace StagStay;
 assert(target(-340,299,16)==Desk && target(-340,299,340)!=Desk);
 assert(target(-340,514,16)==Away && target(388,230,16)==Away);
 assert(target(-170,300,16)==Away && target(-340,214,94)==Away);
 Stay q;
 for(int bad:{-10,-1,5,7,1000})
 {
  q.load(bad);
  assert(!q.booked() && !q.busy());
 }
 int money=Price-1;
 assert(!q.open(Away) && !q.open(2) && q.open(Desk));
 assert(!q.rent(Desk,money) && money==Price-1 && !q.booked());
 q.cancel();
 assert(!q.busy() && !q.booked());
 money=Price*Rooms;
 for(int i=0;i<Rooms;++i)
 {
  const int bed=target(roomX(i),221.,343.);
  assert(bed==i && target(bedX(i),259.,341.)==i);
  assert(target(bedX(i),259.,16.)!=i && target(roomX(i),58.,342.)==Away);
  assert(!q.sleep(i) && q.open(Desk));
  q.selected=i;
  assert(!q.rent(i,money) && q.rent(Desk,money));
  assert(money==Price*(Rooms-i-1) && q.key==i);
  assert(!q.open(Desk) && !q.rent(Desk,money) && !q.sleep(Desk));
  q.load(q.key);
  for(int j=0;j<Rooms;++j)if(j!=i)assert(!q.sleep(j));
  assert(q.sleep(bed) && !q.sleep(bed) && !q.open(Desk));
  float hp=17.f,stamina=8.f;
  assert(!q.advance(.8f,hp,stamina) && q.inBed());
  q.cancel();
  assert(q.key==i && !q.busy() && hp==17.f && stamina==8.f);
  assert(q.sleep(i));
  int completions=0;
  for(int frame=0;frame<360;++frame)
  {
   if(q.advance(1.f/60.f,hp,stamina))++completions;
   if(q.sleeping())assert(q.key==i && hp==17.f && stamina==8.f);
   assert(q.shade()>=0.f && q.shade()<=1.f);
  }
  assert(completions==1 && hp==100.f && stamina==100.f && !q.busy() && !q.booked());
  assert(!q.sleep(bed));
  q.load(q.key);
  assert(!q.booked());
 }
 assert(money==0);
 for(float width:{720.f,1080.f,1600.f,2080.f,2560.f})
 {
  const Ledger page(width,720.f);
  for(int i=0;i<Rooms;++i)
  {
   const Rect r=page.room(i);
   assert(r.x>=0 && r.x+r.w<width && r.y>0 && r.y+r.h<720);
   for(int j=0;j<Rooms;++j)assert(page.room(j).hit(r.x+r.w/2,r.y+r.h/2)==(i==j));
   assert(!page.book().hit(r.x,r.y) && !page.leave().hit(r.x,r.y));
  }
  assert(page.leave().x+page.leave().w<page.book().x && page.book().y+page.book().h<720);
 }
 std::cout<<"Stag Inn passed 5 room rentals, interrupted sleep, full recovery, save/load and touch targets\n";
}
