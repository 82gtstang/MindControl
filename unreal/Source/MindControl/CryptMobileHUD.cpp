#include "CryptMobileHUD.h"
#include "CryptHero.h"
#include "CryptGameMode.h"
#include "TownLabels.h"
#include "BookTexture.h"
#include "Async/Async.h"
#include "CryptAbilities.h"
#include "SkillBook.h"
#include "SwordSlot.h"
#include "CryptMonster.h"
#include "CryptDungeons.h"
#include "CryptHudLayout.h"
#include "TravelMapLayout.h"
#include "StableSites.h"
#include "GuildHall.h"
#include "HAL/PlatformTime.h"
#include "CryptWorldLayout.h"
#include "FrontierTownPlan.h"
#include "RavenshollowPlan.h"
#include "RavenCitadelPlan.h"
#include "RavenCavePlan.h"
#include "InputCoreTypes.h"
#include "Misc/ScopeExit.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include <array>
#include <initializer_list>

// The relief, sea chart, bridges and roads are one static texture. Navigation,
// labels and positions stay live. No UObject access is needed to paint it.
namespace EldenChart
{
using Frontier::Point;
constexpr int Width=930,Height=672;
constexpr double SpanX=Frontier::MaxX-Frontier::MinX,SpanY=Frontier::MaxY-Frontier::MinY;
static_assert(Width*SpanX==Height*SpanY);
struct Dye
{
 double r,g,b;
 Dye wash(Dye end,double amount)const
 {
  return {Frontier::Mix(r,end.r,amount),Frontier::Mix(g,end.g,amount),Frontier::Mix(b,end.b,amount)};
 }
 Dye light(double gain)const {return {gain*r,gain*g,gain*b};}
};
inline Point Pixel(Point p)
{
 return {(p.y-Frontier::MinY)*Width/SpanY,(Frontier::MaxX-p.x)*Height/SpanX};
}

inline TArray64<uint8> Paint()
{
 using Frontier::Smooth;
 TArray64<uint8> data;
 data.SetNumUninitialized(Width*Height*4);
 const auto put=[&](int x,int y,Dye color,double opacity=1.)
 {
  auto* target=data.GetData()+4*(y*Width+x);
  if(opacity<1.) color=Dye{double(target[2]),double(target[1]),double(target[0])}.wash(color,opacity);
  target[0]=uint8(std::clamp(color.b,0.,255.));
  target[1]=uint8(std::clamp(color.g,0.,255.));
  target[2]=uint8(std::clamp(color.r,0.,255.));
  target[3]=255;
 };
 constexpr double stride=SpanY/Width;
 // Sample a halo for relief shading. Directional light comes from the
 // northwest. Use the same highlands, continental shelf and relief fields
 // as the 3D world, and keep these samples off the game thread.
 constexpr int pitch=Width+2;
 TArray<float> ridges;
 ridges.Reserve((Height+2)*pitch);
 for(int y=-1;y<=Height;++y)
  for(int x=-1;x<=Width;++x)
  {
   const Point p{Frontier::MaxX-(y+.5)*stride,Frontier::MinY+(x+.5)*stride};
   const double summit=Frontier::Mountains(p);
   const double field=Frontier::ReliefField(p,83800.);
   const double wrinkle=Frontier::ReliefField({p.y,-p.x},37800.);
   ridges.Add(float(summit*(.86+.19*wrinkle)+.105*field+.07*wrinkle));
  }
 std::uint32_t seed=78131;
 for(int y=0;y<Height;++y)
  for(int x=0;x<Width;++x)
  {
   const Point p{Frontier::MaxX-(y+.5)*stride,Frontier::MinY+(x+.5)*stride};
   const double bank=Frontier::CoastDistance(p)/stride;
   seed=1664525u*seed+1013904223u;
   const double grain=double(seed>>24)/255.-.5;
   const int i=(y+1)*pitch+x+1;
   const double z=ridges[i],light=(ridges[i+1]+ridges[i+pitch]-ridges[i-1]-ridges[i-pitch]);
   if(bank>0.)
   {
    const double tint=1.-Smooth(0.,29.,bank);
    const double surf=.5+.5*std::cos(.9*bank);
    auto water=Dye{19,54,78}.wash({37,121,145},tint);
    if(bank<14.) water=water.wash({110,192,188},surf*surf*(1.-bank/14.)*.59);
    if(bank<1.2) water={194,222,207};
    put(x,y,water.light(1.+grain*.085+z*.13));
    continue;
   }
   const double crop=Frontier::ReliefField({.8*p.x,.8*p.y},42300.);
   const double grove=Smooth(-.24,.46,crop+.36*grain);
   auto soil=Dye{166,158,83}.wash({53,95,57},grove);
   soil=soil.wash({209,169,83},Smooth(.50,.87,-crop));
   soil=soil.wash({100,99,93},Smooth(.12,.5,z));
   soil=soil.wash({220,229,225},Smooth(.49,.83,z+.16*grain));
   soil=soil.light(1.+std::clamp(4.5*light,-.4,.4)+grain*.19);
   soil=soil.wash({223,195,135},Smooth(-3.8,0.,bank));
   put(x,y,soil);
  }
 const auto ink=[&](Point a,Point b,double radius,Dye color)
 {
  const double dx=b.x-a.x,dy=b.y-a.y;
  const double length2=std::max(dx*dx+dy*dy,.0001);
  const int x0=std::max(0,int(std::min(a.x,b.x)-radius-1.));
  const int x1=std::min(Width-1,int(std::max(a.x,b.x)+radius+1.));
  const int y0=std::max(0,int(std::min(a.y,b.y)-radius-1.));
  const int y1=std::min(Height-1,int(std::max(a.y,b.y)+radius+1.));
  for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x)
  {
   const double u=x+.5-a.x,v=y+.5-a.y;
   const double t=std::clamp((u*dx+v*dy)/length2,0.,1.);
   const double d=std::sqrt((u-t*dx)*(u-t*dx)+(v-t*dy)*(v-t*dy));
   if(d<radius+.5) put(x,y,color,std::min(1.,radius+.5-d));
  }
 };
 const auto trace=[&](auto sample,int steps,double radius,Dye color)
 {
  auto start=Pixel(sample(0.));
  for(int i=1;i<=steps;++i)
  {
   const auto end=Pixel(sample(double(i)/steps));
   ink(start,end,radius,color);
   start=end;
  }
 };
 const auto course=[](double t)
 {
  constexpr double start=(Frontier::LandNorth-Frontier::SpringX)/(Frontier::LandNorth-Frontier::LandSouth);
  return Frontier::RiverAt(Frontier::Mix(start,1.,t));
 };
 trace(course,720,4.6,{43,76,72});
 trace(course,720,3.5,{87,197,212});
 trace(course,720,2.2,{34,125,177});
 const auto spring=Pixel(course(0.));
 ink(spring,spring,6.,{35,93,133});
 ink(spring,spring,4.6,{114,215,231});
 for(double x:Frontier::FallsX)
 {
  const auto at=Pixel({x,Frontier::RiverY(x)});
  for(double offset:{-2.,1.})
   ink({at.x-3,at.y+offset-1},{at.x+3,at.y+offset+1},.9,{234,255,255});
 }
 for(int pass=0;pass<2;++pass)
  for(int road=0;road<Frontier::RoadCount;++road)
   trace([road](double t){return Frontier::AlongRoad(road,t);},240,
         pass?1.65:3.1,pass?Dye{255,218,134}:Dye{98,70,35});
 // In plan view the short abutments and stone deck mark a safe crossing.
 for(const auto& crossing:Frontier::RiverBridges())
 {
  const auto at=Pixel(crossing.center);
  const Point tangent{crossing.axis.y,-crossing.axis.x};
  const auto deck=[=](double u,double v)
  {
   return Point{at.x+tangent.x*u-tangent.y*v,at.y+tangent.y*u+tangent.x*v};
  };
  ink(deck(-7,0),deck(7,0),4.8,{53,39,32});
  ink(deck(-7,0),deck(7,0),3.5,{248,226,180});
  for(double u:{-8.,8.}) ink(deck(u,-4),deck(u,4),1.6,{77,49,25});
 }
 // An eight-point brass compass fits into the open northwestern sea.
 const Point wind{39.,38.};
 ink(wind,wind,26.,{224,178,93});
 ink(wind,wind,24.5,{27,45,49});
 ink(wind,wind,19.5,{154,124,69});
 ink(wind,wind,18.5,{25,51,61});
 for(int i=0;i<8;++i)
 {
  const double angle=i*.7853981633974483;
  const double length=i%2?18.:i==0?32.:29.;
  for(int d=0;d<length;++d)
  {
   const double half=(1.-d/length)*(i%2?3.:5.5);
   const Point tip{wind.x+d*std::sin(angle),wind.y-d*std::cos(angle)};
   ink({tip.x-half*std::cos(angle),tip.y-half*std::sin(angle)},tip,.8,{171,100,43});
   ink(tip,{tip.x+half*std::cos(angle),tip.y+half*std::sin(angle)},.8,i==0?Dye{247,102,49}:Dye{254,232,172});
  }
 }
 ink(wind,wind,5.2,{247,189,89});
 ink(wind,wind,3.1,{38,64,71});
 return data;
}
}

void ACryptMobileHUD::DrawHUD()
{
 Super::DrawHUD();
 if(!Canvas) return;
 const float W=Canvas->SizeX, H=Canvas->SizeY;
 const FCryptHudLayout Layout(W,H);
 const float S=Layout.Scale;
 const FLinearColor Panel(.035f,.055f,.08f,.9f);
 const FLinearColor Gold(.96f,.79f,.44f);
 const FLinearColor Bronze(.53f,.37f,.21f,.95f);
 const FLinearColor Ink(.061f,.083f,.099f,.97f);
 enum class EIcon { Fist, Sword, Axe, Spear, Jump, Swim, Bag, Talk, Save, Restore, Castle, Town, Fire, Storm, Bow, Bomb, Book };
 if(!bAtlasRequested)
 {
  bAtlasRequested=true;
  const TWeakObjectPtr<ACryptMobileHUD> Viewer(this);
  AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,[Viewer]()
  {
   auto Pixels=EldenChart::Paint();
   AsyncTask(ENamedThreads::GameThread,[Viewer,Pixels=MoveTemp(Pixels)]() mutable
   {
    if(auto* Hud=Viewer.Get())
     Grimoire::UpdateView(Hud->RealmChart,EldenChart::Width,EldenChart::Height,MoveTemp(Pixels));
   });
  });
 }
 if(!bFantasyControlsChecked)
 {
  bFantasyControlsChecked=true;
  FantasyControls=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Environment/MindControl/T_FantasyControls.T_FantasyControls"));
 }
 const auto ArtCell=[](EIcon Shape)->int32
 {
  switch(Shape)
  {
   case EIcon::Fist:return 0;
   case EIcon::Sword:case EIcon::Axe:case EIcon::Spear:return 1;
   case EIcon::Jump:return 2;
   case EIcon::Bag:return 4;
   case EIcon::Talk:return 5;
   case EIcon::Fire:return 6;
   case EIcon::Storm:return 7;
   case EIcon::Bow:return 8;
   case EIcon::Bomb:return 9;
   case EIcon::Swim:return 10;
   case EIcon::Save:case EIcon::Restore:return 13;
   case EIcon::Castle:case EIcon::Town:return 12;
   default:return INDEX_NONE;
  }
 };
 const auto Art=[&](EIcon Shape,FVector2D Center,float Side,bool Selected=false)->bool
 {
  const int32 Cell=ArtCell(Shape);
  if(!FantasyControls || Cell==INDEX_NONE) return false;
  const float U=(Cell%4)*.25f,V=(Cell/4)*.25f;
  const FLinearColor Tint=Selected?FLinearColor(1.18f,1.08f,.85f,1):FLinearColor::White;
  DrawTexture(FantasyControls,Center.X-Side*.5f,Center.Y-Side*.5f,Side,Side,U,V,.25f,.25f,Tint,BLEND_Translucent);
  return true;
 };
 const auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor Color,float Width=1.6f)
 {
  DrawLine(A.X,A.Y,B.X,B.Y,Color,Width*S);
 };
 const auto Frame=[&](float X,float Y,float Width,float Height,FLinearColor Fill,FLinearColor Border)
 {
  const float T=FMath::Max(1.f,1.4f*S);
  DrawRect(FLinearColor(.005f,.009f,.012f,.62f),X+3*S,Y+4*S,Width,Height);
  DrawRect(Border,X,Y,Width,Height);
  DrawRect(Fill,X+T,Y+T,Width-2*T,Height-2*T);
  DrawRect(FLinearColor(.86f,.67f,.38f,.70f),X+T,Y+T,FMath::Min(Width-2*T,18.f*S),T);
  DrawRect(FLinearColor(.86f,.67f,.38f,.70f),X+Width-19.4f*S,Y+Height-2*T,18*S,T);
 };
 const auto MenuFrame=[&](float X,float Y,float Width,float Height,FLinearColor Fill,FLinearColor Edge)
 {
  DrawRect(FLinearColor(.005f,.009f,.012f,.62f),X+2*S,Y+3*S,Width,Height);
  DrawRect(Fill,X,Y,Width,Height);
  DrawGoldBorder(X,Y,Width,Height,Edge==Gold);
 };
 const auto Icon=[&](EIcon Shape,FVector2D Center,float Size,FLinearColor Color)
 {
  if(Art(Shape,Center,Size*2.f)) return;
  const auto Segment=[&](float X1,float Y1,float X2,float Y2)
  {
   Stroke(Center+FVector2D(X1,Y1)*Size,Center+FVector2D(X2,Y2)*Size,Color,1.85f);
  };
  const auto Path=[&](std::initializer_list<FVector2D> Points)
  {
   auto Previous=Points.begin();
   for(auto Next=Previous+1;Next!=Points.end();++Next,++Previous)
    Stroke(Center+*Previous*Size,Center+*Next*Size,Color,1.8f);
  };
  switch(Shape)
  {
   case EIcon::Book:
    Path({{-.92,-.58},{-.46,-.65},{0,-.48},{.46,-.65},{.92,-.58},{.92,.56},
          {.46,.49},{0,.67},{-.46,.49},{-.92,.56},{-.92,-.58}});
    Segment(0,-.48,0,.67);
    for(float Side:{-1.f,1.f})
     for(float Y:{-.28f,.02f,.32f}) Segment(.22f*Side,Y,.66f*Side,Y-.09f);
    break;
   case EIcon::Bomb:
    Path({{-.55,-.45},{.38,-.45},{.73,-.05},{.65,.55},{0,.82},{-.65,.55},{-.73,-.05},{-.55,-.45}});
    Path({{-.15,-.45},{-.15,-.75},{.42,-.75},{.55,-.95}}); break;
   case EIcon::Bow:
    Path({{-.38,-.83},{.14,-.66},{.45,-.25},{.52,0},{.45,.25},{.14,.66},{-.38,.83},{-.38,-.83}});
    Path({{-.75,0},{.80,0},{.54,-.24},{.80,0},{.54,.24}});
    break;
   case EIcon::Fire:
    Path({{-.32,.87},{-.76,.38},{-.62,-.18},{-.19,.12},{.11,-.91},{.67,-.19},{.78,.49},{.38,.87},{-.32,.87}});
    break;
   case EIcon::Storm:
    Path({{.16,-.91},{-.67,.14},{-.09,.14},{-.39,.92},{.72,-.23},{.15,-.23},{.16,-.91}});
    break;
   case EIcon::Fist:
    Path({{-.7,.65},{-.86,-.1},{-.55,-.69},{.48,-.78},{.81,-.4},{.72,.2},{.39,.65},{-.7,.65}});
    Path({{-.58,.2},{-.23,-.16},{.38,-.07},{.65,.16}});
    for(int32 Knuckle=0;Knuckle<3;++Knuckle) Segment(-.45f+.32f*Knuckle,-.68f,-.35f+.32f*Knuckle,-.28f);
    break;
   case EIcon::Sword:
    Path({{-.25,.06},{.71,-.86},{.88,-.78},{.12,.36}});
    Segment(-.43,.06,.22,.57); Segment(-.08,.31,-.61,.86);
    break;
   case EIcon::Axe:
    Segment(-.61,.84,.45,-.74);
    Path({{.25,-.44},{-.15,-.81},{.45,-.87},{.89,-.48},{.67,.06},{.25,-.44}});
    break;
   case EIcon::Spear:
    Segment(-.69,.86,.51,-.46);
    Path({{.35,-.31},{.38,-.69},{.86,-.87},{.75,-.35},{.35,-.31}});
    break;
   case EIcon::Jump:
    Path({{-.63,-.17},{0,-.79},{.63,-.17}});
    Segment(0,-.76,0,.57); Segment(-.55,.70,.55,.70);
    break;
   case EIcon::Swim:
    Path({{-.76,.28},{-.40,.08},{-.05,.28},{.30,.08},{.68,.28}});
    Path({{-.76,.61},{-.40,.41},{-.05,.61},{.30,.41},{.68,.61}});
    Path({{-.41,-.32},{.53,-.32},{.16,-.68}});
    Segment(.53,-.32,.16,-.05);
    break;
   case EIcon::Bag:
    Path({{-.63,-.29},{-.49,-.01},{-.83,.37},{-.66,.77},{.66,.77},{.83,.37},{.48,-.01},{.63,-.29},{-.63,-.29}});
    Path({{-.55,-.34},{-.67,-.72},{.66,-.72},{.55,-.34}}); Segment(-.43,-.08,.43,-.08);
    break;
   case EIcon::Talk:
    Path({{-.8,-.62},{.8,-.62},{.8,.37},{.06,.37},{-.48,.78},{-.44,.37},{-.8,.37},{-.8,-.62}});
    Segment(-.53,-.23,.54,-.23); Segment(-.53,.03,.30,.03);
    break;
   case EIcon::Save:
    Path({{-.73,-.62},{.52,-.62},{.74,-.4},{.74,.68},{-.73,.68},{-.73,-.62}});
    Path({{-.42,-.62},{-.42,-.12},{.36,-.12},{.36,-.62}}); Segment(-.29,.36,.29,.36);
    break;
   case EIcon::Restore:
    Path({{.72,-.45},{.24,-.78},{-.42,-.72},{-.72,-.25},{-.66,.33},{-.19,.74},{.40,.67},{.76,.26}});
    Path({{-.77,-.70},{-.73,-.24},{-.29,-.29}});
    break;
   case EIcon::Castle:
    Path({{-.84,.69},{-.84,-.58},{-.51,-.58},{-.51,-.23},{-.16,-.23},{-.16,-.58},{.17,-.58},{.17,-.23},{.51,-.23},{.51,-.58},{.84,-.58},{.84,.69},{-.84,.69}});
    Path({{-.25,.66},{-.25,.19},{.25,.19},{.25,.66}});
    break;
   case EIcon::Town:
    Path({{-.82,-.12},{0,-.78},{.82,-.12},{.54,-.12},{.54,.69},{-.54,.69},{-.54,-.12},{-.82,-.12}});
    Path({{-.18,.69},{-.18,.19},{.19,.19},{.19,.69}});
    break;
  }
 };
 const auto WeaponIcon=[](ECryptWeapon Weapon)
 {
  switch(Weapon)
  {
   case ECryptWeapon::Sword:return EIcon::Sword;
   case ECryptWeapon::Axe:return EIcon::Axe;
   case ECryptWeapon::Spear:return EIcon::Spear;
   case ECryptWeapon::Bow:return EIcon::Bow;
   default:return EIcon::Fist;
  }
 };
 const auto WeaponName=[](ECryptWeapon Weapon)
 {
  switch(Weapon)
  {
   case ECryptWeapon::Sword:return TEXT("Longsword");
   case ECryptWeapon::Axe:return TEXT("Battle axe");
   case ECryptWeapon::Spear:return TEXT("Spear");
   case ECryptWeapon::Bow:return TEXT("Bow");
   default:return TEXT("Unarmed");
  }
 };
 ACryptHero* Hero=Cast<ACryptHero>(GetOwningPawn());
 // The canvas has a separate early return for each modal screen. Draw
 // the pointer last, including over the title, book, lift and card table.
 const bool bPadHints=Hero && Hero->UsingGamepad();
 ON_SCOPE_EXIT
 {
  if(bPadHints && Hero->GamepadMenuOpen() && !Hero->IsPreviewingSkill())
  {
   const auto& Cursor=Hero->GamepadCursor();
   const float X=Cursor.x*W,Y=Cursor.y*H;
   const float R=FMath::Max(6.f,H*.012f);
   const auto Color=Cursor.pressed?FLinearColor(.34f,1.f,.61f):Gold;
   for(int32 Side:{-1,1})
   {
    for(float Weight:{.52f,.21f})
    {
     const auto LineColor=Weight>.3f?FLinearColor::Black:Color;
     DrawLine(X,Y+Side*R,X-R,Y,LineColor,R*Weight);
     DrawLine(X,Y+Side*R,X+R,Y,LineColor,R*Weight);
    }
   }
   DrawRect(Color,X-R*.13f,Y-R*.13f,.26f*R,.26f*R);
   if(!Cursor.pressed)
   {
    const FString Hint=TEXT("A Select    B Back");
    const float K=.95f*S;
    float TW=0,TH=0;
    GetTextSize(Hint,TW,TH,nullptr,K);
    const float Left=FMath::Clamp(X-TW*.5f,6.f*S,W-TW-6.f*S);
    const float Top=Y>H*.75f?Y-TH-2.f*R:Y+2.f*R;
    DrawRect(Ink,Left-4*S,Top-2*S,TW+8*S,TH+4*S);
    DrawText(Hint,Gold,Left,Top,nullptr,K,false);
   }
  }
 };
 if(Hero && DrawCoop(*Hero,W,H))return;
 // Leave the satchel at its current position so the same detail page resumes instantly.
 if(!Hero || Hero->IsPreviewingSkill()) return;
 if(Hero->GetInnStay().busy()){DrawInn(*Hero,W,H);return;}
 if(Hero->bSpellBookOpen || Hero->bReagentShop)
 {
  DrawGrimoire(*Hero,W,H);
  return;
 }
 if(Hero->GuildDesk!=INDEX_NONE)
 {
  const GuildJobs::Board Desk(W,H);
  const int32 Hall=Hero->GuildDesk;
  const FString Town=Hall>=0 && Hall<Frontier::Count?
   FString(UTF8_TO_TCHAR(Frontier::Towns[Hall].name)):FString(TEXT("Ravenshollow"));
  const FLinearColor Navy(.013f,.031f,.052f,.99f),Parchment(.94f,.86f,.70f),Mint(.35f,.94f,.66f);
  DrawRect(FLinearColor(.004f,.009f,.018f,.73f),0,0,W,H);
  MenuFrame(Desk.x,Desk.y,Desk.w,Desk.h,Navy,Gold);
  UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
  const auto Letter=[&](const FString& Text,double X,double Y,double Width,double Height,FLinearColor Tint,bool bCenter=false)
  {
   float TW=0.f,TH=0.f;
   GetTextSize(Text,TW,TH,Font,1.f);
   const float Fit=FMath::Min(float(Desk.w*Width)/FMath::Max(1.f,TW),float(Desk.h*Height)/FMath::Max(1.f,TH));
   DrawText(Text,Tint,Desk.x+Desk.w*X-(bCenter?TW*Fit*.5:0.),Y-TH*Fit*.5,Font,Fit,false);
  };
  Letter(Town+TEXT(" Guild Hall"),.036,Desk.y+.073*Desk.h,.51,.072,Gold);
  Letter(FString::Printf(TEXT("Guild clerk   /   %s"),GuildHall::Clerk(Hall)),.763,Desk.y+.075*Desk.h,.407,.044,Parchment,true);
  for(int32 I=0;I<CryptQuests::Count;++I)
  {
   const auto& Job=CryptQuests::Data[I];
   const auto Stage=Hero->JobStage(I);
   const bool bHere=Stage==GuildJobs::Return && Hero->IsJobIssuer(I,Hall);
   const bool bSelected=I==Hero->GuildSelection;
   const double Top=Desk.top(I),A=Top+.31*Desk.row,B=Top+.69*Desk.row;
   const FLinearColor Accent=bHere?Mint:bSelected?Gold:Bronze;
   DrawRect(bSelected?FLinearColor(.152f,.085f,.031f):FLinearColor(.032f,.063f,.089f),
            Desk.x+.016*Desk.w,Top+.025*Desk.row,.968*Desk.w,.95*Desk.row);
   if(bSelected)DrawRect(Accent,Desk.x+.016*Desk.w,Top+.025*Desk.row,.006*Desk.w,.95*Desk.row);
   Letter(Job.Title,.034,A,.283,.043,Gold);
   Letter(Job.Giver,.034,B,.283,.035,Parchment);
   Letter(Job.Objective,.337,A,.407,.039,FLinearColor::White);
   const bool bAssigned=Stage==GuildJobs::Objective || Stage==GuildJobs::Return;
   const FString Terms=bAssigned?FString::Printf(TEXT("Return to %s"),*Hero->JobReturnName(I)):
    Stage==GuildJobs::Done?FString(TEXT("Reward received")):FString(TEXT("Turn in at this hall"));
   Letter(Terms,.337,B,.407,.035,bHere?Mint:Parchment);
   const TCHAR* Decision=Stage==GuildJobs::Available?TEXT("Accept"):
    Stage==GuildJobs::Objective?TEXT("In progress"):
    Stage==GuildJobs::Done?TEXT("Complete"):bHere?TEXT("Turn in"):TEXT("Return elsewhere");
   Letter(Decision,.864,A,.207,.043,bHere?Mint:Stage==GuildJobs::Available?Gold:Parchment,true);
   FString Reward=FString::Printf(TEXT("%d gold"),Job.Treasure);
   if(Job.Reward!=ECryptWeapon::Unarmed)Reward+=FString::Printf(TEXT(" + %s"),WeaponName(Job.Reward));
   Letter(Reward,.864,B,.207,.036,Gold,true);
  }
  Letter(TEXT("Tap a job or use Up / Down and Interact"),.5,Desk.y+.895*Desk.h,.93,.039,Gold,true);
  Letter(TEXT("Tap outside the board to close"),.5,Desk.y+.948*Desk.h,.93,.034,Parchment,true);
  return;
 }
 if(Hero->bRavenLiftOpen)
 {
  const RavenTravel::Panel Lift(W,H);
  const int32 Current=Hero->RavenLiftStop();
  DrawRect(FLinearColor(.006f,.012f,.017f,.69f),0,0,W,H);
  MenuFrame(Lift.x,Lift.y,Lift.w,Lift.h,FLinearColor(.018f,.033f,.069f),Gold);
  const auto LiftText=[&](const FString& Label,FVector2D Mid,double Width,double Height,FLinearColor Tint)
  {
   UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
   float TW=0.f,TH=0.f;
   GetTextSize(Label,TW,TH,Font,1.f);
   const float Fit=FMath::Min(float(Width)/FMath::Max(TW,1.f),float(Height)/FMath::Max(TH,1.f));
   DrawText(Label,Tint,Mid.X-TW*Fit*.5,Mid.Y-TH*Fit*.5,Font,Fit,false);
  };
  LiftText(TEXT("RAVENSHOLLOW   /   CASTLE LIFT"),{Lift.x+.398*Lift.w,Lift.y+.073*Lift.h},Lift.w*.69,Lift.h*.059,Gold);
  const auto CloseBox=Lift.close();
  MenuFrame(CloseBox.x,CloseBox.y,CloseBox.w,CloseBox.h,Ink,Bronze);
  LiftText(TEXT("Close"),{CloseBox.x+.5*CloseBox.w,CloseBox.y+.5*CloseBox.h},CloseBox.w*.85,CloseBox.h*.49,Gold);
  for(int32 I=0;I<RavenTravel::Count;++I)
  {
   const auto Slot=Lift.row(I);
   const auto& Stop=RavenCitadel::LiftStops[I];
   const bool bHere=I==Current;
   const bool bBridges=Stop.z==RavenCitadel::Inner::Walk || Stop.z==RavenCitadel::Walk;
   MenuFrame(Slot.x,Slot.y,Slot.w,Slot.h,bHere?FLinearColor(.20f,.106f,.028f):FLinearColor(.035f,.075f,.129f),bHere?Gold:Bronze);
   const double Mid=Slot.x+.5*Slot.w;
   LiftText(UTF8_TO_TCHAR(Stop.name),{Mid,Slot.y+.35*Slot.h},Slot.w*.91,Slot.h*.45,bHere?Gold:FLinearColor::White);
   const FString Caption=bBridges?
    FString::Printf(TEXT("%sBRIDGES  /  %.1f m"),bHere?TEXT("Here  /  "):TEXT(""),Stop.z*.01):
    bHere?FString(TEXT("You are here")):FString::Printf(TEXT("%.1f m"),Stop.z*.01);
   LiftText(Caption,{Mid,Slot.y+.755*Slot.h},Slot.w*.88,Slot.h*(bBridges?.33:.27),bBridges?FLinearColor(.35f,1.f,.77f):Gold);
  }
  return;
 }
 // North is +X. Both scales use the same live roads, footprints, quest targets and walls.
 const auto HeroPosition=Hero->GetActorLocation();
 if(auto* PC=GetOwningPlayerController(); PC && !Hero->bInventoryOpen && !Hero->IsSeated() &&
    !Hero->IsBowAiming() && Hero->MapGesture.page==TravelMap::Page::Closed)
 {
  const double Now=GetWorld()->GetTimeSeconds();
  if(Now>=NextResidentCheck)
  {
   NextResidentCheck=Now+.2;
   TownLabels::Select(PC,Hero,W,H,LabelResident,ResidentCaption);
  }
  FVector Top;
  FVector2D Pin;
  if(TownLabels::Project(PC,LabelResident.Get(),W,H,Top,Pin))
  {
   UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
   float TW=0.f,TH=0.f;
   GetTextSize(ResidentCaption,TW,TH,Font,1.f);
   const float Fit=FMath::Min(.26f*W/FMath::Max(TW,1.f),17.f*S/FMath::Max(TH,1.f));
   const float X=Pin.X-.5f*TW*Fit,Y=Pin.Y-TH*Fit-6.f*S;
   Frame(X-7*S,Y-3*S,TW*Fit+14*S,TH*Fit+6*S,Ink,Bronze);
   DrawText(ResidentCaption,Gold,X,Y,Font,Fit,false);
   float HP=0.f,Maximum=0.f,Protection=0.f;
   FString Duty;
   if(TownCombat::Stats(LabelResident.Get(),HP,Maximum,Protection,Duty))
   {
    const FString Values=FString::Printf(TEXT("%d/%d HP   %d armor%s"),
      FMath::CeilToInt(HP),FMath::RoundToInt(Maximum),FMath::RoundToInt(Protection),*Duty);
    float VW=0.f,VH=0.f;
    GetTextSize(Values,VW,VH,Font,1.f);
    const float ScaleHP=FMath::Min(.33f*W/FMath::Max(1.f,VW),14.f*S/FMath::Max(1.f,VH));
    const float Span=FMath::Max(129.f*S,VW*ScaleHP+14.f*S);
    const float Left=float(Pin.X)-Span*.5f,TopBar=Y-24.f*S;
    Frame(Left,TopBar,Span,22.f*S,Ink,Bronze);
    DrawText(Values,FLinearColor::White,Pin.X-VW*ScaleHP*.5f,TopBar+S,Font,ScaleHP,false);
    DrawRect(FLinearColor(.22f,.025f,.028f),Left+4*S,TopBar+16*S,Span-8*S,4*S);
    DrawRect(FLinearColor(.94f,.09f,.065f),Left+4*S,TopBar+16*S,(Span-8*S)*HP/Maximum,4*S);
   }
  }
 }
 if(const auto* Ally=Hero->Partner(); Ally && !Hero->bInventoryOpen && !Hero->IsSeated() &&
    Hero->MapGesture.page==TravelMap::Page::Closed)
 {
  const FVector Other=Ally->GetActorLocation();
  const auto* PC=GetOwningPlayerController();
  FVector2D Pin;
  if(PC && FVector::DistSquared(Other,HeroPosition)<FMath::Square(10000.) &&
     PC->ProjectWorldLocationToScreen(Other+FVector(0,0,127),Pin) &&
     Pin.X>44*S && Pin.X<W-44*S && Pin.Y>32*S && Pin.Y<H-15*S)
  {
   const FLinearColor Aqua(.06f,1.f,.88f);
   Frame(Pin.X-42*S,Pin.Y-29*S,84*S,24*S,Ink,Aqua);
   const FString Name=Hero->IsCoopGuest()?TEXT("HOST"):TEXT("PARTNER");
   float TW=0,TH=0;GetTextSize(Name,TW,TH,nullptr,S);
   const float FontScale=S*FMath::Min(1.f,72*S/FMath::Max(1.f,TW));
   DrawText(Name,Aqua,Pin.X-TW*FontScale/(2*S),Pin.Y-27*S,nullptr,FontScale,false);
   DrawRect(Aqua,Pin.X-40*S,Pin.Y-9*S,.8f*S*Ally->GetHealth(),3*S);
  }
 }
 const int32 Chart=Hero->GetChartIndex();
 const bool bCastleChart=Hero->HasCastleChart() || RavenTravel::KeepChart(HeroPosition.X,HeroPosition.Y,HeroPosition.Z);
 const TravelMap::Layout PaperMap(Layout,HeroPosition.X,HeroPosition.Y,Chart!=INDEX_NONE,bCastleChart);
 const double MapTime=FPlatformTime::Seconds();
 const bool bPinned=Hero->MapGesture.pinned(MapTime);
 const double PinTimeLeft=TravelMap::PinSeconds-(MapTime-Hero->MapGesture.started);
 const int32 RemainingSeconds=FMath::CeilToInt(float(FMath::Clamp(PinTimeLeft,1.,4.)));
 const FString PinStatus=bPinned?FString(TEXT("PINNED   /   Tap map to close")):
  FString::Printf(TEXT("Keep holding   /   %d s to pin"),RemainingSeconds);
 const TCHAR* PinHint=*PinStatus;
  const auto Bearing=[](double X,double Y)
  {
   const TCHAR* Names[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
   return Names[(FMath::RoundToInt(std::atan2(Y,X)*4./PI)+8)%8];
  };
  const auto Range=[&](double X,double Y,double Cm)
  {
   const TCHAR* Dir=Bearing(X-HeroPosition.X,Y-HeroPosition.Y);
   return Cm<100000.?FString::Printf(TEXT("%d m  %s"),int32(FMath::RoundToInt(Cm/100.)),Dir):
                     FString::Printf(TEXT("%.1f km  %s"),Cm/100000.,Dir);
  };
 // One live list per HUD pass. A quest with several pickups has one
 // destination on the realm chart, but every remaining pickup on foot.
 TArray<FCryptQuestMarker> MapGoals;
 if(Chart==INDEX_NONE && !Hero->bInventoryOpen && !Hero->IsBowAiming())Hero->GetQuestMapMarkers(MapGoals);
 MapGoals.RemoveAll([](const FCryptQuestMarker& M)
 {
  return M.QuestIndex<0 || M.QuestIndex>=CryptQuests::Count || M.Stage>2 || M.Location.ContainsNaN();
 });
 const FCryptQuestMarker* Routes[CryptQuests::Count]={};
 const FCryptQuestMarker* Tracked=nullptr;
 const FCryptQuestMarker* Offer=nullptr;
 const auto GoalDistance=[&](const FCryptQuestMarker& M){return FVector::DistSquared2D(M.Location,HeroPosition);};
 for(const auto& M:MapGoals)
 {
  if(M.Stage==0)
  {
   if(GoalDistance(M)<FMath::Square(9000.) && (!Offer || GoalDistance(M)<GoalDistance(*Offer)))Offer=&M;
   continue;
  }
  auto& Best=Routes[M.QuestIndex];
  if(!Best || GoalDistance(M)<GoalDistance(*Best))Best=&M;
  if(!Tracked || GoalDistance(M)<GoalDistance(*Tracked))Tracked=&M;
 }
 const auto GoalColor=[&](const FCryptQuestMarker& M)
 {
  return M.Stage==2?FLinearColor(.32f,1.f,.49f):M.Stage==1?FLinearColor(1.f,.61f,.07f):Gold;
 };
 const auto GoalLabel=[&](const FCryptQuestMarker& M)
 {
  const auto& Quest=CryptQuests::Data[M.QuestIndex];
  if(M.Stage==1)return FString(Quest.Title);
  return M.Stage==2?FString::Printf(TEXT("Return to %s"),*Hero->JobReturnName(M.QuestIndex)):FString::Printf(TEXT("Talk to %s"),Quest.Giver);
 };
 const auto GoalRoute=[&](const FCryptQuestMarker& M)
 {
  return Range(M.Location.X,M.Location.Y,FMath::Sqrt(GoalDistance(M)));
 };
 const auto MapBadge=[&](FVector2D V,float Radius,const FString& Symbol,FLinearColor Color)
 {
  Canvas->K2_DrawPolygon(nullptr,V,FVector2D(Radius,Radius),12,Color);
  Canvas->K2_DrawPolygon(nullptr,V,FVector2D(.81*Radius,.81*Radius),12,Ink);
  float TW=0,TH=0;GetTextSize(Symbol,TW,TH,nullptr,1.f);
  const float Fit=FMath::Min(1.21f*Radius/FMath::Max(TW,1.f),1.55f*Radius/FMath::Max(TH,1.f));
  DrawText(Symbol,Color,V.X-.5f*TW*Fit,V.Y-.5f*TH*Fit,nullptr,Fit,false);
 };
 const auto GoalBadge=[&](FVector2D V,float Radius,const FCryptQuestMarker& M)
 {
  const FString Symbol=M.Stage==0?FString(TEXT("!")):M.Stage==2?FString(TEXT("?")):FString::FromInt(M.QuestIndex+1);
  MapBadge(V,Radius,Symbol,GoalColor(M));
 };
 const auto HallReady=[&](Frontier::Point Site)
 {
  for(const auto* Goal:Routes)
   if(Goal && Goal->Stage==2 && Frontier::Span({Goal->Location.X,Goal->Location.Y},Site)<600.)return true;
  return false;
 };
 const FLinearColor ReturnGreen(.32f,1.f,.49f);
 const FLinearColor GuildBlue(.48f,.83f,1.f),StableTan(1.f,.77f,.41f);
 // Bevel and engraved divisions are shared by the circular surface maps.
 // The usable disc extends to Outer - 7*S. The outer edge stays in the old hit box.
 const auto CompassRim=[&](FVector2D Mid,float Outer,FLinearColor Face)
 {
  const auto Disc=[&](FVector2D P,float Radius,FLinearColor Tint)
  {
   Canvas->K2_DrawPolygon(nullptr,P,FVector2D(Radius,Radius),64,Tint);
  };
  const FLinearColor Patina(.095f,.045f,.012f);
  Disc(Mid+FVector2D(S,2*S),Outer+S,FLinearColor(0,0,0,.64f));
  Disc(Mid,Outer,Patina);
  Disc(Mid,Outer-S,Gold);
  Disc(Mid,Outer-2*S,FLinearColor(.59f,.29f,.058f));
  Disc(Mid,Outer-4.5f*S,Gold);
  Disc(Mid,Outer-5.5f*S,Patina);
  Disc(Mid,Outer-7*S,Face);
  for(int32 I=0;I<32;++I)
  {
   const double Angle=2.*PI*I/32.;
   const FVector2D Radial(std::cos(Angle),std::sin(Angle));
   Stroke(Mid+Radial*(Outer-2*S),Mid+Radial*(Outer-4.5*S),I%4?Patina:Gold,I%4?.85f:2.f);
  }
 };
 const auto RavenCompass=[&](bool bAtPoker,bool bAtlas=false)
 {
  const float R=PaperMap.radius,Inner=R-7*S;
  const FVector2D C=PaperMap.compass;
  FVector P=bAtPoker?FVector(CryptWorld::GildedCrownX,CryptWorld::GildedCrownY,0):Hero->GetActorLocation();
  const bool bFollow=!bAtlas && !bAtPoker;
  if(bFollow)
  {
   const FVector Heading=Hero->GetActorForwardVector();
   CompassView.sample(P.X,P.Y,std::atan2(Heading.Y,Heading.X),GetWorld()->GetTimeSeconds(),Hero->GetUniqueID());
   P.X=CompassView.x;
   P.Y=CompassView.y;
  }
  else CompassView.reset();
  // Fit the page in the clear space between the log, action buttons and quick slots.
  const float K=bAtlas?PaperMap.atlasScale:S;
  if(K<=0.f) return;
  const FVector2D Page=PaperMap.atlasCenter-FVector2D(500,340)*K;
  const auto At=[&](double X,double Y)->FVector2D
  {
   if(bAtlas) return Page+FVector2D(28.+(Y+14600.)*944./27400.,44.+(-4000.-X)*550./38500.)*K;
   return C+FVector2D(Y-P.Y,P.X-X)*(Inner/4200.);
  };
  const auto Inside=[&](FVector2D V,float Pad)
  {
   if(bAtlas) return V.X>=Page.X+Pad && V.X<=Page.X+1000*K-Pad && V.Y>=Page.Y+Pad && V.Y<=Page.Y+615*K-Pad;
   return (V-C).SizeSquared()<FMath::Square(Inner-Pad);
  };
  const auto Disk=[&](FVector2D V,float Radius,FLinearColor Color)
  {
   Canvas->K2_DrawPolygon(nullptr,V,FVector2D(Radius,Radius),Radius<12*K?8:56,Color);
  };
  const auto Segment=[&](FVector2D A,FVector2D B,FLinearColor Color,float Width)
  {
   if(bAtlas)
   {
    if(Inside(A,0) && Inside(B,0)) DrawLine(A.X,A.Y,B.X,B.Y,Color,Width*K);
    return;
   }
   if(FMath::Min(A.X,B.X)>C.X+Inner || FMath::Max(A.X,B.X)<C.X-Inner ||
      FMath::Min(A.Y,B.Y)>C.Y+Inner || FMath::Max(A.Y,B.Y)<C.Y-Inner) return;
   const FVector2D D=B-A,Q=A-C;
   const double AA=D.SizeSquared();
   if(AA<.001) return;
   const double BB=2.*FVector2D::DotProduct(Q,D),CC=Q.SizeSquared()-Inner*Inner;
   const double Disc=BB*BB-4.*AA*CC;
   if(Disc<0.) return;
   const double Root=FMath::Sqrt(Disc);
   const double T0=FMath::Max(0.,(-BB-Root)/(2.*AA)),T1=FMath::Min(1.,(-BB+Root)/(2.*AA));
   if(T0<T1) Stroke(A+D*T0,A+D*T1,Color,Width);
  };
  const FLinearColor Paper(.90f,.71f,.40f),Sepia(.082f,.034f,.012f),Water(.038f,.30f,.46f);
  const FLinearColor Stone(.42f,.39f,.35f),Road(.90f,.74f,.46f),Roof(.45f,.15f,.046f);
  if(bAtlas)
  {
   Frame(Page.X,Page.Y,1000*K,680*K,Paper,Sepia);
   DrawRect(Sepia,Page.X+8*K,Page.Y+8*K,984*K,610*K);
   DrawRect(FLinearColor(.50f,.54f,.22f),Page.X+11*K,Page.Y+11*K,978*K,604*K);
  }
  else
  {
   CompassRim(C,R,FLinearColor(.19f,.27f,.105f));
  }

  // Bound the number of leaf marks independently of the 3D foliage density.
  const int32 Step=bAtlas?FMath::Max(1,(CryptWorld::RavenTrees.Num()+383)/384):1;
  int32 Marks=0;
  for(int32 I=0;I<CryptWorld::RavenTrees.Num() && (bAtlas || Marks<80);I+=Step)
  {
   const auto& T=CryptWorld::RavenTrees[I];
   if(!bAtlas && (FMath::Abs(T.X-P.X)>4200. || FMath::Abs(T.Y-P.Y)>4200.)) continue;
   const FVector2D V=At(T.X,T.Y);
   if(!Inside(V,7*K)) continue;
   if(bAtlas)
   {
    Disk(V,(4+I%3)*K,FLinearColor(.061f,.19f,.042f));
    Disk(V-FVector2D(1,2)*K,3.5f*K,FLinearColor(.19f,.36f,.058f));
   }
   else DrawRect(FLinearColor(.34f,.46f,.13f),V.X-2*K,V.Y-2*K,4*K,4*K);
   ++Marks;
  }
  for(const auto& Lane:CryptWorld::RavenRoads)
  {
   const auto A=At(Lane.A.X,Lane.A.Y),B=At(Lane.B.X,Lane.B.Y);
   if(!bAtlas) Segment(A,B,Sepia,5.f);
   Segment(A,B,Road,bAtlas?5.f:3.f);
  }
  // The harbor is an ellipse. Only scan its visible slice on the compass.
  const auto Haven=At(-37200,-10400);
  const auto Radius=At(-41190,-6830)-Haven;
  if(bAtlas) Canvas->K2_DrawPolygon(nullptr,Haven,Radius,40,Water);
  else if(FMath::Abs(Haven.X-C.X)<Inner+Radius.X && FMath::Abs(Haven.Y-C.Y)<Inner+Radius.Y)
  {
   const float Band=3*S;
   for(double Y=FMath::Max(C.Y-Inner,Haven.Y-Radius.Y);Y<FMath::Min(C.Y+Inner,Haven.Y+Radius.Y);Y+=Band)
   {
    const double Half=Radius.X*FMath::Sqrt(FMath::Max(0.,1.-FMath::Square((Y-Haven.Y)/Radius.Y)));
    Segment({Haven.X-Half,Y},{Haven.X+Half,Y},Water,3.25f);
   }
  }
  for(int32 I=0;I<40;++I)
  {
   const double Span=(RavenPlan::RiverEast-RavenPlan::RiverWest)/40.;
   const double A=RavenPlan::RiverWest+I*Span,B=A+Span;
   const auto U=At(CryptWorld::RavenCanalX(A),A),V=At(CryptWorld::RavenCanalX(B),B);
   Segment(U,V,Water,bAtlas?17.f:15.f);
   Segment(U,V,FLinearColor(.13f,.51f,.64f),bAtlas?9.f:8.f);
  }
  for(double Y:RavenPlan::Bridges)
  {
   const double X=CryptWorld::RavenCanalX(Y);
   const auto A=At(X-760,Y),B=At(X+760,Y);
   Segment(A,B,Sepia,bAtlas?15.f:9.f);
   Segment(A,B,Paper,bAtlas?11.f:6.f);
  }
  for(double X:{-35900.,-37200.,-38500.})
   Segment(At(X,-8700),At(X,-7000),Roof,6.f);

  const auto Wall=[&](const auto& Points,int32 Opening,bool bWaterGate)
  {
   for(int32 I=0;I<UE_ARRAY_COUNT(Points);++I)
   {
    const auto V=At(Points[I].x,Points[I].y);
    if(I>0)
    {
     const auto U=At(Points[I-1].x,Points[I-1].y);
     const auto Run=[&](FVector2D A,FVector2D B)
     {
      Segment(A,B,Sepia,bAtlas?10.f:6.f);Segment(A,B,Stone,bAtlas?7.f:4.f);
     };
     if(I-1!=Opening) Run(U,V);
     else if(bWaterGate)
     {
      Run(U,U+(V-U)*.25);
      Run(V,V+(U-V)*.25);
     }
    }
    if(Inside(V,10*K))
    {
     Disk(V,(bAtlas?9:5)*K,Sepia);
     Disk(V,(bAtlas?7:4)*K,Stone);
    }
   }
  };
  Wall(RavenPlan::WestWall,RavenPlan::Quay,false);Wall(RavenPlan::EastWall,RavenPlan::WaterGate,true);

  // Blend fractional pixel coverage on the moving roof edges.
  const auto RoofBox=[&](FLinearColor Paint,double X0,double Y0,double X1,double Y1)
  {
   const double LX=std::ceil(X0),TY=std::ceil(Y0),RX=std::floor(X1),BY=std::floor(Y1);
   if(!bFollow || RX<=LX || BY<=TY)
   {
    DrawRect(Paint,X0,Y0,X1-X0,Y1-Y0);
    return;
   }
   DrawRect(Paint,LX,TY,RX-LX,BY-TY);
   if(LX>X0) DrawRect(Paint.CopyWithNewOpacity(float(LX-X0)),LX-1,TY,1,BY-TY);
   if(RX<X1) DrawRect(Paint.CopyWithNewOpacity(float(X1-RX)),RX,TY,1,BY-TY);
   if(TY>Y0) DrawRect(Paint.CopyWithNewOpacity(float(TY-Y0)),LX,TY-1,RX-LX,1);
   if(BY<Y1) DrawRect(Paint.CopyWithNewOpacity(float(Y1-BY)),LX,BY,RX-LX,1);
  };
  for(const auto& Plot:CryptWorld::RavenPlots)
  {
   const auto A=At(Plot.Max.X,Plot.Min.Y),B=At(Plot.Min.X,Plot.Max.Y);
   if(bAtlas ? !Inside((A+B)*.5,0) : (A.X>C.X+Inner || B.X<C.X-Inner || A.Y>C.Y+Inner || B.Y<C.Y-Inner)) continue;
   if(Inside(A,K) && Inside(B,K) && Inside({A.X,B.Y},K) && Inside({B.X,A.Y},K))
   {
    RoofBox(Sepia,A.X,A.Y,B.X,B.Y);
    if(B.X-A.X>2*K && B.Y-A.Y>2*K)
    {
     RoofBox(Roof,A.X+K,A.Y+K,B.X-K,B.Y-K);
     if(bAtlas && B.X-A.X>10*K && B.Y-A.Y>6*K)
     {
      DrawRect(FLinearColor(.63f,.26f,.09f),A.X+K,A.Y+K,B.X-A.X-2*K,(B.Y-A.Y)*.5f-K);
      DrawRect(Sepia,B.X-6*K,A.Y-2*K,4*K,5*K);
     }
    }
   }
   else if(!bAtlas)
   {
    // Only the clipped edge buildings need horizontal slices.
    for(double Y=A.Y;Y<B.Y;Y+=2*K) Segment({A.X,Y},{B.X,Y},Roof,2.1f);
   }
   Segment({A.X,(A.Y+B.Y)*.5},{B.X,(A.Y+B.Y)*.5},Paper,1.f);
  }
  // Trace the upper curtain and both walkways from the same points used
  // by the walkable geometry. The ground-level gate and moat stay visible.
  const auto CitadelLine=[&](RavenPlan::Point A,RavenPlan::Point B,bool bBridge)
  {
   const auto U=At(A.x,A.y),V=At(B.x,B.y);
   Segment(U,V,Sepia,bAtlas?8.f:4.f);
   Segment(U,V,bBridge?Gold:FLinearColor(.28f,.51f,.75f),bAtlas?5.f:2.f);
  };
  for(int32 I=1;I<int32(UE_ARRAY_COUNT(RavenCitadel::Inner::Ward));++I)
   CitadelLine(RavenCitadel::Inner::Ward[I-1],RavenCitadel::Inner::Ward[I],false);
  for(const auto& Span:RavenCitadel::Inner::Links) CitadelLine(Span.a,Span.b,true);
  const auto& Hall=RavenCitadel::Inner::Halls[0];
  for(double Sign:{-1.,1.})
  {
   const auto X=CryptWorld::Castle.X;
   CitadelLine({X+Sign*Hall.x,-Hall.y},{X+Sign*Hall.x,Hall.y},false);
   CitadelLine({X-Hall.x,Sign*Hall.y},{X+Hall.x,Sign*Hall.y},false);
  }
  const auto Pub=At(CryptWorld::GildedCrownX,CryptWorld::GildedCrownY);
  if(bAtlas)
  {
   UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
   const auto Label=[&](const TCHAR* Name,FVector2D Pos,float MaxWidth,float Height,FLinearColor Color)
   {
    float TW=0,TH=0;
    GetTextSize(Name,TW,TH,Font,1.f);
    const float Size=K*FMath::Min(MaxWidth/FMath::Max(1.f,TW),Height/FMath::Max(1.f,TH));
    DrawText(Name,Color,Pos.X-TW*Size*.5f,Pos.Y-TH*Size*.5f,Font,Size,false);
   };
   const FLinearColor Shop(.17f,.023f,.17f),Service(.012f,.083f,.16f),Key(.14f,.060f,.009f);
   const FLinearColor Rose(.93f,.47f,.95f),Sky(.46f,.86f,1.f);
   const auto Plate=[&](FVector2D Pos,float Width,const TCHAR* Name,FLinearColor Fill,FLinearColor Edge)
   {
    const auto TL=Pos-FVector2D(Width*.5,18)*K;
    DrawRect(Sepia,TL.X-2*K,TL.Y-2*K,(Width+4)*K,41*K);
    DrawRect(Edge,TL.X,TL.Y,Width*K,36*K);
    DrawRect(Fill,TL.X+2*K,TL.Y+2*K,(Width-4)*K,32*K);
    Label(Name,Pos,Width-14,25,FLinearColor::White);
   };
   const auto Pin=[&](FVector2D Point,const TCHAR* Name,float Width,int DX,int DY,FLinearColor Color)
   {
    const FVector2D Pos=Point+FVector2D(DX,DY)*K;
    const auto Edge=Color==Shop?Rose:Color==Service?Sky:Gold;
    Segment(Point,Pos,Sepia,5);Segment(Point,Pos,Edge,2);
    Disk(Point,8*K,Sepia);Disk(Point,5*K,Edge);
    Plate(Pos,Width,Name,Color,Edge);
   };
   const auto Planned=[&](RavenPlan::Point V){ return At(V.x,V.y); };
   Frame(Page.X+24*K,Page.Y+24*K,304*K,56*K,Paper,Sepia);
   Label(TEXT("Ravenshollow"),Page+FVector2D(176,52)*K,256,30,Sepia);
   Plate(Page+FVector2D(580,30)*K,422,PinHint,Sepia,Gold);

   const FVector2D North=Page+FVector2D(934,68)*K;
   Disk(North,42*K,Sepia);Disk(North,39*K,Paper);
   Segment(North-FVector2D(24,0)*K,North+FVector2D(24,0)*K,Sepia,2);
   Segment(North-FVector2D(0,12)*K,North+FVector2D(0,27)*K,Sepia,3);
   for(int32 Sign:{-1,1}) Segment(North-FVector2D(0,13)*K,North+FVector2D(8*Sign,8)*K,Sepia,4);
   Label(TEXT("N"),North-FVector2D(0,25)*K,24,23,Sepia);

   const auto Square=At(CryptWorld::RavenMarketX,0);
   Disk(Square,20*K,Paper);Disk(Square,13*K,Water);
   const auto Falls=Planned(RavenPlan::Falls);
   Disk(Falls,17*K,Water);
   for(int32 I=-1;I<=1;++I) Segment(Falls+FVector2D(7*I,-28)*K,Falls+FVector2D(5*I,4)*K,Sky,4);
   for(int32 I=0;I<8;++I)
   {
    const auto V=Planned(RavenPlan::Stall(I));
    DrawRect(I%2?Roof:Service,V.X-6*K,V.Y-4*K,12*K,8*K);
    DrawRect(Paper,V.X-K,V.Y-4*K,2*K,8*K);
   }
   Icon(EIcon::Castle,At(CryptWorld::Castle.X,CryptWorld::Castle.Y),32*K,Gold);
   Pin(At(CryptWorld::Castle.X,CryptWorld::Castle.Y),TEXT("Castle / Bridge lift"),242,0,53,Key);
   Pin(Planned(RavenPlan::Shops[0]),TEXT("Armory"),116,-86,-8,Shop);
   Pin(Planned(RavenPlan::Shops[1]),TEXT("Blacksmith"),150,-106,0,Shop);
   Pin(Planned(RavenPlan::Shops[2]),TEXT("Sorcerer"),134,-98,0,Shop);
   Pin(Planned(RavenPlan::Store),TEXT("General Store"),178,-115,2,Shop);
   Pin(At(CryptWorld::InnX,CryptWorld::InnY),TEXT("Stag Inn"),120,-14,-41,Key);
   const auto GuildSpot=GuildHall::Marker(GuildHall::Raven),StableSpot=TownStables::Marker(TownStables::Raven);
   Pin(At(GuildSpot.x,GuildSpot.y),HallReady(GuildSpot)?TEXT("Guild return"):TEXT("Guild Hall"),146,30,38,Service);
   Pin(At(StableSpot.x,StableSpot.y),TEXT("Stables"),106,92,26,Service);
   Pin(Planned(RavenPlan::Temple),TEXT("Temple"),108,4,-38,Key);
   Pin(Square,TEXT("Market"),105,-95,-27,Key);
   Pin(Pub,TEXT("Gilded Crown"),168,118,29,Key);
   Pin(At(-37200,-7900),TEXT("Harbor"),108,-95,0,Service);
   Pin(Planned(RavenPlan::Gate),TEXT("Main Gate"),146,102,11,Key);
   Pin(Planned(RavenPlan::Mill),TEXT("Mill"),72,64,0,Key);
   const TCHAR* Legend[]={TEXT("Shops"),TEXT("Services"),TEXT("Key sites"),TEXT("Homes"),TEXT("Road"),TEXT("Wall"),TEXT("Water"),TEXT("Bridge")};
   const FLinearColor Chips[]={Shop,Service,Key,Roof,Road,Stone,Water,Paper};
   for(int32 I=0;I<UE_ARRAY_COUNT(Legend);++I)
   {
    const auto Pos=Page+FVector2D(30+122*I,648)*K;
    DrawRect(Sepia,Pos.X-11*K,Pos.Y-10*K,22*K,20*K);
    DrawRect(Chips[I],Pos.X-9*K,Pos.Y-8*K,18*K,16*K);
    if(I==7) DrawRect(Sepia,Pos.X-9*K,Pos.Y-2*K,18*K,4*K);
    Label(Legend[I],Pos+FVector2D(61,0)*K,80,21,Sepia);
   }
  }
  else
  {
   const auto Fountain=At(CryptWorld::RavenMarketX,0.);
   if(Inside(Fountain,9*S))
   {
    Disk(Fountain,9*S,Paper);
    Disk(Fountain,7*S,Water);
   }
   if(Inside(Pub,12*S))
   {
    Icon(EIcon::Town,Pub,7*S,Gold);
    const float Sign=Pub.X>C.X?1.f:-1.f;
    const auto LabelAt=Pub+FVector2D(21*Sign*S,0);
    const auto Tag=Inside(LabelAt,15*S)?LabelAt:Pub-FVector2D(21*Sign*S,0);
    if(Inside(Tag,15*S))
    {
     DrawRect(Sepia,Tag.X-13*S,Tag.Y-6*S,26*S,12*S);
     DrawText(TEXT("Pub"),Gold,Tag.X-12*S,Tag.Y-6*S,nullptr,.72f*S,false);
    }
   }
  }
  if(!bAtlas)
  {
   const auto GuildSpot=GuildHall::Marker(GuildHall::Raven),StableSpot=TownStables::Marker(TownStables::Raven);
   const auto G=At(GuildSpot.x,GuildSpot.y),B=At(StableSpot.x,StableSpot.y);
   const bool bReady=HallReady(GuildSpot);
   if(Inside(G,10*K))MapBadge(G,9*K,bReady?TEXT("G?"):TEXT("G"),bReady?ReturnGreen:GuildBlue);
   if(Inside(B,10*K))MapBadge(B,9*K,TEXT("S"),StableTan);
  }
  for(const auto& M:MapGoals)
  {
   if(!TravelMap::InRaven(M.Location.X,M.Location.Y))continue;
   if(M.Stage==2 && Frontier::Span({M.Location.X,M.Location.Y},GuildHall::Marker(GuildHall::Raven))<600.)continue;
   const auto V=At(M.Location.X,M.Location.Y);
   const float GoalBadgeRadius=(bAtlas?14.f:8.f)*K;
   if(Inside(V,GoalBadgeRadius))GoalBadge(V,GoalBadgeRadius,M);
  }
  if(const auto* Ally=Hero->Partner())
  {
   const FVector Other=Ally->GetActorLocation();
   auto V=At(Other.X,Other.Y);
   if(!bAtlas && !Inside(V,10*K))V=C+(V-C).GetSafeNormal()*(Inner-11*K);
   if(Inside(V,6*K))
   {
    Disk(V,6*K,Sepia);Disk(V,4.5f*K,FLinearColor(.02f,1.f,.91f));
   }
  }
  const FVector Position=Hero->GetActorLocation(),Forward=Hero->GetActorForwardVector();
  const auto Player=bFollow?C:At(Position.X,Position.Y);
  if(Inside(Player,7*K))
  {
   const FVector2D Dir=bFollow?FVector2D(std::sin(CompassView.yaw),-std::cos(CompassView.yaw)):FVector2D(Forward.Y,-Forward.X).GetSafeNormal();
   const FVector2D Side(-Dir.Y,Dir.X);
   const float D=(bAtlas?2.f:1.f)*K;
   Disk(Player,7*D,Sepia);
   const auto Tip=Player+Dir*6*D,Back=Player-Dir*4*D;
   for(int32 Sign:{-1,1}) Segment(Tip,Back+Side*(Sign*3*D),FLinearColor::White,bAtlas?3.f:1.5f);
   Segment(Back+Side*3*D,Back-Side*3*D,FLinearColor::White,bAtlas?3.f:1.5f);
  }
  if(bAtlas){DrawMapEdge(Page.X,Page.Y,1000*K,680*K);return;}
  // Leave the four compass labels clear. The diamonds sit halfway between them.
  const float Offset=(R-2.75f*S)*.70710678f;
  for(int32 I=-1;I<=1;I+=2)
   for(int32 J=-1;J<=1;J+=2)
    DrawMapDiamond(C.X+I*Offset,C.Y+J*Offset,5.f*S);
  const TCHAR* Compass[]={TEXT("N"),TEXT("E"),TEXT("S"),TEXT("W")};
  const FVector2D Axes[]={FVector2D(0,-1),FVector2D(1,0),FVector2D(0,1),FVector2D(-1,0)};
  for(int32 I=0;I<4;++I)
  {
   const auto V=C+Axes[I]*(R-2*S);
   Disk(V,8*S,Bronze);Disk(V,6.5f*S,Sepia);
   float TW=0,TH=0;GetTextSize(Compass[I],TW,TH,nullptr,.8f*S);
   DrawText(Compass[I],Gold,V.X-TW*.5f,V.Y-TH*.5f,nullptr,.8f*S,false);
  }
 };
 if(Hero->bPokerOpen && Hero->bDiceGame)
 {
  const auto& Game=Hero->DiceGame;
  UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
  const FLinearColor Brass(.78f,.50f,.19f), Bright(.98f,.81f,.43f), Bark(.12f,.047f,.024f);
  const FLinearColor Sepia(.19f,.083f,.035f), Paper(.76f,.58f,.34f), Wine(.31f,.052f,.038f);
  auto Text=[&](const FString& T,float X,float Y,float K,FLinearColor C)
  {
   float TW=0,TH=0;GetTextSize(T,TW,TH,Font,K*S);
   DrawText(T,C,X*W-TW*.5f,Y*H-TH*.5f,Font,K*S,false);
  };
  auto Box=[&](float x,float y,float w,float h,FLinearColor c){DrawRect(c,x*W,y*H,w*W,h*H);};
  auto Line=[&](float x,float y,float u,float v,FLinearColor c,float n=1.f){Stroke({x*W,y*H},{u*W,v*H},c,n);};
  auto Bevel=[&](float x,float y,float w,float h,FLinearColor fill)
  {
   Box(x+.003f,y+.005f,w,h,FLinearColor(0,0,0,.68f));
   Box(x,y,w,h,Bark);Box(x+.002f,y+.003f,w-.004f,h-.006f,Brass);
   Box(x+.004f,y+.006f,w-.008f,h-.012f,fill);
   Line(x+.004f,y+.006f,x+w-.004f,y+.006f,Bright);
   Line(x+.004f,y+.006f,x+.004f,y+h-.006f,Bright);
   Line(x+.004f,y+h-.006f,x+w-.004f,y+h-.006f,Bark,1.5f);
   DrawGoldBorder(x*W,y*H,w*W,h*H);
  };
  auto Crown=[&](float x,float y,float w,float h,FLinearColor c)
  {
   Line(x-w,y+h,x-w,y-h,c,1.6f);Line(x-w,y-h,x-w*.5f,y,c,1.6f);
   Line(x-w*.5f,y,x,y-h*1.2f,c,1.6f);Line(x,y-h*1.2f,x+w*.5f,y,c,1.6f);
   Line(x+w*.5f,y,x+w,y-h,c,1.6f);Line(x+w,y-h,x+w,y+h,c,1.6f);
   Box(x-w,y+h*.35f,w*2,h*.65f,c);
   Line(x-w,y+h*1.3f,x+w,y+h*1.3f,c);
  };
  auto Die=[&](float x,float y,float w,float h,int face,bool held)
  {
   Box(x+.005f,y+.007f,w,h,FLinearColor(0,0,0,.65f));
   Box(x,y,w,h,held?FLinearColor(.36f,.67f,.30f):Brass);
   const float a=w*.09f,b=h*.09f;
   Box(x+a,y+b,w-2*a,h-2*b,FLinearColor(.57f,.40f,.22f));
   for(int band=0;band<12;++band)
   {
    const float t=band/11.f;
    Box(x+a*1.4f,y+b*1.4f+(h-b*3)*band/12.f,w-a*3,(h-b*3)/12.f+.0003f,
     FLinearColor(.98f-.22f*t,.88f-.22f*t,.65f-.16f*t));
   }
   Line(x+a*1.4f,y+b*1.4f,x+w-a*1.6f,y+b*1.4f,FLinearColor(1,.98f,.80f));
   Line(x+a*1.4f,y+b*1.4f,x+a*1.4f,y+h-b*1.6f,FLinearColor(1,.95f,.72f));
   const float Radius=FMath::Min(w*W,h*H)*.072f;
   for(int X=-1;X<=1;++X)for(int Y=-1;Y<=1;++Y)if(CrownDice::pip(face,X,Y))
   {
    const float Px=(x+w*(.5f+X*.23f))*W,Py=(y+h*(.5f+Y*.23f))*H;
    for(int Row=-FMath::CeilToInt(Radius);Row<=FMath::CeilToInt(Radius);++Row)
    {
     const float Half=FMath::Sqrt(FMath::Max(0.f,Radius*Radius-Row*Row));
     if(Half>0)DrawRect(Row<0?FLinearColor(.14f,.075f,.035f):FLinearColor(.038f,.022f,.013f),Px-Half,Py+Row,Half*2.f,1.2f);
    }
   }
  };
  // Keep the whole score sheet visible throughout the turn.
  Box(0,0,1,1,FLinearColor(.008f,.006f,.004f,.58f));
  Bevel(.09f,.035f,.82f,.93f,FLinearColor(.235f,.094f,.043f));
  for(int i=0;i<65;++i)
  {
   const float y=.045f+i*.014f;
   Line(.096f,y,.904f,y+.001f*FMath::Sin(i*2.4f),FLinearColor(.35f,.15f,.065f,.35f),.65f);
  }
  Crown(.145f,.081f,.017f,.013f,Bright);Crown(.855f,.081f,.017f,.013f,Bright);
  Text(TEXT("THE GILDED CROWN  /  CROWN DICE"),.5f,.078f,1.15f,Bright);
  const TCHAR* Names[]={TEXT("You"),TEXT("Maela"),TEXT("Garrick"),TEXT("Neris")};
  const bool CanScore=!Game.finished&&Game.rolls>0;
  const bool CanHold=CanScore&&Game.rolls<3;
  const FString Turn=Game.finished?TEXT("Game complete"):FString::Printf(TEXT("Round %d / %d   |   Roll %d / 3"),Game.rounds+1,CrownDice::Categories,Game.rolls);
  Text(Turn,.5f,.126f,.90f,Bright);
  Bevel(.108f,.154f,.784f,.459f,Paper);
  const float Cols[]={.405f,.51f,.615f,.72f,.825f};
  const float Edges[]={.355f,.455f,.565f,.665f,.77f};
  Box(.116f,.165f,.768f,.061f,Sepia);
  Text(TEXT("Category"),.235f,.196f,.93f,Bright);
  Text(TEXT("You"),Cols[0],.196f,.88f,Bright);
  Text(TEXT("Possible"),Cols[1],.196f,.82f,Bright);
  for(int i=1;i<CrownDice::Seats;++i)Text(Names[i],Cols[i+1],.196f,.85f,Bright);
  for(int i=0;i<CrownDice::Categories;++i)
  {
   const auto R=CrownDice::category(i);
   const bool Used=!Game.available(i);
   const bool Selectable=CanScore&&!Used;
   const int Points=CrownDice::Game::points(Game.dice,i);
   const float Center=R.y+R.h*.5f;
   const FLinearColor Row=i%2?FLinearColor(.83f,.67f,.43f):FLinearColor(.90f,.75f,.50f);
   Box(R.x,R.y,R.w,R.h,Row);
   Box(Edges[1],R.y,Edges[2]-Edges[1],R.h,Selectable?FLinearColor(.30f,.48f,.26f):FLinearColor(.58f,.49f,.36f));
   if(Selectable)Text(TEXT(">"),.134f,Center,.80f,Sepia);
   Text(ANSI_TO_TCHAR(CrownDice::Labels[i]),.235f,Center,.97f,Sepia);
   Text(Used?FString::FromInt(Game.scores[0][i]):FString(TEXT("-")),Cols[0],Center,.99f,Sepia);
   Text(Selectable?FString::Printf(TEXT("+%d"),Points):FString(TEXT("-")),Cols[1],Center,1.02f,Selectable?FLinearColor::White:Sepia);
   for(int j=1;j<CrownDice::Seats;++j)
   {
    const int Value=Game.scores[j][i];
    Text(Value>=0?FString::FromInt(Value):FString(TEXT("-")),Cols[j+1],Center,.93f,Sepia);
   }
   Line(R.x,R.y+R.h,R.x+R.w,R.y+R.h,FLinearColor(.40f,.25f,.10f,.45f),.75f);
  }
  const float TotalY=.562f;
  Box(.116f,TotalY,.768f,.041f,Sepia);
  Text(TEXT("TOTAL"),.235f,TotalY+.0205f,.85f,Bright);
  Text(FString::FromInt(Game.total(0)),Cols[0],TotalY+.0205f,.96f,Bright);
  Text(TEXT("-"),Cols[1],TotalY+.0205f,.85f,Bright);
  for(int i=1;i<CrownDice::Seats;++i)Text(FString::FromInt(Game.total(i)),Cols[i+1],TotalY+.0205f,.94f,Bright);
  for(float X:Edges)Line(X,.226f,X,.562f,FLinearColor(.40f,.25f,.10f,.45f),.75f);
  // The dice and their hold status are always below the scores, not above them.
  Bevel(.116f,.622f,.768f,.212f,FLinearColor(.065f,.19f,.105f));
  for(int i=0;i<5;++i)
  {
   const auto R=CrownDice::die(i,W/H);
   Die(R.x,R.y,R.w,R.h,Game.dice[i],Game.held[i]);
   if(Game.dice[i]==0)Text(TEXT("-"),R.x+R.w*.5f,R.y+R.h*.5f,1.f,Sepia);
   if(CanScore)Text(Game.held[i]?TEXT("HELD"):(CanHold?TEXT("HOLD"):TEXT("-")),R.x+R.w*.5f,.808f,.82f,Game.held[i]?FLinearColor(.75f,1.f,.57f):Bright);
  }
  auto Button=[&](CrownDice::Rect R,const FString& T,FLinearColor Fill)
  {
   Bevel(R.x,R.y,R.w,R.h,Fill);
   Text(T,R.x+R.w*.5f,R.y+R.h*.5f,1.05f,Bright);
  };
  FString RollLabel;
  if(Game.finished)RollLabel=TEXT("Play again");
  else if(Game.rolls==0)RollLabel=TEXT("Roll all five dice");
  else if(Game.rolls<3)RollLabel=FString::Printf(TEXT("Reroll unheld dice (%d left)"),3-Game.rolls);
  else RollLabel=TEXT("No rerolls left - choose a score");
  Button(CrownDice::rollButton(),RollLabel,Game.rolls>=3&&!Game.finished?FLinearColor(.24f,.19f,.12f):FLinearColor(.085f,.24f,.13f));
  Button(CrownDice::leaveButton(),TEXT("Leave table"),Wine);
  if(Game.finished)
  {
   int Top=Game.total(0);for(int i=1;i<CrownDice::Seats;++i)Top=FMath::Max(Top,Game.total(i));
   int Winners=0,Winner=0;for(int i=0;i<CrownDice::Seats;++i)if(Game.total(i)==Top){++Winners;Winner=i;}
   Text(Winners>1?FString(TEXT("Tie at the top")):FString::Printf(TEXT("%s wins!"),Names[Winner]),.5f,.945f,.83f,Bright);
  }
  else Text(Game.rolls==0?TEXT("Roll to see your possible scores"):(CanHold?TEXT("Tap dice to hold or release; tap a row to score and finish your turn"):TEXT("Tap an unused score row to finish your turn")),.5f,.945f,.76f,Bright);
  return;
 }
 if(Hero->bPokerOpen)
 {
  const auto& Table=Hero->Poker;
  const auto& Round=Table.round;
  const FLinearColor Surface(.025f,.015f,.009f,.98f);
  const FLinearColor SeatColor(.19f,.096f,.042f,.93f);
  const FLinearColor Muted(.73f,.62f,.48f,1);
  const FLinearColor White(.99f,.94f,.79f,1);
  const FLinearColor Slate(.077f,.049f,.036f,1);
  UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
  const auto CenterText=[&](const FString& Text,FLinearColor Color,float X,float Y,float Scale)
  {
   float Width=0,Height=0;
   GetTextSize(Text,Width,Height,Font,Scale);
   DrawText(Text,Color,X-Width*.5f,Y-Height*.5f,Font,Scale,false);
  };
  const auto Rounded=[&](float X,float Y,float Width,float Height,float Radius,FLinearColor Color)
  {
   Radius=FMath::Clamp(Radius,0.f,FMath::Min(Width,Height)*.5f);
   DrawRect(Color,X,Y+Radius,Width,Height-2*Radius);
   constexpr int32 Steps=12;
   for(int32 I=0;I<Steps;++I)
   {
    const float Row=Radius*I/Steps;
    const float Band=Radius/Steps;
    const float Delta=Radius-Row-Band*.5f;
    const float Inset=Radius-FMath::Sqrt(FMath::Max(0.f,Radius*Radius-Delta*Delta));
    DrawRect(Color,X+Inset,Y+Row,Width-2*Inset,Band);
    DrawRect(Color,X+Inset,Y+Height-Row-Band,Width-2*Inset,Band);
   }
  };
  const auto Suit=[&](int32 Type,float X,float Y,float Size,FLinearColor Color)
  {
   // Scanline silhouettes keep the four suits legible even on fonts without card glyphs.
   for(int32 Row=0;Row<25;++Row)
   {
    const float V=Row/12.f-1.f;
    float Half=0;
    if(Type==1) Half=1.f-FMath::Abs(V);
    else if(Type==2 || Type==3)
    {
     const float T=Type==2?V:-V;
     if(T<-.18f)
     {
      const float Arc=.53f*FMath::Sqrt(FMath::Max(0.f,1.f-FMath::Square((T+.43f)/.57f)));
      for(float Sign : {-1.f,1.f})
       DrawLine(X+(Sign*.41f-Arc)*Size,Y+V*Size,X+(Sign*.41f+Arc)*Size,Y+V*Size,Color,FMath::Max(1.f,Size*.11f));
      continue;
     }
     Half=.91f*(1.f-T)/1.18f;
     if(Type==3 && V>.48f) Half=FMath::Max(Half,.22f+(V-.48f)*.36f);
    }
    else
    {
     const float Crown=.48f*FMath::Sqrt(FMath::Max(0.f,1.f-FMath::Square((V+.49f)/.5f)));
     const float Sides=.48f*FMath::Sqrt(FMath::Max(0.f,1.f-FMath::Square((V-.12f)/.53f)));
     Half=FMath::Max(Crown,Sides>0?.43f+Sides:0.f);
     if(V>.15f) Half=FMath::Max(Half,.19f+(V-.15f)*.22f);
    }
    if(Half>0) DrawLine(X-Half*Size,Y+V*Size,X+Half*Size,Y+V*Size,Color,FMath::Max(1.f,Size*.11f));
   }
  };

  const APlayerController* Controller=GetOwningPlayerController();
  const auto TableCard=[&](int32 Value,double X,double Y,double Width,double Height,double Elevation,bool Player=false,double Upright=0.)
  {
   if(!Controller) return;
   const FVector Center=Hero->PokerTableSurface+FVector(X,Y,Elevation);
   const FVector Across(Width*.5,0,0);
   const FVector Up(0,Height*.5*FMath::Sqrt(1.-Upright*Upright),Height*.5*Upright);
   FVector2D TopLeft,TopRight,BottomLeft,BottomRight;
   if(!Controller->ProjectWorldLocationToScreen(Center+Across+Up,TopLeft) ||
      !Controller->ProjectWorldLocationToScreen(Center-Across+Up,TopRight) ||
      !Controller->ProjectWorldLocationToScreen(Center+Across-Up,BottomLeft) ||
      !Controller->ProjectWorldLocationToScreen(Center-Across-Up,BottomRight)) return;
   const auto Line=[&](FVector2D A,FVector2D B,FLinearColor Color,float Thickness)
   {
    DrawLine(A.X,A.Y,B.X,B.Y,Color,Thickness);
   };
   const bool FaceUp=Value>=0 && Value<52;
   const FLinearColor Paper=FaceUp?FLinearColor(.98f,.94f,.84f):FLinearColor(.28f,.05f,.075f);
   const int32 Rows=FMath::Max(1,FMath::CeilToInt(FMath::Max(
    (TopLeft-BottomLeft).Size(),(TopRight-BottomRight).Size())));
   for(int32 Row=0;Row<=Rows;++Row)
   {
    const double T=double(Row)/Rows;
    Line(FMath::Lerp(TopLeft,BottomLeft,T),FMath::Lerp(TopRight,BottomRight,T),Paper,1.5f);
   }
   const FLinearColor Edge=Player?Gold:FLinearColor(.66f,.51f,.28f);
   Line(TopLeft,TopRight,Edge,1.4f);
   Line(TopRight,BottomRight,Edge,1.4f);
   Line(BottomRight,BottomLeft,Edge,1.4f);
   Line(BottomLeft,TopLeft,Edge,1.4f);
   const FVector2D Middle=(TopLeft+TopRight+BottomLeft+BottomRight)*.25;
   const float CardSize=FMath::Min((TopLeft-TopRight).Size(),(TopLeft-BottomLeft).Size());
   if(!FaceUp)
   {
    Suit(1,Middle.X,Middle.Y,CardSize*.19f,Edge);
    return;
   }
   static const TCHAR* Ranks[]={TEXT("2"),TEXT("3"),TEXT("4"),TEXT("5"),TEXT("6"),TEXT("7"),TEXT("8"),TEXT("9"),TEXT("10"),TEXT("J"),TEXT("Q"),TEXT("K"),TEXT("A")};
   const int32 Type=Value/13;
   const FLinearColor InkColor=Type==1||Type==2?FLinearColor(.72f,.04f,.11f):Slate;
   CenterText(Ranks[Value%13],InkColor,Middle.X-CardSize*.18f,Middle.Y,CardSize*.038f);
   Suit(Type,Middle.X+CardSize*.24f,Middle.Y,CardSize*.14f,InkColor);
  };

  const auto Plaque=[&](float X,float Y,float Width,float Height,FLinearColor Fill,FLinearColor Border)
  {
   Rounded(X+2*S,Y+3*S,Width,Height,7*S,FLinearColor(0,0,0,.65f));
   Rounded(X,Y,Width,Height,7*S,Border);
   Rounded(X+1.5f*S,Y+1.5f*S,Width-3*S,Height-3*S,6*S,FLinearColor(.13f,.075f,.033f));
   Rounded(X+3*S,Y+3*S,Width-6*S,Height-6*S,4*S,Fill);
   DrawRect(Gold,X+8*S,Y+S,Width-16*S,S);
   DrawRect(FLinearColor(.36f,.22f,.08f),X+8*S,Y+Height-2*S,Width-16*S,S);
   DrawGoldBorder(X,Y,Width,Height,Border==Gold);
  };
  const auto Project=[&](FVector Offset,FVector2D& Point)
  {
   return Controller && Controller->ProjectWorldLocationToScreen(Hero->PokerTableSurface+Offset,Point);
  };

  for(int32 I=0;I<4;++I) TableCard(INDEX_NONE,-56,4,13,19,.9+I*1.2);
  for(int32 I=0;I<5;++I)
   TableCard(I<Table.VisibleCards()?Table.board[I]:INDEX_NONE,(2-I)*15.,4,13,19,1.1);
  const double HandY=Hero->bPokerFurnished?-64.:-125.;
  TableCard(Table.hole[0][0],7,HandY,12,17,22,true,.87);
  TableCard(Table.hole[0][1],-7,HandY,12,17,22,true,.87);

  int32 Pot=0;
  for(const auto& Seat:Round.seats) Pot+=Seat.total;
  const FString Status=Table.complete?FString::Printf(TEXT("Payout  %dG"),Table.payout[0]):
   Round.actor==0?FString(TEXT("Your turn")):FString(TEXT("Texas Hold'em"));
  Plaque(W*.023f,H*.027f,W*.23f,H*.125f,Surface,Bronze);
  CenterText(TEXT("Ocean Serenity"),White,W*.138f,H*.052f,1.05f*S);
  CenterText(FString::Printf(TEXT("Gold: %dG"),Hero->TreasureCount),Gold,W*.138f,H*.080f,.9f*S);
  CenterText(FString::Printf(TEXT("Stack: %dG"),Round.seats[0].stack),Gold,W*.138f,H*.106f,.76f*S);
  CenterText(FString::Printf(TEXT("HP %.0f  /  MP %.0f"),Hero->GetHealth(),Hero->GetMana()),Muted,W*.138f,H*.132f,.76f*S);
  RavenCompass(true);

  FVector2D PotPoint;
  if(Project(FVector(0,22,10),PotPoint))
  {
   Plaque(PotPoint.X-W*.045f,PotPoint.Y-H*.021f,W*.09f,H*.042f,Surface,Bronze);
   CenterText(FString::Printf(TEXT("Pot %dG"),Pot),Gold,PotPoint.X,PotPoint.Y,.9f*S);
  }
  CenterText(Status,Gold,W*.5f,H*(Table.complete?.715f:.81f),.96f*S);

  for(int32 I=1;I<6;++I)
  {
   const auto& Seat=Round.seats[I];
   const bool Active=!Table.complete && I==Round.actor;
   const FVector Chair=CryptWorld::GildedCrownChairOffset(I,Hero->bPokerFurnished);
   const FVector Cards=Chair*.81+FVector(0,0,24);
   const bool Reveal=Table.complete && !Seat.folded && Table.VisibleCards()==5;
   if(!Seat.folded)
   {
    TableCard(Reveal?Table.hole[I][0]:INDEX_NONE,Cards.X+4.6,Cards.Y,8,12,Cards.Z,false,.60);
    TableCard(Reveal?Table.hole[I][1]:INDEX_NONE,Cards.X-4.6,Cards.Y,8,12,Cards.Z,false,.60);
   }
   FVector2D Point;
   if(!Project(Chair*.80+FVector(0,0,1),Point)) continue;
   const float CenterX=FMath::Clamp(float(Point.X),W*.065f,W*.935f);
   const float CenterY=FMath::Clamp(float(Point.Y),H*.27f,H*.70f);
   Plaque(CenterX-W*.055f,CenterY-H*.045f,W*.11f,H*.09f,Surface,Active?Gold:Bronze);
   CenterText(CryptWorld::GildedCrownPlayers[I-1],White,CenterX,CenterY-H*.027f,1.05f*S);
   CenterText(FString::Printf(TEXT("%dG"),Seat.stack),White,CenterX,CenterY,.90f*S);
   FString Action=TEXT("Waiting");
   if(Seat.folded) Action=TEXT("Folded");
   else if(Active) Action=TEXT("Thinking...");
   else if(Table.lastAction[I]==2) Action=TEXT("Check");
   else if(Table.lastAction[I]==3) Action=FString::Printf(TEXT("Call %dG"),Table.lastAmount[I]);
   else if(Table.lastAction[I]==4) Action=FString::Printf(TEXT("Raise %dG"),Table.lastAmount[I]);
   CenterText(Action,Gold,CenterX,CenterY+H*.026f,.82f*S);
  }

  const int32 Due=FMath::Min(Round.seats[0].stack,FMath::Max(0,Round.current-Round.seats[0].street));
  const bool Turn=!Table.complete && Round.actor==0;
  const bool Enabled[]={Turn,Turn && Due==0,Turn && Due>0,
   Hero->CanPokerRaise()};
  const FString Buttons[]={TEXT("FOLD"),TEXT("CHECK"),FString::Printf(TEXT("CALL %d"),Due),TEXT("RAISE")};
  const FLinearColor BetColors[]={FLinearColor(.42f,.035f,.025f),FLinearColor(.045f,.14f,.39f),
   FLinearColor(.035f,.25f,.105f),FLinearColor(.48f,.26f,.055f)};
  if(!bPokerReferenceChecked)
  {
   bPokerReferenceChecked=true;
   PokerReference=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Environment/MindControl/T_PokerReference.T_PokerReference"));
  }
  for(int32 I=0;I<4;++I)
  {
   const FVector2D Origin=Layout.PokerButtonOrigin(I),Size=Layout.PokerButtonSize(I);
   const float X=Origin.X,Y=Origin.Y,BW=Size.X,BH=Size.Y;
   if(PokerReference)
   {
    // Source pixels traced from the approved screenshot; no synthetic border.
    const bool OriginalDisabledCheck=I==1 && !Enabled[I];
    const float V=OriginalDisabledCheck?.5f:0.f;
    const FLinearColor Tint=Enabled[I] || OriginalDisabledCheck?FLinearColor::White:FLinearColor(.48f,.48f,.48f,1.f);
    DrawTexture(PokerReference,X,Y,BW,BH,I*.25f,V,400.f/2048.f,.5f,Tint,BLEND_Translucent);
    if(I==2)
    {
     // The original CALL lettering stays in the image. Only the wager is live.
     const FString Amount=FString::FromInt(Due);
     float TW=0,TH=0;
     GetTextSize(Amount,TW,TH,Font,1.f);
     const float TS=FMath::Min(BH*.32f/FMath::Max(1.f,TH),BW*.23f/FMath::Max(1.f,TW));
     CenterText(Amount,FLinearColor(.02f,.04f,.015f),X+BW*.73f+S,Y+BH*.48f+S,TS);
     CenterText(Amount,Enabled[I]?FLinearColor(.96f,.90f,.72f):Muted,X+BW*.73f,Y+BH*.48f,TS);
    }
   }
   else
   {
    // Fail-safe controls if an editor session has not imported the texture yet.
    Plaque(X,Y,BW,BH,Enabled[I]?BetColors[I]:Surface,Enabled[I]?Gold:Bronze);
    CenterText(Buttons[I],Enabled[I]?White:Muted,X+BW*.5f,Y+BH*.5f,1.05f*S);
   }
  }
  if(Hero->CanPokerRaise())
  {
   const FString Amounts[]={TEXT("-"),FString::Printf(TEXT("%d G"),Hero->GetPokerRaiseTarget()),TEXT("+")};
   CenterText(TEXT("RAISE TO (GOLD)"),Gold,W*.86f,H*.735f,.65f*S);
   for(int32 I=0;I<3;++I)
   {
    const FVector2D O=Layout.PokerRaiseOrigin(I),Z=Layout.PokerRaiseSize(I);
    Plaque(O.X,O.Y,Z.X,Z.Y,Surface,Gold);
    if(I==0 || I==2)
    {
     const float X=O.X+Z.X*.5f,Y=O.Y+Z.Y*.5f,D=Z.Y*.19f;
     const float Sign=I==0?1.f:-1.f;
     DrawLine(X-D,Y-Sign*D*.5f,X,Y+Sign*D*.5f,Gold,2.5f*S);
     DrawLine(X,Y+Sign*D*.5f,X+D,Y-Sign*D*.5f,Gold,2.5f*S);
    }
    else CenterText(Amounts[I],White,O.X+Z.X*.5f,O.Y+Z.Y*.5f,.9f*S);
   }
   if(Hero->bPokerRaiseEntry)
   {
    DrawRect(FLinearColor(0,0,0,.72f),0,0,W,H);
    Plaque(W*.345f,H*.135f,W*.315f,H*.59f,Surface,Gold);
    CenterText(FString::Printf(TEXT("Raise to: %s G"),Hero->PokerRaiseDigits.IsEmpty()?TEXT("0"):*Hero->PokerRaiseDigits),White,W*.5f,H*.18f,1.05f*S);
    CenterText(FString::Printf(TEXT("Allowed: %d - %d G"),Hero->PokerMinRaiseTarget(),Hero->PokerMaxRaiseTarget()),Muted,W*.5f,H*.24f,.82f*S);
    for(int32 I=0;I<12;++I)
    {
     const FVector2D O=Layout.PokerKeyOrigin(I),Z=Layout.PokerKeySize();
     const FString Key=I==9?TEXT("DEL"):I==10?TEXT("0"):I==11?TEXT("OK"):FString::FromInt(I+1);
     Plaque(O.X,O.Y,Z.X,Z.Y,SeatColor,Gold);
     CenterText(Key,White,O.X+Z.X*.5f,O.Y+Z.Y*.5f,.9f*S);
    }
   }
  }
  if(Table.complete)
  {
   for(int32 I=4;I<6;++I)
   {
    const FVector2D O=Layout.PokerButtonOrigin(I),Z=Layout.PokerButtonSize(I);
    const bool bEnabled=I==5 || Round.seats[0].stack>0;
    Plaque(O.X,O.Y,Z.X,Z.Y,Surface,bEnabled?Gold:Bronze);
    CenterText(I==4?TEXT("NEXT HAND"):TEXT("LEAVE"),bEnabled?White:Muted,O.X+Z.X*.5f,O.Y+Z.Y*.5f,.9f*S);
   }
  }
  return;
 }

 const auto& Trail=Hero->GetStrikeTrail();
 const float Strength=Hero->GetStrikeStrength();
 const bool bArmed=Hero->EquippedWeapon!=ECryptWeapon::Unarmed;
 const FLinearColor Glow=bArmed?FLinearColor(.78f,.91f,1.f):FLinearColor(1.f,.70f,.38f);
 if(const APlayerController* Controller=GetOwningPlayerController())
 {
  for(int32 Index=1;Index<Trail.Num();++Index)
  {
   FVector2D A,B;
   if(!Controller->ProjectWorldLocationToScreen(Trail[Index-1],A) || !Controller->ProjectWorldLocationToScreen(Trail[Index],B)) continue;
   const float Opacity=Strength*float(Index)/Trail.Num();
   Stroke(A,B,Glow.CopyWithNewOpacity(.12f*Opacity),bArmed?3.f:2.f);
   Stroke(A,B,Glow.CopyWithNewOpacity(.38f*Opacity),bArmed?1.4f:1.f);
  }
 }
 if(!bSatchelTextureChecked)
 {
  bSatchelTextureChecked=true;
  SatchelTexture=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Environment/MindControl/T_Satchel.T_Satchel"));
 }
 const auto Sprite=[&](int32 Cell,FVector2D Center,FVector2D Size,float Opacity=1.f)
 {
  if(!SatchelTexture || Opacity<=0.f) return;
  const double U=(Cell%4)*.25;
  const double V=(Cell/4)/3.0;
  DrawTexture(SatchelTexture,Center.X-Size.X*.5,Center.Y-Size.Y*.5,Size.X,Size.Y,
   U,V,.25,1.0/3.0,FLinearColor(1,1,1,Opacity),BLEND_Translucent);
 };
 const auto Button=[&](const FVector2D& Center,EIcon Shape,const TCHAR* Label,bool bSelected=false)
 {
  const float R=Layout.Radius;
  const bool bArt=Art(Shape,Center-FVector2D(0,R*.10f),R*1.72f,bSelected);
  if(!bArt)
  {
   Frame(Center.X-R,Center.Y-R,2*R,2*R,bSelected?FLinearColor(.24f,.16f,.085f,.96f):Ink,bSelected?Gold:Bronze);
   if(Shape==EIcon::Bag && SatchelTexture)
    Sprite(bSelected?1:0,Center-FVector2D(0,R*.18f),FVector2D(R*1.08f,R*1.08f));
   else Icon(Shape,Center-FVector2D(0,R*.17f),R*.33f,Gold);
  }
  float Width=0,Height=0;
  GetTextSize(Label,Width,Height,nullptr,.82f*S);
  const float TextScale=.82f*S*FMath::Min(1.f,(2.f*R-4.f)/FMath::Max(1.f,Width));
  GetTextSize(Label,Width,Height,nullptr,TextScale);
  DrawText(Label,Gold,Center.X-Width*.5,Center.Y+R*.78f-Height*.5,nullptr,TextScale,false);
 };
 if(Hero->bWatchingStage)
 {
  Button(Layout.Interact,EIcon::Talk,bPadHints?TEXT("X  STAND"):TEXT("STAND UP"));
  return;
 }
 const bool bSwimming=Hero && Hero->IsSwimmingInPool();
 const bool bBow=Hero->EquippedWeapon==ECryptWeapon::Bow;
 const SwordSlot::Slot Assigned{Hero->AssignedSkill(),Hero->AssignedTier()};
 const bool bAssignedSkill=Assigned.available(Hero->GetTraining());
 const auto AbilityName=[](const SwordSlot::Slot& Slot)->FString
 {
  return UTF8_TO_TCHAR(CryptSkills::Tracks[Slot.skill].Tiers[Slot.tier].Name);
 };
 const auto ActionLabel=[&](const FString& Text,FVector2D P,float MaxWidth,float MaxHeight,FLinearColor Tint)
 {
  float TW=0,TH=0;
  GetTextSize(Text,TW,TH,nullptr,1.f);
  const float K=FMath::Min(1.14f*S,FMath::Min(MaxWidth/FMath::Max(1.f,TW),MaxHeight/FMath::Max(1.f,TH)));
  DrawText(Text,Tint,P.X-TW*K*.5f,P.Y-TH*K*.5f,nullptr,K,false);
 };
 if(Hero->IsClimbingStern())
 {
  Button(Layout.Interact,EIcon::Talk,bPadHints?TEXT("X  LET GO"):TEXT("LET GO"));
  return;
 }
 if(!Hero->bInventoryOpen && !Hero->IsRiding())
 {
  const float R=Layout.Radius;
  Button(Layout.Attack,WeaponIcon(Hero->EquippedWeapon),Hero->AimingWithLT()?TEXT("RT  FIRE"):
   Hero->IsBowAiming()?TEXT("RELEASE"):bPadHints?TEXT("RT  ATTACK"):TEXT("ATTACK"),Strength>.1f || Hero->IsBowAiming());
  if(!Hero->IsBowAiming())
  {
   // The portrait has no touch target. Steering, loading and firing stay live.
   if(Hero->IsSailing() || (Hero->GetSneakShip() && !Hero->IsVeiled()))
   {
    const auto* SeaMode=GetWorld()->GetAuthGameMode<ACryptGameMode>();
    const int32 Tile=SeaMode?SeaMode->CrimsonEncounter.frame():INDEX_NONE;
    if(Tile>=0)
    {
     if(!bTriedCaptainPortrait)
     {
      bTriedCaptainPortrait=true;
      CaptainPortrait=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Environment/MindControl/T_Captain01.T_Captain01"));
     }
     if(CaptainPortrait)
     {
      constexpr int32 Columns=CaptainWarning::Tiles;
      constexpr float Span=1.f/Columns, Inset=1.f/2048.f;
      const float D=FMath::Min(H*.265f,W*.19f),X=W*.5f-D*.5f,Y=H*.087f;
      Frame(X-3*S,Y-3*S,D+6*S,D+6*S,Ink,Gold);
      DrawTexture(CaptainPortrait.Get(),X,Y,D,D,(Tile%Columns)*Span+Inset,(Tile/Columns)*Span+Inset,
                  Span-2.f*Inset,Span-2.f*Inset,FLinearColor::White,BLEND_Opaque);
     }
    }
   }
   if(Hero->IsCrewHelm())
   {
    const auto HelmAt=(Layout.CastSpell+Layout.Jump)*.5;
    Frame(HelmAt.X-2.06f*R,HelmAt.Y-.85f*R,4.12f*R,1.70f*R,Ink,Bronze);
    ActionLabel(TEXT("AT THE HELM"),HelmAt-FVector2D(0,.34f*R),3.7f*R,.54f*R,Gold);
    ActionLabel(TEXT("Partner fires cannons"),HelmAt+FVector2D(0,.34f*R),3.86f*R,.42f*R,FLinearColor::White);
   }
   else if(Hero->IsSailing())
   {
    // Reuse the upper action row. The bag, quick slots, weapon, skill,
    // both sticks and pier interaction remain reachable while steering.
    const bool bManual=Hero->IsCoopGuest() && Hero->Guns.manual;
    if(Hero->IsCoopGuest())
    {
     const GunnerLoad::Switch ModeSwitch(Layout.CastSpell.X,Layout.CastSpell.Y,R);
     const FVector2D Middle(ModeSwitch.x+.5*ModeSwitch.w,ModeSwitch.y+.5*ModeSwitch.h);
     Frame(ModeSwitch.x,ModeSwitch.y,ModeSwitch.w,ModeSwitch.h,Ink,Gold);
     ActionLabel(bManual?TEXT("MANUAL"):TEXT("QUICK FIRE"),Middle-FVector2D(0,.34f*R),2.99f*R,.56f*R,Gold);
     ActionLabel(bPadHints?TEXT("D-pad right"):bManual?TEXT("Tap for quick fire"):TEXT("Tap for manual"),Middle+FVector2D(0,.34f*R),3.04f*R,.46f*R,FLinearColor::White);
    }
    const auto GunButton=[&](FVector2D At,int32 Side)
    {
     const float Delay=Hero->CannonReload(Side);
     const FLinearColor Metal=Delay>0.f?Bronze:Gold;
     Frame(At.X-.91f*R,At.Y-.96f*R,1.82f*R,1.91f*R,Ink,Metal);
     const auto P=[&](double X,double Y){return At+FVector2D(X*Side*R,Y*R);};
     if(bManual)
     {
      using Step=GunnerLoad::Step;
      const Step Stage=Hero->Guns.step(Side);
      ActionLabel(bPadHints?(Side<0?TEXT("LB"):TEXT("RB")):Side<0?TEXT("LEFT"):TEXT("RIGHT"),P(0.,-.66),1.54f*R,.35f*R,Metal);
      if(Delay>0.f)
      {
       ActionLabel(FString::Printf(TEXT("%.1fs"),FMath::Max(.1f,Delay)),P(0.,-.05),1.53f*R,.53f*R,FLinearColor::White);
       ActionLabel(TEXT("Cooling"),P(0.,.54),1.53f*R,.33f*R,Gold);
       return;
      }
      const TCHAR* Prompt=Stage==Step::Load?TEXT("Tap"):Stage==Step::Ram?(bPadHints?TEXT("Tap"):TEXT("Swipe up")):TEXT("Hold");
      const TCHAR* Detail=Stage==Step::Load?TEXT("Powder + shot"):Stage==Step::Ram?TEXT("Ram shot"):TEXT("Light fuse");
      ActionLabel(Prompt,P(0.,-.18),1.57f*R,.46f*R,FLinearColor::White);
      ActionLabel(Detail,P(0.,.30),1.58f*R,.34f*R,Gold);
      const float Fill=Hero->Guns.progress(Side);
      DrawRect(Bronze,At.X-.74*R,At.Y+.62*R,1.48f*R,.12f*R);
      if(Fill>0.f)DrawRect(Gold,At.X-.74*R,At.Y+.62*R,1.48f*R*Fill,.12f*R);
      return;
     }
     if(Delay>0.f)
      ActionLabel(FString::Printf(TEXT("%.1fs"),FMath::Max(.1f,Delay)),P(0.,-.31),1.5f*R,.65f*R,FLinearColor::White);
     else
     {
      // Mirrored cannon, wheel and flared muzzle point at the firing side.
      Stroke(P(-.56,.13),P(.36,.13),Bronze,.105f*R/S);
      Stroke(P(-.41,-.15),P(.52,-.49),Metal,.28f*R/S);
      Stroke(P(.43,-.67),P(.59,-.29),Metal,.11f*R/S);
      for(int32 J=0;J<10;++J)
      {
       const double Angle=J*(2.*PI/10.);
       const double NextAngle=(J+1)*(2.*PI/10.);
       Stroke(P(-.29+.205*FMath::Cos(Angle),.035+.205*FMath::Sin(Angle)),
        P(-.29+.205*FMath::Cos(NextAngle),.035+.205*FMath::Sin(NextAngle)),Metal,.062f*R/S);
      }
     }
     ActionLabel(bPadHints?(Side<0?TEXT("LB  LEFT"):TEXT("RB  RIGHT")):Side<0?TEXT("FIRE LEFT"):TEXT("FIRE RIGHT"),P(0.,.60),1.61f*R,.4f*R,Metal);
    };
    GunButton(Layout.CastSpell,-1);
    GunButton(Layout.Jump,1);
   }
   else
   {
    Button(Layout.Jump,bSwimming?EIcon::Swim:EIcon::Jump,bPadHints?(bSwimming?TEXT("A  BURST"):TEXT("A  JUMP")):bSwimming?TEXT("SWIM FAST"):TEXT("JUMP"));
    const FVector2D SpellButton=Layout.CastSpell;
    DrawQuickSpell(*Hero,Hero->SelectedSpell,SpellButton.X,SpellButton.Y-.19f*R,1.59f*R);
    ActionLabel(bPadHints?TEXT("RB  CAST"):TEXT("CAST SPELL"),SpellButton+FVector2D(0,.80f*R),1.96f*R,.37f*R,Gold);
   }

   // The assignment stays on its own sword tile, independent of equipment.
   const FVector2D A=Layout.Skill;
   const float Cooldown=bAssignedSkill?Hero->SkillAttackCooldown():0.f;
   const FLinearColor Accent=bAssignedSkill && Cooldown<=0.f?Gold:Bronze;
   Frame(A.X-.79f*R,A.Y-.96f*R,1.58f*R,1.54f*R,Ink,Accent);
   if(Cooldown>0.f)
    ActionLabel(FString::Printf(TEXT("%.1fs"),FMath::Max(.1f,Cooldown)),A-FVector2D(0,.43f*R),1.42f*R,.56f*R,FLinearColor::White);
   else Icon(EIcon::Sword,A-FVector2D(0,.43f*R),.46f*R,Accent);
   const FString AssignedName=bAssignedSkill?AbilityName(Assigned):FString(TEXT("Assign"));
   ActionLabel(AssignedName,A+FVector2D(0,.28f*R),1.49f*R,.38f*R,FLinearColor::White);
   ActionLabel(bPadHints && !Hero->IsSailing()?TEXT("LB  SKILL"):TEXT("SKILL"),A+FVector2D(0,.80f*R),1.96f*R,.37f*R,Gold);
  }
  else if(bBow)
   ActionLabel(bPadHints?TEXT("RS  AIM"):TEXT("DRAG TO AIM"),Layout.Jump,2.1f*R,.47f*R,Gold);
 }
 if(!Hero->bInventoryOpen)
 {
  // Slim resource tracks stay clear of the journal and have distinct silhouettes.
  const float BarX=46*S,BarWidth=FMath::Min(304.f*S,W*.205f);
  const auto Resource=[&](int32 Kind,float Current,float Maximum,float Y,FLinearColor Color)
  {
   const float Fill=BarWidth*FMath::Clamp(Current/Maximum,0.f,1.f);
   DrawRect(FLinearColor(0,0,0,.61f),BarX-2*S,Y-6*S,BarWidth+4*S,13*S);
   DrawRect(Bronze,BarX-S,Y-5*S,BarWidth+2*S,10*S);
   DrawRect(Ink,BarX,Y-4*S,BarWidth,8*S);
   if(Fill>0.f)
   {
    DrawRect(Color,BarX,Y-3*S,Fill,6*S);
    DrawRect(FLinearColor(1,1,1,.36f),BarX,Y-3*S,Fill,1.4f*S);
   }
   const auto P=[&](double X,double V){return FVector2D((28.+X)*S,Y+V*S);};
   const auto Mark=[&](FLinearColor Tone,float Thickness)
   {
    if(Kind==0)
    {
     for(int32 Side:{-1,1})
     {
      Canvas->K2_DrawPolygon(nullptr,P(Side*3.4,-2.5),FVector2D(Thickness,Thickness)*.5*S,12,Tone);
      Stroke(P(Side*3.6,-1),P(0,5.),Tone,Thickness*.85f);
     }
    }
    else if(Kind==1)
    {
     Stroke(P(3,-8),P(-4.5,1),Tone,Thickness);
     Stroke(P(-5,1),P(5,-1),Tone,Thickness);
     Stroke(P(4.5,-1),P(-3,8),Tone,Thickness);
    }
    else for(int32 I=0;I<4;++I)
    {
     const double A=PI*I/4.,L=I%2?5.:8.;
     const double X=L*std::cos(A),V=L*std::sin(A);
     Stroke(P(-X,-V),P(X,V),Tone,Thickness);
    }
   };
   const float Weight=Kind==0?8.f:Kind==1?3.f:2.f;
   Mark(FLinearColor(.02f,.01f,.005f,.92f),Weight+2.f);
   Mark(Gold,Weight);
   const FVector2D Count(BarX+BarWidth+36*S,Y);
   ActionLabel(FString::Printf(TEXT("%d/%d"),FMath::CeilToInt(Current),int32(Maximum)),
               Count,58*S,14*S,FLinearColor::White);
  };
  Resource(0,Hero->GetHealth(),100.f,20*S,FLinearColor(.83f,.027f,.036f));
  Resource(1,Hero->GetStamina(),100.f,42*S,FLinearColor(.066f,.72f,.13f));
  Resource(2,Hero->GetMana(),75.f,64*S,FLinearColor(.035f,.29f,.97f));
  const float StatsX=W*.40f;
  DrawText(FString::Printf(TEXT("DEX %d   ARM %d   WPN %d"),int32(Hero->GetDexterity()),
    int32(Hero->GetArmorRating()),int32(Hero->WeaponDamage())),
    Gold,StatsX,67*S,nullptr,.92f*S,false);
  TArray<FString> Encounter;
  Hero->GetCombatTarget().ParseIntoArrayLines(Encounter);
  for(int32 I=0;I<Encounter.Num();++I)
   DrawText(Encounter[I],FLinearColor::White,StatsX,(86+17*I)*S,nullptr,.92f*S,false);
 }
 Button(Layout.Bag,EIcon::Bag,bPadHints?TEXT("MENU  BAG"):TEXT("BAG"),Hero->bInventoryOpen);
 if(!Hero->bInventoryOpen && !Hero->IsBowAiming() && !Hero->IsRiding())
 {
  // Existing inventory art and actual owned items; never invent potion stocks.
  const int32 ArtSlots[]={0,2,9,8,10,11,5,INDEX_NONE,INDEX_NONE};
  const int32 Counts[]={1,1,Hero->TreasureCount,Hero->GetPackedObjectiveCount(1),
   Hero->GetPackedObjectiveCount(2),Hero->GetPackedObjectiveCount(4),
   Hero->OwnsWeapon(ECryptWeapon::Sword)?1:0,Hero->OwnsWeapon(ECryptWeapon::Bow)?1:0,Hero->BombCount};
  const float D=Layout.QuickSlotSize();
  for(int32 I=0;I<9;++I)
  {
   const auto C=Layout.QuickSlot(I);
   const int32 Spell=Hero->QuickSpells.at(I);
   if(Spellcraft::known(Spell))
   {
    DrawQuickSpell(*Hero,Spell,C.X,C.Y,D);
    continue;
   }
   Frame(C.X-D*.49f,C.Y-D*.49f,D*.98f,D*.98f,FLinearColor(.025f,.016f,.009f,.94f),I==0?Gold:Bronze);
   const float Opacity=Counts[I]>0?1.f:.32f;
   if(ArtSlots[I]!=INDEX_NONE && SatchelTexture) Sprite(ArtSlots[I],C,FVector2D(D*.92f),Opacity);
   else Icon(I==0?EIcon::Bag:I==7?EIcon::Bow:I==8?EIcon::Bomb:EIcon::Sword,C,D*.32f,Gold.CopyWithNewOpacity(Opacity));
   if(I>=2 && I<=5 || I==8)
   {
    const FString N=FString::FromInt(Counts[I]);float TW=0,TH=0;
    GetTextSize(N,TW,TH,nullptr,.76f*S);
    DrawText(N,FLinearColor::White,C.X+D*.44f-TW,C.Y+D*.43f-TH,nullptr,.76f*S,false);
   }
  }
 }
 if(Hero->IsBowAiming())
 {
  const FVector2D Center(W*.5f,H*.5f);
  const FLinearColor Reticle(.96f,.95f,.87f);
  for(const FVector2D Offset : {FVector2D(1,0),FVector2D(-1,0),FVector2D(0,1),FVector2D(0,-1)})
   Stroke(Center+Offset*5*S,Center+Offset*15*S,Reticle,1.6f);
  DrawRect(Reticle,Center.X-S,Center.Y-S,2*S,2*S);
  return;
 }

 constexpr double ValleyLimit=Frontier::Core;
 const bool bRaven=PaperMap.town,bFrontier=PaperMap.frontier;
 // A pinned page resumes after a visit to the bag or bow sight.
 const auto OpenMap=Hero->bInventoryOpen || Hero->IsBowAiming()?
  TravelMap::Page::Closed:Hero->MapGesture.page;
 const bool bShowWorld=OpenMap==TravelMap::Page::Realm;
 const bool bShowAtlas=OpenMap==TravelMap::Page::Town;
 const bool bShowDepths=OpenMap==TravelMap::Page::Dungeon;
 const FVector2D Size=bShowDepths?PaperMap.depthSize:Layout.MapSize;
 const FVector2D Origin=bShowDepths?PaperMap.center-Size*.5:Layout.MapOrigin;
 if(Chart==INDEX_NONE && !Hero->bInventoryOpen && SatchelOpen<=0.f && !Hero->IsBowAiming())
 {
  if(!bFrontier && !bShowWorld && !bShowAtlas)
  {
   const float TabW=PaperMap.tabW,TabH=PaperMap.tabH;
   const FVector2D Tab=PaperMap.tab,Hint=PaperMap.hint;
   Frame(Tab.X-TabW*.5f,Tab.Y-TabH*.5f,TabW,TabH,Ink,Bronze);
   ActionLabel(TEXT("Hold for world"),Tab,TabW*.90f,TabH*.65f,Gold);
   if(bRaven && !bCastleChart)
   {
    DrawRect(Ink,Hint.X-TabW*.5f,Hint.Y-TabH*.32f,TabW,TabH*.64f);
    ActionLabel(TEXT("Hold for town"),Hint,TabW*.88f,TabH*.50f,FLinearColor::White);
   }
  }
 }
 const bool bExpandedMap=bShowWorld || bShowAtlas || bShowDepths;
 const auto PinProgress=[&](FVector2D Start,double Width)
 {
  const float BarHeight=FMath::Max(2.f,3.f*S);
  const double Fraction=bPinned?1.:FMath::Clamp((MapTime-Hero->MapGesture.started)/TravelMap::PinSeconds,0.,1.);
  DrawRect(Ink,Start.X,Start.Y,Width,BarHeight);
  DrawRect(bPinned?FLinearColor(.20f,.92f,.55f):Gold,Start.X,Start.Y,Width*Fraction,BarHeight);
 };
 if(Chart!=INDEX_NONE)
 {
  Frame(Origin.X,Origin.Y,Size.X,Size.Y,FLinearColor(.029f,.027f,.024f,.98f),Bronze);
  DrawText(CryptDungeons::Chambers[Chart].Name,Gold,Origin.X+9*S,Origin.Y+5*S,nullptr,.82f*S,false);
  if(bShowDepths)
  {
   ActionLabel(PinHint,Origin+FVector2D(Size.X*.75,13*S),Size.X*.46,16*S,Gold);
   PinProgress(Origin+FVector2D(Size.X*.53,21*S),Size.X*.44);
  }
  const FVector2D Cell((Size.X-16*S)/CryptDungeons::ChartColumns,
                        (Size.Y-30*S)/CryptDungeons::ChartRows);
  const FVector2D Grid=Origin+FVector2D(8*S,23*S);
  constexpr int32 Tiles=CryptDungeons::ChartColumns*CryptDungeons::ChartRows;
  if(const auto* Ally=Hero->Partner(); Ally && CryptDungeons::ChartDungeon(Ally->GetActorLocation())==Chart)
  {
   const auto U=CryptDungeons::ChartUV(Chart,Ally->GetActorLocation());
   const auto V=Grid+FVector2D(U.X*CryptDungeons::ChartColumns*Cell.X,U.Y*CryptDungeons::ChartRows*Cell.Y);
   DrawRect(FLinearColor(.02f,1.f,.91f),V.X-3*S,V.Y-3*S,6*S,6*S);
  }
  for(int32 Key : Hero->GetChartTiles())
  {
   if(Key<Chart*Tiles || Key>=(Chart+1)*Tiles) continue;
   const int32 Tile=Key%Tiles;
   DrawRect(FLinearColor(.49f,.42f,.31f),Grid.X+(Tile%CryptDungeons::ChartColumns)*Cell.X,
    Grid.Y+(Tile/CryptDungeons::ChartColumns)*Cell.Y,Cell.X,Cell.Y);
  }
  const int32 Tile=CryptDungeons::ChartTile(Chart,Hero->GetActorLocation());
  if(Tile!=INDEX_NONE)
  {
   const FVector2D UV=CryptDungeons::ChartUV(Chart,Hero->GetActorLocation());
   const FVector2D Point=Grid+FVector2D(UV.X*CryptDungeons::ChartColumns*Cell.X,
     UV.Y*CryptDungeons::ChartRows*Cell.Y);
   const FVector Forward=Hero->GetActorForwardVector();
   const FVector2D Direction=FVector2D(Forward.X,-Forward.Y).GetSafeNormal();
   const FVector2D Across(-Direction.Y,Direction.X);
   Stroke(Point+Direction*5*S,Point-Direction*3*S+Across*3*S,FLinearColor::White);
   Stroke(Point+Direction*5*S,Point-Direction*3*S-Across*3*S,FLinearColor::White);
  }
 }
 else if(bCastleChart && !bShowWorld)
 {
  const double Magnification=PaperMap.atlasScale;
  const auto ChartBox=bShowAtlas?FVector2D(1000.,680.)*Magnification:Size;
  const auto TL=bShowAtlas?PaperMap.atlasCenter-ChartBox*.5:Origin;
  const double CW=ChartBox.X,CH=ChartBox.Y;
  const auto Local=[&](double U,double V){return TL+FVector2D(U*CW,V*CH);};
  const FLinearColor Azure(.26f,.76f,1.f);
  const FLinearColor Navy(.012f,.037f,.066f,.97f);
  Frame(TL.X,TL.Y,CW,CH,Navy,Bronze);
  const auto Note=[&](const FString& Text,FVector2D Mid,double Width,double Height,FLinearColor Tint)
  {
   UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
   float TW=0,TH=0;
   GetTextSize(Text,TW,TH,Font,1.f);
   const float Fit=FMath::Min(float(Width)/FMath::Max(1.f,TW),float(Height)/FMath::Max(1.f,TH));
   DrawText(Text,Tint,Mid.X-TW*Fit*.5,Mid.Y-TH*Fit*.5,Font,Fit,false);
  };
  const auto Roundel=[&](FVector2D P,double Radius,FLinearColor Tint)
  {
   Canvas->K2_DrawPolygon(nullptr,P,FVector2D(Radius,Radius),20,Tint);
  };
  FVector2D Arrow;
  if(Hero->IsInEscapeCave() || Hero->IsInPrison())
  {
   Note(Hero->IsInPrison()?TEXT("PRISON   /   BENEATH THE KEEP"):TEXT("CRYSTAL CAVERNS"),Local(.5,.092),CW*.92,.095*CH,Gold);
   const auto CaveAt=[&](double X,double Y)
   {
    return Local(.07+.86*FMath::Clamp((Y+68000.)/68000.,0.,1.),.62-.36*X/10500.);
   };
   auto Last=CaveAt(0.,0.);
   const bool bReveal=Hero->IsStoneOpen() || Hero->IsInEscapeCave();
   if(bReveal)
   {
    for(const auto& Node:RavenCave::Route)
    {
     const auto Next=CaveAt(Node.x,-Node.distance);
     DrawLine(Last.X,Last.Y,Next.X,Next.Y,Azure,CH*.025);
     Last=Next;
    }
    Roundel(Last,.034*CH,Gold);
    Note(TEXT("Exit"),Local(.096,.47),.155*CW,.092*CH,Gold);
   }
   else
   {
    Note(Hero->IsCellLocked()?TEXT("Bars locked"):TEXT("Ravenshollow"),Local(.385,.37),.66*CW,.13*CH,Gold);
    Note(Hero->IsCellLocked()?TEXT("Push the loose stone"):TEXT("Prison stairs"),Local(.39,.56),.68*CW,.107*CH,FLinearColor::White);
   }
   Note(TEXT("Cell"),Local(.891,.45),.15*CW,.085*CH,Gold);
   Arrow=CaveAt(HeroPosition.X-CryptWorld::Castle.X,HeroPosition.Y);
  }
  else
  {
   using Guide=RavenTravel::BridgeGuide;
   const RavenPlan::Point Here{HeroPosition.X,HeroPosition.Y};
   const Guide Route(Here,HeroPosition.Z-Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
   const bool bBridge=Route.step>=Guide::Door;
   const FLinearColor Mint(.31f,1.f,.74f);
   const TCHAR* Heading=Route.high?TEXT("Palace wings  /  Bridges"):TEXT("Town battlements  /  Bridges");
   Note(bBridge?Heading:Route.step==Guide::HighFlight?TEXT("Palace bridge stairs"):TEXT("Castle lift to bridges"),
        Local(.5,.087),CW*.92,CH*.109,Gold);
   // Shared north-up projection. Scale both wards back to the inner
   // plan, leaving separate rows for guidance and the pin control.
   const auto CrownAt=[&](RavenPlan::Point P)
   {
    const double ScaleFactor=Route.high?RavenCitadel::Scale:1.;
    return Local(.5+(P.y/ScaleFactor-200.)/26800.,
                 .325-(P.x-RavenPlan::Castle.x)/(ScaleFactor*36500.));
   };
   const auto Beam=[&](RavenPlan::Point A,RavenPlan::Point B,FLinearColor Tint,double Width)
   {
    const auto U=CrownAt(A),V=CrownAt(B);
    DrawLine(U.X,U.Y,V.X,V.Y,Tint,CH*Width);
   };
   const auto* Nodes=Route.high?RavenCitadel::Ward:RavenCitadel::Inner::Ward;
   for(int32 I=0;I<int32(UE_ARRAY_COUNT(RavenCitadel::Ward));++I)
   {
    if(I)Beam(Nodes[I-1],Nodes[I],Azure,.014);
    Roundel(CrownAt(Nodes[I]),CH*.017,Azure);
   }
   const auto TowerBox=[&](double X,double Y,double DX,double DY)
   {
    const auto A=CrownAt({X+DX,Y-DY}),B=CrownAt({X-DX,Y+DY});
    Frame(A.X,A.Y,B.X-A.X,B.Y-A.Y,Ink,Bronze);
   };
   if(Route.high)
    for(const auto& Wing:RavenCitadel::Wing)TowerBox(Wing.x,Wing.y,Wing.hx,Wing.hy);
   const auto& Hall=Route.high?RavenCitadel::Halls[0]:RavenCitadel::Inner::Halls[0];
   TowerBox(RavenPlan::Castle.x,0.,Hall.x,Hall.y);
   for(int32 I=0;I<Route.count();++I)
   {
    const auto& Span=Route.link(I);
    const double Side=Span.b.y<0.?-1.:1.;
    const RavenPlan::Point Door{RavenPlan::Castle.x,Side*Route.terrace()},Turn{Span.b.x,Door.y};
    const auto Color=bBridge && I==Route.index?Mint:Gold;
    Beam(Span.a,Span.b,Color,.017);
    if(bBridge)
    {
     Beam(RavenPlan::Castle,Door,Color,.009);
     Beam(Door,Turn,Color,.009);
     Beam(Turn,Span.b,Color,.009);
    }
    Roundel(CrownAt(Span.b),CH*.014,Color);
   }
   Roundel(CrownAt(RavenPlan::Castle),CH*.022,Gold);
   Roundel(CrownAt(Route.target),CH*.029,Mint);
   Roundel(CrownAt(Route.target),CH*.014,Ink);
   Arrow=CrownAt(Here);
   Arrow.Y=FMath::Clamp(double(Arrow.Y),TL.Y+CH*.18,TL.Y+CH*.615);
   const double Distance=FMath::Sqrt(RavenPlan::Dist2(Here,Route.target));
   const TCHAR* Destination=Route.step==Guide::Lift?TEXT("Lift"):
    Route.step==Guide::StairExit?TEXT("Clear stairs"):
    Route.step==Guide::Door?(Route.target.y<0.?TEXT("West door"):TEXT("East door")):
    Route.step==Guide::Span?TEXT("Cross bridge"):TEXT("Bridge entry");
   const FString Detail=Route.step==Guide::Stairs?FString(TEXT("Take stairs to a lift floor")):
    Route.step==Guide::HighFlight?FString(TEXT("Follow the gold arrows up")):
    Route.step==Guide::Lift && Hero->RavenLiftStop()!=INDEX_NONE?FString(TEXT("Interact to choose a bridge")):
    Route.step==Guide::Outer && Distance<70.?FString(TEXT("At bridge entry")):
    FString::Printf(TEXT("%s  /  %s"),Destination,*Range(Route.target.x,Route.target.y,Distance));
   Note(Detail,Local(.5,.712),.94*CW,CH*.108,Mint);
   if(bShowAtlas)
    Note(bBridge?TEXT("Gold bridges   /   Green approach   /   White dot is you"):
                 TEXT("Town battlements  31.2 m    /    Palace wings  218.4 m"),
         Local(.5,.815),.94*CW,CH*.068,FLinearColor::White);
  }
  Roundel(Arrow,.036*CH,Ink);
  Roundel(Arrow,.024*CH,FLinearColor::White);
  Note(bShowAtlas?PinHint:TEXT("Hold 4 s to pin"),Local(.5,.911),.89*CW,.078*CH,Azure);
  DrawMapEdge(TL.X,TL.Y,CW,CH);
  if(bShowAtlas)
  {
   PinProgress(Local(.095,.97),CW*.81);
   return;
  }
 }
 else if(bShowWorld || (bFrontier && !bShowAtlas))
 {
  // Keep metres square at every aspect ratio. On the road the minimap is a
  // scrolling crop, with a closer street plan on reaching a town. Holding
  // it reveals the whole realm, including the offset southern coastline.
  const float Outer=FMath::Min(float(Size.X)*.32f,float(Size.Y)*.5f);
  const float D=bShowWorld?PaperMap.worldWidth:2.f*(Outer-7*S);
  const float ChartH=bShowWorld?PaperMap.worldHeight:D;
  const FVector2D C=bShowWorld?PaperMap.center:Origin+FVector2D(Size.X-Outer,Size.Y*.5f);
  int32 Ward=INDEX_NONE;
  if(!bShowWorld)
   for(int32 I=0;I<Frontier::Count;++I)
    if(Frontier::Span({HeroPosition.X,HeroPosition.Y},Frontier::Towns[I].center)<=Frontier::TownRadius)
    {
     Ward=I;
     break;
    }
  const bool bInTown=Ward!=INDEX_NONE;
  const FVector Forward=Hero->GetActorForwardVector();
  CompassView.sample(HeroPosition.X,HeroPosition.Y,std::atan2(Forward.Y,Forward.X),GetWorld()->GetTimeSeconds(),Hero->GetUniqueID());
  const double AcrossCm=bShowWorld?EldenChart::SpanY:bInTown?Frontier::TownRadius/.46:1100000.;
  const double AlongCm=bShowWorld?EldenChart::SpanX:AcrossCm;
  const Frontier::Point Focus=bInTown?Frontier::Towns[Ward].center:Frontier::Point{
   std::clamp(CompassView.x,Frontier::MinX+AlongCm*.5,Frontier::MaxX-AlongCm*.5),
   std::clamp(CompassView.y,Frontier::MinY+AcrossCm*.5,Frontier::MaxY-AcrossCm*.5)};
  const double PixelScale=D/AcrossCm;
  const auto Local=[&](double X,double Y){return C+FVector2D(Y,-X)*PixelScale;};
  const auto OnAtlas=[&](Frontier::Point P){return Local(P.x-Focus.x,P.y-Focus.y);};
  const auto Inside=[&](FVector2D P,double R)
  {
   if(!bShowWorld) return (P-C).Size()+R<D*.5;
   return std::abs(P.X-C.X)+R<D*.5 && std::abs(P.Y-C.Y)+R<ChartH*.5;
  };
  const auto Dot=[&](FVector2D P,float R,FLinearColor Tint)
  {
   if(Inside(P,R)) Canvas->K2_DrawPolygon(nullptr,P,FVector2D(R,R),12,Tint);
  };
  const auto AtlasText=[&](const FString& Text,FVector2D P,float Width,float Height,FLinearColor Tint)
  {
   UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
   float TW=0,TH=0;
   GetTextSize(Text,TW,TH,Font,1.f);
   const float K=FMath::Min(Width/FMath::Max(TW,1.f),Height/FMath::Max(TH,1.f));
   DrawText(Text,Tint,P.X-TW*K*.5f,P.Y-TH*K*.5f,Font,K,false);
  };
  auto Player=OnAtlas({CompassView.x,CompassView.y});
  const float R=bShowWorld?D*.012f:D*.034f;
  // At the sea barrier the arrow must stay entirely inside the frame.
  if(bShowWorld)
  {
   Player.X=FMath::Clamp(Player.X,C.X-D*.5+1.3*R,C.X+D*.5-1.3*R);
   Player.Y=FMath::Clamp(Player.Y,C.Y-ChartH*.5+1.3*R,C.Y+ChartH*.5-1.3*R);
  }
  else if(!Inside(Player,1.31*R)) Player=C+(Player-C).GetSafeNormal()*(D*.5-1.32*R);
  const FLinearColor Sea(.018f,.091f,.139f),Land(.105f,.208f,.121f),Road(.87f,.64f,.32f);
  const FLinearColor Deep(.018f,.035f,.046f,.97f),Foam(.43f,.89f,.91f);
  if(bShowWorld) Frame(C.X-D*.504,C.Y-ChartH*.5-D*.047,D*1.008,ChartH+D*.094,Deep,Bronze);
  else CompassRim(C,Outer,bInTown?Land:Sea);
  if(bInTown)
  {
   const auto& Streets=Frontier::Borough::Plan(Ward);
   for(const auto& Lane:Streets.roads)
   {
    if(Lane.kind==Frontier::Borough::Path) continue;
    const auto End=Frontier::Borough::Shift(Lane.start,Lane.axis,Lane.length);
    Stroke(Local(Lane.start.x,Lane.start.y),Local(End.x,End.y),Road,Lane.width*PixelScale/S);
   }
   for(const auto& Lot:Streets.lots)
   {
    const auto Pin=Local(Lot.base.x,Lot.base.y);
    if(Lot.kind==Frontier::Borough::Inn)
    {
     Dot(Pin,D*.056f,Ink);
     Icon(EIcon::Town,Pin,D*.041f,Gold);
     continue;
    }
    const bool bCivic=Lot.kind>=Frontier::Borough::Temple;
    DrawRect(bCivic?Gold:FLinearColor(.45f,.15f,.046f),Pin.X-D*.014,Pin.Y-D*.014,D*.028,D*.028);
   }
   Dot(C,1950*PixelScale,Road);
   const auto PlazaTint=Ward==0 || Ward==2?Sea:Ward==3?Gold:FLinearColor(.12f,.35f,.08f);
   Dot(C,460*PixelScale,PlazaTint);
   for(int32 I=0;I<Frontier::Borough::Sellers;++I)
   {
    const auto Stall=Frontier::Borough::Counter(Ward,I).at;
    Dot(Local(Stall.x,Stall.y),D*.010f,Ink);
   }
  }
  else
  {
   const double Side=D;
   const double Top=Frontier::MaxX-Focus.x-AlongCm*.5;
   const double Left=Focus.y-Frontier::MinY-AcrossCm*.5;
   if(bShowWorld)
   {
    if(RealmChart)
     DrawTexture(RealmChart,C.X-Side*.5,C.Y-ChartH*.5,Side,ChartH,
                 Left/EldenChart::SpanY,Top/EldenChart::SpanX,AcrossCm/EldenChart::SpanY,AlongCm/EldenChart::SpanX,
                 FLinearColor::White,BLEND_Opaque);
    else DrawRect(Sea,C.X-Side*.5,C.Y-ChartH*.5,Side,ChartH);
   }
   else if(RealmChart)
   {
    // Sample the scrolling chart directly within the disc. No square corners
    // to mask, no extra render target, and the same projection as the pins.
    constexpr int32 Sides=64;
    const FVector2D MidUV((Left+AcrossCm*.5)/EldenChart::SpanY,(Top+AlongCm*.5)/EldenChart::SpanX);
    const FVector2D HalfUV(AcrossCm*.5/EldenChart::SpanY,AlongCm*.5/EldenChart::SpanX);
    TArray<FCanvasUVTri> Fan;
    Fan.Reserve(Sides);
    FVector2D A(1.,0.);
    for(int32 I=1;I<=Sides;++I)
    {
     const double Angle=2.*PI*I/Sides;
     const FVector2D B(std::cos(Angle),std::sin(Angle));
     auto& Tri=Fan.AddDefaulted_GetRef();
     Tri.V0_Pos=C; Tri.V0_UV=MidUV;
     Tri.V1_Pos=C+A*Side*.5; Tri.V1_UV=MidUV+A*HalfUV;
     Tri.V2_Pos=C+B*Side*.5; Tri.V2_UV=MidUV+B*HalfUV;
     Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=FLinearColor::White;
     A=B;
    }
    Canvas->K2_DrawTriangle(RealmChart,MoveTemp(Fan));
   }

   const auto Harbor=[&](Frontier::Point End,int SideOfLand)
   {
    const FVector2D Pin=OnAtlas(End);
    const float K=bShowWorld?D*.0115f:D*.020f;
    // Keep the symbol on the water side so the town remains visible.
    const FVector2D Anchor=Pin+(SideOfLand?FVector2D(SideOfLand*1.65*K,SideOfLand>0?-1.4*K:0.):FVector2D(0,-1.6*K));
    if(!Inside(Anchor,1.6*K) || (!bShowWorld && !Inside(Pin,S))) return;
    Stroke(Pin,Anchor,Foam,1.f);
    Dot(Anchor,K*1.18f,Deep);
    if(!bShowWorld) {Dot(Anchor,K*.71f,Foam);return;}
    const float Pen=FMath::Max(.86f,K*.18f/S);
    for(double SideSign:{-1.,1.})
     Stroke(Anchor+FVector2D(0,.65*K),Anchor+FVector2D(SideSign*.66*K,.18*K),Foam,Pen);
    Stroke(Anchor+FVector2D(0,.65*K),Anchor-FVector2D(0,.54*K),Foam,Pen);
    Stroke(Anchor+FVector2D(.45*K,-.18*K),Anchor-FVector2D(.45*K,.18*K),Foam,Pen);
    Dot(Anchor-FVector2D(0,.55*K),.23f*K,Gold);
   };
   const auto Dock=CryptWorld::DockEnd(0);
   Harbor({Dock.X,Dock.Y},0);
   for(const auto& Port:Frontier::Ports) Harbor(Frontier::PortEnd(Port),Port.side);

   for(int32 I=0;I<UE_ARRAY_COUNT(CryptWorld::Islands);++I)
   {
    const auto& Island=CryptWorld::Islands[I];
    const FVector2D Pin=OnAtlas({Island.Center.X,Island.Center.Y});
    const FLinearColor Tint=I==Frontier::BeaconIsle?Gold:Foam;
    if(bShowWorld)
    {
     const double Sign=Pin.X<C.X?-1.:1.;
     double LabelY=Pin.Y;
     for(const auto& Other:CryptWorld::Islands)
     {
      const double Gap=(Other.Center.X-Island.Center.X)*PixelScale;
      if((Other.Center.Y-Focus.y)*Sign>0. && Gap!=0. && std::abs(Gap)<D*.045)
       LabelY+=(Gap>0.?1.:-1.)*(D*.045-std::abs(Gap))*.5;
     }
     const FVector2D Label(C.X+Sign*D*.472,LabelY);
     Stroke(Pin,Label,Tint,1.1f);
     Dot(Label,D*.018f,Tint);
     Dot(Label,D*.016f,Deep);
     AtlasText(FString::FromInt(I+1),Label,D*.023f,D*.028f,FLinearColor::White);
    }
    const float K=bShowWorld?D*.0065f:D*.020f;
    if(Inside(Pin,K*1.5f)) {Dot(Pin,K*1.5f,Deep);Dot(Pin,K,Tint);}
   }
  }

  // Use straight-line distances to town squares, including on the approach to market.
  const auto Distance=[&](double X,double Y)
  {
   return Frontier::Span({HeroPosition.X,HeroPosition.Y},{X,Y});
  };
  double Closest=EldenChart::SpanY;
  FString Nearest,Route;
  bool bNearKeep=false;
  const auto TownPin=[&](Frontier::Point Spot,const FString& Name,int32 Index)
  {
   const bool bCapital=Index==8;
   const bool bKeep=bCapital || Index==7 || Index==9;
   const FVector2D Pin=OnAtlas(Spot);
   const double Cm=Distance(Spot.x,Spot.y);
   const bool bClosest=Cm<Closest;
   const bool bArrived=Cm<=(bKeep?12000.:Frontier::TownRadius);
   if(!bShowWorld && !bClosest && (!Inside(Pin,D*.019) || bInTown)) return;
   const FString Info=bInTown && Cm<1950.?FString(TEXT("Market")):
    !bInTown && bArrived?FString(TEXT("Arrived")):Range(Spot.x,Spot.y,Cm);
   if(bClosest) {Closest=Cm;Nearest=Name;Route=Info;bNearKeep=bKeep;}
   if(bInTown) return;
   const float K=bShowWorld?D*(bCapital?.023f:bKeep?.017f:.011f):D*.022f;
   if(Inside(Pin,1.3*K))
   {
    Dot(Pin,K*1.26f,Deep);
    Dot(Pin,K,bCapital?FLinearColor(.055f,.087f,.225f):bKeep?(Index==7?FLinearColor(.034f,.14f,.46f):FLinearColor(.50f,.054f,.036f)):Gold);
    if(bKeep && bShowWorld)
    {
     for(int32 Tower=-1;Tower<=1;++Tower)
      DrawRect(Gold,Pin.X+Tower*.48*K-.19*K,Pin.Y-(Tower?.38:.69)*K,.38*K,(Tower?.88:1.19)*K);
     DrawRect(Deep,Pin.X-.12*K,Pin.Y+.08*K,.24*K,.45*K);
    }
    else Dot(Pin,K*.48f,bArrived?FLinearColor::White:Deep);
   }
   if(!bShowWorld) return;
   // Keep labels above the roads where possible and flip them away from
   // the live player arrow. Northwind town and citadel share a map pin.
   constexpr double Offsets[][2]={{0,-84},{-40,-87},{-28,-84},{35,-84},{-50,-84},
                                   {35,-84},{36,-84},{44,87},{-18,-84},{-48,88}};
   const double Unit=D/1550.;
   const double TagWidth=(bCapital?292.:bKeep?268.:212.)*Unit,TagHeight=83.*Unit;
   FVector2D Tag=Pin+FVector2D(Offsets[Index][0],Offsets[Index][1])*Unit;
   if(std::abs(Tag.X-Player.X)<TagWidth*.5+R*1.3 && std::abs(Tag.Y-Player.Y)<TagHeight*.5+R*1.3)
    Tag.Y=Pin.Y-Offsets[Index][1]*Unit;
   const FLinearColor Banner=bCapital?FLinearColor(.035f,.051f,.137f):bKeep?(Index==7?FLinearColor(.035f,.074f,.195f):FLinearColor(.24f,.033f,.018f)):
                                    FLinearColor(.090f,.037f,.028f,.96f);
   DrawRect(Bronze,Tag.X-TagWidth*.5-Unit,Tag.Y-TagHeight*.5-Unit,TagWidth+2.*Unit,TagHeight+2.*Unit);
   DrawRect(Banner,Tag.X-TagWidth*.5,Tag.Y-TagHeight*.5,TagWidth,TagHeight);
   AtlasText(Name,Tag-FVector2D(0,19.*Unit),TagWidth*.89,37.*Unit,Gold);
   AtlasText(Info,Tag+FVector2D(0,20.*Unit),TagWidth*.94,34.*Unit,FLinearColor::White);
  };
  if(bInTown) TownPin(Focus,UTF8_TO_TCHAR(Frontier::Towns[Ward].name),Ward);
  else
  {
   TownPin({CryptWorld::Castle.X,CryptWorld::Castle.Y},TEXT("Ravenshollow Castle"),8);
   for(int32 I=0;I<Frontier::Count-1;++I)
    TownPin(Frontier::Towns[I].center,UTF8_TO_TCHAR(Frontier::Towns[I].name),I);
   TownPin(Frontier::Castles[0],TEXT("Northwind Castle"),7);
   TownPin(Frontier::Castles[1],TEXT("Sunderfall Castle"),9);
  }
  if(bInTown)
  {
   const auto GuildPin=OnAtlas(GuildHall::Marker(Ward)),StablePin=OnAtlas(TownStables::Marker(Ward));
   const bool bReady=HallReady(GuildHall::Marker(Ward));
   if(Inside(GuildPin,D*.049))MapBadge(GuildPin,D*.049f,bReady?TEXT("G?"):TEXT("G"),bReady?ReturnGreen:GuildBlue);
   if(Inside(StablePin,D*.042))MapBadge(StablePin,D*.042f,TEXT("S"),StableTan);
  }
  if(!bShowWorld)
  {
   for(const auto& M:MapGoals)
   {
    if(!bInTown && (M.Stage==0 || &M!=Routes[M.QuestIndex]))continue;
    if(bInTown && M.Stage==2 && Frontier::Span({M.Location.X,M.Location.Y},GuildHall::Marker(Ward))<600.)continue;
    const auto V=OnAtlas({M.Location.X,M.Location.Y});
    if(Inside(V,D*.041))GoalBadge(V,D*.041f,M);
   }
  }
  else
  {
   // Most valley objectives fall in a single realm pixel. Draw separate
   // numbered tabs with fine leader lines, away from the capital label.
   int32 Used=0;
   FVector2D Placed[CryptQuests::Count];
   for(const auto* Goal:Routes)
   {
    if(!Goal)continue;
    const auto Pin=OnAtlas({Goal->Location.X,Goal->Location.Y});
    if(!Inside(Pin,0.))continue;
    const double SideSign=Pin.X>C.X+D*.26?-1.:1.;
    const double DropSign=Pin.Y>C.Y+ChartH*.36?-1.:1.;
    auto TabPos=Pin+FVector2D(SideSign*.043*D,DropSign*.044*D);
    for(int32 J=0;J<Used;++J)
     if((TabPos-Placed[J]).SizeSquared()<FMath::Square(.032*D))TabPos.X=Placed[J].X+SideSign*.035*D;
    if(!Inside(TabPos,.017*D))TabPos=Pin-FVector2D(.033*D,.032*D);
    Placed[Used]=TabPos;
    const auto Color=GoalColor(*Goal);
    Stroke(Pin,TabPos,Color,1.25f);
    MapBadge(TabPos,D*.016f,FString::FromInt(Goal->QuestIndex+1),Color);
    const double RowHeight=H*.033;
    const auto Readout=C+FVector2D((Used%2?1.:-1.)*D*.25,ChartH*.5+D*.053+RowHeight*(.5+Used/2));
    DrawRect(Deep,Readout.X-D*.246,Readout.Y-.48*RowHeight,D*.492,.96*RowHeight);
    const FString Destination=Goal->Stage==2?
      FString::Printf(TEXT("%s  /  %s"),CryptQuests::Data[Goal->QuestIndex].Title,*Hero->JobReturnName(Goal->QuestIndex)):GoalLabel(*Goal);
    AtlasText(FString::Printf(TEXT("%d  %s   /   %s"),Goal->QuestIndex+1,*Destination,*GoalRoute(*Goal)),
              Readout,D*.47,RowHeight*.81,Color);
    ++Used;
   }
  }
  int32 NearIsland=INDEX_NONE;
  if(!bInTown && Frontier::CoastDistance({HeroPosition.X,HeroPosition.Y})>-5000.)
   for(int32 I=0;I<UE_ARRAY_COUNT(CryptWorld::Islands);++I)
   {
    const auto& Island=CryptWorld::Islands[I];
    const double Cm=Distance(Island.Center.X,Island.Center.Y);
    if(Cm>=Closest || Cm>180000.) continue;
    NearIsland=I;
    Closest=Cm;
    Nearest=FString::Printf(TEXT("%d  %s"),I+1,Island.Name);
    Route=Cm<=Island.Radius?FString(TEXT("Arrived")):Range(Island.Center.X,Island.Center.Y,Cm);
   }
  if(const auto* Ally=Hero->Partner())
  {
   const FVector Other=Ally->GetActorLocation();
   const auto V=OnAtlas({Other.X,Other.Y});
   Dot(V,R*1.07f,Deep);Dot(V,R*.8f,FLinearColor(.02f,1.f,.91f));
  }
  const FVector2D Dir(std::sin(CompassView.yaw),-std::cos(CompassView.yaw)),Across(-Dir.Y,Dir.X);
  Dot(Player,R*1.16f,Ink);
  const FVector2D Back=Player-Dir*R*.60f;
  const float LineWidth=FMath::Max(1.f,R*.25f/S);
  for(int32 Sign:{-1,1}) Stroke(Player+Dir*R,Back+Across*(Sign*R*.61f),FLinearColor::White,LineWidth);
  Stroke(Back-Across*(R*.61f),Back+Across*(R*.61f),FLinearColor::White,LineWidth);
  if(bShowWorld)
  {
   const FVector2D Header=C-FVector2D(0,ChartH*.5+D*.024);
   AtlasText(TEXT("REALM OF ELDENSHIRE"),Header,D*.52f,D*.036f,Gold);
   AtlasText(TEXT("NORTH UP"),Header+FVector2D(D*.405,0),D*.17f,D*.028f,Foam);
   const double Bar=PixelScale*500000.;
   const auto Start=Header-FVector2D(D*.475,0);
   for(int I=0;I<5;++I)
    DrawRect(I%2?Bronze:Gold,Start.X+Bar*I/5.,Start.Y-D*.0028,Bar/5.+.25,D*.0056);
   AtlasText(TEXT("5 km"),Start+FVector2D(Bar+D*.043,0),D*.072f,D*.027f,Gold);
   const FString Footer=NearIsland==INDEX_NONE?FString(TEXT("Distances to towns and castles")):
    FString::Printf(TEXT("%s    /    %s"),*Nearest,*Route);
   AtlasText(Footer,C+FVector2D(-D*.19,ChartH*.5+D*.024),D*.59f,D*.031f,Gold);
   AtlasText(PinHint,C+FVector2D(D*.303,ChartH*.5+D*.024),D*.36f,D*.031f,Foam);
   PinProgress(C+FVector2D(D*.123,ChartH*.5+D*.042),D*.36);
   DrawMapEdge(C.X-D*.504,C.Y-ChartH*.5-D*.047,D*1.008,ChartH+D*.094);
   return;
  }
  else
  {
   const float Column=Size.X-2*Outer-4*S;
   DrawRect(Ink,Origin.X,Origin.Y+Size.Y*.07f,Column,Size.Y*.86f);
   const auto Row=[&](float V,const FString& Label,FLinearColor Tint)
   {
    ActionLabel(Label,Origin+FVector2D(Column*.5f,V*Size.Y),Column*.92f,Size.Y*.135f,Tint);
   };
   Row(.16f,bInTown?TEXT("In town"):NearIsland==INDEX_NONE?(bNearKeep?TEXT("Castle"):TEXT("Nearest town")):
                   NearIsland==Frontier::BeaconIsle?TEXT("Lighthouse"):TEXT("Nearest isle"),Gold);
   Row(.31f,Nearest,FLinearColor::White);
   if(Tracked)
   {
    Row(.48f,GoalLabel(*Tracked),GoalColor(*Tracked));
    Row(.65f,GoalRoute(*Tracked),FLinearColor::White);
   }
   else if(bInTown)
   {
    Row(.48f,TEXT("G Guild  S Stables"),StableTan);
    Row(.65f,Route,FLinearColor::White);
   }
   else
   {
    Row(.52f,Route,FLinearColor::White);
    Row(.67f,FString::Printf(TEXT("Facing %s"),Bearing(Forward.X,Forward.Y)),Gold);
   }
   Row(.84f,TEXT("Hold for world"),Gold);
  }
 }
 else if(bRaven || bShowAtlas)
 {
  RavenCompass(false,bShowAtlas);
  if(bShowAtlas)
  {
   PinProgress(PaperMap.atlasCenter+FVector2D(-130.,-291.)*PaperMap.atlasScale,420.*PaperMap.atlasScale);
   return;
  }
 }
 else
 {
 const FLinearColor RiverColor(.31f,.72f,.88f);
 const float Outer=FMath::Min(float(Size.X)*.32f,float(Size.Y)*.5f),Inner=Outer-7*S;
 const FVector2D Mid=Origin+FVector2D(Size.X-Outer,Size.Y*.5);
 CompassRim(Mid,Outer,FLinearColor(.068f,.115f,.080f,.97f));
 const bool bOverview=HeroPosition.X<CryptWorld::West || HeroPosition.X>CryptWorld::East ||
  FMath::Abs(HeroPosition.Y)>CryptWorld::North;
 const float Column=Size.X-2*Outer-4*S;
 DrawRect(Ink,Origin.X,Origin.Y+Size.Y*.07f,Column,Size.Y*.86f);
 ActionLabel(bOverview?TEXT("VALLEY"):TEXT("NORTH UP"),Origin+FVector2D(Column*.5,Size.Y*.16),Column*.92f,18*S,Gold);
 const auto ToMap=[&](const FVector& Location)
 {
  const FVector2D Local=CryptWorld::MapPoint(Location);
  const FVector2D Unit=bOverview?FVector2D(.5+Location.Y/(2*ValleyLimit),.5-Location.X/(2*ValleyLimit)):
   FVector2D(1.-Local.Y,1.-Local.X);
  // Fit all four corners so even a player at the edge stays inside the bezel.
  return Mid+(Unit-FVector2D(.5,.5))*(1.41421356*(Inner-10*S));
 };
 const auto MapLine=[&](const FVector2D& A,const FVector2D& B,const FLinearColor& Color,float Thickness)
 {
  DrawLine(A.X,A.Y,B.X,B.Y,Color,Thickness*S);
 };
 // Show the same bends and gate headings at the valley exits. Cache only
 // the portion of each mapped trail that lies on this smaller chart.
 if(bOverview)
 {
  static const auto Exits=[]()
  {
   struct Leg {Frontier::Point from,to;};
   std::vector<Leg> legs;
   for(int32 I=0;I<Frontier::RoadCount;++I)
   {
    constexpr int Samples=240;
    auto A=Frontier::AlongRoad(I,0.);
    for(int J=1;J<=Samples;++J)
    {
     const auto B=Frontier::AlongRoad(I,double(J)/Samples);
     const auto extentA=Frontier::Extent(A),extentB=Frontier::Extent(B);
     if(std::max(extentA,extentB)>13500. && std::min(extentA,extentB)<Frontier::Core)
     {
      const auto End=[](Frontier::Point from,Frontier::Point to)
      {
       const double extent=Frontier::Extent(from);
       if(extent>=13500. && extent<=Frontier::Core) return from;
       const double limit=extent<13500.?13500.:Frontier::Core;
       double lo=0.,hi=1.;
       for(int bit=0;bit<14;++bit)
       {
        const double mid=(lo+hi)*.5;
        if((Frontier::Extent(Frontier::Between(from,to,mid))<limit)==(extent<limit)) lo=mid;else hi=mid;
       }
       return Frontier::Between(from,to,hi);
      };
      legs.push_back({End(A,B),End(B,A)});
     }
     A=B;
    }
   }
   return legs;
  }();
  for(const auto& Leg:Exits)
   MapLine(ToMap(FVector(Leg.from.x,Leg.from.y,0)),ToMap(FVector(Leg.to.x,Leg.to.y,0)),FLinearColor(.78f,.56f,.25f),1.6f);
 }
 for(const FVector2D Hill : {FVector2D(-3250,-2800),FVector2D(3400,-2950),FVector2D(-3300,3200),FVector2D(4330,3200)})
 {
  for(int32 Ring=1;Ring<=3;++Ring)
  {
   const float Radius=Ring*390.f;
   FVector2D Prior=ToMap(FVector(Hill.X+Radius,Hill.Y,0));
   for(int32 Step=1;Step<=20;++Step)
   {
    const float Angle=2*PI*Step/20.f;
    const FVector2D Point=ToMap(FVector(Hill.X+Radius*FMath::Cos(Angle),Hill.Y+Radius*.71f*FMath::Sin(Angle),0));
    MapLine(Prior,Point,FLinearColor(.22f,.33f,.18f,.72f),.8f);
    Prior=Point;
   }
  }
 }
 MapLine(ToMap(FVector(-5500,0,0)),ToMap(FVector(CryptWorld::MainRoadEnd,0,0)),FLinearColor(.58f,.53f,.38f),2.f);
 const FVector TownJunction(CryptWorld::TownRoadX,0,0);
 const FVector TownTurn(CryptWorld::TownRoadX,CryptWorld::TownNorth,0);
 const FLinearColor RoadColor(.58f,.53f,.38f);
 MapLine(ToMap(TownJunction),ToMap(TownTurn),RoadColor,2.f);
 MapLine(ToMap(TownTurn),ToMap(FVector(CryptWorld::Town.X,CryptWorld::Town.Y,0)),RoadColor,2.f);
 for(const auto& River : CryptWorld::Rivers)
 {
  FVector2D Previous=ToMap(FVector(River.X(River.Start),River.Start,0));
  for(int32 Index=1;Index<=24;++Index)
  {
   const float Y=FMath::Lerp(River.Start,River.End,Index/24.f);
   const FVector2D Point=ToMap(FVector(River.X(Y),Y,0));
   MapLine(Previous,Point,RiverColor,1.7f);
   Previous=Point;
  }
 }
 for(int32 Segment=0;Segment<24;++Segment)
 {
  const auto PoolPoint=[&](int32 Index)
  {
   const double Angle=2.*PI*Index/24.;
   return ToMap(FVector(CryptWorld::PoolX+CryptWorld::PoolRadiusX*FMath::Cos(Angle),
    CryptWorld::PoolY+CryptWorld::PoolRadiusY*FMath::Sin(Angle),0));
  };
  MapLine(PoolPoint(Segment),PoolPoint(Segment+1),FLinearColor(.28f,.76f,.85f),1.5f*S);
 }
 const auto Landmark=[&](FVector2D World,const TCHAR* Label,float Row,EIcon Shape)
 {
  const FVector2D Point=ToMap(FVector(World.X,World.Y,0));
  Icon(Shape,Point,5.7f*S,Gold);
  const auto Key=Origin+FVector2D(Column*.10,Size.Y*Row);
  Icon(Shape,Key,5.7f*S,Gold);
  ActionLabel(Label,Key+FVector2D(Column*.48,0),Column*.78f,17*S,FLinearColor::White);
 };
 for(int32 I=0;I<CryptDungeons::Count;++I)
 {
  const FVector Location=CryptDungeons::Entrance(I);
  if(!bOverview && (Location.X<CryptWorld::West || Location.X>CryptWorld::East ||
                    FMath::Abs(Location.Y)>CryptWorld::North)) continue;
  const FVector2D Point=ToMap(Location);
  Icon(EIcon::Storm,Point,4.4f*S,FLinearColor(.78f,.54f,1.f));
 }
 Landmark(CryptWorld::Town,TEXT("Town"),.31f,EIcon::Town);
 Landmark(FVector2D(1120.f,CryptWorld::TownNorth-1080.f),TEXT("Chimney treasure"),.47f,EIcon::Bag);
 Landmark(CryptWorld::Castle,TEXT("Ravenshollow Castle"),.63f,EIcon::Castle);
 if(bOverview) Landmark(FVector2D(CryptWorld::RavenMarketX,0),TEXT("Ravenshollow"),.79f,EIcon::Town);
 ActionLabel(TEXT("N"),Mid-FVector2D(0,Inner-8*S),13*S,13*S,Gold);

 const auto VillageStable=TownStables::Marker(TownStables::Original);
 if(!bOverview)MapBadge(ToMap(FVector(VillageStable.x,VillageStable.y,0)),8*S,TEXT("S"),StableTan);
 for(const auto& M:MapGoals)
 {
  // MapPoint clamps distant positions. Cull them before projection, so
  // a distant objective cannot be mistaken for one at the town wall.
  const auto& L=M.Location;
  if(bOverview?Frontier::Extent({L.X,L.Y})>ValleyLimit:
      (L.X<CryptWorld::West || L.X>CryptWorld::East || L.Y<CryptWorld::South || L.Y>CryptWorld::North))continue;
  if(bOverview && (M.Stage==0 || &M!=Routes[M.QuestIndex]))continue;
  const auto V=ToMap(L);
  if(!bOverview && M.Stage!=1)
  {
   // The five givers line the same short street, only four pixels apart.
   // Fan their first names toward the interior instead of covering them.
   const auto Tag=V+FVector2D(-56*S,(2-M.QuestIndex)*15*S);
   const auto Color=GoalColor(M);
   Stroke(V,Tag,Color,1.f);
   DrawRect(Color,V.X-2*S,V.Y-2*S,4*S,4*S);
   DrawRect(Ink,Tag.X-28*S,Tag.Y-8*S,56*S,16*S);
   FString First=M.Stage==2?Hero->JobReturnName(M.QuestIndex):FString(CryptQuests::Data[M.QuestIndex].Giver);
   int32 Comma=0;
   if(First.FindChar(TCHAR(','),Comma))First=First.Left(Comma);
   ActionLabel((M.Stage==2?FString(TEXT("? ")):FString(TEXT("! ")))+First,Tag,54*S,14*S,Color);
  }
  else GoalBadge(V,8*S,M);
 }
 const FVector Position=Hero->GetActorLocation();
 const FVector Forward=Hero->GetActorForwardVector();
 const FVector2D Player=ToMap(Position);
 if(const auto* Ally=Hero->Partner())
 {
  const auto V=ToMap(Ally->GetActorLocation());
  if(V.X>Origin.X+4*S && V.X<Origin.X+Size.X-4*S && V.Y>Origin.Y+4*S && V.Y<Origin.Y+Size.Y-4*S)
   DrawRect(FLinearColor(.02f,1.f,.91f),V.X-3*S,V.Y-3*S,6*S,6*S);
 }
 const FVector2D Direction=FVector2D(Forward.Y,-Forward.X).GetSafeNormal();
 const FVector2D Side(-Direction.Y,Direction.X);
 const FVector2D Tip=Player+Direction*8*S;
 const FVector2D Left=Player-Direction*4*S-Side*4*S;
 const FVector2D Right=Player-Direction*4*S+Side*4*S;
 MapLine(Tip,Left,FLinearColor::White,2.f);
 MapLine(Left,Right,FLinearColor::White,2.f);
 MapLine(Right,Tip,FLinearColor::White,2.f);

 }

 if(!bFrontier && !bCastleChart && Chart==INDEX_NONE && !bShowAtlas && (Tracked || Offer))
 {
  const auto& Guide=Tracked?*Tracked:*Offer;
  const auto Center=Origin+FVector2D(Size.X*.5,Size.Y+13*S);
  DrawRect(Ink,Origin.X,Center.Y-11*S,Size.X,22*S);
  ActionLabel(GoalLabel(Guide)+TEXT("   /   ")+GoalRoute(Guide),Center,Size.X-10*S,17*S,GoalColor(Guide));
 }
 if(Chart!=INDEX_NONE)
  DrawMapEdge(Origin.X,Origin.Y,Size.X,Size.Y);
 if(bShowDepths) return;
 // The old central resource area now carries gear. Keep the original bag view.
 const float GearX=Hero->bInventoryOpen?20*S:W*.40f;
 Frame(GearX,12*S,210*S,35*S,Ink,Bronze);
 Icon(WeaponIcon(Hero->EquippedWeapon),FVector2D(GearX+18*S,30*S),10*S,Gold);
 DrawText(WeaponName(Hero->EquippedWeapon),FLinearColor::White,GearX+35*S,13*S,nullptr,1.f*S,false);
 DrawText(FString::Printf(TEXT("%d treasure"),Hero->TreasureCount),Gold,GearX+35*S,30*S,nullptr,.83f*S,false);
 const float XpFraction=Hero->GetLevel()==CryptSkills::MaxLevel?1.f:
    float(Hero->GetExperience())/Hero->ExperienceNeeded();
 DrawRect(Ink,GearX,47*S,210*S,18*S);
 DrawRect(FLinearColor(.24f,.44f,.66f),GearX+S,48*S,208*S*XpFraction,16*S);
 DrawText(Hero->GetLevel()==CryptSkills::MaxLevel?FString::Printf(TEXT("Level 99  |  MAX  |  %d SP"),Hero->SkillPoints()):
    FString::Printf(TEXT("Lv %d  |  %d/%d XP  |  %d SP"),Hero->GetLevel(),Hero->GetExperience(),Hero->ExperienceNeeded(),Hero->SkillPoints()),
    FLinearColor::White,GearX+8*S,49*S,nullptr,.77f*S,false);
 if(Hero->EquippedWeapon==ECryptWeapon::Bow)
  DrawText(Hero->GetArrowLabel(),Gold,28*S,76*S,nullptr,.79f*S,false);

 const float Target=Hero->bInventoryOpen?1.f:0.f;
 SatchelOpen=FMath::FInterpConstantTo(SatchelOpen,Target,GetWorld()->GetDeltaSeconds(),4.3f);
 if(SatchelOpen>0.f)
 {
  const float Open=FMath::SmoothStep(0.f,1.f,SatchelOpen);
  const FVector2D Center=FMath::Lerp(Layout.Bag,Layout.InSatchel(.5f,.50f),Open);
  const FVector2D AnimatedSize=FMath::Lerp(FVector2D(Layout.Radius*1.6f),Layout.SatchelSize,Open);
  DrawRect(FLinearColor(.01f,.008f,.006f,.61f*Open),Layout.SatchelOrigin.X-10*S,
   Layout.SatchelOrigin.Y,Layout.SatchelSize.X+20*S,Layout.SatchelSize.Y);
  if(SatchelTexture)
  {
   Sprite(0,Center,AnimatedSize,1.f-Open);
   Sprite(1,Center,AnimatedSize,Open);
   if(Open>.94f) DrawGoldBorder(Center.X-AnimatedSize.X*.5f,Center.Y-AnimatedSize.Y*.5f,AnimatedSize.X,AnimatedSize.Y);
  }
  else
  {
   MenuFrame(Center.X-AnimatedSize.X*.5f,Center.Y-AnimatedSize.Y*.5f,AnimatedSize.X,AnimatedSize.Y,Ink,Bronze);
   Icon(EIcon::Bag,Center,AnimatedSize.Y*.18f,Gold);
  }

  if(SatchelOpen>.88f && Hero->bInventoryOpen)
  {
   const auto Pocket=[&](FVector2D Point,bool bSelected)
   {
    const float R=Layout.ItemRadius;
    const FLinearColor Color=bSelected?Gold:FLinearColor(.59f,.40f,.23f,.64f);
    const FVector2D A=Point-FVector2D(R,R),B=Point+FVector2D(R,-R);
    const FVector2D C=Point+FVector2D(R,R),D=Point+FVector2D(-R,R);
    DrawRect(FLinearColor(.027f,.014f,.009f,.77f),A.X,A.Y,2*R,2*R);
    Stroke(A,B,Color); Stroke(B,C,Color); Stroke(C,D,Color); Stroke(D,A,Color);
    DrawGoldBorder(A.X,A.Y,2*R,2*R,bSelected);
   };
   const auto CountBadge=[&](FVector2D Point,int32 Count)
   {
    const float R=Layout.ItemRadius;
    const FString Digits=FString::FromInt(Count);
    float Width=0,Height=0;
    GetTextSize(Digits,Width,Height,nullptr,.91f*S);
    DrawRect(Ink,Point.X+R-Width-6*S,Point.Y+R-Height-4*S,Width+6*S,Height+4*S);
    DrawText(Digits,Gold,Point.X+R-Width-3*S,Point.Y+R-Height-2*S,nullptr,.91f*S,false);
   };

   const auto GearControl=[&](FVector2D Position,const FString& Label,bool bSelected=false)
   {
    const float DX=Layout.SatchelSize.X*.085f;
    const float DY=Layout.SatchelSize.Y*.045f;
    MenuFrame(Position.X-DX,Position.Y-DY,DX*2,DY*2,Ink,bSelected?Gold:Bronze);
    float LabelWidth=0,LabelHeight=0;
    const float TextScale=FMath::Min(.94f*S,DX/30.f);
    GetTextSize(Label,LabelWidth,LabelHeight,nullptr,TextScale);
    DrawText(Label,FLinearColor::White,Position.X-LabelWidth*.5f,Position.Y-LabelHeight*.5f,nullptr,TextScale,false);
   };
   if(Hero->SkillPage!=INDEX_NONE)
   {
    const float SW=Layout.SatchelSize.X,SH=Layout.SatchelSize.Y;
    const auto At=[&](float U,float V){ return Layout.InSatchel(U,V); };
    const auto Caption=[&](const FString& Label,FVector2D P,float MaxWidth,float Size,FLinearColor Tint,float MaxHeight=0.f)
    {
     float TW=0,TH=0;
     GetTextSize(Label,TW,TH,nullptr,1.f);
     float FontScale=FMath::Min(Size*S,MaxWidth*SW/FMath::Max(1.f,TW));
     if(MaxHeight>0.f)FontScale=FMath::Min(FontScale,MaxHeight/FMath::Max(1.f,TH));
     DrawText(Label,Tint,P.X-TW*FontScale*.5f,P.Y-TH*FontScale*.5f,nullptr,FontScale,false);
    };
    MenuFrame(At(.02f,0).X,At(0,.033f).Y,.96f*SW,.96f*SH,Ink,Gold);
    const bool Trial=Hero->IsSkillTrial();
    const bool CanTest=Hero->IsSkillTrialAvailable();
    const FString SkillTitle=Trial?FString(TEXT("Skill test")):FString::Printf(TEXT("%s   /   Lv %d"),
     HeroClasses::valid(Hero->HeroClassId)?UTF8_TO_TCHAR(HeroClasses::get(Hero->HeroClassId).name):TEXT("Combat skills"),Hero->GetLevel());
    const FString SkillStatus=Trial?FString(TEXT("All skills temporarily maxed")):FString::Printf(TEXT("%d points left"),Hero->SkillPoints());
    Caption(SkillTitle,At(.234f,CanTest?.082f:.105f),.36f,1.33f,Gold);
    Caption(SkillStatus,CanTest?At(.234f,.130f):At(.60f,.105f),CanTest?.36f:.29f,CanTest?.98f:1.22f,FLinearColor::White);
    if(CanTest)
    {
     const auto P=Layout.SkillTrialButton(),TrialSize=Layout.SkillTrialSize();
     MenuFrame(P.X-.5f*TrialSize.X,P.Y-.5f*TrialSize.Y,TrialSize.X,TrialSize.Y,Trial?FLinearColor(.08f,.24f,.21f):Panel,Gold);
     Caption(Trial?TEXT("Restore ranks"):TEXT("Test all skills"),P,.27f,1.13f,Gold);
    }
    GearControl(Layout.SkillBack(),TEXT("Back"));
    const FVector2D TabSize=Layout.SchoolTabSize();
    for(int32 I=0;I<Layout.SchoolCount;++I)
    {
     const FVector2D P=Layout.SchoolTab(I);
     const bool Active=Hero->SkillPage==I;
     MenuFrame(P.X-.5f*TabSize.X,P.Y-.5f*TabSize.Y,TabSize.X,TabSize.Y,Active?FLinearColor(.08f,.24f,.21f):Panel,Active?Gold:Bronze);
     Caption(UTF8_TO_TCHAR(CryptSkills::Schools[I]),P,Layout.SchoolWidth-.012f,1.07f,Active?Gold:FLinearColor::White);
    }
    const bool InDetail=Hero->SkillDetail!=INDEX_NONE;
    const bool MagicPage=SkillBook::isMagic(SkillBook::index(Hero->SkillPage,0));
    const bool WeaponSkill=Hero->SkillPage==0 || Hero->SkillPage==1;
    const int32 RowCount=InDetail?1:SkillBook::rows(Hero->SkillPage);
    const float RowScale=Layout.SkillRowScale(RowCount),RowUnit=SH*RowScale;
    const float LineLimit=RowScale<1.f?.037f*RowUnit:0.f;
    for(int32 Row=0;Row<RowCount;++Row)
    {
     const int32 I=InDetail?Hero->SkillDetail:SkillBook::index(Hero->SkillPage,Row);
     const auto& Entry=CryptSkills::Book[I];
     const auto Key=static_cast<CryptSkills::Id>(I);
     const int32 Rank=Hero->GetTraining().Ranks[I];
     const bool Flat=Key==CryptSkills::Id::Aim || Key==CryptSkills::Id::Armor || Key==CryptSkills::Id::Siphon;
     const float Y=Layout.SkillRowY(Row,RowCount);
     const auto P=At(.317f,Y);
     const bool OnSword=bAssignedSkill && I==Assigned.skill;
     DrawRect(OnSword?FLinearColor(.08f,.29f,.21f):FLinearColor(.11f,.15f,.17f,.85f),At(.055f,Y).X,P.Y-.049f*RowUnit,.524f*SW,.098f*RowUnit);
     DrawGoldBorder(At(.055f,Y).X,P.Y-.049f*RowUnit,.524f*SW,.098f*RowUnit,OnSword);
     DrawRect(Gold,At(.055f,Y).X,P.Y+.045f*RowUnit,.524f*SW*Rank/CryptSkills::MaxRank,.004f*RowUnit);
     if(WeaponSkill)
      Icon(Hero->SkillPage==0?EIcon::Sword:EIcon::Bow,At(.096f,Y),FMath::Min(.033f*SW,.039f*SH),Gold);
     Caption(UTF8_TO_TCHAR(Entry.Name),At(WeaponSkill?.303f:.263f,Y-.020f*RowScale),WeaponSkill?.319f:.395f,1.02f,Gold,LineLimit);
     for(int32 Tier=0;Tier<3;++Tier)
      DrawRect(OnSword && Tier==Assigned.tier?FLinearColor::White:Rank>=CryptSkills::Gates[Tier]?Gold:Bronze,At(.482f+.029f*Tier,Y).X,
       P.Y-.030f*RowUnit,.020f*SW,.019f*RowUnit);
     const FString Detail=Key==CryptSkills::Id::Balance?
      FString::Printf(TEXT("Climb %d%%  /  Spin stamina saved %.1f%%"),SternBoarding::chance(Rank),Hero->GetTraining().Value(Key)):
      FString::Printf(TEXT("%s  +%.1f%s%s"),UTF8_TO_TCHAR(Entry.Effect),
      Rank?Hero->GetTraining().Value(Key):Entry.Step,Flat?TEXT(""):TEXT("%"),Rank?TEXT(""):TEXT(" per rank"));
     Caption(Detail,At(WeaponSkill?.355f:.317f,Y+.018f*RowScale),WeaponSkill?.423f:.50f,.95f,FLinearColor::White,LineLimit);
     if(Trial)
     {
      if(!InDetail)
       MenuFrame(At(.595f,Y).X,P.Y-.049f*RowUnit,.35f*SW,.098f*RowUnit,FLinearColor(.08f,.24f,.21f),Bronze);
      Caption(FString::Printf(TEXT("Rank %d/%d"),Rank,CryptSkills::MaxRank),At(.77f,Y-.020f*RowScale),.31f,1.02f,Gold,LineLimit);
      Caption(InDetail?TEXT("Temporary"):TEXT("View abilities"),At(.77f,Y+.018f*RowScale),.31f,.96f,FLinearColor::White,LineLimit);
      continue;
     }
     Caption(FString::Printf(TEXT("%d/50"),Rank),At(.77f,Y),.117f,1.f,Gold,2*LineLimit);
     for(int32 Delta=-1;Delta<=1;Delta+=2)
     {
      const FVector2D ButtonPos=Layout.RankButton(Row,Delta,RowCount);
      const bool Enabled=Delta<0?Rank>0:(Rank<CryptSkills::MaxRank && Hero->SkillPoints()>0);
      MenuFrame(ButtonPos.X-.055f*SW,ButtonPos.Y-.049f*RowUnit,.11f*SW,.098f*RowUnit,
       Enabled?FLinearColor(.07f,.22f,.18f):Panel,Enabled?Gold:Bronze);
      Caption(Delta<0?TEXT("-"):TEXT("+"),ButtonPos,.09f,1.6f,Enabled?FLinearColor::White:Bronze,2*LineLimit);
     }
    }
    const bool MovementDetail=Hero->SkillDetail==int32(CryptSkills::Id::Slide) || Hero->SkillDetail==int32(CryptSkills::Id::Roll);
    if(InDetail)
    {
     const int32 I=Hero->SkillDetail;
     const auto& Track=CryptSkills::Tracks[I];
     const int32 Rank=Hero->GetTraining().Ranks[I];
     const FString Trigger=WeaponSkill || MovementDetail?FString(UTF8_TO_TCHAR(Track.Trigger)):
      FString(MagicPage?TEXT("Spellbook  /  "):TEXT("Activates on  /  "))+UTF8_TO_TCHAR(Track.Trigger);
     const FString Activation=I==int32(CryptSkills::Id::Balance)?
      FString::Printf(TEXT("Spin hit  /  Ladder success %d%% (+1 point per rank)"),SternBoarding::chance(Rank)):Trigger;
     Caption(Activation,At(.50f,.440f),.87f,1.06f,Gold);
     for(int32 Tier=0;Tier<3;++Tier)
     {
      const auto& Power=Track.Tiers[Tier];
      const int32 Gate=CryptSkills::Gates[Tier];
      const bool Learned=Rank>=Gate;
      const FVector2D TierCenter=Layout.SkillTier(Tier),TierSize=Layout.SkillTierSize();
      const FVector2D Corner=TierCenter-TierSize*.5f;
      const float Y=Layout.SkillTierY(Tier);
      MenuFrame(Corner.X,Corner.Y,TierSize.X,TierSize.Y,Learned?FLinearColor(.055f,.19f,.17f):Panel,Learned?Gold:Bronze);
      Caption(FString::Printf(TEXT("Rank %d"),Gate),At(.17f,Y-.021f),.17f,1.05f,Gold);
      const bool OnSword=bAssignedSkill && I==Assigned.skill && Tier==Assigned.tier;
      const FString State=OnSword?FString(TEXT("On Skill")):Trial?FString(TEXT("3D demo")):
       Learned?FString(TEXT("Active")):FString::Printf(TEXT("%d to go"),Gate-Rank);
      Caption(State,At(.17f,Y+.022f),.17f,.94f,Learned?FLinearColor(.43f,1.f,.71f):FLinearColor::White);
      Caption(UTF8_TO_TCHAR(Power.Name),At(.59f,Y-.022f),.63f,1.17f,Gold);
      Caption(UTF8_TO_TCHAR(Power.Description),At(.59f,Y+.022f),.63f,1.01f,FLinearColor::White);
     }
    }
    const FVector2D A=Layout.Skill,Info=Layout.SkillHintCenter();
    const float R=Layout.Radius,InfoWidth=Layout.SkillHintWidth();
    if(MagicPage)
    {
     const int32 Formula=SkillBook::recipe(Hero->SkillDetail,Hero->SelectedSpell);
     MenuFrame(A.X-R,A.Y-R,2*R+8*S+InfoWidth,2*R,FLinearColor(.08f,.14f,.24f),Gold);
     Icon(EIcon::Book,A,.76f*R,Gold);
     ActionLabel(TEXT("Open spellbook"),Info-FVector2D(0,R*.31f),InfoWidth*.94f,R*.47f,Gold);
     ActionLabel(UTF8_TO_TCHAR(Spellcraft::Spells[Formula].name),Info+FVector2D(0,R*.31f),InfoWidth*.94f,R*.42f,FLinearColor::White);
     Caption(InDetail && Trial?TEXT("Tap an ability to preview it. Open the spellbook to cast."):
      TEXT("Magic skills apply automatically when you cast matching spells."),At(.5f,.959f),.89f,.93f,Gold);
     return;
    }
    const TCHAR* SkillHint=MovementDetail
     ? (Trial?TEXT("Tap to preview. Drag to Skill. Aim with the left stick."):
        TEXT("Drag an unlocked ability to Skill. Aim with the left stick."))
     : InDetail
     ? (Trial?TEXT("Tap for a 3D demo   /   Drag an ability to Skill"):TEXT("Drag an unlocked ability to Skill"))
     : TEXT("Tap for abilities   /   Drag to Skill for the highest unlocked tier");
    Caption(SkillHint,At(.5f,.959f),.89f,.93f,Gold);

    const FVector2D Point=Hero->SkillDragPoint();
    const int32 DragSkill=Hero->DraggedSkill(),DragTier=Hero->DraggedTier();
    const bool Dragging=SwordSlot::validSkill(DragSkill);
    SwordSlot::Slot Candidate;
    const bool CanDrop=Dragging && Candidate.assign(Hero->GetTraining(),DragSkill,DragTier);
    const bool OverSword=CanDrop && Layout.Hit(Point,A);
    const FLinearColor Accent=OverSword?FLinearColor(.48f,1.f,.71f):
     Dragging && !CanDrop?FLinearColor(1.f,.51f,.38f):Gold;
    MenuFrame(A.X-R,A.Y-R,2*R,2*R,OverSword?FLinearColor(.06f,.37f,.20f):CanDrop?FLinearColor(.25f,.16f,.055f):Ink,Accent);
    Icon(EIcon::Sword,A-FVector2D(0,.18f*R),.74f*R,Accent);
    ActionLabel(OverSword?TEXT("Release"):CanDrop?TEXT("Drop here"):TEXT("Skill"),
     A+FVector2D(0,.75f*R),1.84f*R,.35f*R,Accent);
    MenuFrame(Info.X-InfoWidth*.5f,Info.Y-R,InfoWidth,2*R,Ink,Bronze);
    const FString Equipped=bAssignedSkill?AbilityName(Assigned):FString(TEXT("No skill assigned"));
    const TCHAR* Hint=Dragging
     ? (CanDrop?(OverSword?TEXT("Release to assign"):TEXT("Drop on Skill")):TEXT("Ability locked"))
     : (bAssignedSkill?TEXT("Tap Skill to clear"):TEXT("Drag onto Skill"));
    ActionLabel(Equipped,Info-FVector2D(0,R*.31f),InfoWidth*.92f,R*.49f,FLinearColor::White);
    ActionLabel(Hint,Info+FVector2D(0,R*.31f),InfoWidth*.92f,R*.43f,Accent);
    if(Dragging)
    {
     const FVector2D Badge=Layout.SkillDragBadge(Point),Size2D=Layout.SkillDragBadgeSize();
     const int32 Gate=CryptSkills::Gates[SwordSlot::validTier(DragTier)?DragTier:0];
     const FString Label=CanDrop?AbilityName(Candidate):FString::Printf(TEXT("Unlock at rank %d"),Gate);
     MenuFrame(Badge.X-Size2D.X*.5f,Badge.Y-Size2D.Y*.5f,Size2D.X,Size2D.Y,Ink,Accent);
     Icon(EIcon::Sword,Badge-FVector2D((Size2D.X-Size2D.Y)*.5f,0),Size2D.Y*.43f,Accent);
     ActionLabel(Label,Badge+FVector2D(Size2D.Y*.45f,0),Size2D.X-1.25f*Size2D.Y,Size2D.Y*.67f,Accent);
    }
    return;
   }
   GearControl(Layout.SkillsTab(),Hero->IsSkillTrial()?FString(TEXT("Skill test")):
    Hero->SkillPoints()>0?FString::Printf(TEXT("Skills +%d"),Hero->SkillPoints()):FString(TEXT("Skills")),Hero->IsSkillTrial() || Hero->SkillPoints()>0);
   if(Hero->bAudioSettings)
   {
    const TCHAR* Labels[]={TEXT("Master"),TEXT("Music"),TEXT("Battle music"),TEXT("Footsteps"),TEXT("Combat effects"),TEXT("Swimming")};
    for(int32 I=0;I<6;++I) {
     const FVector2D P=Layout.AudioRow(I); const float V=Hero->GetAudioSetting(I); const float X=Layout.InSatchel(.46f,0).X; const float Width=Layout.SatchelSize.X*.41f;
     DrawText(Labels[I],Gold,Layout.InSatchel(.10f,0).X,P.Y-8*S,nullptr,.90f*S,false);
     MenuFrame(X,P.Y-7*S,Width,14*S,Ink,Bronze); DrawRect(Gold,X,P.Y-5*S,Width*V,10*S);
     DrawText(FString::Printf(TEXT("%d%%"),FMath::RoundToInt(V*100)),FLinearColor::White,X+Width*.5f-12*S,P.Y-9*S,nullptr,.85f*S,false);
    }
   }
   else if(Hero->bGearPage)
   {
    const FVector2D Top=Layout.InSatchel(.09f,.32f);
    const FVector2D Bottom=Layout.InSatchel(.91f,.84f);
    MenuFrame(Top.X,Top.Y,Bottom.X-Top.X,Bottom.Y-Top.Y,Ink,Bronze);
    DrawText(Hero->GetEquippedGear(),Gold,Top.X+10*S,Top.Y+8*S,nullptr,.80f*S,false);
    if(Hero->MerchantId==INDEX_NONE && HeroClasses::valid(Hero->HeroClassId))
    {
     const auto& HeroType=HeroClasses::get(Hero->HeroClassId);
     ActionLabel(FString(UTF8_TO_TCHAR(HeroType.name))+TEXT("   /   ")+UTF8_TO_TCHAR(HeroType.perk),
                 Layout.InSatchel(.5f,.47f),Layout.SatchelSize.X*.74f,Layout.SatchelSize.Y*.053f,Gold);
    }
    if(Hero->MerchantId!=INDEX_NONE)
    {
     const FVector2D Stock=Layout.InSatchel(.13f,.40f);
     DrawText(Hero->GetMerchantStock(),FLinearColor::White,Stock.X,Stock.Y,nullptr,.87f*S,false);
     GearControl(Layout.InSatchel(.59f,.51f),TEXT("Next stock"));
     GearControl(Layout.InSatchel(.79f,.51f),TEXT("Buy"));
    }
    TArray<FString> ItemLines;
    Hero->GetGearSelection().ParseIntoArrayLines(ItemLines);
    const FVector2D Gear=Layout.InSatchel(.13f,.565f);
    for(int32 I=0;I<ItemLines.Num();++I)
     DrawText(ItemLines[I],FLinearColor::White,Gear.X,Gear.Y+15*S*I,nullptr,.86f*S,false);
    GearControl(Layout.GearButton(0),TEXT("Previous"));
    GearControl(Layout.GearButton(1),TEXT("Next"));
    GearControl(Layout.GearButton(2),Hero->GetGearAction(),true);
    if(Hero->MerchantId!=INDEX_NONE) GearControl(Layout.GearButton(3),TEXT("Sell"));
    GearControl(Layout.InSatchel(.19f,.79f),Hero->EquippedWeapon==ECryptWeapon::Bow?TEXT("Unequip bow"):TEXT("Equip bow"),Hero->EquippedWeapon==ECryptWeapon::Bow);
    GearControl(Layout.InSatchel(.39f,.79f),Hero->GetArrowLabel());
    if(Hero->MerchantId!=INDEX_NONE) { GearControl(Layout.InSatchel(.59f,.79f),TEXT("Bomb 10g")); GearControl(Layout.InSatchel(.79f,.79f),TEXT("Buy arrows")); }
    else GearControl(Layout.InSatchel(.59f,.79f),Hero->IsTorchEquipped()?TEXT("Store torch"):TEXT("Equip torch"),Hero->IsTorchEquipped());
   }
   else if(Hero->bSatchelJournal)
   {
    const FVector2D Top=Layout.InSatchel(.12f,.29f);
    const FVector2D Bottom=Layout.InSatchel(.88f,.78f);
    MenuFrame(Top.X,Top.Y,Bottom.X-Top.X,Bottom.Y-Top.Y,FLinearColor(.24f,.15f,.085f),Gold);
    DrawText(TEXT("Field journal"),Gold,Top.X+13*S,Top.Y+9*S,nullptr,1.35f*S,false);
    TArray<FString> Entries;
    Hero->GetQuestJournal().ParseIntoArrayLines(Entries);
    const float JournalScale=FMath::Min(.95f*S,float(Bottom.X-Top.X)/400.f);
    for(int32 Index=0;Index<Entries.Num();++Index)
     DrawText(Entries[Index],FLinearColor::White,Top.X+13*S,Top.Y+(40+19*Index)*S,nullptr,JournalScale,false);
    Sprite(2,Layout.SupplyPocket(0),FVector2D(1.9f*Layout.ItemRadius));
   }
   else
   {
    const float R=Layout.ItemRadius;
    const int32 WeaponSprites[]={INDEX_NONE,5,6,7};
    for(int32 Index=0;Index<4;++Index)
    {
     const FVector2D Point=Layout.WeaponPocket(Index);
     const auto Weapon=static_cast<ECryptWeapon>(Index);
     Pocket(Point,Hero->EquippedWeapon==Weapon);
     if(!Hero->OwnsWeapon(Weapon)) continue;
     if(WeaponSprites[Index]!=INDEX_NONE && SatchelTexture)
      Sprite(WeaponSprites[Index],Point,FVector2D(1.96f*R));
     else Icon(WeaponIcon(Weapon),Point,.59f*R,Gold);
    }
    const int32 SupplySprites[]={2,9,8,10,11};
    const int32 Counts[]={1,1,Hero->GetPackedObjectiveCount(1),Hero->GetPackedObjectiveCount(2),Hero->GetPackedObjectiveCount(4)};
    for(int32 Index=0;Index<5;++Index)
    {
     if(Counts[Index]<=0) continue;
     const FVector2D Point=Layout.SupplyPocket(Index);
     Pocket(Point,false);
     Sprite(SupplySprites[Index],Point,FVector2D(1.96f*R));
     if(Index==1) CountBadge(Point,Hero->TreasureCount);
     if(Index==2) CountBadge(Point,Counts[Index]);
    }
   }

   if(!Hero->bAudioSettings && !Hero->bSatchelJournal && !Hero->bGearPage)
   {
    for(bool bThrow:{false,true})
    {
     const FVector2D BombPoint=Layout.BombCenter(bThrow),BombBounds=Layout.BombSize();
     MenuFrame(BombPoint.X-.5*BombBounds.X,BombPoint.Y-.5*BombBounds.Y,BombBounds.X,BombBounds.Y,Ink,Bronze);
     Icon(EIcon::Bomb,BombPoint-FVector2D(BombBounds.X*.375,0),FMath::Min(BombBounds.Y*.29,BombBounds.X*.09),Gold);
     ActionLabel(FString::Printf(TEXT("%s (%d)"),bThrow?TEXT("Throw"):TEXT("Place"),Hero->BombCount),
      BombPoint+FVector2D(.10*BombBounds.X,0),BombBounds.X*.73,BombBounds.Y*.62,Hero->BombCount?Gold:Bronze);
    }
    const FVector2D Relic=Layout.InSatchel(.17f,.30f);
    DrawText(Hero->GetRelicSummary(),Gold,Relic.X,Relic.Y,nullptr,.87f*S,false);
   }
   const auto Utility=[&](FVector2D Point,EIcon Shape)
   {
    const float R=Layout.UtilityRadius;
    MenuFrame(Point.X-R,Point.Y-R,2*R,2*R,Ink,Bronze);
    Icon(Shape,Point,.52f*R,Gold);
   };
   if(Hero->bGearPage && Hero->HasHerbShop() && !Hero->bAudioSettings && !Hero->bSatchelJournal)
    DrawBookShortcut(*Hero,W,H);
   GearControl(Layout.SettingsTab(),Hero->bAudioSettings?TEXT("Back"):TEXT("Settings"),Hero->bAudioSettings);
   GearControl(Layout.GearTab(),Hero->bGearPage?TEXT("Bag"):TEXT("Loot & gear"),Hero->bGearPage);
   Utility(Layout.Save,EIcon::Save);
   Utility(Layout.Restore,EIcon::Restore);
   const FString& Message=Hero->InspectedItem.IsEmpty()?Hero->SaveStatus:Hero->InspectedItem;
   if(!Message.IsEmpty())
   {
    ActionLabel(Message,Layout.InSatchel(.5f,.95f),.50f*Layout.SatchelSize.X,.064f*Layout.SatchelSize.Y,Gold);
   }
  }
  if(Hero->ShowsInnList())
  {
   // Paint on top of the opening animation. Every named destination is
   // available directly from the bag, gear, journal and audio pages.
   static_assert(FCryptHudLayout::InnCount==Frontier::Count+1);
   const auto PanelAt=Layout.InnPanelOrigin(),PanelSize=Layout.InnPanelSize();
   const float PW=PanelSize.X,PH=PanelSize.Y;
   const FLinearColor DeepBlue(.015f,.041f,.064f,.995f),Trim(.81f,.57f,.24f);
   MenuFrame(PanelAt.X,PanelAt.Y,PW,PH,DeepBlue,Trim);
   UFont* InnFont=GEngine?GEngine->GetMediumFont():nullptr;
   const auto InnLabel=[&](const FString& Text,FVector2D At,float MaxW,float MaxH,FLinearColor Tint)
   {
    float TW=0,TH=0;
    GetTextSize(Text,TW,TH,InnFont,1.f);
    const float Fit=FMath::Min(MaxW/FMath::Max(TW,1.f),MaxH/FMath::Max(TH,1.f));
    DrawText(Text,Tint,At.X-TW*Fit*.5,At.Y-TH*Fit*.5,InnFont,Fit,false);
   };
   InnLabel(TEXT("INN TELEPORTS"),PanelAt+FVector2D(.5*PW,.055*PH),.86f*PW,.056f*PH,Gold);
   InnLabel(TEXT("Tap an inn to travel"),PanelAt+FVector2D(.5*PW,.108*PH),.87f*PW,.033f*PH,FLinearColor::White);
   for(int32 I=0;I<FCryptHudLayout::InnCount;++I)
   {
    const auto P=Layout.InnRow(I),Extent=Layout.InnRowSize(I);
    const float RowW=Extent.X,RowH=Extent.Y;
    const FVector2D TL=P-Extent*.5;
    const FLinearColor Fill=I?FLinearColor(.039f,.091f,.118f):FLinearColor(.145f,.073f,.032f);
    MenuFrame(TL.X,TL.Y,RowW,RowH,Fill,I?Bronze:Gold);
    const auto Caption=P-FVector2D(.039*RowW,0);
    if(I==0)
    {
     InnLabel(TEXT("The Stag Inn"),Caption-FVector2D(0,.157*RowH),.79f*RowW,.43f*RowH,Gold);
     InnLabel(TEXT("Ravenshollow"),Caption+FVector2D(0,.245*RowH),.79f*RowW,.31f*RowH,FLinearColor::White);
    }
    else
    {
     const FString Destination=FString(UTF8_TO_TCHAR(Frontier::Towns[I-1].name))+TEXT(" Inn");
     InnLabel(Destination,Caption,.815f*RowW,.48f*RowH,FLinearColor::White);
    }
    const float Tip=FMath::Min(.032f*RowW,.158f*RowH);
    for(int32 Sign:{-1,1})
     Stroke(P+FVector2D(RowW*.433-Tip,Sign*Tip),P+FVector2D(RowW*.433,0.),Gold,2.f);
   }
  }
  if(Hero->bInventoryOpen) return;
 }

 if(!bExpandedMap && !Hero->bInventoryOpen && !Hero->IsBowAiming() && !Hero->IsSeated() && !Hero->IsRiding())
  DrawBookShortcut(*Hero,W,H);
 const auto& Log=Hero->GetEventLog();
 const int32 Offset=Hero->GetLogOffset();
 const FVector2D LogAt=Layout.LogOrigin;
 Frame(LogAt.X,LogAt.Y,Layout.LogSize.X,Layout.LogSize.Y,Ink,Bronze);
 DrawText(TEXT("Adventure log"),Gold,LogAt.X+9*S,LogAt.Y+6*S,nullptr,.9f*S,false);
 const auto Scroller=[&](FVector2D Point,bool bUp,bool bActive)
 {
  const FLinearColor Color=bActive?Gold:Bronze;
  Frame(Point.X-11*S,Point.Y-9*S,22*S,18*S,Ink,Color);
  const float Sign=bUp?-1.f:1.f;
  Stroke(Point+FVector2D(-4,Sign*-2)*S,Point+FVector2D(0,Sign*3)*S,Color);
  Stroke(Point+FVector2D(4,Sign*-2)*S,Point+FVector2D(0,Sign*3)*S,Color);
 };
 Scroller(Layout.LogOlder,true,Offset<FMath::Max(0,Log.Num()-3));
 Scroller(Layout.LogNewer,false,Offset>0);
 const int32 LogEnd=Log.Num()-Offset;
 const int32 LogStart=FMath::Max(0,LogEnd-3);
 for(int32 I=LogStart;I<LogEnd;++I)
 {
  FString Line=Log[I];
  float TextWidth=0,TextHeight=0;
  GetTextSize(Line,TextWidth,TextHeight,nullptr,.85f*S);
  if(TextWidth>Layout.LogSize.X-18*S)
  {
   const int32 Limit=FMath::Max(1,FMath::FloorToInt(Line.Len()*(Layout.LogSize.X-30*S)/TextWidth));
   Line=Line.Left(Limit)+TEXT("...");
  }
  DrawText(Line,FLinearColor::White,LogAt.X+9*S,LogAt.Y+(30+20*(I-LogStart))*S,nullptr,.85f*S,false);
 }

 if(const auto* Enemy=Hero->GetCombatEnemy())
 {
  const float Width=FMath::Min(270.f*S,W*.25f);
  const float X=(W-Width)*.5f,Y=H*.155f;
  const float Progress=FMath::Clamp(Enemy->GetRemainingHealth()/Enemy->Stats().Health,0.f,1.f);
  Frame(X,Y,Width,30*S,Ink,Enemy->IsBoss()?Gold:Bronze);
  DrawRect(FLinearColor(.67f,.16f,.12f),X+3*S,Y+20*S,(Width-6*S)*Progress,6*S);
  DrawText(FString::Printf(TEXT("%s%s  %d / %d"),Enemy->IsBoss()?TEXT("Boss: "):TEXT(""),
    Enemy->Stats().Name,FMath::CeilToInt(Enemy->GetRemainingHealth()),FMath::CeilToInt(Enemy->Stats().Health)),
   FLinearColor::White,X+7*S,Y+3*S,nullptr,.91f*S,false);
 }

 if(Hero->GetInnStay().booked()) DrawInn(*Hero,W,H);
 const FString Nearby=Hero->GetInteractionLabel();
 if(!Nearby.IsEmpty())
 {
  using HorseChoice=StableTrade::Action;
  const HorseChoice HorsePrompt=Hero->HorseAction();
  if(HorsePrompt==HorseChoice::None)
  {
   Button(Layout.Interact,EIcon::Talk,bPadHints?TEXT("X  INTERACT"):TEXT("INTERACT"));
   DrawText(Nearby,Gold,38*S,Layout.Interact.Y+Layout.Radius+6*S,nullptr,1.05f*S,false);
  }
  else
  {
   const TCHAR* Verb=HorsePrompt==HorseChoice::Offer?TEXT("BUY HORSE"):
    HorsePrompt==HorseChoice::Confirm?TEXT("CONFIRM"):
    HorsePrompt==HorseChoice::Mount?TEXT("MOUNT"):
    HorsePrompt==HorseChoice::Dismount?TEXT("DISMOUNT"):
    HorsePrompt==HorseChoice::Collect?TEXT("COLLECT"):TEXT("STABLES");
   const auto P=Layout.Interact;
   const float R=Layout.Radius;
   const auto Rim=HorsePrompt==HorseChoice::Confirm?ReturnGreen:HorsePrompt==HorseChoice::Short?Bronze:Gold;
   Frame(P.X-R,P.Y-R,2*R,2*R,Ink,Rim);
   // Open horseshoe with heel caps, within the standard interaction hit box.
   const auto Shoe=[&](double A){return P+FVector2D(.48*std::sin(A),.55*std::cos(A)-.23)*R;};
   for(int32 I=-6;I<6;++I)Stroke(Shoe(I*.39),Shoe((I+1)*.39),Rim,.155f*R/S);
   for(double Side:{-1.,1.})
   {
    const auto Heel=Shoe(2.34*Side);
    DrawRect(Rim,Heel.X-.14*R,Heel.Y-.076*R,.28*R,.15*R);
   }
   ActionLabel(bPadHints?FString(TEXT("X  "))+Verb:FString(Verb),P+FVector2D(0,.69*R),1.83f*R,.41f*R,FLinearColor::White);
   const float DetailWidth=FMath::Min(340.f*S,.37f*W);
   const auto Mid=P+FVector2D(1.14*R+.5*DetailWidth,0);
   DrawRect(Ink,Mid.X-.5*DetailWidth,Mid.Y-.36*R,DetailWidth,.72*R);
   ActionLabel(Nearby,Mid,DetailWidth-.22f*R,.5f*R,Rim);
  }
 }

 TArray<FString> Entries;
 Hero->GetQuestJournal().ParseIntoArrayLines(Entries);
 for(int32 Index=0;Index<Entries.Num();++Index)
  DrawText(Entries[Index],FLinearColor::White,30*S,(Hero->EquippedWeapon==ECryptWeapon::Bow?95+20*Index:78+20*Index)*S,nullptr,1.0f*S,false);

 if(!Hero->Dialogue.IsEmpty())
 {
  TArray<FString> Words;
  Hero->Dialogue.ParseIntoArrayWS(Words);
  TArray<FString> Lines;
  FString Line;
  for(const FString& Word : Words)
  {
   const FString Candidate=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
   float Width=0,Height=0;
   GetTextSize(Candidate,Width,Height,nullptr,1.25f*S);
   if(!Line.IsEmpty() && Width>W*.50f)
   {
    Lines.Add(Line);
    Line=Word;
   }
   else Line=Candidate;
  }
  Lines.Add(Line);
  const float Top=H*.72f-(Lines.Num()-1)*20*S;
  DrawRect(Panel,W*.23f,Top-11*S,W*.54f,(Lines.Num()*20+22)*S);
  for(int32 Index=0;Index<Lines.Num();++Index)
   DrawText(Lines[Index],Gold,W*.25f,Top+Index*20*S,nullptr,1.25f*S,false);
 }
}
