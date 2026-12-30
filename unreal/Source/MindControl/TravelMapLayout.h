#pragma once
#include "CryptHudLayout.h"
#include "TravelMap.h"
#include "FrontierPlan.h"

namespace TravelMap
{
struct Layout
{
 const FCryptHudLayout& ui;
 const bool town,frontier,dungeon,castle;
 float radius,tabW,tabH,atlasScale,worldWidth,worldHeight;
 FVector2D compass,tab,hint,center,atlasCenter,depthSize;

 Layout(const FCryptHudLayout& hud,double x,double y,bool below,bool fortress=false)
  :ui(hud),town(InRaven(x,y)),frontier(Frontier::Extent({x,y})>Frontier::Core),dungeon(below),castle(fortress)
 {
  const float w=ui.ScreenWidth,h=ui.ScreenHeight,s=ui.Scale;
  radius=FMath::Min(FMath::Min(float(ui.MapSize.Y)*.5f,h*.119f),w*.09f);
  compass=FVector2D(ui.RightThumbCenter.X,radius+15*s);
  tabW=FMath::Min(124*s,w*.125f);
  tabH=FMath::Min(48*s,h*.063f);
  const float edge=town && !castle?compass.X-radius:ui.MapOrigin.X;
  tab=FVector2D(edge-8*s-tabW*.5f,FMath::Max(float(ui.MapOrigin.Y+ui.MapSize.Y*.58f),96*s+tabH*.5f));
  hint=tab-FVector2D(0,tabH*.93f);
  center=FVector2D(w*.5,h*.49);
  const float left=ui.LogOrigin.X+ui.LogSize.X+8*s,right=ui.Skill.X-ui.Radius-8*s;
  atlasScale=FMath::Min((right-left)/1000.f,h*.77f/680.f);
  atlasCenter=FVector2D((left+right)*.5f,center.Y);
  constexpr double ratio=(Frontier::MaxY-Frontier::MinY)/(Frontier::MaxX-Frontier::MinX);
  worldWidth=FMath::Min(w*.86f,float(h*.65*ratio));
  worldHeight=float(worldWidth/ratio);
  const float grid=FMath::Min(w*.76f,h*1.32f);
  depthSize=FVector2D(grid,grid*.5f+30*s);
 }
 Page target(FVector2D p) const
 {
  const bool mini=ui.HitSkillControl(p,ui.MapOrigin+ui.MapSize*.5,ui.MapSize);
  if(dungeon) return mini?Page::Dungeon:Page::Closed;
  if(castle && mini) return Page::Town;
  if(!castle && town && ((p-compass).SizeSquared()<=radius*radius ||
              ui.HitSkillControl(p,hint,FVector2D(tabW,.7f*tabH)))) return Page::Town;
  if((!town && mini) || (!frontier && ui.HitSkillControl(p,tab,FVector2D(tabW,tabH)))) return Page::Realm;
  return Page::Closed;
 }
 bool onSheet(Page page,FVector2D p) const
 {
  // Both sticks remain live when the map is pinned on a foldable.
  if(ui.InStick(p)) return false;
  if(page==Page::Realm) return ui.HitSkillControl(p,center,FVector2D(worldWidth*1.01,worldHeight+worldWidth*.096));
  if(page==Page::Town) return ui.HitSkillControl(p,atlasCenter,FVector2D(1000,680)*atlasScale);
  if(page==Page::Dungeon) return ui.HitSkillControl(p,center,depthSize);
  return false;
 }
};
}
