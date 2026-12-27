#pragma once
#include "CoreMinimal.h"
#include "MarketLife.h"
#include "GildedCrownAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/SkeletalMeshActor.h"
#include "Animation/AnimSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace RavenFair
{
inline UStaticMesh* Prop(const TCHAR* Id)
{
 const FString Path=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/Market_%s/Market_%s.Market_%s"),Id,Id,Id);
 return LoadObject<UStaticMesh>(nullptr,*Path);
}
using FacingFn=double (*)(const USkeletalMesh*);
struct FPlayer
{
 TWeakObjectPtr<ASkeletalMeshActor> Actor;
 TWeakObjectPtr<UStaticMeshComponent> Item;
 TWeakObjectPtr<UMaterialInstanceDynamic> Skin;
 float Aperture=0.f;
 FName Left,Right;
 double Offset=0.,Lift=0.,Look=0.,LastLook=0.;
 bool Active=false,Placed=false;
 double Height=170.;
 int32 Role=0;
 void SetActive(bool bOn)
 {
  if(Active==bOn || !Actor.IsValid()) return;
  Active=bOn;
  Actor->SetActorHiddenInGame(!bOn);
  Actor->GetSkeletalMeshComponent()->SetComponentTickEnabled(bOn);
 }
 void Spawn(UWorld* World,FacingFn FindFacing,Performer Style,int32 Index,bool bVendor)
 {
  const TCHAR* Files[]={TEXT("Apothecary"),TEXT("Weaver"),TEXT("Guard"),TEXT("Wayfarer"),TEXT("Magus"),TEXT("Ranger")};
  const TCHAR* File=Files[static_cast<int>(Style.look)];
  const FString Folder=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/Fair_%s/"),File);
  auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*(Folder+FString::Printf(TEXT("Fair_%s.Fair_%s"),File,File)));
  auto* Walk=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Walk_Fast_Loop.Walk_Fast_Loop")));
  auto* Serve=LoadObject<UAnimSequence>(nullptr,*(Folder+TEXT("Serve_Drinks.Serve_Drinks")));
  if(!Mesh || !Walk || !Serve)
  {
   UE_LOG(LogTemp,Error,TEXT("Missing market rig or motion %s"),File);return;
  }
  auto* Person=World->SpawnActor<ASkeletalMeshActor>(FVector(RavenPlan::Market.x,0,0),FRotator::ZeroRotator);
  if(!Person) return;
  auto* Body=Person->GetSkeletalMeshComponent();
  Body->SetMobility(EComponentMobility::Movable);
  Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Body->SetCanEverAffectNavigation(false);
  Body->SetSkeletalMesh(Mesh);
  Body->SetCastShadow(bVendor || OnWatch(Style.look));
  Body->SetAnimInstanceClass(UGildedCrownAnimInstance::StaticClass());
  auto* Anim=Cast<UGildedCrownAnimInstance>(Body->GetAnimInstance());
  if(!Anim){Person->Destroy();return;}
  Anim->InitializeService(Walk,Serve,TArray<int32>{});
  const auto B=Mesh->GetBounds();
  Role=Style.role; Height=Style.height;
  const double Scale=Height/FMath::Max(1.,B.BoxExtent.Z*2.);
  Offset=FindFacing(Mesh);
  Lift=(B.BoxExtent.Z-B.Origin.Z)*Scale;
  Person->SetActorScale3D(FVector(Style.width*Scale,Style.width*Scale,Scale));
  if(bVendor)
  {
   // The same five stock IDs continue to own their inventories.
   constexpr int32 Stock[]={0,1,2,3,0,1,4,2};
   Person->Tags.Add(TEXT("TownMerchant"));
   Person->Tags.Add(FName(*FString::FromInt(Stock[Index])));
  }
  // Interchange may reorder material slots when rebuilding the skeletal mesh.
  for(int32 Slot=0;Slot<Body->GetNumMaterials();++Slot)
  {
   auto* Material=Body->GetMaterial(Slot);
   if(!Material) continue;
   if(Material->GetName().StartsWith(TEXT("M_Raven_Visage_")))
   {
    Skin=Body->CreateDynamicMaterialInstance(Slot);
    continue;
   }
   auto* Dye=Body->CreateDynamicMaterialInstance(Slot);
   if(!Dye) continue;
   const FLinearColor Palette[]={{1.f,1.f,1.f},{2.0f,.68f,.48f},{.47f,1.88f,1.22f},
     {1.47f,.77f,1.29f},{1.70f,1.2f,.53f},{.56f,1.13f,1.97f}};
   const FLinearColor Hair[]={{.52f,.32f,.16f},{1.f,.87f,.76f},{1.29f,.55f,.32f},{.38f,.31f,.28f}};
   Dye->SetVectorParameterValue(TEXT("ClothDye"),Role==1?FLinearColor(.42f,1.85f,.93f):
       OnWatch(Style.look)?Palette[0]:Palette[Index%6]);
   Dye->SetVectorParameterValue(TEXT("HairDye"),Role==1?FLinearColor(1.24f,.38f,.19f):Hair[Index%4]);
  }
  if(Role==1 || Role==5)
  {
   for(int32 J=0;J<Body->GetNumBones();++J)
   {
    const FName Bone=Body->GetBoneName(J);
    const FString Key=Bone.ToString().ToLower().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT(""));
    if(Key.EndsWith(TEXT("handr"))) Right=Bone;
    if(Key.EndsWith(TEXT("handl"))) Left=Bone;
   }
   if(auto* Product=Prop(Role==1?TEXT("Sapphire"):TEXT("Loaf")))
   {
    auto* Carry=NewObject<UStaticMeshComponent>(Person);
    Person->AddInstanceComponent(Carry);
    Carry->SetupAttachment(Body,Right);
    Carry->SetMobility(EComponentMobility::Movable);
    Carry->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Carry->SetCastShadow(false);Carry->SetStaticMesh(Product);
    Carry->SetAbsolute(false,true,true);
    Carry->RegisterComponent();
    Item=Carry;
   }
  }
  Actor=Person;Active=true;SetActive(false);
 }
 void Pose(FVector Feet,double Heading,double Seconds,double Phase,double Weight,bool bVisible)
 {
  if(!Actor.IsValid()) return;
  // Hidden vendors still have a valid world position for interaction queries.
  if(bVisible || !Placed)
  {
   Actor->SetActorLocationAndRotation(Feet+FVector(0,0,Lift),FRotator(0,Heading+Offset,0));
   Placed=true;
  }
  SetActive(bVisible);
  if(!Active) return;
  if(Skin.IsValid())
  {
   const float Blink=float(MarketGestures::blink(Seconds));
   if(Blink!=Aperture) { Skin->SetScalarParameterValue(TEXT("Blink"),Blink); Aperture=Blink; }
  }
  auto* Body=Actor->GetSkeletalMeshComponent();
  if(auto* Anim=Cast<UGildedCrownAnimInstance>(Body->GetAnimInstance()))
   Anim->SetMarketPose(Seconds,Role,Phase,Weight,Look);
  if(Item.IsValid() && Right!=NAME_None)
  {
   FVector Hold=Body->GetSocketLocation(Right);
   if(Role==5 && Left!=NAME_None) Hold=(Hold+Body->GetSocketLocation(Left))*.5;
   const FRotator Facing(0,Heading,0);
   const FVector Grip=Role==1?FVector(8,-1.8,3.2):FVector(7,0,3.5);
   // Keep the glass upright while the hand translates.
   Item->SetWorldLocationAndRotation(Hold+Facing.RotateVector(Grip),FRotator(0,Heading+90.,0));
  }
 }
};
// Only nearby commuters need individual skeletons. Keep a stable assignment until
// they leave the viewing radius, then reuse the hidden body for the next arrival.
struct FStreetCast
{
 struct FSlot
 {
  FPlayer Model;
  int32 Owner=INDEX_NONE;
  bool Used=false;
  Costume Look=Costume::Trader;
 };
 FSlot Pool[12];
 void Init(UWorld* World,FacingFn Offset)
 {
  constexpr Costume Looks[]={Costume::Trader,Costume::Weaver,Costume::Herbalist,Costume::Magus,
                            Costume::Trader,Costume::Weaver,Costume::Herbalist,Costume::Trader,
                            Costume::Trader,Costume::Weaver,Costume::Herbalist,Costume::Trader};
  int32 Serial=0;
  for(auto& Slot:Pool)
  {
   Slot.Look=Looks[Serial];
   const int32 Part=Slot.Look==Costume::Trader?MarketGestures::Porter:Serial%3==0?2:Serial%3==1?0:3;
   Slot.Model.Spawn(World,Offset,{Slot.Look,Part,170.,1.},Serial+31,false);
   ++Serial;
  }
 }
 bool Show(int32 Id,int32 Kind,double Height,FVector At,double Yaw,double Seconds,const Journey& J,double Range)
 {
  if(Range>2600.*2600.) return false;
  const Costume Type=Kind==5?Costume::Magus:Kind==1?Costume::Weaver:Kind==2?Costume::Herbalist:Costume::Trader;
  FSlot* Pick=nullptr;
  for(auto& Slot:Pool)
  {
   if(!Slot.Model.Actor.IsValid()) continue;
   if(Slot.Owner==Id) {Pick=&Slot;break;}
   if(Slot.Owner==INDEX_NONE && Slot.Look==Type && Range<2300.*2300.) Pick=&Slot;
  }
  if(!Pick) return false;
  Pick->Owner=Id;
  Pick->Used=true;
  auto& PerformerBody=Pick->Model;
  if(PerformerBody.Height!=Height)
  {
   const double Change=Height/PerformerBody.Height;
   PerformerBody.Actor->SetActorScale3D(PerformerBody.Actor->GetActorScale3D()*Change);
   PerformerBody.Lift*=Change;
   PerformerBody.Height=Height;
  }
  PerformerBody.Pose(At,Yaw,ActionTime(Seconds,Id+39),StepPhase(J.walked,Height),WalkBlend(J.speed,Height),true);
  return true;
 }
 void ReleaseAbsent()
 {
  for(auto& Slot:Pool)
  {
   if(!Slot.Used && Slot.Owner!=INDEX_NONE) {Slot.Model.SetActive(false);Slot.Owner=INDEX_NONE;}
   Slot.Used=false;
  }
 }
};
struct FCompany
{
 FPlayer People[Stalls+Pedestrians+Bystanders];
 Passing Lane[Pedestrians];
 void Init(UWorld* World,FacingFn Offset)
 {
  for(int32 I=0;I<Stalls;++I) People[I].Spawn(World,Offset,Staff[I],I,true);
  for(int32 I=0;I<Pedestrians+Bystanders;++I) People[Stalls+I].Spawn(World,Offset,Crowd[I],I+9,false);
 }
 void Perform(FVector Eye,double Clock,double Z)
 {
  for(int32 I=0;I<Stalls+Pedestrians+Bystanders;++I)
  {
   auto& Person=People[I];
   const auto Direction=Front(I%Stalls);
   Motion M=I<Stalls?Motion{Behind(I),std::atan2(Direction.y,Direction.x)*360./Tau,0.,0.}:Patron(I-Stalls,Clock);
   if(I>=Stalls && I<Stalls+Pedestrians)
   {
    const int32 K=I-Stalls;
    Lane[K].Apply(M,{Eye.X,Eye.Y},Clock,Crowd[K].height*Crowd[K].width);
   }
   const FVector Feet(M.at.x,M.at.y,Z);
   const double Dist=FVector::DistSquared2D(Eye,Feet);
   const double Range=Person.Active?3540.:3300.;
   const bool bVisible=Dist<Range*Range;
   if(bVisible)
   {
    // A passerby catches the guard's eye earlier than a busy shopper's.
    // Preserve the same target across the last stride and first idle pose.
    const bool bGuard=I>=Stalls && OnWatch(Crowd[I-Stalls].look);
    const double Reach=I<Stalls?470.:bGuard?580.:314.;
    const FVector Sight=(Eye-Feet).GetSafeNormal2D();
    const double Angle=M.yaw*Tau/360.;
    const double FrontX=std::cos(Angle),FrontY=std::sin(Angle);
    const double Side=FrontX*Sight.Y-FrontY*Sight.X;
    const double Forward=FrontX*Sight.X+FrontY*Sight.Y;
    const double Focus=Ease((Reach-std::sqrt(Dist))/(Reach*.53))*Ease((Forward+.13)/.71);
    const double Target=M.look*(1.-Focus)+std::clamp(std::atan2(Side,Forward),-.65,.65)*Focus;
    Person.Look+=(Target-Person.Look)*(1.-std::exp(-6.*std::clamp(Clock-Person.LastLook,0.,.1)));
    Person.LastLook=Clock;
   }
   Person.Pose(Feet,M.yaw,ActionTime(Clock,I),M.phase,WalkBlend(M.speed,Person.Height),bVisible);
  }
 }
};
}
