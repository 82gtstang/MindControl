#include "CryptMobileHUD.h"
#include "BookTexture.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool ACryptMobileHUD::DrawSpellPreview(int32 Index,uint32 Revision,float X,float Y,float Width,float Height)
{
 if(!Spellcraft::known(Index) || Width<1.f || Height<1.f)return false;
 // The HUD keeps only the selected clip and one screen texture. Draw is
 // called only on spell pages, so the decoder sleeps everywhere else.
 const bool Changed=Index!=PreviewClock.spell;
 if(Changed || (PreviewBytes.IsEmpty() && Revision!=PreviewClock.revision))
 {
  PreviewFrame=INDEX_NONE;
  PreviewBytes.Reset();
  const FString File=FPaths::Combine(FPaths::ProjectContentDir(),
    FString::Printf(TEXT("SpellBook/Cast%02d.bin"),Index));
  if(!FFileHelper::LoadFileToArray(PreviewBytes,*File) ||
     !PreviewClip.load(PreviewBytes.GetData(),PreviewBytes.Num(),Index))
  {
   PreviewBytes.Empty();
   UE_LOG(LogTemp,Warning,TEXT("Missing or invalid spell preview %s"),*File);
  }
 }
 const int32 Frame=PreviewClock.frame(Index,Revision,FPlatformTime::Seconds());
 if(Frame<0 || PreviewBytes.IsEmpty())return false;
 if(Frame!=PreviewFrame || !SpellView)
 {
  const uint32 StartByte=PreviewClip.offsets[Frame];
  const uint32 ByteCount=PreviewClip.offsets[Frame+1]-StartByte;
  FImage Image;
  if(!FImageUtils::DecompressImage(PreviewBytes.GetData()+StartByte,ByteCount,Image) ||
     Image.SizeX!=SpellPreview::Width || Image.SizeY!=SpellPreview::Height)
  {
   UE_LOG(LogTemp,Warning,TEXT("Invalid spell preview %d at frame %d"),Index,Frame);
   PreviewBytes.Empty();
   return false;
  }
  Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
  if(!Grimoire::UpdateView(SpellView,Image.SizeX,Image.SizeY,MoveTemp(Image.RawData)))return false;
  PreviewFrame=Frame;
 }
 const float Scale=FMath::Min(Width/SpellPreview::Width,Height/SpellPreview::Height);
 const float W=Scale*SpellPreview::Width,H=Scale*SpellPreview::Height;
 DrawTexture(SpellView,X+(Width-W)*.5f,Y+(Height-H)*.5f,W,H,0,0,1,1,FLinearColor::White,BLEND_Opaque);
 return true;
}
