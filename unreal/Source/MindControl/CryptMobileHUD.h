#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HerbPortrait.h"
#include "SpellPreview.h"
#include "CompassMotion.h"
#include "CryptMobileHUD.generated.h"
namespace RealmPaint { struct Painter; }
UCLASS()
class MINDCONTROL_API ACryptMobileHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
 void DrawGoldBorder(float X,float Y,float Width,float Height,bool bSelected=false);
 void DrawMapEdge(float X,float Y,float Width,float Height);
 bool DrawCoop(class ACryptHero& Hero,float W,float H);
 // RealmMenuHUD.cpp: the start menu, options, pause and the graphics panel.
 bool DrawRealm(const class ACryptHero& Hero,float W,float H);
 void DrawStartMenu(const class ACryptHero& Hero,float W,float H,const FString& Status);
 void DrawFrameCounter(float W,float H);
 bool DrawPlantModel(int32 Kind,float CenterX,float CenterY,float Size,bool bLive);

 void DrawQuickSpell(const class ACryptHero& Hero,int32 Index,float CenterX,float CenterY,float Size);
 bool DrawSpellPreview(int32 Index,uint32 Revision,float X,float Y,float Width,float Height);

private:
 bool PaintMenu(const RealmPaint::Painter& Paint);
 int32 ShownFrames() const;
 UPROPERTY(Transient) TArray<TObjectPtr<class UTexture2D>> MenuArt;
 int32 TriedMenuArt=0;
 double MenuFrameTime=0.;
 void DrawMapDiamond(float CenterX,float CenterY,float Radius);
 UPROPERTY(Transient) TObjectPtr<UTexture2D> MapDiamond;
 CompassMotion::Follow CompassView;
 TWeakObjectPtr<AActor> LabelResident;
 FString ResidentCaption;
 double NextResidentCheck=0.;
 UPROPERTY(Transient) TObjectPtr<class UTexture2D> RealmChart;
 bool bAtlasRequested=false;
 UPROPERTY() TObjectPtr<class UTexture2D> SpellView;
 SpellPreview::Playback PreviewClock;
 SpellPreview::Clip PreviewClip;
 TArray<uint8> PreviewBytes;
 int32 PreviewFrame=INDEX_NONE;
 UPROPERTY() TArray<TObjectPtr<class UTexture2D>> HerbViews;
 TSharedPtr<HerbPortrait::Album> HerbAlbum;
 bool bTriedHerbs=false;
 int32 PortraitKind=INDEX_NONE;
 float PortraitYaw=0.f,PortraitPitch=0.f;
 double NextPortrait=0.;
 void DrawInn(const class ACryptHero& Hero,float W,float H);
 void DrawGrimoire(const ACryptHero& Hero,float W,float H);
 void DrawBookShortcut(const ACryptHero& Hero,float W,float H);
 UPROPERTY() class UTexture2D* SatchelTexture=nullptr;
 UPROPERTY() class UTexture2D* FantasyControls=nullptr;
 UPROPERTY() class UTexture2D* PokerReference=nullptr;
 bool bPokerReferenceChecked=false;
 UPROPERTY(Transient) TObjectPtr<UTexture2D> CaptainPortrait;
 bool bTriedCaptainPortrait=false;
 bool bFantasyControlsChecked=false;
 bool bSatchelTextureChecked=false;
 float SatchelOpen=0.f;
};
