#include "CryptHudLayout.h"
#include "FrontierPlan.h"
#include "GrimoireLayout.h"
#include <cassert>
#include <cmath>
#include <iostream>

namespace
{
constexpr int Destinations=1+Frontier::Count; // The Stag Inn plus each frontier town.
static_assert(Destinations==9);
static_assert(FCryptHudLayout::InnCount==Destinations);

struct Bounds
{
 double left,top,right,bottom;
 bool contains(Bounds b) const
 {
  return left<=b.left && top<=b.top && right>=b.right && bottom>=b.bottom;
 }
 bool separate(Bounds b) const
 {
  return right<=b.left || left>=b.right || bottom<=b.top || top>=b.bottom;
 }
};

void check(float width,float height)
{
 const FCryptHudLayout ui(width,height);
 const auto start=ui.InnPanelOrigin(),end=start+ui.InnPanelSize();
 const Bounds panel{start.X,start.Y,end.X,end.Y},screen{0,0,width,height};
 assert(screen.contains(panel));
 assert(panel.left>=ui.SatchelOrigin.X+ui.SatchelSize.X);
 assert(panel.right<=ui.Bag.X-ui.Radius);
 const auto shop=Grimoire::Layout(width,height).shop();
 assert(panel.separate({shop.x,shop.y,shop.x+shop.w,shop.y+shop.h}));

 Bounds rows[Destinations];
 for(int i=0;i<Destinations;++i)
 {
  const auto p=ui.InnRow(i),half=ui.InnRowSize(i)*.5;
  const Bounds row{p.X-half.X,p.Y-half.Y,p.X+half.X,p.Y+half.Y};
  assert(panel.contains(row));
  assert(half.X>1. && half.Y>1.);
  for(int j=0;j<i;++j) assert(row.separate(rows[j]));
  rows[i]=row;
  assert(ui.InnChoice(p)==i);

  // Probe every edge, including each corner on the first and last
  // addressable pixel. Half-open rectangles can share a boundary.
  const auto tap=[&](double x,double y)
  {
   const FVector2D at(x,y);
   assert(ui.InnChoice(at)==i);
   assert(!ui.Hit(at,ui.Bag));
   assert(!shop.hit(float(x),float(y)));
  };
  const int x0=int(std::ceil(row.left)),x1=int(std::ceil(row.right))-1;
  const int y0=int(std::ceil(row.top)),y1=int(std::ceil(row.bottom))-1;
  for(int x=x0;x<=x1;++x)
  {
   tap(x,y0);
   tap(x,y1);
   tap(x,p.Y);
  }
  for(int y=y0;y<=y1;++y)
  {
   tap(x0,y);
   tap(x1,y);
   tap(p.X,y);
  }
 }

 // Inventory controls, the panel heading, and gaps must not send the
 // hero to the closest destination by mistake.
 for(auto point:{ui.Bag,ui.Save,ui.Restore,ui.SkillsTab(),ui.SettingsTab(),
                 ui.GearTab(),ui.BombCenter(),FVector2D(shop.cx(),shop.cy()),
                 start-FVector2D(1,1),end+FVector2D(1,1)})
  assert(ui.InnChoice(point)==INDEX_NONE);
 const double mid=(start.X+end.X)*.5;
 for(double y=start.Y+.5;y<end.Y;y+=1.)
 {
  int expected=INDEX_NONE;
  for(int i=0;i<Destinations;++i)
   if(mid>=rows[i].left && mid<=rows[i].right && y>=rows[i].top && y<=rows[i].bottom)
    expected=i;
  assert(ui.InnChoice(FVector2D(mid,y))==expected);
 }
}
}

int main()
{
 int layouts=0;
 for(int height:{360,480,540,720,900,1080,1440,1812})
  for(int ratio=100;ratio<=250;++ratio)
  {
   check(height*ratio/100.f,height);
   ++layouts;
  }
 // Additional unfolded, cover-display and scaled landscape viewports.
 constexpr int fold[][2]={{1200,1080},{1600,1400},{2208,1768},{2176,1812},{2160,1856},
                          {2184,1968},{2260,816},{2316,904},{2376,968},{2520,1080}};
 for(const auto& size:fold)
 {
  check(size[0],size[1]);
  ++layouts;
 }
 std::cout<<"All nine inn destinations, edge taps, gaps and inventory controls passed "
          <<layouts<<" landscape layouts.\n";
}
