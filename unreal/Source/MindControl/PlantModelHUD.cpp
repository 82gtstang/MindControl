#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "BookTexture.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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
 auto& View=HerbViews[Slot];
 const double Now=FPlatformTime::Seconds();
 const float Yaw=bLive?Hero->PlantYaw:0.f, Pitch=bLive?Hero->PlantPitch:0.f;
 const bool bMoved=Yaw!=PortraitYaw || Pitch!=PortraitPitch;
 if(!View || (bLive && (PortraitKind!=Kind || (bMoved && Now>=NextPortrait))))
 {
  TArray64<uint8> PixelData;
  PixelData.SetNumUninitialized(Side*Side*4);
  if(!HerbAlbum->render(Kind,Side,Yaw,Pitch,PixelData.GetData()))return false;
  if(!Grimoire::UpdateView(View,Side,Side,MoveTemp(PixelData)))return false;
  if(bLive)
  {
   PortraitKind=Kind;PortraitYaw=Yaw;PortraitPitch=Pitch;
   NextPortrait=Now+1./(Hero->bInspectPlant?30.:18.);
  }
 }
 DrawTexture(View,CenterX-Size*.5f,CenterY-Size*.5f,Size,Size,0,0,1,1,FLinearColor::White,BLEND_Translucent);
 return true;
}
