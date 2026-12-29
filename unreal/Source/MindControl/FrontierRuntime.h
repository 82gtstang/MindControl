#pragma once
#include "FrontierTowns.h"
#include "FrontierRiver.h"
#include "FrontierScenery.h"
#include "FrontierCastles.h"
#include "ProceduralMeshComponent.h"

// Owned by the game mode. The campaign terrain stays in memory; the large
// exterior uses a bounded working set, irrespective of the journey length.
struct FFrontierStream
{
 struct FPatch
 {
  TWeakObjectPtr<AActor> Owner;
  bool bPlanted=false;
 };
 static constexpr int32 Radius=3;
 UWorld* World;
 TWeakObjectPtr<UMaterialInterface> Soil,Stone,Paving,Water,Falls,Ocean;
 TMap<FIntPoint,FPatch> Patches;
 bool Built[Frontier::Count]{};
 bool Forts[2]{};
 TArray<int32> Indices;

 FFrontierStream(UWorld* InWorld,UMaterialInterface* InSoil,UMaterialInterface* InStone,UMaterialInterface* InPaving,
                 UMaterialInterface* InWater,UMaterialInterface* InFalls,UMaterialInterface* InOcean)
  : World(InWorld),Soil(InSoil),Stone(InStone),Paving(InPaving),Water(InWater),Falls(InFalls),Ocean(InOcean)
 {
  constexpr int32 N=Frontier::Cells;
  Indices.Reserve(6*N*N);
  for(int32 Y=0;Y<N;++Y)
   for(int32 X=0;X<N;++X)
   {
    const int32 A=Y*(N+1)+X,B=A+1,C=A+N+1,D=C+1;
    Indices.Append({A,C,B,B,C,D});
   }
 }

 AActor* CreateTile(FIntPoint Cell,bool bImmediate) const
 {
  using namespace Frontier;
  auto* Owner=World->SpawnActor<AActor>();
  if(!Owner) return nullptr;
  auto* Surface=NewObject<UProceduralMeshComponent>(Owner,TEXT("GroundSurface"));
  Owner->AddInstanceComponent(Surface);
  Owner->SetRootComponent(Surface);
  Surface->SetMobility(EComponentMobility::Static);
  const FVector Origin(Cell.X*Tile,Cell.Y*Tile,0.);
  Surface->SetRelativeLocation(Origin);
  Surface->SetCollisionProfileName(TEXT("BlockAll"));
  Surface->SetCanEverAffectNavigation(false);
  Surface->SetCastShadow(false);
  Surface->bUseComplexAsSimpleCollision=true;
  Surface->bUseAsyncCooking=!bImmediate;
  Surface->RegisterComponent();

  // Sample a one-vertex border, so neighbouring tiles have exactly the
  // same heights, tangent frames and masks, including at negative origins.
  constexpr int32 Side=Cells+1,Stride=Side+2;
  TArray<double> Heights;
  Heights.Reserve(Stride*Stride);
  for(int32 Y=-1;Y<=Side;++Y)
   for(int32 X=-1;X<=Side;++X)
    Heights.Add(Elevation({Origin.X+X*Step,Origin.Y+Y*Step}));
  TArray<FVector> Vertices,Normals;
  TArray<FVector2D> UV;
  TArray<FLinearColor> Colors;
  TArray<FProcMeshTangent> Tangents;
  Vertices.Reserve(Side*Side);
  Normals.Reserve(Side*Side);
  UV.Reserve(Side*Side);
  Colors.Reserve(Side*Side);
  Tangents.Reserve(Side*Side);
  for(int32 Y=0;Y<Side;++Y)
   for(int32 X=0;X<Side;++X)
   {
    const int32 I=(Y+1)*Stride+X+1;
    const double Z=Heights[I];
    const double Dx=(Heights[I+1]-Heights[I-1])/(2.*Step);
    const double Dy=(Heights[I+Stride]-Heights[I-Stride])/(2.*Step);
    const Point P{Origin.X+X*Step,Origin.Y+Y*Step};
    Vertices.Emplace(X*Step,Y*Step,Z);
    Normals.Add(FVector(-Dx,-Dy,1.).GetSafeNormal());
    Tangents.Emplace(FVector(1.,0.,Dx).GetSafeNormal(),false);
    UV.Emplace((X*Step-Tile/2)*.01,(Y*Step-Tile/2)*.01);
    const double Bank=P.y>0.?1.-Smooth(0.,590.,std::abs(ChannelDistance(P)-WaterWidth(P))):0.;
    const double Rock=Smooth(.20,.50,std::sqrt(Dx*Dx+Dy*Dy));
    const double Frost=Z>9150.?Snow(P,Z):0.;
    Colors.Emplace(float(TrailCoverage(P)),float(std::max(Bank,1.-Smooth(Sea+45.,Sea+410.,Z))),
                   float(Woodland(P)),float(Mix(.46*Rock,1.,Frost)));
   }
  Surface->CreateMeshSection_LinearColor(0,Vertices,Indices,Normals,UV,Colors,Tangents,true);
  if(Soil.IsValid()) Surface->SetMaterial(0,Soil.Get());
  AddSeaReach(Owner,Vertices,Indices,Ocean.Get());
  AddRiverReach(Owner,Origin,Water.Get(),Falls.Get());
  return Owner;
 }

 void Plant(AActor* Owner,FIntPoint Cell) const
 {
  using namespace Frontier;
  using Group=UHierarchicalInstancedStaticMeshComponent;
  Group* Trees[Ford::Trees]{};
  Group* Bushes[Ford::Shrubs]{};
  Group* Trunks=nullptr;
  TArray<Group*> Groups;
  const auto Batch=[&](UStaticMesh* Model,int32 Range,bool bSolid=false)->Group*
  {
   if(!Model) return nullptr;
   auto* Part=NewObject<Group>(Owner);
   Owner->AddInstanceComponent(Part);
   Part->SetupAttachment(Owner->GetRootComponent());
   Part->SetMobility(EComponentMobility::Static);
   Part->SetStaticMesh(Model);
   Part->SetCanEverAffectNavigation(false);
   Part->SetCollisionProfileName(bSolid?TEXT("BlockAll"):TEXT("NoCollision"));
   Part->SetVisibility(!bSolid);
   Part->SetCastShadow(!bSolid && Range>6000);
   Part->SetCullDistances(Range*4/5,Range);
   Part->bAutoRebuildTreeOnInstanceChanges=false;
   Groups.Add(Part);
   return Part;
  };
  const FVector Origin=Owner->GetActorLocation();
  FRandomStream Seed((Cell.X+64)*8191+(Cell.Y+64)*31337);
  auto* Surface=CastChecked<UProceduralMeshComponent>(Owner->GetRootComponent());
  const auto* Section=Surface->GetProcMeshSection(0);
  if(!Section) return;
  // Barycentric height on the two actual triangles, even on a steep bank.
  const auto Floor=[&](double X,double Y)
  {
   const int32 U=int32(X/Step),V=int32(Y/Step),A=V*(Cells+1)+U;
   const double S=X/Step-U,T=Y/Step-V;
   const auto& Mesh=Section->ProcVertexBuffer;
   const double B=Mesh[A+1].Position.Z,C=Mesh[A+Cells+1].Position.Z;
   return S+T<1. ? Mesh[A].Position.Z*(1.-S-T)+B*S+C*T
                 : Mesh[A+Cells+2].Position.Z*(S+T-1.)+B*(1.-T)+C*(1.-S);
  };
  const Country::Plan Scenery(Cell.X,Cell.Y);
  DressCountry(Owner,Cell,Stone.Get(),Scenery);
  constexpr int Grid=15;
  for(int32 Row=0;Row<Grid;++Row)
   for(int32 Column=0;Column<Grid;++Column)
   {
    const double X=(Column+Seed.FRandRange(.16f,.84f))*Tile/Grid;
    const double Y=(Row+Seed.FRandRange(.16f,.84f))*Tile/Grid;
    const Point P{Origin.X+X,Origin.Y+Y};
    const double Z=Floor(X,Y);
    if(Z<Sea+175. || Z>11500. || TrailDistance(P)<1020. || TownRange(P)<TownRadius+400. ||
       CastleRange(P)<12500. || (P.y>0. && ChannelDistance(P)<WaterWidth(P)+840.) || Scenery.Reserve(P)) continue;
    if(Span(P,Isles[BeaconIsle].center)<1450. || Span(P,CapeLight())<1450.) continue;
    const bool bIsland=CoastDistance(P)>7000.;
    if(bIsland)
    {
     bool bClear=false;
     for(const auto& Island:Isles)
      if(Span(P,Island.center)<Island.radius && std::abs(P.x-Island.center.x)>830.)
       bClear=true;
     if(!bClear) continue;
    }
    else if(Seed.FRand()>.13+.75*Woodland(P)) continue;
    const int32 Kind=Z<Sea+425.?int32(Ford::Willow):Z>1880.?int32(Ford::Spruce):Seed.RandRange(1,Ford::Trees-1);
    if(!Trees[Kind]) Trees[Kind]=Batch(Ford::Canopy(Kind),14200);
    if(!Trees[Kind]) continue;
    const double Scale=Seed.FRandRange(.69f,1.15f);
    const FVector Foot(X,Y,Z-9.);
    Trees[Kind]->AddInstance(FTransform(FRotator(0,Seed.FRandRange(0.f,360.f),0),Foot,FVector(Scale)));
    if(!Trunks) Trunks=Batch(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),14200,true);
    if(Trunks) Trunks->AddInstance(FTransform(FRotator::ZeroRotator,Foot+FVector(0,0,125.*Scale),
                                             FVector(.40,.40,2.7)*Scale));
    const auto Planting=Ford::Companion({P.x,P.y},Kind);
    const double SX=Planting.foot.x-Origin.X,SY=Planting.foot.y-Origin.Y;
    if(SX<0. || SX>=Tile || SY<0. || SY>=Tile || Floor(SX,SY)<Sea+55.) continue;
    auto*& Shrub=Bushes[Planting.kind];
    if(!Shrub) Shrub=Batch(Ford::Bush(Planting.kind),4800);
    if(Shrub) Shrub->AddInstance(FTransform(FRotator(0,Planting.yaw,0),
                  FVector(SX,SY,Floor(SX,SY)-4.),FVector(Planting.scale)));
   }
  for(auto* Part:Groups)
  {
   Part->RegisterComponent();
   Part->bAutoRebuildTreeOnInstanceChanges=true;
   Part->BuildTreeIfOutdated(true,true);
  }
 }

 bool Update(const FVector& At,bool bRestoring)
 {
  using namespace Frontier;
  const Point Here{At.X,At.Y};
  if(At.ContainsNaN() || !Inside(Here)) return false;
  const FIntPoint Focus(FMath::FloorToInt(At.X/Tile),FMath::FloorToInt(At.Y/Tile));
  for(auto It=Patches.CreateIterator();It;++It)
  {
   const auto Delta=It.Key()-Focus;
   if(FMath::Max(FMath::Abs(Delta.X),FMath::Abs(Delta.Y))<=Radius) continue;
   if(auto* Old=It.Value().Owner.Get()) Old->Destroy();
   It.RemoveCurrent();
  }
  for(int32 I=0;I<2;++I)
   if(!Forts[I] && Span(Here,Castles[I])<78000.)
   {
    SpawnCastle(World,I,FVector(Castles[I].x,Castles[I].y,CastleZ[I]),Stone.Get(),Paving.Get(),Water.Get(),Falls.Get());
    Forts[I]=true;
   }
  for(int32 I=0;I<Count;++I)
   if(!Built[I] && Span(Here,Towns[I].center)<80000.)
   {
    SpawnTown(World,I,Stone.Get(),Paving.Get(),Water.Get(),Falls.Get());
    Built[I]=true;
   }

  // Prioritise the cells underfoot. A restored save must see collision
  // before TeleportTo. Outlying terrain is amortised across timer ticks.
  for(int32 Ring=0;Ring<=Radius;++Ring)
   for(int32 Y=-Ring;Y<=Ring;++Y)
    for(int32 X=-Ring;X<=Ring;++X)
    {
     if(FMath::Max(FMath::Abs(X),FMath::Abs(Y))!=Ring) continue;
     const FIntPoint Cell=Focus+FIntPoint(X,Y);
     if(Central(Cell.X,Cell.Y)) continue;
     auto& Patch=Patches.FindOrAdd(Cell);
     const bool bGenerate=!Patch.Owner.IsValid();
     if(bGenerate) Patch.Owner=CreateTile(Cell,Ring<=1);
     auto* Owner=Patch.Owner.Get();
     if(!Owner) return false;
     const bool bPlant=Ring<=1 && !Patch.bPlanted;
     if(bPlant)
     {
      Plant(Owner,Cell);
      Patch.bPlanted=true;
     }
     if((bGenerate || bPlant) && !(bRestoring && Ring<=1)) return true;
    }
  return true;
 }
};
