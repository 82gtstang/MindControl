#include "CryptHero.h"
#include "CryptGameMode.h"
#include "CryptDungeons.h"
#include "CryptHudLayout.h"
#include "RavenPhotos.h"
#include "RealmEffects.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFramePacer.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/UObjectIterator.h"

// Options chosen in the menus: loading, saving and applying them while the
// game runs. The pages themselves are RealmMenu.h (layout and touches),
// RealmPaint.h (drawing) and RealmMenuHUD.cpp (the screen).
namespace
{
const TCHAR* const PictureSection=TEXT("MindControl.Graphics");
const TCHAR* const ControlSection=TEXT("MindControl.Options");

// Change an engine setting, or put back the value it had when the game
// started. Engine settings outlive a level, so their first values do too.
void TuneEngine(const TCHAR* Name,const FString& Value)
{
 static TMap<FString,FString> First;
 auto* Setting=IConsoleManager::Get().FindConsoleVariable(Name);
 if(!Setting)
 {
  UE_LOG(LogTemp,Warning,TEXT("Options: this engine has no %s"),Name);
  return;
 }
 if(Value.IsEmpty() && !First.Contains(Name))return;
 const FString Original=First.FindOrAdd(Name,Setting->GetString());
 Setting->Set(Value.IsEmpty()?*Original:*Value,ECVF_SetByCode);
}

bool IsGreenery(const UStaticMesh* Mesh)
{
 if(!Mesh)return false;
 const FString Name=Mesh->GetName();
 return Name.StartsWith(TEXT("Grove_")) || Name==TEXT("Bank_Fern") || Name==TEXT("Bank_Heather") || Name==TEXT("Bank_Rush");
}
}

void ACryptHero::LoadRealm()
{
#if PLATFORM_ANDROID
 Realm.RateMask=3;
 for(int32 I=2;I<4;++I)
  if(FPlatformRHIFramePacer::SupportsFramePace(RealmUI::Rates[I]))Realm.RateMask|=1u<<I;
#else
 Realm.RateMask=15;
#endif
 for(int32 I=0;I<RealmUI::Pictures;++I)ShownPicture[I]=RealmUI::PictureOptions[I].normal;
 if(GConfig)
 {
  const auto Read=[](const TCHAR* Section,const RealmUI::Option& Option,int32 Normal)
  {
   int32 Value=Normal;
   GConfig->GetInt(Section,UTF8_TO_TCHAR(Option.key),Value,GGameUserSettingsIni);
   return Value;
  };
  for(int32 I=0;I<RealmUI::Pictures;++I)
   Realm.SetPicture(I,Read(PictureSection,RealmUI::PictureOptions[I],RealmUI::PictureOptions[I].normal));
  for(int32 I=0;I<RealmUI::Controls;++I)
   Realm.SetControl(I,Read(ControlSection,RealmUI::ControlOptions[I],RealmUI::ControlOptions[I].normal));
 }
 for(int32 I=0;I<RealmUI::Sounds;++I)Realm.Sound[I]=FMath::RoundToInt(100.f*GetAudioSetting(I));
 ApplyControls();
 // The scenery is still being placed. TickRealm applies the picture after it.
 NextSweep=0.;
#if WITH_EDITOR && PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
 RavenPhotos::More=[Viewer=TWeakObjectPtr<ACryptHero>(this)](UWorld*,int32 Index,RavenPhotos::Extra& Picture)
 {
  using RealmUI::Page;
  auto* Hero=Viewer.Get();
  constexpr const TCHAR* Names[]={TEXT("11-Start-Menu"),TEXT("12-Options-Graphics"),TEXT("13-Options-Sound"),
   TEXT("14-Options-Controls"),TEXT("15-Pause"),TEXT("16-Graphics-Panel"),
   TEXT("17-Valley-High"),TEXT("18-Valley-Low"),TEXT("19-Road-High"),TEXT("20-Road-Low")};
  if(!Hero || Index>=int32(UE_ARRAY_COUNT(Names)))return false;
  Picture.Name=Names[Index];
  Picture.bMenu=Index<6;
  if(Index==0){Hero->CoopMenu.Reset();Hero->Realm.Close();}
  else if(Index<4)Hero->Realm.Open(Page(int32(Page::Graphics)+Index-1),true);
  else if(Index<6)
  {
   Hero->CoopMenu.Close();
   Hero->Realm.Open(Index==4?Page::Pause:Page::Panel,false);
  }
  else
  {
   Hero->Realm.Choose(Index%2?0:2);
   Hero->ApplyPicture();
   const FVector2D From=Index<8?FVector2D(-600.,-3900.):FVector2D(3400.,2600.);
   const FVector2D To=Index<8?FVector2D(6400.,-9200.):FVector2D(-5200.,9400.);
   Picture.Position=FVector(From,CryptDungeons::GetGroundHeight(From.X,From.Y)+620.);
   Picture.Target=FVector(To,CryptDungeons::GetGroundHeight(To.X,To.Y)+150.);
  }
  return true;
 };
#endif
}

void ACryptHero::SaveRealm() const
{
 if(!GConfig)return;
 for(int32 I=0;I<RealmUI::Pictures;++I)
  GConfig->SetInt(PictureSection,UTF8_TO_TCHAR(RealmUI::PictureOptions[I].key),Realm.Picture[I],GGameUserSettingsIni);
 for(int32 I=0;I<RealmUI::Controls;++I)
  GConfig->SetInt(ControlSection,UTF8_TO_TCHAR(RealmUI::ControlOptions[I].key),Realm.Control[I],GGameUserSettingsIni);
 GConfig->Flush(false,GGameUserSettingsIni);
}

void ACryptHero::ApplyControls()
{
 FCryptHudLayout::ButtonScale=Realm.ButtonScale();
 bTouchStale=true;
}

void ACryptHero::ApplyPicture()
{
 namespace UI=RealmUI;
 const auto& Now=Realm.Picture;
 const auto Changed=[&](int32 Row){return Now[Row]!=ShownPicture[Row];};
 if(Changed(UI::Resolution))
  TuneEngine(TEXT("r.ScreenPercentage"),Now[UI::Resolution]<100?FString::FromInt(Now[UI::Resolution]):FString());
 if(Changed(UI::Rate))
 {
  const int32 Frames=UI::Rates[Now[UI::Rate]];
#if PLATFORM_ANDROID
  FPlatformRHIFramePacer::SetFramePace(Frames);
#else
  if(GEngine)GEngine->SetMaxFPS(float(Frames));
#endif
 }
 if(Changed(UI::Edges))
 {
  const FString Off=Now[UI::Edges]?FString():FString(TEXT("0"));
  TuneEngine(TEXT("r.Mobile.AntiAliasing"),Off);
  TuneEngine(TEXT("r.AntiAliasingMethod"),Off);
 }
 if(Changed(UI::Shadows))
 {
  const int32 Quality=Now[UI::Shadows];
  TuneEngine(TEXT("r.Shadow.MaxCSMResolution"),Quality==1?FString(TEXT("512")):FString());
  for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
  {
   auto* Sun=Cast<UDirectionalLightComponent>(It->GetLightComponent());
   if(!Sun)continue;
   auto* Usual=Sunlight.Find(Sun);
   if(!Usual)
   {
    Usual=&Sunlight.Add(Sun);
    Usual->bShadow=Sun->CastShadows!=0;
    Usual->Moving=Sun->DynamicShadowDistanceMovableLight;
    Usual->Still=Sun->DynamicShadowDistanceStationaryLight;
   }
   const float Reach=Quality==1?.4f:1.f;
   Sun->SetCastShadows(Quality>0 && Usual->bShadow);
   Sun->SetDynamicShadowDistanceMovableLight(Usual->Moving*Reach);
   Sun->SetDynamicShadowDistanceStationaryLight(Usual->Still*Reach);
  }
 }
 auto& Lens=FollowCamera->PostProcessSettings;
 Lens.bOverride_BloomIntensity=Now[UI::Glow]==0;
 Lens.BloomIntensity=0.f;
 Lens.bOverride_ColorGamma=Now[UI::Bright]!=UI::PictureOptions[UI::Bright].normal;
 Lens.ColorGamma=FVector4(1.,1.,1.,Realm.Brightness());
 RealmEffects::Detail=Now[UI::Magic];
 const bool bReach=Changed(UI::View) || Changed(UI::Green);
 ShownPicture=Now;
 if(bReach)SweepScenery();
}

// Draw scenery to a shorter distance. Near and Few leave the closest ground
// as it was, and nothing that a player can pick up or fight is hidden early.
void ACryptHero::SweepScenery()
{
 constexpr float ViewScale[]={.5f,.75f,1.f},GreenScale[]={.45f,.72f,1.f};
 const float View=ViewScale[ShownPicture[RealmUI::View]],Green=GreenScale[ShownPicture[RealmUI::Green]];
 NextSweep=FPlatformTime::Seconds()+8.;
 if(View==1.f && Green==1.f && SceneryReach.IsEmpty())return;
 const UWorld* World=GetWorld();
 for(TObjectIterator<UPrimitiveComponent> It;It;++It)
 {
  auto* Part=*It;
  if(Part->GetWorld()!=World || !Part->IsRegistered())continue;
  auto* Group=Cast<UInstancedStaticMeshComponent>(Part);
  auto* Known=SceneryReach.Find(Part);
  if(!Known)
  {
   FReach Reach;
   Reach.Start=Group?float(Group->InstanceStartCullDistance):0.f;
   Reach.Far=Group?float(Group->InstanceEndCullDistance):Part->LDMaxDrawDistance;
   if(Reach.Far<=0.f)continue;
   const auto* Shape=Cast<UStaticMeshComponent>(Part);
   Reach.bGreen=Shape && IsGreenery(Shape->GetStaticMesh());
   // Signs, herbs and market goods already fade out close to the player.
   if(!Reach.bGreen && Reach.Far<6000.f)continue;
   Known=&SceneryReach.Add(Part,Reach);
  }
  const float Scale=Known->bGreen?Green:FMath::Max(View,FMath::Min(1.f,5000.f/Known->Far));
  if(Known->Scale==Scale)continue;
  Known->Scale=Scale;
  if(Group)Group->SetCullDistances(FMath::RoundToInt(Known->Start*Scale),FMath::RoundToInt(Known->Far*Scale));
  else Part->SetCullDistance(Known->Far*Scale);
 }
}

void ACryptHero::TickRealm()
{
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC || !IsLocallyControlled() || bLeaving)return;
 if(Realm.Finger==TravelMap::Mouse)
 {
  float X=0.f,Y=0.f;
  int32 W=0,H=0;
  PC->GetViewportSize(W,H);
  if(W>0 && H>0 && PC->GetMousePosition(X,Y))HandleRealm(Realm.Move(TravelMap::Mouse,X,W,H));
 }
 const bool bHold=Realm.IsOpen() && !Realm.bFromTitle && !bCoopActive;
 if(bHold!=bWorldHeld)
 {
  // An engine pause would also stop the camera, which shows brightness and
  // glow, and the links that wait for a partner to join.
  bWorldHeld=bHold;
  if(auto* World=GetWorld()->GetWorldSettings())World->SetTimeDilation(bHold?.0001f:1.f);
 }
 if(bRealmStale && Realm.Finger<0)
 {
  bRealmStale=false;
  SaveRealm();
 }
 if(bTouchStale && !Realm.IsOpen())
 {
  bTouchStale=false;
  if(auto* Touch=Cast<ACryptPlayerController>(PC))
  {
   // New sticks start out visible. TickCoop shows them again if play goes on.
   Touch->RefreshTouch();
   Touch->SetVirtualJoystickVisibility(false);
   bGameShown=false;
  }
 }
 if(bHeroReady && FPlatformTime::Seconds()>=NextSweep)
 {
  if(Realm.Picture!=ShownPicture)ApplyPicture();
  SweepScenery();
 }
}

void ACryptHero::HandleRealm(const RealmUI::Event& Event)
{
 using RealmUI::Change;
 switch(Event.change)
 {
  case Change::Picture:
   ApplyPicture();
   bRealmStale=true;
   break;
  case Change::Control:
   ApplyControls();
   bRealmStale=true;
   break;
  case Change::Sound:
   for(int32 I=0;I<RealmUI::Sounds;++I)
    if(Event.row<0 || Event.row==I)SetAudioSetting(I,Realm.Sound[I]/100.f);
   break;
  case Change::Save:
   SaveStatus.Reset();
   SaveProgress();
   break;
  case Change::Leave:
   LeaveToTitle();
   break;
  default: break;
 }
}

void ACryptHero::OpenPause()
{
 if(bLeaving || MenuOpen() || !bHeroReady || IsPreviewingSkill() || IsSeated() || Inn.sleeping() || Health<=0.f)return;
 if(bInventoryOpen)ToggleInventory();
 if(bSpellBookOpen || bReagentShop)CloseBook();
 SkillDrag.cancel();
 CancelSwordInput();
 EndBowAim(false);
 MapGesture.interrupt(FPlatformTime::Seconds());
 MoveAxes=FVector2D::ZeroVector;
 ConsumeMovementInputVector();
 SaveStatus.Reset();
 Realm.Open(RealmUI::Page::Pause,false);
}

// The phone's own back button or back swipe.
void ACryptHero::PhoneBack()
{
 if(bLeaving)return;
 if(Realm.IsOpen()){HandleRealm(Realm.Back());return;}
 if(!GamepadMenuOpen() && !IsSeated()){OpenPause();return;}
 int32 W=0,H=0;
 if(const auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
 if(W>0 && H>0)GamepadBack(W,H);
}

// The level starts again behind the start menu, exactly as it does after a
// co-op visit, so that the next choice begins from the saved adventure.
void ACryptHero::LeaveToTitle()
{
 if(bLeaving)return;
 Realm.Close();
 if(bRealmStale)SaveRealm();
 if(bCoopActive)FinishCoop();
 else {CoopLobby.Stop();CoopLink.Stop();CoopOnline.Stop();}
 if(bLeaving)return;
 bLeaving=true;
 CoopMenu.Reset();
 UGameplayStatics::OpenLevel(this,GetWorld()->GetOutermost()->GetFName());
}

void ACryptHero::Buzz(float Strength)
{
 if(!Realm.Control[RealmUI::Shake])return;
 if(auto* PC=Cast<APlayerController>(GetController()))
  PC->PlayDynamicForceFeedback(Strength,.16f,true,true,true,true);
}
