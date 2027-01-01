#include "CryptHudLayout.h"
#include "GrimoireLayout.h"
#include <cassert>
#include <iostream>

static void check(float w,float h)
{
 const FCryptHudLayout ui(w,h);
 const auto move=ui.LeftThumbCenter,view=ui.RightThumbCenter;
 assert(move.X<w*.2 && move.Y>h*.70 && ui.InStick(move));
 assert(view.X>w*.8 && view.Y<h*.5 && ui.InStick(view));
 assert(view.Y-ui.StickRadius>ui.MapOrigin.Y+ui.MapSize.Y);
 assert(view.X+ui.StickRadius<w && move.X-ui.StickRadius>0);
 assert(move.Y+ui.StickRadius<h);
 assert(ui.Bag.Y-ui.Radius>view.Y+ui.StickRadius);
 assert(ui.Skill.X-ui.Radius>ui.SatchelOrigin.X+ui.SatchelSize.X);
 assert(ui.SkillHintWidth()>ui.Radius && ui.HitSpellBookShortcut(ui.SkillHintCenter()));
 assert(ui.HitSpellBookShortcut(ui.Skill));
 assert(ui.HitBomb(ui.BombCenter()));
 assert(ui.HitBomb(ui.BombCenter(true),true));
 assert(!ui.HitBomb(ui.BombCenter(true)) && !ui.HitBomb(ui.BombCenter(),true));
 assert(!ui.HitBomb(ui.InSatchel(.5f,.79f)) && !ui.HitBomb(ui.InSatchel(.5f,.79f),true));
 const auto badge=ui.SkillDragBadge(ui.Skill);
 assert(badge.Y+ui.SkillDragBadgeSize().Y*.5<ui.Skill.Y-ui.Radius);
 const auto book=Grimoire::Layout(w,h).quick();
 const FVector2D buttons[]={ui.CastSpell,ui.Attack,ui.Skill,ui.Jump,ui.Bag};
 for(const auto& b:buttons)
 {
  assert(b.X-ui.Radius>w*.75 && b.Y-ui.Radius>h*.5);
  assert(b.X+ui.Radius<w && b.Y+ui.Radius<h);
  for(int ix=-4;ix<=4;++ix)for(int iy=-4;iy<=4;++iy)
  {
   const auto p=b+FVector2D(ix,iy)*(ui.Radius*.24999);
   assert(!ui.InStick(p) && ui.QuickChoice(p)==INDEX_NONE && !book.hit(p.X,p.Y));
   for(const auto& other:buttons)assert(ui.Hit(p,other)==(&b==&other));
  }
 }
 for(int i=0;i<9;++i)
 {
  const auto p=ui.QuickSlot(i);
  assert(ui.QuickChoice(p)==i && !ui.InStick(p));
  for(int dx:{-1,1})for(int dy:{-1,1})
   assert(!ui.InStick(p+FVector2D(dx,dy)*(ui.QuickSlotSize()*.48)));
 }
}
int main()
{
 // The ends of the button size slider, and the normal size between them.
 for(float size:{.76f,.9f,1.06f,1.f})
 {
  FCryptHudLayout::ButtonScale=size;
  check(1200,1080);
  for(int height:{360,480,540,720,900,1080,1440,1812})
   for(int ratio=100;ratio<=250;++ratio)check(height*ratio/100.f,height);
 }
 std::cout<<"Two sticks, four actions, inventory, spellbook and nine shortcuts passed 1209 screen layouts at four button sizes.\n";
}
