#pragma once
#include "CoreMinimal.h"

#if WITH_EDITOR && PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
#include "AssetCompilingManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#endif

namespace RavenPhotos
{
#if WITH_EDITOR && PLATFORM_WINDOWS && !UE_BUILD_SHIPPING
// Unreal centimetres from the keep origin. Use the same camera heights and
// sight lines as the furnished rooms. No teleport or changes to quest state.
struct Shot
{
 const TCHAR* Name;
 FVector Position,Target;
 float FieldOfView;
};
inline const Shot Views[]={
 {TEXT("01-War-Room"),{-389.3,119.2,1030.},{-44.1,-53.5,826.},76.f},
 {TEXT("02-Prison"),{40.,-1560.,-862.},{0.,-2360.,-900.},82.f},
 {TEXT("03-Escape-Stairs"),{51.,-2788.,-901.5},{-1.,-3625.,-1361.},83.f},
 {TEXT("04-Postern"),{-30.,-5490.,-1840.},{-420.,-6650.,-1960.},80.f},
 {TEXT("05-Cave"),{-760.,-10300.,-2240.},{-570.,-11150.,-2250.},85.f},
 {TEXT("06-Mine"),{2165.,-41470.,-2376.},{2275.,-42880.,-2355.},80.f},
 {TEXT("07-Refectory"),{-475.,100.,665.},{97.,-147.,477.},71.f},
 {TEXT("08-Colonnade"),{-700.,1700.,532.},{900.,2100.,498.},83.f},
 {TEXT("09-Throne-Hall"),{-565.,0.,12910.},{860.,0.,13157.},73.f},
 {TEXT("10-Salon"),{9247.,26117.4,22198.7},{9735.,25801.,21928.},67.f}
};

// More pictures after the rooms: the menus, and the same valley at two
// graphics settings. Prepares picture number `index`, or returns false when
// there are no more. RealmSettings.cpp supplies it.
struct Extra
{
 FString Name;
 bool bMenu=false;      // The player's own view with the screen drawn over it.
 FVector Position=FVector::ZeroVector,Target=FVector::ZeroVector;
};
inline TFunction<bool(UWorld*,int32,Extra&)> More;

inline void Start(UWorld* world,const FVector& centre)
{
 if(!world || !FApp::IsGame() || !FParse::Param(FCommandLine::Get(),TEXT("RavenPhotos")))return;
 FString run;
 FParse::Value(FCommandLine::Get(),TEXT("RavenCaptureId="),run);
 if(run.IsEmpty())run=FGuid::NewGuid().ToString(EGuidFormats::Digits);
 if(run.Len()>64)return;
 for(TCHAR ch:run)
  if(!FChar::IsHexDigit(ch) && ch!=TEXT('-'))return;
 const FString folder=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Saved/RavenPhotos"));
 IFileManager::Get().MakeDirectory(*folder,true);
 UE_LOG(LogTemp,Display,TEXT("RavenPhotos: waiting for game viewport and materials."));
 // The core ticker also advances when a title screen pauses game timers.
 FTSTicker::GetCoreTicker().AddTicker(TEXT("RavenPhotos"),0.f,
  [weak=TWeakObjectPtr<UWorld>(world),centre,folder,run,cam=TWeakObjectPtr<ACameraActor>(),
   index=int32(0),frames=int32(0),pending=FString(),extra=Extra()](float) mutable
  {
   UWorld* scene=weak.Get();
   if(!scene)return false;
   if(!pending.IsEmpty())
   {
    if(FScreenshotRequest::IsScreenshotRequested() || IFileManager::Get().FileSize(*pending)<=0)return true;
    UE_LOG(LogTemp,Display,TEXT("RavenPhotos: wrote %s"),*pending);
    ++index;
    pending.Reset();
    frames=0;
    const int32 rooms=static_cast<int32>(UE_ARRAY_COUNT(Views));
    extra=Extra();
    if(index>=rooms && !(More && More(scene,index-rooms,extra)))
    {
     FPlatformMisc::RequestExit(false);
     return false;
    }
   }
   APlayerController* pc=scene->GetFirstPlayerController();
   UGameViewportClient* client=scene->GetGameViewport();
   if(!pc || !client || !client->Viewport || client->Viewport->GetSizeXY().X<640)return true;
   if(FAssetCompilingManager::Get().GetNumRemainingAssets()>0)
   {
    frames=0;
    return true;
   }
   if(AHUD* hud=pc->GetHUD())hud->bShowHUD=extra.bMenu;
   const bool room=extra.Name.IsEmpty();
   const Shot view=room?Views[index]:Shot{TEXT(""),extra.Position,extra.Target,80.f};
   const FVector at=room?centre+view.Position:view.Position;
   const FRotator facing=(view.Target-view.Position).Rotation();
   if(!cam.IsValid())cam=scene->SpawnActor<ACameraActor>(at,facing);
   if(!cam.IsValid())return true;
   if(extra.bMenu)
   {
    if(frames==0)pc->SetViewTarget(pc->GetPawn());
   }
   else if(frames==0 || pc->GetViewTarget()!=cam.Get())
   {
    cam->SetActorLocationAndRotation(at,facing);
    cam->GetCameraComponent()->SetFieldOfView(view.FieldOfView);
    pc->SetViewTarget(cam.Get());
    frames=0;
   }
   // Allow visibility, exposure and temporal history to settle on each cut.
   if(++frames<(room?24:48) || FScreenshotRequest::IsScreenshotRequested())return true;
   pending=folder/(run+TEXT("-")+(room?FString(view.Name):extra.Name)+TEXT(".png"));
   FScreenshotRequest::RequestScreenshot(pending,false,false,false);
   return true;
  });
}
#else
inline void Start(UWorld*,const FVector&) {}
#endif
}
