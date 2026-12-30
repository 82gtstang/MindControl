#include "CryptMobileHUD.h"
#include "PokerTrim.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

void ACryptMobileHUD::DrawGoldBorder(float X,float Y,float Width,float Height,bool bSelected)
{
 if(!Canvas || Width<3.f || Height<3.f)return;
 if(!bPokerReferenceChecked)
 {
  bPokerReferenceChecked=true;
  PokerReference=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Environment/MindControl/T_PokerReference.T_PokerReference"));
 }
 if(!PokerReference){DrawMapEdge(X,Y,Width,Height);return;}
 const float Scale=FMath::Clamp(FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f),.65f,2.4f);
 bool bDown=false;
 if(Height<Canvas->SizeY*.30f)
  if(auto* PC=GetOwningPlayerController())
  {
   float PX=0,PY=0;
   PC->GetInputTouchState(ETouchIndex::Touch1,PX,PY,bDown);
   bDown=bDown && PX>=X && PY>=Y && PX<X+Width && PY<Y+Height;
  }
 const FLinearColor Tint=bDown?FLinearColor(1.36f,1.22f,.8f):
   bSelected?FLinearColor(1.17f,1.08f,.94f):FLinearColor::White;
 PokerTrim::edge(Width,Height,Scale,[&](float U,float V,float W,float H,int SX,int SY,int SW,int SH)
 {
  DrawTexture(PokerReference,X+U,Y+V,W,H,(1536.f+SX+.5f)/2048.f,(SY+.5f)/256.f,
   (SW-1.f)/2048.f,FMath::Max(.01f,SH-1.f)/256.f,Tint,BLEND_Translucent);
 });
}

void ACryptMobileHUD::DrawMapEdge(float X,float Y,float Width,float Height)
{
 if(!Canvas || Width<3 || Height<3)return;
 const float T=FMath::Clamp(FMath::Min(Canvas->SizeX/800.f,Canvas->SizeY/450.f),1.f,4.f);
 const FLinearColor Gold(1.f,.66f,.18f),Light(1.f,.84f,.44f);
 DrawRect(Light,X,Y,Width,T);
 DrawRect(Gold,X,Y+Height-T,Width,T);
 DrawRect(Light,X,Y,T,Height);
 DrawRect(Gold,X+Width-T,Y,T,Height);
}
