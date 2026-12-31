#pragma once
#include "TownLabels.h"
#include "TownRepairs.h"

#include "CryptWorldLayout.h"
#include "StableSites.h"
#include "GuildHall.h"
#include "ProceduralMeshComponent.h"
#include "FleetShip.h"
#include "RavenGardens.h"
#include "FordAssets.h"
#include "RedMaggie.h"
#include "GatheringWorld.h"
#include "RavenMarket.h"
#include "StagKeeper.h"
#include "SpellSeller.h"
#include "RavenWalkers.h"
#include "CryptHero.h"
#include "CryptDungeons.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sound/SoundBase.h"
#include "Misc/ConfigCacheIni.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TargetPoint.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "ReferenceSkeleton.h"
#include "GildedCrownService.h"
#include "GildedCrownHearth.h"
#include "GildedCrownBar.h"
#include "GildedCrownAnimInstance.h"

namespace CryptSettlements
{
 // The existing western settlement grid is centered on Y=0.
 inline constexpr float DistrictNorth = 0.f;

 // Resolve the axis on the imported skeleton, including every parent above
 // the feet. The world steering angle and the mesh's local axes are distinct.
 inline double ServiceMeshOffset(const USkeletalMesh* Mesh)
 {
  const auto& Ref=Mesh->GetRefSkeleton();
  const auto& Pose=Ref.GetRefBonePose();
  auto Joint=[&](const TCHAR* Suffix,CrownService::Point& Out)
  {
   for(int32 Index=0;Index<Pose.Num();++Index)
   {
    const FString Key=Ref.GetBoneName(Index).ToString().ToLower().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT("")).Replace(TEXT("-"),TEXT(""));
    if(!Key.EndsWith(Suffix)) continue;
    FTransform JointToMesh=Pose[Index];
    for(int32 Parent=Ref.GetParentIndex(Index);Parent!=INDEX_NONE;Parent=Ref.GetParentIndex(Parent))
     JointToMesh=JointToMesh*Pose[Parent];
    Out={JointToMesh.GetTranslation().X,JointToMesh.GetTranslation().Y};
    return true;
   }
   return false;
  };
  CrownService::Point FL{},FR{},TL{},TR{};
  if(Joint(TEXT("footl"),FL)&&Joint(TEXT("footr"),FR)&&Joint(TEXT("toel"),TL)&&Joint(TEXT("toer"),TR)
     &&((TL-FL)+(TR-FR)).length()>.001)
   return CrownService::meshOffset(FL,TL,FR,TR);
  if(Joint(TEXT("upperarml"),FL)&&Joint(TEXT("upperarmr"),FR)&&(FR-FL).length()>.001)
   return 90.-(FR-FL).yaw();
  UE_LOG(LogTemp,Warning,TEXT("No foot or shoulder axis on %s, assuming local +Y"),*Mesh->GetName());
  return -90.;
 }

 struct FHousePet
 {
  TArray<FVector> Route;
  double PathLength=0.;
  float Shift=0.;
 };

 inline void SpawnMerchant(UWorld* World,FVector Floor,int32 Id,double Yaw=-90.)
 {
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Characters/Town/Townsperson.Townsperson"));
  if(!Mesh) return;
  auto* Merchant=World->SpawnActor<AStaticMeshActor>(Floor,FRotator(0,Yaw,0));
  if(!Merchant) return;
  auto* Body=Merchant->GetStaticMeshComponent();
  Body->SetMobility(EComponentMobility::Movable);
  Body->SetStaticMesh(Mesh);
  Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  const auto Bounds=Mesh->GetBounds();
  const double Scale=174./FMath::Max(1.,2.*Bounds.BoxExtent.Z);
  Merchant->SetActorScale3D(FVector(Scale));
  Merchant->AddActorWorldOffset(FVector(0,0,(Bounds.BoxExtent.Z-Bounds.Origin.Z)*Scale));
  Merchant->Tags.Add(TEXT("TownMerchant"));
  Merchant->Tags.Add(FName(*FString::FromInt(Id)));
  if(Id==20)
  {
   TownLabels::Register(Merchant,TownNames::Merchant,TEXT("Merchant"));
   return;
  }
  auto* Label=NewObject<UTextRenderComponent>(Merchant);
  Merchant->AddInstanceComponent(Label);
  Label->SetupAttachment(Body);
  Label->SetRelativeLocation(FVector(0,0,203./Scale));
  Label->SetHorizontalAlignment(EHTA_Center);
  Label->SetWorldSize(25./Scale);
  Label->SetText(FText::FromString(TEXT("Merchant")));
  Label->RegisterComponent();
 }

 inline void Build(UWorld* World, UMaterialInterface* Grass, UMaterialInterface* Stone,
                   UMaterialInterface* Cobble, UMaterialInterface* Dirt, float Ground,
                   UMaterialInterface* Current, UMaterialInterface* Waterfall)
 {
  StagInn::ActiveWorld.Reset();
  auto* District = World->SpawnActor<AActor>();
  if (!District) return;
  auto* Root = NewObject<USceneComponent>(District);
  District->SetRootComponent(Root);
  District->AddInstanceComponent(Root);
  Root->RegisterComponent();

  auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
  auto* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
  auto* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  const auto Color = [&](FLinearColor Value) -> UMaterialInterface*
  {
   if (!Basic) return nullptr;
   auto* Material = UMaterialInstanceDynamic::Create(Basic, District);
   Material->SetVectorParameterValue(TEXT("Color"), Value);
   return Material;
  };
  const auto NativeMaterial=[&](const TCHAR* Id,UMaterialInterface* Fallback)
  {
   const FString Path=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_%s.M_Raven_%s"),Id,Id);
   auto* M=LoadObject<UMaterialInterface>(nullptr,*Path);
   return M?M:Fallback;
  };
  auto* Oak = NativeMaterial(TEXT("Oak"),Color(FLinearColor(.22f,.1f,.043f)));
  auto* Cloth = Color(FLinearColor(.32f,.12f,.075f));
  auto* Glass = Color(FLinearColor(.20f,.32f,.37f));

  const auto Batch = [&](UStaticMesh* Mesh, UMaterialInterface* Material, bool bCollision, bool bMoving = false) -> UInstancedStaticMeshComponent*
  {
   auto* Component = bMoving
    ? NewObject<UInstancedStaticMeshComponent>(District)
    : NewObject<UHierarchicalInstancedStaticMeshComponent>(District);
   District->AddInstanceComponent(Component);
   Component->SetupAttachment(Root);
   Component->SetMobility(bMoving ? EComponentMobility::Movable : EComponentMobility::Static);
   Component->SetStaticMesh(Mesh);
   if (Material) Component->SetMaterial(0, Material);
   Component->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
   Component->SetCanEverAffectNavigation(false);
   Component->SetCastShadow(!bMoving);
   if (bMoving) Component->SetCullDistances(3500, 5000);
   Component->RegisterComponent();
   return Component;
  };
  auto* Road = Batch(Cube, Cobble, true);
  auto* HDStoneMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Environment/GildedCrown/Runtime/StoneWall/StoneWall.StoneWall"));
  auto* HDStoneMaterial=HDStoneMesh?HDStoneMesh->GetMaterial(0):nullptr;
  auto* Wall = Batch(Cube, HDStoneMaterial?HDStoneMaterial:Stone, true);
  auto* Tile = Batch(Cube, Dirt, true);
  auto* Timber = Batch(Cube, Oak, true);
  Wall->ComponentTags.Add(TEXT("FlammableBuilding"));
  Tile->ComponentTags.Add(TEXT("FlammableBuilding"));
  Timber->ComponentTags.Add(TEXT("FlammableBuilding"));
  auto* Fabric = Batch(Cube, Cloth, false);
  auto* Windows = Batch(Cube, Glass, false);
  auto* Fence = Batch(Cube, nullptr, true);
  auto* Trim = Batch(Cube, Oak, false);
  auto* Sill = Batch(Cube, Stone, false);
  // Match the rocks to the bank slopes. Reed and leaf meshes stay passable.
  UInstancedStaticMeshComponent* BankParts[Ford::Details]{};
  for(int32 Part=0;Part<Ford::Details;++Part)
  {
   auto* Asset=Ford::Understory(Part);
   if(!Asset) continue;
   auto* Detail=Batch(Asset,nullptr,Ford::SolidDetail(Part));
   const bool bRock=Part==Ford::Limestone || Part==Ford::MossRock || Part==Ford::Wall;
   Detail->SetCastShadow(bRock);
   Detail->SetCullDistances(bRock?3500:1650,bRock?4700:2350);
   BankParts[Part]=Detail;
  }
  auto* PlanterLeaves=BankParts[Ford::Heather];
  auto* Metal = Batch(Cube, Color(FLinearColor(.10f,.085f,.07f)), false);
  auto* LanternGlass = Batch(Cube, Color(FLinearColor(.95f,.64f,.24f)), false);
  UInstancedStaticMeshComponent* Shutters[] = {
   Batch(Cube, Color(FLinearColor(.21f,.34f,.24f)), false),
   Batch(Cube, Color(FLinearColor(.35f,.14f,.10f)), false),
   Batch(Cube, Color(FLinearColor(.19f,.28f,.40f)), false)
  };
  UInstancedStaticMeshComponent* RoofPanels[] = {
   Batch(Cube, NativeMaterial(TEXT("Terracotta0"),Color(FLinearColor(.30f,.14f,.092f))), true),
   Batch(Cube, NativeMaterial(TEXT("Terracotta1"),Color(FLinearColor(.18f,.22f,.255f))), true),
   Batch(Cube, NativeMaterial(TEXT("Terracotta2"),Color(FLinearColor(.29f,.22f,.15f))), true)
  };
  for (auto* Details : {Trim,Sill,Metal,LanternGlass,Shutters[0],Shutters[1],Shutters[2]})
  {
   Details->SetCullDistances(5000,7200);
   Details->SetCastShadow(false);
  }
  const auto Box = [](UInstancedStaticMeshComponent* Batch, FVector At, FVector Size,
                      FRotator Rotation = FRotator::ZeroRotator)
  {
   Batch->AddInstance(FTransform(Rotation, At, Size / 100.));
  };

  // Entrance and plot records drive actual pedestrian routes and garden placement.
  struct FRavenDoor { FVector Threshold, Outside; };
  TArray<FRavenDoor> Doors;
  TArray<FBox2D> PlotBounds;
  CryptWorld::RavenRoads.Reset();
  CryptWorld::RavenPlots.Reset();
  const auto RecordDoor=[&](FVector Base,FVector2D Half,FVector Front,FVector Threshold)
  {
   PlotBounds.Add(FBox2D(FVector2D(Base.X,Base.Y)-Half,FVector2D(Base.X,Base.Y)+Half));
   Doors.Add({Threshold,Threshold+Front*340.});
  };
  const auto DetectDoor=[&](FVector Base,FVector2D Half,FVector Extents,FRotator Orientation)
  {
   // Use actual collision geometry instead of assuming the GLB front direction.
   FCollisionQueryParams Query(SCENE_QUERY_STAT(RavenshollowDoor),true);
   for(FVector Axis:{FVector(0,-1,0),FVector(0,1,0),FVector(-1,0,0),FVector(1,0,0)})
   {
    const FVector Front=Orientation.RotateVector(Axis);
    const double Extent=FMath::Abs(Axis.X)*Extents.X+FMath::Abs(Axis.Y)*Extents.Y;
    const FVector Side(-Front.Y,Front.X,0);
    for(float Offset:{0.f,-40.f,40.f,-80.f,80.f,-120.f,120.f})
    {
     const FVector P=Base+Front*Extent+Side*Offset;
     bool Clear=true;
     for(float Z:{65.f,150.f})
     {
      FHitResult Hit;
      if(World->LineTraceSingleByChannel(Hit,P+Front*125+FVector(0,0,Z),P-Front*180+FVector(0,0,Z),ECC_Visibility,Query))
       { Clear=false; break; }
     }
     if(Clear) { RecordDoor(Base,Half,Front,P-Front*45); return Front; }
    }
   }
   const FVector FallbackFront=Orientation.RotateVector(FVector(0,-1,0));
   RecordDoor(Base,Half,FallbackFront,Base+FallbackFront*(Extents.Y-45));
   UE_LOG(LogTemp,Warning,TEXT("Ravenshollow entrance fallback at %s"),*Base.ToString());
   return FallbackFront;
  };
  // Canonical names produced by the import script. Keep legacy path as a migration fallback.
  TMap<FString,UInstancedStaticMeshComponent*> MedievalBatches;
  const auto MedievalMesh = [&](const TCHAR* Name, FVector Base, float Yaw=0.f) -> bool
  {
   const FString Key(Name);
   auto* Component=MedievalBatches.FindRef(Key);
   if(!Component)
   {
    const FString Path=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/%s/%s.%s"),Name,Name,Name);
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
    if(!Mesh)
    {
     const FString Legacy=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/%s/%s/StaticMeshes/%s.%s"),Name,Name,Name,Name);
     Mesh=LoadObject<UStaticMesh>(nullptr,*Legacy);
    }
    if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("Ravenshollow missing mesh: %s"),Name); return false; }
    Component=Batch(Mesh,nullptr,true);
    if(HDStoneMaterial && (Key==TEXT("General_Store") || Key==TEXT("A2_Armory") || Key==TEXT("Blacksmith_Shop") || Key==TEXT("Sorcerer_Shop")))
    {
     for(int32 Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot)
     {
      const auto& Material=Mesh->GetStaticMaterials()[Slot];
      const FString Label=Material.MaterialSlotName.ToString()+TEXT(" ")+GetNameSafe(Material.MaterialInterface);
      if(Label.Contains(TEXT("Limestone")) || Label.Contains(TEXT("StoneWall")))
       Component->SetMaterial(Slot,HDStoneMaterial);
     }
    }
    MedievalBatches.Add(Key,Component);
   }
   const auto Bounds=Component->GetStaticMesh()->GetBounds();
   const FRotator Rotation(0,Yaw,0);
   const FTransform PlotPose(Rotation,Base-Rotation.RotateVector(FVector(Bounds.Origin.X,Bounds.Origin.Y,Bounds.Origin.Z-Bounds.BoxExtent.Z)));
   auto* Separate=TownRepairs::Place(World,Name,Component,PlotPose*Component->GetComponentTransform(),
                                     Rotation.RotateVector(FVector(0,-1,0)));
   if(!Separate)Component->AddInstance(PlotPose);
   if(Base.X<-4500 && !Key.StartsWith(TEXT("Market_")))
   {
    const FVector E=Bounds.BoxExtent;
    const FVector A=Rotation.RotateVector(FVector(E.X,0,0)).GetAbs();
    const FVector B=Rotation.RotateVector(FVector(0,E.Y,0)).GetAbs();
    const FVector Entrance=DetectDoor(Base,FVector2D(A.X+B.X,A.Y+B.Y),E,Rotation);
    if(Separate)TownRepairs::SetDoorFacing(Separate,Entrance);
    if(Key!=TEXT("Stag_Inn"))
    {
     auto* Light=NewObject<UPointLightComponent>(District);
     District->AddInstanceComponent(Light);
     Light->SetupAttachment(Root);
     Light->SetMobility(EComponentMobility::Movable);
     Light->SetRelativeLocation(Base+FVector(0,0,225));
     Light->SetLightColor(FLinearColor(1.f,.72f,.43f));
     Light->SetIntensity(1800);
     Light->SetAttenuationRadius(550);
     Light->SetCastShadows(false);
     Light->RegisterComponent();
    }
   }
   return true;
  };
  // Cut the harbour entrance and channel arch out of the perimeter itself.
  auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  auto* Fortification=Batch(Cube,HDStoneMaterial?HDStoneMaterial:Stone,true);
  auto* Drum=Batch(Cylinder?Cylinder:Cube,HDStoneMaterial?HDStoneMaterial:Stone,true);
  auto* Coping=Batch(Cylinder?Cylinder:Cube,Stone,false);
  auto* Pennant=Batch(Cube,Color(FLinearColor(.016f,.070f,.29f)),false);
  auto* Gilt=Batch(Cube,Color(FLinearColor(.92f,.48f,.068f)),false);
  const auto GroundAt=[Ground](RavenPlan::Point Site){ return FVector(Site.x,Site.y,Ground); };
  const auto WallRun=[&](FVector A,FVector B,bool bWaterGate=false)
  {
   const FVector Delta=B-A;
   const double Length=Delta.Size();
   const FRotator Facing=Delta.Rotation();
   const auto Span=[&](double T,double Part,double Bottom,double Top)
   {
    Box(Fortification,A+Delta*T+FVector(0,0,(Top+Bottom)*.5),FVector(Length*Part,145,Top-Bottom),Facing);
   };
   if(bWaterGate)
   {
    Span(.125,.25,-410,700);Span(.875,.25,-410,700);
    Span(.5,.50,435,700);
    for(double Sign:{-1.,1.})
     for(int32 I=0;I<5;++I)
      Span(.5+Sign*(.235-.03*I),.031,220.+I*43.,437.);
   }
   else Span(.5,1.,-40.,700.);
   Box(Sill,(A+B)*.5+FVector(0,0,690),FVector(Length,185,28),Facing);
   for(double D=510.;D<Length-360.;D+=850.)
   {
    if(bWaterGate && FMath::Abs(D/Length-.5)<.26) continue;
    const FVector At=A+Delta.GetSafeNormal()*D;
    Box(Fortification,At+FVector(0,0,287),FVector(120,225,595),Facing);
    Box(Sill,At+FVector(0,0,585),FVector(155,255,35),Facing);
   }
   for(double D=120.;D<Length-80.;D+=240.)
    Box(Fortification,A+Delta.GetSafeNormal()*D+FVector(0,0,760),FVector(115,155,120),Facing);
  };
  const auto Watchtower=[&](FVector Base,bool bGate)
  {
   const double H=bGate?1330.:1030.;
   Box(Drum,Base+FVector(0,0,H/2-30),FVector(600,600,H+60));
   for(double Z:{75.,H*.68,H-84.,H-38.,H})
   {
    const double Diameter=Z>=H-38?716.:646.;
    Box(Coping,Base+FVector(0,0,Z),FVector(Diameter,Diameter,52));
   }
   for(int32 I=0;I<12;++I)
   {
    const FRotator Azimuth(0,30.*I,0);
    const FVector Normal=Azimuth.Vector();
    Box(Fortification,Base+Normal*300.+FVector(0,0,H+80.),FVector(102,94,145),Azimuth);
    if(I%2==0) Box(Metal,Base+Normal*300.+FVector(0,0,H-220),FVector(10,25,114),Azimuth);
   }
   if(!bGate) return;
   for(double Side:{-1.,1.})
   {
    const FVector Flag=Base+FVector(Side*313.,0.,H*.49);
    Box(Pennant,Flag,FVector(18,226,724));
    Box(Gilt,Flag+FVector(0,0,372),FVector(32,274,28));
    Box(Gilt,Flag+FVector(Side*12.,0,102),FVector(16,35,140));
    for(double Tilt:{-46.,46.}) Box(Gilt,Flag+FVector(Side*12.,0,110),FVector(16,32,145),FRotator(0,0,Tilt));
   }
  };
  const auto Curtain=[&](const auto& Sites,bool bWest)
  {
   int32 N=0;
   FVector Previous=FVector::ZeroVector;
   for(auto Site:Sites)
   {
    const FVector At=GroundAt(Site);
    if(N && !(bWest && N-1==RavenPlan::Quay))
     WallRun(Previous,At,!bWest && N-1==RavenPlan::WaterGate);
    Watchtower(At,N==0);
    Previous=At;++N;
   }
  };
  Curtain(RavenPlan::WestWall,true);Curtain(RavenPlan::EastWall,false);
  // North postern and Gravehollow ramp share an unobstructed passage.
  Box(Fortification,FVector(-4500,220,Ground+790),FVector(275,4100,190));
  const FVector Gateway=GroundAt(RavenPlan::Gate);
  Box(Fortification,Gateway+FVector(0,0,930),FVector(430,1440,280));
  for(int32 I=-5;I<=5;++I)
  {
   const double A=I*.265;
   Box(Fortification,Gateway+FVector(0,520.*FMath::Sin(A),413.+403.*FMath::Cos(A)),
    FVector(462,165,149),FRotator(0,0,FMath::RadiansToDegrees(A)));
   const double Z=520.+245.*FMath::Cos(A);
   Box(Fortification,Gateway+FVector(0,98.*I,(Z+825.)*.5),FVector(414,106,825.-Z));
   if(I%2==0) Box(Fortification,Gateway+FVector(0,116.*I,1150.),FVector(220,118,175));
  }
  // Authored local origins are in the floor plane. Keep the street flush at its edge.
  const float MarketX=CryptWorld::RavenMarketX;
  const FVector Plaza(MarketX,0,Ground+19.);
  const auto AtMarket=[&](const TCHAR* Id,bool bSolid,UMaterialInterface* Override=nullptr)
  {
   UStaticMesh* Mesh=RavenFair::Prop(Id);
   if(!Mesh){UE_LOG(LogTemp,Error,TEXT("Missing market asset %s"),Id);return static_cast<UInstancedStaticMeshComponent*>(nullptr);}
   auto* Group=Batch(Mesh,Override,bSolid);
   if(!bSolid) Group->SetCastShadow(false);
   return Group;
  };
  if(auto* Stones=AtMarket(TEXT("Cobbles"),true))
   Stones->AddInstance(FTransform(Plaza-FVector(0,0,12)));
  else Box(Road,Plaza-FVector(0,0,9),FVector(3900,3900,18));
  if(auto* Spring=AtMarket(TEXT("RoyalFountain"),true)) Spring->AddInstance(FTransform(Plaza));
  if(auto* CurtainWater=AtMarket(TEXT("Cascade"),false,Waterfall)) CurtainWater->AddInstance(FTransform(Plaza));
  auto* Pools=Batch(Cylinder?Cylinder:Cube,Current?Current:Glass,false);
  for(auto Disc:{FVector(462,462,89),FVector(248,248,247),FVector(124,124,358)})
   Box(Pools,Plaza+FVector(0,0,Disc.Z-2),FVector(Disc.X,Disc.Y,4));
  auto* Mist=Batch(Sphere,Color(FLinearColor(.57f,.87f,.95f)),false,true);
  Mist->SetCullDistances(1800,2900);
  for(int32 I=0;I<72;++I) Mist->AddInstance(FTransform::Identity);
  const TCHAR* Goods[]={TEXT("Textiles"),TEXT("Produce"),TEXT("Apothecary"),TEXT("Bakery")};
  constexpr int32 Kinds[]={0,1,2,3,2,0,1,3};
  UInstancedStaticMeshComponent* Booths[4]{};
  for(int32 J=0;J<4;++J) Booths[J]=AtMarket(Goods[J],true);
  for(int32 I=0;I<RavenFair::Stalls;++I)
  {
   auto* Booth=Booths[Kinds[I]];
   if(!Booth) continue;
   const auto At=RavenPlan::Stall(I),Aim=RavenFair::Front(I);
   const FVector Counter(At.x,At.y,Plaza.Z),Face(Aim.x,Aim.y,0);
   // All the booths extend 13 cm farther back than the origin. Detect the imported axes.
   const FVector Back=Booth->GetStaticMesh()->GetBounds().Origin.GetSafeNormal2D();
   const double Axis=Back.IsNearlyZero()?-90.:(-Back).Rotation().Yaw;
   Booth->AddInstance(FTransform(FRotator(0,Face.Rotation().Yaw-Axis,0),Counter));
   auto* Glow=NewObject<UPointLightComponent>(District);
   District->AddInstanceComponent(Glow);Glow->SetupAttachment(Root);
   Glow->SetMobility(EComponentMobility::Movable);
   Glow->SetRelativeLocation(Counter+Face*68.+FVector(0,0,211.));
   Glow->SetLightColor(FLinearColor(1.f,.48f,.165f));
   Glow->SetIntensity(5200.f);Glow->SetAttenuationRadius(448.f);Glow->SetCastShadows(false);
   Glow->RegisterComponent();
  }
  auto* Standards=AtMarket(TEXT("Pennant"),false);
  auto* WindowBoxes=AtMarket(TEXT("Flowers"),false);
  const auto DressFront=[&](FVector Center,FVector Threshold,FVector Outside)
  {
   if(FVector::DistSquared2D(Center,Plaza)>FMath::Square(6200.)) return;
   const FVector Face=(Outside-Threshold).GetSafeNormal2D();
   const FVector Across(-Face.Y,Face.X,0);
   // Recover the GLB forward direction using the same import convention as the stalls.
   if(!Booths[0]) return;
   const FVector Direction=-Booths[0]->GetStaticMesh()->GetBounds().Origin.GetSafeNormal2D();
   const FRotator Facing(0,Face.Rotation().Yaw-Direction.Rotation().Yaw,0);
   if(Standards) Standards->AddInstance(FTransform(Facing,Threshold-Face*48.+Across*295.+FVector(0,0,396.)));
   if(WindowBoxes) for(double Side:{-1.,1.})
    WindowBoxes->AddInstance(FTransform(Facing,Threshold-Face*46.+Across*(Side*226.)+FVector(0,0,338.)));
  };
  auto Company=MakeShared<RavenFair::FCompany>();
  Company->Init(World,&ServiceMeshOffset);
  const auto FairTick=[World,Company,Plaza,Mist]()
  {
   auto* PC=World->GetFirstPlayerController();
   const APawn* Viewer=PC?PC->GetPawn():nullptr;
   const FVector Eye=Viewer?Viewer->GetActorLocation():FVector::ZeroVector;
   const double Clock=World->GetTimeSeconds();
   Company->Perform(Eye,Clock,Plaza.Z);
   if(FVector::DistSquared2D(Eye,Plaza)>FMath::Square(3000.)) return;
   for(int32 I=0;I<72;++I)
   {
    const int32 Tier=I%3;
    constexpr double StartR[]={3.,69.,132.},EndR[]={42.,105.,195.};
    constexpr double StartZ[]={413.,360.,249.},EndZ[]={358.,247.,89.};
    const double Phase=Clock*(1.38-.205*Tier)+I*.618034;
    const double T=Phase-std::floor(Phase);
    const double A=RavenFair::Tau*(I/3)/24.+Tier*.17;
    const double R=StartR[Tier]+(EndR[Tier]-StartR[Tier])*T;
    const double Z=StartZ[Tier]+(EndZ[Tier]-StartZ[Tier])*T*T+(Tier?10.:96.)*T*(1.-T);
    const FVector Position=Plaza+FVector(R*std::cos(A),R*std::sin(A),Z);
    Mist->UpdateInstanceTransform(I,FTransform(FQuat::Identity,Position,FVector(.029,.029,.045+.068*T)),false,I==71,true);
   }
  };
  FTimerHandle MarketClock;
  World->GetTimerManager().SetTimer(MarketClock,FTimerDelegate::CreateWeakLambda(District,FairTick),1.f/60.f,true);
  FairTick();

  // Buildings face their local street. Door and window bays are actual openings.
  const auto Building = [&](FVector Base, float W, float D, int32 Style, bool bWork, float Yaw = 0.f, bool bSecret = false, bool bDungeon = false)
  {
   if(Base.X<-4500)
   {
    const FRotator Rot(0,Yaw,0);
    const FVector Front=Rot.RotateVector(FVector(0,-1,0));
    const FVector Ext=Rot.RotateVector(FVector(W/2,0,0)).GetAbs()+Rot.RotateVector(FVector(0,D/2,0)).GetAbs();
    RecordDoor(Base,FVector2D(Ext.X,Ext.Y),Front,Base+Front*(D/2-10));
   }
   const float H = 270.f + 16.f * (Style % 4);
   const FRotator Facing(0,Yaw,0);
   const auto Part = [&](auto* Batch, float X, float Y, float Z, float SX, float SY, float SZ,
                         FRotator Rotation = FRotator::ZeroRotator)
   {
    Box(Batch,Base+Facing.RotateVector(FVector(X,Y,Z)),FVector(SX,SY,SZ),
        (Facing.Quaternion()*Rotation.Quaternion()).Rotator());
   };
   auto* Shutter=Shutters[Style%UE_ARRAY_COUNT(Shutters)];
   auto* Roof=RoofPanels[Style%UE_ARRAY_COUNT(RoofPanels)];
   const float Rise = 75.f + 15.f * (Style % 4);
   const float RoofSlope=FMath::Sqrt(FMath::Square(D/2)+FMath::Square(Rise));
   const float Angle=FMath::RadiansToDegrees(FMath::Atan2(Rise,D/2));
   const float Front=-D/2;
   Part(Wall,0,D/2,-4,W+8,22,29);
   Part(Sill,0,Front-17,4,118,36,12);
   Part(Trim,0,Front-10,H-12,W+10,13,14);
   Part(Trim,0,D/2+9,H-12,W+10,13,14);
   Part(Trim,0,0,H+Rise+6,W+56,18,13);
   for (const float Edge : {-1.f,1.f})
   {
    for (int32 Tier=0;Tier<5;++Tier)
     Part(Wall,Edge*W/2,0,H+(Tier+.5f)*Rise/6,18,D*(1.f-(Tier+1)/6.f),Rise/6);
    Part(Trim,Edge*(W/2+9),0,H+Rise*.45f,12,12,Rise*.9f);
    Part(Sill,Edge*(W/2+4),0,19,18,D+10,35);
    Part(Windows,Edge*(W/2+10),D*.10f,152,5,80,94);
    Part(Trim,Edge*(W/2+14),D*.10f,152,9,90,7);
    Part(Trim,Edge*(W/2+14),D*.10f,152,9,7,100);
    Part(Sill,Edge*(W/2+13),D*.10f,103,19,99,11);
   }
   Part(Timber,0,0,5,W,D,10);
   Part(Wall,0,D/2,H/2,W,18,H);
   for (const float Side : {-1.f,1.f})
   {
    Part(Wall,Side*W/2,0,H/2,18,D,H);
    const float WindowX=Side*(W/4+32);
    const float BayWidth=W/2-64;
    const float WindowWidth=FMath::Clamp(BayWidth-42.f,44.f,105.f);
    const float JambWidth=(BayWidth-WindowWidth)*.5f;
    Part(Wall,WindowX,Front,54,BayWidth,18,108);
    Part(Wall,WindowX,Front,(H+192)*.5f,BayWidth,18,H-192);
    for(float Jamb : {-1.f,1.f})
     Part(Wall,WindowX+Jamb*(WindowWidth+JambWidth)*.5f,Front,150,JambWidth,18,84);
    Part(Windows,WindowX,Front+5,150,WindowWidth,5,84);
    Part(Trim,WindowX,Front-7,150,7,10,84);
    const FRotator RoofTilt(0,0,Side*Angle);
    Part(Roof,0,Side*D/4,H+Rise/2,W+48,RoofSlope+35,14,RoofTilt);
    for (int32 Seam=1;Seam<=5;++Seam)
    {
     const float Row=Seam/6.f;
     Part(Trim,0,Side*D*.5f*Row,H+Rise*(1.f-Row)+9,W+46,5,5,RoofTilt);
    }
    Part(Trim,0,Side*(D/2+12),H-4,W+56,13,17);
    Part(Trim,WindowX,Front-9,150,WindowWidth+10,12,6);
    Part(Trim,WindowX,Front-8,194,WindowWidth+13,13,9);
    Part(Sill,WindowX,Front-13,102,WindowWidth+26,25,10);
    Part(Shutter,WindowX+Side*(WindowWidth*.5f+11),Front-12,149,19,8,87);
    Part(Trim,Side*(W/2-10),Front-8,H*.5f,13,13,H);
    Part(Trim,Side*63,Front-10,106,13,16,208);
    Part(Trim,Side*(W*.38f),Front-9,228,W*.20f,10,9,FRotator(Side*27,0,0));
    if(!bWork && Style%3!=0)
    {
     Part(Shutter,WindowX,Front-28,88,WindowWidth+14,24,21);
     if(PlanterLeaves)
      for(float Offset:{-13.f,13.f})
       Part(PlanterLeaves,WindowX+Offset,Front-29,96,49,43,63,FRotator(0,Offset*4,0));
    }
    Part(Timber,Side*W*.30f,D*.16f,47,65,70,12);
    Part(Timber,Side*W*.30f,D*.16f,24,7,7,45);
   }
   // Timber framing, staggered stone plinth and overlapping roof shingles.
   for(int32 Row=0;Row<3;++Row)
    for(float Side : {-1.f,1.f})
     for(int32 K=0;K<5;++K)
     {
      const float X=Side*(75.f+K*(W/2-75.f)/5.f);
      Part(Sill,X,Front-12,12+Row*22,23,13,19);
     }
   for(float Side : {-1.f,1.f})
    for(int32 Row=0;Row<7;++Row)
     for(int32 Col=0;Col<8;++Col)
     {
      const float Y=Side*(Row+.5f)*D/14.f;
      const float X=-W/2+(Col+.5f)*W/8.f;
      Part(Roof,X,Y,H+Rise*(1-FMath::Abs(Y)/(D/2))+12,W/8+3,RoofSlope/7+5,5,FRotator(0,0,Side*Angle));
     }
   Part(Wall,0,-D/2,H-19,128,18,38);
   if(bSecret || bDungeon)
   {
    const float CX=W*.32f,CY=D*.19f;
    for(float Side : {-1.f,1.f})
    {
     Part(Wall,CX+Side*61,CY,H+60,14,136,170);
     Part(Wall,CX,CY+Side*61,H+60,108,14,170);
    }
    // Freestanding street sign matching the town's timber signs.
    const float SignX=W*.40f;
    const float SignY=Front-110.f;
    Part(Timber,SignX,SignY,81,13,13,162);
    Part(Timber,SignX,SignY,142,145,12,40);
    // Solid cap provides a landing surface for the roof jump.
    Part(Timber,SignX,SignY,166,145,90,8);
    for(float Side : {-1.f,1.f})
    {
     auto* Sign=NewObject<UTextRenderComponent>(District);
     District->AddInstanceComponent(Sign);
     Sign->SetupAttachment(Root);
     Sign->SetRelativeLocation(Base+Facing.RotateVector(FVector(SignX,SignY+Side*8,142)));
     Sign->SetRelativeRotation(FRotator(0,Yaw+Side*90,0));
     Sign->SetHorizontalAlignment(EHTA_Center);
     Sign->SetVerticalAlignment(EVRTA_TextCenter);
     Sign->SetWorldSize(24);
     Sign->SetText(FText::FromString(bDungeon?TEXT("Cottage"):TEXT("Cottage")));
     Sign->RegisterComponent();
    }
    auto* Door=NewObject<UStaticMeshComponent>(District);
    District->AddInstanceComponent(Door);
    Door->SetupAttachment(Root);
    Door->SetMobility(EComponentMobility::Movable);
    Door->SetStaticMesh(Cube);
    Door->SetMaterial(0,Oak);
    Door->SetRelativeTransform(FTransform(Facing,Base+Facing.RotateVector(FVector(0,Front,106)),FVector(1.26,.20,2.12)));
    Door->SetCollisionProfileName(TEXT("BlockAll"));
    Door->RegisterComponent();
    const FVector DoorPosition=Base+Facing.RotateVector(FVector(0,Front,106));
    if(!bDungeon) { Part(Timber,-W*.30f,-D*.10f,35,75,55,60); Part(LanternGlass,-W*.30f,-D*.10f,68,76,56,8); }
    const FVector Mouth=Base+Facing.RotateVector(FVector(CX,CY,H+145));
    const FVector Vault(Base.X,Base.Y,-3200);
    const FVector Escape=Vault+FVector(1050,0,100);
    if(bDungeon)
    {
     Box(Wall,Vault+FVector(0,0,-25),FVector(2600,1400,50));
     Box(Wall,Vault+FVector(0,0,460),FVector(2600,1400,60));
     for(float Side : {-1.f,1.f})
     {
      Box(Wall,Vault+FVector(0,Side*700,215),FVector(2600,50,430));
      Box(Wall,Vault+FVector(Side*1300,0,215),FVector(50,1400,430));
     }
     // Alternating partitions form a short winding underground passage.
     for(int32 I=0;I<3;++I)
     {
      const float X=-550.f+I*500.f;
      Box(Wall,Vault+FVector(X,(I%2?1.f:-1.f)*220,210),FVector(65,900,420));
     }
     for(int32 I=0;I<5;++I)
     {
      const FVector Torch=Vault+FVector(-1050+I*500, (I%2?1.f:-1.f)*610,240);
      Box(LanternGlass,Torch,FVector(24,24,40));
      auto* Light=NewObject<UPointLightComponent>(District);
      District->AddInstanceComponent(Light);
      Light->SetupAttachment(Root);
      Light->SetMobility(EComponentMobility::Movable);
      Light->SetRelativeLocation(Torch);
      Light->SetLightColor(FLinearColor(1.f,.58f,.24f));
      Light->SetIntensity(2800);
      Light->SetAttenuationRadius(850);
      Light->SetCastShadows(false);
      Light->RegisterComponent();
     }
     Box(Timber,Vault+FVector(1230,0,115),FVector(18,150,230));
     Box(LanternGlass,Vault+FVector(1215,0,210),FVector(10,24,24));
    }
    const FVector Landing=bDungeon?Vault+FVector(-1050,0,115):Base+Facing.RotateVector(FVector(0,-D*.12f,115));
    const FVector Chest=Base+Facing.RotateVector(FVector(-W*.30f,-D*.10f,100));
    FTimerHandle SecretTimer;
    World->GetTimerManager().SetTimer(SecretTimer,FTimerDelegate::CreateWeakLambda(District,[World,Mouth,Landing,Chest,Door,DoorPosition,Base,Facing,D,bDungeon,Escape,bEntered=false,bUnlocked=false]() mutable
    {
     auto* PC=World->GetFirstPlayerController();
     auto* Hero=PC?Cast<ACryptHero>(PC->GetPawn()):nullptr;
     if(!Hero) return;
     const FVector P=Hero->GetActorLocation();
     if(FVector::DistSquared2D(P,Mouth)<FMath::Square(48.) && P.Z>Mouth.Z+35 && P.Z<Mouth.Z+160 && Hero->GetVelocity().Z<0)
     {
      Hero->SetActorLocation(Landing,false,nullptr,ETeleportType::TeleportPhysics);
      Hero->GetCharacterMovement()->StopMovementImmediately();
      bEntered=true;
      if(auto* Sound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Environment/MindControl/Audio/ChimneyMagic.ChimneyMagic")))
       UGameplayStatics::PlaySound2D(Hero,Sound,Hero->GetAudioSetting(0)*Hero->GetAudioSetting(4));
     }
     if(bDungeon)
     {
      if(FVector::DistSquared(P,Escape)<FMath::Square(115.))
      {
       const double X=CryptWorld::CastleOffsetX+4100., Y=650.;
       Hero->SetActorLocation(FVector(X,Y,CryptDungeons::GetGroundHeight(X,Y)+115),false,nullptr,ETeleportType::TeleportPhysics);
       Hero->GetCharacterMovement()->StopMovementImmediately();
      }
      return;
     }
     if(bEntered) bUnlocked=true;
     if(bUnlocked && IsValid(Door))
     {
      const FVector Local=Facing.UnrotateVector(P-Base);
      const bool bExit=Local.Y>-D/2-100 && Local.Y<-D/2+120 && FMath::Abs(Local.X)<100 && Local.Z<240;
      Door->SetRelativeLocation(DoorPosition+(bExit?FVector(0,0,230):FVector::ZeroVector));
      Door->SetCollisionEnabled(bExit?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
     }
     if(bEntered && FVector::DistSquared(P,Chest)<FMath::Square(125.))
     {
      bool bClaimed=false;
      if(GConfig) GConfig->GetBool(TEXT("MindControl.Secrets"),TEXT("FirstCottageChest"),bClaimed,GGameUserSettingsIni);
      if(!bClaimed)
      {
       Hero->AddTreasure(250);
       if(GConfig) { GConfig->SetBool(TEXT("MindControl.Secrets"),TEXT("FirstCottageChest"),true,GGameUserSettingsIni); GConfig->Flush(false,GGameUserSettingsIni); }
      }
      bEntered=false;
     }
    }),.05f,true);
   }
   else
   {
    Part(Wall,W*.32f,D*.19f,H+60,62,60,170);
    Part(Sill,W*.32f,D*.19f,H+145,76,73,12);
    Part(Metal,W*.32f,D*.19f,H+152,46,42,5);
   }
   Part(Trim,0,Front-10,211,139,16,17);
   Part(Metal,82,Front-19,181,12,19,42);
   Part(LanternGlass,82,Front-23,179,9,21,24);
   Part(Trim,-W*.33f,D*.40f,124,83,31,9);
   Part(Trim,-W*.33f,D*.40f,163,83,31,9);
   Part(Shutter,-W*.33f,D*.39f,136,21,19,23);
   Part(Timber,0,D*.10f,77,105,73,10);
   for (float X : {-43.f,43.f})
    for (float Y : {D*.10f-28.f,D*.10f+28.f})
     Part(Timber,X,Y,38,8,8,76);
   Part(Timber,-W*.27f,D*.34f,57,74,47,108);
   if (bWork)
   {
    Part(Timber,W*.28f,D*.31f,83,122,63,14);
    Part(Tile,W*.28f,D*.31f,37,109,49,70);
    Part(Timber,-W*.24f,-D*.24f,26,48,48,52);
    Part(Timber,-W*.24f,-D*.24f,61,42,42,39);
   }
   else
   {
    Part(Timber,W*.28f,D*.23f,31,103,155,42);
    Part(Fabric,W*.28f,D*.23f,55,98,148,16);
    Part(Fabric,W*.28f,D*.36f,65,80,33,15);
    Part(Trim,W*.28f,D*.41f,74,109,11,84);
    Part(Fabric,W*.28f,D*.19f,66,100,82,7);
    Part(Fabric,0,-D*.21f,11,95,99,2);
    Part(Sill,0,D*.43f,32,93,36,31);
    Part(Metal,0,D*.41f,53,47,27,12);
    Part(Fabric,-W*.26f,-D*.20f,13,76,64,8);
    Part(Tile,-W*.29f,D*.12f,29,62,48,40);
    Part(Timber,-W*.28f,-D*.34f,42,70,48,77);
    Part(Tile,-W*.28f,-D*.34f,83,73,50,8);
    Part(Timber,W*.27f,-D*.31f,30,63,40,48);
    Part(Fabric,W*.27f,-D*.31f,56,58,39,9);
   }
  };

  // The approved signs have their wall-end at the local origin. Their long
  // horizontal axis may map to either X or Y through the glTF importer.
  const auto HangingShopSign=[&](const TCHAR* Name,FVector Threshold,FVector Front,double Height)
  {
   const FString Path=FString::Printf(TEXT("/Game/Environment/MindControl/ShopSigns/%s/%s.%s"),Name,Name,Name);
   auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
   if(!Mesh) return false;
   Front.Z=0.;
   Front=Front.GetSafeNormal();
   if(Front.IsNearlyZero()) return false;
   const auto Bounds=Mesh->GetBounds();
   const bool bLongX=Bounds.BoxExtent.X>Bounds.BoxExtent.Y;
   const double Ext=bLongX?Bounds.BoxExtent.X:Bounds.BoxExtent.Y;
   const double Mid=bLongX?Bounds.Origin.X:Bounds.Origin.Y;
   if(Ext<1. || FMath::Abs(Mid)<Ext*.35)
   {
    UE_LOG(LogTemp,Warning,TEXT("Invalid hanging sign wall pivot: %s"),Name);
    return false;
   }
   const FVector LocalOut=bLongX?FVector(FMath::Sign(Mid),0,0):FVector(0,FMath::Sign(Mid),0);
   const FRotator Rotation(0,Front.Rotation().Yaw-LocalOut.Rotation().Yaw,0);
   const double Scale=200./(2.*Ext);
   const FVector Side(-Front.Y,Front.X,0);
   FVector Mount=Threshold+Front*35.+Side*180.+FVector(0,0,Height);
   // Find the actual facade alongside the doorway, rather than mounting
   // the bracket on the doorway or a guessed building boundary.
   FCollisionQueryParams Query(SCENE_QUERY_STAT(HangingShopSign),true);
   for(double Offset:{180.,-180.,240.,-240.})
   {
    const FVector P=Threshold+Side*Offset+FVector(0,0,Height);
    FHitResult Hit;
    if(World->LineTraceSingleByChannel(Hit,P+Front*400.,P-Front*190.,ECC_Visibility,Query))
    {
     Mount=Hit.ImpactPoint-Front*2.;
     break;
    }
   }
   const FVector LocalMount=Bounds.Origin-LocalOut*Ext;
   const FVector Position=Mount-Rotation.RotateVector(LocalMount*Scale);
   auto* Component=NewObject<UStaticMeshComponent>(District);
   District->AddInstanceComponent(Component);
   Component->SetupAttachment(Root);
   Component->SetMobility(EComponentMobility::Static);
   Component->SetStaticMesh(Mesh);
   Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Component->SetCanEverAffectNavigation(false);
   Component->SetRelativeTransform(FTransform(Rotation,Position,FVector(Scale)));
   Component->RegisterComponent();
   return true;
  };

  // Ravenshollow reference-map landmarks, kept outside the fountain plaza.
  const auto LandmarkLabel=[&](const TCHAR* Name,FVector At)
  {
   auto* Label=NewObject<UTextRenderComponent>(District);
   District->AddInstanceComponent(Label);
   Label->SetupAttachment(Root);
   Label->SetRelativeLocation(At);
   Label->SetRelativeRotation(FRotator(0,-90,0));
   Label->SetHorizontalAlignment(EHTA_Center);
   Label->SetWorldSize(48);
   Label->SetText(FText::FromString(Name));
   Label->RegisterComponent();
  };
  // Inn northeast of square, general store southwest, guild hall farther east.
  struct FLandmarkPlot { const TCHAR* Name; double X,Y; float W,D; int32 Style; const TCHAR* Asset; };
  const FLandmarkPlot Landmarks[]={
   {TEXT("The Stag Inn"),CryptWorld::InnX,CryptWorld::InnY,1800,1200,2,TEXT("Stag_Inn")},
   {TEXT("General Store"),RavenPlan::Store.x,RavenPlan::Store.y,1200,900,0,TEXT("General_Store")},
   {TEXT("Guild Hall"),RavenPlan::Guild.x,RavenPlan::Guild.y,1500,1100,1,TEXT("Guild_Hall")}
  };
  for(const auto& L:Landmarks)
  {
   const bool bDetailed=MedievalMesh(L.Asset,FVector(L.X,L.Y,Ground));
   if(!bDetailed) Building(FVector(L.X,L.Y,Ground),L.W,L.D,L.Style,true);
   if(L.Style==1 && !Doors.IsEmpty()) GuildHall::LocateRaven(Doors.Last().Threshold,Doors.Last().Outside);
   if(bDetailed && L.Style==2)
   {
    // Follow the actual imported entrance, keeping the lights along the
    // long axis in both the common room and the upstairs gallery.
    const FVector Front=(Doors.Last().Outside-Doors.Last().Threshold).GetSafeNormal2D();
    const FVector Along(-Front.Y,Front.X,0);
    const FVector InnOrigin=MedievalBatches.FindChecked(FString(L.Asset))->GetStaticMesh()->GetBounds().Origin;
    StagInn::Locate(World,FVector(L.X,L.Y,Ground),Front,InnOrigin);
    StagInn::OpenDesk(World,&ServiceMeshOffset);
    auto* DeskLight=NewObject<UPointLightComponent>(District);
    District->AddInstanceComponent(DeskLight);
    DeskLight->SetupAttachment(Root);
    DeskLight->SetMobility(EComponentMobility::Movable);
    DeskLight->SetRelativeLocation(StagInn::At(-316.,362.,235.));
    DeskLight->SetLightColor(FLinearColor(1.f,.68f,.40f));
    DeskLight->SetIntensity(3150.f);
    DeskLight->SetAttenuationRadius(350.f);
    DeskLight->SetCastShadows(false);
    DeskLight->RegisterComponent();
    for(float Z:{242.f,570.f})
     for(float X:{-533.f,0.f,533.f})
     {
      auto* Light=NewObject<UPointLightComponent>(District);
      District->AddInstanceComponent(Light);
      Light->SetupAttachment(Root);
      Light->SetMobility(EComponentMobility::Movable);
      Light->SetRelativeLocation(FVector(L.X,L.Y,Ground+Z)+Along*X+Front*(Z>340.f?-52.:68.));
      Light->SetLightColor(FLinearColor(1.f,.67f,.37f));
      Light->SetIntensity(4600);
      Light->SetAttenuationRadius(750);
      Light->SetCastShadows(false);
      Light->RegisterComponent();
     }
   }
   const TCHAR* SignName=L.Style==2?TEXT("Sign_Inn"):L.Style==0?TEXT("Sign_GeneralStore"):TEXT("Sign_Guild");
   if(!HangingShopSign(SignName,Doors.Last().Threshold,Doors.Last().Outside-Doors.Last().Threshold,350.))
    LandmarkLabel(L.Name,Doors.Last().Outside+FVector(0,0,275));

  }
  // Gilded Crown: dedicated walk-in pub with unobstructed central poker room.
  const FVector Pub(CryptWorld::GildedCrownX,CryptWorld::GildedCrownY,Ground);
  // The front door and all existing seat anchors are unchanged. Extension
  // occupies the second 9.6 m bay on the garden side of the old building.
  RecordDoor(Pub+FVector(0,480,0),FVector2D(650,960),FVector(0,-1,0),Pub+FVector(0,-480,0));
  auto PubPart=[&](auto* B,FVector P,FVector Size,FRotator Rot=FRotator::ZeroRotator){Box(B,Pub+P,Size,Rot);};
  PubPart(Timber,FVector(0,480,5),FVector(1300,1920,10));
  PubPart(Wall,FVector(0,1440,290),FVector(1300,30,580));
  for(float Side:{-1.f,1.f}){
   PubPart(Wall,FVector(Side*650,480,290),FVector(30,1920,580));
   PubPart(Wall,FVector(Side*390,-480,290),FVector(520,30,580));
   PubPart(RoofPanels[1],FVector(Side*333,480,685),FVector(735,2020,24),FRotator(-Side*17.,0,0));
  }
  PubPart(Wall,FVector(0,-480,430),FVector(260,30,300));
  for(int32 Course=0;Course<12;++Course)
   for(double End:{-480.,1440.})
    PubPart(Timber,FVector(0,End,589.+17*Course),FVector(1260.-101*Course,30,18));
  // Double-sided, physical exterior sign; text sits on both faces, not in midair.
  auto* PubSignGold=Batch(Cube,Color(FLinearColor(.72f,.43f,.10f)),false);
  if(!HangingShopSign(TEXT("Sign_Pub"),Pub+FVector(0,-480,0),FVector(0,-1,0),410.))
  {
  auto* PubSignDark=Batch(Cube,NativeMaterial(TEXT("Oak"),Color(FLinearColor(.09f,.035f,.018f))),false);
  const FVector PubSignAt(0,-548,410);
  PubPart(PubSignGold,PubSignAt,FVector(346,14,106));
  PubPart(PubSignDark,PubSignAt,FVector(332,19,92));
  for(float Side:{-1.f,1.f})
  {
   PubPart(PubSignGold,PubSignAt+FVector(Side*167,0,0),FVector(8,22,89));
   PubPart(PubSignGold,PubSignAt+FVector(0,0,Side*47),FVector(333,22,5));
   PubPart(Metal,FVector(Side*119,-510,480),FVector(9,90,9));
   PubPart(Metal,FVector(Side*119,-480,469),FVector(16,12,42));
   for(int32 I=0;I<4;++I)
    PubPart(PubSignGold,FVector(Side*119,-548,471-I*6),FVector(5,5,8),FRotator(0,0,(I%2)*90));
   auto* SignText=NewObject<UTextRenderComponent>(District);
   District->AddInstanceComponent(SignText);SignText->SetupAttachment(Root);
   SignText->SetRelativeLocation(Pub+PubSignAt+FVector(0,Side*12,2));
   SignText->SetRelativeRotation(FRotator(0,Side*90,0));
   SignText->SetHorizontalAlignment(EHTA_Center);SignText->SetVerticalAlignment(EVRTA_TextCenter);
   SignText->SetTextRenderColor(FColor(255,211,112));SignText->SetWorldSize(27);
   SignText->SetText(FText::FromString(TEXT("The Gilded Crown\nPUB")));SignText->RegisterComponent();
  }
  PubPart(PubSignGold,PubSignAt+FVector(0,0,57),FVector(44,18,6));
  for(int32 I=-1;I<=1;++I)
   PubPart(PubSignGold,PubSignAt+FVector(I*18,0,67),FVector(7,16,I==0?26.:17.));
  }
  for(float Side:{-1.f,1.f})
  {
   PubPart(Trim,FVector(Side*152,-500,147),FVector(19,34,294));
   PubPart(Trim,FVector(0,-500,294),FVector(324,34,20));
   // Detailed exterior lanterns are placed below from the imported HD mesh.
  }
  const FVector TableAt(0,CryptWorld::GildedCrownTableOffsetY,0);
  auto LoadPubMesh=[](const TCHAR* Name)
  {
   const FString Path=FString::Printf(TEXT("/Game/Environment/GildedCrown/Runtime/%s/%s.%s"),Name,Name,Name);
   return LoadObject<UStaticMesh>(nullptr,*Path);
  };
  auto SpawnPubMesh=[&](UStaticMesh* Mesh,FVector Location,FRotator Rotation,FVector Scale)
  {
   if(!Mesh) return;
   if(auto* Actor=World->SpawnActor<AStaticMeshActor>(Location,Rotation))
   {
    auto* Component=Actor->GetStaticMeshComponent();
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetStaticMesh(Mesh);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Actor->SetActorScale3D(Scale);
   }
  };
  // The structural collision walls stay in place. Overlay the real textured
  // HD facade meshes in front, keeping the central walk-through clear.
  auto PlaceHD=[&](const TCHAR* Name,double X,double Y,double Z,double Width,double Height,bool bFloor,bool bPanel,double FacadeYaw=0.)
  {
   auto* Mesh=LoadPubMesh(Name);
   if(!Mesh){UE_LOG(LogTemp,Error,TEXT("Missing required Gilded Crown HD mesh: %s"),Name);return;}
   const auto B=Mesh->GetBounds();
   if(B.BoxExtent.Z<=0.) return;
   // Orient thin front-facing glTF panels across the world X axis.
   const bool bRotate=B.BoxExtent.Y>B.BoxExtent.X;
   const FRotator Rot(0,FacadeYaw+(bRotate?-90.:0.),0);
   const double Span=2.*(bRotate?B.BoxExtent.Y:B.BoxExtent.X);
   const double Depth=2.*(bRotate?B.BoxExtent.X:B.BoxExtent.Y);
   const double WScale=Width/FMath::Max(1.,Span);
   const double HScale=Height/FMath::Max(1.,2.*B.BoxExtent.Z);
   const double Uniform=FMath::Min(WScale,HScale);
   const double SX=bPanel?WScale:Uniform;
   const double SZ=bPanel?HScale:Uniform;
   const double SY=bPanel?FMath::Min(Uniform,24./FMath::Max(1.,Depth)):Uniform;
   const FVector Scale=bRotate?FVector(SY,SX,SZ):FVector(SX,SY,SZ);
   FVector Center=Pub+FVector(X,Y,Z)+FRotator(0,FacadeYaw,0).RotateVector(FVector(0,-Depth*SY*.5,0));
   if(bFloor) Center.Z+=B.BoxExtent.Z*SZ;
   const FVector Location=Center-Rot.RotateVector(B.Origin*Scale);
   SpawnPubMesh(Mesh,Location,Rot,Scale);
  };
  for(double Side:{-1.,1.})
  {
   PlaceHD(TEXT("StoneWall"),Side*390.,-496.,290.,520.,580.,false,true);
   PlaceHD(TEXT("Window"),Side*470.,-525.,275.,225.,315.,false,false);
   PlaceHD(TEXT("Banner"),Side*300.,-530.,300.,100.,195.,false,false);
   PlaceHD(TEXT("Lantern"),Side*195.,-530.,234.,76.,125.,false,false);
   auto* Light=NewObject<UPointLightComponent>(District);
   District->AddInstanceComponent(Light);
   Light->SetupAttachment(Root);
   Light->SetMobility(EComponentMobility::Movable);
   Light->SetRelativeLocation(Pub+FVector(Side*195.,-620.,234.));
   Light->SetLightColor(FLinearColor(1.f,.60f,.25f));
   Light->SetIntensity(2300.f);
   Light->SetAttenuationRadius(275.f);
   Light->SetCastShadows(false);
   Light->RegisterComponent();
  }
  PlaceHD(TEXT("StoneWall"),0.,-496.,435.,260.,290.,false,true);
   for(double Y:{-240.,240.,720.,1200.})
   {
    PlaceHD(TEXT("StoneWall"),-666.,Y,290.,480.,580.,false,true,-90.);
    PlaceHD(TEXT("StoneWall"),666.,Y,290.,480.,580.,false,true,90.);
   }
   for(double X:{-433.333,0.,433.333})
    PlaceHD(TEXT("StoneWall"),X,1456.,290.,433.333,580.,false,true,180.);
  PlaceHD(TEXT("Planters"),-410.,-550.,12.,205.,145.,true,false);
  PlaceHD(TEXT("BarrelsAndCrate"),410.,-550.,12.,230.,150.,true,false);
  ASkeletalMeshActor* Bartender=nullptr;
  auto SpawnPubCharacter=[&](const TCHAR* Name,FVector FloorAt,FRotator Rotation,double Height,double MaxWidth,const char* Alias=nullptr)
  {
   const FString Folder=FString::Printf(TEXT("/Game/Environment/GildedCrown/Runtime/%s/"),Name);
   const FString MeshPath=Folder+FString::Printf(TEXT("%s.%s"),Name,Name);
   const FString AnimationPath=Folder+FString::Printf(TEXT("%s_PubLoop.%s_PubLoop"),Name,Name);
   auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*MeshPath);
   auto* Loop=LoadObject<UAnimSequence>(nullptr,*AnimationPath);
   if(!Mesh||!Loop) return false;
   const auto Bounds=Mesh->GetBounds();
   if(Bounds.BoxExtent.Z<=0.) return false;
   const bool bTender=FCString::Strcmp(Name,TEXT("Bartender"))==0;
   if(bTender) Rotation.Yaw=180.+ServiceMeshOffset(Mesh);
   const double Scale=bTender?Height/(2.*Bounds.BoxExtent.Z):FMath::Min(Height/(2.*Bounds.BoxExtent.Z),
    MaxWidth/FMath::Max(1.,2.*FMath::Max(Bounds.BoxExtent.X,Bounds.BoxExtent.Y)));
   FVector Location=FloorAt+FVector(0,0,(Bounds.BoxExtent.Z-Bounds.Origin.Z)*Scale);
   // Center the seated character laterally on the cushion even when its imported root is offset.
   if(bTender)
    Location-=Rotation.RotateVector(FVector(Bounds.Origin.X,Bounds.Origin.Y,0)*Scale);
   else
   {
    const FVector Side=Rotation.RotateVector(FVector::RightVector);
    const FVector Center=Rotation.RotateVector(Bounds.Origin*Scale);
    Location-=Side*FVector::DotProduct(Center,Side);
   }
   auto* Actor=World->SpawnActor<ASkeletalMeshActor>(Location,Rotation);
   if(!Actor) return false;
   Actor->Tags.Add(FName(Name));
   auto* Body=Actor->GetSkeletalMeshComponent();
   Body->SetSkeletalMesh(Mesh);
   Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Actor->SetActorScale3D(FVector(Scale));
   Body->PlayAnimation(Loop,true);
   if(bTender) Bartender=Actor;
   TownLabels::Register(Actor,Alias?Alias:TCHAR_TO_UTF8(Name),bTender?TEXT("Bartender"):TEXT("Patron"));
   return true;
  };
  auto* PubInterior=LoadPubMesh(TEXT("Gilded_Crown_Props"));
  if(PubInterior)
  {
   // prepare_gilded_crown encodes the Z-up hall as (5.8-y, 1+x) metres.
   // Its bounds centre is (+1,+1), exposing both Interchange axis signs.
   // The 19.2m long axis now runs north. Do not stretch people or furniture.
   const auto B=PubInterior->GetBounds();
   const bool bSwap=B.BoxExtent.X<B.BoxExtent.Y;
   const double SX=B.Origin.X<0.?-1.:1.;
   const double SY=B.Origin.Y<0.?-1.:1.;
   const FVector Scale(SX,bSwap?-SY:SY,1.);
   const FRotator Facing(0,bSwap?0.:-90.,0);
   const FVector Center=Facing.RotateVector(FVector(B.Origin.X,B.Origin.Y,0)*Scale);
   SpawnPubMesh(PubInterior,Pub+FVector(0,480,12)-Center,Facing,Scale);
  }
  auto* TableWood=Batch(Cylinder?Cylinder:Cube,Oak,true);
  if(PubInterior)
  {
   PubPart(TableWood,TableAt+FVector(0,0,46),FVector(212,118,68));
   TableWood->SetVisibility(false);
   // Keep the textured imported felt visible; collision is separate from visual geometry.
   auto* Walkable=Batch(Cube,Oak,true);
   const auto Solid=[&](double X,double Y,double Z,double W,double D,double H)
   {
    PubPart(Walkable,FVector(X,Y,Z+12.),FVector(W,D,H));
   };
   Solid(0,480,-5,1300,1920,10);
   // Carved counter, shelf wall and returns enclose a separate bartender lane.
   Solid(488,-228,48,77,452,96);
   Solid(435,-228,16,6,434,7);
   Solid(601,-227,125,51,433,250);
   for(double Y:{-441.,-15.}) Solid(556,Y,48,110,15,96);
   // The hearth leaves a 120 cm gallery passage behind the flue.
   Solid(0,1190,123,326,183,246);
   Solid(0,1205,481,255,156,470);
   Solid(0,1301,314,1240,232,24);
   Solid(-539,385,314,162,1600,24);
   Solid(-458,386,373,15,1600,94);
   Solid(-535,-414,373,160,15,94);
   Solid(-295,1186,373,326,15,94);
   Solid(282,1186,373,300,15,94);
   for(double X:{-435.,-190.,190.,430.}) Solid(X,1200,151,25,25,302);
   for(double Y:{-392.,395.,1128.}) Solid(-472,Y,151,25,25,302);
   for(int32 Step=0;Step<20;++Step)
   {
    const double Top=(Step+1)*16.3;
    const double Y=600.+30.*Step;
    Solid(512,Y,Top*.5,154,30,Top);
    for(double X:{432.,592.}) Solid(X,Y,Top+44.,12,30,88);
   }
   // Six feet from the finished floor. Keep the steps and duet on the same rise.
   const double Deck=CrownService::StageHeight;
   Solid(CrownService::PropBarrel.x,CrownService::PropBarrel.y,33,44,44,66);
   Solid(-317,765,Deck*.5,254,600,Deck);
   Solid(-441,765,Deck+125,6,600,250);
   for(int32 Step=0;Step<CrownService::Risers-1;++Step)
   {
    const double Top=Deck*(Step+1)/CrownService::Risers;
    const double Y=CrownService::StairStart+(Step+.5)*CrownService::Tread;
    Solid(CrownService::StairCenter,Y,Top*.5,CrownService::StairWidth,CrownService::Tread,Top);
   }
   // The panelled front is continuous. The two entry lanes run between
   // the pulled-back curtains on the dining-room side of the deck.
   Solid(CrownService::StageFront+3.,765,Deck*.5-2.,6,600,Deck-4.);
   for(double X:{-204.,-424.}) Solid(X,529.,Deck+122,38,120,244);
   for(double X:{-220.,-398.}) Solid(X,1001.,Deck+122,32,120,244);
   for(int32 Index=-CrownService::SeatPairs;Index<=CrownService::SeatPairs;++Index)
   {
    const auto P=CrownService::audienceSeat(Index);
    const FVector Chair(P.x,P.y,12.);
    // Face straight along -X toward the apron, with the backrest on the aisle side.
    const FRotator Face(0.,180.,0.);
    PubPart(Walkable,Chair+FVector(0,0,23),FVector(42,43,46),Face);
    PubPart(Walkable,Chair-Face.Vector()*19.+FVector(0,0,70),FVector(7,43,49),Face);
    if(auto* Marker=World->SpawnActor<ATargetPoint>(Pub+Chair,Face))
     Marker->Tags.Add(TEXT("GildedCrownAudience"));
   }
   for(FVector2D P:{FVector2D(-480,155),FVector2D(491,280)})
   {
    Solid(P.X,P.Y,39,94,94,78);
    for(double Y:{-82.,82.}) Solid(P.X,P.Y+Y,41,40,43,82);
   }
   Solid(-510,1310,42,166,116,84);
   Solid(546,92,42,70,139,84);
   for(FVector2D P:{FVector2D(-475,1110),FVector2D(418,1126),FVector2D(-460,-58),FVector2D(516,449)})
    Solid(P.X,P.Y,74,25,25,148);
   // Seat zero is the player interaction point and remains approachable.
   for(int32 Seat=1;Seat<6;++Seat)
   {
    const FVector Offset=CryptWorld::GildedCrownChairOffset(Seat,true);
    const FRotator Face=(-Offset).Rotation();
    PubPart(Walkable,TableAt+Offset+FVector(0,0,36),FVector(36,36,48),Face);
    PubPart(Walkable,TableAt+Offset+Offset.GetSafeNormal2D()*17.+FVector(0,0,74),
     FVector(8,36,42),Face);
   }
   Walkable->SetVisibility(false);
   Walkable->SetCastShadow(false);
   Walkable->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
   Walkable->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
   GildedCrownHearth::Spawn(District,Root,Pub);
   // Floor anchored inside the return panels. No navigation or roaming AI.
   SpawnPubCharacter(TEXT("Bartender"),Pub+FVector(548,CrownService::Taproom::lane(false),12),FRotator(0,180,0),190.,0.);
  }
  else
  {
   auto* TableFelt=Batch(Cylinder?Cylinder:Cube,Color(FLinearColor(.23f,.027f,.050f)),false);
   PubPart(TableWood,TableAt+FVector(0,0,40),FVector(55,55,80));
   PubPart(TableWood,TableAt+FVector(0,0,82),FVector(235,235,14));
   PubPart(TableFelt,TableAt+FVector(0,0,91),FVector(207,207,4));
   PubPart(Timber,FVector(488,-228,58),FVector(68,466,96));
   PubPart(Timber,FVector(610,-228,108),FVector(30,466,196));
   SpawnPubCharacter(TEXT("Bartender"),Pub+FVector(551,-228,10),FRotator(0,180,0),190.,0.);
  }
  for(int32 Seat=0;Seat<6;++Seat)
  {
   const FVector ChairOffset=CryptWorld::GildedCrownChairOffset(Seat,PubInterior!=nullptr);
   const FVector Dir=ChairOffset.GetSafeNormal2D();
   const FVector Chair=TableAt+ChairOffset;
   const FRotator Face=(TableAt-Chair).Rotation();
   if(!PubInterior)
   {
    PubPart(Trim,Chair+FVector(0,0,43),FVector(58,58,9),Face);
    PubPart(Trim,Chair+Dir*28+FVector(0,0,77),FVector(9,58,65),Face);
    for(float X:{-1.f,1.f}) for(float Y:{-1.f,1.f})
     PubPart(Trim,Chair+Face.RotateVector(FVector(X*23,Y*23,22)),FVector(7,7,44),Face);
   }
   if(Seat==0)
   {
    const double FeltZ=CryptWorld::GildedCrownFeltHeight(PubInterior!=nullptr);
    auto* Marker=World->SpawnActor<ATargetPoint>(Pub+Chair+FVector(0,0,FeltZ),Face);
    if(Marker)
    {
     Marker->Tags.Add(TEXT("GildedCrownSeat"));
     if(PubInterior) Marker->Tags.Add(TEXT("GildedCrownFurnished"));
    }
    continue;
   }
   const FVector ChairFloor=Pub+Chair+FVector(0,0,12);
   // Prepared rigs are authored facing +X; face each torso toward the table.
   if(SpawnPubCharacter(CryptWorld::GildedCrownPlayers[Seat-1],ChairFloor,Face,123.,67.))
    continue;
   if(auto* Fallback=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Characters/Town/Townsperson.Townsperson")))
   {
    const auto Bounds=Fallback->GetBounds();
    const double Scale=135./FMath::Max(1.,2.*Bounds.BoxExtent.Z);
    const double Height=47+(Bounds.BoxExtent.Z-Bounds.Origin.Z)*Scale*.72;
    SpawnPubMesh(Fallback,Pub+Chair+FVector(0,0,Height),Face,FVector(Scale,Scale,Scale*.72));
   }
  }
  // Two separate dining tables on the front side of the pub. Leave the
  // entrance, poker seat, bar service aisle and stairs unobstructed.
  auto* DiningWood=Batch(Cylinder?Cylinder:Cube,Oak,true);
  auto* DiningChairs=Batch(Cube,Oak,true);
  if(PubInterior)
  {
   // Decorated chairs, pedestal tables and inset felt are exported with the room.
   DiningChairs->SetVisibility(false);
   DiningWood->SetVisibility(false);
   DiningChairs->SetCastShadow(false);
   DiningWood->SetCastShadow(false);
  }
  const double DiningFloor=PubInterior?12.:10.;
  const FVector DiningTables[]={FVector(-400,-245,DiningFloor),FVector(298,-245,DiningFloor)};
  const TCHAR* DiningPatrons[]={TEXT("Borin"),TEXT("Elira")};
  for(int32 I=0;I<2;++I)
  {
   const FVector At=DiningTables[I];
   if(I==0)
   {
    // Convert the existing left dining footprint instead of obstructing the pub's
    // entrance, poker seats, stairs or service aisle. Seat zero faces north.
    const FVector Seats[]={FVector(0,-86,0),FVector(86,0,0),FVector(0,86,0),FVector(-86,0,0)};
    const TCHAR* Names[]={TEXT("Maela"),TEXT("Garrick"),TEXT("Neris")};
    const TCHAR* ExistingModels[]={TEXT("Elf0"),TEXT("Dwarf0"),TEXT("Artisan0")};
    PubPart(DiningWood,At+FVector(0,0,76),FVector(116,116,10));
    PubPart(DiningWood,At+FVector(0,0,35),FVector(27,27,70));
    auto* DiceFelt=Batch(Cylinder?Cylinder:Cube,Color(FLinearColor(.035f,.22f,.095f)),false);
    if(!PubInterior) PubPart(DiceFelt,At+FVector(0,0,82),FVector(105,105,2));
    // Test geometries use the existing engine meshes: five actual world dice
    // with six pip faces, synchronized to the free Crown Dice seat.
    auto* Ivory=Color(FLinearColor(.91f,.79f,.56f));
    auto* Ink=Color(FLinearColor(.025f,.018f,.012f));
    const FVector FaceNormal[]={FVector::UpVector,-FVector::UpVector,FVector::ForwardVector,-FVector::ForwardVector,FVector::RightVector,-FVector::RightVector};
    const int32 Faces[]={1,6,2,5,3,4};
    if(Cube&&Sphere)
    for(int32 D=0;D<5;++D)
    {
     const FVector DieAt=Pub+At+FVector((D-2)*15.,-10.,88.);
     if(auto* Die=World->SpawnActor<AStaticMeshActor>(DieAt,FRotator::ZeroRotator))
     {
      Die->Tags.Add(TEXT("GildedCrownPhysicalDie"));
      Die->Tags.Add(FName(*FString::Printf(TEXT("CrownDie%d"),D)));
      auto* Body=Die->GetStaticMeshComponent();Body->SetMobility(EComponentMobility::Movable);
      Body->SetStaticMesh(Cube);if(Ivory)Body->SetMaterial(0,Ivory);
      Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);Die->SetActorScale3D(FVector(.10));
      for(int32 F=0;F<6;++F)
      {
       const FVector N=FaceNormal[F];
       const FVector U=FMath::Abs(N.Z)>.5?FVector::ForwardVector:FVector::UpVector;
       const FVector V=FVector::CrossProduct(N,U).GetSafeNormal();
       for(int32 X=-1;X<=1;++X)for(int32 Y=-1;Y<=1;++Y)
       {
        if(!CrownDice::pip(Faces[F],X,Y))continue;
        auto* Dot=NewObject<UStaticMeshComponent>(Die);Die->AddInstanceComponent(Dot);
        Dot->SetupAttachment(Body);Dot->SetMobility(EComponentMobility::Movable);
        Dot->SetStaticMesh(Sphere);if(Ink)Dot->SetMaterial(0,Ink);
        Dot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Dot->SetRelativeLocation(N*50.2+U*(X*27.)+V*(Y*27.));
        Dot->SetRelativeScale3D(FVector(.115,.115,.028));
        Dot->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector,N).Rotator());
        Dot->RegisterComponent();
       }
      }
     }
    }
    auto* DiceTitle=NewObject<UTextRenderComponent>(District);
    District->AddInstanceComponent(DiceTitle);DiceTitle->SetupAttachment(Root);
    DiceTitle->SetRelativeLocation(Pub+At+FVector(0,55,111));
    DiceTitle->SetRelativeRotation(FRotator(0,-90,0));
    DiceTitle->SetHorizontalAlignment(EHTA_Center);DiceTitle->SetVerticalAlignment(EVRTA_TextCenter);
    DiceTitle->SetTextRenderColor(FColor(255,203,97));DiceTitle->SetWorldSize(12);
    DiceTitle->SetText(FText::FromString(TEXT("CROWN DICE")));DiceTitle->RegisterComponent();
    for(int32 Seat=0;Seat<4;++Seat)
    {
     const FVector Off=Seats[Seat],Chair=At+Off,Dir=Off.GetSafeNormal2D();
     const FRotator Face=(-Off).Rotation();
     PubPart(DiningChairs,Chair+FVector(0,0,42),FVector(43,43,8),Face);
     PubPart(DiningChairs,Chair+Dir*20+FVector(0,0,67),FVector(7,43,44),Face);
     for(double X:{-1.,1.})for(double Y:{-1.,1.})
      PubPart(DiningChairs,Chair+Face.RotateVector(FVector(X*17.,Y*17.,20)),FVector(7,7,40),Face);
     if(Seat==0)
     {
      if(auto* Marker=World->SpawnActor<ATargetPoint>(Pub+Chair+FVector(0,0,81),Face))
       Marker->Tags.Add(TEXT("GildedCrownDiceSeat"));
      continue;
     }
     // Prefer dedicated approved seated rigs when imported; use distinct existing
     // town character meshes as temporary visual stand-ins, never the poker players.
     if(!SpawnPubCharacter(Names[Seat-1],Pub+Chair,Face,123.,67.))
     {
      const TCHAR* Asset=ExistingModels[Seat-1];
      const FString Path=FString::Printf(TEXT("/Game/Characters/Town/Settlers/%s.%s"),Asset,Asset);
      if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path))
      {
       const auto B=Mesh->GetBounds();
       const double Scale=FMath::Min(135./FMath::Max(1.,2.*B.BoxExtent.Z),50./FMath::Max(1.,2.*FMath::Max(B.BoxExtent.X,B.BoxExtent.Y)));
       SpawnPubMesh(Mesh,Pub+Chair+FVector(0,0,46.+(B.BoxExtent.Z-B.Origin.Z)*Scale*.70),Face,FVector(Scale,Scale,Scale*.70));
      }
     }
    }
    continue;
   }
   PubPart(DiningWood,At+FVector(0,0,76),FVector(94,94,10));
   PubPart(DiningWood,At+FVector(0,0,35),FVector(24,24,70));
   for(double Side:{-1.,1.})
   {
    const FVector Chair=At+FVector(0,Side*82.,0);
    PubPart(DiningChairs,Chair+FVector(0,0,42),FVector(43,43,8));
    PubPart(DiningChairs,Chair+FVector(0,Side*20.,67),FVector(43,7,44));
    for(double X:{-1.,1.}) for(double Y:{-1.,1.})
     PubPart(DiningChairs,Chair+FVector(X*17.,Y*17.,20),FVector(7,7,40));
   }
   if(PubInterior)
    SpawnPubCharacter(DiningPatrons[I],Pub+At+FVector(0,82,0),FRotator(0,-90,0),123.,67.,"Mira Reed");
  }
  // A single bartender arbitrates the taps. Start the server timers after
  // the bar timer so ownership can pass directly to a waiting server.
  auto* Tankard=LoadPubMesh(TEXT("Tankard"));
  if(PubInterior && Bartender && Tankard && Cylinder && Sphere)
  {
   const TSharedPtr<CrownService::Duet> Duet=MakeShared<CrownService::Duet>();
   const TSharedPtr<CrownService::Bar> Bar=MakeShared<CrownService::Bar>();
   Bar->install(Bartender,Pub+FVector(0,0,DiningFloor),Tankard,Cylinder,Sphere,Color);
   FTimerHandle PourTimer;
   World->GetTimerManager().SetTimer(PourTimer,FTimerDelegate::CreateWeakLambda(Bartender,
    [World,Bartender,Bar,Last=double(World->GetTimeSeconds())]() mutable
    {
     const double Now=World->GetTimeSeconds();
     if(Now>Last) Bar->update(Bartender,Now-Last);
     Last=Now;
    }),1.f/60.f,true);
   const TCHAR* MaidNames[]={TEXT("BarmaidDark"),TEXT("BarmaidBlonde")};
   for(int32 I=0;I<2;++I)
   {
    const TCHAR* Name=MaidNames[I];
    const FString Folder=FString::Printf(TEXT("/Game/Environment/GildedCrown/Runtime/%s/"),Name);
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*(Folder+FString::Printf(TEXT("%s.%s"),Name,Name)));
    auto* Walk=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk_Fast_Loop.Walk_Fast_Loop")));
    auto* Serve=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Serve_Drinks.Serve_Drinks")));
    auto* Dance=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Crown_Duet.Crown_Duet")));
    auto* KitClip=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Crown_Props.Crown_Props")));
    auto* KitMesh=LoadPubMesh(I==0?TEXT("KitDark"):TEXT("KitBlonde"));
    if(!Mesh||!Walk||!Serve||!Dance||!KitClip||!KitMesh||
       Dance->GetSkeleton()!=Mesh->GetSkeleton()||KitClip->GetSkeleton()!=Mesh->GetSkeleton())
    {
     UE_LOG(LogTemp,Error,TEXT("Required Gilded Crown barmaid mesh or animation not cooked: %s"),Name);
     continue;
    }
    const double Side=I==0?-1.:1.;
    const auto Bounds=Mesh->GetBounds();
    const double Scale=170./FMath::Max(1.,2.*Bounds.BoxExtent.Z);
    const FVector Lift(0,0,(Bounds.BoxExtent.Z-Bounds.Origin.Z)*Scale);
    CrownService::Trip Trip(I==1);
    const double OffsetYaw=ServiceMeshOffset(Mesh);
    const FVector Origin=Pub+FVector(0,0,DiningFloor)+Lift;
    const FVector Start=Origin+FVector(Trip.position.x,Trip.position.y,0);
    auto* Maid=World->SpawnActor<ASkeletalMeshActor>(Start,FRotator(0,Trip.heading+OffsetYaw,0));
    if(!Maid) continue;
    Maid->Tags.Add(TEXT("GildedCrownBarmaid"));
    Maid->Tags.Add(FName(Name));
    TownLabels::Register(Maid,I==0?"Nessa":"Elise",TEXT("Barmaid"));
    auto* Body=Maid->GetSkeletalMeshComponent();
    Body->SetSkeletalMesh(Mesh);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Maid->SetActorScale3D(FVector(Scale));
    Body->SetAnimInstanceClass(UGildedCrownAnimInstance::StaticClass());
    auto* ServiceAnim=Cast<UGildedCrownAnimInstance>(Body->GetAnimInstance());
    if(!ServiceAnim)
    {
     UE_LOG(LogTemp,Error,TEXT("Could not initialize barmaid animation for %s"),Name);
     Maid->Destroy();
     continue;
    }
    TArray<int32> RightArm,KitArm;
    int32 CaneIndex=INDEX_NONE;
    FName Grip=NAME_None;
    for(int32 B=0;B<Body->GetNumBones();++B)
    {
     const FName Bone=Body->GetBoneName(B);
     const FString Key=Bone.ToString().ToLower().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT("")).Replace(TEXT("-"),TEXT(""));
     const bool bHand=Key.EndsWith(TEXT("handr"))||Key.EndsWith(TEXT("righthand"))||Key==TEXT("rhand")||Key.EndsWith(TEXT("wristr"))||Key.EndsWith(TEXT("rightwrist"));
     if(bHand) Grip=Bone;
     if(Key.EndsWith(TEXT("cane"))) CaneIndex=B;
     const FString Suffix=I==0?TEXT("l"):TEXT("r");
     if(Key.EndsWith(TEXT("cane")) || Key.EndsWith(TEXT("canesilk")) ||
        Key.EndsWith(TEXT("spine")) || Key.EndsWith(TEXT("chest")) ||
        Key.EndsWith(FString(TEXT("clavicle"))+Suffix) || Key.EndsWith(FString(TEXT("upperarm"))+Suffix) ||
        Key.EndsWith(FString(TEXT("forearm"))+Suffix) || Key.EndsWith(FString(TEXT("hand"))+Suffix))
      KitArm.Add(B);
     if(bHand||Key.EndsWith(TEXT("clavicler"))||Key.EndsWith(TEXT("upperarmr"))||Key.EndsWith(TEXT("forearmr")))
      RightArm.Add(B);
    }
    if(CaneIndex==INDEX_NONE || Grip.IsNone())
    {
     UE_LOG(LogTemp,Error,TEXT("Missing show cane or serving hand on %s"),Name);
     Maid->Destroy();
     continue;
    }
    const auto Slot=CrownService::propSlot(I==1);
    auto* StoredKit=CrownService::Bar::part(Maid,KitMesh,nullptr);
    const auto KitBox=KitMesh->GetBounds();
    const double KitScale=91.872/FMath::Max(.01,2.*KitBox.BoxExtent.Z);
    const FRotator KitRot(0.,KitBox.BoxExtent.X>KitBox.BoxExtent.Y?90.:0.,0.);
    StoredKit->SetWorldScale3D(FVector(KitScale));
    StoredKit->SetWorldLocationAndRotation(Pub+FVector(Slot.x,Slot.y,DiningFloor+23.296)
     +KitRot.RotateVector((FVector(0,0,KitBox.BoxExtent.Z)-KitBox.Origin)*KitScale),KitRot);
    StoredKit->SetVisibility(true);
    ServiceAnim->InitializeProps(KitClip,KitArm,CaneIndex);
    // Each performer owns the clip recorded on her own skeleton.
    ServiceAnim->InitializeService(Walk,Serve,RightArm,Dance);
    UE_LOG(LogTemp,Display,TEXT("Pub %s mesh correction %.1f deg, walk %.2fs, arm joints %d"),Name,OffsetYaw,Walk->GetPlayLength(),RightArm.Num());
    auto* Carry=Bar->pumps[I].mug;
    auto MakeBeer=[&](FVector Base)
    {
     auto* Cup=CrownService::Bar::part(Maid,Tankard,nullptr);
     Cup->SetWorldScale3D(Carry->GetComponentScale());
     CrownService::Bar::placeCup(Cup,Base+FVector(0,0,8),CrownService::Bar::HandleYaw);
     return Cup;
    };
    auto* DiningBeer=MakeBeer(Pub+DiningTables[I]+(I==0?FVector(30,30,83):FVector(31,0,81)));
    auto* PokerBeer=MakeBeer(Pub+TableAt+FVector(Side*89,0,CryptWorld::GildedCrownFeltHeight(true)));
    const FVector Rail=Pub+FVector(CrownService::Taproom::RailX,Trip.position.y,DiningFloor+CrownService::Taproom::RailZ+8.);
    FTimerHandle MaidTimer;
    World->GetTimerManager().SetTimer(MaidTimer,FTimerDelegate::CreateWeakLambda(Maid,
     [World,Maid,Body,Trip,Duet,Bar,Origin,OffsetYaw,Rail,Carry,Grip,DiningBeer,PokerBeer,StoredKit,
      ServeSeconds=double(Serve->GetPlayLength()),LastTime=double(World->GetTimeSeconds())]() mutable
     {
      if(!IsValid(World)||!IsValid(Body)) return;
      auto* Animation=Cast<UGildedCrownAnimInstance>(Body->GetAnimInstance());
      if(!IsValid(Animation)) return;
      const double Now=World->GetTimeSeconds();
      const double Tick=Now-LastTime;
      LastTime=Now;
      if(Tick<=0.) return;
      CrownService::Point Player{1.e6,1.e6};
      if(auto* PC=World->GetFirstPlayerController())
       if(APawn* Pawn=PC->GetPawn())
       {
        const FVector P=Pawn->GetActorLocation()-Origin;
        if(FMath::Abs(P.Z-Trip.floorLift)<180.) Player={P.X,P.Y};
       }
      Trip.advance(Tick,Player,ServeSeconds,Duet.Get(),Bar.Get());
      const FVector Here=Origin+FVector(Trip.position.x,Trip.position.y,Trip.floorLift);
      Maid->SetActorLocationAndRotation(Here,FRotator(0,Trip.heading+OffsetYaw,0));
      Animation->SetServicePose(Trip.walkPhase,Trip.walkWeight,Trip.servePhase,Trip.carryWeight);
      Animation->SetShowPose(Trip.danceSeconds,Trip.danceWeight,Trip.propTime,Trip.atBarrel(),Trip.holdingKit);
      if(StoredKit->IsVisible()==Trip.holdingKit) StoredKit->SetVisibility(!Trip.holdingKit);
      // The bartender controls the same cup until it is placed on this rail.
      if(Trip.task==CrownService::Task::Waiting || Bar->orders[Trip.east]!=CrownService::Order::Empty || !IsValid(Carry)) return;
      const bool bPickup=Trip.task==CrownService::Task::Pickup;
      const bool bServing=Trip.task==CrownService::Task::Deliver;
      auto* Served=Trip.poker?PokerBeer:DiningBeer;
      const double Hold=Trip.mugInHand();
      if(bServing) Served->SetVisibility(Hold<=0.);
      const bool bVisible=bPickup||Hold>0.;
      if(Carry->IsVisible()!=bVisible) Carry->SetVisibility(bVisible);
      if(!bVisible) return;
      const FRotator Facing(0,Trip.heading,0);
      const FVector Hand=Body->GetSocketLocation(Grip)+Facing.RotateVector(FVector(9,2,0));
      const double Yaw=CrownService::Bar::HandleYaw;
      const auto CupBox=Carry->GetStaticMesh()->GetBounds();
      const FVector Rest=bPickup?Rail:Served->GetComponentLocation()
          +Served->GetComponentRotation().RotateVector(CupBox.Origin*Served->GetComponentScale().Z)
          -FRotator(0,Yaw,0).Vector()*2.1;
      const double Turn=FMath::FindDeltaAngleDegrees(Yaw,Trip.heading-167.);
      CrownService::Bar::placeCup(Carry,FMath::Lerp(Rest,Hand,Hold),Yaw+Hold*Turn);
     }),1.f/60.f,true);
   }
  }
  // Small pools keep overlapping lights bounded on Android. The hall also
  // carries static amber bounce in the second UV set for distant fixtures.
  for(FVector P:{FVector(0,75,317),FVector(-245,765,266),FVector(327,608,359),
                 FVector(408,-270,294),FVector(-395,-205,245),FVector(0,1320,492)})
  {
   auto* Light=NewObject<UPointLightComponent>(District);
   District->AddInstanceComponent(Light);
   Light->SetupAttachment(Root);
   Light->SetMobility(EComponentMobility::Movable);
   Light->SetRelativeLocation(Pub+P);
   Light->SetLightColor(FLinearColor(1.f,.60f,.30f));
   Light->SetIntensity(4600.f);
   Light->SetAttenuationRadius(515.f);
   Light->SetCastShadows(false);
   Light->RegisterComponent();
  }
  // Temple on the eastern side: nave, transepts, belfry and pitched spire.
  const FVector Temple=GroundAt(RavenPlan::Temple);
  if(!MedievalMesh(TEXT("Town_Temple"),Temple))
  {
  Building(Temple,820,1150,1,false);
  Building(Temple+FVector(-430,150,0),400,560,1,false,90.f);
  Building(Temple+FVector(430,150,0),400,560,1,false,90.f);
  Box(Wall,Temple+FVector(0,340,410),FVector(350,350,820));
  Box(Sill,Temple+FVector(0,340,830),FVector(410,410,45));
  for(float Side:{-1.f,1.f})
  {
   Box(RoofPanels[1],Temple+FVector(0,340+Side*95,970),FVector(420,340,35),FRotator(0,0,Side*55));
   Box(Windows,Temple+FVector(Side*177,340,680),FVector(8,100,160));
  }
  Box(Metal,Temple+FVector(0,340,1140),FVector(20,20,170));
  Box(Metal,Temple+FVector(0,340,1170),FVector(100,20,20));
  }
  LandmarkLabel(TEXT("Temple"),Doors.Last().Outside+FVector(0,0,340));

  // Main hub cottages use the same furnished house kits and face the square.
  for(int32 Cottage=0;Cottage<4;++Cottage)
  {
   const float X=1120.f+Cottage*650.f;
   const float Depth=390.f+34.f*(Cottage%3);
   const float Y=CryptWorld::TownNorth-1080.f;
   const float Front=Y+Depth/2;
   Building(FVector(X,Y,Ground),375.f+43.f*Cottage,Depth,Cottage,false,180.f,Cottage==0);
   const float SquareEdge=CryptWorld::TownNorth-885.f;
   Box(Road,FVector(X,(Front+SquareEdge)*.5f,Ground+5),FVector(119,FMath::Abs(SquareEdge-Front)+20,10));
  }

  // Separate eastern cottage, facing the town square from its north-east edge.
  Building(FVector(4080,CryptWorld::TownNorth+1150,Ground),390,410,1,false,0.f);
  // Concealed castle postern: separate outbound-only escape.
  const double ExitX=CryptWorld::CastleOffsetX+4100.;
  const FVector Postern(ExitX,-975,CryptDungeons::GetGroundHeight(ExitX,-975)+115);
  Box(Timber,Postern+FVector(0,12,0),FVector(120,18,220));
  Box(Metal,Postern+FVector(42,25,0),FVector(12,12,12));
  FTimerHandle PosternTimer;
  World->GetTimerManager().SetTimer(PosternTimer,FTimerDelegate::CreateWeakLambda(District,[World,Postern,ExitX]()
  {
   auto* PC=World->GetFirstPlayerController();
   auto* Hero=PC?Cast<ACryptHero>(PC->GetPawn()):nullptr;
   if(!Hero) return;
   const FVector P=Hero->GetActorLocation();
   if(P.Y>Postern.Y && FVector::DistSquared(P,Postern)<FMath::Square(105.))
   {
    const double Y=-1450.;
    Hero->SetActorLocation(FVector(ExitX,Y,CryptDungeons::GetGroundHeight(ExitX,Y)+115),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->GetCharacterMovement()->StopMovementImmediately();
   }
  }),.05f,true);
  // Curved stone lanes connect the residential clusters to the market.
  const auto StoneLane=[&](FVector A,FVector B,float Width)
  {
   const FVector Delta=B-A;
   CryptWorld::RavenRoads.Add({A,B});
   // Preserve the collision slab, the junctions and the connections to
   // doors. A shallow layer of rounded stones dresses long thoroughfares.
   if(auto* Setts=BankParts[Ford::Cobbles];Setts && Width>=245.f && Delta.Size()>215.)
   {
    const int32 Count=FMath::Max(1,FMath::RoundToInt(Delta.Size()/114.));
    const double Along=Delta.Size()/Count;
    for(int32 J=0;J<Count;++J)
    {
     const FVector Center=A+Delta*((J+.5)/Count);
     if(RavenPlan::InChannel({Center.X,Center.Y},930.) ||
        FVector::Dist2D(Center,Plaza)<1890.) continue;
     Ford::Course(Setts,Center+FVector(0,0,17.),(J%2?-Delta:Delta).GetSafeNormal(),FVector::UpVector,false,
                  FMath::Min(double(Width)-20.,297.),Along+.7);
    }
   }
   Box(Road,(A+B)*.5+FVector(0,0,9),FVector(Delta.Size()+Width*.22f,Width,18),Delta.Rotation());
  };
  const auto HouseType=[](int Floors)
  {
   return Floors==1?TEXT("H5_Cottage_OneStory"):Floors==2?TEXT("H5_Cottage_TwoStory"):TEXT("H5_Cottage");
  };
  TArray<FHousePet> HousePets;
  for(int32 Town=0;Town<5;++Town)
  {
    const float WorkDepth = 490 + 35 * (Town % 4);
    for (int32 Shop = 0; Shop < (Town==0 ? 3 : 0); ++Shop)
    {
     const double ShopY=RavenPlan::Shops[Shop].y;
     const double ShopX=RavenPlan::Shops[Shop].x;
     const TCHAR* ShopAssets[]={TEXT("A2_Armory"),TEXT("Blacksmith_Shop"),TEXT("Sorcerer_Shop")};
     const bool bDetailedShop=MedievalMesh(ShopAssets[Shop],FVector(ShopX,ShopY,Ground),180.f);
     if(!bDetailedShop) Building(FVector(ShopX, ShopY, Ground),440,WorkDepth,Town+Shop,true,180.f);

     const TCHAR* ShopNames[]={TEXT("Armory"),TEXT("Blacksmith"),TEXT("Sorcerer")};
     const TCHAR* ShopSignAssets[]={TEXT("Sign_Armory"),TEXT("Sign_Blacksmith"),TEXT("Sign_Sorcerer")};
     if(!HangingShopSign(ShopSignAssets[Shop],Doors.Last().Threshold,Doors.Last().Outside-Doors.Last().Threshold,350.))
     {
     auto* ShopLabel=NewObject<UTextRenderComponent>(District);
     District->AddInstanceComponent(ShopLabel);
     ShopLabel->SetupAttachment(Root);
     ShopLabel->SetRelativeLocation(Doors.Last().Outside+FVector(0,0,245));
     ShopLabel->SetRelativeRotation(FRotator(0,-90,0));
     ShopLabel->SetHorizontalAlignment(EHTA_Center);
     ShopLabel->SetWorldSize(26);
     ShopLabel->SetText(FText::FromString(ShopNames[Shop]));
     ShopLabel->RegisterComponent();
     }
     if(Shop==2)
      RavenFair::OpenHerbStand(World,&ServiceMeshOffset,Doors.Last().Threshold,Doors.Last().Outside);
     for(int32 Item=0;!bDetailedShop && Item<4;++Item)
     {
      const FVector Display(ShopX-140+Item*85,ShopY+WorkDepth*.34f,Ground);
      Box(Timber,Display+FVector(0,0,45),FVector(65,65,90));
      if(Shop==0)
      {
       Box(Metal,Display+FVector(0,0,135),FVector(45,25,70));
       Box(Metal,Display+FVector(0,0,184),FVector(30,30,30));
       Box(Metal,Display+FVector(0,-24,128),FVector(48,9,65));
      }
      else if(Shop==1)
      {
       Box(Metal,Display+FVector(0,0,145),FVector(8,5,95));
       Box(Timber,Display+FVector(0,0,94),FVector(35,10,8));
      }
      else
      {
       Box(LanternGlass,Display+FVector(0,0,112),FVector(22,22,40));
       Box(Timber,Display+FVector(0,0,138),FVector(14,14,12));
      }
     }
    }
    for (int32 Home = 0; Home < 5; ++Home)
    {
     const int32 Plot=Town*5+Home;
     const auto& Lot=RavenPlan::Homes[Plot];
     const bool bDungeonHouse=Plot==0;
     if(bDungeonHouse || !MedievalMesh(HouseType(Lot.floors),GroundAt(Lot.pos),Lot.yaw))
      Building(GroundAt(Lot.pos),420.f,420.f,Town+Home,false,Lot.yaw,false,bDungeonHouse);
     const FRavenDoor Access=Doors.Last();

     FHousePet& Pet=HousePets.AddDefaulted_GetRef();
     Pet.Shift=FMath::Fmod(17.f*Plot+12.f,240.f);
     Pet.Route={Access.Outside+FVector(36,0,10),Access.Threshold,Access.Outside,
                Access.Outside+FVector(87,0,0),Access.Threshold};
     for(int32 I=1;I<Pet.Route.Num();++I)
      Pet.PathLength+=FVector::Dist(Pet.Route[I-1],Pet.Route[I]);
    }
  }

  // Furnish the additional cottages without multiplying the active resident population.
  for(int32 I=RavenPlan::Families;I<UE_ARRAY_COUNT(RavenPlan::Homes);++I)
  {
   const auto& Plot=RavenPlan::Homes[I];
   MedievalMesh(HouseType(Plot.floors),GroundAt(Plot.pos),Plot.yaw);
  }
  for(int32 I=0;I<Doors.Num();++I)
  {
   const auto C=PlotBounds[I].GetCenter();
   if(FMath::Abs(C.X-Pub.X)<5. && FMath::Abs(C.Y-Pub.Y-480.)<5.) continue;
   DressFront(FVector(C.X,C.Y,Ground),Doors[I].Threshold,Doors[I].Outside);
  }
  std::vector<RavenPlan::Plot> DistrictPlots;
  for(const auto& B:PlotBounds) DistrictPlots.push_back({{B.Min.X,B.Min.Y},{B.Max.X,B.Max.Y}});
  DistrictPlots.push_back(TownStables::RavenReservation());
  RavenPlan::Streets Streets(DistrictPlots);
  DistrictPlots.push_back(GuildHall::RavenReservation());
  if(!Streets.Arteries()) UE_LOG(LogTemp,Warning,TEXT("Check Ravenshollow avenue access"));
  int32 Routed=0;
  for(const auto& Door:Doors)
  {
   if(Streets.Link({Door.Threshold.X,Door.Threshold.Y},{Door.Outside.X,Door.Outside.Y})) ++Routed;
   else UE_LOG(LogTemp,Error,TEXT("Ravenshollow unreachable doorway %s"),*Door.Threshold.ToString());
  }
  for(const auto& Lane:Streets.lanes) StoneLane(GroundAt(Lane.a),GroundAt(Lane.b),Lane.width);
  UE_LOG(LogTemp,Display,TEXT("Ravenshollow linked %d/%d building entries"),Routed,Doors.Num());

  // Four stone spans. Keep the deck flush with the avenue and light both landings.
  for(double Y:RavenPlan::Bridges)
  {
   const double X=CryptWorld::RavenCanalX(Y);
   const double Edge=Y==0.?325.:235.;
   Box(Fortification,FVector(X,Y,Ground-24.),FVector(1880,2*Edge+45,74));
   for(double Side:{-1.,1.})
   {
    const FVector Rim(X,Y+Side*Edge,Ground);
    Box(Wall,Rim+FVector(0,0,60),FVector(1800,35,95));
    Box(Sill,Rim+FVector(0,0,111),FVector(1850,49,16));
    for(double D:{-855.,855.})
    {
     Box(Wall,Rim+FVector(D,0,-110),FVector(90,80,498));
     Box(Sill,Rim+FVector(D,0,148),FVector(105,90,20));
     Box(LanternGlass,Rim+FVector(D,0,186),FVector(44,44,58));
     Box(Metal,Rim+FVector(D,0,222),FVector(60,60,16));
    }
    for(int32 J=-5;J<=5;++J)
    {
     const double A=J*.256;
     Box(Sill,Rim+FVector(700.*FMath::Sin(A),0,-267.+248.*FMath::Cos(A)),
      FVector(194,69,103),FRotator(-FMath::RadiansToDegrees(A)*.58,0,0));
    }
   }
  }
  // Harbor docks, timber decking, mooring posts and waterside landing.
  for(float X:{-35900.f,-37200.f,-38500.f})
  {
   Box(Timber,FVector(X,-7850,Ground+8),FVector(380,1700,24));
   for(float Y:{-7300.f,-7850.f,-8400.f})
   for(float Side:{-1.f,1.f}) Box(Timber,FVector(X+Side*165,Y,Ground-100),FVector(38,38,280));
  }
  // The merchant stays moored. Keep its old deck elevation and solid
  // hull for swimmers, without giving it an OceanShip boarding tag.
  const FVector Berth(-37200,-10500,CryptWorld::RavenWaterZ+20.);
  if(auto* Trader=World->SpawnActor<AStaticMeshActor>(Berth,FRotator::ZeroRotator))
  {
   Trader->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
   FleetPlan::Fit(Trader,FleetPlan::Merchant);
   auto* Keel=Batch(Sphere,Oak,true);
   Keel->SetVisibility(false);
   Box(Keel,Berth-FVector(0,0,37),FVector(1720,464,310));
  }
  // The reference map's southeastern countryside windmill and cultivated fields.
  const FVector Mill(RavenPlan::Mill.x,RavenPlan::Mill.y,CryptDungeons::GetGroundHeight(RavenPlan::Mill.x,RavenPlan::Mill.y));
  if(Cylinder)
  {
   auto* MillStone=Batch(Cylinder,Stone,true);
   Box(MillStone,Mill+FVector(0,0,245),FVector(360,360,490));
   if(auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone")))
   {
    auto* MillRoof=Batch(Cone,NativeMaterial(TEXT("Terracotta0"),Oak),true);
    Box(MillRoof,Mill+FVector(0,0,595),FVector(450,450,250));
   }
   for(int32 I=0;I<4;++I)
   {
    const float A=I*90.f+35.f;
    const FVector Dir=FRotator(A,0,0).RotateVector(FVector(1,0,0));
    const FVector Pivot=Mill+FVector(0,-220,425);
    Box(Timber,Pivot+Dir*150,FVector(300,15,24),FRotator(A,0,0));
    for(int32 K=0;K<5;++K)
     Box(Trim,Pivot+Dir*(125+K*40),FVector(35,12,95),FRotator(A,0,0));
   }
   auto* Wheat=Batch(Cube,Color(FLinearColor(.63f,.44f,.12f)),false);
   for(int32 Row=0;Row<12;++Row)
    for(int32 Col=0;Col<18;++Col)
    {
     const float X=-41000+Row*115,Y=3700+Col*82;
     const double Z=CryptDungeons::GetGroundHeight(X,Y);
     Box(Wheat,FVector(X,Y,Z+30),FVector(24,24,60));
    }
  }
  CryptWorld::RavenPlots=PlotBounds;

  // Split cascades feed the rock basin above the north-eastern curtain.
  {
   const FVector Bluff=GroundAt(RavenPlan::Falls);
   auto* Granite=Batch(Sphere,HDStoneMaterial?HDStoneMaterial:Stone,true);
   auto* Tarn=Batch(Cylinder?Cylinder:Cube,Current?Current:Glass,false);
   Box(Tarn,Bluff+FVector(-290,0,5),FVector(1200,1750,22));
   FRandomStream CliffRandom(5941);
   for(int32 I=0;I<26;++I)
   {
    const double A=I*2.*PI/26.;
    const double H=CliffRandom.FRandRange(175,370)+1460.*FMath::Max(.0,FMath::Cos(A));
    Box(Granite,Bluff+FVector(740.*FMath::Cos(A)-180.,950.*FMath::Sin(A),.35*H-65.),
     FVector(CliffRandom.FRandRange(500,770),CliffRandom.FRandRange(405,630),H),FRotator(6,I*37.,4));
   }
   // Arc out from the rock shelf under gravity, open into two folded
   // curtains, then fan over the basin. All animation remains in the shader.
   if(Waterfall)
   {
    auto* Curtains=NewObject<UProceduralMeshComponent>(District);
    District->AddInstanceComponent(Curtains);
    Curtains->SetupAttachment(Root);
    Curtains->SetRelativeLocation(Bluff);
    Curtains->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Curtains->SetCanEverAffectNavigation(false);
    Curtains->SetCastShadow(false);
    Curtains->RegisterComponent();
    TArray<FVector> Vertices,Normals;
    TArray<FVector2D> Flow;
    TArray<int32> Faces;
    constexpr int32 DropSteps=36,Across=22;
    for(double Side:{-1.,1.})
    {
     const double Height=Side<0?1220.:1060.;
     Box(Tarn,Bluff+FVector(244,Side*176.,Height),FVector(560,362,30));
     for(int32 Row=0;Row<=DropSteps;++Row)
      for(int32 Column=0;Column<=Across;++Column)
      {
       const double U=double(Column)/Across,V=double(Row)/DropSteps;
       const double Ripple=std::sin(27.*U+4.*V)+.61*std::sin(59.*U-5.*V+Side);
       const double Impact=FMath::SmoothStep(.81,1.,V);
       const double X=98.-416.*V-132.*Impact+(6.+15.*V)*Ripple;
       const double Y=Side*(176.+42.*V)+(U-.5)*(248.+94.*V+78.*Impact);
       const double Z=Height+13.-Height*V*V+Ripple*(4.+7.*Impact);
       const int32 Index=Vertices.Emplace(X,Y,Z);
       Normals.Add(FVector(-2.*V*Height,12.*Ripple,416.).GetSafeNormal());
       Flow.Emplace(U,V+2.6*V*V);
       if(Row<DropSteps && Column<Across)
       {
        const int32 Next=Index+Across+1;
        Faces.Append({Index,Next,Index+1,Index+1,Next,Next+1});
       }
      }
    }
    Curtains->CreateMeshSection_LinearColor(0,Vertices,Faces,Normals,Flow,{}, {},false);
    Curtains->SetMaterial(0,Waterfall);
   }
  }

  // Only tree trunks block movement, never crowns, reeds or grass.
  CryptWorld::RavenTrees.Reset();
  UInstancedStaticMeshComponent* Canopies[Ford::Trees]{};
  for(int32 Variety=0;Variety<Ford::Trees;++Variety)
   if(auto* Asset=Ford::Canopy(Variety))
   {
    Canopies[Variety]=Batch(Asset,nullptr,false);
    Canopies[Variety]->SetCullDistances(8200,10900);
   }
  UInstancedStaticMeshComponent* ShrubGroups[Ford::Shrubs]{};
  for(int32 Kind=0;Kind<Ford::Shrubs;++Kind)
  {
   if(Kind==Ford::Heath) ShrubGroups[Kind]=BankParts[Ford::Heather];
   else if(auto* Asset=Ford::Bush(Kind)) ShrubGroups[Kind]=Batch(Asset,nullptr,false);
   if(auto* Group=ShrubGroups[Kind])
   {
    Group->SetCullDistances(3000,4500);
    Group->SetCastShadow(false);
   }
  }
  auto* Sedges=BankParts[Ford::Sedge];
  auto* MeadowGrass=BankParts[Ford::Meadow];
  Ford::Banks(DistrictPlots,Streets.lanes,[&](const Ford::Accent& Accent)
  {
   if(auto* Detail=BankParts[Accent.kind]) Ford::Dress(Detail,Accent);
  });
  if(auto* Shelves=BankParts[Ford::Limestone])
  {
   const auto Lip=Ford::SpringLip();
   const auto Shelf=[&](double X,double Y,double Z,double Yaw,double Scale)
   {
    Shelves->AddInstance(FTransform(FRotator(0,Yaw,0),FVector(Lip.x+X,Lip.y+Y,Z),FVector(Scale)));
   };
   for(double Side:{-1.,1.})
   {
    Shelf(-42.,Side*60.,-112.,Side*68.,1.45);
    Shelf(-19.,Side*69.,-77.,Side*23.,1.39);
    Shelf(-6.,Side*72.,-43.,Side*107.,1.31);
    Shelf(5.,Side*68.,-12.,Side*141.,1.10);
    Shelf(16.,Side*70.,16.,Side*34.,.99);
   }
   Shelf(-19.,0.,-93.,61.,1.48);
   Shelf(-3.,0.,-53.,-15.,1.36);
   Shelf(1.,0.,-18.,42.,1.30);
   Shelf(2.,0.,15.,-9.,1.12);
   Shelf(46.,0.,38.,95.,.87);
  }
  RavenPlan::CanalGrass(DistrictPlots,Streets.lanes,[&](RavenPlan::Point Site,bool bSedge,double Size,double Yaw)
  {
   auto* Tufts=bSedge?Sedges:MeadowGrass;
   if(!Tufts) return;
   if(!bSedge)
   {
    const double Side=Site.x>RavenPlan::Canal(Site.y)?1.:-1.;
    const double Path=Ford::TrailX(Site.y,Side);
    if(FMath::Abs(Site.x-Path)<125.)
     Site.x=Path-Side*131.;
   }
   const double Z=CryptDungeons::GetGroundHeight(Site.x,Site.y)-(bSedge?11.:3.)*Size;
   Tufts->AddInstance(FTransform(FRotator(0,Yaw,0),FVector(Site.x,Site.y,Z),FVector(Size)));
  });
  auto* Trunks=Batch(Cylinder?Cylinder:Cube,Oak,true);
  Trunks->SetVisibility(false);
  Trunks->SetCastShadow(false);
  auto* Cuts=Batch(Cylinder?Cylinder:Cube,Color(FLinearColor(.82f,.51f,.24f)),false,true);
  auto* Motes=Batch(Sphere,Color(FLinearColor(.72f,2.8f,2.2f)),false,true);
  GatheringWorld::Begin(World,Cuts,Motes);
  // A low fork over the road outside the Main Gate. The trunk blocks
  // movement like the other oaks. The branch and its leaves are visual only.
  if(auto* PerchOak=Canopies[Ford::Oak])
  {
   const double X=Maggie::Oak.x,Y=Maggie::Oak.y;
   const FVector Tree(X,Y,CryptDungeons::GetGroundHeight(X,Y));
   PerchOak->AddInstance(FTransform(Tree-FVector(0,0,3)));
   CryptWorld::RavenTrees.Add(FVector2D(X,Y));
   Box(Trunks,Tree+FVector(0,0,128),FVector(68,68,260));
   // Harvesting only marks sapwood. The trunk and perch remain standing.
   GatheringWorld::Tree(World,Tree,68.);
   auto* BoughModel=Ford::Model(TEXT("Grove_FordBough"));
   auto* Boughs=BoughModel?Batch(BoughModel,nullptr,false):nullptr;
   const auto Bough=[&](FVector Start,FVector End,double Thickness)
   {
    if(!Boughs) return;
    const FVector Span=End-Start;
    const double Width=Thickness/29.;
    Boughs->AddInstance(FTransform(FRotationMatrix::MakeFromZ(Span).ToQuat(),Start,
                                   FVector(Width,Width,Span.Size()/209.)));
   };
   const FVector Fork=Tree+FVector(0,0,264);
   const FVector Tip=Tree+FVector(0,-196,337);
   const FVector Branch=Tip-Fork;
   Bough(Fork,Tip,29.);
   // The low fork carries two smaller sprays to screen the crouching
   // figure from both approaches. They shake free as she takes off.
   auto* Hazel=ShrubGroups[Ford::Hazel];
   auto* Sprays=Hazel?Batch(Hazel->GetStaticMesh(),nullptr,false,true):nullptr;
   if(Sprays)
   {
    for(double Side:{-1.,1.})
    {
     const FVector Twig=Tree+FVector(60.*Side,-156.,316.);
     const FVector Joint=Fork+Branch*.41;
     Bough(Joint,Twig,9.);
     Sprays->AddInstance(FTransform(FRotator(0,41.*Side,0),Twig,FVector(.72,.75,.90)));
    }
   }
   const FVector Perch=Tree+FVector(Maggie::Perch.x,Maggie::Perch.y,Maggie::PerchHeight);
   if(auto* Red=World->SpawnActor<ARedMaggie>(Perch+FVector(0,0,85),FRotator(0,-90,0)))
   {
    if(!Red->SetPerch(Tree,Sprays))
    {
     UE_LOG(LogTemp,Error,TEXT("Missing Red Maggie ambush assets"));
     Red->Destroy();
    }
   }
  }
  int32 ShrubCount=0;
  const auto Gardens=RavenPlan::Gardens(DistrictPlots,Streets.lanes);
  for(const auto& Sprout:Gardens)
  {
   const auto Specimen=Ford::InGarden(Sprout);
   auto* Foliage=Specimen.tree?Canopies[Specimen.kind]:ShrubGroups[Specimen.kind];
   if(!Foliage) continue;
   const auto P=Sprout.foot;
   const double Z=CryptDungeons::GetGroundHeight(P.x,P.y);
   Foliage->AddInstance(FTransform(FRotator(0,Sprout.yaw,0),FVector(P.x,P.y,Z-3.),FVector(Specimen.size)));
   if(!Specimen.tree) { ++ShrubCount; continue; }
   const int32 K=Sprout.species;
   const double Scale=Sprout.scale;
   CryptWorld::RavenTrees.Add(FVector2D(P.x,P.y));
   const double Diameter=(K==0 || K==4?49.:30.)*Scale;
   GatheringWorld::Tree(World,FVector(P.x,P.y,Z),Diameter);
   Box(Trunks,FVector(P.x,P.y,Z+128.*Scale),FVector(Diameter,Diameter,260.*Scale));
  }
  UE_LOG(LogTemp,Display,TEXT("Ravenshollow gardens: %d trees, %d shrubs"),CryptWorld::RavenTrees.Num(),ShrubCount);

  // Pickable plants share one movable ISM per species. Keep the artist's
  // materials; the bound-based placement also accommodates different GLB units.
  const TCHAR* Herbs[]={TEXT("Lavender"),TEXT("Chamomile"),TEXT("Bloodleaf"),TEXT("Mint"),
   TEXT("Silverleaf"),TEXT("BlueSage"),TEXT("Firebloom"),TEXT("Moonflower"),TEXT("LemonBalm"),
   TEXT("Yarrow"),TEXT("BloodMoss"),TEXT("Garlic"),TEXT("Ginseng"),TEXT("Mandrake"),TEXT("Nightshade")};
  static_assert(UE_ARRAY_COUNT(Herbs)==Spellcraft::Wood);
  UInstancedStaticMeshComponent* Flowers[Spellcraft::Wood]{};
  for(int32 K=0;K<Spellcraft::Wood;++K)
  {
   const FString Id=FString(TEXT("Herb_"))+Herbs[K];
   const FString Path=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/%s/%s.%s"),*Id,*Id,*Id);
   auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
   if(!Mesh) {UE_LOG(LogTemp,Error,TEXT("Gathering mesh missing %s"),*Id);continue;}
   Flowers[K]=Batch(Mesh,nullptr,false,true);
   Flowers[K]->SetCullDistances(2350,3300);
  }
  auto* SnagModel=Ford::Model(TEXT("Grove_FordSnag"));
  auto* Snags=SnagModel?Batch(SnagModel,nullptr,false):nullptr;
  if(Snags) Snags->SetCullDistances(3700,5000);
  const auto Plant=[&](int32 Id,int32 Kind,RavenPlan::Point P)
  {
   if(!GatheringWorld::Plant(World,Id,Kind,P,Flowers[Kind])) return false;
   if(Snags && Kind==Spellcraft::BloodMoss)
   {
    // A broken trunk and fork expose the patch of crimson moss at their base.
    FVector At;
    if(GatheringWorld::Ground(World,{P.x+44.,P.y},At))
    {
     Snags->AddInstance(FTransform(FRotator(0,Id%360,0),At-FVector(0,0,4)));
    }
   }
   return true;
  };
  GatheringSites::Gardens(DistrictPlots,Streets.lanes,Gardens,Plant);
  GatheringSites::Rare(Plant);
  GatheringSites::Meadows(Plant);
  // Instanced rushes follow the same ring in each of the three pools.
  if(auto* Rushes=BankParts[Ford::Rush])
   for(const auto& Pool:GatheringSites::Marsh)
    for(int32 I=0;I<26;++I)
    {
     const double Angle=I*2.399963;
     const auto P=Pool.at(Angle,.78+.035*(I%4));
     if(!GatheringWorld::Clear(World,P,110.)) continue;
     Rushes->AddInstance(FTransform(FRotator(0,I*137.,0),FVector(P.x,P.y,Pool.surface-14.),
                                    FVector(.81+.054*(I%8))));
    }
  // Mixed spruce and maple in Spiritwood, willow stands in the Fens
  // and sparse birches framing the otherwise open Bloody Plains.
  const auto Woodland=[&](RavenPlan::Point Center,int32 Count,double Radius,int32 Region)
  {
   for(int32 I=0;I<Count;++I)
   {
    const double A=I*2.39996323;
    const double R=Radius*FMath::Sqrt((I+.5)/Count);
    const RavenPlan::Point P{Center.x+R*FMath::Cos(A),Center.y+R*FMath::Sin(A)};
    const int32 K=Region==0?(I%3?3:1):Region==1?4:2;
    const int32 SpeciesId=Ford::WoodlandTree(Region,I);
    auto* Stand=Canopies[SpeciesId];
    if(!Stand || RavenPlan::Harbor2(P)<1.38 || !GatheringWorld::Clear(World,P,245.)) continue;
    FVector At;
    if(!GatheringWorld::Ground(World,P,At)) continue;
    const double Scale=.80+.055*(I%9);
    const double Diameter=(K==4?49.:30.)*Scale;
    const double Fit=FMath::Min(1.,RavenPlan::Crown[K]/Ford::Radius[SpeciesId]);
    Stand->AddInstance(FTransform(FRotator(0,I*137,0),At-FVector(0,0,5),FVector(Scale*Fit)));
    Box(Trunks,At+FVector(0,0,128.*Scale),FVector(Diameter,Diameter,260.*Scale));
    GatheringWorld::Tree(World,At,Diameter);
    const auto Companion=Ford::Companion(P,SpeciesId);
    const auto Underfoot=Companion.foot;
    FVector BushBase;
    if(auto* Bush=ShrubGroups[Companion.kind];Bush && RavenPlan::Harbor2(Underfoot)>1.38 &&
       Ford::ClearSite(Underfoot,90.,DistrictPlots,Streets.lanes) &&
       GatheringWorld::Clear(World,Underfoot,142.) && GatheringWorld::Ground(World,Underfoot,BushBase))
     Bush->AddInstance(FTransform(FRotator(0,Companion.yaw,0),BushBase-FVector(0,0,4),FVector(Companion.scale)));
   }
  };
  Woodland(GatheringSites::Spiritwood,76,1950.,0);
  Woodland(GatheringSites::Fens,29,1850.,1);
  Woodland(GatheringSites::Plains,10,1350.,2);
  // Add the outer harbor trees after the existing resource sites so
  // these new sites cannot change the old harvest IDs.
  Ford::HarborTrees(DistrictPlots,Streets.lanes,[&](int32 Kind,RavenPlan::Point P,double Scale,double Yaw)
  {
   auto* TreeGroup=Canopies[Kind];
   if(!TreeGroup || !GatheringWorld::Clear(World,P,275.)) return;
   FVector At;
   if(!GatheringWorld::Ground(World,P,At)) return;
   TreeGroup->AddInstance(FTransform(FRotator(0,Yaw,0),At-FVector(0,0,6),FVector(Scale)));
   const double Diameter=Scale*(Kind==Ford::Oak?72.:48.);
   Box(Trunks,At+FVector(0,0,116.*Scale),FVector(Diameter,Diameter,236.*Scale));
   CryptWorld::RavenTrees.Add(FVector2D(P.x,P.y));
   GatheringWorld::Tree(World,At,Diameter);
  });
  // Double-sided timber waymarks face the approach from the city gate.
  const auto Waymark=[&](RavenPlan::Point Center,double Radius,const TCHAR* Name)
  {
   const FVector ToGate(RavenPlan::Gate.x-Center.x,RavenPlan::Gate.y-Center.y,0.);
   const FVector Direction=ToGate.GetSafeNormal();
   const RavenPlan::Point P{Center.x+Radius*Direction.X,Center.y+Radius*Direction.Y};
   FVector Foot;
   if(!GatheringWorld::Clear(World,P,165.) || !GatheringWorld::Ground(World,P,Foot)) return;
   const FVector Plaque=Foot+FVector(0,0,168);
   const FRotator Facing=Direction.Rotation();
   Box(Trim,Foot+FVector(0,0,74),FVector(15,15,222),Facing);
   Box(PubSignGold,Plaque,FVector(9,239,52),Facing);
   Box(Trim,Plaque,FVector(12,232,45),Facing);
   Box(PubSignGold,Foot+FVector(0,0,202),FVector(22,22,22),Facing);
   for(double Side:{-1.,1.})
   {
    auto* Text=NewObject<UTextRenderComponent>(District);
    District->AddInstanceComponent(Text);
    Text->SetupAttachment(Root);
    Text->SetRelativeLocation(Plaque+Direction*(Side*7.));
    Text->SetRelativeRotation((Direction*Side).Rotation());
    Text->SetHorizontalAlignment(EHTA_Center);
    Text->SetVerticalAlignment(EVRTA_TextCenter);
    Text->SetTextRenderColor(FColor(255,223,158));
    Text->SetWorldSize(22);
    Text->SetText(FText::FromString(Name));
    Text->SetCullDistance(3800.f);
    Text->RegisterComponent();
   }
  };
  Waymark(GatheringSites::Spiritwood,2130.,TEXT("Spiritwood"));
  Waymark(GatheringSites::Fens,2110.,TEXT("Fens of the Dead"));
  Waymark(GatheringSites::Plains,1610.,TEXT("Bloody Plains"));
  // Each numbered rig now owns one route. The former rotating cast and
  // distant static-pose replicas must not appear alongside those characters.
  std::vector<RavenPlan::Point> Entrances;
  for(const auto& Door:Doors) Entrances.push_back({Door.Outside.X,Door.Outside.Y});
  RavenFair::StartWalkers(World,District,std::move(Streets),std::move(Entrances),Ground+18.);

  auto* Pets=Batch(Sphere,Oak,false,true);
  const FTransform Hidden(FRotator::ZeroRotator,FVector::ZeroVector,FVector::ZeroVector);
  for(int32 Piece=0;Piece<7*HousePets.Num();++Piece) Pets->AddInstance(Hidden);
  TBitArray<> WasVisible(false,HousePets.Num());
  auto Update=[World,HousePets=MoveTemp(HousePets),Pets,WasVisible=MoveTemp(WasVisible)]() mutable
  {
   const APawn* Player=World->GetFirstPlayerController()?World->GetFirstPlayerController()->GetPawn():nullptr;
   const FVector Eye=Player?Player->GetActorLocation():FVector::ZeroVector;
   const float Time=World->GetTimeSeconds();
   bool bChanged=false;
   for(int32 Pet=0;Pet<HousePets.Num();++Pet)
   {
    const auto& Resident=HousePets[Pet];
    const auto& Route=Resident.Route;
    const auto Trip=RavenFair::Commute(Time+74.+Resident.Shift,Resident.PathLength,170.);
    const auto Location=[&](double Along)
    {
     double Rest=FMath::Clamp(Along,0.,Resident.PathLength);
     for(int32 K=1;K<Route.Num();++K)
     {
      const FVector Delta=Route[K]-Route[K-1];
      const double Length=Delta.Size();
      if(Rest<=Length && Length>.001) return Route[K-1]+Delta*(Rest/Length);
      Rest-=Length;
     }
     return Route.Last();
    };
    const FVector Position=Location(Trip.distance);
    const bool bVisible=FVector::DistSquared(Eye,Position)<FMath::Square(4900.);
    if(!bVisible && !WasVisible[Pet]) continue;
    WasVisible[Pet]=bVisible;
    bChanged=true;
    const FVector Tangent=Location(Trip.distance+48.)-Location(Trip.distance-48.);
    const FRotator Facing(0,Tangent.Rotation().Yaw+Trip.turn,0);
    const float Swing=Trip.speed>.01?FMath::Sin(Time*10+Resident.Shift)*24:0;
    const auto Pose = [&](int32 Index, FVector Offset, FVector Size, float Pitch = 0)
    {
     Pets->UpdateInstanceTransform(Index,FTransform(FRotator(Pitch,Facing.Yaw,0),
        Position+Facing.RotateVector(Offset),bVisible ? Size/100. : FVector::ZeroVector),false,false,true);
    };
    Pose(Pet*7,FVector(0,0,32),FVector(63,29,27));
    Pose(Pet*7+1,FVector(33,0,42),FVector(25,23,24));
    Pose(Pet*7+2,FVector(-31,0,39),FVector(29,8,8),-25);
    for (int32 I=0;I<4;++I)
     Pose(Pet*7+3+I,FVector(I<2?18:-18,I%2?10:-10,15),FVector(9,9,27),I%2?Swing:-Swing);
   }
   if(bChanged) Pets->MarkRenderStateDirty();
  };
  FTimerHandle Timer;
  World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(District,Update),.08f,true);
  Update();
 }
}
