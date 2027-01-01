#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "RealmPaint.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

// Draws RealmPaint's triangles on the game's canvas, with the three pictures
// from Content/MenuArt.
namespace
{
UTexture2D* LoadMenuArt(const TCHAR* Name,bool bLetters)
{
 const FString File=FPaths::ProjectContentDir()/TEXT("MenuArt")/Name;
 TArray<uint8> Bytes;
 FImage Image;
 if(!FFileHelper::LoadFileToArray(Bytes,*File) || !FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Image) ||
    Image.SizeX<4 || Image.SizeY<4)
 {
  UE_LOG(LogTemp,Error,TEXT("Menu picture missing or unreadable: %s"),*File);
  return nullptr;
 }
 Image.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
 TArray64<uint8> Level=MoveTemp(Image.RawData);
 if(bLetters)
 {
  // The sheet stores coverage as grey. Keep the letters white to their edges.
  for(int64 I=0;I<Level.Num();I+=4)
  {
   Level[I+3]=Level[I];
   Level[I]=Level[I+1]=Level[I+2]=255;
  }
 }
 int32 W=Image.SizeX,H=Image.SizeY;
 auto* Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Level.GetData(),Level.Num()));
 if(!Texture || !Texture->GetPlatformData())return nullptr;
 // Smaller copies keep text and wood grain steady when they are scaled down.
 for(int32 Step=0;Step<3 && W%2==0 && H%2==0;++Step)
 {
  const int32 HalfW=W/2,HalfH=H/2;
  TArray64<uint8> Half;
  Half.SetNumUninitialized(int64(HalfW)*HalfH*4);
  for(int32 Y=0;Y<HalfH;++Y)
   for(int32 X=0;X<HalfW;++X)
   {
    const uint8* A=&Level[(int64(2*Y)*W+2*X)*4];
    const uint8* B=A+int64(W)*4;
    uint8* Out=&Half[(int64(Y)*HalfW+X)*4];
    for(int32 C=0;C<4;++C)Out[C]=uint8((int32(A[C])+A[C+4]+B[C]+B[C+4]+2)/4);
   }
  auto* Mip=new FTexture2DMipMap(HalfW,HalfH,1);
  Texture->GetPlatformData()->Mips.Add(Mip);
  Mip->BulkData.Lock(LOCK_READ_WRITE);
  FMemory::Memcpy(Mip->BulkData.Realloc(Half.Num()),Half.GetData(),Half.Num());
  Mip->BulkData.Unlock();
  Level=MoveTemp(Half);
  W=HalfW;H=HalfH;
 }
 Texture->NeverStream=true;
 Texture->SRGB=true;
 Texture->LODGroup=TEXTUREGROUP_UI;
 Texture->Filter=TF_Trilinear;
 Texture->AddressX=TA_Clamp;
 Texture->AddressY=TA_Clamp;
 Texture->UpdateResource();
 return Texture;
}

std::string Plain(const FString& Text)
{
 return TCHAR_TO_UTF8(*Text);
}
}

bool ACryptMobileHUD::PaintMenu(const RealmPaint::Painter& Paint)
{
 constexpr const TCHAR* Names[]={TEXT("Letters.png"),TEXT("Dawn.jpg"),TEXT("Oak.jpg")};
 MenuArt.SetNum(UE_ARRAY_COUNT(Names));
 for(const auto& Run:Paint.runs)
 {
  const int32 Sheet=int32(Run.sheet);
  if(!MenuArt[Sheet] && !(TriedMenuArt>>Sheet&1))
  {
   TriedMenuArt|=1<<Sheet;
   MenuArt[Sheet]=LoadMenuArt(Names[Sheet],Sheet==0);
  }
  if(!MenuArt[Sheet])
  {
   if(Sheet==0)return false;
   continue;
  }
  TArray<FCanvasUVTri> Triangles;
  Triangles.Reserve(Run.count/3);
  // Neighbouring corners usually share a colour. Convert each run of them once.
  RealmPaint::Ink Last(0x000000,0.f);
  FLinearColor Tint(0.f,0.f,0.f,0.f);
  const auto Colour=[&](const RealmPaint::Ink& Ink)
  {
   if(Ink.r!=Last.r || Ink.g!=Last.g || Ink.b!=Last.b)
    Tint=FLinearColor(FColor(uint8(Ink.r*255.f+.5f),uint8(Ink.g*255.f+.5f),uint8(Ink.b*255.f+.5f)));
   Last=Ink;
   Tint.A=Ink.a;
   return Tint;
  };
  for(int32 I=Run.first;I<Run.first+Run.count;I+=3)
  {
   const auto* D=&Paint.dots[I];
   auto& T=Triangles.Emplace_GetRef();
   T.V0_Pos=FVector2D(D[0].x,D[0].y);T.V0_UV=FVector2D(D[0].u,D[0].v);T.V0_Color=Colour(D[0].ink);
   T.V1_Pos=FVector2D(D[1].x,D[1].y);T.V1_UV=FVector2D(D[1].u,D[1].v);T.V1_Color=Colour(D[1].ink);
   T.V2_Pos=FVector2D(D[2].x,D[2].y);T.V2_UV=FVector2D(D[2].u,D[2].v);T.V2_Color=Colour(D[2].ink);
  }
  // K2_DrawTriangle ignores transparency, which letters and soft edges need.
  if(Triangles.IsEmpty() || !MenuArt[Sheet]->GetResource())continue;
  FCanvasTriangleItem Item(Triangles,MenuArt[Sheet]->GetResource());
  Item.BlendMode=SE_BLEND_Translucent;
  Canvas->DrawItem(Item);
 }
 return true;
}

void ACryptMobileHUD::DrawStartMenu(const ACryptHero& Hero,float W,float H,const FString& Status)
{
 const RealmUI::StartMenu Layout(W,H);
 const bool bClass=HeroClasses::valid(Hero.HeroClassId);
 RealmPaint::StartWords Words;
 Words.label[0]=Hero.bHasAdventure?"Continue":"New game";
 Words.hint[0]=bClass?std::string("Solo, ")+HeroClasses::get(Hero.HeroClassId).name:std::string("Solo, choose a class");
 Words.label[1]="Co-op";
 Words.hint[1]="Play with a friend";
 Words.label[2]="Options";
 Words.hint[2]="Graphics, sound and controls";
 Words.label[3]="Quit game";
 Words.hint[3]="Close MindControl";
 Words.at=Hero.CoopMenu.TitleRow;
 Words.pad=Hero.UsingGamepad();
 if(Hero.IsLeaving())Words.wait="Returning to the start menu";
 else if(!Hero.bHeroReady)Words.wait="Loading your adventure";
 if(Hero.IsSaveProtected())Words.note="Save unreadable. This session cannot be saved.";
 else if(!Status.IsEmpty())Words.note=Plain(Status);
 Words.warning=true;
 RealmPaint::Painter Paint(Layout.frame.scale);
 RealmPaint::start(Paint,Layout,Words);
 if(PaintMenu(Paint))return;
 // Without its lettering the menu still has to work.
 UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
 for(int32 I=0;I<RealmUI::StartMenu::Rows;++I)
 {
  const auto Row=Layout.frame.pixels(Layout.row(I));
  DrawRect(FLinearColor(.03f,.01f,.01f,.9f),Row.x,Row.y,Row.w,Row.h);
  DrawText(UTF8_TO_TCHAR(Words.label[I].c_str()),FLinearColor(.95f,.8f,.5f),Row.x+.06f*Row.w,Row.y+.3f*Row.h,Font,Row.h*.02f,false);
 }
}

bool ACryptMobileHUD::DrawRealm(const ACryptHero& Hero,float W,float H)
{
 // A steady number: about a third of a second of frames.
 const double Frame=FApp::GetDeltaTime();
 if(Frame>0.)MenuFrameTime=MenuFrameTime>0.?FMath::Lerp(MenuFrameTime,Frame,FMath::Clamp(Frame*3.,.02,1.)):Frame;
 if(Hero.IsLeaving()){DrawStartMenu(Hero,W,H,FString());return true;}
 const auto& Menu=Hero.Realm;
 if(!Menu.IsOpen())return false;
 RealmPaint::RealmWords Words;
 Words.note=Plain(Hero.SaveStatus);
 Words.fps=ShownFrames();
 Words.now=FPlatformTime::Seconds();
 Words.partner=Hero.HasPartner();
 if(Hero.UsingGamepad())Words.focus=Menu.Under(Hero.GamepadCursor().x*W,Hero.GamepadCursor().y*H,W,H);
 RealmPaint::Painter Paint(Menu.Scale(W,H));
 RealmPaint::realm(Paint,Menu,W,H,Words);
 PaintMenu(Paint);
 return true;
}

int32 ACryptMobileHUD::ShownFrames() const
{
 return MenuFrameTime>0.?FMath::RoundToInt(1./MenuFrameTime):0;
}

void ACryptMobileHUD::DrawFrameCounter(float W,float H)
{
 RealmPaint::Painter Paint(H/720.f);
 RealmPaint::counter(Paint,W/Paint.scale*.5f,ShownFrames());
 PaintMenu(Paint);
}
