#pragma once
#include "Engine/Texture2D.h"
#include "RHI.h"

namespace Grimoire
{
 // Only allocate the GPU texture once per slot. The render command retains
 // its own pixel buffer and region, even if the player immediately turns a page.
 inline bool UpdateView(TObjectPtr<UTexture2D>& Slot,int32 Width,int32 Height,TArray64<uint8>&& Pixels)
 {
  if(Pixels.Num()!=int64(Width)*Height*4)return false;
  if(!Slot)
  {
   Slot=UTexture2D::CreateTransient(Width,Height,PF_B8G8R8A8,NAME_None,
     TConstArrayView64<uint8>(Pixels.GetData(),Pixels.Num()));
   if(!Slot)return false;
   Slot->NeverStream=true;
   Slot->SRGB=true;
   Slot->Filter=TF_Bilinear;
   Slot->UpdateResource();
   return true;
  }
  auto Region=MakeShared<FUpdateTextureRegion2D,ESPMode::ThreadSafe>(0,0,0,0,Width,Height);
  auto Buffer=MakeShared<TArray64<uint8>,ESPMode::ThreadSafe>(MoveTemp(Pixels));
  Slot->UpdateTextureRegions(0,1,&Region.Get(),Width*4,4,Buffer->GetData(),
    [Buffer,Region](uint8*,const FUpdateTextureRegion2D*){});
  return true;
 }
}
