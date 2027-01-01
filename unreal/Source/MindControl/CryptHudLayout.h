#pragma once

#include "CoreMinimal.h"
#include "CryptSkills.h"

struct FCryptHudLayout
{
 static FVector2D LeftStickAnchor() { return FVector2D(.125f,.82f); }
 static FVector2D RightStickAnchor() { return FVector2D(.89f,.405f); }
 // Button size from the options page. The sticks already reach the screen edge,
 // so they shrink with the buttons but never grow past their normal size.
 static inline float ButtonScale=1.f;
 FCryptHudLayout(float W,float H)
 {
  ScreenWidth=W; ScreenHeight=H;
  Scale=FMath::Max(.7f,FMath::Min(W/1600.f,H/900.f));
  Radius=ButtonScale*FMath::Min(FMath::Min(66.f*Scale,W*.047f),H*.061f);
  MapSize=FVector2D(FMath::Min(332.f*Scale,W*.32f),FMath::Min(214.f*Scale,H*.24f));
  MapOrigin=FVector2D(W-MapSize.X-18*Scale,12*Scale);
  // Leave room for the bottom quick strip on near-square foldables.
  const float Left=W-3.8f*Radius,Right=W-1.48f*Radius;
  const float Bottom=H-1.55f*Radius,Upper=Bottom-2.32f*Radius;
  CastSpell=FVector2D(Left,Upper);
  Jump=FVector2D(Right,Upper);
  Skill=FVector2D(Left,Bottom);
  Attack=FVector2D(Right,Bottom);
  Bag=FVector2D(Right,Upper-2.32f*Radius);
  Interact=FVector2D(110*Scale,FMath::Min(210*Scale,H*.47f));
  SatchelSize=FVector2D(FMath::Min(W*.58f,H*1.03f),H*.88f);
  SatchelOrigin=FVector2D(W*.433f-SatchelSize.X*.5f,H*.025f);
  // Leave a full-height column for the nine destinations. The bag
  // button sits outside that column, even on the unfolded display.
  SatchelOrigin.X=FMath::Min(SatchelOrigin.X,.61*W-SatchelSize.X);
  ItemRadius=FMath::Min(SatchelSize.X*.101f,SatchelSize.Y*.077f);
  UtilityRadius=FMath::Min(ItemRadius*.76f,32.f*Scale);
  Save=InSatchel(.18f,.95f);
  Restore=InSatchel(.82f,.95f);
  RightThumbCenter=RightStickAnchor()*FVector2D(W,H);
  LeftThumbCenter=LeftStickAnchor()*FVector2D(W,H);
  StickRadius=FMath::Min(1.f,ButtonScale)*FMath::Min(W*.107f,H*.128f);
  LogSize=FVector2D(FMath::Min(W*.235f,255.f*Scale),105.f*Scale);
  LogOrigin=FVector2D(20.f*Scale,H*.62f-LogSize.Y);
  LogOlder=LogOrigin+FVector2D(LogSize.X-46.f*Scale,13.f*Scale);
  LogNewer=LogOrigin+FVector2D(LogSize.X-18.f*Scale,13.f*Scale);
 }

 // A compact quick-access strip fits between both movement controls.
 float QuickSlotSize() const {return FMath::Min(ScreenWidth*.058f,ScreenHeight*.09f);}
 FVector2D QuickSlot(int32 I) const {const float D=QuickSlotSize();return FVector2D(ScreenWidth*.5f+(I-4)*D,ScreenHeight-D*.56f);}
 int32 QuickChoice(FVector2D P) const
 {
  for(int32 I=0;I<9;++I) if(HitPocket(P,QuickSlot(I),QuickSlotSize()*.48f)) return I;
  return INDEX_NONE;
 }
 // Four reference-image actions, plus separate end-of-hand utilities.
 FVector2D PokerButtonSize(int32 I) const
 {
  return I<4 ? FVector2D(ScreenWidth*.232, FMath::Min(ScreenWidth*.232*128./400.,ScreenHeight*.145))
             : FVector2D(ScreenWidth*.15,ScreenHeight*.068);
 }
 FVector2D PokerButtonOrigin(int32 I) const
 {
  if(I<4) return FVector2D(ScreenWidth*(.025+.24*I),ScreenHeight*.985-PokerButtonSize(I).Y);
  return FVector2D(ScreenWidth*(.34+.17*(I-4)),ScreenHeight*.745);
 }
 // Independent amount controls: down, entry field, up.
 FVector2D PokerRaiseOrigin(int32 I) const
 {
  return FVector2D(ScreenWidth*(I==0?.745:I==1?.795:.925),ScreenHeight*.755);
 }
 FVector2D PokerRaiseSize(int32 I) const
 {
  return FVector2D(ScreenWidth*(I==1?.13:.05),ScreenHeight*.072);
 }
 FVector2D PokerKeyOrigin(int32 I) const
 {
  return FVector2D(ScreenWidth*(.36+.095*(I%3)),ScreenHeight*(.30+.105*(I/3)));
 }
 FVector2D PokerKeySize() const { return FVector2D(ScreenWidth*.09,ScreenHeight*.095); }
 int32 PokerRaiseChoice(const FVector2D& P,bool bEntry) const
 {
  const int32 Count=bEntry?12:3;
  for(int32 I=0;I<Count;++I)
  {
   const FVector2D A=bEntry?PokerKeyOrigin(I):PokerRaiseOrigin(I);
   const FVector2D B=A+(bEntry?PokerKeySize():PokerRaiseSize(I));
   if(P.X>=A.X && P.X<=B.X && P.Y>=A.Y && P.Y<=B.Y) return I;
  }
  return INDEX_NONE;
 }
 int32 PokerChoice(const FVector2D& Point) const
 {
  for(int32 I=0;I<6;++I)
  {
   const FVector2D A=PokerButtonOrigin(I),B=A+PokerButtonSize(I);
   if(Point.X>=A.X && Point.X<=B.X && Point.Y>=A.Y && Point.Y<=B.Y) return I;
  }
  return INDEX_NONE;
 }
 double ScreenWidth=0,ScreenHeight=0;

 bool Hit(const FVector2D& Point,const FVector2D& Center) const
 {
  return FMath::Abs(Point.X-Center.X)<=Radius && FMath::Abs(Point.Y-Center.Y)<=Radius;
 }

 FVector2D InSatchel(float X,float Y) const
 {
  return SatchelOrigin+FVector2D(X*SatchelSize.X,Y*SatchelSize.Y);
 }

 FVector2D WeaponPocket(int32 Index) const
 {
  return InSatchel(.245f+.17f*Index,.44f);
 }

 FVector2D SupplyPocket(int32 Index) const
 {
  return InSatchel(.215f+.1425f*Index,.61f);
 }

 FVector2D BombCenter(bool bThrow=false) const {return InSatchel(bThrow?.65f:.35f,.79f);}
 FVector2D BombSize() const {return SatchelSize*FVector2D(.28f,.093f);}
 static constexpr int32 InnCount=9;
 FVector2D InnPanelOrigin() const
 {
  return FVector2D(SatchelOrigin.X+SatchelSize.X+.014*ScreenWidth,.035*ScreenHeight);
 }
 FVector2D InnPanelSize() const
 {
  return FVector2D(Bag.X-Radius-.014*ScreenWidth-InnPanelOrigin().X,.88*ScreenHeight);
 }
 FVector2D InnRow(int32 Index) const
 {
  return InnPanelOrigin()+InnPanelSize()*FVector2D(.5,.141+(Index+.5)*.094);
 }
 FVector2D InnRowSize(int32) const {return InnPanelSize()*FVector2D(.934,.085);}
 int32 InnChoice(FVector2D Point) const
 {
  for(int32 I=0;I<InnCount;++I)
   if(HitSkillControl(Point,InnRow(I),InnRowSize(I))) return I;
  return INDEX_NONE;
 }
 bool HitBomb(FVector2D P,bool bThrow=false) const {return HitSkillControl(P,BombCenter(bThrow),BombSize());}

 FVector2D SkillsTab() const { return InSatchel(.50f,.27f); }
 FVector2D SkillBack() const { return InSatchel(.86f,.105f); }
 FVector2D SkillTrialButton() const { return InSatchel(.595f,.105f); }
 FVector2D SkillTrialSize() const { return SatchelSize*FVector2D(.30f,.098f); }
 static float SkillTierY(int32 Tier) { return .56f+.145f*Tier; }
 FVector2D SkillTier(int32 Tier) const { return InSatchel(.50f,SkillTierY(Tier)); }
 FVector2D SkillTierSize() const { return SatchelSize*FVector2D(.88f,.126f); }
 // The Magic shortcut occupies both the skill icon and its adjacent label.
 float SkillHintWidth() const { return float(MapOrigin.X+MapSize.X-Skill.X)-Radius-8*Scale; }
 FVector2D SkillHintCenter() const { return Skill+FVector2D(Radius+8*Scale+.5f*SkillHintWidth(),0); }
 bool HitSpellBookShortcut(FVector2D Point) const
 {
  return FMath::Abs(Point.Y-Skill.Y)<=Radius &&
   Point.X>=Skill.X-Radius && Point.X<=MapOrigin.X+MapSize.X;
 }
 FVector2D SkillDragBadgeSize() const { return FVector2D(FMath::Min(238.0*Scale,ScreenWidth*.32),Radius*.83f); }
 FVector2D SkillDragBadge(FVector2D Point) const
 {
  const FVector2D Half=SkillDragBadgeSize()*.5;
  // Lift the caption clear of the finger and the entire drop target.
  const double Top=Half.Y+6*Scale;
  const double Y=Point.Y-Radius-Half.Y-8*Scale;
  return FVector2D(FMath::Clamp(Point.X,Half.X+6*Scale,ScreenWidth-Half.X-6*Scale),
   FMath::Clamp(Hit(Point,Skill)?Skill.Y-Radius-Half.Y-8*Scale:Y,Top,ScreenHeight-Top));
 }
 bool HitSkillControl(FVector2D P,FVector2D Center,FVector2D Size) const
 {
  const FVector2D D=P-Center;
  return FMath::Abs(D.X)<=.5*Size.X && FMath::Abs(D.Y)<=.5*Size.Y;
 }
 static constexpr int32 SchoolCount=sizeof(CryptSkills::Schools)/sizeof(*CryptSkills::Schools);
 static constexpr float SchoolStep=.90f/SchoolCount;
 static constexpr float SchoolWidth=SchoolStep-.010f;
 FVector2D SchoolTab(int32 I) const { return InSatchel(.05f+(I+.5f)*SchoolStep,.22f); }
 FVector2D SchoolTabSize() const { return SatchelSize*FVector2D(SchoolWidth,.102f); }
 bool HitSchool(FVector2D Point,int32 I) const
 {
  return I>=0 && I<SchoolCount && HitSkillControl(Point,SchoolTab(I),SchoolTabSize());
 }
 // Keep the list between the school tabs and the footer. Details always
 // use the original first-row position, including on the longer Melee page.
 static float SkillRowScale(int32 RowCount) { return RowCount>6?6.f/RowCount:1.f; }
 static float SkillRowY(int32 Row,int32 RowCount)
 {
  return .286f+(.5f+Row)*.108f*SkillRowScale(RowCount);
 }
 FVector2D RankButton(int32 Row,int32 Delta,int32 RowCount=6) const
 {
  return InSatchel(Delta>0?.89f:.65f,SkillRowY(Row,RowCount));
 }
 bool HitSkillName(FVector2D P,int32 Row,bool bTrial=false,int32 RowCount=6) const
 {
  return Row>=0 && Row<RowCount &&
   HitSkillControl(P,InSatchel(bTrial?.50f:.317f,SkillRowY(Row,RowCount)),
    SatchelSize*FVector2D(bTrial?.89f:.524f,.098f*SkillRowScale(RowCount)));
 }
 bool HitRank(FVector2D P,int32 Row,int32 Delta,int32 RowCount=6) const
 {
  return Row>=0 && Row<RowCount &&
   HitSkillControl(P,RankButton(Row,Delta,RowCount),SatchelSize*FVector2D(.11f,.098f*SkillRowScale(RowCount)));
 }
 FVector2D SettingsTab() const { return InSatchel(.28f,.27f); }
 FVector2D LogSize,LogOrigin,LogOlder,LogNewer;
 FVector2D LeftThumbCenter,RightThumbCenter;
 float StickRadius;
 bool InStick(const FVector2D& P) const
 {
  const double Limit=StickRadius*StickRadius;
  return (P-LeftThumbCenter).SizeSquared()<=Limit || (P-RightThumbCenter).SizeSquared()<=Limit;
 }

 FVector2D GearButton(int32 Index) const { return InSatchel(.19f+.20f*Index,.70f); }
 FVector2D GearTab() const { return InSatchel(.72f,.27f); }
 bool HitGear(const FVector2D& Point,const FVector2D& Center) const
 {
  return FMath::Abs(Point.X-Center.X)<=SatchelSize.X*.085 &&
         FMath::Abs(Point.Y-Center.Y)<=SatchelSize.Y*.045;
 }

 bool HitPocket(const FVector2D& Point,const FVector2D& Center,float HalfSize) const
 {
  return FMath::Abs(Point.X-Center.X)<=HalfSize && FMath::Abs(Point.Y-Center.Y)<=HalfSize;
 }

 FVector2D SatchelOrigin,SatchelSize,Save,Restore;
 float ItemRadius,UtilityRadius;
 float Scale;
 float Radius;
 FVector2D MapOrigin,MapSize,Attack,Jump,Bag,Skill,CastSpell,Interact;
};
