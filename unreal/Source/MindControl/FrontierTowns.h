#pragma once
#include "TownLabels.h"
#include "TownRepairs.h"
#include "CryptSettlements.h"
#include "FrontierTownPlan.h"
#include "TownStables.h"
#include "GuildHall.h"

namespace Frontier::Borough
{
inline FVector Local(Point p,double z=0.) {return FVector(p.x,p.y,z);}

// Reuse the fair's shoppers, guards, vendor animations, stock and herb
// interactions. Only a market within sight has live skeletal actors.
struct FMarket
{
 RavenFair::FPlayer vendors[Sellers],walkers[RavenFair::Pedestrians];
 RavenFair::Passing passing[RavenFair::Pedestrians];

 void Open(UWorld* world,int town)
 {
  static_assert(Frontier::Count==UE_ARRAY_COUNT(TownNames::District));
  static_assert(Sellers+RavenFair::Pedestrians==UE_ARRAY_COUNT(TownNames::District[0]));
  for(int i=0;i<Sellers;++i)
  {
   const int id=Counter(town,i).staff;
   vendors[i].Spawn(world,&CryptSettlements::ServiceMeshOffset,RavenFair::Staff[id],id,true);
   TownLabels::Register(vendors[i].Actor.Get(),TownNames::District[town][i],TEXT("Merchant"));
  }
  for(int i=0;i<RavenFair::Pedestrians;++i)
  {
   walkers[i].Spawn(world,&CryptSettlements::ServiceMeshOffset,RavenFair::Crowd[i],town+i,false);
   TownLabels::Register(walkers[i].Actor.Get(),TownNames::District[town][Sellers+i],
                        RavenFair::OnWatch(RavenFair::Crowd[i].look)?TEXT("Guard"):nullptr);
  }
 }
 void Close()
 {
  for(auto& seller:vendors) if(seller.Actor.IsValid()) seller.Actor->Destroy();
  for(auto& shopper:walkers) if(shopper.Actor.IsValid()) shopper.Actor->Destroy();
 }
 void Perform(int town,FVector plaza,FVector viewer,double time)
 {
  for(int i=0;i<Sellers;++i)
  {
   const auto stall=Counter(town,i);
   const FVector front=Local(stall.front),feet=plaza+Local(stall.at)-front*11.;
   vendors[i].Pose(feet,front.Rotation().Yaw,RavenFair::ActionTime(time,stall.staff),0.,0.,true);
  }
  // Patron and Passing use Ravenshollow coordinates. Translate only at
  // the boundary, keeping the original two pedestrian lanes and avoidance.
  const FVector offset=plaza-FVector(RavenPlan::Market.x,RavenPlan::Market.y,0.);
  for(int i=0;i<RavenFair::Pedestrians;++i)
  {
   auto& actor=walkers[i];
   auto motion=RavenFair::Patron(i,time);
   passing[i].Apply(motion,{viewer.X-offset.X,viewer.Y-offset.Y},time,actor.Height);
   actor.Look=motion.look;
   actor.Pose(offset+FVector(motion.at.x,motion.at.y,0),motion.yaw,
              RavenFair::ActionTime(time,i),motion.phase,RavenFair::WalkBlend(motion.speed,actor.Height),true);
  }
 }
};

inline void WatchSquare(AActor* district,int town,FVector plaza)
{
 UWorld* world=district->GetWorld();
 auto monitor=[world,district,town,plaza,clock=FTimerHandle(),company=TSharedPtr<FMarket>()]() mutable
 {
  const APawn* pawn=UGameplayStatics::GetPlayerPawn(world,0);
  const FVector eye=pawn?pawn->GetActorLocation():FVector::ZeroVector;
  const double distance=FVector::DistSquared2D(eye,plaza);
  if(company)
  {
   if(distance>FMath::Square(8500.))
   {
    world->GetTimerManager().ClearTimer(clock);
    company->Close();
    company.Reset();
   }
   return;
  }
  if(distance>FMath::Square(6800.)) return;
  company=MakeShared<FMarket>();
  company->Open(world,town);
  auto update=[world,town,plaza,company]()
  {
   const APawn* player=UGameplayStatics::GetPlayerPawn(world,0);
   if(player) company->Perform(town,plaza,player->GetActorLocation(),world->GetTimeSeconds()+town*13.);
  };
  update();
  world->GetTimerManager().SetTimer(clock,FTimerDelegate::CreateWeakLambda(district,update),1.f/30.f,true);
 };
 FTimerHandle watch;
 world->GetTimerManager().SetTimer(watch,FTimerDelegate::CreateWeakLambda(district,MoveTemp(monitor)),1.5f,true);
}
}

namespace Frontier
{
inline void SpawnTown(UWorld* World,int32 Index,UMaterialInterface* Stone,UMaterialInterface* Paving,
                      UMaterialInterface* water,UMaterialInterface* flow)
{
 using namespace Borough;
 if(!World || Index<0 || Index>=Count) return;
 auto* district=World->SpawnActor<AActor>();
 if(!district) return;
 const FVector origin=Local(Towns[Index].center,TownZ);
 const auto& layout=Plan(Index);
 auto* root=NewObject<USceneComponent>(district);
 district->AddInstanceComponent(root);
 district->SetRootComponent(root);
 root->SetMobility(EComponentMobility::Static);
 root->SetRelativeLocation(origin);
 root->RegisterComponent();

 // Local instance transforms preserve centimetre precision far from spawn.
 // Register each populated batch once, avoiding a tree rebuild per tile.
 using Group=UHierarchicalInstancedStaticMeshComponent;
 TArray<Group*> groups;
 const auto batch=[&](UStaticMesh* mesh,UMaterialInterface* material,bool solid,int32 range,bool shadow=true)->Group*
 {
  if(!mesh) return nullptr;
  auto* part=NewObject<Group>(district);
  district->AddInstanceComponent(part);
  part->SetupAttachment(root);
  part->SetMobility(EComponentMobility::Static);
  part->SetStaticMesh(mesh);
  if(material) part->SetMaterial(0,material);
  part->SetCollisionProfileName(solid?TEXT("BlockAll"):TEXT("NoCollision"));
  part->SetCanEverAffectNavigation(false);
  part->SetCastShadow(shadow);
  part->SetCullDistances(range*4/5,range);
  part->bAutoRebuildTreeOnInstanceChanges=false;
  groups.Add(part);
  return part;
 };
 const auto box=[](Group* group,FVector at,FVector dimensions,FRotator turn=FRotator::ZeroRotator)
 {
  if(group) group->AddInstance(FTransform(turn,at,dimensions/100.),false);
 };
 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* oak=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
 auto* pavement=batch(cube,Paving,false,16000,false);
 // Tile the path material in metre-scale sections. The underlying flat
 // terrain supplies collision. Separate crossing levels prevent z-fighting.
 for(const auto& lane:layout.roads)
 {
  const int tiles=FMath::CeilToInt(lane.length/lane.width);
  const double step=lane.length/tiles;
  const FRotator heading=Local(lane.axis).Rotation();
  for(int j=0;j<tiles;++j)
   box(pavement,Local(Shift(lane.start,lane.axis,(j+.5)*step),double(lane.kind)-1.),
       FVector(step,lane.width,8.),heading);
 }

 const FVector square(0.,0.,6.);
 auto* cobbles=batch(RavenFair::Prop(TEXT("Cobbles")),nullptr,true,15000,false);
 if(cobbles) cobbles->AddInstance(FTransform(square-FVector(0,0,12)),false);
 // The authored stall's offset rear beam identifies the common glTF
 // forward axis even when Interchange rotates both buildings and props.
 const TCHAR* goods[]={TEXT("Textiles"),TEXT("Produce"),TEXT("Apothecary"),TEXT("Bakery")};
 constexpr int wares[]={0,1,2,3,2,0,1,3};
 double axis=-90.;
 for(int i=0;i<Sellers;++i)
 {
  const auto stall=Counter(Index,i);
  auto* shop=batch(RavenFair::Prop(goods[wares[stall.staff]]),nullptr,true,11500);
  if(!shop) continue;
  const FVector back=shop->GetStaticMesh()->GetBounds().Origin.GetSafeNormal2D();
  if(!back.IsNearlyZero()) axis=(-back).Rotation().Yaw;
  shop->AddInstance(FTransform(FRotator(0,Local(stall.front).Rotation().Yaw-axis,0),square+Local(stall.at)),false);
 }
 Group* buildings[Types]{};
 for(int kind=0;kind<Types;++kind)
  buildings[kind]=batch(Ford::Model(UTF8_TO_TCHAR(Models[kind].mesh)),nullptr,true,34000);
 for(const auto& lot:layout.lots)
 {
  auto* part=buildings[lot.kind];
  if(!part) continue;
  const auto bounds=part->GetStaticMesh()->GetBounds();
  const FRotator turn(0,Local(lot.front).Rotation().Yaw-axis,0);
  const FVector pivot=bounds.Origin-FVector(0,0,bounds.BoxExtent.Z);
  const FTransform pose(turn,Local(lot.base)-turn.RotateVector(pivot));
  // The shared mesh components are not registered yet, so compose with
  // the registered district root to include the frontier world offset.
  if(!TownRepairs::Place(World,UTF8_TO_TCHAR(Models[lot.kind].mesh),part,
                         pose*root->GetComponentTransform(),Local(lot.front),34000.f))
   part->AddInstance(pose,false);
 }

 Group* trees[Ford::Trees]{};
 Group* bushes[Ford::Shrubs]{};
 for(int k=0;k<Ford::Trees;++k) trees[k]=batch(Ford::Canopy(k),nullptr,false,13500);
 for(int k=0;k<Ford::Shrubs;++k) bushes[k]=batch(Ford::Bush(k),nullptr,false,4600,false);
 auto* trunks=batch(drum,nullptr,true,13500,false);
 if(trunks) trunks->SetVisibility(false);
 for(const auto& plant:layout.garden)
 {
  auto* group=plant.tree?trees[plant.kind]:bushes[plant.kind];
  if(!group) continue;
  group->AddInstance(FTransform(FRotator(0,plant.yaw,0),Local(plant.at,-3.),FVector(plant.scale)),false);
  if(!plant.tree) continue;
  // The legacy harvest key only has 15 bits per axis. Keep these trees
  // out of that save table, and block at the trunk rather than the leaves.
  const double diameter=plant.kind==Ford::Oak || plant.kind==Ford::Willow?54.:34.;
  box(trunks,Local(plant.at,128.*plant.scale),FVector(diameter,diameter,260.)*plant.scale);
 }

 // Regional landmarks occupy only the inner inlay, clear of both
 // walking lanes. Two different wells, an anvil monument in Oakridge,
 // and raised gardens planted with each remaining town's signature tree.
 if(Index==0)
 {
  auto* fountain=batch(RavenFair::Prop(TEXT("RoyalFountain")),nullptr,true,17000);
  if(fountain) fountain->AddInstance(FTransform(square),false);
  if(auto* falls=batch(RavenFair::Prop(TEXT("Cascade")),flow,false,7600,false))
   falls->AddInstance(FTransform(square),false);
  auto* pools=batch(drum,water,false,7600,false);
  for(auto disc:{FVector(462,462,89),FVector(248,248,247),FVector(124,124,358)})
   box(pools,square+FVector(0,0,disc.Z-2.),FVector(disc.X,disc.Y,4));
 }
 else if(Index==2)
 {
  if(auto* well=batch(RavenFair::Prop(TEXT("Fountain")),nullptr,true,15000))
   well->AddInstance(FTransform(square),false);
 }
 else
 {
  auto* pedestal=batch(drum,Stone,true,12000);
  box(pedestal,square+FVector(0,0,22),FVector(848,848,44));
  box(pedestal,square+FVector(0,0,48),FVector(864,864,10));
  if(Index==3)
  {
   box(pedestal,square+FVector(0,0,110),FVector(412,412,114));
   box(pedestal,square+FVector(0,0,174),FVector(456,456,14));
   if(auto* anvil=batch(Ford::Model(TEXT("Blacksmith_Anvil")),nullptr,true,12000))
    anvil->AddInstance(FTransform(FRotator(0,45.,0),square+FVector(0,0,181),FVector(4.)),false);
  }
  else if(auto* tree=trees[Signature[Index]])
  {
   const double size=FMath::Min(1.12,568./Ford::Radius[Signature[Index]]);
   tree->AddInstance(FTransform(FRotator(0,Index*37.,0),square+FVector(0,0,49),FVector(size)),false);
   box(trunks,square+FVector(0,0,205),FVector(54,54,310));
  }
  for(int k=0;k<16;++k)
  {
   const int kind=k%2?Ford::Heath:Index==4?Ford::Rose:Ford::Juniper;
   if(auto* plant=bushes[kind])
    plant->AddInstance(FTransform(FRotator(0,k*73.,0),square+Local(Shift({},Bearing(k*.5),320.),51.),FVector(.70)),false);
  }
 }

 auto* wood=batch(cube,oak,true,8500);
 auto* plinth=batch(cube,Stone,true,8500);
 auto* lamps=batch(LoadObject<UStaticMesh>(nullptr,
     TEXT("/Game/Environment/GildedCrown/Runtime/Lantern/Lantern.Lantern")),nullptr,false,7500);
 const auto post=[&](FVector base,FRotator turn,double height,bool lantern)
 {
  box(plinth,base+FVector(0,0,28),FVector(42,42,56),turn);
  box(wood,base+FVector(0,0,height*.5),FVector(23,23,height),turn);
  box(wood,base+FVector(0,0,height-5),FVector(35,35,10),turn);
  if(lantern && lamps)
  {
   const auto bounds=lamps->GetStaticMesh()->GetBounds();
   const double scale=42./FMath::Max(1.,bounds.BoxExtent.Z);
   const FVector center=base+FVector(0,0,height+42.);
   lamps->AddInstance(FTransform(turn,center-turn.RotateVector(bounds.Origin*scale),FVector(scale)),false);
  }
 };
 // Put signs on their own posts. No traces through unregistered components
 // and no story actors or quest triggers duplicated from the original town.
 const TCHAR* trade[]={TEXT("Sign_Guild"),TEXT("Sign_GeneralStore"),TEXT("Sign_Blacksmith"),
                       TEXT("Sign_Armory"),TEXT("Sign_Sorcerer"),TEXT("Sign_Inn")};
 static_assert(UE_ARRAY_COUNT(trade)==Types-Guild);
 for(const auto& lot:layout.lots)
 {
  if(lot.kind<Guild) continue;
  const TCHAR* name=trade[lot.kind-Guild];
  const FString path=FString::Printf(TEXT("/Game/Environment/MindControl/ShopSigns/%s/%s.%s"),name,name,name);
  auto* board=batch(LoadObject<UStaticMesh>(nullptr,*path),nullptr,false,6600);
  if(!board) continue;
  const auto bounds=board->GetStaticMesh()->GetBounds();
  const bool longX=bounds.BoxExtent.X>bounds.BoxExtent.Y;
  const FVector out=longX?FVector(FMath::Sign(bounds.Origin.X),0,0):FVector(0,FMath::Sign(bounds.Origin.Y),0);
  const double size=84./FMath::Max(1.,longX?bounds.BoxExtent.X:bounds.BoxExtent.Y);
  const FVector front=Local(lot.front);
  const FVector base=Local(ShopSign(lot));
  post(base,front.Rotation(),385.,true);
  const FRotator turn(0,front.Rotation().Yaw-out.Rotation().Yaw,0);
  board->AddInstance(FTransform(turn,base+front*11.+FVector(0,0,280.-size*bounds.Origin.Z),FVector(size)),false);
 }
 auto* pennants=batch(RavenFair::Prop(TEXT("Pennant")),nullptr,false,9400);
 for(const auto& sign:layout.signs)
 {
  const FVector base=Local(sign.foot),front=Local(sign.front),side=Local(Right(sign.front));
  const FRotator turn=front.Rotation();
  post(base-side*165.,turn,246.,true);
  post(base+side*165.,turn,367.,false);
  box(wood,base+FVector(0,0,172),FVector(16,322,95),turn);
  box(wood,base+FVector(0,0,221),FVector(24,350,11),turn);
  auto* label=NewObject<UTextRenderComponent>(district);
  district->AddInstanceComponent(label);
  label->SetupAttachment(root);
  label->SetMobility(EComponentMobility::Static);
  label->SetRelativeLocation(base+front*10.+FVector(0,0,172));
  label->SetRelativeRotation(turn);
  label->SetText(FText::FromString(UTF8_TO_TCHAR(Towns[Index].name)));
  label->SetTextRenderColor(FColor(255,218,145));
  label->SetHorizontalAlignment(EHTA_Center);
  label->SetVerticalAlignment(EVRTA_TextCenter);
  label->SetWorldSize(40.f);
  label->SetCullDistance(5400.f);
  label->RegisterComponent();
  if(pennants) pennants->AddInstance(FTransform(FRotator(0,turn.Yaw-axis,0),
      base+side*165.+FVector(0,0,170.),FVector(.72)),false);
  post(Local(SquareLamp(sign.front)),turn,262.,true);
  post(Local(OuterLamp(sign.front)),turn,262.,true);
 }
 for(auto* group:groups)
 {
  group->bAutoRebuildTreeOnInstanceChanges=true;
  group->RegisterComponent();
  group->BuildTreeIfOutdated(true,true);
 }
 TownStables::Spawn(World,Index);
 GuildHall::Spawn(World,Index);
 WatchSquare(district,Index,origin+square);
 UE_LOG(LogTemp,Display,TEXT("Frontier %s built with %d homes, one inn, six landmarks and four market stalls"),
        UTF8_TO_TCHAR(Towns[Index].name),int32(layout.lots.size())-7);
}
}
