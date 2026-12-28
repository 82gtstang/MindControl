#include "GrimoireLayout.h"
#include "Spellcraft.h"
#include <cassert>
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
 const Layout l(width,height);
 for(int count:{int(Spellcraft::SpellCount),int(Spellcraft::PlantCount)})
 {
  const bool plants=count==Spellcraft::PlantCount;
  for(int first=0;first<count;first+=Grimoire::Rows)
  {
   std::vector<Rect> page={l.spells(),l.plants(),l.close(),l.prev(),l.next()};
   if(plants){page.push_back(l.specimen());page.push_back(l.track());page.push_back(l.camp());}
   else
   {
    page.push_back(l.preview());
    page.push_back(l.cast());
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
 checkButtons(l,{l.close(),l.buy(0),l.buy(1)});
 checkButtons(l,{l.close(),l.cinema(),l.previewPrev(),l.previewNext()});
 const auto movieWidth=[](Rect b){return std::min(b.w,b.h*(576.f/260.f));};
 assert(movieWidth(l.cinema())>2*movieWidth(l.preview()));
 assert(l.preview().y+l.preview().h<l.cast().y);
 assert(!l.ingredient(0,-1).hit(0,0));
 checkButtons(l,{l.close(),l.orbit(),l.inspectPrev(),l.inspectNext()});
 const float smallModel=std::min(l.specimen().w,227.f*l.sy);
 const float largeModel=std::min(l.orbit().w,l.orbit().h);
 assert(largeModel>2*smallModel);
 assert(l.orbit().hit(width*.5f,height*.5f));
 checkButtons(l,{l.quick(),l.shop()});
 // Mirror FCryptHudLayout's quick strip and gear tab bounds.
 const float side=std::min(width*.058f,height*.09f);
 const float satchel=std::min(width*.58f,height*1.03f);
 assert(l.quick().y+l.quick().h<height-1.04f*side);
 assert(l.quick().x>width*.25f && l.quick().x+l.quick().w<width*.75f);
 assert(l.shop().x>width*.433f-satchel*.5f && l.shop().x+l.shop().w<width*.433f+satchel*.5f);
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
 std::cout<<"Spell previews, 3D inspector, recipe and apothecary touch targets passed on six screen sizes.\n";
}
