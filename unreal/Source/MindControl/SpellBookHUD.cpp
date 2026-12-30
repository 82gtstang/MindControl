#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "GrimoireLayout.h"
#include "SkillBook.h"
#include "Spellcraft.h"
#include "Engine/Engine.h"

namespace Grimoire
{
 // The register and codex share the game's existing medium face. Size each
 // line against the actual glyph bounds instead of assuming a screen DPI.
 static const FLinearColor Indigo(.014f,.024f,.060f);
 static const FLinearColor Showcase(.0038f,.034f,.041f);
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

 static void FitLine(AHUD& Hud,UFont* Font,Rect B,const FString& Line,float Height,FLinearColor Dye,float Align=.5f)
 {
  if(Line.IsEmpty())return;
  float W=0,H=0;
  Hud.GetTextSize(Line,W,H,Font,1.f);
  if(W<1 || H<1)return;
  const float K=FMath::Min(B.w/W,FMath::Min(B.h,Height)/H);
  Hud.DrawText(Line,Dye,B.x+(B.w-W*K)*Align,B.cy()-.5f*H*K,Font,K,false);
 }

 struct Page
 {
  ACryptMobileHUD& Hud;
  Layout L;
  UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
  void fill(Rect B,FLinearColor Dye) const { Hud.DrawRect(Dye,B.x,B.y,B.w,B.h); }
  void frame(Rect B,FLinearColor Dye,FLinearColor Edge,float Depth=2.f) const
  {
   const float T=FMath::Max(1.f,Depth*FMath::Min(L.sx,L.sy));
   fill(B,Edge);
   Hud.DrawRect(Dye,B.x+T,B.y+T,B.w-2*T,B.h-2*T);
  }
  void rim(Rect B,bool Selected=false) const
  {
   Hud.DrawGoldBorder(B.x,B.y,B.w,B.h,Selected);
  }
  void cover() const
  {
   const Rect Outer=L.box(0,0,1200,740);
   frame(Outer,Maroon,Bronze,3.f);
   frame(L.box(8,8,1184,724),Indigo,Gilt,1.4f);
   rim(Outer);
  }
  void type(Rect B,const FString& Line,float Size,FLinearColor Dye,float Align=.5f) const
  {
   FitLine(Hud,Font,B,Line,Size*L.sy,Dye,Align);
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
  void button(Rect B,const FString& Label,FLinearColor Dye,FLinearColor Letter,float Size=28,bool Selected=false) const
  {
   fill(B,Dye);
   rim(B,Selected);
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

 // Keep a shared palette and silhouette from the spell row to the world HUD.
 static FLinearColor RuneDye(int Index)
 {
  static const FLinearColor Tints[]={
   {1.f,.34f,.10f},{.23f,1.f,.54f},{.25f,.92f,1.f},{1.f,.74f,.19f},
   {.45f,.92f,.95f},{1.f,.53f,.19f},{.30f,.61f,1.f},{.66f,.95f,.15f},
   {.68f,.47f,1.f},{1.f,.27f,.75f},{.66f,1.f,.57f},{.57f,.76f,1.f}
  };
  return Tints[Index];
 }

 static void QuickRune(AHUD& Hud,int Index,float X,float Y,float D,bool Ready)
 {
  if(!Spellcraft::known(Index) || D<1.f)return;
  static const char* Names[]={"Ember","Mend","Wind","Ward","Purify","Fleet","Storm","Venom","Veil","Drain","Restore","Tempest"};
  const auto Ink=Ready?RuneDye(Index):Dim;
  const auto Rim=Ready?Gilt:Bronze;
  const float U=D/64.f;
  Hud.DrawRect(Rim,X-31*U,Y-31*U,62*U,62*U);
  Hud.DrawRect(Indigo,X-29*U,Y-29*U,58*U,58*U);
  const float CY=Y-8*U;
  const Pen Gem{Hud,X,CY,U,Ink};
  for(int S:{-1,1})
  {
   Gem.line(25*S,-16,20*S,-16,1.3f);
   Gem.line(25*S,-16,25*S,-11,1.3f);
   Gem.line(22*S,-1,22*S,1,2.8f);
  }
  const auto Glow=Ready?FLinearColor(.21f,.39f,.76f,.27f):Velvet;
  Pen{Hud,X,CY,U*1.07f,Glow}.rune(Index);
  Gem.rune(Index);
  if(!Ready)
  {
   // A slash also distinguishes unavailable spells without relying on color.
   Pen{Hud,X,CY,U,Indigo}.line(-17,14,17,-14,6);
   Pen{Hud,X,CY,U,FLinearColor(1.f,.27f,.19f)}.line(-17,14,17,-14,2.8f);
  }
  FitLine(Hud,GEngine?GEngine->GetMediumFont():nullptr,{X-27*U,Y+10*U,54*U,18*U},
   UTF8_TO_TCHAR(Names[Index]),17*U,Ready?Cream:Dim);
 }

 static void PocketIcon(const Pen& P,int I)
 {
  switch(I)
  {
  case 0: // Satchel
   P.line(-7,-10,-5,-15);P.line(-5,-15,5,-15);P.line(5,-15,7,-10);
   P.line(-15,-10,15,-10);P.line(-13,13,13,13);P.line(-3,1,3,1,4);
   for(int S:{-1,1}){P.line(15*S,-10,13*S,13);P.line(15*S,-6,3*S,1);}break;
  case 1:P.book();break;
  case 2:P.ring(-4,3,11);P.ring(5,-4,10);break;
  case 3:P.botanical(Spellcraft::Mint);break;
  case 4:P.rune(Spellcraft::Ward);break;
  case 5:
   P.line(-16,-4,16,-4);P.line(-16,12,16,12);P.line(-10,-12,10,-12);P.line(0,-4,0,2,5);
   for(int S:{-1,1}){P.line(10*S,-12,16*S,-4);P.line(16*S,-4,16*S,12);}break;
  case 6:
   P.line(14,-14,-14,14,3);P.line(14,-14,12,-7);P.line(14,-14,7,-12);
   P.line(-13,2,-2,13,3);break;
  case 7: // Bow
   for(int S:{-1,1})
   {
    P.line(-12,0,-7,16*S,1.3f);P.line(-7,16*S,2,13*S,2.3f);
    P.line(2,13*S,7,7*S,2.3f);P.line(7,7*S,7,0,2.3f);P.line(16,0,11,4*S);
   }
   P.line(-15,0,16,0,2.5f);break;
  default:P.ring(-2,3,12);P.line(4,-7,6,-13,4);P.line(6,-13,13,-16);break;
  }
 }

 static void QuickStrip(const Page& P,const ACryptHero& Hero)
 {
  const auto& L=P.L;
  const auto& Drag=Hero.SpellDrag;
  const bool Moving=Drag.active() && Spellcraft::known(Drag.spell);
  const int Over=Moving?L.slotAt(Drag.x,Drag.y):-1;
  const float D=L.slotSize(),Y=L.slot(0).cy();
  const float Wing=L.slot(0).x-L.ox-.12f*D;
  const float Right=L.width-L.ox-Wing;
  const auto Hint=[&](float X,const FString& First,const FString& Second,FLinearColor Dye)
  {
   P.fill({X,Y-.48f*D,Wing,.96f*D},Indigo);
   FitLine(P.Hud,P.Font,{X+.08f*D,Y-.35f*D,Wing-.16f*D,.34f*D},First,.33f*D,Dye);
   FitLine(P.Hud,P.Font,{X+.08f*D,Y+.01f*D,Wing-.16f*D,.34f*D},Second,.31f*D,Cream);
  };
  if(Moving)
  {
   Hint(L.ox,UTF8_TO_TCHAR(Spellcraft::Spells[Drag.spell].name),TEXT("Drag to a quick slot"),RuneDye(Drag.spell));
   if(Over>=0)
   {
    const int Previous=Hero.QuickSpells.at(Over);
    const bool Swap=Spellcraft::known(Previous) && Previous!=Drag.spell && Hero.QuickSpells.find(Drag.spell)>=0;
    Hint(Right,FString::Printf(TEXT("Slot %d"),Over+1),Swap?TEXT("Release to swap"):TEXT("Release to assign"),Jade);
   }
   else Hint(Right,TEXT("Release outside"),TEXT("the slots to cancel"),Dim);
  }
  else
  {
   Hint(L.ox,TEXT("Drag a learned spell"),TEXT("to a quick slot"),Gilt);
   Hint(Right,TEXT("Tap a slotted spell"),TEXT("here to remove it"),Jade);
  }
  static const char* Defaults[]={"Bag","Journal","Coins","Herbs","Crest","Chest","Sword","Bow","Bomb"};
  for(int I=0;I<9;++I)
  {
   const auto B=L.slot(I);
   const int Bound=Hero.QuickSpells.at(I);
   if(Spellcraft::known(Bound))P.Hud.DrawQuickSpell(Hero,Bound,B.cx(),Y,D);
   else
   {
    P.fill(B,Indigo);
    PocketIcon({P.Hud,B.cx(),Y-.12f*D,D/68.f,Gilt},I);
    FitLine(P.Hud,P.Font,{B.x+.05f*D,Y+.16f*D,.86f*D,.28f*D},UTF8_TO_TCHAR(Defaults[I]),.25f*D,Dim);
   }
   // These are the assignment slots inside the book. Keep combat runes unchanged.
   P.rim(B,I==Over);
   if(I==Over)
   {
    P.fill(B,FLinearColor(.14f,.84f,.51f,.28f));
    const Pen Rim{P.Hud,B.cx(),Y,D/64.f,Jade};
    for(int S:{-1,1}){Rim.line(-29,S*29,29,S*29,4);Rim.line(S*29,-29,S*29,29,4);}
   }
  }
  if(!Moving)return;
  // Float the token clear of the fingertip. Flip it below touches near the top.
  const float X=FMath::Max(.68f*D,FMath::Min(Drag.x,L.width-.68f*D));
  const float S=Drag.y<1.85f*D?-1.f:1.f;
  const float CY=Drag.y-S*1.19f*D;
  P.fill({X-.65f*D,CY-.62f*D,1.30f*D,1.31f*D},FLinearColor(.001f,.002f,.006f,.65f));
  QuickRune(P.Hud,Drag.spell,X,CY,1.26f*D,true);
  for(int A:{-1,1})P.Hud.DrawLine(X+A*.12f*D,CY+S*.67f*D,Drag.x,Drag.y-S*.26f*D,Over<0?Gilt:Jade,.055f*D);
 }

 // Use the same plant geometry at every scale. The live view and static
 // thumbnails occupy separate slots so the selected plant can turn freely.
 static void Model(const Page& P,int Kind,Rect B,bool Live=false)
 {
  const float Size=FMath::Min(B.w,B.h);
  if(Kind!=Spellcraft::Wood && P.Hud.DrawPlantModel(Kind,B.cx(),B.cy(),Size,Live))return;
  Pen{P.Hud,B.cx(),B.cy(),Size/48.f,Gilt}.botanical(Kind);
 }

 static void SpecimenCase(const Page& P,int Kind,Rect B,bool Large)
 {
  const float Unit=FMath::Min(P.L.sx,P.L.sy);
  const float Size=FMath::Min(B.w,B.h);
  const float X=B.cx(),Y=B.cy();
  const FLinearColor Brass(.52f,.35f,.14f);
  const FLinearColor Patina(.027f,.16f,.147f);
  const Pen Edge{P.Hud,X,Y,Unit,Brass};
  // Thin brass instrument marks stay circular on both narrow phones and
  // unfolded screens. Keep them behind the model to protect its silhouette.
  const int Marks=Large?48:24;
  const float R=Size*.465f;
  for(int I=0;I<Marks;++I)
  {
   const float T=2.f*PI*I/Marks,T2=2.f*PI*(I+1)/Marks;
   const float DX=FMath::Cos(T),DY=FMath::Sin(T);
   const float EndX=X+R*DX,EndY=Y+R*DY;
   P.Hud.DrawLine(EndX,EndY,X+R*FMath::Cos(T2),Y+R*FMath::Sin(T2),Patina,Unit);
   const float Tick=I%(Marks/8)==0?.038f:.013f;
   P.Hud.DrawLine(EndX,EndY,EndX+Size*Tick*DX,EndY+Size*Tick*DY,Brass,Unit);
  }
  for(int S:{-1,1})
   for(int T:{-1,1})
   {
    const float U=(B.w*.5f/Unit-9.f)*S,V=(B.h*.5f/Unit-9.f)*T;
    Edge.line(U,V,U-14*S,V,1.2f);
    Edge.line(U,V,U,V-14*T,1.2f);
    Edge.line(U-7*S,V,U,V-7*T,1.2f);
   }
  Model(P,Kind,B,true);
 }

 static void Inspect(const Page& P,int Kind)
 {
  const auto& L=P.L;
  P.fill({0,0,L.width,L.height},FLinearColor(.001f,.002f,.007f,.84f));
  P.cover();
  P.frame(L.box(19,98,1162,622),Showcase,Bronze);
  P.type(L.box(45,21,401,64),UTF8_TO_TCHAR(Spellcraft::Plants[Kind].name),42,Cream,0);
  P.type(L.box(461,21,278,64),FString::Printf(TEXT("%02d    /    %d"),Kind+1,int(Spellcraft::Wood)),29,Gilt);
  P.button(L.close(),TEXT("Back"),Maroon,Cream);
  SpecimenCase(P,Kind,L.orbit(),true);
  P.rim(L.orbit());
  P.button(L.inspectPrev(),TEXT("<  Prev"),Indigo,Gilt,30);
  P.button(L.inspectNext(),TEXT("Next  >"),Indigo,Gilt,30);
  P.type(L.box(308,652,584,54),TEXT("Drag to rotate and tilt"),28,Jade);
 }

 static void Border(const Page& P,bool Shopping)
 {
  const auto& L=P.L;
  P.fill({0,0,L.width,L.height},FLinearColor(.001f,.002f,.007f,.56f));
  P.cover();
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
  if(Shopping)Model(P,Spellcraft::Garlic,Emblem);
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
  P.button(L.spells(),TEXT("Spells"),Herbs?Indigo:Maroon,Herbs?Dim:Gilt,32,!Herbs);
  P.button(L.plants(),TEXT("Plants"),Herbs?Maroon:Indigo,Herbs?Gilt:Dim,32,Herbs);
  for(int I=First;I<FMath::Min(First+Rows,Count);++I)
  {
   const Rect B=L.row(I-First);
   const bool Chosen=Selected==I;
   const bool Locked=!Herbs && Hero.GetLevel()<Spellcraft::Spells[I].level;
   const bool Tracked=Herbs && Hero.TrackedPlant==I;
   const FLinearColor Dye=Chosen?Cream:(Locked?Dim:Gilt);
   P.fill(B,Chosen?Leaf:Indigo);
   P.rim(B,Chosen);
   if(Herbs)Model(P,I,L.box(46,205+(I-First)*70,61,61));
   else
   {
    const float U=FMath::Min(L.sx,L.sy);
    Pen{P.Hud,B.x+.096f*B.w,B.cy(),U,Locked?Dim:RuneDye(I)}.rune(I);
    if(!Locked)
    {
     const Pen Grip{P.Hud,B.x+.035f*B.w,B.cy(),U,Chosen?Jade:Dim};
     for(int A:{-4,4})for(int V:{-8,0,8})Grip.line(A-1,V,A+1,V,3.3f);
    }
   }
   const char* Name=Herbs?Spellcraft::Plants[I].name:Spellcraft::Spells[I].name;
   P.type({B.x+.145f*B.w,B.y,.54f*B.w,B.h},UTF8_TO_TCHAR(Name),29,Locked && !Chosen?Dim:Cream,0);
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
  if(Kind==Spellcraft::Wood)
  {
   const auto Mark=L.box(636,116,71,78);
   Pen{P.Hud,Mark.cx(),Mark.cy(),1.9f*FMath::Min(L.sx,L.sy),Leaf}.botanical(Kind);
   P.type(L.box(722,111,421,52),UTF8_TO_TCHAR(Herb.name),40,Script,0);
   P.type(L.box(722,165,421,35),FString::Printf(TEXT("Owned  %d    /    +%d XP per chop"),
    Hero.StockCount(Kind),Spellcraft::xp(Kind)),25,Umber,0);
   P.fill(L.box(640,214,503,2),Bronze);
   P.paragraph(L.box(642,228,498,103),UTF8_TO_TCHAR(Herb.where),30,Script);
   P.type(L.box(642,346,498,32),TEXT("WOODCUTTING"),23,Umber,0);
   P.paragraph(L.box(642,379,498,79),TEXT("Chopping costs 8 stamina. Equip an axe to gather two logs instead of one."),27,Script);
  }
  else
  {
   const auto Case=L.specimen();
   P.frame(Case,Showcase,Bronze);
   SpecimenCase(P,Kind,L.box(626,124,232,227),false);
   P.rim(Case);
   P.button(L.box(622,353,240,45),TEXT("Inspect in 3D"),Leaf,Cream,25);
   P.type(L.box(882,113,266,59),UTF8_TO_TCHAR(Herb.name),40,Script,0);
   P.type(L.box(882,170,266,41),FString::Printf(TEXT("Owned  %d"),Hero.StockCount(Kind)),29,Leaf,0);
   P.type(L.box(882,209,266,35),FString::Printf(TEXT("+%d XP per harvest"),Spellcraft::xp(Kind)),25,Umber,0);
   P.fill(L.box(882,253,266,2),Bronze);
   P.paragraph(L.box(882,264,266,136),UTF8_TO_TCHAR(Herb.where),26,Script);
   P.type(L.box(622,407,113,55),TEXT("USED IN"),22,Umber,0);
   P.paragraph(L.box(739,404,412,62),Uses(Kind),25,Script);
  }
  const FString Hint=Hero.TrackedPlant==Kind?Hero.TrackHint():
   (Spellcraft::nocturnal(Kind) && !Hero.IsMidnight()?TEXT("Harvest from 00:00 to 00:59."):
    TEXT("Track to see distance and direction."));
  P.paragraph(L.box(642,464,498,59),Hero.SpellFeedback.IsEmpty()?Hint:Hero.SpellFeedback,24,Maroon);
  P.button(L.track(),Hero.TrackedPlant==Kind?TEXT("Stop tracking"):TEXT("Track in the field"),Leaf,Cream,30,Hero.TrackedPlant==Kind);
  const int Logs=Hero.StockCount(Spellcraft::Wood);
  const FString Camp=Hero.IsMidnight()?FString(TEXT("Midnight harvest until 00:59")):
   (Logs?FString::Printf(TEXT("Camp until midnight   /   1 of %d wood"),Logs):FString(TEXT("Camp until midnight   /   Need 1 wood")));
  P.button(L.camp(),Camp,Logs && !Hero.IsMidnight()?Maroon:Velvet,Cream,26);
 }

 static FString SpellStats(const ACryptHero& Hero,int Index)
 {
  const auto& Spell=Spellcraft::Spells[Index];
  const float Cost=Hero.ManaCost(Index);
  const FString Mana=Cost==int(Cost)?FString::Printf(TEXT("%.0f MP"),Cost):FString::Printf(TEXT("%.2f MP"),Cost);
  return FString::Printf(TEXT("Lv %d    /    %s    /    %s"),Spell.level,*Mana,
   Spellcraft::targeted(Index)?TEXT("Enemy"):TEXT("Self"));
 }

 // Power includes training. Final damage depends on the foe's armor and resistances.
 static FString SpellEffect(const CryptSkills::Training& Build,int Index)
 {
  const float Power=SkillBook::power(Build,Index);
  switch(Index)
  {
   case Spellcraft::Ember:
    return FString::Printf(TEXT("Hurl %.1f fire power at one foe."),Power);
   case Spellcraft::Storm:
    return FString::Printf(TEXT("Strike with %.1f storm power. Chain to a second foe for %.1f."),Power,SkillBook::chainPower(Build));
   case Spellcraft::Tempest:
    return FString::Printf(TEXT("Hit visible foes nearby with %.1f storm power and root them for 5s."),Power);
   case Spellcraft::Drain:
    return FString::Printf(TEXT("Drain at %.1f power and heal for half the damage dealt."),Power);
   default:return UTF8_TO_TCHAR(Spellcraft::Spells[Index].effect);
  }
 }

 static FString MagicStats(const CryptSkills::Training& Build,int Index)
 {
  FString Line=FString::Printf(TEXT("Magic  /  %.1f%% MP saved  /  %.2fs cooldown"),
   Build.Value(CryptSkills::Id::Focus),SkillBook::cooldown(Build));
  if(Spellcraft::targeted(Index))
   Line+=FString::Printf(TEXT("  /  %.1f m range"),SkillBook::range(Build,Index)*.01f);
  return Line;
 }

 static FString MagicRanks(const CryptSkills::Training& Build,int Index)
 {
  FString Line;
  for(int I=0;I<CryptSkills::Count;++I)
  {
   if(!SkillBook::applies(static_cast<CryptSkills::Id>(I),Index))continue;
   if(!Line.IsEmpty())Line+=TEXT("  /  ");
   Line+=FString::Printf(TEXT("%s %d"),UTF8_TO_TCHAR(CryptSkills::Book[I].Name),Build.Ranks[I]);
  }
  return Line;
 }

 static void Movie(const Page& P,const ACryptHero& Hero,int Index,bool Expanded)
 {
  const auto& L=P.L;
  const auto Screen=Expanded?L.cinema():L.preview();
  const float Unit=FMath::Min(L.sx,L.sy);
  const float T=FMath::Max(1.f,2.f*Unit);
  P.frame(Screen,FLinearColor(.003f,.006f,.014f),Bronze);
  const bool Available=P.Hud.DrawSpellPreview(Index,Hero.PreviewRevision,Screen.x+T,Screen.y+T,Screen.w-T*2,Screen.h-T*2);
  P.rim(Screen);
  if(!Available)
  {
   P.type(Screen,TEXT("Preview unavailable"),25,Dim);
   return;
  }
  if(Expanded)return;
  // Leave the characters and travelling spell clear. An expand mark in
  // the upper corner distinguishes this touch area from the Cast button.
  const Rect Badge{Screen.x+Screen.w-50*Unit,Screen.y+9*Unit,41*Unit,37*Unit};
  P.fill(Badge,FLinearColor(.002f,.005f,.014f,.78f));
  const Pen Expand{P.Hud,Badge.cx(),Badge.cy(),Unit,Gilt};
  for(int X:{-1,1})
   for(int Y:{-1,1})
   {
    Expand.line(11*X,9*Y,4*X,9*Y,2.f);
    Expand.line(11*X,9*Y,11*X,2*Y,2.f);
   }
 }

 static void InspectSpell(const Page& P,const ACryptHero& Hero,int Index)
 {
  const auto& L=P.L;
  const auto& Spell=Spellcraft::Spells[Index];
  P.fill({0,0,L.width,L.height},FLinearColor(.001f,.002f,.007f,.88f));
  P.cover();
  const auto Seal=L.box(38,26,58,56);
  Pen{P.Hud,Seal.cx(),Seal.cy(),1.52f*FMath::Min(L.sx,L.sy),Gilt}.rune(Index);
  P.type(L.box(115,21,335,64),UTF8_TO_TCHAR(Spell.name),41,Cream,0);
  P.type(L.box(475,21,317,64),SpellStats(Hero,Index),27,Jade);
  const FString Status=Hero.GetLevel()<Spell.level?TEXT("Locked"):
   FString::Printf(TEXT("%02d    /    %d"),Index+1,int(Spellcraft::SpellCount));
  P.type(L.box(813,21,176,64),Status,27,Gilt);
  P.button(L.close(),TEXT("Back"),Maroon,Cream);
  Movie(P,Hero,Index,true);
  P.button(L.previewPrev(),TEXT("<  Prev"),Velvet,Gilt,30);
  P.button(L.previewNext(),TEXT("Next  >"),Velvet,Gilt,30);
  P.paragraph(L.box(226,600,748,68),SpellEffect(Hero.GetTraining(),Index),30,Cream);
  P.type(L.box(220,671,760,40),MagicRanks(Hero.GetTraining(),Index),26,Jade);
 }

 static void SpellPage(const Page& P,const ACryptHero& Hero,int Index)
 {
  const auto& L=P.L;
  const auto& Spell=Spellcraft::Spells[Index];
  P.type(L.box(619,104,262,53),UTF8_TO_TCHAR(Spell.name),36,Script,0);
  P.type(L.box(894,104,258,53),SpellStats(Hero,Index),25,Umber,1);
  Movie(P,Hero,Index,false);
  P.paragraph(L.box(619,399,534,45),SpellEffect(Hero.GetTraining(),Index),23,Script);
  P.type(L.box(619,444,534,23),MagicStats(Hero.GetTraining(),Index),22,Leaf,0);
  P.type(L.box(621,467,264,22),TEXT("ONE OF EACH"),21,Umber,0);
  P.type(L.box(890,467,260,22),TEXT("TAP TO INSPECT"),21,Umber,1);
  int I=0;
  for(int Need:Spell.needs)
  {
   if(Need<0)continue;
   const auto Card=L.ingredient(I++,Index);
   const int Have=Hero.StockCount(Need);
   P.fill(Card,Showcase);
   P.rim(Card);
   const auto Ink=Have?Jade:FLinearColor(1.f,.53f,.38f);
   const float Unit=FMath::Min(L.sx,L.sy);
   const float Side=44*Unit;
   Model(P,Need,{Card.cx()-67*Unit,Card.y+2*L.sy,Side,Side});
   P.type({Card.cx()-18*Unit,Card.y,94*Unit,43*L.sy},
    FString::Printf(TEXT("%d owned"),Have),22,Ink,0);
   P.type({Card.x+5*L.sx,Card.y+42*L.sy,Card.w-10*L.sx,31*L.sy},
    UTF8_TO_TCHAR(Spellcraft::Plants[Need].name),24,Cream);
  }
  const FString Issue=Hero.CastIssue(Index);
  const bool Ready=Issue.IsEmpty();
  const FString Hint=Ready?(Spellcraft::targeted(Index)?TEXT("Cast near an enemy."):TEXT("Ready to cast")):Issue;
  P.paragraph(L.box(622,570,529,41),Hero.SpellFeedback.IsEmpty()?Hint:Hero.SpellFeedback,24,Ready?Leaf:Maroon);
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
   Model(P,Kind,Mark);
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
  if(Hero.bInspectSpell && !Hero.bPlantPage && !Hero.bReagentShop && Spellcraft::known(Hero.SelectedSpell))
  {
   InspectSpell(P,Hero,Hero.SelectedSpell);
   return;
  }
  if(Hero.bInspectPlant && Hero.bPlantPage && !Hero.bReagentShop &&
     Hero.SelectedPlant>=0 && Hero.SelectedPlant<Spellcraft::Wood)
  {
   Inspect(P,Hero.SelectedPlant);
   return;
  }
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
  else
  {
   SpellPage(P,Hero,Selected);
   if(L.bar)QuickStrip(P,Hero);
  }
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
  P.fill(B,Indigo);
  P.rim(B);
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
 const bool Bar=Hero.bSpellBookOpen && !Hero.bPlantPage && !Hero.bInspectSpell && !Hero.bReagentShop;
 Grimoire::Draw({*this,{W,H,Bar}},Hero);
}

void ACryptMobileHUD::DrawQuickSpell(const ACryptHero& Hero,int32 Index,float CenterX,float CenterY,float Size)
{
 Grimoire::QuickRune(*this,Index,CenterX,CenterY,Size,Hero.CastIssue(Index).IsEmpty());
}

void ACryptMobileHUD::DrawBookShortcut(const ACryptHero& Hero,float W,float H)
{
 Grimoire::Shortcut({*this,{W,H}},Hero);
}
