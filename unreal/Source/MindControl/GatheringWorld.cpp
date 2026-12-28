#include "GatheringWorld.h"

#include "CryptDungeons.h"
#include "CryptWorldLayout.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace GatheringWorld
{
 namespace
 {
  struct FSite
  {
   Node Target;
   int32 Index=INDEX_NONE;
   int32 Spark=INDEX_NONE;
   FTransform Pose;
   bool bSpent=false;
  };

  // The Android game has one active settlement. Keep only weak references
  // to its owner-managed components so unloading the map cannot pin the world.
  struct FGatheringField
  {
   TWeakObjectPtr<UWorld> Owner;
   TWeakObjectPtr<UInstancedStaticMeshComponent> Groups[Spellcraft::PlantCount];
   TWeakObjectPtr<UInstancedStaticMeshComponent> Motes;
   TMap<int32,FSite> Sites;
   TMap<FIntPoint,TArray<int32>> Cells;
   TArray<int32> ByKind[Spellcraft::PlantCount];
   bool Is(UWorld* World) const {return World && Owner.Get()==World;}
   FSite& Add(Node Target)
   {
    ByKind[Target.Kind].Add(Target.Id);
    Cells.FindOrAdd(Cell(Target.Position.X,Target.Position.Y)).Add(Target.Id);
    FSite& Site=Sites.Add(Target.Id);
    Site.Target=Target;
    return Site;
   }
   static FIntPoint Cell(double X,double Y) {return {int32(FMath::FloorToInt(X/320.)),int32(FMath::FloorToInt(Y/320.))};}
  };
  FGatheringField Field;

  template<class Visit>
  bool Nearby(double X,double Y,Visit Check)
  {
   const FIntPoint Center=FGatheringField::Cell(X,Y);
   for(int32 I=-1;I<=1;++I)
    for(int32 J=-1;J<=1;++J)
     if(const auto* Cell=Field.Cells.Find(Center+FIntPoint(I,J)))
      for(int32 Id:*Cell)
       if(Check(Field.Sites.FindChecked(Id))) return true;
   return false;
  }

  void SetSpent(FSite& Site,bool bSpent)
  {
   if(Site.bSpent==bSpent) return;
   const bool bTimber=Site.Target.Kind==Spellcraft::Wood;
   if(auto* Group=Field.Groups[Site.Target.Kind].Get())
   {
    // Coppicing leaves the trunk and its pathfinding collider in place.
    // A fresh band of exposed sapwood marks a spent tree until regrowth.
    const FTransform Hidden(FQuat::Identity,Site.Pose.GetLocation(),FVector::ZeroVector);
    const bool bVisible=bTimber?bSpent:!bSpent;
    const auto& Pose=bVisible?Site.Pose:Hidden;
    if(Site.Index==INDEX_NONE) Site.Index=Group->AddInstance(Pose);
    else Group->UpdateInstanceTransform(Site.Index,Pose,false,true,true);
   }
   if(Site.Spark!=INDEX_NONE)
    if(auto* Motes=Field.Motes.Get())
    {
     const FTransform Marker(FQuat::Identity,Site.Target.Position+FVector(0,0,77),
      bSpent?FVector::ZeroVector:FVector(.075,.075,.16));
     Motes->UpdateInstanceTransform(Site.Spark,Marker,false,true,true);
    }
   Site.bSpent=bSpent;
  }
 }

 void Begin(UWorld* World,UInstancedStaticMeshComponent* Cuts,UInstancedStaticMeshComponent* Motes)
 {
  Field=FGatheringField{};
  Field.Owner=World;
  Field.Sites.Reserve(8400);
  Field.Groups[Spellcraft::Wood]=Cuts;
  Field.Motes=Motes;
  Motes->SetVisibility(false);
 }

 bool Ground(UWorld* World,RavenPlan::Point Point,FVector& Out)
 {
  if(!Field.Is(World) || CryptWorld::RavenWater(Point.x,Point.y) || GatheringSites::Wet(Point)) return false;
  FHitResult Hit;
  static const FName Surface(TEXT("GroundSurface"));
  // Dynamic characters can start on top of a patch when loading a save.
  // Their positions must never change this patch's ID or presence.
  const FCollisionObjectQueryParams StaticGeometry(ECC_WorldStatic);
  if(!World->LineTraceSingleByObjectType(Hit,{Point.x,Point.y,3500.},{Point.x,Point.y,-1200.},StaticGeometry) ||
     !Hit.GetComponent() || Hit.GetComponent()->GetFName()!=Surface || Hit.ImpactNormal.Z<.80 ||
     Hit.ImpactPoint.Z<CryptWorld::SeaLevel+100.) return false;
  Out=Hit.ImpactPoint;
  return true;
 }

 bool Clear(UWorld* World,RavenPlan::Point Point,double Radius)
 {
  // The nine-cell query covers radii up to one cell.
  check(Radius<=320.);
  return Field.Is(World) && !Nearby(Point.x,Point.y,[&](const FSite& Site)
  {
   const auto& Pos=Site.Target.Position;
   return FMath::Square(Point.x-Pos.X)+FMath::Square(Point.y-Pos.Y)<FMath::Square(Radius);
  });
 }

 void Tree(UWorld* World,const FVector& Foot,double Diameter)
 {
  if(!Field.Is(World) || Foot.Z<CryptWorld::SeaLevel+100.) return;
  const int32 Id=GatheringSites::TreeId({Foot.X,Foot.Y});
  if(Field.Sites.Contains(Id)) return;
  auto& Site=Field.Add({Id,Spellcraft::Wood,Foot});
  const double Width=(Diameter+4.)*.01;
  Site.Pose=FTransform(FRotator(5,Id%360,0),Foot+FVector(0,0,84.),FVector(Width,Width,.089));
 }

 bool Plant(UWorld* World,int32 Id,int32 Kind,RavenPlan::Point Point,UInstancedStaticMeshComponent* Mesh)
 {
  if(!Mesh || !Spellcraft::valid(Kind) || Kind==Spellcraft::Wood || !Clear(World,Point,164.)) return false;
  for(const auto& Mouth:CryptDungeons::EntrancePoints)
  {
   const double X=Point.x-Mouth.X,Y=Point.y-Mouth.Y;
   if(X*X+Y*Y<FMath::Square(1700.) ||
      (X>0 && X<CryptDungeons::RampLength+150. && FMath::Abs(Y)<CryptDungeons::RampHalfWidth+155.)) return false;
  }
  FVector Foot;
  if(!Ground(World,Point,Foot)) return false;
  const auto Bounds=Mesh->GetStaticMesh()->GetBounds();
  const double Height=(Kind==Spellcraft::BloodMoss?32.:Kind>=Spellcraft::Garlic?54.:43.)+(Id%7);
  const double Scale=Height/FMath::Max(1.,2.*Bounds.BoxExtent.Z);
  const FVector Origin=Foot+FVector(0,0,Scale*(Bounds.BoxExtent.Z-Bounds.Origin.Z)-1.);
  Field.Groups[Kind]=Mesh;
  auto& Site=Field.Add({Id,Kind,Foot});
  Site.Pose=FTransform(FRotator(0,Id*137%360,0),Origin,FVector(Scale));
  Site.Index=Mesh->AddInstance(Site.Pose);
  if(Spellcraft::nocturnal(Kind))
   if(auto* Motes=Field.Motes.Get())
    Site.Spark=Motes->AddInstance(FTransform(FQuat::Identity,Foot+FVector(0,0,77),FVector(.075,.075,.16)));
  return true;
 }

 Node Find(UWorld* World,const FVector& ActorLocation)
 {
  Node Best;
  if(!Field.Is(World)) return Best;
  double Score=TNumericLimits<double>::Max();
  Nearby(ActorLocation.X,ActorLocation.Y,[&](const FSite& Site)
  {
   const Node& N=Site.Target;
   const double Above=ActorLocation.Z-N.Position.Z;
   if(Site.bSpent || Above<-20. || Above>216.) return false;
   const bool bTree=N.Kind==Spellcraft::Wood;
   const double D=FVector::DistSquared2D(ActorLocation,N.Position);
   // Prefer a small plant under the canopy while both are in reach.
   const double Priority=D+(bTree?40000.:0.);
   if(D>FMath::Square(185.) || Priority>=Score) return false;
   FCollisionQueryParams Query(SCENE_QUERY_STAT(HarvestReach),false);
   if(auto* PC=World->GetFirstPlayerController()) if(const APawn* Pawn=PC->GetPawn()) Query.AddIgnoredActor(Pawn);
   FVector End=N.Position+FVector(0,0,bTree?96.:30.);
   if(bTree) End+=(ActorLocation-End).GetSafeNormal2D()*47.;
   if(World->LineTraceTestByChannel(ActorLocation,End,ECC_Visibility,Query)) return false;
   Best=N;
   Score=Priority;
   return false;
  });
  return Best;
 }

 Node Nearest(UWorld* World,const FVector& ActorLocation,int32 Kind)
 {
  Node Best;
  if(!Field.Is(World) || !Spellcraft::valid(Kind)) return Best;
  double Distance=TNumericLimits<double>::Max();
  for(int32 Id:Field.ByKind[Kind])
  {
   const FSite& Site=Field.Sites.FindChecked(Id);
   if(Site.bSpent) continue;
   const double D=FVector::DistSquared(ActorLocation,Site.Target.Position);
   if(D<Distance) {Distance=D;Best=Site.Target;}
  }
  return Best;
 }

 bool Valid(UWorld* World,int32 Id) {return Field.Is(World) && Field.Sites.Contains(Id);}
 bool Harvest(UWorld* World,int32 Id)
 {
  if(!Valid(World,Id)) return false;
  FSite& Site=Field.Sites.FindChecked(Id);
  if(Site.bSpent) return false;
  SetSpent(Site,true);
  return true;
 }
 void Restore(UWorld* World,int32 Id)
 {
  if(Valid(World,Id)) SetSpent(Field.Sites.FindChecked(Id),false);
 }
 void Reset(UWorld* World)
 {
  if(Field.Is(World)) for(auto& Pair:Field.Sites) SetSpent(Pair.Value,false);
 }
 void SetMidnight(UWorld* World,bool bMidnight)
 {
  if(Field.Is(World))
   if(auto* Motes=Field.Motes.Get();Motes && Motes->IsVisible()!=bMidnight) Motes->SetVisibility(bMidnight);
 }
}
