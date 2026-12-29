#include "GrimoireLayout.h"
#include "Spellcraft.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using Grimoire::Layout;
using Grimoire::Rect;

static bool separate(Rect a,Rect b)
{
 return a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y;
}

static void checkButtons(const Layout& layout,const std::vector<Rect>& buttons)
{
 for(auto a=buttons.begin();a!=buttons.end();++a)
 {
  assert(a->x>=0 && a->y>=0 && a->x+a->w<=layout.width && a->y+a->h<=layout.height);
  assert(a->w>0 && a->h>0);
  assert(a->hit(a->cx(),a->cy()) && a->hit(a->x,a->y));
  assert(!a->hit(a->x+a->w,a->cy()) && !a->hit(a->cx(),a->y+a->h));
  assert(!a->hit(a->x-1,a->cy()) && !a->hit(a->cx(),a->y-1));
  for(auto b=a+1;b!=buttons.end();++b)assert(separate(*a,*b));
 }
}

static void checkViewport(float width,float height)
{
 const Layout full(width,height);
 const Layout book(width,height,true);
 const float side=std::min(width*.058f,height*.09f);
 const Rect pageBounds=book.box(0,0,1200,740);
 assert(!full.bar && book.bar && full.oy>=0 && book.oy>=0);
 assert(book.slotSize()==side && book.slot(-1).w==0 && book.slot(9).w==0);
 for(int i=0;i<9;++i)
 {
  const Rect pocket=book.slot(i);
  const float cx=width*.5f+(i-4)*side,cy=height-.56f*side;
  assert(std::abs(pocket.cx()-cx)<.001f && std::abs(pocket.cy()-cy)<.001f);
  assert(std::abs(pocket.w-.96f*side)<.001f && pocket.w==pocket.h);
  assert(pageBounds.y+pageBounds.h<pocket.y && separate(pocket,full.quick()));
  assert(book.spellRowAt(cx,cy)==-1);
  assert(book.slotAt(cx,cy)==i && book.slotAt(cx,pocket.y-1)==-1);
  for(float sign:{-1.f,1.f})
  {
   assert(book.slotAt(cx+sign*side*.47f,cy+sign*side*.47f)==i);
   assert(book.slotAt(cx+sign*side*.5f,cy)==-1);
  }
 }
 assert(book.slotAt(book.cast().cx(),book.cast().cy())==-1);
 assert(book.spellRowAt(book.preview().cx(),book.preview().cy())==-1);
 for(int i=0;i<Grimoire::Rows;++i)
 {
  const Rect row=book.row(i);
  assert(book.spellRowAt(row.cx(),row.cy())==i);
  assert(book.spellRowAt(row.cx(),row.y+row.h)==-1);
  assert(book.slotAt(row.cx(),row.cy())==-1);
 }
 for(int count:{int(Spellcraft::SpellCount),int(Spellcraft::PlantCount)})
 {
  const bool plants=count==Spellcraft::PlantCount;
  const Layout& l=plants?full:book;
  for(int first=0;first<count;first+=Grimoire::Rows)
  {
   std::vector<Rect> page={l.spells(),l.plants(),l.close(),l.prev(),l.next()};
   if(plants){page.push_back(l.specimen());page.push_back(l.track());page.push_back(l.camp());}
   else
   {
    page.push_back(l.preview());
    page.push_back(l.cast());
    for(int i=0;i<9;++i)page.push_back(l.slot(i));
   }
   for(int row=0;row<Grimoire::Rows && first+row<count;++row)
    page.push_back(l.row(row));
   if(plants)checkButtons(l,page);
   else for(int index=first;index<first+Grimoire::Rows && index<count;++index)
   {
    auto buttons=page;
    for(int i=0;i<3;++i)
    {
     const Rect entry=l.ingredient(i,index);
     if(Spellcraft::Spells[index].needs[i]<0)
     {
      assert(!entry.hit(entry.cx(),entry.cy()));
      continue;
     }
     buttons.push_back(entry);
    }
    checkButtons(l,buttons);
   }
  }
 }
 const Layout& l=full;
 checkButtons(l,{l.close(),l.buy(0),l.buy(1)});
 checkButtons(l,{l.close(),l.cinema(),l.previewPrev(),l.previewNext()});
 const auto movieWidth=[](Rect b){return std::min(b.w,b.h*(576.f/260.f));};
 assert(movieWidth(l.cinema())>2*movieWidth(book.preview()));
 assert(book.preview().y+book.preview().h<book.cast().y);
 assert(!l.ingredient(0,-1).hit(0,0));
 checkButtons(l,{l.close(),l.orbit(),l.inspectPrev(),l.inspectNext()});
 const float smallModel=std::min(l.specimen().w,227.f*l.sy);
 const float largeModel=std::min(l.orbit().w,l.orbit().h);
 assert(largeModel>2*smallModel);
 assert(l.orbit().hit(width*.5f,height*.5f));
 checkButtons(l,{l.quick(),l.shop()});
 // Mirror FCryptHudLayout's quick strip and gear tab bounds.
 const float satchel=std::min(width*.58f,height*1.03f);
 assert(l.quick().y+l.quick().h<height-1.04f*side);
 assert(l.quick().x>width*.25f && l.quick().x+l.quick().w<width*.75f);
 const float left=std::min(width*.433f-satchel*.5f,width*.61f-satchel);
 assert(l.shop().x>left && l.shop().x+l.shop().w<left+satchel);
 assert(l.shop().y+l.shop().h<height*(.025f+.88f*(.27f-.045f)));
}

int main()
{
 checkViewport(720,720);
 checkViewport(1536,1384);
 checkViewport(1024,768);
 checkViewport(1280,720);
 checkViewport(2400,1080);
 checkViewport(2520,1080);
 std::cout<<"Nine quick slots, spell rows, previews, 3D inspector, recipe and apothecary targets passed on six screen sizes.\n";
}
