#include "CryptGameMode.h"
#include "TownNames.h"
#include "FleetShip.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "CryptHudLayout.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/Input/SVirtualJoystick.h"
#include "GameFramework/TouchInterface.h"
#include "InputCoreTypes.h"
#include "Engine/Texture2D.h"
#include "CryptHero.h"
#include "CryptMonster.h"
#include "CryptMobileHUD.h"
#include "CryptTownActor.h"
#include "CryptWorldLayout.h"
#include "RavenshollowBanks.h"
#include "RavenshollowSurface.h"
#include "FordAssets.h"
#include "FrontierRuntime.h"
#include "FrontierBeacons.h"
#include "CryptSettlements.h"
#include "TownStables.h"
#include "GuildHall.h"
#include "RavenCitadel.h"
#include "RavenMouth.h"
#include "RavenUndercroft.h"
#include "GatheringWorld.h"
#include "CryptDungeons.h"
#include "PassagePlan.h"
#include "PassageBlast.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
namespace
{
 constexpr float CastleApronCenterX=4450.f;
 constexpr float CastleApronLength=1650.f;
 constexpr float CastleApronStart=CryptWorld::CastleOffsetX+CastleApronCenterX-CastleApronLength*.5f;
 constexpr float CastleApronEnd=CastleApronStart+CastleApronLength;
 constexpr float CastleApronHalfWidth=1225.f;
 constexpr float MainRoadStart=-5500.f;
 constexpr float MainRoadHalfWidth=200.f;

 float TerrainHeight(float X,float Y)
 {
  const double Reach=Frontier::Extent({X,Y});
  if(Reach>=Frontier::Core) return float(Frontier::Elevation({X,Y}));
  const float South=FMath::SmoothStep(1100.f,2300.f,-Y);
  const float WestHill=660.f*FMath::Exp(-FMath::Square((X+3250.f)/1700.f)-FMath::Square((Y+2800.f)/1100.f));
  const float EastHill=550.f*FMath::Exp(-FMath::Square((X-3400.f)/1500.f)-FMath::Square((Y+2950.f)/1200.f));
  const float Valley=380.f*FMath::Exp(-FMath::Square((X-350.f)/1950.f)-FMath::Square((Y+2750.f)/1300.f));
  const float North=FMath::SmoothStep(1000.f,2700.f,Y)
   * (350.f*FMath::Exp(-FMath::Square((X+3300.f)/1450.f))+
     550.f*FMath::Exp(-FMath::Square((X-4375.f)/1100.f)));
  float Height=-20.f+South*(WestHill+EastHill-Valley)+North;
  const float Edge=FMath::Max(FMath::Abs(X)/5600.f,FMath::Abs(Y)/5100.f);
  const float CoreDistance=FMath::Max(FMath::Abs(X),FMath::Abs(Y));
  // Leave the village and its northern exit open through the old inner rim.
  const float TownOpening=(1.f-FMath::SmoothStep(1900.f,3500.f,
    FMath::Abs(X-static_cast<float>(CryptWorld::Town.X))))*FMath::SmoothStep(2500.f,4300.f,Y);
  Height+=760.f*FMath::SmoothStep(.96f,1.16f,Edge)*
   (1.f-FMath::SmoothStep(6300.f,12200.f,CoreDistance))*(1.f-TownOpening);
  const float Wilder=FMath::SmoothStep(6600.f,12200.f,CoreDistance);
  const float Ridges=610.f*FMath::Sin((X+.32f*Y)/5900.f)+420.f*FMath::Cos((Y-.24f*X)/4600.f);
  const float Rolling=175.f*FMath::Sin(X/1960.f)*FMath::Cos(Y/2420.f);
  Height+=Wilder*(Ridges+Rolling+750.f);
  // Blend the entire expanded Ravenshollow footprint into the surrounding hills.
  const float TownOutsideX=FMath::Max3(0.f,-39000.f-X,X+4500.f);
  const float TownOutsideY=FMath::Max(0.f,FMath::Abs(Y-CryptSettlements::DistrictNorth)-12000.f);
  const float TownBlend=1.f-FMath::SmoothStep(0.f,4200.f,FMath::Sqrt(TownOutsideX*TownOutsideX+TownOutsideY*TownOutsideY));
  Height=FMath::Lerp(Height,-20.f,TownBlend);
  for(const auto& River : CryptWorld::Rivers)
  {
   if(Y<River.Start || Y>River.End) continue;
   const float Bank=1.f-FMath::SmoothStep(River.BedWidth(),River.BedWidth()+155.f,FMath::Abs(X-River.X(Y)));
   const float EndBlend=FMath::SmoothStep(0.f,180.f,FMath::Min(Y-River.Start,River.End-Y));
   Height=FMath::Lerp(Height,River.Height(Y)-95.f,Bank*EndBlend);
  }
  for(int32 I=0;I<CryptDungeons::Count;++I)
  {
   const FVector2D Point=CryptDungeons::EntrancePoints[I];
   const float Dx=(X-Point.X)/580.f, Dy=(Y-Point.Y)/610.f;
   if(Dx<=.15f || Dx>=2.3f || FMath::Abs(Dy)>2.f) continue;
   // Raise a shoulder behind the entrance and taper it into the existing terrain.
   const float Shape=FMath::Exp(-FMath::Square(Dx-.96f)*2.f-FMath::Square(Dy)*1.8f);
   Height+=(I==8?78.f:199.f)*Shape*FMath::SmoothStep(.15f,.72f,Dx)
    *(1.f-FMath::SmoothStep(1.8f,2.3f,Dx))*(1.f-FMath::SmoothStep(1.45f,2.f,FMath::Abs(Dy)));
  }
  const float WestRoad = FMath::SmoothStep(5500.f, 6520.f, -X)
   * (1.f - FMath::SmoothStep(235.f, 575.f, FMath::Abs(Y)));
  const float DistrictRoad=(1.f-FMath::SmoothStep(280.f,1350.f,FMath::Abs(X+6400.f)))
   *FMath::SmoothStep(-500.f,0.f,Y)
   *(1.f-FMath::SmoothStep(CryptSettlements::DistrictNorth,CryptSettlements::DistrictNorth+900.f,Y));
  const float EastRoad=FMath::SmoothStep(4600.f,5000.f,X)
   *(1.f-FMath::SmoothStep(CryptWorld::MainRoadEnd,CryptWorld::MainRoadEnd+600.f,X))
   *(1.f-FMath::SmoothStep(245.f,3250.f,FMath::Abs(Y)));
  const float CastleGround=(1.f-FMath::SmoothStep(840.f,1450.f,FMath::Abs(X-static_cast<float>(CryptWorld::Castle.X))))
   *(1.f-FMath::SmoothStep(1270.f,2050.f,FMath::Abs(Y)));
  const float TownGround=(1.f-FMath::SmoothStep(1750.f,3200.f,FMath::Abs(X-static_cast<float>(CryptWorld::Town.X))))
   *(1.f-FMath::SmoothStep(1680.f,3500.f,FMath::Abs(Y-CryptWorld::TownNorth)));
  const float TownRoad=(1.f-FMath::SmoothStep(325.f,1100.f,FMath::Abs(X-CryptWorld::TownRoadX)))
   *(1.f-FMath::SmoothStep(CryptWorld::TownNorth,CryptWorld::TownNorth+550.f,Y))
   *FMath::SmoothStep(-380.f,0.f,Y);
  const float RuinGround=(1.f-FMath::SmoothStep(1900.f,2400.f,FMath::Abs(X-(1000.f+CryptWorld::RuinOffsetX))))
   *(1.f-FMath::SmoothStep(1580.f,2170.f,FMath::Abs(Y-3200.f)));
  Height=FMath::Lerp(Height,-20.f,FMath::Max3(FMath::Max3(FMath::Max(WestRoad,DistrictRoad),EastRoad,CastleGround),
   FMath::Max(TownGround,TownRoad),RuinGround));
  // Flatten the castle island and carve a continuous square moat into actual terrain.
  const double CR=CryptWorld::CastleRadius(X,Y);
  const double Blend=1.-FMath::SmoothStep(2100.,2850.,CR);
  Height=FMath::Lerp(Height,-20.f,static_cast<float>(Blend));
  const double Trench=FMath::SmoothStep(1320.,1380.,CR)*(1.-FMath::SmoothStep(1940.,2040.,CR));
  Height=FMath::Lerp(Height,-470.f,static_cast<float>(Trench));
  // Ravenshollow's curved lower river and harbor are cut into the ground, not laid over it.
  const double Canal=RavenBanks::Cut(X-CryptWorld::RavenCanalX(Y))
   *FMath::SmoothStep(RavenPlan::RiverWest-280.,RavenPlan::RiverWest+320.,double(Y))
   *(1.-FMath::SmoothStep(RavenPlan::RiverEast-320.,RavenPlan::RiverEast+280.,double(Y)));
  const double HarborR=CryptWorld::RavenHarborRadius(X,Y);
  const double Harbor=1.-FMath::SmoothStep(.90,1.10,HarborR);
  // Continue the graded bank around the far side of the harbor too. Keep
  // the old level across the trail, then ease it back into the outer hills.
  if(HarborR<1.42)
   Height=FMath::Lerp(-20.f,Height,float(FMath::SmoothStep(1.16,1.42,HarborR)));
  Height=FMath::Lerp(Height,-420.f,static_cast<float>(FMath::Max(Canal,Harbor)));
  // Low, walkable marshes. Both water meshes and herb sites use these banks.
  if(X<-40000.f && Y<-2400.f)
   for(const auto& Pool:GatheringSites::Marsh)
   {
    const double R2=Pool.radius2({X,Y});
    if(R2>2.56) continue;
    const double R=FMath::Sqrt(R2);
    const double Basin=Pool.surface-28.+64.*FMath::SmoothStep(.58,1.04,R);
    Height=static_cast<float>(FMath::Lerp(Basin,double(Height),FMath::SmoothStep(1.06,1.60,R)));
   }
  Height=FMath::Lerp(Height,-420.f,static_cast<float>(1.-FMath::SmoothStep(.72,1.12,CryptWorld::PoolRadius(X,Y))));
  // Every edge vertex must agree with the adjoining streamed tiles.
  const double Natural=Frontier::Mix(Height,Frontier::TownZ,Frontier::Smooth(62500.,Frontier::Core,Reach));
  return float(RavenMouth::Grade(X-CryptWorld::Castle.X,Y,Natural));
 }

 UProceduralMeshComponent* CreateSurface(UWorld* World,const TCHAR* Name,bool bCollision)
 {
  AActor* Ground=World->SpawnActor<AActor>();
  if(!Ground) return nullptr;
  auto* Surface=NewObject<UProceduralMeshComponent>(Ground,FName(Name));
  Ground->AddInstanceComponent(Surface);
  Surface->SetMobility(EComponentMobility::Static);
  Ground->SetRootComponent(Surface);
  Surface->RegisterComponent();
  Surface->SetCollisionProfileName(bCollision?TEXT("BlockAll"):TEXT("NoCollision"));
  Surface->bUseComplexAsSimpleCollision=bCollision;
  return Surface;
 }

 bool IsTrail(float X,float Y)
 {
  for(const auto& Entrance : CryptDungeons::EntrancePoints)
  {
   const float Along=X-Entrance.X;
   const float Across=Y-Entrance.Y;
   if(Along>-730.f && Along<165.f && FMath::Abs(Across-46.f*FMath::Sin(Along/190.f))
     < 118.f+28.f*FMath::Cos(Along/170.f)) return true;
  }
  if(X>-3500.f && X<3100.f && FMath::Abs(Y+1650.f+180.f*FMath::Sin(X/860.f))<125.f)
   return true;
  return false;
 }

 bool IsDirt(float X,float Y)
 {
  if(IsTrail(X,Y)) return true;
  for(const auto& River : CryptWorld::Rivers)
   if(Y>River.Start && Y<River.End && FMath::Abs(X-River.X(Y))<River.BedWidth()+60.f)
    return true;
  return false;
 }

 void DisableTemplateGround(UWorld* World)
 {
  // All playable ground is created below. Keep startup lighting and sky,
  // but discard authored ground regardless of its material, size, or height.
  for(TActorIterator<AActor> It(World);It;++It)
  {
   AActor* Actor=*It;
   const bool bLandscape=Actor->GetClass()->GetName().StartsWith(TEXT("Landscape"));
   TArray<UPrimitiveComponent*> Primitives;
   Actor->GetComponents(Primitives);
   for(UPrimitiveComponent* Primitive : Primitives)
   {
    if(!bLandscape && !Primitive->IsA<UStaticMeshComponent>() &&
       !Primitive->IsA<UProceduralMeshComponent>() &&
       !Primitive->GetClass()->GetName().StartsWith(TEXT("Landscape"))) continue;

    Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // Sky domes may be static meshes. Keep their rendering only.
    if(!Actor->GetName().Contains(TEXT("Sky")) &&
       !Primitive->GetName().Contains(TEXT("Sky")))
     Primitive->SetHiddenInGame(true);
   }
  }
 }

 void CreateTerrain(UWorld* World,UMaterialInterface* Grass,UMaterialInterface* Dirt,UMaterialInterface* Overworld,
                    UMaterialInterface* Paving)
 {
  auto* FordGround=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/M_FordGround.M_FordGround"));
  TArray<float> Eastings,Northings;
  // Only the original campaign region needs its detailed fixed grid.
  for(float D=-Frontier::Core;D<=Frontier::Core;D+=600.f)
  {
   Eastings.Add(D);
   Northings.Add(D);
  }
  for(float X=-6600;X<=CryptWorld::East;X+=100) Eastings.AddUnique(X);
  for(float Y=-6000;Y<=CryptWorld::TownNorth+3600.f;Y+=100) Northings.AddUnique(Y);
  for(float X=-43200.f;X<=-2400.f;X+=600.f) Eastings.AddUnique(X);
  for(float Y=-13400.f;Y<=13400.f;Y+=600.f) Northings.AddUnique(Y);
  Eastings.AddUnique(-39000.f);
  Eastings.AddUnique(-6600.f);
  Eastings.AddUnique(-4500.f);
  Northings.AddUnique(CryptSettlements::DistrictNorth-12000.f);
  Northings.AddUnique(CryptSettlements::DistrictNorth+12000.f);
  for(const auto& P : CryptDungeons::EntrancePoints)
  {
   for(float X=P.X-300;X<=P.X+300;X+=100) Eastings.AddUnique(X);
   Eastings.AddUnique(P.X+CryptDungeons::RampLength);
   for(float Y=P.Y-300;Y<=P.Y+300;Y+=100) Northings.AddUnique(Y);
  }
  Eastings.AddUnique(MainRoadStart);
  Eastings.AddUnique(CastleApronStart);
  Eastings.AddUnique(CastleApronEnd);
  for(const float Side : {-1.f,1.f})
  {
   Northings.AddUnique(Side*MainRoadHalfWidth);
   Northings.AddUnique(Side*CastleApronHalfWidth);
  }
  for(float X:{-1400.f,-900.f,-300.f,0.f,300.f,900.f,1400.f})
   Eastings.AddUnique(float(CryptWorld::Castle.X)+X);
  for(float Y:{-69390.f,-68600.f,float(RavenMouth::End),float(RavenMouth::Lip),float(RavenMouth::Start),-64500.f})
   Northings.AddUnique(Y);
  // Include precise moat banks and the keep basement cutout in the terrain grid.
  for(float Offset=-2100;Offset<=2100;Offset+=100)
  {
   Eastings.AddUnique(static_cast<float>(CryptWorld::Castle.X)+Offset);
   Northings.AddUnique(Offset);
  }
  for(float Offset:{-2040.f,-1940.f,-1380.f,-1320.f,-750.f,750.f,1320.f,1380.f,1940.f,2040.f})
   Eastings.AddUnique(static_cast<float>(CryptWorld::Castle.X)+Offset);
  for(float Offset:{-2040.f,-1940.f,-1380.f,-1320.f,-700.f,700.f,1320.f,1380.f,1940.f,2040.f})
   Northings.AddUnique(Offset);
  for(float Y=-10500;Y<=11700;Y+=300.f)
  {
   Northings.AddUnique(Y);
   const float X=static_cast<float>(CryptWorld::RavenCanalX(Y));
   for(float Offset:{-690.f,-440.f,0.f,440.f,690.f}) Eastings.AddUnique(X+Offset);
  }
  // Round the shore profile instead of interpolating across four-metre
  // triangles at the waterline. Limit the added grid lines to the basin.
  for(float X=-42100;X<=-33000;X+=100) Eastings.AddUnique(X);
  for(float Y=-14700;Y<=-6300;Y+=100) Northings.AddUnique(Y);
  for(float Y=-6300;Y<=11100;Y+=150) Northings.AddUnique(Y);
  for(const auto& Pool:GatheringSites::Marsh)
   for(int32 I=-7;I<=7;++I)
   {
    Eastings.AddUnique(float(Pool.center.x+I*150.));
    Northings.AddUnique(float(Pool.center.y+I*150.));
   }
  Eastings.Sort();
  Northings.Sort();
  const int32 Columns=Eastings.Num()-1;
  const int32 Rows=Northings.Num()-1;
  const int32 Stride=Columns+1;
  // Use local indices for each strip so mobile rendering never needs a large index range.
  const int32 RowsPerStrip=FMath::Clamp(64000/Stride-1,1,32);
  for(int32 FirstRow=0;FirstRow<Rows;FirstRow+=RowsPerStrip)
  {
   const int32 LastRow=FMath::Min(FirstRow+RowsPerStrip,Rows);
   auto* Surface=CreateSurface(World,TEXT("GroundSurface"),true);
   if(!Surface) continue;
   TArray<FVector> Vertices,Normals;
   TArray<FVector2D> UVs,GroundUV;
   TArray<FLinearColor> TerrainMasks,FordMasks;
   TArray<FVector2D> FordUV;
   TArray<FProcMeshTangent> Tangents;
   TArray<int32> Triangles,DirtTriangles,PavingTriangles,TownTriangles;
   Vertices.Reserve(Stride*(LastRow-FirstRow+1));
   Normals.Reserve(Stride*(LastRow-FirstRow+1));
   UVs.Reserve(Stride*(LastRow-FirstRow+1));
   GroundUV.Reserve(Stride*(LastRow-FirstRow+1));
   TerrainMasks.Reserve(Stride*(LastRow-FirstRow+1));
   const bool bFordStrip=Northings[LastRow]>=-15600.f && Northings[FirstRow]<=12000.f;
   if(bFordStrip)
   {
    FordMasks.Reserve(Stride*(LastRow-FirstRow+1));
    FordUV.Reserve(Stride*(LastRow-FirstRow+1));
   }
   Tangents.Reserve(Stride*(LastRow-FirstRow+1));
   Triangles.Reserve(Columns*(LastRow-FirstRow)*6);
   DirtTriangles.Reserve(Columns*(LastRow-FirstRow));
   for(int32 Row=FirstRow;Row<=LastRow;++Row)
   {
    const float Y=Northings[Row];
    for(int32 Column=0;Column<=Columns;++Column)
    {
     const float X=Eastings[Column];
     const float Dx=(TerrainHeight(X+5,Y)-TerrainHeight(X-5,Y))*.1f;
     const float Dy=(TerrainHeight(X,Y+5)-TerrainHeight(X,Y-5))*.1f;
     const float Elevation=TerrainHeight(X,Y);
     Vertices.Emplace(X,Y,Elevation);
     if(bFordStrip)
     {
      FordUV.Emplace((X+30000.)*.01,Y*.01);
      const RavenPlan::Point P{X,Y};
      FordMasks.Emplace(0.f,float(Ford::Wet(P,Elevation)),float(Ford::Profile(P)),1.f);
     }
     Normals.Add(FVector(-Dx,-Dy,1).GetSafeNormal());
     Tangents.Emplace(FVector(1,0,Dx).GetSafeNormal(),false);
     UVs.Emplace(float(Column)/Columns,float(Row)/Rows);
     GroundUV.Emplace(X*.01,Y*.01);
     const float WoodlandPattern=FMath::Sin(X/2850.f+Y/5200.f)*FMath::Cos(Y/3400.f-X/6900.f);
     const float Woodland=FMath::SmoothStep(-.42f,.55f,WoodlandPattern);
     const float Slope=FMath::Sqrt(Dx*Dx+Dy*Dy);
     const float Rocky=FMath::SmoothStep(.22f,.60f,Slope);
     float Bank=0.f;
     for(const auto& River : CryptWorld::Rivers)
     {
      if(Y<=River.Start || Y>=River.End) continue;
      const float Distance=FMath::Abs(X-River.X(Y));
      const float Edge=River.BedWidth();
      const float Fade=FMath::SmoothStep(0.f,250.f,FMath::Min(Y-River.Start,River.End-Y));
      Bank=FMath::Max(Bank,Fade*(1.f-FMath::SmoothStep(Edge+10.f,Edge+260.f,Distance)));
     }
     if(X<-40000.f && Y<-2400.f)
      for(const auto& Pool:GatheringSites::Marsh)
       Bank=FMath::Max(Bank,float(1.-FMath::SmoothStep(1.,2.50,Pool.radius2({X,Y}))));
     TerrainMasks.Emplace(IsTrail(X,Y)?1.f:float(Frontier::TrailCoverage({X,Y})),Bank,Woodland,.46f*Rocky);
     if(Row<LastRow && Column<Columns)
     {
      const float TileX=(X+Eastings[Column+1])*.5f;
      const float TileY=(Y+Northings[Row+1])*.5f;
      if((FMath::Abs(TileX-CryptWorld::Castle.X)<750 && FMath::Abs(TileY)<700) ||
         RavenMouth::Cut(TileX-CryptWorld::Castle.X,TileY) ||
         CryptDungeons::IsRampCell(TileX,TileY)) continue;
      const int32 A=(Row-FirstRow)*Stride+Column;
      const int32 B=A+1;
      const int32 C=A+Stride;
      const int32 D=C+1;
      const bool bRoad=TileX>=MainRoadStart && TileX<CryptWorld::MainRoadEnd && FMath::Abs(TileY)<MainRoadHalfWidth;
      const bool bApron=TileX>=CastleApronStart && TileX<CastleApronEnd && FMath::Abs(TileY)<CastleApronHalfWidth;
      const bool bTown=bFordStrip && (FordGround || Grass) &&
       ((TileX>-39000 && TileX<-4500 && FMath::Abs(TileY)<12000) ||
        (TileX>-42600 && TileX<-31500 && TileY>-15600 && TileY<-5600));
      auto& Section=Paving && (bRoad || bApron)?PavingTriangles:
        bTown?TownTriangles:(!Overworld && Dirt && IsDirt(TileX,TileY))?DirtTriangles:Triangles;
      Section.Append({A,C,B,B,C,D});
     }
    }
   }
   Surface->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,GroundUV,TerrainMasks,Tangents,true);
   if(Overworld || Grass) Surface->SetMaterial(0,Overworld?Overworld:Grass);
   if(!DirtTriangles.IsEmpty())
   {
    Surface->CreateMeshSection_LinearColor(1,Vertices,DirtTriangles,Normals,UVs,{},Tangents,true);
    Surface->SetMaterial(1,Dirt);
   }
   if(!PavingTriangles.IsEmpty())
   {
    Surface->CreateMeshSection_LinearColor(2,Vertices,PavingTriangles,Normals,UVs,{},Tangents,true);
    Surface->SetMaterial(2,Paving);
   }
   if(!TownTriangles.IsEmpty())
   {
    Surface->CreateMeshSection_LinearColor(3,Vertices,TownTriangles,Normals,FordUV,FordMasks,Tangents,true);
    Surface->SetMaterial(3,FordGround?FordGround:Grass);
   }
  }
 }


 void PlantOverworld(UWorld* World)
 {
  auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  if(!Cylinder) return;
  auto* Grove=World->SpawnActor<AActor>();
  if(!Grove) return;
  auto* Root=NewObject<USceneComponent>(Grove);
  Grove->SetRootComponent(Root);
  Grove->AddInstanceComponent(Root);
  Root->RegisterComponent();
  const auto Batch=[&](UStaticMesh* Model,bool bSolid)
  {
   auto* Parts=NewObject<UHierarchicalInstancedStaticMeshComponent>(Grove);
   Grove->AddInstanceComponent(Parts);
   Parts->SetupAttachment(Root);
   Parts->SetMobility(EComponentMobility::Static);
   Parts->SetStaticMesh(Model);
   if(bSolid) Parts->SetVisibility(false);
   Parts->SetCollisionProfileName(bSolid?TEXT("BlockAll"):TEXT("NoCollision"));
   Parts->SetCanEverAffectNavigation(false);
   Parts->SetCullDistances(9600,12000);
   Parts->SetCastShadow(!bSolid);
   Parts->RegisterComponent();
   return Parts;
  };
  auto* Trunks=Batch(Cylinder,true);
  UHierarchicalInstancedStaticMeshComponent* Trees[Ford::Trees]{};
  for(int32 Kind=0;Kind<Ford::Trees;++Kind)
   if(auto* Model=Ford::Canopy(Kind)) Trees[Kind]=Batch(Model,false);
  UHierarchicalInstancedStaticMeshComponent* Bushes[Ford::Shrubs]{};
  for(int32 Kind=0;Kind<Ford::Shrubs;++Kind)
   if(auto* Model=Ford::Bush(Kind))
   {
    auto* Group=Batch(Model,false);
    Group->SetCastShadow(false);
    Group->SetCullDistances(3050,4550);
    Bushes[Kind]=Group;
   }
  FRandomStream Random(142887);
  const auto Reserved=[](float X,float Y)
  {
   if((Frontier::Extent({X,Y})>11000. && Frontier::TrailDistance({X,Y})<830.) ||
      (X>-6800.f && X<CryptWorld::MainRoadEnd+400.f && FMath::Abs(Y)<590.f) ||
      (X>-40800.f && X<-3100.f && FMath::Abs(Y)<12700.f) ||
      (X>510.f && X<4280.f && Y>CryptWorld::TownNorth-1770.f && Y<CryptWorld::TownNorth+1700.f) ||
      (FMath::Abs(X-CryptWorld::TownRoadX)<550.f && Y>0 && Y<CryptWorld::TownNorth) ||
      (CryptWorld::CastleRadius(X,Y)<2100.) || RavenMouth::Clear(X-CryptWorld::Castle.X,Y) ||
      (FMath::Abs(X-(1000.f+CryptWorld::RuinOffsetX))<2000.f && FMath::Abs(Y-3200.f)<1660.f) ||
      CryptWorld::PoolRadius(X,Y)<1.11 || CryptWorld::RavenWater(X,Y) || IsDirt(X,Y)) return true;
   for(const auto& Mouth : CryptDungeons::EntrancePoints)
    if(FVector2D::DistSquared(Mouth,FVector2D(X,Y))<FMath::Square(1700.)) return true;
   return false;
  };
  const auto Plant=[&](float X,float Y)
  {
   if(Reserved(X,Y)) return;
   FHitResult Ground;
   static const FName GroundSurface(TEXT("GroundSurface"));
   const FCollisionObjectQueryParams Geometry(ECC_WorldStatic);
   if(!World->LineTraceSingleByObjectType(Ground,FVector(X,Y,3500),FVector(X,Y,-1800),Geometry) ||
      Ground.ImpactNormal.Z<.73 || Ground.ImpactPoint.Z<-490. || FMath::Abs(Ground.ImpactPoint.Z-TerrainHeight(X,Y))>35.) return;
   if(!Ground.GetComponent() || Ground.GetComponent()->GetFName()!=GroundSurface ||
      GatheringSites::InRegion({X,Y}) || !GatheringWorld::Clear(World,{X,Y},145.)) return;
   const float Height=Random.FRandRange(385,850);
   const float Stem=Height*Random.FRandRange(.046f,.070f);
   // Advance the old lean and branch draws so existing world and harvest
   // positions do not move when the silhouette changes.
   const double Yaw=Random.FRand()*360.;
   (void)Random.FRand();
   const bool bPine=Random.FRand()<.53f;
   for(int32 I=0;I<(bPine?5:11);++I) (void)Random.FRand();
   const int32 Family=FMath::Abs(FMath::RoundToInt(X*.027f+Y*.011f))%7;
   const int32 Broadleaf[]={Ford::Oak,Ford::Birch,Ford::Maple,Ford::Apple,Ford::Oak,Ford::Birch,Ford::Willow};
   const int32 Choice=bPine?int32(Ford::Spruce):Broadleaf[Family];
   if(!Trees[Choice]) return;
   const double Scale=Height/Ford::Height[Choice];
   Trees[Choice]->AddInstance(FTransform(FRotator(0,Yaw,0),Ground.ImpactPoint-FVector(0,0,6.),FVector(Scale)));
   GatheringWorld::Tree(World,Ground.ImpactPoint,Stem);
   Trunks->AddInstance(FTransform(FRotator::ZeroRotator,Ground.ImpactPoint+FVector(0,0,Height*.22-24.),
    FVector(Stem*.01,Stem*.01,Height*.0044)));
   const auto Planting=Ford::Companion({X,Y},Choice);
   const auto P=Planting.foot;
   auto* Understory=Bushes[Planting.kind];
   FVector At;
   if(Understory && !Reserved(float(P.x),float(P.y)) && !GatheringSites::InRegion(P) &&
      GatheringWorld::Clear(World,P,142.) && GatheringWorld::Ground(World,P,At))
    Understory->AddInstance(FTransform(FRotator(0,Planting.yaw,0),
                                    At-FVector(0,0,5),FVector(Planting.scale)));
  };
  for(float X=-63000.f;X<=63000.f;X+=3100.f)
   for(float Y=-57000.f;Y<=57000.f;Y+=3100.f)
    if(Random.FRand()<.78f)
     Plant(X+Random.FRandRange(-990,990),Y+Random.FRandRange(-990,990));
  for(float X=-5900.f;X<=12600.f;X+=930.f)
   for(float Y=-6000.f;Y<=6200.f;Y+=950.f)
    if(Random.FRand()<.78f)
     Plant(X+Random.FRandRange(-240,240),Y+Random.FRandRange(-240,240));
 }

 void CreateGravehollowPool(UWorld* World,UMaterialInterface* Water)
 {
  using namespace CryptWorld;
  if(!Water) Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_River.M_River"));
  if(!Water) Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if(!Water) return;
  auto* Surface=CreateSurface(World,TEXT("GravehollowPool"),false);
  if(!Surface) return;
  constexpr int32 Segments=64;
  const FVector Center(PoolX,PoolY,PoolSurface);
  TArray<FVector> Vertices{Center};
  TArray<FVector2D> UVs{FVector2D(0.,0.)};
  TArray<FLinearColor> Depth{FLinearColor(0.f,.80f,0.f,1.f)};
  TArray<int32> Indices;
  for(int32 Index=0;Index<Segments;++Index)
  {
   const double Angle=2.*PI*Index/Segments;
   const double X=FMath::Cos(Angle),Y=FMath::Sin(Angle);
   Vertices.Add(Center+FVector(X*PoolRadiusX,Y*PoolRadiusY,0));
   UVs.Emplace(X*PoolRadiusX/800.,Y*PoolRadiusY/800.);
   Depth.Emplace(0.f,.16f,0.f,1.f);
   Indices.Append({0,1+(Index+1)%Segments,1+Index});
  }
  Surface->CreateMeshSection_LinearColor(0,Vertices,Indices,{},UVs,Depth,{},false);
  Surface->SetMaterial(0,Water);
  Surface->SetCastShadow(false);

  auto* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
  auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if(!Sphere || !Cone || !Basic) return;
  const auto Part=[&](AActor* Owner,UStaticMesh* Mesh,FLinearColor Color,
                       FVector Position,FVector Scale,FRotator Rotation=FRotator::ZeroRotator)
  {
   auto* Component=NewObject<UStaticMeshComponent>(Owner);
   Owner->AddInstanceComponent(Component);
   Component->SetupAttachment(Owner->GetRootComponent());
   Component->SetStaticMesh(Mesh);
   auto* Tint=UMaterialInstanceDynamic::Create(Basic,Component);
   Tint->SetVectorParameterValue(TEXT("Color"),Color);
   Component->SetMaterial(0,Tint);
   Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Component->SetCastShadow(false);
   Component->SetRelativeTransform(FTransform(Rotation,Position,Scale));
   Component->RegisterComponent();
  };
  TArray<TWeakObjectPtr<AStaticMeshActor>> Fish;
  const FLinearColor FishColors[]={{.16f,.55f,.58f},{.83f,.46f,.17f},{.52f,.69f,.78f}};
  for(int32 Index=0;Index<14;++Index)
  {
   auto* Actor=World->SpawnActor<AStaticMeshActor>(Center-FVector(0,0,65),FRotator::ZeroRotator);
   if(!Actor) continue;
   Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
   const FLinearColor Color=FishColors[Index%3];
   Part(Actor,Sphere,Color,FVector::ZeroVector,FVector(.34,.13,.18));
   Part(Actor,Cone,Color,FVector(-20,0,0),FVector(.17,.26,.18),FRotator(90,0,0));
   Part(Actor,Cone,Color,FVector(-2,0,8),FVector(.10,.12,.15));
   Fish.Add(Actor);
  }
  auto* Fronds=Ford::Understory(Ford::Sedge);
  for(int32 Index=0;Index<9;++Index)
  {
   const double Angle=Index*2.4;
   FVector Base=Center+FVector(FMath::Cos(Angle)*420,FMath::Sin(Angle)*310,0);
   Base.Z=TerrainHeight(Base.X,Base.Y)+9.;
   for(int32 Arm=0;Arm<5;++Arm)
   {
    const double Yaw=72.*Arm;
    const FRotator Rotation(0,Yaw,0);
    auto* Star=World->SpawnActor<AStaticMeshActor>(Base+Rotation.Vector()*9.,Rotation);
    if(!Star) continue;
    Star->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
    Part(Star,Sphere,FLinearColor(.86,.26,.12),FVector::ZeroVector,FVector(.26,.10,.065));
   }
   if(!Fronds) continue;
   const FVector Root(Base.X+22.,Base.Y+12.,TerrainHeight(Base.X+22.,Base.Y+12.)-1.);
   if(auto* Plant=World->SpawnActor<AStaticMeshActor>(Root,FRotator(0,137.*Index,0)))
   {
    auto* Blades=Plant->GetStaticMeshComponent();
    Blades->SetMobility(EComponentMobility::Movable);
    Blades->SetStaticMesh(Fronds);
    Blades->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Blades->SetCastShadow(false);
    Blades->SetCullDistance(2900.f);
    Plant->SetActorScale3D(FVector(.53));
    Blades->SetMobility(EComponentMobility::Static);
   }
  }
  FTimerHandle SwimTimer;
  World->GetTimerManager().SetTimer(SwimTimer,FTimerDelegate::CreateWeakLambda(Surface,
   [Fish=MoveTemp(Fish),Center,Elapsed=0.]() mutable
   {
    Elapsed+=.05;
    for(int32 Index=0;Index<Fish.Num();++Index)
    {
     auto* Actor=Fish[Index].Get();
     if(!Actor) continue;
     const double Direction=Index%2==0?1.:-1.;
     const double Phase=Index*2.39996+Direction*Elapsed*(.27+.022*(Index%4));
     const double Radius=310.+45.*(Index%5);
     const FVector Offset(FMath::Cos(Phase)*Radius,FMath::Sin(Phase)*Radius*.74,
      -55.-18.*(Index%5)+12.*FMath::Sin(Phase*2.));
     const FVector Forward=Direction*FVector(-FMath::Sin(Phase),FMath::Cos(Phase)*.74,0);
     Actor->SetActorLocationAndRotation(Center+Offset,Forward.Rotation(),false);
    }
   }),.05f,true);
 }

 void CreateOceanFleet(ACryptGameMode* Game,UMaterialInterface* Water)
 {
  UWorld* World=Game->GetWorld();
  using namespace CryptWorld;
  if(Water)
  {
   if(auto* Surface=CreateSurface(World,TEXT("OceanSurface"),false))
   {
    // Cheap horizon behind the streamed, depth-mapped wave grids. The
    // red flag skips all wave samples and fades it out near the camera.
    const double L=OceanLimit+1200000.,Z=SeaLevel-55.;
    const FLinearColor Far(1.f,1.f,1.f,1.f);
    Surface->SetTranslucentSortPriority(-2);
    Surface->CreateMeshSection_LinearColor(0,
     {FVector(-L,-L,Z),FVector(L,-L,Z),FVector(-L,L,Z),FVector(L,L,Z)},
     {0,2,1,1,2,3},{},{},{Far,Far,Far,Far},{},false);
    Surface->SetMaterial(0,Water);
    Surface->SetCastShadow(false);
   }
  }
  auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
  auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  auto* Basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if(!Cube || !Cylinder || !Basic) return;
  const auto Part=[&](AActor* Owner,UStaticMesh* Mesh,FVector At,FVector Size,FLinearColor Color,
                       FRotator Rotation=FRotator::ZeroRotator,bool bCollision=false)
  {
   auto* Component=NewObject<UStaticMeshComponent>(Owner);
   Owner->AddInstanceComponent(Component);
   Component->SetupAttachment(Owner->GetRootComponent());
   Component->SetStaticMesh(Mesh);
   auto* Tint=UMaterialInstanceDynamic::Create(Basic,Component);
   if(Tint)
   {
    Tint->SetVectorParameterValue(TEXT("Color"),Color);
    Component->SetMaterial(0,Tint);
   }
   Component->SetCollisionProfileName(bCollision?TEXT("BlockAll"):TEXT("NoCollision"));
   Component->SetRelativeTransform(FTransform(Rotation,At,Size/100.));
   Component->RegisterComponent();
  };
  const FLinearColor Wood(.21f,.10f,.045f), Planks(.42f,.24f,.12f);
  for(int32 Index=0;Index<DockCount;++Index)
  {
   const FVector Out=DockDirection(Index);
   const double Length=Index==0?9000.:Index>=FirstPort?4500.:2800.;
   const FVector End=DockEnd(Index);
   const FVector Center=End-Out*Length*.5;
   auto* Dock=World->SpawnActor<AStaticMeshActor>(Center,Out.Rotation());
   if(!Dock) continue;
   Part(Dock,Cube,FVector::ZeroVector,FVector(Length,460,36),Planks,FRotator::ZeroRotator,true);
   for(double X=-Length*.5+200.;X<Length*.5;X+=480.)
    for(const double Y : {-195.,195.})
     Part(Dock,Cylinder,FVector(X,Y,-130),FVector(42,42,480),Wood);
  }
  static_assert(FleetPlan::Merchant==CoopNet::ShipCount && DockCount==12);
  Game->Fleet.SetNum(FleetPlan::Merchant);
  // Keep the two original moorings and both patrols, and put a ship at
  // each port so a coastal journey can start locally.
  static_assert(FleetPlan::Merchant==4+int32(UE_ARRAY_COUNT(Frontier::Ports)));
  for(int32 Index=0;Index<4+int32(UE_ARRAY_COUNT(Frontier::Ports));++Index)
  {
   const bool bPatrol=Index==2 || Index==3;
   const int32 Pier=Index<4?Index:FirstPort+Index-4;
   const double HullScale=CrewPlan::scale(Index);
   const FVector Start=bPatrol?FVector(Frontier::PatrolLatitude(Index-2),-32000,SeaLevel):ShipBerth(Pier,HullScale);
   auto* Ship=World->SpawnActor<AStaticMeshActor>(Start,bPatrol?FRotator::ZeroRotator:DockDirection(Pier).Rotation());
   if(!Ship) continue;
   Ship->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
   Ship->Tags.Add(TEXT("OceanShip"));
   FleetPlan::Fit(Ship,Index);
   Ship->SetActorScale3D(FVector(HullScale));
   auto& Vessel=Game->Fleet[Index];
   Vessel.Ship=Ship;
   if(bPatrol) Vessel.Route=Index-2;
  }
  FTimerHandle PatrolTimer;
  World->GetTimerManager().SetTimer(PatrolTimer,FTimerDelegate::CreateWeakLambda(Game,
   [Game]()
   {
    if(Game->bFleetFromHost)return;
    const double Now=Game->GetWorld()->GetTimeSeconds();
    for(auto& Vessel:Game->Fleet)
    {
     AActor* Ship=Vessel.Ship.Get();
     const int32 Index=Vessel.Route;
     if(!Ship || Index==INDEX_NONE) continue;
     if(Ship->ActorHasTag(TEXT("ClaimedShip")) || Now<Vessel.StoppedUntil)
     {
      Vessel.Drift=FVector::ZeroVector;
      continue;
     }
     // A hit pauses just this patrol's route, so it resumes without warping.
     Vessel.Clock+=.08;
     const double Angle=Vessel.Clock*.052+Index*PI;
     const FVector Position(Frontier::PatrolLatitude(Index)+FMath::Cos(Angle)*5200.,
      -36000.+FMath::Sin(Angle)*13000.,SeaLevel+FMath::Sin(Vessel.Clock*1.6)*12.);
     const FVector Heading(-FMath::Sin(Angle)*5200.,FMath::Cos(Angle)*13000.,0.);
     Vessel.Drift=Heading*.052;
     Ship->SetActorLocationAndRotation(Position,Heading.Rotation());
    }
   }),.08f,true);
 }

 void CreateRavenshollowWater(UWorld* World,UMaterialInterface* Water,UMaterialInstanceDynamic* Canal)
 {
  if(!Water) return;
  auto* Surface=CreateSurface(World,TEXT("RavenshollowCanal"),false);
  if(!Surface) return;
  TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> T;
  // One non-colliding surface. Both sides of the inlet now use the same
  // vertices, wave phase and day/night material. Swim height stays fixed.
  TArray<FLinearColor> Masks;
  RavenSurface::Build([&](double X,double Y,double U,double Along,double Offshore,double Shade)
  {
   const double Depth=FMath::Clamp((CryptWorld::RavenWaterZ-TerrainHeight(float(X),float(Y)))/310.,0.,1.);
   const int32 Index=V.Emplace(X,Y,CryptWorld::RavenWaterZ);
   N.Add(FVector::UpVector);
   UV.Emplace(U,Along);
   Masks.Emplace(float(Offshore),float(Depth),float(Shade),1.f);
   return Index;
  },[&](int32 A,int32 B,int32 C){ T.Append({A,B,C}); });
  Surface->CreateMeshSection_LinearColor(0,V,T,N,UV,Masks,{},false);
  Surface->SetMaterial(0,Canal?Canal:Water);
  V.Reset();N.Reset();UV.Reset();T.Reset();Masks.Reset();
  for(const auto& Pool:GatheringSites::Marsh)
  {
   const int32 Base=V.Num();
   V.Emplace(Pool.center.x,Pool.center.y,Pool.surface);N.Add(FVector::UpVector);UV.Emplace(0.,0.);
   Masks.Emplace(0.f,.32f,0.f,1.f);
   for(int32 I=0;I<=36;++I)
   {
    const double A=I*2.*PI/36.;
    const auto P=Pool.at(A,1.025);
    V.Emplace(P.x,P.y,Pool.surface);
    N.Add(FVector::UpVector);UV.Emplace((P.x-Pool.center.x)/800.,(P.y-Pool.center.y)/800.);
    Masks.Emplace(0.f,0.f,0.f,1.f);
    if(I<36) T.Append({Base,Base+I+2,Base+I+1});
   }
  }
  Surface->CreateMeshSection_LinearColor(1,V,T,N,UV,Masks,{},false);Surface->SetMaterial(1,Water);
 }
 // A curved, non-blocking sheet springs out of the stone shelf and
 // continues just beneath the canal. UV travel follows the drop.
 void CreateFordSpring(UWorld* World,UMaterialInterface* FallsMaterial)
 {
  if(!FallsMaterial) return;
  auto* Surface=CreateSurface(World,TEXT("FordSpring"),false);
  if(!Surface) return;
  const auto Lip=Ford::SpringLip();
  constexpr int32 Across=14,Down=24;
  TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> T;
  for(int32 I=0;I<=Down;++I)
  {
   const double U=double(I)/Down;
   for(int32 J=0;J<=Across;++J)
   {
    const double W=double(J)/Across;
    const double Fold=std::sin(27.*W+3.*U)+.55*std::sin(39.*W-2.*U);
    V.Emplace(Lip.x+18.-159.*U+3.*Fold*U,Lip.y+(W-.5)*(77.+20.*U),
              54.-191.*U*U+2.7*Fold);
    N.Add(FVector(-382.*U,-16.*Fold,159.).GetSafeNormal());
    UV.Emplace(W,.91*U+.8*U*U);
    if(I<Down && J<Across)
    {
     const int32 A=I*(Across+1)+J,B=A+Across+1;
     T.Append({A,B,A+1,A+1,B,B+1});
    }
   }
  }
  Surface->CreateMeshSection_LinearColor(0,V,T,N,UV,{}, {},false);
  Surface->SetMaterial(0,FallsMaterial);
 }

 void CreateWater(UWorld* World,UMaterialInterface* RiverMaterial,UMaterialInterface* FallsMaterial)
 {
  if(!RiverMaterial || !FallsMaterial) return;
  for(const auto& River : CryptWorld::Rivers)
  {
   auto* Surface=CreateSurface(World,TEXT("RiverSurface"),false);
   if(!Surface) continue;
   constexpr int32 Samples=120,Columns=13;
   TArray<FVector> Vertices,Normals;
   TArray<FVector2D> UVs;
   TArray<FLinearColor> WaterMasks;
   TArray<FProcMeshTangent> Tangents;
   TArray<int32> Stream,Falls;
   for(int32 Index=0;Index<=Samples;++Index)
   {
    const float T=float(Index)/Samples;
    const float Y=FMath::Lerp(River.Start+190.f,River.End-190.f,T);
    const float X=River.X(Y);
    const float Z=River.Height(Y)+6.f;
    const float HalfWidth=(River.BedWidth()+108.f)*FMath::Lerp(.60f,1.f,FMath::SmoothStep(0.f,.07f,FMath::Min(T,1.f-T)));
    const float Slope=(River.Height(Y+5)-River.Height(Y-5))*.1f;
    for(int32 Side=0;Side<Columns;++Side)
    {
     const float Lateral=HalfWidth*(2.f*Side/(Columns-1)-1.f);
     Vertices.Emplace(X+Lateral,Y,Z);
     Normals.Add(FVector(0,-Slope,1).GetSafeNormal());
     UVs.Emplace(Lateral/800.f,(River.End-Y)/800.f);
     const float Splash=River.bFalls?
      FMath::SmoothStep(.33f,.44f,T)*(1.f-FMath::SmoothStep(.46f,.50f,T)):0.f;
     const float Depth=FMath::Clamp((Z-TerrainHeight(X+Lateral,Y))/145.f,0.f,1.f);
     WaterMasks.Emplace(Splash,Depth,0.f,1.f);
     Tangents.Emplace(FVector::ForwardVector,false);
    }
    if(Index<Samples)
    {
     auto& Section=(River.bFalls && T>=.46f && T<=.54f)?Falls:Stream;
     for(int32 Side=0;Side<Columns-1;++Side)
     {
      const int32 A=Index*Columns+Side,B=A+Columns;
      Section.Append({A,B,A+1,A+1,B,B+1});
     }
    }
   }
   Surface->CreateMeshSection_LinearColor(0,Vertices,Stream,Normals,UVs,WaterMasks,Tangents,false);
   Surface->SetMaterial(0,RiverMaterial);
   if(!Falls.IsEmpty())
   {
    Surface->CreateMeshSection_LinearColor(1,Vertices,Falls,Normals,UVs,WaterMasks,Tangents,false);
    Surface->SetMaterial(1,FallsMaterial);
   }
  }
 }
}

void ACryptGameMode::SetPrisonState(bool bLocked,bool bOpen)
{
 const auto SetPiece=[](UHierarchicalInstancedStaticMeshComponent* Mesh,bool bPresent)
 {
  if(!Mesh) return;
  Mesh->SetHiddenInGame(!bPresent);
  Mesh->SetCollisionEnabled(bPresent?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 };
 SetPiece(PrisonGate.Get(),bLocked);
 SetPiece(PrisonStone.Get(),!bOpen);
}

double CryptDungeons::GetGroundHeight(double X,double Y)
{
 return TerrainHeight(X,Y);
}

namespace
{
 class SCryptVirtualJoystick : public SVirtualJoystick
 {
 public:
  TWeakObjectPtr<ACryptPlayerController> Owner;

  FReply OnTouchStarted(const FGeometry& Geometry,const FPointerEvent& Event) override
  {
   const auto* Hero=GetHero();
   if(!Hero || Hero->CoopMenu.IsOpen() || Hero->IsSeated() || Hero->bInventoryOpen || Hero->bSpellBookOpen || Hero->bReagentShop)
    return FReply::Unhandled();
   FVector2D Point,Size;
   if(!ViewportPoint(Geometry,Event,Point,Size)) return FReply::Unhandled();
   const FCryptHudLayout MapTouchLayout(Size.X,Size.Y);
   if(!MapTouchLayout.InStick(Point)) return FReply::Unhandled();
   // Both stick circles have priority over the expanded map on foldables.
   // Slate owns only stick fingers. Let the viewport handle whole button and drag gestures.
   return SVirtualJoystick::OnTouchStarted(Geometry,Event);
  }

 private:
  ACryptHero* GetHero() const { return Owner.IsValid()?Cast<ACryptHero>(Owner->GetPawn()):nullptr; }

  static bool ViewportPoint(const FGeometry& Geometry,const FPointerEvent& Event,FVector2D& Point,FVector2D& Size)
  {
   if(!GEngine || !GEngine->GameViewport) return false;
   GEngine->GameViewport->GetViewportSize(Size);
   const FVector2D LocalSize=Geometry.GetLocalSize();
   if(Size.X<=0 || Size.Y<=0 || LocalSize.X<=0 || LocalSize.Y<=0) return false;
   const FVector2D Local=Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
   Point=FVector2D(Local.X*Size.X/LocalSize.X,Local.Y*Size.Y/LocalSize.Y);
   return true;
  }
 };
}

void ACryptPlayerController::CreateTouchInterface()
{
 Super::CreateTouchInterface();
 if(!IsLocalController()) return;
 auto* Default=LoadObject<UTouchInterface>(nullptr,
  TEXT("/Engine/MobileResources/HUD/DefaultVirtualJoysticks.DefaultVirtualJoysticks"));
 if(!Default || Default->Controls.Num()<2) return;
 auto* Fixed=DuplicateObject<UTouchInterface>(Default,this);
 Fixed->bPreventRecenter=true;
 Fixed->Controls[0].Center=FCryptHudLayout::LeftStickAnchor();
 Fixed->Controls[1].Center=FCryptHudLayout::RightStickAnchor();
 Fixed->Controls[0].MainInputKey=EKeys::Gamepad_LeftX;
 Fixed->Controls[0].AltInputKey=EKeys::Gamepad_LeftY;
 Fixed->Controls[1].MainInputKey=EKeys::Gamepad_RightX;
 Fixed->Controls[1].AltInputKey=EKeys::Gamepad_RightY;
 int32 ViewWidth=0,ViewHeight=0;
 GetViewportSize(ViewWidth,ViewHeight);
 if(ViewWidth>0 && ViewHeight>0)
 {
  const float Diameter=FMath::Min(.18f*ViewWidth,.22f*ViewHeight);
  const float Reach=2.f*FCryptHudLayout(ViewWidth,ViewHeight).StickRadius;
  for(int32 I=0;I<2;++I)
  {
   auto& Stick=Fixed->Controls[I];
   Stick.VisualSize=FVector2D(Diameter/ViewWidth,Diameter/ViewHeight);
   Stick.ThumbSize=Stick.VisualSize*.5;
   Stick.InteractionSize=FVector2D(Reach/ViewWidth,Reach/ViewHeight);
  }
 }
 const TCHAR* Rings[]={TEXT("/Game/Environment/MindControl/T_MovementRing.T_MovementRing"),TEXT("/Game/Environment/MindControl/T_ActionRing.T_ActionRing")};
 const TCHAR* Knobs[]={TEXT("/Game/Environment/MindControl/T_MovementKnob.T_MovementKnob"),TEXT("/Game/Environment/MindControl/T_ActionKnob.T_ActionKnob")};
 for(int32 I=0;I<2;++I)
 {
  if(auto* Ring=LoadObject<UTexture2D>(nullptr,Rings[I])) Fixed->Controls[I].Image2=Ring;
  if(auto* Knob=LoadObject<UTexture2D>(nullptr,Knobs[I])) Fixed->Controls[I].Image1=Knob;
 }
 ActivateTouchInterface(Fixed);
}

TSharedPtr<SVirtualJoystick> ACryptPlayerController::CreateVirtualJoystick()
{
 TSharedRef<SCryptVirtualJoystick> Joystick=SNew(SCryptVirtualJoystick);
 Joystick->Owner=this;
 return Joystick;
}

ACryptGameMode::ACryptGameMode() { PlayerControllerClass=ACryptPlayerController::StaticClass(); DefaultPawnClass = ACryptHero::StaticClass(); HUDClass = ACryptMobileHUD::StaticClass(); }
void ACryptGameMode::PlaceBlock(const FVector& Location,const FVector& Scale,const FRotator& Rotation,UMaterialInterface* Material,UStaticMesh* Mesh)
{
 UWorld* World=GetWorld(); if(!World) return;
 AStaticMeshActor* Block=World->SpawnActor<AStaticMeshActor>(Location,Rotation);
 if(!Block) return;
 if(!Mesh) Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 Block->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
 Block->GetStaticMeshComponent()->SetStaticMesh(Mesh);
 Block->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
 if(Material) Block->GetStaticMeshComponent()->SetMaterial(0,Material);
 Block->SetActorScale3D(Scale);
 Block->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
}
void ACryptGameMode::BeginPlay()
{
 Super::BeginPlay();
 // World units are centimeters; cubes are 100 cm per side.
 UMaterialInterface* Grass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_Grass.M_Grass"));
 UMaterialInterface* Dirt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_Dirt.M_Dirt"));
 UMaterialInterface* Cobble=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_Cobblestone.M_Cobblestone"));
 TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> WaterLayers;
 const auto WaterLayer=[this,&WaterLayers](const TCHAR* Path)->UMaterialInstanceDynamic*
 {
  auto* Source=LoadObject<UMaterialInterface>(nullptr,Path);
  auto* Layer=Source?UMaterialInstanceDynamic::Create(Source,this):nullptr;
  if(Layer) WaterLayers.Emplace(Layer);
  return Layer;
 };
 auto* River=WaterLayer(TEXT("/Game/Environment/MindControl/M_River.M_River"));
 auto* Falls=WaterLayer(TEXT("/Game/Environment/MindControl/M_Waterfall.M_Waterfall"));
 auto* SeaMaterial=WaterLayer(TEXT("/Game/Environment/MindControl/M_OpenSea.M_OpenSea"));
 auto* Canal=WaterLayer(TEXT("/Game/Environment/MindControl/M_RavenCanal.M_RavenCanal"));
 DisableTemplateGround(GetWorld());
 // Supply the mobile renderer with a real IsSky surface enclosing the ocean.
 auto* SkyMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_MobileAtmosphereSky.M_MobileAtmosphereSky"));
 auto* SkySphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 TWeakObjectPtr<UMaterialInstanceDynamic> FairSky;
 if(SkyMaterial && SkySphere)
 {
  auto* Dome=GetWorld()->SpawnActor<AStaticMeshActor>(FVector::ZeroVector,FRotator::ZeroRotator);
  if(Dome)
  {
   Dome->Tags.Add(TEXT("MobileAtmosphereSky"));
   auto* Mesh=Dome->GetStaticMeshComponent();
   Mesh->SetMobility(EComponentMobility::Movable);
   Mesh->SetStaticMesh(SkySphere);
   Mesh->SetMaterial(0,SkyMaterial);
   FairSky=Mesh->CreateDynamicMaterialInstance(0);
   Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Mesh->SetCastShadow(false);
   Dome->SetActorScale3D(FVector(115000.f));
  }
 }
 else UE_LOG(LogTemp,Error,TEXT("Mobile atmosphere sky material or sphere missing"));
 bool bHasSun=false;
 for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
 {
  auto* Sun=Cast<UDirectionalLightComponent>(It->GetLightComponent());
  if(!Sun) continue;
  It->SetActorRotation(FRotator(-48.f,-35.f,0.f));
  Sun->SetIntensity(4.f);
  bHasSun=true;
 }
 if(!bHasSun)
 {
  auto* SunActor=GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-48.f,-35.f,0.f));
  if(SunActor) SunActor->GetLightComponent()->SetIntensity(4.f);
 }
 for(TActorIterator<ASkyLight> It(GetWorld());It;++It)
 {
  if(auto* Sky=It->GetLightComponent()) Sky->SetIntensity(1.5f);
 }
 if(FairSky.IsValid() || !WaterLayers.IsEmpty())
 {
  TArray<TWeakObjectPtr<UDirectionalLightComponent>> Sunlights;
  for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
   if(auto* Day=Cast<UDirectionalLightComponent>(It->GetLightComponent()))
    if(Day->Mobility==EComponentMobility::Movable) Sunlights.Add(Day);
  TArray<FLinearColor> DayColors;
  for(const auto& Lamp:Sunlights) DayColors.Add(Lamp->GetLightColor());
  FTimerHandle TwilightTimer;
  GetWorld()->GetTimerManager().SetTimer(TwilightTimer,FTimerDelegate::CreateWeakLambda(this,
   [this,FairSky,WaterLayers,Sunlights,DayColors,Last=-1.f,LastNight=-1.f]() mutable
   {
    auto* Walker=UGameplayStatics::GetPlayerPawn(this,0);
    if(!Walker) return;
    const FVector Feet=Walker->GetActorLocation();
    const float Distance=FVector::Dist2D(Feet,FVector(CryptWorld::RavenMarketX,0,Feet.Z));
    const auto* Hero=Cast<ACryptHero>(Walker);
    const float Night=Hero?Hero->NightFactor():0.f;
    const float Blend=FMath::Max(Night,FMath::SmoothStep(0.f,1.f,(5100.f-Distance)/3000.f));
    if(Last==Blend && LastNight==Night) return;
    LastNight=Night;
    Last=Blend;
    for(const auto& Layer:WaterLayers)
     if(Layer.IsValid()) Layer->SetScalarParameterValue(TEXT("CanalNight"),Night);
    if(FairSky.IsValid())
    {
     FairSky->SetScalarParameterValue(TEXT("MarketEvening"),Blend);
     FairSky->SetScalarParameterValue(TEXT("CanalNight"),Night);
    }
    for(int32 I=0;I<Sunlights.Num();++I)
    {
     auto* Lamp=Sunlights[I].Get();
     if(!Lamp) continue;
     Lamp->SetIntensity(4.f-1.58f*Blend-.92f*Night);
     const FLinearColor Evening(1.f,1.f-.235f*Blend,1.f-.415f*Blend);
     Lamp->SetLightColor(DayColors[I]*FMath::Lerp(Evening,FLinearColor(.52f,.67f,1.f),Night));
    }
   }),.125f,true);
 }
 auto* Overworld=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_FrontierGround.M_FrontierGround"));
 CreateTerrain(GetWorld(),Grass,Dirt,Overworld,Cobble);
 CreateWater(GetWorld(),River,Falls);
 CreateRavenshollowWater(GetWorld(),River,Canal);
 CreateFordSpring(GetWorld(),Falls);
 CreateGravehollowPool(GetWorld(),River);
 CreateOceanFleet(this,SeaMaterial?SeaMaterial:River);
 // Keep movement inside the finished terrain while the surrounding hills continue past the boundary.
 for(const float Side : {-1.f,1.f})
 {
  for(const bool bAlongX : {false,true})
  {
   constexpr double WidthX=Frontier::MaxX-Frontier::MinX,WidthY=Frontier::MaxY-Frontier::MinY;
   const double WallX=Frontier::MinX+WidthX*.5+(bAlongX?0.:Side*(WidthX*.5-80.));
   const double WallY=Frontier::MinY+WidthY*.5+(bAlongX?Side*(WidthY*.5-80.):0.);
   auto* Boundary=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(WallX,WallY,3000),FRotator::ZeroRotator);
   if(!Boundary) continue;
   auto* Collision=Boundary->GetStaticMeshComponent();
   Collision->SetMobility(EComponentMobility::Movable);
   Collision->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
   Collision->SetCollisionProfileName(TEXT("BlockAll"));
   Boundary->SetActorScale3D(bAlongX?FVector(WidthX/100.,1,180):FVector(1,WidthY/100.,180));
   Boundary->SetActorHiddenInGame(true);
   Collision->SetMobility(EComponentMobility::Static);
  }
 }
 UMaterialInterface* Stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_CastleStone.M_CastleStone"));
 UMaterialInterface* RoadMaterial=Cobble?Cobble:Stone?Stone:Dirt?Dirt:Grass;
 // Wilderness stones and ruined pillars beside the approach.
 for(int32 i=0;i<10;++i)
 {
  const float X=-3100+i*420.f;
  const float Y=(i%2==0?1.f:-1.f)*(600.f+(i%3)*220.f);
  PlaceBlock(FVector(X,Y,75),FVector(1.2f,1.2f,2.5f+(i%3)),FRotator::ZeroRotator,Stone);
 }
 PlaceBlock(FVector(-6050,0,-25),FVector(11,4,.10),FRotator::ZeroRotator,RoadMaterial);
 const float DistrictNorth=CryptSettlements::DistrictNorth;
 PlaceBlock(FVector(-6400,DistrictNorth*.5f,-12),FVector(4.f,DistrictNorth/100.f,.14f),
  FRotator::ZeroRotator,RoadMaterial);
 const FVector TownOffset(0,CryptWorld::TownNorth,0);
 const FVector RuinOffset(CryptWorld::RuinOffsetX,0,0);
 const float TownRoad=CryptWorld::TownRoadX;
 PlaceBlock(FVector(TownRoad,CryptWorld::TownNorth*.5f+100.f,-10),
  FVector(3.8,(CryptWorld::TownNorth-200.f)/100.,.16),FRotator::ZeroRotator,RoadMaterial);
 PlaceBlock(FVector(TownRoad-170.f,CryptWorld::TownNorth,-9),
  FVector(3.5,3.8,.17),FRotator::ZeroRotator,RoadMaterial);
 CryptSettlements::SpawnMerchant(GetWorld(),FVector(2400,435,25)+TownOffset,20);
 CryptSettlements::Build(GetWorld(),Grass,Stone,RoadMaterial,Dirt?Dirt:Stone,-20.f,River,Falls);
 {
  using namespace CryptDungeons;
  auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  const auto Accent=[&](FLinearColor Color) -> UMaterialInterface*
  {
   if(!Base) return Stone;
   auto* Material=UMaterialInstanceDynamic::Create(Base,this);
   Material->SetVectorParameterValue(TEXT("Color"),Color);
   return Material;
  };
  const auto Block=[&](FVector P,FVector Size,UMaterialInterface* Material)
  {
   PlaceBlock(P,Size/100.,FRotator::ZeroRotator,Material,Cube);
  };
  const auto Sign=[&](FVector Location,const TCHAR* Title,float Size)
  {
   auto* Actor=GetWorld()->SpawnActor<AActor>(Location,FRotator::ZeroRotator);
   if(!Actor) return;
   auto* Label=NewObject<UTextRenderComponent>(Actor);
   Actor->SetRootComponent(Label);
   Actor->AddInstanceComponent(Label);
   Label->RegisterComponent();
   Label->SetWorldLocationAndRotation(Location,FRotator(0,180,0));
   Label->SetHorizontalAlignment(EHTA_Center);
   Label->SetWorldSize(Size);
   Label->SetText(FText::FromString(Title));
  };
  auto* Boulder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  auto* Trunk=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  auto* Bark=Accent(FLinearColor(.099,.064,.038));
  auto* ForestSpruce=Ford::Canopy(Ford::Spruce);
  auto* Torch=Accent(FLinearColor(1,.32,.047));
  auto* Rune=Accent(FLinearColor(.39,.78,1));
  const auto SurfaceEntrance=[&](int32 Index,UMaterialInterface* Mark)
  {
   const FVector Origin=Entrance(Index);
   const bool bForest=Index==1 || Index==8 || Index==6;
   const bool bCutStone=Index==0 || Index==2 || Index==5 || Index==9;
   const bool bRunes=Index==4 || Index==9;
   const bool bSinkhole=Index==8;
   const TCHAR* MeshName=bSinkhole?TEXT("ForestBasin"):bRunes?TEXT("RuneGate"):
    bCutStone?TEXT("CliffTomb"):TEXT("CaveMouth");
   const FString MeshPath=FString::Printf(TEXT("/Game/Characters/Town/Entrances/%s.%s"),MeshName,MeshName);
   auto* Sculpt=LoadObject<UStaticMesh>(nullptr,*MeshPath);
   if(Sculpt)
   {
    // Use the sculpt as side masonry. The collision-built arch owns the opening.
    if(auto* RockFace=GetWorld()->SpawnActor<AStaticMeshActor>(Origin+FVector(35,640,0),FRotator(0,90,0)))
    {
     auto* Visual=RockFace->GetStaticMeshComponent();
     Visual->SetMobility(EComponentMobility::Movable);
     Visual->SetStaticMesh(Sculpt);
     Visual->SetCollisionProfileName(TEXT("BlockAll"));
     if(Stone) Visual->SetMaterial(0,Stone);
     Visual->SetMobility(EComponentMobility::Static);
    }
   }
   FRandomStream Random(317+Index*97);
   const auto Rock=[&](FVector Offset,FVector Size)
   {
    PlaceBlock(Origin+Offset,Size/100.,FRotator(Random.FRandRange(-14,14),
       Random.FRandRange(-18,18),Random.FRandRange(-12,12)),Stone,Boulder);
   };
   const auto Tree=[&](double DX,double DY)
   {
    const double X=Origin.X+DX, Y=Origin.Y+DY;
    const double Ground=TerrainHeight(X,Y);
    const float H=Random.FRandRange(580,900);
    GatheringWorld::Tree(GetWorld(),FVector(X,Y,Ground),45.);
    // Keep a narrow harvesting collider at the entrance. Sculpted
    // boughs can overhang the approach without blocking a player.
    if(auto* StemActor=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(X,Y,Ground+H*.5),FRotator(3,0,0)))
    {
     auto* StemMesh=StemActor->GetStaticMeshComponent();
     StemMesh->SetMobility(EComponentMobility::Movable);
     StemMesh->SetStaticMesh(Trunk);
     StemMesh->SetCollisionProfileName(TEXT("BlockAll"));
     StemMesh->SetVisibility(false);
     StemMesh->SetCastShadow(false);
     StemActor->SetActorScale3D(FVector(.45,.45,H/100.));
     StemMesh->SetMobility(EComponentMobility::Static);
    }
    if(ForestSpruce)
     if(auto* SpruceActor=GetWorld()->SpawnActor<AStaticMeshActor>(FVector(X,Y,Ground-6.),FRotator(0,H*3.,0)))
     {
      auto* SpruceMesh=SpruceActor->GetStaticMeshComponent();
      SpruceMesh->SetMobility(EComponentMobility::Movable);
      SpruceMesh->SetStaticMesh(ForestSpruce);
      SpruceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
      SpruceActor->SetActorScale3D(FVector(H/Ford::Height[Ford::Spruce]));
      SpruceMesh->SetCullDistance(11500.f);
      SpruceMesh->SetMobility(EComponentMobility::Static);
     }
   };

   if(bForest)
   {
    for(int32 T=0;T<12;++T)
    {
     const double Side=T%2?1.:-1.;
     Tree(Random.FRandRange(-570,830),Side*Random.FRandRange(370,850));
    }
   }
   for(int32 R=0;R<14;++R)
   {
    const double Side=R%2?1.:-1.;
    const double OffsetX=Random.FRandRange(-425,810);
    const double OffsetY=Side*Random.FRandRange(370,785);
    const double Ground=TerrainHeight(Origin.X+OffsetX,Origin.Y+OffsetY);
    const float Size=Random.FRandRange(65,225);
    Rock(FVector(OffsetX,OffsetY,Ground-Origin.Z+Size*.26),FVector(Size*1.22,Size,Size*.75));
   }

   if(bSinkhole)
   {
    for(double Side : {-1.,1.})
     for(int32 R=0;R<5;++R)
      Rock(FVector(-140+R*80,Side*(260+R*15),28),FVector(138,128,109));

   }
   else if(bCutStone)
   {
    // Recessed lintel and stepped jambs on a textured escarpment.
    for(const double Side : {-1.,1.})
    {
     Rock(FVector(190,Side*365,151),FVector(670,364,439));
     Rock(FVector(230,Side*457,250),FVector(583,285,438));
     Block(Origin+FVector(-3,Side*197,121),FVector(126,61,255),Stone);
     if(!Sculpt) Block(Origin+FVector(-37,Side*237,109),FVector(104,35,229),Stone);
     Block(Origin+FVector(-17,Side*216,18),FVector(151,85,41),Stone);
    }
    Block(Origin+FVector(-3,0,263),FVector(160,354,52),Stone);
    Block(Origin+FVector(-18,0,297),FVector(164,421,29),Stone);
    Rock(FVector(190,0,438),FVector(673,752,229));
   }
   else
   {
    // Layered boulders form an irregular arch without filling its opening.
    for(const double Side : {-1.,1.})
    {
     Rock(FVector(131,Side*295,123),FVector(462,235,327));
     Rock(FVector(163,Side*346,157),FVector(469,295,360));
     Rock(FVector(209,Side*254,258),FVector(449,195,157));
    }
    Rock(FVector(138,0,387),FVector(448,490,169));
    Rock(FVector(362,0,450),FVector(444,565,166));
   }

   if(!bSinkhole)
   {
    for(int32 Step=0;Step<3;++Step)
    {
     const double X=Origin.X-193+Step*69;
     const double Ground=TerrainHeight(X,Origin.Y);
     Block(FVector(X,Origin.Y,Ground+1),FVector(62,220,20),RoadMaterial);
    }
   }

   for(const double Side : {-1.,1.})
   {
    if(bRunes)
    {
     // Original angular glyphs inset along each edge, visible from the trail.
     for(int32 Row=0;Row<4;++Row)
     {
      const FVector Glyph=Origin+FVector(-114,Side*202,77+Row*43);
      Block(Glyph,FVector(3,5,27),Rune);
      PlaceBlock(Glyph+FVector(0,Side*8,4),FVector(.03,.22,.035),FRotator(0,0,Side*36),Rune,Cube);
      PlaceBlock(Glyph+FVector(0,-Side*5,-7),FVector(.03,.18,.035),FRotator(0,0,-Side*43),Rune,Cube);
     }
    }
    else if(!bSinkhole)
    {
     const FVector Brazier=Origin+FVector(-82,Side*245,79);
     PlaceBlock(Brazier,FVector(.19,.19,.91),FRotator::ZeroRotator,Bark,Trunk);
     PlaceBlock(Brazier+FVector(0,0,51),FVector(.32,.32,.24),FRotator::ZeroRotator,Stone,Boulder);
     PlaceBlock(Brazier+FVector(0,0,70),FVector(.13,.13,.39),FRotator(13,0,0),Torch,Boulder);
     if(auto* Light=GetWorld()->SpawnActor<APointLight>(Brazier+FVector(-25,0,78),FRotator::ZeroRotator))
     {
      auto* Lamp=Light->FindComponentByClass<UPointLightComponent>();
      if(!Lamp) continue;
      Lamp->SetMobility(EComponentMobility::Movable);
      Lamp->SetIntensity(1200);
      Lamp->SetLightColor(FLinearColor(1.f,.42f,.18f));
      Lamp->SetAttenuationRadius(285);
      Lamp->SetCastShadows(false);
     }
    }
   }
   const double SignX=Origin.X-225;
   const double SignY=Origin.Y-193;
   const FVector SignPost(SignX,SignY,TerrainHeight(SignX,SignY));
   Block(SignPost+FVector(0,0,57),FVector(12,12,114),Bark);
   Block(SignPost+FVector(0,0,115),FVector(9,224,34),Mark);
   Sign(SignPost+FVector(-9,0,115),Chambers[Index].Name,21);
  };
  const auto PassageLamp=[&](FVector Position,FLinearColor Tint)
  {
   if(auto* Light=GetWorld()->SpawnActor<APointLight>(Position,FRotator::ZeroRotator))
   {
    if(auto* Lamp=Light->FindComponentByClass<UPointLightComponent>())
    {
     Lamp->SetMobility(EComponentMobility::Movable);
     Lamp->SetIntensity(4950);
     Lamp->SetLightColor(Tint);
     Lamp->SetAttenuationRadius(1875);
     Lamp->SetCastShadows(false);
    }
   }
  };
  for(int32 I=0;I<Count;++I)
  {
   const auto& Definition=Chambers[I];
   auto* Mark=Accent(Definition.Accent);
   SurfaceEntrance(I,Mark);
   const FVector Center=Room(I);
   const FVector Mouth=Entrance(I);
   const double East=Mouth.X+RampLength;
   const double HalfWidth=RampHalfWidth;
   // The thick stone slab uses the engine cube's simple collision. Align its
   // top face to both thresholds so the hero can descend and climb back out.
   constexpr double SlabThickness=44.;
   const FVector End(East,Mouth.Y,Center.Z);
   const FVector Run=End-Mouth;
   const FRotator Pitch=Run.Rotation();
   const FVector SlabCenter=(Mouth+End)*.5-Pitch.RotateVector(FVector(0,0,SlabThickness*.5));
   PlaceBlock(SlabCenter,FVector(Run.Size(),2*HalfWidth,SlabThickness)/100.,Pitch,Stone,Cube);

   constexpr double PassageHeadroom=300.;
   constexpr double RoofThickness=56.;
   const FVector RoofCenter=(Mouth+End)*.5+FVector(0,0,PassageHeadroom)
      +Pitch.RotateVector(FVector(0,0,RoofThickness*.5));
   PlaceBlock(RoofCenter,FVector(Run.Size(),2*HalfWidth+48.,RoofThickness)/100.,Pitch,Stone,Cube);

   for(int32 Section=0;Section<10;++Section)
   {
    const double Fraction=(Section+.5)/10.;
    const double X=Mouth.X+RampLength*Fraction;
    const double Bottom=FMath::Lerp(Mouth.Z,Center.Z,(Section+1)/10.)-30;
    for(double Side : {-1.,1.})
    {
     const double Y=Mouth.Y+Side*(HalfWidth+10);
     const double RoofTop=FMath::Lerp(Mouth.Z,Center.Z,Section/10.)+PassageHeadroom+RoofThickness+8.;
     const double Top=FMath::Max(RoofTop,GetGroundHeight(X,Y)+40);
     Block(FVector(X,Y,(Bottom+Top)*.5),FVector(RampLength/10.,24,Top-Bottom),Stone);
    }
   }

   Block(Center+FVector(0,0,-25),FVector(2*RoomHalfLength,2*RoomHalfWidth,50),Stone);
   Block(Center+FVector(0,0,CeilingHeight+22),FVector(2*RoomHalfLength,2*RoomHalfWidth,44),Stone);
   for(double Side : {-1.,1.})
   {
    Block(Center+FVector(0,Side*RoomHalfWidth,CeilingHeight*.5),FVector(2*RoomHalfLength,35,CeilingHeight),Stone);
    const double Wing=RoomHalfWidth-HalfWidth;
    Block(FVector(East+6,Center.Y+Side*(HalfWidth+Wing*.5),Center.Z+CeilingHeight*.5),FVector(22,Wing,CeilingHeight),Stone);
   }
   const double LintelBottom=PassageHeadroom-15.;
   Block(FVector(East+6,Center.Y,Center.Z+(CeilingHeight+LintelBottom)*.5),
         FVector(22,2*HalfWidth+12,CeilingHeight-LintelBottom),Stone);
   Block(Center+FVector(RoomHalfLength,0,CeilingHeight*.5),FVector(32,2*RoomHalfWidth,CeilingHeight),Stone);
   for(double Fraction : {.20,.52,.84})
   {
    const FVector Point=FMath::Lerp(Mouth,End,Fraction);
    PassageLamp(Point+FVector(0,0,245),FLinearColor(1.f,.58f,.32f));
   }
   // Each carved passage joins two cells in a spanning tree. The boss arena
   // has one entrance, at the east-side cell furthest from the ramp by foot.
   constexpr int32 Columns=19, Rows=11, Cells=Columns*Rows;
   constexpr double WallThickness=62.;
   const double MazeEnd=Center.X+RoomHalfLength*.47;
   const double CellWidth=(MazeEnd-East)/Columns;
   const double CellDepth=2*RoomHalfWidth/Rows;
   const double SouthEdge=Center.Y-RoomHalfWidth;
   const auto CellPoint=[&](int32 Cell)
   {
    return FVector(East+(Cell%Columns+.5)*CellWidth,SouthEdge+(Cell/Columns+.5)*CellDepth,Center.Z);
   };

   int32 Parent[Cells], Depth[Cells]{};
   for(int32& Value : Parent) Value=INDEX_NONE;
   const int32 Start=(Rows/2)*Columns;
   Parent[Start]=Start;
   TArray<int32> Stack;
   Stack.Reserve(Cells);
   Stack.Add(Start);
   FRandomStream MazeRandom(7139+I*389);
   while(!Stack.IsEmpty())
   {
    const int32 Cell=Stack.Last();
    const int32 X=Cell%Columns, Y=Cell/Columns;
    int32 Neighbors[4], Available=0;
    if(X>0 && Parent[Cell-1]==INDEX_NONE) Neighbors[Available++]=Cell-1;
    if(X+1<Columns && Parent[Cell+1]==INDEX_NONE) Neighbors[Available++]=Cell+1;
    if(Y>0 && Parent[Cell-Columns]==INDEX_NONE) Neighbors[Available++]=Cell-Columns;
    if(Y+1<Rows && Parent[Cell+Columns]==INDEX_NONE) Neighbors[Available++]=Cell+Columns;
    if(Available==0)
    {
     Stack.Pop();
     continue;
    }
    const int32 Next=Neighbors[MazeRandom.RandRange(0,Available-1)];
    Parent[Next]=Cell;
    Depth[Next]=Depth[Cell]+1;
    Stack.Add(Next);
   }

   int32 ExitCell=Columns-1;
   for(int32 Row=1;Row<Rows;++Row)
   {
    const int32 EdgeCell=(Row+1)*Columns-1;
    if(Depth[EdgeCell]>Depth[ExitCell]) ExitCell=EdgeCell;
   }
   TArray<int32> BossRoute;
   for(int32 Cell=ExitCell;Cell!=Start;Cell=Parent[Cell]) BossRoute.Add(Cell);
   BossRoute.Add(Start);

   // GameMode is hidden in game, which left its wall collision active but invisible.
   auto* MazeActor=GetWorld()->SpawnActor<AActor>();
   UHierarchicalInstancedStaticMeshComponent* Walls=nullptr;
   if(MazeActor)
   {
    MazeActor->SetActorHiddenInGame(false);
    Walls=NewObject<UHierarchicalInstancedStaticMeshComponent>(MazeActor,TEXT("VisibleMazeWalls"));
    MazeActor->SetRootComponent(Walls);
    MazeActor->AddInstanceComponent(Walls);
    Walls->SetStaticMesh(Cube);
    if(Stone) Walls->SetMaterial(0,Stone);
    Walls->SetCollisionProfileName(TEXT("BlockAll"));
    Walls->SetMobility(EComponentMobility::Static);
    Walls->RegisterComponent();
   }
   const auto Wall=[&](FVector Floor,FVector Size)
   {
    const FVector Position=Floor+FVector(0,0,Size.Z*.5);
    if(Walls) Walls->AddInstance(FTransform(FRotator::ZeroRotator,Position,Size/100.),true);
    else Block(Position,Size,Stone);
   };
   const int32 FirstTurn=Start+2;
   const int32 NextCell=FirstTurn+(I%2==0?Columns:-Columns);
   const auto IsEntranceEdge=[Start,FirstTurn,NextCell](int32 A,int32 B)
   {
    return (B==A+1 && (A==Start || A==Start+1)) ||
      (A==FMath::Min(FirstTurn,NextCell) && B==FMath::Max(FirstTurn,NextCell));
   };
   const auto Connected=[&](int32 A,int32 B)
   {
    return Parent[A]==B || Parent[B]==A || IsEntranceEdge(FMath::Min(A,B),FMath::Max(A,B));
   };
   int32 SecretCount=0;
   for(int32 Cell=0;Cell<Cells;++Cell)
   {
    const FVector Floor=CellPoint(Cell);
    if(Cell%Columns+1<Columns && !Connected(Cell,Cell+1))
    {
     const FVector Edge=Floor+FVector(CellWidth*.5,0,0);
     const bool bSecret=SecretCount<3 && Depth[Cell]>10 && FMath::Abs(Depth[Cell]-Depth[Cell+1])>12;
     if(bSecret)
     {
      // Each course has chipped edges on both sides. Only the central
      // breakaway slab disappears. The surviving masonry is collidable.
      auto* Secret=GetWorld()->SpawnActor<AStaticMeshActor>(Edge+FVector(0,0,PassagePlan::Height*.5),FRotator::ZeroRotator);
      if(Secret)
      {
       const int32 SealId=I*3+SecretCount++;
       for(int32 Row=0;Row<PassagePlan::Rows;++Row)
        for(int32 Side : {-1,1})
        {
         const double Inner=PassagePlan::Edge(Row,Side,SealId);
         const double Width=CellDepth*.5-Inner;
         Wall(Edge+FVector(0,Side*(Inner+Width*.5),Row*PassagePlan::Course),
              FVector(WallThickness,Width,PassagePlan::Course));
        }
       Wall(Edge+FVector(0,0,PassagePlan::Height),FVector(WallThickness,CellDepth,CeilingHeight-PassagePlan::Height));
       auto* Panel=Secret->GetStaticMeshComponent();
       Panel->SetMobility(EComponentMobility::Movable);
       Panel->SetStaticMesh(Cube);
       Panel->SetMaterial(0,Stone);
       Panel->SetCollisionProfileName(TEXT("BlockAll"));
       Secret->SetActorScale3D(FVector(PassagePlan::Thickness,PassagePlan::Width,PassagePlan::Height)/100.);
       Secret->Tags.Add(TEXT("DungeonSecret"));
       Secret->Tags.Add(FName(*FString::FromInt(SealId)));
       PassageBlast::Mark(Secret,false);
       PassageSeals.Add(Secret);
      }
      else Wall(Edge,FVector(WallThickness,CellDepth,CeilingHeight));
     }
     else Wall(Edge,FVector(WallThickness,CellDepth,CeilingHeight));
    }
    if(Cell/Columns+1<Rows && !Connected(Cell,Cell+Columns))
     Wall(Floor+FVector(0,CellDepth*.5,0),FVector(CellWidth,WallThickness,CeilingHeight));
    // Partial walls make doorways between selected cells, leaving 3.4 m clear.
    constexpr double Opening=340.;
    if((Cell+I)%4==0 && Cell%Columns+1<Columns && Connected(Cell,Cell+1) && !IsEntranceEdge(Cell,Cell+1))
    {
     const double Wing=(CellDepth-Opening)*.5;
     for(double Side : {-1.,1.})
      Wall(Floor+FVector(CellWidth*.5,Side*(Opening+Wing)*.5,0),FVector(WallThickness,Wing,CeilingHeight));
    }
    if((Cell+I*3)%5==0 && Cell/Columns+1<Rows && Connected(Cell,Cell+Columns) && !IsEntranceEdge(Cell,Cell+Columns))
    {
     const double Wing=(CellWidth-Opening)*.5;
     for(double Side : {-1.,1.})
      Wall(Floor+FVector(Side*(Opening+Wing)*.5,CellDepth*.5,0),FVector(Wing,WallThickness,CeilingHeight));
    }

    // Light junctions and vary side alcoves without marking the solution path.
    int32 Degree=0;
    if(Cell%Columns>0 && Connected(Cell,Cell-1)) ++Degree;
    if(Cell%Columns+1<Columns && Connected(Cell,Cell+1)) ++Degree;
    if(Cell/Columns>0 && Connected(Cell,Cell-Columns)) ++Degree;
    if(Cell/Columns+1<Rows && Connected(Cell,Cell+Columns)) ++Degree;
    if(Degree>=3 || (Cell+I*7)%9==0)
     PassageLamp(Floor+FVector(0,0,480),Degree>=3?Definition.Accent:FLinearColor(1.f,.50f,.23f));
    if(Degree==1 && (Cell<Start || Cell>FirstTurn) && Cell!=NextCell && Cell!=ExitCell && (Cell+I)%3==0)
     Block(Floor+FVector(0,0,29),FVector(148,148,58),Mark);
   }

   PassageLamp(CellPoint(Start)+FVector(0,0,480),FLinearColor(1.f,.58f,.31f));
   PassageLamp(CellPoint(Start+1)+FVector(0,0,480),FLinearColor(1.f,.58f,.31f));
   const FVector Passage=CellPoint(FirstTurn);
   const FVector TurningCell=CellPoint(NextCell);
   PassageLamp(FMath::Lerp(Passage,TurningCell,.6)+FVector(0,0,480),FLinearColor(1.f,.62f,.33f));
   Sign(FMath::Lerp(Passage,TurningCell,.45)+FVector(0,0,305),TEXT("Maze passage"),26);
   const double DoorY=CellPoint(ExitCell).Y;
   constexpr double DoorHalfWidth=180.;
   const double SouthSpan=DoorY-DoorHalfWidth-SouthEdge;
   const double NorthSpan=Center.Y+RoomHalfWidth-DoorY-DoorHalfWidth;
   Wall(FVector(MazeEnd,SouthEdge+SouthSpan*.5,Center.Z),FVector(WallThickness,SouthSpan,CeilingHeight));
   Wall(FVector(MazeEnd,DoorY+DoorHalfWidth+NorthSpan*.5,Center.Z),FVector(WallThickness,NorthSpan,CeilingHeight));
   Block(FVector(MazeEnd,DoorY,Center.Z+(CeilingHeight+310)*.5),
      FVector(WallThickness,2*DoorHalfWidth,CeilingHeight-310),Stone);
   Sign(FVector(MazeEnd-WallThickness*.5-3,DoorY,Center.Z+355),TEXT("Boss chamber"),30);

   const double ArenaLength=Center.X+RoomHalfLength-MazeEnd;
   const FVector Arena(MazeEnd+ArenaLength*.56,Center.Y,Center.Z);
   for(double Side : {-1.,1.})
   {
    for(double Along : {-.27,0.,.27})
    {
     const FVector Row=Arena+FVector(ArenaLength*Along,Side*RoomHalfWidth*.49,0);
     Wall(Row,FVector(160,160,CeilingHeight));
     PassageLamp(Row+FVector(0,-Side*150,475),Definition.Accent);
    }
   }
   PassageLamp(Arena+FVector(0,0,525),FLinearColor(1.f,.62f,.36f));

   const FVector Encounter[]={
    CellPoint(BossRoute[BossRoute.Num()*3/4])+FVector(0,0,95),
    CellPoint(BossRoute[BossRoute.Num()/2])+FVector(0,0,95),
    CellPoint(BossRoute[BossRoute.Num()/4])+FVector(0,0,95),
    Arena+FVector(0,0,95)
   };
   for(int32 Slot=0;Slot<UE_ARRAY_COUNT(Encounter);++Slot)
   {
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
    if(auto* Enemy=GetWorld()->SpawnActor<ACryptMonster>(Encounter[Slot],FRotator::ZeroRotator,Spawn))
    {
     Enemy->SaveId=EnemyId(I,Slot);
     Enemy->ConfigureCreature(Definition.Enemies[Slot],I,Slot==UE_ARRAY_COUNT(Encounter)-1);
    }
   }
  }
 }

 // The original keep now forms the five lower floors of Ravenshollow citadel.
 const FVector CastleCenter(CryptWorld::Castle.X,0,0);
 const auto Masonry=[this,Stone,CastleCenter](FVector At,FVector Size,FRotator Rot=FRotator::ZeroRotator)
 {
  PlaceBlock(CastleCenter+At,Size/100.,Rot,Stone);
 };
 // Curtain walls, leaving a single guarded western gateway.
 for(float Side:{-1.f,1.f})
 {
  Masonry(FVector(0,Side*1200,330),FVector(2400,135,700));
  Masonry(FVector(0,Side*1200,685),FVector(2400,180,35));
  for(int32 I=-10;I<=10;I++)
   Masonry(FVector(I*110,Side*1200,750),FVector(60,165,110));
 }
 Masonry(FVector(1200,0,330),FVector(135,2400,700));
 for(int32 I=-10;I<=10;++I)
  Masonry(FVector(1200,I*110,750),FVector(165,60,110));
 for(float Side:{-1.f,1.f})
 {
  Masonry(FVector(-1200,Side*755,330),FVector(135,890,700));
  for(int32 I=4;I<=10;++I) Masonry(FVector(-1200,Side*I*110,750),FVector(165,60,110));
  Masonry(FVector(-1200,Side*340,330),FVector(230,130,700));
 }
 Masonry(FVector(-1200,0,590),FVector(200,690,220));
 // Keep the old island foundations. The higher palace springs from these towers.
 const bool bUpperKeep=RavenCitadel::Spawn(GetWorld(),CastleCenter,Stone,Cobble);
 for(float X:{-1200.f,1200.f}) for(float Y:{-1200.f,1200.f})
 {
  Masonry(FVector(X,Y,450),FVector(410,410,940));
  Masonry(FVector(X,Y,925),FVector(475,475,55));
  for(float Z:{100.f,430.f,750.f}) Masonry(FVector(X,Y,Z),FVector(435,435,25));
 }
 // Open courtyard with access from gate to keep.
 Masonry(FVector(-980,0,-3),FVector(400,540,34));
 // Visible stone steps have independent smooth walkable collision. Alternating
 // parallel flights never cross each other at head height.
 auto* StairCube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 const auto StairPiece=[&](FVector Center,FVector Size,FRotator Rot,bool bRamp)
 {
  auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(CastleCenter+Center,Rot);
  if(!A || !StairCube) return;
  auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);
  C->SetStaticMesh(StairCube);C->SetMaterial(0,Stone);
  C->SetCollisionEnabled(bRamp?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
  if(bRamp) { C->SetCollisionProfileName(TEXT("BlockAll")); A->SetActorHiddenInGame(true);C->SetCastShadow(false); }
  A->SetActorScale3D(Size/100.);C->SetMobility(EComponentMobility::Static);
 };
 const auto StairFlight=[&](FVector Bottom,FVector Top,float Width,int32 Steps)
 {
  const FVector Delta=Top-Bottom;
  const FVector Horizontal(Delta.X,Delta.Y,0);
  const float Tread=Horizontal.Size()/Steps;
  const float Rise=Delta.Z/Steps;
  for(int32 I=0;I<Steps;++I)
  {
   const float Height=(I+1)*Rise;
   const FVector At=Bottom+Horizontal*((I+.5)/Steps)+FVector(0,0,Height*.5f);
   StairPiece(At,FVector(Tread+1.f,Width,Height),Horizontal.Rotation(),false);
  }
  const FRotator Angle=Delta.Rotation();
  const FVector Normal=FRotationMatrix(Angle).GetUnitAxis(EAxis::Z);
  StairPiece((Bottom+Top)*.5-Normal*6,FVector(Delta.Size(),Width,12),Angle,true);
 };
 // Real five floors with accessible switchback stairs; no solid block filling the keep.
 constexpr float Storey=360.f;
 for(int32 Level=0;Level<5;++Level)
 {
  const float Z=Level*Storey;
  // External shell has a west doorway on level zero.
  for(float Side:{-1.f,1.f})
  {
   // Actual narrow window embrasures on upper floors, with stone lintels/sills.
   if(Level==0) Masonry(FVector(0,Side*700,Z+170),FVector(1500,40,340));
   else
   {
    for(float X:{-540.f,0.f,540.f}) Masonry(FVector(X,Side*700,Z+170),FVector(X==0?400:420,40,340));
    for(float X:{-270.f,270.f})
    {
     Masonry(FVector(X,Side*700,Z+62),FVector(150,40,124));
     Masonry(FVector(X,Side*700,Z+291),FVector(150,40,98));
     Masonry(FVector(X,Side*705,Z+125),FVector(190,65,18));
    }
   }
   if(Level==0 && Side<0)
   {
    for(float S:{-1.f,1.f}) Masonry(FVector(-750,S*420,Z+170),FVector(45,560,340));
    Masonry(FVector(-750,0,Z+285),FVector(45,280,110));
   }
   else Masonry(FVector(Side*750,0,Z+170),FVector(45,1400,340));
   Masonry(FVector(Side*750,0,Z+350),FVector(65,1400,28));
  }
  // Main slab plus north/south landings. Reserve east stairwell and basement stair opening.
  if(Level==0)
  {
   constexpr double Left=PassagePlan::StairX-PassagePlan::StairWidth*.5;
   constexpr double Right=PassagePlan::StairX+PassagePlan::StairWidth*.5;
   Masonry(FVector((Left-750.)*.5,0,Z-10),FVector(Left+750.,1400,20));
   Masonry(FVector((Right+450.)*.5,0,Z-10),FVector(450.-Right,1400,20));
   Masonry(FVector(PassagePlan::StairX,(PassagePlan::StairTop-700.)*.5,Z-10),
           FVector(PassagePlan::StairWidth,700.+PassagePlan::StairTop,20));
   Masonry(FVector(PassagePlan::StairX,(PassagePlan::StairBottom+700.)*.5,Z-10),
           FVector(PassagePlan::StairWidth,700.-PassagePlan::StairBottom,20));
   Masonry(FVector(600,0,Z-10),FVector(300,1400,20));
  }
  else
  {
   Masonry(FVector(-190,0,Z-10),FVector(1120,1400,20));
   for(float Side:{-1.f,1.f}) Masonry(FVector(560,Side*600,Z-10),FVector(380,200,20));
   Masonry(FVector(365,0,Z+50),FVector(12,890,100));
  }
  if(Level<4 || bUpperKeep)
  {
   const bool bAscendingNorth=Level%2==0;
   const float Direction=bAscendingNorth?1.f:-1.f;
   const float Lane=bAscendingNorth?460.f:635.f;
   StairFlight(FVector(Lane,-Direction*500,Z),FVector(Lane,Direction*500,Z+Storey),162,22);
  }
  // Distinct room furnishings on each level, keeping all landings and corridors open.
  for(float Y:{-330.f,330.f})
  {
   Masonry(FVector(-180,Y,Z+42),FVector(220,110,84));
   Masonry(FVector(-180,Y,Z+89),FVector(240,125,12));
  }
  if(auto* Light=GetWorld()->SpawnActor<APointLight>(CastleCenter+FVector(0,0,Z+245),FRotator::ZeroRotator))
  {
   auto* L=Cast<UPointLightComponent>(Light->GetLightComponent());
   if(!L) continue;
   L->SetMobility(EComponentMobility::Movable);
   L->SetLightColor(FLinearColor(1.f,.65f,.32f));L->SetIntensity(2600);
   L->SetAttenuationRadius(920);L->SetCastShadows(false);
  }
 }
 // If a required mesh failed to load, seal the roof and stop the stairs
 // at the secret chamber. Otherwise the sixth floor has a real stair opening.
 if(!bUpperKeep) Masonry(FVector(0,0,1800),FVector(1540,1440,45));
 // The hidden stair ends before the back wall so a full capsule can turn on the landing.
 // The second flight descends through the cellar floor. Its landing
 // clears the old south wall, which remains intact as the lintel above.
 constexpr double PrisonLeft=RavenPrison::StairX-RavenPrison::StairWidth*.5;
 constexpr double PrisonRight=RavenPrison::StairX+RavenPrison::StairWidth*.5;
 Masonry(FVector((PrisonLeft-750.)*.5,0,-380),FVector(PrisonLeft+750.,1400,40));
 Masonry(FVector((PrisonRight+750.)*.5,0,-380),FVector(750.-PrisonRight,1400,40));
 Masonry(FVector(RavenPrison::StairX,(700.+RavenPrison::StairStart)*.5,-380),
         FVector(RavenPrison::StairWidth,700.-RavenPrison::StairStart,40));
 RavenUnder::Spawn(GetWorld(),CastleCenter,Stone,Cobble,PrisonGate,PrisonStone);
 SetPrisonState(false,false);
 for(float Side:{-1.f,1.f})
 {
  Masonry(FVector(Side*750,0,-190),FVector(45,1400,380));
  Masonry(FVector(0,Side*700,-190),FVector(1500,45,380));
 }
 StairFlight(FVector(PassagePlan::StairX,PassagePlan::StairBottom,-PassagePlan::Drop),
             FVector(PassagePlan::StairX,PassagePlan::StairTop,-2),PassagePlan::StairWidth,24);
 // The slope is a thin collision slab. Fill its underside so the player
 // cannot walk through the solid sides of the staircase from the cellar.
 for(int32 J=0;J<7;++J)
 {
  const double Span=PassagePlan::Run/8.;
  const double H=(7-J)*PassagePlan::Drop/8.-5.;
  Masonry(FVector(PassagePlan::StairX,PassagePlan::StairTop+(J+.5)*Span,H*.5-PassagePlan::Drop),
          FVector(PassagePlan::StairWidth-2.,Span,H));
 }
 if(auto* Light=GetWorld()->SpawnActor<APointLight>(CastleCenter+FVector(-250,480,-115),FRotator::ZeroRotator))
 {
  if(auto* Lamp=Light->FindComponentByClass<UPointLightComponent>())
  {
   Lamp->SetMobility(EComponentMobility::Movable);
   Lamp->SetIntensity(3800.f);
   Lamp->SetLightColor(FLinearColor(1.f,.57f,.24f));
   Lamp->SetAttenuationRadius(880.f);
   Lamp->SetCastShadows(false);
  }
 }
 auto* Shape=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* ShapeMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 const auto MovingPiece=[&](FVector At,FVector Size,FLinearColor Tint)->AStaticMeshActor*
 {
  auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(CastleCenter+At,FRotator::ZeroRotator);
  if(!A) return nullptr;
  auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Shape);
  C->SetCollisionProfileName(TEXT("BlockAll"));A->SetActorScale3D(Size/100.);
  if(ShapeMat) { auto* M=UMaterialInstanceDynamic::Create(ShapeMat,A);M->SetVectorParameterValue(TEXT("Color"),Tint);C->SetMaterial(0,M); }
  return A;
 };
 // Normal stone slab conceals the basement stair until discovered.
 auto* HiddenFloor=MovingPiece(FVector(PassagePlan::StairX,PassagePlan::StairY,-10),
                              FVector(PassagePlan::StairWidth,PassagePlan::Run,20),FLinearColor::White);
 if(HiddenFloor)
 {
  HiddenFloor->GetStaticMeshComponent()->SetMaterial(0,Stone);
  HiddenFloor->Tags.Add(TEXT("CastleHiddenFloor"));
  PassageBlast::Mark(HiddenFloor,true);
  PassageSeals.Add(HiddenFloor);
 }
 // Fifth-storey concealed chamber: divide the west side with a doorway.
 const float TopZ=4*Storey;
 Masonry(FVector(-380,-490,TopZ+170),FVector(40,420,340));
 Masonry(FVector(-380,390,TopZ+170),FVector(40,620,340));
 Masonry(FVector(-380,-100,TopZ+300),FVector(40,360,80));
 auto* Bookcase=MovingPiece(FVector(-380,-100,TopZ+130),FVector(42,360,260),FLinearColor(.20f,.09f,.035f));
 if(Bookcase)
 {
  for(int32 Row=0;Row<4;++Row)
   for(int32 Col=0;Col<8;++Col)
   {
    auto* Book=MovingPiece(FVector(-350,-250+Col*40,TopZ+35+Row*60),FVector(24,25,40),FLinearColor(.22f+.07f*(Col%3),.12f+.04f*(Row%3),.06f));
    if(Book) { Book->AttachToActor(Bookcase,FAttachmentTransformRules::KeepWorldTransform); Book->SetActorEnableCollision(false); }
   }
  auto* GoldChest=MovingPiece(FVector(-600,-100,TopZ+36),FVector(95,80,72),FLinearColor(.85f,.55f,.10f));
  FTimerHandle ShelfTimer;
  GetWorldTimerManager().SetTimer(ShelfTimer,FTimerDelegate::CreateWeakLambda(Bookcase,[this,Bookcase,GoldChest,CastleCenter,TopZ,PushTime=0.f]() mutable
  {
   auto* PC=GetWorld()->GetFirstPlayerController();
   auto* Hero=PC?Cast<ACryptHero>(PC->GetPawn()):nullptr;
   if(!Hero) return;
   const FVector P=Hero->GetActorLocation()-CastleCenter;
   const bool bPushing=!Hero->bInventoryOpen && P.X>-380 && P.X<-265 && FMath::Abs(P.Y+100)<170 && FMath::Abs(P.Z-TopZ-90)<120 && Hero->GetLastMovementInputVector().X<-.35;
   PushTime=bPushing?PushTime+.05f:0.f;
   if(!Hero->bBookshelfOpen && PushTime>=3.f && Hero->IsCoopGuest()){Hero->PushCoopShelf();PushTime=0.f;}
   if(!Hero->bBookshelfOpen && PushTime>=3.f && !Hero->IsCoopGuest()) { Hero->bBookshelfOpen=true; Hero->SecretNotice(TEXT("A concealed room opens.")); }
   const FVector Target=CastleCenter+FVector(-380,Hero->bBookshelfOpen?275:-100,TopZ+130);
   Bookcase->SetActorLocation(FMath::VInterpConstantTo(Bookcase->GetActorLocation(),Target,.05f,180.f));
   if(GoldChest)
   {
    if(Hero->bBookshelfOpen && !Hero->bBookshelfGoldClaimed && FVector::DistSquared(P,FVector(-600,-100,TopZ+90))<FMath::Square(125.))
    { Hero->bBookshelfGoldClaimed=true; Hero->AddTreasure(500); Hero->SecretNotice(TEXT("Found 500 gold!")); }
    GoldChest->SetActorHiddenInGame(Hero->bBookshelfGoldClaimed);
    GoldChest->SetActorEnableCollision(!Hero->bBookshelfGoldClaimed);
   }
  }),.05f,true);
 }
 // A single open ring avoids the duplicate translucent faces of flattened
 // cubes. Carry the same projected ripple coordinates around every corner.
 if(River)
 {
  if(auto* Moat=CreateSurface(GetWorld(),TEXT("CastleMoat"),false))
  {
   TArray<FVector> V,N;
   TArray<FVector2D> UV;
   TArray<int32> Faces;
   TArray<FLinearColor> Depth;
   for(double Radius:{1320.,1380.,1560.,1770.,1940.,2040.})
   {
    const int32 Base=V.Num();
    for(int32 Corner=0;Corner<4;++Corner)
    {
     const double X=(Corner==0 || Corner==3)?-Radius:Radius;
     const double Y=Corner<2?-Radius:Radius;
     V.Add(CastleCenter+FVector(X,Y,CryptWorld::MoatSurface));
     N.Add(FVector::UpVector);
     UV.Emplace(X/800.,Y/800.);
     Depth.Emplace(0.f,(Radius<1380. || Radius>1940.) ? 0.f : 1.f,0.f,1.f);
     if(Base==0) continue;
     const int32 A=Base+Corner,B=Base+(Corner+1)%4;
     Faces.Append({A-4,B-4,A,A,B-4,B});
    }
   }
   Moat->CreateMeshSection_LinearColor(0,V,Faces,N,UV,Depth,{},false);
   Moat->SetMaterial(0,River);
   Moat->SetCastShadow(false);
  }
 }
 // West drawbridge pivots about the wall-side hinge; automatic approach sensor.
 const FVector Hinge=CastleCenter+FVector(-1240,0,0);
 auto* Bridge=MovingPiece(FVector(-1610,0,0),FVector(740,440,25),FLinearColor(.24f,.12f,.045f));
 if(Bridge)
 {
  FTimerHandle BridgeTimer;
  GetWorldTimerManager().SetTimer(BridgeTimer,FTimerDelegate::CreateWeakLambda(Bridge,[this,Bridge,Hinge,Angle=82.f]() mutable
  {
   auto* PC=GetWorld()->GetFirstPlayerController();APawn* Pawn=PC?PC->GetPawn():nullptr;
   const FVector P=Pawn?Pawn->GetActorLocation():FVector::ZeroVector;
   const bool Near=Pawn && FMath::Abs(P.X-Hinge.X)<1250 && FMath::Abs(P.Y)<420 && P.Z>-220 && P.Z<360;
   Angle=FMath::FInterpConstantTo(Angle,Near?0.f:82.f,.05f,32.f);
   const float R=FMath::DegreesToRadians(Angle);
   Bridge->SetActorLocationAndRotation(Hinge+FVector(-370*FMath::Cos(R),0,370*FMath::Sin(R)),FRotator(-Angle,0,0));
  }),.05f,true);
 }
 // Three original comic gate wardens above the drawbridge, looking down toward arrivals.
 Masonry(FVector(-1190,0,690),FVector(330,920,20));
 // Gate watch. Keep the parapet, taunts and sound triggers in their original
 // locations. The sentries now turn their heads before following with the body.
 struct FGateWarden
 {
  RavenFair::FPlayer Guard;
  TWeakObjectPtr<UTextRenderComponent> Label;
  FVector Feet=FVector::ZeroVector;
  double Heading=180.;
  int32 Station=0;
  bool bSpeaking=false;
 };
 TArray<FGateWarden> Wardens;
 for(int32 I=0;I<3;++I)
 {
  FGateWarden Warden;
  Warden.Station=I;
  Warden.Feet=CastleCenter+FVector(-1260,(I-1)*230,700);
  const RavenFair::Performer Uniform=I==1 ?
   RavenFair::Performer{RavenFair::Costume::Watch,MarketGestures::Sentry,188.,1.02} :
   RavenFair::Performer{RavenFair::Costume::Ranger,MarketGestures::Scout,I==0?176.:181.,I==0?.97:1.03};
  Warden.Guard.Spawn(GetWorld(),&CryptSettlements::ServiceMeshOffset,Uniform,I+62,false);
  auto* Sentry=Warden.Guard.Actor.Get();
  if(!Sentry) continue;
  Warden.Guard.Pose(Warden.Feet,180.,0.,0.,0.,false);
  auto* Label=NewObject<UTextRenderComponent>(Sentry);
  Sentry->AddInstanceComponent(Label);Label->SetupAttachment(Sentry->GetSkeletalMeshComponent());
  Label->SetAbsolute(false,true,true);
  Label->SetHorizontalAlignment(EHTA_Center);Label->SetWorldSize(32.);
  Label->SetTextRenderColor(FColor(255,224,140));Label->SetText(FText::GetEmpty());
  Label->RegisterComponent();
  Label->SetWorldLocation(Warden.Feet+FVector(0,0,Uniform.height+33.));
  Warden.Label=Label;
  Wardens.Add(Warden);
 }
 if(!Wardens.IsEmpty())
 {
  FTimerHandle WardenTimer;
  GetWorldTimerManager().SetTimer(WardenTimer,FTimerDelegate::CreateWeakLambda(this,[this,CastleCenter,Wardens,Next=0,Last=-100.f,Previous=-1.f]() mutable
  {
   const float Now=GetWorld()->GetTimeSeconds();
   if(Now==Previous) return;
   const double Delta=std::clamp(double(Now-Previous),0.,.1);
   Previous=Now;
   auto* PC=GetWorld()->GetFirstPlayerController();auto* Hero=PC?Cast<ACryptHero>(PC->GetPawn()):nullptr;
   if(!Hero) return;
   const FVector P=Hero->GetActorLocation(),Local=P-CastleCenter;
   const bool Approaching=Local.X>-2550 && Local.X<-850 && FMath::Abs(Local.Y)<650 && Local.Z<300;
   const bool InSight=FVector::DistSquared2D(Local,FVector(-1260,0,0))<FMath::Square(7050.);
   for(FGateWarden& Warden:Wardens)
   {
    if(!Warden.Guard.Actor.IsValid() || !Warden.Label.IsValid()) continue;
    if(!InSight) { Warden.Guard.SetActive(false); continue; }
    const FVector Look=P-Warden.Feet;
    const double Focus=RavenFair::Ease((2390.-Look.Size2D())/1100.)*RavenFair::Ease((-Look.X+140.)/490.);
    const double Offset=std::atan2(-Look.Y,-Look.X)*180./UE_DOUBLE_PI;
    const double Angle=std::clamp(Offset,-68.,68.)*Focus;
    const double Desired=180.+Angle*.44;
    Warden.Heading+=(Desired-Warden.Heading)*(1.-std::exp(-3.*Delta));
    const double Gaze=std::clamp((180.+Angle-Warden.Heading)*UE_DOUBLE_PI/180.,-.61,.61);
    Warden.Guard.Look+=(Gaze-Warden.Guard.Look)*(1.-std::exp(-7.*Delta));
    const double Seconds=RavenFair::ActionTime(Now,63+Warden.Station);
    Warden.Guard.Pose(Warden.Feet,Warden.Heading,Seconds,0.,0.,true);
    if(Warden.bSpeaking)
    {
     if(Approaching && Now-Last<=4.f) Warden.Label->SetWorldRotation(Look.Rotation());
     else {Warden.Label->SetText(FText::GetEmpty());Warden.bSpeaking=false;}
    }
   }
   if(Approaching && Now-Last>=5.f)
   {
    static const TCHAR* Lines[]={TEXT("Halt! Your boots look more important than your title!"),TEXT("A knight, are you? A newt would announce itself more politely!"),TEXT("Welcome! Mind the drawbridge. It has standards!")};
    const int32 I=Next%Wardens.Num(),Line=Next%3;
    const FString Speech=FString::Printf(TEXT("%s  /  %s"),UTF8_TO_TCHAR(TownNames::Gate[Wardens[I].Station]),Lines[Line]);
    if(Wardens[I].Label.IsValid())
    {
     Wardens[I].Label->SetText(FText::FromString(Speech));
     Wardens[I].bSpeaking=true;
    }
    Hero->ReportGateTaunt(Speech);
    const FString SoundPath=FString::Printf(TEXT("/Game/Environment/MindControl/Audio/GateTaunt%d.GateTaunt%d"),Line,Line);
    if(Wardens[I].Guard.Actor.IsValid())
     if(auto* Voice=LoadObject<USoundBase>(nullptr,*SoundPath))
      UGameplayStatics::PlaySoundAtLocation(this,Voice,Wardens[I].Guard.Actor->GetActorLocation(),Hero->GetAudioSetting(0)*Hero->GetAudioSetting(4));
    ++Next;Last=Now;
   }
  }),1.f/60.f,true);
 }
 // Three monsters stand between the starting point and the town.
 for(int32 i=0;i<3;++i)
 {
  const FVector P(-1650.f+i*680.f,(i%2==0?220.f:-260.f),120.f);
  if(ACryptMonster* Raider=GetWorld()->SpawnActor<ACryptMonster>(P,FRotator::ZeroRotator))
  {
   Raider->bRoadRaider=true;
   Raider->SaveId=i;
   Raider->ConfigureCreature(0);
  }
  else
   UE_LOG(LogTemp,Warning,TEXT("MindControl: failed to spawn monster %d"),i);
 }
 // Open-air stone dungeon: a walk-in ruin with pillars, treasure marker and guardians.
 // Raise dungeon paving above terrain (terrain top = -20 cm) to avoid coplanar Z-fighting.
 PlaceBlock((FVector(1000,3200,-57)+RuinOffset),FVector(36,30,1),FRotator::ZeroRotator,Stone);
 for(int32 i=0;i<8;++i)
 {
  const float X=-600.f+(i%4)*950.f;
  const float Y=1800.f+(i/4)*2800.f;
  PlaceBlock((FVector(X,Y,160)+RuinOffset),FVector(1.5f,1.5f,4.5f));
 }
 PlaceBlock((FVector(1000,4650,180)+RuinOffset),FVector(20,1.5f,5));
 PlaceBlock((FVector(-700,3200,180)+RuinOffset),FVector(1.5f,30,5));
 PlaceBlock((FVector(2700,3200,180)+RuinOffset),FVector(1.5f,30,5));
 for(int32 i=0;i<5;++i)
  if(ACryptMonster* Guardian=GetWorld()->SpawnActor<ACryptMonster>((FVector(200+i*380.f,3000.f+(i%2)*300.f,120.f)+RuinOffset),FRotator::ZeroRotator))
  {
   Guardian->SaveId=100+i;
   Guardian->ConfigureCreature(1);
  }
 // Roadside timber fences, lantern posts, rubble, and a village square.
 for(int32 i=0;i<26;++i)
 {
  const float X=-2700.f+i*275.f;
  if(X>=450.f && X<=4025.f) continue;
  for(int32 Side=-1;Side<=1;Side+=2)
  {
   const float Y=Side*420.f;
   PlaceBlock(FVector(X,Y,35),FVector(.22f,.22f,1.35f));
   PlaceBlock(FVector(X+135.f,Y,82),FVector(2.7f,.12f,.15f));
  }
 }
 for(int32 i=0;i<12;++i)
 {
  const float X=-2300.f+i*540.f;
  const float Y=(i%2==0?1.f:-1.f)*490.f;
  PlaceBlock(FVector(X,Y,135),FVector(.18f,.18f,3.f));
  PlaceBlock(FVector(X,Y,290),FVector(.55f,.55f,.45f));
 }
 // A cobbled village square with market stalls and stone benches.
 // Square paving top = +19 cm, above road top = -2 cm; avoid near-coplanar surfaces.
 PlaceBlock(FVector(2400,0,12)+TownOffset,FVector(22,18,.14f),FRotator::ZeroRotator,RoadMaterial);
 for(int32 i=0;i<9;++i)
 {
  const float X=1600.f+(i%3)*750.f;
  const float Y=-650.f+(i/3)*650.f;
  PlaceBlock(FVector(X,Y,18)+TownOffset,FVector(1.4f,1.4f,.22f),FRotator::ZeroRotator,RoadMaterial);
 }
 for(int32 i=0;i<4;++i)
 {
  const float X=1550.f+i*580.f;
  PlaceBlock(FVector(X,1000,110)+TownOffset,FVector(3.1f,1.5f,.25f));
  for(int32 j=-1;j<=1;j+=2)
   PlaceBlock(FVector(X+j*125.f,1000,60)+TownOffset,FVector(.22f,.22f,1.25f));
 }
 // Ruined dungeon chambers with partial partitions and stone rubble.
 for(int32 i=0;i<5;++i)
 {
  const float X=-250.f+i*550.f;
  PlaceBlock((FVector(X,2600,90)+RuinOffset),FVector(.8f,9.f,2.7f));
  PlaceBlock((FVector(X,3750,90)+RuinOffset),FVector(.8f,9.f,2.7f));
 }
 for(int32 i=0;i<22;++i)
 {
  const float X=-450.f+(i*317%2750);
  const float Y=1900.f+(i*491%2400);
  PlaceBlock((FVector(X,Y,12)+RuinOffset),FVector(.35f+(i%3)*.2f,.5f,.35f));
 }
 TownStables::Spawn(GetWorld(),TownStables::Original);
 TownStables::Spawn(GetWorld(),TownStables::Raven);
 GuildHall::Spawn(GetWorld(),GuildHall::Raven);
 // Place the townspeople along the square, then put their objectives on accessible terrain.
 const auto SpawnQuestActor=[this](int32 Quest,bool bGiver,FVector Location,int32 ObjectiveId=INDEX_NONE)
 {
  if(ACryptTownActor* Actor=GetWorld()->SpawnActor<ACryptTownActor>(Location,FRotator(0,180,0)))
  {
   Actor->Configure(Quest,bGiver);
   Actor->ObjectiveId=ObjectiveId;
  }
 };
 for(int32 Index=0;Index<5;++Index)
  SpawnQuestActor(Index,true,FVector(1450.f+400.f*Index,185.f,19.f)+TownOffset);

 const auto SpawnTerrainObjective=[&](int32 Quest,float X,float Y,int32 ObjectiveId)
 {
  SpawnQuestActor(Quest,false,FVector(X,Y,TerrainHeight(X,Y)),ObjectiveId);
 };
 SpawnTerrainObjective(1,-430.f,-2000.f,10);
 SpawnTerrainObjective(1,250.f,-2360.f,11);
 SpawnTerrainObjective(1,720.f,-2750.f,12);
 SpawnQuestActor(2,false,(FVector(1020,3110,-7)+RuinOffset),20);
 SpawnTerrainObjective(3,-3300.f,-2780.f,30);
 SpawnTerrainObjective(4,2450.f,-2330.f,40);
 PlantOverworld(GetWorld());
 const auto IslandLight=Frontier::Isles[Frontier::BeaconIsle].center;
 const auto Cape=Frontier::CapeLight();
 Frontier::SpawnBeacon(GetWorld(),FVector(IslandLight.x,IslandLight.y,Frontier::Elevation(IslandLight)),Stone,true);
 Frontier::SpawnBeacon(GetWorld(),FVector(Cape.x,Cape.y,Frontier::Elevation(Cape)),Stone,false);
 Frontier::SpanRiver(GetWorld(),Stone,Cobble);
 Country=MakeShared<FFrontierStream>(GetWorld(),Overworld?Overworld:Grass,Stone,Cobble,
                                    River,Falls,SeaMaterial?SeaMaterial:River);
 FTimerHandle CountryTimer;
 GetWorldTimerManager().SetTimer(CountryTimer,FTimerDelegate::CreateWeakLambda(this,[this]()
 {
  if(const auto* Player=UGameplayStatics::GetPlayerPawn(this,0))
   Country->Update(Player->GetActorLocation(),false);
 }),.12f,true);
}

bool ACryptGameMode::PrepareFrontier(const FVector& Destination)
{
 return Country.IsValid() && Country->Update(Destination,true);
}
