#pragma once
#include <algorithm>
#include "Spellcraft.h"

// Physical screen pixels, including the page turners. Touch and painting use
// the same rectangles on both 20:9 phones and foldable landscape displays.
namespace Grimoire
{
 inline constexpr int Rows=6;

 struct Rect
 {
  float x,y,w,h;
  float cx() const { return x+w*.5f; }
  float cy() const { return y+h*.5f; }
  bool hit(float px,float py) const
  {
   return px>=x && px<x+w && py>=y && py<y+h;
  }
 };

 struct Layout
 {
  float width,height,sx,sy,ox,oy;
  bool bar;
  Layout(float w,float h,bool showBar=false):width(w),height(h),bar(showBar)
  {
   const float available=bar?h-1.12f*slotSize():h;
   sx=std::min(.94f*w/1200.f,1.24f*h/740.f);
   sy=std::min((bar?.96f:.94f)*available/740.f,1.42f*sx);
   ox=(w-1200.f*sx)*.5f;
   oy=(available-740.f*sy)*.5f;
  }
  Rect box(float x,float y,float w,float h) const
  {
   return {ox+x*sx,oy+y*sy,w*sx,h*sy};
  }

  Rect quick() const
  {
   // Clear the existing nine quick slots and both stick dead zones.
   const float D=slotSize();
   const float K=std::min(width/1180.f,height/740.f);
   return {width*.5f-130*K,height-1.1f*D-61*K,260*K,57*K};
  }
  // Mirror FCryptHudLayout::QuickSlot and QuickChoice in screen space.
  // Turning a page never moves the slots or changes their drop targets.
  float slotSize() const {return std::min(width*.058f,height*.09f);}
  Rect slot(int i) const
  {
   if(i<0 || i>=9)return {};
   const float d=slotSize(),x=width*.5f+(i-4)*d,y=height-.56f*d;
   return {x-.48f*d,y-.48f*d,.96f*d,.96f*d};
  }
  int slotAt(float x,float y) const
  {
   for(int i=0;i<9;++i)if(slot(i).hit(x,y))return i;
   return -1;
  }
  Rect shop() const
  {
   const float W=std::min(width*.58f,height*1.03f);
   return {std::min(width*.433f,width*.61f-W*.5f)-W*.236f,.103f*height,W*.472f,.092f*height};
  }
  Rect spells() const {return box(43,113,239,74);}
  Rect plants() const {return box(293,113,242,74);}
  Rect close() const {return box(1019,18,143,73);}
  Rect row(int i) const {return box(43,202+i*70.f,492,67);}
  int spellRowAt(float x,float y) const
  {
   for(int i=0;i<Rows;++i)if(row(i).hit(x,y))return i;
   return -1;
  }
  Rect prev() const {return box(43,634,144,71);}
  Rect next() const {return box(391,634,144,71);}
  // The recipe gutters, portrait and large inspection controls share these
  // bounds with touch handling, including on tall foldable displays.
  Rect preview() const {return box(618,161,536,236);}
  Rect cinema() const {return box(19,98,1162,496);}
  Rect previewPrev() const {return box(40,615,165,82);}
  Rect previewNext() const {return box(995,615,165,82);}
  Rect ingredient(int i,int spell) const
  {
   // Every item in a short recipe shares the entire width. Never place
   // a tappable empty slot between a real ingredient and the cast button.
   if(!Spellcraft::known(spell) || i<0)return {};
   int count=0;
   for(int kind:Spellcraft::Spells[spell].needs)if(kind>=0)++count;
   if(i>=count)return {};
   const float span=544.f/count;
   return box(618+span*i,490,span-8,76);
  }
  Rect specimen() const {return box(622,120,240,278);}
  Rect orbit() const {return box(246,106,708,538);}
  Rect inspectPrev() const {return box(52,326,180,96);}
  Rect inspectNext() const {return box(968,326,180,96);}
  Rect cast() const {return box(641,615,502,82);}
  Rect track() const {return box(641,530,502,75);}
  Rect camp() const {return box(641,621,502,76);}
  Rect buy(int i) const {return box(878,231+126*i,245,89);}
 };
}
