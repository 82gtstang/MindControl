#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "StagInn.h"
#include "Engine/Engine.h"

namespace
{
 const FLinearColor Honey(.99f,.75f,.34f);
 const FLinearColor Paper(.99f,.91f,.72f);
 const FLinearColor Fir(.012f,.066f,.058f);
 const FLinearColor Etching(.54f,.30f,.088f);
 const FLinearColor Night(.008f,.014f,.019f);

 // Match the short, branching antlers on the inn's brass crest.
 void Crest(AHUD& Hud,float X,float Y,float S)
 {
  for(int Side:{-1,1})
  {
   const float K=S*Side;
   auto Stroke=[&](float A,float B,float C,float D,float Thickness)
   {
    Hud.DrawLine(X+A*K,Y+B*S,X+C*K,Y+D*S,Honey,S*Thickness);
   };
   Stroke(0,21,6,5,6);
   Stroke(0,4,9,5,6);
   Stroke(7,5,18,0,3);
   Stroke(4,1,19,-12,3);
   Stroke(16,-9,22,-21,2.6f);
   Stroke(16,-9,15,-23,2.5f);
   Stroke(9,-3,7,-15,2.4f);
   Stroke(17,-10,26,-14,2.3f);
  }
 }

 void RoomKey(AHUD& Hud,float X,float Y,float S,FLinearColor Tint)
 {
  for(int I=0;I<16;++I)
  {
   const float A=I*PI/8.f,B=(I+1)*PI/8.f;
   Hud.DrawLine(X+11*S*FMath::Cos(A),Y+11*S*FMath::Sin(A),
    X+11*S*FMath::Cos(B),Y+11*S*FMath::Sin(B),Tint,3.6f*S);
  }
  Hud.DrawLine(X,Y+11*S,X,Y+38*S,Tint,4*S);
  for(int I:{29,36}) Hud.DrawLine(X,Y+I*S,X+9*S,Y+I*S,Tint,4*S);
 }
}

void ACryptMobileHUD::DrawInn(const ACryptHero& Hero,float W,float H)
{
 const auto& Stay=Hero.GetInnStay();
 UFont* Face=GEngine?GEngine->GetMediumFont():nullptr;
 const auto Caption=[&](const FString& Line,float X,float Y,float Limit,float LineHeight,FLinearColor Tint)
 {
  float TW=0,TH=0;
  GetTextSize(Line,TW,TH,Face,1.f);
  if(TW<1 || TH<1)return;
  const float K=FMath::Min(Limit/TW,LineHeight/TH);
  DrawText(Line,Tint,X-.5f*TW*K,Y-.5f*TH*K,Face,K,false);
 };
 if(Stay.sleeping())
 {
  const float Shade=Stay.shade();
  DrawRect(FLinearColor(.006f,.009f,.017f,Shade),0,0,W,H);
  if(Stay.inBed())
  {
   const float K=FMath::Min(W/1140.f,H/720.f);
   DrawRect(FLinearColor(.006f,.012f,.022f,.86f),W*.5f-180*K,H*.88f,360*K,55*K);
   DrawGoldBorder(W*.5f-180*K,H*.88f,360*K,55*K);
   Caption(FString::Printf(TEXT("Resting in room %s"),Hero.RoomName(Stay.key)),
    W*.5f,H*.88f+24*K,315*K,26*K,Paper);
   DrawRect(Etching,W*.5f-170*K,H*.88f+44*K,340*K,2*K);
   DrawRect(Honey,W*.5f-170*K,H*.88f+43*K,340*K*
    (Stay.elapsed-StagStay::LieDown)/(StagStay::Rise-StagStay::LieDown),3*K);
  }
  return;
 }
 if(!Stay.desk())
 {
  if(!Stay.booked() || !StagInn::Ready(Hero.GetWorld()) || Hero.bInventoryOpen)return;
  const FVector P=StagInn::Local(Hero.GetActorLocation());
  if(FMath::Abs(P.X)>900. || FMath::Abs(P.Y)>602. || P.Z<0. || P.Z>675.)return;
  const float K=FMath::Min(W/1190.f,H/790.f);
  const float T=FMath::Max(95*K,H*.119f);
  DrawRect(Fir,W*.5f-84*K,T,168*K,43*K);
  DrawGoldBorder(W*.5f-84*K,T,168*K,43*K);
  RoomKey(*this,W*.5f-60*K,T+14*K,.56f*K,Honey);
  Caption(FString::Printf(TEXT("Room %s"),Hero.RoomName(Stay.key)),W*.5f+10*K,T+21*K,104*K,23*K,Paper);
  return;
 }

 const StagStay::Ledger Page(W,H);
 const float S=Page.s;
 const auto Fill=[&](StagStay::Rect R,FLinearColor Tint){DrawRect(Tint,R.x,R.y,R.w,R.h);};
 const auto Rim=[&](StagStay::Rect R,bool Selected=false){DrawGoldBorder(R.x,R.y,R.w,R.h,Selected);};
 const auto Inset=[&](StagStay::Rect R,float Margin,FLinearColor Tint)
 {
  const float D=Margin*S;
  DrawRect(Tint,R.x+D,R.y+D,R.w-2*D,R.h-2*D);
 };
 const auto TextAt=[&](const FString& Line,float X,float Y,float Size,float Width,FLinearColor Tint)
 {
  Caption(Line,Page.x+X*S,Page.y+Y*S,Width*S,Size*S,Tint);
 };
 const auto Brass=[&](float L,float T,float D){Fill(Page.box(L,T,D,1.6f),Etching);};
 const auto Base=Page.box(0,0,600,530);
 Fill(Page.box(-4,6,612,534),FLinearColor(.003f,.005f,.007f,.65f));
 Fill(Base,Etching);
 Inset(Base,3,Night);
 Inset(Base,9,Honey);
 Inset(Base,10.5f,Fir);
 Inset(Base,18,FLinearColor(.012f,.035f,.037f));
 Rim(Base);
 for(int X:{28,572})
  for(int Y:{28,502})
  {
   Fill(Page.box(X-3,Y-3,6,6),Honey);
   Fill(Page.box(X-5,Y-1,10,2),Honey);
  }
 Brass(40,54,205); Brass(355,54,205);
 Crest(*this,Page.x+300*S,Page.y+54*S,S);
 TextAt(TEXT("The Stag Inn"),300,106,47,510,Honey);
 TextAt(TEXT("Choose a room for one night"),300,160,28,510,Paper);
 const FLinearColor Dye[]={{.012f,.109f,.07f},{.145f,.024f,.023f},{.02f,.058f,.15f},
  {.093f,.031f,.117f},{.012f,.109f,.07f}};
 for(int32 I=0;I<StagStay::Rooms;++I)
 {
  const auto R=Page.room(I);
  const bool Selected=I==Stay.selected;
  Fill(R,Selected?Paper:Dye[I]);
  Rim(R,Selected);
  const FLinearColor Mark=Selected?Fir:Honey;
  RoomKey(*this,R.x+48*S,R.y+28*S,.94f*S,Mark);
  TextAt(Hero.RoomName(I),88+106*I,288,33,78,Selected?Fir:Paper);
 }
 const bool Enough=Hero.TreasureCount>=StagStay::Price;
 TextAt(FString::Printf(TEXT("One night costs %d treasure. You have %d."),StagStay::Price,Hero.TreasureCount),
  300,346,26,524,Enough?Honey:FLinearColor(1.f,.41f,.25f));
 TextAt(TEXT("Sleep to restore full health and stamina."),300,376,23,524,Paper);
 Fill(Page.leave(),Fir);
 Rim(Page.leave());
 TextAt(TEXT("Leave"),123,444,27,146,Paper);
 Fill(Page.book(),Enough?FLinearColor(.82f,.51f,.19f):Night);
 Rim(Page.book(),Enough);
 TextAt(Enough?FString::Printf(TEXT("Rent room %s"),Hero.RoomName(Stay.selected)):FString(TEXT("Not enough treasure")),
  391,444,30,310,Enough?Night:Paper);
}
