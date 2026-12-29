#pragma once
#include "FrontierPlan.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace Frontier
{
// Reuse the ground samples and triangle diagonals so foam follows the
// actual shore, including island stacks and every pier. A dry tile creates
// no water component. No water collision or per-frame mesh uploads.
inline void AddSeaReach(AActor* Owner,const TArray<FVector>& Bed,const TArray<int32>& Faces,UMaterialInterface* Ocean)
{
 if(!Ocean || !Bed.ContainsByPredicate([](const FVector& P){return P.Z<Sea+30.;})) return;
 static_assert(Tile==25600 && Step==400,"Open-sea wavelength and texture units use the 256 metre grid");
 TArray<FVector> V,N;
 TArray<FVector2D> UV;
 TArray<FLinearColor> Masks;
 V.Reserve(Bed.Num()); N.Reserve(Bed.Num()); UV.Reserve(Bed.Num()); Masks.Reserve(Bed.Num());
 for(const FVector& P:Bed)
 {
  V.Emplace(P.X,P.Y,Sea);
  N.Add(FVector::UpVector);
  // Local coordinates keep half-precision texture sampling usable even
  // forty kilometres out. Adjacent tiles differ by one complete period.
  UV.Emplace(P.X/Tile-.5,P.Y/Tile-.5);
  const double Depth=Sea-P.Z;
  Masks.Emplace(0.f,float(std::clamp((Depth+400.)/2200.,0.,1.)),
                    float(std::clamp((Depth+225.)/600.,0.,1.)),1.f);
 }
 auto* Water=NewObject<UProceduralMeshComponent>(Owner);
 Owner->AddInstanceComponent(Water);
 Water->SetupAttachment(Owner->GetRootComponent());
 Water->SetMobility(EComponentMobility::Static);
 Water->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Water->SetCanEverAffectNavigation(false);
 Water->SetCastShadow(false);
 Water->SetTranslucentSortPriority(-1);
 Water->RegisterComponent();
 Water->CreateMeshSection_LinearColor(0,V,Faces,N,UV,Masks,{},false);
 Water->SetMaterial(0,Ocean);
}

// Clip the mesh to the streamed tile. Sampling the same global grid on
// both sides of every edge keeps the surface and flow continuous.
inline void AddRiverReach(AActor* Owner,FVector Origin,UMaterialInterface* Water,UMaterialInterface* Whitewater)
{
 if(!Water || Origin.Y+Tile<0. || Origin.X>SpringX+9800. || Origin.X+Tile<LandSouth) return;
 constexpr int Side=Tile/200;
 TArray<FVector> V,N;
 TArray<FVector2D> UV;
 TArray<FLinearColor> Masks;
 TArray<int32> Still,Rapids;
 // Two rows of indices shared between adjacent quads.
 int32 Indices[2][Side+1];
 for(int32 i=0;i<=Side;++i) Indices[0][i]=INDEX_NONE;
 for(int32 x=0;x<Side;++x)
 {
  const double wx=Origin.X+x*200.;
  const double middle=RiverY(std::min(SpringX,wx));
  int32* current=Indices[x%2];
  int32* next=Indices[1-x%2];
  for(int32 i=0;i<=Side;++i) next[i]=INDEX_NONE;
  if(wx<LandSouth || middle<Origin.Y-28000. || middle>Origin.Y+Tile+28000.) continue;
  // Below the lowest falls the sea mesh already occupies the channel.
  if(RiverLevel(wx+200.)<=Sea) continue;
  const bool cascade=RiverLevel(wx+500.)>RiverLevel(wx-300.)+1.;
  auto& faces=cascade?Rapids:Still;
  for(int32 y=0;y<Side;++y)
  {
   const Point mid{wx+100.,Origin.Y+y*200.+100.};
   if(ChannelDistance(mid)>WaterWidth(mid)+820.) continue;
   const auto add=[&](int32* row,int32 i,int32 j)
   {
    if(row[j]!=INDEX_NONE) return row[j];
    const Point p{Origin.X+i*200.,Origin.Y+j*200.};
    const double h=RiverLevel(p.x),width=WaterWidth(p);
    const double grade=(RiverLevel(p.x+100.)-RiverLevel(p.x-100.))/200.;
    // Map by distance instead of stretching the channel to a single UV.
    // On every tile the signed, centred 8 m UVs wrap by exactly 32.
    const double u=(j*200.-Tile*.5)/800.,v=(Tile*.5-i*200.)/800.;
    // The last reach joins the ocean plane. A small bias avoids z fighting.
    row[j]=V.Emplace(i*200.,j*200.,h+2.);
    N.Add(FVector(-grade,0,1).GetSafeNormal());
    UV.Emplace(u,v);
    const double deep=1.-Smooth(width-650.,width+120.,ChannelDistance(p));
    const double turbulence=Smooth(0.,.06,(RiverLevel(p.x+2400.)-h)/2400.);
    Masks.Emplace(float(turbulence),float(deep),0.f,1.f);
    return row[j];
   };
   const int32 a=add(current,x,y),b=add(next,x+1,y),c=add(current,x,y+1),d=add(next,x+1,y+1);
   faces.Append({a,c,b,b,c,d});
  }
 }
 if(V.IsEmpty()) return;
 auto* sheet=NewObject<UProceduralMeshComponent>(Owner);
 Owner->AddInstanceComponent(sheet);
 sheet->SetupAttachment(Owner->GetRootComponent());
 sheet->SetMobility(EComponentMobility::Static);
 sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 sheet->SetCanEverAffectNavigation(false);
 sheet->SetCastShadow(false);
 sheet->RegisterComponent();
 if(!Still.IsEmpty())
 {
  sheet->CreateMeshSection_LinearColor(0,V,Still,N,UV,Masks,{},false);
  sheet->SetMaterial(0,Water);
 }
 if(!Rapids.IsEmpty())
 {
  sheet->CreateMeshSection_LinearColor(1,V,Rapids,N,UV,Masks,{},false);
  sheet->SetMaterial(1,Whitewater?Whitewater:Water);
 }
}

inline void SpanRiver(UWorld* World,UMaterialInterface* Stone,UMaterialInterface* Paving)
{
 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 if(!cube) return;
 for(const auto& bridge:RiverBridges())
 {
  auto* owner=World->SpawnActor<AActor>();
  if(!owner) continue;
  auto* root=NewObject<USceneComponent>(owner);
  owner->AddInstanceComponent(root);
  owner->SetRootComponent(root);
  root->SetMobility(EComponentMobility::Static);
  root->SetRelativeLocation(FVector(bridge.center.x,bridge.center.y,RiverLevel(bridge.center.x)+230.));
  root->SetRelativeRotation(FVector(bridge.axis.x,bridge.axis.y,0.).Rotation());
  root->RegisterComponent();
  using Parts=UInstancedStaticMeshComponent;
  const auto batch=[&](UMaterialInterface* finish,bool solid)
  {
   auto* group=NewObject<Parts>(owner);
   owner->AddInstanceComponent(group);
   group->SetupAttachment(root);
   group->SetMobility(EComponentMobility::Static);
   group->SetStaticMesh(cube);
   if(finish) group->SetMaterial(0,finish);
   group->SetCanEverAffectNavigation(false);
   group->SetCollisionProfileName(solid?TEXT("BlockAll"):TEXT("NoCollision"));
   group->SetCullDistances(48000,61000);
   return group;
  };
  auto* deck=batch(Paving,true);
  auto* parapet=batch(Stone,true);
  auto* arch=batch(Stone,false);
  const auto block=[](Parts* group,FVector pos,FVector size,double pitch=0.)
  {
   group->AddInstance(FTransform(FRotator(pitch,0.,0.),pos,size/100.));
  };
  // One collision surface with no joints to catch a capsule or dodge.
  block(deck,{0,0,-28.},{6400.,1110.,56.});
  for(double side:{-1.,1.})
  {
   const double y=side*523.;
   block(parapet,{0,y,42.},{6390.,62.,88.});
   for(int i=-15;i<=15;++i)
    block(arch,{i*206.,y,92.},{203.,76.,16.});
   for(int i=-4;i<=4;++i)
   {
    const double x=i*775.;
    block(parapet,{x,y,67.},{101.,100.,134.});
    block(arch,{x,y,139.},{118.,114.,16.});
   }
  }
  // Three shallow segmental arches. The river channel stays open below.
  for(double x:{-2475.,-825.,825.,2475.})
   block(parapet,{x,0,-357.},{181.,1080.,608.});
  for(double center:{-1650.,0.,1650.})
   for(int i=-10;i<=10;++i)
   {
    const double t=i*.08;
    const double x=972.*std::sin(t),z=972.*(std::cos(t)-1.);
    block(arch,{center+x,0.,z-95.},{87.,1100.,86.},-t*57.295779513);
    block(arch,{center+x,0.,z*.5-68.},{87.,976.,35.-z});
   }
  deck->RegisterComponent();
  parapet->RegisterComponent();
  arch->RegisterComponent();
 }
}
}
