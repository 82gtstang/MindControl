#pragma once

#include "CryptWorldLayout.h"
#include "CryptHero.h"
#include "CryptDungeons.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sound/SoundBase.h"
#include "Misc/ConfigCacheIni.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace CryptSettlements
{
 // The existing western settlement grid is centered on Y=0.
 inline constexpr float DistrictNorth = 0.f;

 struct FResident
 {
  TArray<FVector> Route;
  float Shift;
  float Height;
  bool bPet;
  int32 Job;
  int32 Appearance;
  int32 MeshSlot = INDEX_NONE;
  int32 SpellSlot = INDEX_NONE;
 };

 inline void SpawnMerchant(UWorld* World,FVector Floor,int32 Id)
 {
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Characters/Town/Townsperson.Townsperson"));
  if(!Mesh) return;
  auto* Merchant=World->SpawnActor<AStaticMeshActor>(Floor,FRotator(0,-90,0));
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
                   UMaterialInterface* Cobble, UMaterialInterface* Dirt, float Ground)
 {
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
  auto* Oak = Color(FLinearColor(.22f,.1f,.043f));
  auto* Cloth = Color(FLinearColor(.32f,.12f,.075f));
  auto* LightningColor = Color(FLinearColor(.30f,.73f,1.f));
  auto* FireColor = Color(FLinearColor(1.f,.23f,.025f));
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
  auto* GroundBatch = Batch(Cube, Grass, true);
  auto* Road = Batch(Cube, Cobble, true);
  auto* Wall = Batch(Cube, Stone, true);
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
  auto* PlanterLeaves = Batch(Sphere, Color(FLinearColor(.17f,.31f,.09f)), false);
  auto* Metal = Batch(Cube, Color(FLinearColor(.10f,.085f,.07f)), false);
  auto* LanternGlass = Batch(Cube, Color(FLinearColor(.95f,.64f,.24f)), false);
  UInstancedStaticMeshComponent* Shutters[] = {
   Batch(Cube, Color(FLinearColor(.21f,.34f,.24f)), false),
   Batch(Cube, Color(FLinearColor(.35f,.14f,.10f)), false),
   Batch(Cube, Color(FLinearColor(.19f,.28f,.40f)), false)
  };
  UInstancedStaticMeshComponent* RoofPanels[] = {
   Batch(Cube, Color(FLinearColor(.30f,.14f,.092f)), true),
   Batch(Cube, Color(FLinearColor(.18f,.22f,.255f)), true),
   Batch(Cube, Color(FLinearColor(.29f,.22f,.15f)), true)
  };
  for (auto* Details : {Trim,Sill,PlanterLeaves,Metal,LanternGlass,Shutters[0],Shutters[1],Shutters[2]})
  {
   Details->SetCullDistances(5000,7200);
   Details->SetCastShadow(false);
  }
  const auto Box = [](UInstancedStaticMeshComponent* Batch, FVector At, FVector Size,
                      FRotator Rotation = FRotator::ZeroRotator)
  {
   Batch->AddInstance(FTransform(Rotation, At, Size / 100.));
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
    MedievalBatches.Add(Key,Component);
   }
   const auto Bounds=Component->GetStaticMesh()->GetBounds();
   const FRotator Rotation(0,Yaw,0);
   Component->AddInstance(FTransform(Rotation,Base-Rotation.RotateVector(FVector(Bounds.Origin.X,Bounds.Origin.Y,Bounds.Origin.Z-Bounds.BoxExtent.Z))));
   return true;
  };
  constexpr float Spacing = 6500;
  constexpr float EntryX = -4500;
  constexpr float StartX = -8850;
  constexpr float MinX = -39000;
  constexpr float HalfY = 9200;
  // Leave the eastern terrain strip and its existing dungeon ramp unobstructed.
  constexpr float PavedEdge=-6600.f;
  Box(GroundBatch, FVector((PavedEdge + MinX) / 2, 0, Ground - 42), FVector(PavedEdge - MinX, HalfY * 2, 84));
  Box(Road, FVector((EntryX + MinX) / 2, 0, Ground + 2), FVector(EntryX - MinX, 600, 12));
  // Ravenshollow: fortified perimeter, open east/west gates and crenellated towers.
  auto* Fortification=Batch(Cube,Stone,true);
  const auto WallRun=[&](FVector A,FVector B)
  {
   const FVector Delta=B-A;
   const float Length=Delta.Size();
   const FRotator Facing=Delta.Rotation();
   Box(Fortification,(A+B)*.5+FVector(0,0,350),FVector(Length,145,700),Facing);
   Box(Sill,(A+B)*.5+FVector(0,0,690),FVector(Length,185,28),Facing);
   for(float D=450;D<Length-200;D+=900)
   {
    const FVector At=A+Delta.GetSafeNormal()*D;
    Box(Fortification,At+FVector(0,0,290),FVector(120,225,580),Facing);
    Box(Sill,At+FVector(0,0,585),FVector(155,255,35),Facing);
   }
   for(float D=120;D<Length-80;D+=240)
    Box(Fortification,A+Delta.GetSafeNormal()*D+FVector(0,0,760),FVector(115,155,120),Facing);
  };
  const auto Tower=[&](float X,float Y)
  {
   Box(Fortification,FVector(X,Y,Ground+490),FVector(520,520,980));
   Box(Fortification,FVector(X,Y,Ground+985),FVector(620,620,90));
   for(float Z:{120.f,470.f,790.f,945.f})
    Box(Sill,FVector(X,Y,Ground+Z),FVector(550,550,22));
   for(float DX:{-1.f,1.f})
    for(float DY:{-1.f,1.f})
     Box(Fortification,FVector(X+DX*245,Y+DY*245,Ground+485),FVector(88,88,970));
   for(float DX:{-250.f,0.f,250.f})
    for(float DY:{-250.f,0.f,250.f})
     if(DX!=0.f || DY!=0.f)
      Box(Fortification,FVector(X+DX,Y+DY,Ground+1090),FVector(115,115,150));
  };
  for(float Y:{-HalfY,HalfY})
  {
   WallRun(FVector(MinX,Y,Ground),FVector(EntryX,Y,Ground));
   for(float X=MinX;X<EntryX;X+=5400) Tower(X,Y);
   Tower(EntryX,Y);
  }
  for(float X:{MinX,EntryX})
  {
   WallRun(FVector(X,-HalfY,Ground),FVector(X,-650,Ground));
   if(X==EntryX)
   {
    // Preserve the old Gravehollow entrance/ramp on the eastern strip.
    WallRun(FVector(X,650,Ground),FVector(X,840,Ground));
    WallRun(FVector(X,1560,Ground),FVector(X,HalfY,Ground));
    Box(Fortification,FVector(X,1200,Ground+780),FVector(300,720,180));
    Tower(X,-850);
   }
   else
   {
    WallRun(FVector(X,650,Ground),FVector(X,HalfY,Ground));
    Tower(X,-850); Tower(X,850);
   }
   Box(Fortification,FVector(X,0,Ground+760),FVector(380,1350,220));
  }
  // Central marketplace, fountain and stalls.
  const float MarketX=-22100.f;
  Box(Road,FVector(MarketX,0,Ground+12),FVector(4000,3200,24));
  auto* FountainWater=Batch(Cube,Color(FLinearColor(.025f,.36f,.48f)),false);
  // Round, tiered stone fountain in the center of the unobstructed plaza.
  auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
  const bool bDetailedFountain=MedievalMesh(TEXT("Market_Fountain"),FVector(MarketX,0,Ground+12));
  if(!bDetailedFountain && Cylinder)
  {
   auto* Basin=Batch(Cylinder,Stone,true);
   auto* Pool=Batch(Cylinder,Color(FLinearColor(.025f,.36f,.48f)),false);
   Box(Basin,FVector(MarketX,0,Ground+18),FVector(720,720,36));
   Box(Pool,FVector(MarketX,0,Ground+39),FVector(630,630,8));
   for(int32 I=0;I<32;++I)
   {
    const float A=I*360.f/32.f;
    const FVector R=FRotator(0,A,0).RotateVector(FVector(340,0,0));
    Box(Wall,FVector(MarketX,0,Ground+62)+R,FVector(44,69,68),FRotator(0,A,0));
   }
   Box(Basin,FVector(MarketX,0,Ground+83),FVector(195,195,88));
   Box(Basin,FVector(MarketX,0,Ground+151),FVector(72,72,125));
   Box(Basin,FVector(MarketX,0,Ground+218),FVector(240,240,25));
   Box(Pool,FVector(MarketX,0,Ground+234),FVector(208,208,8));
   Box(Basin,FVector(MarketX,0,Ground+270),FVector(46,46,90));
  }
  else if(!bDetailedFountain)
  {
   Box(Wall,FVector(MarketX,0,Ground+35),FVector(480,480,70));
   Box(FountainWater,FVector(MarketX,0,Ground+75),FVector(390,390,12));
  }
  if(bDetailedFountain)
  {
   // Independent visible water discs: not dependent on GLB translucency or face winding.
   auto* FlowMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_River.M_River"));
   auto* VisibleWater=Batch(Cylinder?Cylinder:Cube,FlowMaterial?FlowMaterial:Color(FLinearColor(.055f,.43f,.56f)),false);
   Box(VisibleWater,FVector(MarketX,0,Ground+12+57),FVector(625,625,4));
   Box(VisibleWater,FVector(MarketX,0,Ground+12+257),FVector(235,235,4));
   auto* Drops=Batch(Sphere,Color(FLinearColor(.42f,.76f,.84f)),false,true);
   for(int32 I=0;I<48;++I) Drops->AddInstance(FTransform::Identity);
   FTimerHandle FlowTimer;
   World->GetTimerManager().SetTimer(FlowTimer,FTimerDelegate::CreateWeakLambda(District,[World,Drops,MarketX,Ground]()
   {
    const float T=World->GetTimeSeconds();
    for(int32 I=0;I<48;++I)
    {
     const float A=(I%12)*PI/6;
     const float P=FMath::Fmod(T*.85f+(I/12)*.25f,1.f);
     const float R=128+70*P;
     Drops->UpdateInstanceTransform(I,FTransform(FRotator::ZeroRotator,FVector(MarketX+R*FMath::Cos(A),R*FMath::Sin(A),Ground+275-200*P*P),FVector(.045,.045,.12)),false,I==47,true);
    }
   }),.05f,true);
  }
  for(float Side:{-1.f,1.f})
   for(int32 Stall=0;Stall<4;++Stall)
   {
    const float SX=MarketX-1350+Stall*900;
    const float SY=Side*1250;
    if(MedievalMesh(Stall%2?TEXT("Market_Stall_Red"):TEXT("Market_Stall_Green"),FVector(SX,SY,Ground+12),Side>0?0.f:180.f)) continue;
    Box(Timber,FVector(SX,SY,Ground+55),FVector(240,130,110));
    for(float DX:{-105.f,105.f})
     Box(Timber,FVector(SX+DX,SY,Ground+145),FVector(15,15,290));
    for(int32 Stripe=0;Stripe<6;++Stripe)
     Box(Shutters[Stripe%2],FVector(SX-125+Stripe*50,SY,Ground+290),FVector(50,210,15));
   }

  // Buildings face their local street. Door and window bays are actual openings.
  const auto Building = [&](FVector Base, float W, float D, int32 Style, bool bWork, float Yaw = 0.f, bool bSecret = false, bool bDungeon = false)
  {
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
     for(float Offset : {-15.f,0.f,15.f})
      Part(PlanterLeaves,WindowX+Offset,Front-29,105+FMath::Abs(Offset)*.12f,21,20,18);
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
  struct FLandmarkPlot { const TCHAR* Name; float X,Y,W,D; int32 Style; const TCHAR* Asset; };
  const FLandmarkPlot Landmarks[]={
   {TEXT("The Stag Inn"),-18400,2600,1800,1200,2,TEXT("Stag_Inn")},
   {TEXT("General Store"),-24600,-2450,1200,900,0,TEXT("General_Store")},
   {TEXT("Guild Hall"),-13900,1400,1500,1100,1,TEXT("Guild_Hall")}
  };
  for(const auto& L:Landmarks)
  {
   const bool bDetailed=MedievalMesh(L.Asset,FVector(L.X,L.Y,Ground));
   if(!bDetailed) Building(FVector(L.X,L.Y,Ground),L.W,L.D,L.Style,true);
   if(bDetailed && L.Style==2)
   {
    // Warm local interior lighting, limited radius and no dynamic shadows for mobile.
    for(float Z:{240.f,575.f})
     for(float X:{-500.f,0.f,500.f})
     {
      auto* Light=NewObject<UPointLightComponent>(District);
      District->AddInstanceComponent(Light);
      Light->SetupAttachment(Root);
      Light->SetMobility(EComponentMobility::Movable);
      Light->SetRelativeLocation(FVector(L.X+X,L.Y-100,Ground+Z));
      Light->SetLightColor(FLinearColor(1.f,.67f,.37f));
      Light->SetIntensity(1100);
      Light->SetAttenuationRadius(480);
      Light->SetCastShadows(false);
      Light->RegisterComponent();
     }
   }
   LandmarkLabel(L.Name,FVector(L.X,L.Y-L.D/2-45,Ground+275));
   Box(Road,FVector(L.X,L.Y-L.D/2-155,Ground+8),FVector(L.W+180,280,16));
  }
  // Temple on the eastern side: nave, transepts, belfry and pitched spire.
  const FVector Temple(-7900,2300,Ground);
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
  LandmarkLabel(TEXT("Temple"),Temple+FVector(0,-620,340));
  Box(Road,Temple+FVector(0,-800,9),FVector(480,450,18));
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
  // Deterministic mainland herb populations, batched by species for mobile rendering.
  const FLinearColor HerbColors[]={
   {.45f,.15f,.65f},{.85f,.72f,.12f},{.75f,.12f,.16f},{.22f,.55f,.25f},
   {.65f,.72f,.85f},{.28f,.35f,.85f},{.95f,.45f,.12f},{.72f,.28f,.55f},
   {.55f,.72f,.32f},{.85f,.85f,.72f}};
  auto* HerbStem=Batch(Cube,Color(FLinearColor(.16f,.38f,.12f)),false);
  HerbStem->SetCullDistances(4500,6500);
  FRandomStream HerbRandom(72319);
  for(int32 Species=0;Species<10;++Species)
  {
   auto* Blooms=Batch(Sphere,Color(HerbColors[Species]),false);
   Blooms->SetCullDistances(4500,6500);
   int32 Planted=0;
   for(int32 Attempt=0;Attempt<5000 && Planted<600;++Attempt)
   {
    const float X=HerbRandom.FRandRange(-59000,59000),Y=HerbRandom.FRandRange(-53000,53000);
    if(FMath::Abs(Y)<650 || (X>-25000 && X<13500 && FMath::Abs(Y)<6500)) continue;
    const double Z=CryptDungeons::GetGroundHeight(X,Y);
    if(Z<CryptWorld::SeaLevel+100) continue;
    const FVector P(X,Y,Z);
    const float H=HerbRandom.FRandRange(18,35);
    Box(HerbStem,P+FVector(0,0,H*.5f),FVector(2,2,H));
    for(int32 Leaf=0;Leaf<3;++Leaf)
    {
     const float A=Leaf*120.f+Species*19.f;
     Box(HerbStem,P+FVector(0,0,H*.55f),FVector(18,4,3),FRotator(0,A,0));
     Box(Blooms,P+FVector(5*FMath::Cos(FMath::DegreesToRadians(A)),5*FMath::Sin(FMath::DegreesToRadians(A)),H),FVector(9,9,7));
    }
    ++Planted;
   }
  }
  // Curved stone lanes connect the residential clusters to the market.
  const auto StoneLane=[&](FVector A,FVector B,float Width)
  {
   const FVector Delta=B-A;
   Box(Road,(A+B)*.5+FVector(0,0,9),FVector(Delta.Size()+Width*.22f,Width,18),Delta.Rotation());
  };
  const auto LaneCurve=[&](FVector A,FVector B,float Bend,float Width)
  {
   FVector Previous=A;
   for(int32 I=1;I<=12;++I)
   {
    const float T=I/12.f;
    FVector Next=FMath::Lerp(A,B,T);
    Next.X+=Bend*FMath::Sin(PI*T);
    StoneLane(Previous,Next,Width);
    Previous=Next;
   }
  };
  const TCHAR* TownNames[] = {
   TEXT("Alderbrook"), TEXT("Briar Glen"), TEXT("Copper Hollow"), TEXT("Dunmere"),
   TEXT("Elder Ford"), TEXT("Fernwick"), TEXT("Greybank"), TEXT("Hawthorn"),
   TEXT("Ironwood"), TEXT("Juniper Hill"), TEXT("Kestrel Reach"), TEXT("Larkspur"),
   TEXT("Millstone"), TEXT("Northwyck"), TEXT("Oakcross"), TEXT("Pinehaven"),
   TEXT("Quarry End"), TEXT("Redwater"), TEXT("Stonefield"), TEXT("Willowmere")
  };
  TArray<FResident> Residents;
  for (int32 Column = 0; Column < 5; ++Column)
  {
   const float X = StartX - Column * Spacing;
   LaneCurve(FVector(X+1100,-8200,Ground),FVector(X+1100,0,Ground),-420,520);
   LaneCurve(FVector(X+1100,0,Ground),FVector(X+1100,8200,Ground),420,520);
   for (int32 Row = 0; Row < 1; ++Row)
   {
    const int32 Town = Column;
    const float Y = 0.f;
    const float Street = Y - 480;
    SpawnMerchant(World,FVector(X+490,Street+118,Ground+16),Town);
    Box(Timber,FVector(X+870,Street+210,Ground+81),FVector(13,13,162));
    auto* Sign = NewObject<UTextRenderComponent>(District);
    District->AddInstanceComponent(Sign);
    Sign->SetupAttachment(Root);
    Sign->SetRelativeLocation(FVector(X+870,Street+199,Ground+142));
    Sign->SetRelativeRotation(FRotator(0,-90,0));
    Sign->SetHorizontalAlignment(EHTA_Center);
    Sign->SetWorldSize(28);
    Sign->SetText(FText::FromString(TownNames[Town]));
    Sign->RegisterComponent();
    Box(Road, FVector(X, Street, Ground+6), FVector(2560,340,20));
    Box(Road, FVector(X+1100,Y+8,Ground+8), FVector(230,976,24));
    const float WorkDepth = 490 + 35 * (Town % 4);
    for (int32 Shop = 0; Shop < (Town==0 ? 3 : 0); ++Shop)
    {
     const float ShopY = Y - 2400 + Shop * 2400;
     const float ShopX = X+2400;
     const TCHAR* ShopAssets[]={TEXT("A2_Armory"),TEXT("Blacksmith_Shop"),TEXT("Sorcerer_Shop")};
     const bool bDetailedShop=MedievalMesh(ShopAssets[Shop],FVector(ShopX,ShopY,Ground));
     if(!bDetailedShop) Building(FVector(ShopX, ShopY, Ground),440,WorkDepth,Town+Shop,true);
     Box(Road, FVector(X+1750,ShopY-1050,Ground+10),FVector(1300,180,28));
     const TCHAR* ShopNames[]={TEXT("Armory"),TEXT("Blacksmith"),TEXT("Sorcerer")};
     auto* ShopLabel=NewObject<UTextRenderComponent>(District);
     District->AddInstanceComponent(ShopLabel);
     ShopLabel->SetupAttachment(Root);
     ShopLabel->SetRelativeLocation(FVector(ShopX,ShopY-(bDetailedShop?1000.f:WorkDepth/2+24),Ground+245));
     ShopLabel->SetRelativeRotation(FRotator(0,-90,0));
     ShopLabel->SetHorizontalAlignment(EHTA_Center);
     ShopLabel->SetWorldSize(26);
     ShopLabel->SetText(FText::FromString(ShopNames[Shop]));
     ShopLabel->RegisterComponent();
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
     constexpr float HouseWidth=420.f, Depth=420.f, Gap=457.2f;
     // Individually authored residential plots; reserve the central market and its approaches.
     const int32 Plot=Town*5+Home;
     static const FVector2D HousePlots[25]={
      {-10800,6100},{-9000,3900},{-10500,1200},{-9400,-3700},{-11300,-6500},
      {-15500,-7200},{-15700,-4600},{-16600,-2000},{-15100,2800},{-15900,6500},
      {-20500,-6800},{-23200,-7000},{-25300,-4400},{-24700,4200},{-21200,6500},
      {-28000,-6900},{-31000,-6500},{-28900,-3500},{-29200,2900},{-27000,6600},
      {-35000,-6900},{-36100,-3900},{-35100,1000},{-35900,4300},{-32900,6900}
     };
     const float HomeX=HousePlots[Plot].X;
     const float HomeY=HousePlots[Plot].Y;
     const TCHAR* HouseAsset=Plot<8?TEXT("H5_Cottage_OneStory"):Plot<18?TEXT("H5_Cottage_TwoStory"):TEXT("H5_Cottage");
     const bool bDungeonHouse=Plot==0;
     if(bDungeonHouse || !MedievalMesh(HouseAsset,FVector(HomeX,HomeY,Ground)))
      Building(FVector(HomeX, HomeY, Ground),HouseWidth,Depth,Town+Home,false,0.f,false,bDungeonHouse);
     const float PathFront=HomeY-(bDungeonHouse?Depth/2+80:780.f);
     const float LaneX=HomeX+((HomeX<MarketX)?-1050.f:1050.f);
     StoneLane(FVector(HomeX,PathFront,Ground),FVector(LaneX,PathFront,Ground),220);
     LaneCurve(FVector(LaneX,PathFront,Ground),FVector(LaneX,0,Ground),0,260);
     for (int32 Member = 0; Member < 4; ++Member)
     {
      const float JobY = Y-2400+(Member%3)*2400-1050;
      const float FrontOffset=bDungeonHouse?Depth/2:750.f;
      const FVector AtHome(HomeX + (Member-1.5f)*24,HomeY-FrontOffset-45,Ground+10);
      const FVector Door(HomeX, HomeY-FrontOffset-75,Ground);
      const FVector Curb(HomeX,Door.Y-45-34*Member,Ground);
      const FVector Junction(LaneX,Curb.Y,Ground);
      const FVector ShopCorner(StartX+1100,JobY,Ground);
      const FVector ShopDoor(StartX+2400,JobY,Ground);
      const FVector Work(StartX+2400,JobY+350,Ground+10);
      FResident Resident;
      Resident.bPet = Member == 3;
      Resident.Job = (Town+Member)%4;
      const bool bHalflingFamily = Town == 0 && Home == 0;
      const bool bWizard = !bHalflingFamily && Home == 0 && Member == 0 && Town % 2 == 0;
      Resident.Appearance = bHalflingFamily ? 4 : bWizard ? 5 : (Town+Home+Member%2)%4;
      Resident.Height = Member == 2 ? 117.f : 165.f + 7.f * ((Town+Member)%3);
      if (Resident.Appearance == 4) Resident.Height *= .67f;
      if (Resident.Appearance == 3) Resident.Height *= .80f;
      Resident.Shift = 3.f*Home + 2.f*Member + (Town%5);
      Resident.Route = Member < 2
       ? TArray<FVector>{AtHome,Door,Curb,Junction,FVector(LaneX,0,Ground),FVector(StartX+1100,0,Ground),ShopCorner,ShopDoor,Work}
       : TArray<FVector>{AtHome,Door,Curb,Curb+FVector(160,0,0),Door};
      Residents.Add(MoveTemp(Resident));
     }
    }
   }
  }

  const TCHAR* Cast[] = {TEXT("Villager"),TEXT("Artisan"),TEXT("Elf"),TEXT("Dwarf"),TEXT("Halfling"),TEXT("Wizard")};
  constexpr int32 Frames = 5;
  struct FAppearance
  {
   UInstancedStaticMeshComponent* Mesh[Frames]{};
   float Scale[Frames]{};
   float Feet[Frames]{};
  };
  TArray<FAppearance> Appearances;
  auto* Fallback = LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Characters/Town/Townsperson.Townsperson"));
  for (const TCHAR* Name : Cast)
  {
   auto& Appearance = Appearances.AddDefaulted_GetRef();
   for (int32 Frame=0;Frame<Frames;++Frame)
   {
    const FString Asset = FString::Printf(TEXT("%s%d"),Name,Frame);
    const FString Path = FString::Printf(TEXT("/Game/Characters/Town/Settlers/%s.%s"),*Asset,*Asset);
    auto* Mesh = LoadObject<UStaticMesh>(nullptr,*Path);
    if (!Mesh) Mesh = Fallback ? Fallback : Sphere;
    const auto Bounds = Mesh->GetBounds();
    Appearance.Mesh[Frame] = Batch(Mesh,nullptr,false,true);
    Appearance.Scale[Frame] = 1.f/FMath::Max(1.f,float(Bounds.BoxExtent.Z*2));
    Appearance.Feet[Frame] = Bounds.Origin.Z-Bounds.BoxExtent.Z;
   }
  }
  auto* Pets = Batch(Sphere, Oak, false, true);
  auto* Staff = Batch(Cube, Oak, false, true);
  auto* Lightning = Batch(Cube, LightningColor, false, true);
  auto* Flames = Batch(Sphere, FireColor, false, true);
  TArray<int32> LastFrames;
  LastFrames.Init(INDEX_NONE,Residents.Num());
  int32 Wizards = 0;
  const FTransform Hidden(FRotator::ZeroRotator,FVector::ZeroVector,FVector::ZeroVector);
  for (FResident& Resident : Residents)
  {
   if (Resident.bPet)
   {
    for (int32 Piece=0;Piece<7;++Piece) Pets->AddInstance(Hidden);
    continue;
   }
   for (auto* Frame : Appearances[Resident.Appearance].Mesh)
    Resident.MeshSlot = Frame->AddInstance(Hidden);
   if (Resident.Appearance == 5)
   {
    Resident.SpellSlot = Wizards++;
    Staff->AddInstance(Hidden);
    Flames->AddInstance(Hidden);
    for (int32 Piece=0;Piece<5;++Piece) Lightning->AddInstance(Hidden);
   }
  }
  TBitArray<> WasVisible(false, Residents.Num());
  auto Update = [World, Residents = MoveTemp(Residents), Appearances = MoveTemp(Appearances), Pets, Staff, Lightning, Flames,
                       LastFrames = MoveTemp(LastFrames), Hidden, WasVisible = MoveTemp(WasVisible)]() mutable
  {
   const APawn* Player = World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr;
   const FVector Eye = Player ? Player->GetActorLocation() : FVector::ZeroVector;
   const float Time = World->GetTimeSeconds();
   int32 Pet = 0, ResidentIndex = 0;
   bool bChanged = false;
   for (const FResident& Resident : Residents)
   {
    const auto& Route = Resident.Route;
    const float Hour = FMath::Fmod(Time + 74.f + Resident.Shift, 240.f);
    const float RoutePhase = Hour < 60 ? 0.f : Hour < 104 ? (Hour-60)/44 :
                             Hour < 168 ? 1.f : Hour < 211 ? (211-Hour)/43 : 0.f;
    float Distance = 0;
    for (int32 I = 1; I < Route.Num(); ++I) Distance += FVector::Dist(Route[I-1],Route[I]);
    float Remaining = Distance*RoutePhase;
    int32 Segment = 1;
    while (Segment < Route.Num()-1 && Remaining > FVector::Dist(Route[Segment-1],Route[Segment]))
    {
     Remaining -= FVector::Dist(Route[Segment-1],Route[Segment]);
     ++Segment;
    }
    const FVector Delta = Route[Segment]-Route[Segment-1];
    const FVector Position = Route[Segment-1] + Delta.GetClampedToMaxSize(Remaining);
    const bool bMoving = RoutePhase > 0.f && RoutePhase < 1.f;
    const bool bWorking = Route.Num() == 7 && RoutePhase == 1.f;
    const FRotator Facing(0,Delta.Rotation().Yaw+(Hour >=168 && Hour <211 ? 180 : 0),0);
    const bool bVisible = FVector::DistSquared(Eye,Position)<FMath::Square(4900.f);
    const int32 Index = ResidentIndex++;
    if (WasVisible[Index] == bVisible && !bVisible && Time > .2f)
    {
     if (Resident.bPet) ++Pet;
     continue;
    }
    WasVisible[Index] = bVisible;
    bChanged = true;
    const float Swing = bMoving ? FMath::Sin(Time*10 + Resident.Shift) * 24 : 0;
    const auto Pose = [&](auto* Batch, int32 Index, FVector Offset, FVector Size, float Pitch = 0)
    {
     Batch->UpdateInstanceTransform(Index,FTransform(FRotator(Pitch,Facing.Yaw,0),
        Position+Facing.RotateVector(Offset),bVisible ? Size/100. : FVector::ZeroVector),false,false,true);
    };
    if (Resident.bPet)
    {
     Pose(Pets,Pet*7,FVector(0,0,32),FVector(63,29,27));
     Pose(Pets,Pet*7+1,FVector(33,0,42),FVector(25,23,24));
     Pose(Pets,Pet*7+2,FVector(-31,0,39),FVector(29,8,8),-25);
     for (int32 I=0;I<4;++I)
      Pose(Pets,Pet*7+3+I,FVector(I<2?18:-18,I%2?10:-10,15),FVector(9,9,27),I%2?Swing:-Swing);
     ++Pet;
    }
    else
    {
     const auto& Model = Appearances[Resident.Appearance];
     const int32 Frame = bVisible ? (bMoving ? 1+FMath::FloorToInt(Time*6+Resident.Shift)%4 : 0) : INDEX_NONE;
     const int32 Previous = LastFrames[Index];
     if (Previous != INDEX_NONE && Previous != Frame)
      Model.Mesh[Previous]->UpdateInstanceTransform(Resident.MeshSlot,Hidden,false,false,true);
     if (Frame != INDEX_NONE)
     {
      const float Scale = Resident.Height*Model.Scale[Frame];
      const float WorkRock = bWorking ? 4.f*FMath::Sin(Time*4+Resident.Shift) : 0.f;
      const FTransform Transform(FRotator(WorkRock,Facing.Yaw-90,0),
       Position+FVector(0,0,-Model.Feet[Frame]*Scale),FVector(Scale));
      Model.Mesh[Frame]->UpdateInstanceTransform(Resident.MeshSlot,Transform,false,false,true);
     }
     LastFrames[Index] = Frame;
     if (Resident.SpellSlot != INDEX_NONE)
     {
      const int32 Slot = Resident.SpellSlot;
      const float SpellTime = FMath::Fmod(Time+Resident.Shift,8.f);
      const bool bCasting = bVisible && SpellTime < 1.15f;
      const bool bFire = FMath::FloorToInt((Time+Resident.Shift)/8.f)%2 != 0;
      Pose(Staff,Slot,FVector(20,29,70),FVector(6,6,143),bCasting ? 42.f : 10.f);
      const FVector Start = Position+Facing.RotateVector(FVector(65,29,123));
      const FVector Direction = Facing.Vector();
      const FVector Right = Facing.RotateVector(FVector::RightVector);
      FVector From = Start;
      for (int32 Piece=0;Piece<5;++Piece)
      {
       const FVector To = Start+Direction*(48*(Piece+1))+Right*((Piece%2 ? -1 : 1)*22)
        +FVector(0,0,12*(Piece+1));
       const FVector Ray = To-From;
       const FTransform Bolt(Ray.Rotation(),(From+To)*.5,FVector(Ray.Size()/100.,.075,.075));
       Lightning->UpdateInstanceTransform(Slot*5+Piece,bCasting && !bFire && SpellTime < .42f ? Bolt : Hidden,false,false,true);
       From = To;
      }
      const FVector Fireball = Start+Direction*(SpellTime*310)+FVector(0,0,50*FMath::Sin(SpellTime*2.6f));
      Flames->UpdateInstanceTransform(Slot,bCasting && bFire
       ? FTransform(FRotator::ZeroRotator,Fireball,FVector(.54,.39,.42)) : Hidden,false,false,true);
     }
    }
   }
   if (bChanged)
   {
    for (const auto& Appearance : Appearances)
     for (auto* Mesh : Appearance.Mesh) Mesh->MarkRenderStateDirty();
    for (auto* Component : {Pets,Staff,Lightning,Flames}) Component->MarkRenderStateDirty();
   }
  };
  FTimerHandle Timer;
  World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(District, Update),.083f,true);
  Update();
 }
}
