#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "Engine/Texture2D.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"

bool ACryptMobileHUD::DrawPlantModel(int32 Kind,float CenterX,float CenterY,float Size,bool bLive)
{
 if(Kind<0 || Kind>=Spellcraft::Wood || Size<1.f)return false;
 if(!bTriedHerbs)
 {
  bTriedHerbs=true;
  TArray<uint8> Bytes;
  const FString File=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("SpellBook/Book.bin"));
  auto Loaded=MakeShared<HerbPortrait::Album>();
  if(FFileHelper::LoadFileToArray(Bytes,*File) && Loaded->load(Bytes.GetData(),Bytes.Num()))
  {
   HerbAlbum=Loaded;
   HerbViews.SetNum(int32(Spellcraft::Wood)+1);
  }
  else UE_LOG(LogTemp,Warning,TEXT("Missing or invalid spell book geometry in %s"),*File);
 }
 if(!HerbAlbum.IsValid())return false;
 const auto* Hero=Cast<ACryptHero>(GetOwningPawn());
 if(!Hero)return false;
 // The fifteen static thumbnails and one reusable interactive view share
 // geometry and atlas data. Full-screen pictures refresh only when dragged.
 const int32 Slot=bLive?int32(Spellcraft::Wood):Kind;
 const int32 Side=bLive?384:96;
 UTexture2D* View=HerbViews[Slot].Get();
 const double Now=FPlatformTime::Seconds();
 const float Yaw=bLive?Hero->PlantYaw:0.f, Pitch=bLive?Hero->PlantPitch:0.f;
 const bool bMoved=Yaw!=PortraitYaw || Pitch!=PortraitPitch;
 if(!View || (bLive && (PortraitKind!=Kind || (bMoved && Now>=NextPortrait))))
 {
  TArray<uint8> PixelData;
  PixelData.SetNumUninitialized(Side*Side*4);
  if(!HerbAlbum->render(Kind,Side,Yaw,Pitch,PixelData.GetData()))return false;
  if(!View)
  {
   View=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8,NAME_None,
     TConstArrayView64<uint8>(PixelData.GetData(),PixelData.Num()));
   if(!View)return false;
   HerbViews[Slot]=View;
   View->NeverStream=true;
   View->SRGB=true;
   View->Filter=TF_Bilinear;
   View->UpdateResource();
  }
  else
  {
   // Transfer ownership to the render thread, including the region descriptor.
   auto* Region=new FUpdateTextureRegion2D(0,0,0,0,Side,Side);
   uint8* Source=static_cast<uint8*>(FMemory::Malloc(PixelData.Num()));
   FMemory::Memcpy(Source,PixelData.GetData(),PixelData.Num());
   View->UpdateTextureRegions(0,1,Region,Side*4,4,Source,
    [](uint8* Data,const FUpdateTextureRegion2D* Regions){FMemory::Free(Data);delete Regions;});
  }
  if(bLive)
  {
   PortraitKind=Kind;PortraitYaw=Yaw;PortraitPitch=Pitch;
   NextPortrait=Now+1./(Hero->bInspectPlant?30.:18.);
  }
 }
 DrawTexture(View,CenterX-Size*.5f,CenterY-Size*.5f,Size,Size,0,0,1,1,FLinearColor::White,BLEND_Translucent);
 return true;
}
