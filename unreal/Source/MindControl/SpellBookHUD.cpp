#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "GrimoireLayout.h"
#include "Spellcraft.h"
#include "Engine/Engine.h"

namespace Grimoire
{
 // The register and codex share the game's existing medium face. Size each
 // line against the actual glyph bounds instead of assuming a screen DPI.
 static const FLinearColor Indigo(.014f,.024f,.060f);
 static const FLinearColor Velvet(.034f,.053f,.10f);
 static const FLinearColor Maroon(.185f,.026f,.039f);
 static const FLinearColor Gilt(.98f,.70f,.30f);
 static const FLinearColor Leaf(.029f,.195f,.15f);
 static const FLinearColor Jade(.39f,.92f,.69f);
 static const FLinearColor Bronze(.42f,.237f,.083f);
 static const FLinearColor Umber(.225f,.085f,.032f);
 static const FLinearColor Script(.060f,.021f,.016f);
 static const FLinearColor Vellum(.91f,.747f,.463f);
 static const FLinearColor Cream(.997f,.945f,.793f);
 static const FLinearColor Dim(.61f,.64f,.72f);

 struct Page
 {
  AHUD& Hud;
  Layout L;
  UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
  void fill(Rect B,FLinearColor Dye) const { Hud.DrawRect(Dye,B.x,B.y,B.w,B.h); }
  void frame(Rect B,FLinearColor Dye,FLinearColor Edge,float Depth=2.f) const
  {
   const float T=FMath::Max(1.f,Depth*FMath::Min(L.sx,L.sy));
   fill(B,Edge);
   Hud.DrawRect(Dye,B.x+T,B.y+T,B.w-2*T,B.h-2*T);
  }
  void type(Rect B,const FString& Line,float Size,FLinearColor Dye,float Align=.5f) const
  {
   if(Line.IsEmpty())return;
   float W=0,H=0;
   Hud.GetTextSize(Line,W,H,Font,1.f);
   if(W<1 || H<1)return;
   const float K=FMath::Min(B.w/W,FMath::Min(B.h,Size*L.sy)/H);
   Hud.DrawText(Line,Dye,B.x+(B.w-W*K)*Align,B.cy()-.5f*H*K,Font,K,false);
  }
  void paragraph(Rect B,const FString& Words,float LineHeight,FLinearColor Dye) const
  {
   TArray<FString> Parts,Lines;
   Words.ParseIntoArrayWS(Parts);
   FString Line;
   for(const auto& Word:Parts)
   {
    const FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
    float W=0,H=0;
    Hud.GetTextSize(Next,W,H,Font,1.f);
    if(!Line.IsEmpty() && W*LineHeight*L.sy>B.w*H)
    {
     Lines.Add(Line);
     Line=Word;
    }
    else Line=Next;
   }
   if(!Line.IsEmpty())Lines.Add(Line);
   if(!Lines.Num())return;
   const float Step=FMath::Min(B.h/Lines.Num(),LineHeight*1.09f*L.sy);
   for(int I=0;I<Lines.Num();++I)
    type({B.x,B.cy()+Step*(I-Lines.Num()*.5f),B.w,Step},Lines[I],LineHeight,Dye,0);
  }
  void button(Rect B,const FString& Label,FLinearColor Dye,FLinearColor Letter,float Size=28) const
  {
   frame(B,Dye,Bronze);
   type({B.x+.045f*B.w,B.y,.91f*B.w,B.h},Label,Size,Letter);
  }
 };

 // Small strokes stay sharp at both tablet DPI and reduced Android render scale.
 struct Pen
 {
  AHUD& Hud;
  float X,Y,U;
  FLinearColor C;
  void line(float A,float B,float D,float E,float Width=1.7f) const
  {
   Hud.DrawLine(X+A*U,Y+B*U,X+D*U,Y+E*U,C,FMath::Max(1.f,Width*U));
  }
  void ring(float A,float B,float R,float Width=1.5f) const
  {
   for(int I=0;I<16;++I)
   {
    const float T=PI*I/8.f,V=PI*(I+1)/8.f;
    line(A+R*FMath::Cos(T),B+R*FMath::Sin(T),A+R*FMath::Cos(V),B+R*FMath::Sin(V),Width);
   }
  }
  void book() const
  {
   for(int S:{-1,1})
   {
    line(0,-10,7*S,-14);line(7*S,-14,18*S,-14);
    line(18*S,-14,18*S,9);line(18*S,9,7*S,9);
    line(7*S,9,0,13);line(0,16,8*S,13);line(8*S,13,20*S,13);
    for(int J:{-8,-3,2})line(5*S,J+1,13*S,J,1.4f);
   }
   line(0,-10,0,14,2.4f);
  }
  void star() const
  {
   for(int S:{-1,1})
   {
    line(0,-18,S*4,-4);line(S*4,-4,S*15,0);
    line(S*15,0,S*4,4);line(S*4,4,0,18);
    line(S*7,-7,S*11,-11);line(S*7,7,S*11,11);
   }
  }
  void rune(int Index) const
  {
   // Keep the same emblem in the index and seal for quick recognition.
   switch(Index)
   {
   case Spellcraft::Ember:
    line(0,-15,10,-1);line(10,-1,10,7);line(10,7,0,15);
    line(0,15,-10,7);line(-10,7,-10,-4);line(-10,-4,-4,1);
    line(-4,1,0,-15);line(-2,12,1,4);line(1,4,3,12);return;
   case Spellcraft::Mend:
   case Spellcraft::Restore:
    for(int S:{-1,1})
    {
     line(4*S,-13,4*S,-4);line(4*S,-4,13*S,-4);
     line(13*S,-4,13*S,4);line(13*S,4,4*S,4);line(4*S,4,4*S,13);
     if(Index==Spellcraft::Restore)line(S*8,-8,S*12,-12,2.4f);
    }
    line(-4,-13,4,-13);line(-4,13,4,13);return;
   case Spellcraft::Ward:
    for(int S:{-1,1})
    {
     line(0,-14,12*S,-9);line(12*S,-9,10*S,6);
     line(10*S,6,0,15);line(0,-8,S*5,-5);
    }
    line(0,-7,0,8);return;
   case Spellcraft::Refresh:
   case Spellcraft::Haste:
    for(int I:{-9,0})
    {
     line(I-2,-11,I+10,0,2.3f);line(I+10,0,I-2,11,2.3f);
    }
    if(Index==Spellcraft::Haste)line(-14,0,-6,0,2.4f);
    return;
   case Spellcraft::Venom:
   case Spellcraft::Purify:
    for(int S:{-1,1})
    {
     line(0,-15,S*10,3);line(S*10,3,S*8,11);line(S*8,11,0,15);
    }
    if(Index==Spellcraft::Venom){line(-3,2,3,8);line(3,2,-3,8);}
    else {line(-3,5,3,5);line(0,2,0,8);}
    return;
   case Spellcraft::Storm:
   case Spellcraft::Tempest:
    line(8,-15,-10,2);line(-10,2,0,2);line(0,2,-7,15);
    line(-7,15,10,-2);line(10,-2,0,-2);line(0,-2,8,-15);
    if(Index==Spellcraft::Tempest){line(-12,-5,-5,-11);line(12,5,5,11);}
    return;
   case Spellcraft::Veil:
    for(int S:{-1,1})
    {
     line(-15,0,0,S*9);line(15,0,0,S*9);
    }
    ring(0,0,5);return;
   default:star();return;
   }
  }
  void botanical(int Index) const
  {
   if(Index==Spellcraft::Wood)
   {
    for(int J:{-1,1})
    {
     line(-15,J*6,8,J*6-8,3);
     line(-12,J*6+6,11,J*6-2,2);
     line(8,J*6-8,11,J*6-2,2);
     ring(-14,J*6+3,3.7f);
    }
    return;
   }
   if(Index==Spellcraft::Nightshade)
   {
    // Nightshade is the cap in this world.
    line(-15,0,-9,-10);line(-9,-10,0,-15);line(0,-15,9,-10);
    line(9,-10,15,0);line(-15,0,15,0,3);
    for(int S:{-1,1})line(3*S,1,5*S,14,2);
    line(-5,14,5,14);line(0,-9,0,-6,3.5f);
    return;
   }
   if(Index==Spellcraft::Garlic)
   {
    line(-4,15,4,15);
    for(int S:{-1,1})
    {
     line(S*6,-17,0,-9);line(0,-9,S*11,-2);
     line(S*11,-2,S*12,8);line(S*12,8,S*4,15);
     line(S*3,-6,S*5,4);line(S*5,4,S*2,14);
    }
    return;
   }
   if(Index==Spellcraft::Ginseng || Index==Spellcraft::Mandrake)
   {
    if(Index==Spellcraft::Mandrake)line(0,-9,0,-16,3);
    line(0,-10,0,5,4);line(0,3,-6,12,3);line(-6,12,-5,17);
    line(0,4,7,9,3);line(7,9,8,16);
    for(int S:{-1,1})
    {
     line(0,-8,S*11,-15,3);line(S*11,-15,S*6,-8);
     line(S*6,-8,0,-8);line(0,-2,10*S,4,2.5f);
    }
    return;
   }
   line(-4,17,4,-14,2);
   for(int S:{-1,1})
   {
    const float Shift=S*4.f;
    line(0,Shift+7,13*S,Shift-4,2.5f);
    line(13*S,Shift-4,9*S,Shift+6);line(9*S,Shift+6,0,Shift+7);
    if(Index==Spellcraft::BloodMoss)line(13*S,Shift-4,15*S,Shift+4,2);
   }
   if(Index==Spellcraft::BloodMoss)return;
   if(Index==Spellcraft::Lavender || Index==Spellcraft::BlueSage)
    for(int I:{-15,-10,-5}){line(0,I,4,I+2,2.3f);line(4,I+2,9,I-2,2.3f);}
   else if(Index==Spellcraft::Firebloom || Index==Spellcraft::Moonflower || Index==Spellcraft::Chamomile)
    for(int S:{-1,1}){line(4,-8,4+6*S,-11);line(4+6*S,-11,4+7*S,-16);line(4+7*S,-16,4,-13);}
   else ring(4,-12,4,2.2f);
  }
 };

 static void Border(const Page& P,bool Shopping)
 {
  const auto& L=P.L;
  P.fill({0,0,L.width,L.height},FLinearColor(.001f,.002f,.007f,.56f));
  P.frame(L.box(0,0,1200,740),Maroon,Bronze,3.f);
  P.frame(L.box(8,8,1184,724),Indigo,Gilt,1.4f);
  P.frame(L.box(19,98,1162,622),Velvet,Bronze);
  P.frame(L.box(574,98,607,622),Vellum,Bronze);
  for(int I=0;I<4;++I)
  {
   P.fill(L.box(576+6*I,101,6,615),FLinearColor(.16f,.050f,.011f,.55f-.12f*I));
   P.fill(L.box(1174-3*I,102,1.4f,613),Bronze);
  }
  P.fill(L.box(550,100,21,618),Indigo);
  for(int Y:{133,268,403,538,673})
   P.frame(L.box(544,Y,31,10),Gilt,Bronze,1);
  const auto Emblem=L.box(38,30,46,49);
  const Pen Detail{P.Hud,Emblem.cx(),Emblem.cy(),FMath::Min(L.sx,L.sy)*1.18f,Gilt};
  if(Shopping)Detail.botanical(Spellcraft::Garlic);
  else Detail.book();
  P.type(L.box(96,18,240,73),Shopping?TEXT("Herb shop"):TEXT("Spell book"),40,Gilt,0);
  P.button(L.close(),Shopping?TEXT("Back"):TEXT("Close"),Maroon,Cream);
 }

 static void IndexPage(const Page& P,const ACryptHero& Hero,int Selected)
 {
  const auto& L=P.L;
  const bool Herbs=Hero.bPlantPage;
  const int Count=Herbs?int(Spellcraft::PlantCount):int(Spellcraft::SpellCount);
  const int First=Selected/Rows*Rows;
  P.button(L.spells(),TEXT("Spells"),Herbs?Indigo:Maroon,Herbs?Dim:Gilt,32);
  P.button(L.plants(),TEXT("Plants"),Herbs?Maroon:Indigo,Herbs?Gilt:Dim,32);
  for(int I=First;I<FMath::Min(First+Rows,Count);++I)
  {
   const Rect B=L.row(I-First);
   const bool Chosen=Selected==I;
   const bool Locked=!Herbs && Hero.GetLevel()<Spellcraft::Spells[I].level;
   const bool Tracked=Herbs && Hero.TrackedPlant==I;
   const FLinearColor Dye=Chosen?Cream:(Locked?Dim:Gilt);
   if(Chosen)P.frame(B,Leaf,Gilt);
   else P.fill(B,Indigo);
   const Pen Icon{P.Hud,B.x+.068f*B.w,B.cy(),FMath::Min(L.sx,L.sy),Tracked?Jade:Dye};
   if(Herbs)Icon.botanical(I);
   else Icon.rune(I);
   const char* Name=Herbs?Spellcraft::Plants[I].name:Spellcraft::Spells[I].name;
   P.type({B.x+.13f*B.w,B.y,.55f*B.w,B.h},UTF8_TO_TCHAR(Name),29,Locked && !Chosen?Dim:Cream,0);
   const FString Note=Herbs?FString::Printf(TEXT("%s%d"),Tracked?TEXT("Track  "):TEXT("x "),Hero.StockCount(I))
    :FString::Printf(TEXT("%s %d"),Locked?TEXT("Unlock Lv"):TEXT("Lv"),Spellcraft::Spells[I].level);
   P.type({B.x+.69f*B.w,B.y,.27f*B.w,B.h},Note,25,Tracked?Jade:Dye,1);
  }
  if(First+Rows>Count)
   P.paragraph(L.box(62,500,456,98),TEXT("Gather plants or chop wood for XP. Higher levels unlock stronger spells."),25,Cream);
  const int Pages=(Count+Rows-1)/Rows;
  P.button(L.prev(),TEXT("<  Prev"),Indigo,Gilt);
  P.type(L.box(197,634,184,71),FString::Printf(TEXT("%d  /  %d"),First/Rows+1,Pages),28,Cream);
  P.button(L.next(),TEXT("Next  >"),Indigo,Gilt);
 }

 static FString Uses(int Kind)
 {
  FString Names;
  for(const auto& Spell:Spellcraft::Spells)
   for(int Need:Spell.needs)
    if(Kind==Need)
    {
     if(!Names.IsEmpty())Names+=TEXT(", ");
     Names+=UTF8_TO_TCHAR(Spell.name);
    }
  return Names;
 }

 static void PlantPage(const Page& P,const ACryptHero& Hero,int Kind)
 {
  const auto& L=P.L;
  const auto& Herb=Spellcraft::Plants[Kind];
  const auto Mark=L.box(636,116,71,78);
  Pen{P.Hud,Mark.cx(),Mark.cy(),1.9f*FMath::Min(L.sx,L.sy),Leaf}.botanical(Kind);
  P.type(L.box(722,111,421,52),UTF8_TO_TCHAR(Herb.name),40,Script,0);
  P.type(L.box(722,165,421,35),FString::Printf(TEXT("Owned  %d    /    +%d XP per %s"),Hero.StockCount(Kind),
   Spellcraft::xp(Kind),Kind==Spellcraft::Wood?TEXT("chop"):TEXT("harvest")),25,Umber,0);
  P.fill(L.box(640,214,503,2),Bronze);
  P.paragraph(L.box(642,228,498,103),UTF8_TO_TCHAR(Herb.where),30,Script);
  P.type(L.box(642,346,498,32),Kind==Spellcraft::Wood?TEXT("WOODCUTTING"):TEXT("USED IN"),23,Umber,0);
  if(Kind==Spellcraft::Wood)
   P.paragraph(L.box(642,379,498,79),TEXT("Chopping costs 8 stamina. Equip an axe to gather two logs instead of one."),27,Script);
  else P.paragraph(L.box(642,379,498,79),Uses(Kind),28,Script);
  const FString Hint=Hero.TrackedPlant==Kind?Hero.TrackHint():
   (Spellcraft::nocturnal(Kind) && !Hero.IsMidnight()?TEXT("Harvest from 00:00 to 00:59."):
    TEXT("Track to see distance and direction."));
  P.paragraph(L.box(642,464,498,59),Hero.SpellFeedback.IsEmpty()?Hint:Hero.SpellFeedback,24,Maroon);
  P.button(L.track(),Hero.TrackedPlant==Kind?TEXT("Stop tracking"):TEXT("Track in the field"),Leaf,Cream,30);
  const int Logs=Hero.StockCount(Spellcraft::Wood);
  const FString Camp=Hero.IsMidnight()?FString(TEXT("Midnight harvest until 00:59")):
   (Logs?FString::Printf(TEXT("Camp until midnight   /   1 of %d wood"),Logs):FString(TEXT("Camp until midnight   /   Need 1 wood")));
  P.button(L.camp(),Camp,Logs && !Hero.IsMidnight()?Maroon:Velvet,Cream,26);
 }

 static void SpellPage(const Page& P,const ACryptHero& Hero,int Index)
 {
  const auto& L=P.L;
  const auto& Spell=Spellcraft::Spells[Index];
  const auto Seal=L.box(636,116,71,78);
  const Pen Rune{P.Hud,Seal.cx(),Seal.cy(),1.56f*FMath::Min(L.sx,L.sy),Maroon};
  Rune.ring(0,0,21);Rune.rune(Index);
  P.type(L.box(722,111,421,52),UTF8_TO_TCHAR(Spell.name),40,Script,0);
  const float Cost=Hero.ManaCost(Index);
  const FString Mana=Cost==int(Cost)?FString::Printf(TEXT("%.0f MP"),Cost):FString::Printf(TEXT("%.2f MP"),Cost);
  P.type(L.box(722,165,421,35),FString::Printf(TEXT("Level %d    /    %s    /    %s"),Spell.level,
   *Mana,Spellcraft::targeted(Index)?TEXT("Enemy"):TEXT("Self")),26,Umber,0);
  P.fill(L.box(640,214,503,2),Bronze);
  P.paragraph(L.box(642,225,498,105),UTF8_TO_TCHAR(Spell.effect),30,Script);
  P.type(L.box(642,338,338,35),TEXT("ONE OF EACH"),23,Umber,0);
  P.type(L.box(994,338,146,35),TEXT("OWNED"),23,Umber,1);
  int I=0;
  for(int Need:Spell.needs)
  {
   if(Need<0)continue;
   const int Have=Hero.StockCount(Need);
   const int Y=381+I++*47;
   P.fill(L.box(642,Y,498,1),Bronze);
   P.type(L.box(646,Y,367,47),UTF8_TO_TCHAR(Spellcraft::Plants[Need].name),28,Have?Script:Maroon,0);
   P.type(L.box(1018,Y,118,47),FString::Printf(TEXT("%d"),Have),30,Have?Leaf:Maroon,1);
  }
  const FString Issue=Hero.CastIssue(Index);
  const bool Ready=Issue.IsEmpty();
  const FString Hint=Ready?(Spellcraft::targeted(Index)?TEXT("Cast near an enemy."):TEXT("Ready to cast")):Issue;
  P.paragraph(L.box(642,532,498,74),Hero.SpellFeedback.IsEmpty()?Hint:Hero.SpellFeedback,25,Ready?Leaf:Maroon);
  P.button(L.cast(),Ready?FString::Printf(TEXT("Cast %s"),UTF8_TO_TCHAR(Spell.name)):
   (Hero.GetLevel()<Spell.level?FString::Printf(TEXT("Unlock at level %d"),Spell.level):TEXT("Cannot cast yet")),
   Ready?Leaf:Velvet,Ready?Cream:Dim,32);
 }

 static void TradePage(const Page& P,const ACryptHero& Hero)
 {
  const auto& L=P.L;
  P.type(L.box(66,123,444,57),TEXT("Spells by ingredient"),37,Gilt,0);
  P.type(L.box(640,124,500,57),TEXT("Buy ingredients"),35,Script,0);
  P.fill(L.box(640,196,500,2),Bronze);
  for(int I=0;I<2;++I)
  {
   const int Kind=I?Spellcraft::Ginseng:Spellcraft::Garlic;
   const int Y=231+I*126;
   const int Price=Spellcraft::Plants[Kind].price;
   const int Have=Hero.StockCount(Kind);
   const bool Full=Have>=Spellcraft::Capacity;
   const auto Mark=L.box(56,Y,81,89);
   const Pen Icon{P.Hud,Mark.cx(),Mark.cy(),1.86f*FMath::Min(L.sx,L.sy),Jade};
   Icon.botanical(Kind);
   P.paragraph(L.box(158,Y,364,89),Uses(Kind),27,Cream);
   P.type(L.box(646,Y,214,47),UTF8_TO_TCHAR(Spellcraft::Plants[Kind].name),34,Script,0);
   P.type(L.box(646,Y+47,214,38),FString::Printf(TEXT("Owned  %d"),Have),26,Umber,0);
   P.button(L.buy(I),Full?FString(TEXT("Bag full")):FString::Printf(TEXT("Buy   /   %d treasure"),Price),
     !Full && Hero.TreasureCount>=Price?Leaf:Velvet,Cream,26);
  }
  P.fill(L.box(66,480,438,2),Bronze);
  P.fill(L.box(640,480,500,2),Bronze);
  P.type(L.box(66,500,439,47),TEXT("WILD HARVEST"),24,Gilt,0);
  P.paragraph(L.box(66,550,439,124),TEXT("Gather wild plants for XP. Check the Plants page of your spell book for locations."),27,Cream);
  P.type(L.box(640,520,500,65),FString::Printf(TEXT("%d treasure"),Hero.TreasureCount),32,Script,0);
  P.paragraph(L.box(640,596,500,78),Hero.SpellFeedback.IsEmpty()?FString(TEXT("Tap Buy to add a plant to your spell book.")):Hero.SpellFeedback,27,Maroon);
 }

 static void Draw(const Page& P,const ACryptHero& Hero)
 {
  const auto& L=P.L;
  Border(P,Hero.bReagentShop);
  P.type(L.box(360,16,272,62),FString::Printf(TEXT("Lv %d     %d / %d XP"),Hero.GetLevel(),Hero.GetExperience(),Hero.ExperienceNeeded()),26,Cream);
  const float Progress=FMath::Min(1.f,float(Hero.GetExperience())/FMath::Max(1,Hero.ExperienceNeeded()));
  P.fill(L.box(370,72,252,4),Bronze);
  if(Progress>0)P.fill(L.box(370,72,252*Progress,4),Gilt);
  P.type(L.box(656,18,120,73),FString::Printf(TEXT("%.0f MP"),Hero.GetMana()),26,Jade);
  const FString Clock=Hero.IsMidnight()?Hero.BookClock()+TEXT("  Midnight"):Hero.BookClock();
  P.type(L.box(799,18,194,73),Clock,28,Hero.IsMidnight()?Jade:Gilt);
  if(Hero.bReagentShop)
  {
   TradePage(P,Hero);
   return;
  }
  const int Selected=Hero.bPlantPage?
   (Spellcraft::valid(Hero.SelectedPlant)?Hero.SelectedPlant:0):
   (Spellcraft::known(Hero.SelectedSpell)?Hero.SelectedSpell:0);
  IndexPage(P,Hero,Selected);
  if(Hero.bPlantPage)PlantPage(P,Hero,Selected);
  else SpellPage(P,Hero,Selected);
 }

 static void Shortcut(const Page& P,const ACryptHero& Hero)
 {
  const auto& L=P.L;
  if(Hero.bInventoryOpen)
  {
   P.button(L.shop(),TEXT("Buy spell plants"),Leaf,Cream,30);
   return;
  }
  const Rect B=L.quick();
  P.frame(B,Indigo,Gilt);
  Pen{P.Hud,B.x+.117f*B.w,B.cy(),B.h/57.f,Gilt}.book();
  P.type({B.x+.223f*B.w,B.y,.454f*B.w,B.h},TEXT("Spell book"),25,Cream);
  P.type({B.x+.705f*B.w,B.y,.257f*B.w,B.h},Hero.BookClock(),24,Hero.IsMidnight()?Jade:Gilt);
  if(!Hero.Dialogue.IsEmpty())return;
  float Y=B.y;
  const auto Ribbon=[&](const FString& Label,FLinearColor Dye)
  {
   if(Label.IsEmpty())return;
   const float W=FMath::Min(.45f*L.width,2.15f*B.w);
   Y-=.68f*B.h;
   P.fill({B.cx()-W/2,Y,W,.62f*B.h},FLinearColor(.006f,.012f,.019f,.84f));
   P.type({B.cx()-.48f*W,Y,W*.96f,.62f*B.h},Label,23,Dye);
  };
  if(Spellcraft::valid(Hero.TrackedPlant))Ribbon(Hero.TrackHint(),Gilt);
  Ribbon(Hero.SpellEffects(),Jade);
 }
}

void ACryptMobileHUD::DrawGrimoire(const ACryptHero& Hero,float W,float H)
{
 Grimoire::Draw({*this,{W,H}},Hero);
}

void ACryptMobileHUD::DrawBookShortcut(const ACryptHero& Hero,float W,float H)
{
 Grimoire::Shortcut({*this,{W,H}},Hero);
}
