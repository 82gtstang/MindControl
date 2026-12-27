#pragma once

#include "GildedCrownTaproom.h"
#include "Animation/SkeletalMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace CrownService
{
 // All coordinates here use the finished pub floor, in centimetres.
 // There is one physical tankard per lane from the tap to the customer's table.
 struct Bar : Taproom
 {
  struct Pump
  {
   UStaticMeshComponent *handle=nullptr,*knob=nullptr,*mug=nullptr;
   UMaterialInstanceDynamic* ale=nullptr;
  };
  Pump pumps[2];
  UStaticMeshComponent* stream=nullptr;
  FVector floor=FVector::ZeroVector,base=FVector::ZeroVector;
  static constexpr double HandleYaw=-66.;

  static UStaticMeshComponent* part(AActor* owner,UStaticMesh* mesh,UMaterialInterface* material)
  {
   auto* component=NewObject<UStaticMeshComponent>(owner);
   owner->AddInstanceComponent(component);
   component->SetMobility(EComponentMobility::Movable);
   component->SetStaticMesh(mesh);
   if(material) component->SetMaterial(0,material);
   component->SetAbsolute(true,true,true);
   component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   component->SetGenerateOverlapEvents(false);
   component->SetVisibility(false);
   component->RegisterComponent();
   return component;
  }

  static void placeCup(UStaticMeshComponent* mug,const FVector& centre,double handle)
  {
   // The native wooden cup's handle is on the long horizontal axis.
   // Account for the asymmetric bounding box when centering under the spout.
   const auto b=mug->GetStaticMesh()->GetBounds();
   const bool alongX=b.BoxExtent.X>b.BoxExtent.Y;
   const double axis=(alongX?0.:90.)+((alongX?b.Origin.X:b.Origin.Y)>0.?180.:0.);
   const FRotator rotation(0.,handle-axis,0.);
   const FVector offset=FRotator(0.,handle,0.).Vector()*2.1-rotation.RotateVector(b.Origin*mug->GetComponentScale().Z);
   mug->SetWorldLocationAndRotation(centre+offset,rotation);
  }

  static void rod(UStaticMeshComponent* shape,const FVector& a,const FVector& b,double width)
  {
   const FVector line=b-a;
   shape->SetWorldScale3D(FVector(width,width,line.Size())*.01);
   shape->SetWorldLocationAndRotation((a+b)*.5,FRotationMatrix::MakeFromZ(line).Rotator());
   shape->SetVisibility(true);
  }

  void update(ASkeletalMeshActor* tender,double dt)
  {
   advance(dt);
   tender->SetActorLocation(base+FVector(0,y-lane(false),0));
   tender->GetSkeletalMeshComponent()->SetPosition(float(poseTime()),false);
   const Draw draw=sample();
   for(int32 i=0;i<2;++i)
   {
    const bool east=i!=0;
    const auto& pump=pumps[i];
    const double pull=station==east?draw.lever:0.;
    const FVector origin=floor+FVector(0,lane(east),0);
    const FVector pivot=origin+FVector(507,-6,143);
    const FVector tip=pivot+FVector(7.*pull,0,12.-2.*pull);
    rod(pump.handle,pivot,tip,2.35);
    pump.knob->SetWorldLocation(tip);
    pump.knob->SetVisibility(true);
    // Once collected, only the server may move this cup.
    if(orders[i]==Order::Empty) continue;
    const bool ready=orders[i]==Order::Ready;
    const Draw mug=ready ? Draw{RailX,0.,RailZ,0.,0.,1.} :
                    (orders[i]==Order::Requested ? Draw{505.,-20.,97.,0.,0.,0.} : draw);
    placeCup(pump.mug,origin+FVector(mug.x,mug.offsetY,mug.z+8.),HandleYaw);
    if(pump.ale) pump.ale->SetScalarParameterValue(TEXT("BeerLevel"),float(mug.fill));
    pump.mug->SetVisibility(true);
   }
   if(draw.stream>0.)
   {
    const FVector mouth=floor+FVector(505,lane(station)-20.,135.5);
    rod(stream,mouth,mouth-FVector(0,0,23.+11.*(1.-draw.fill)),
        draw.stream*(1.46+.085*std::sin(49.*time)));
   }
   else stream->SetVisibility(false);
  }

  void install(ASkeletalMeshActor* tender,const FVector& railFloor,UStaticMesh* cup,UStaticMesh* cylinder,
               UStaticMesh* sphere,TFunctionRef<UMaterialInterface*(FLinearColor)> color)
  {
   base=tender->GetActorLocation();
   floor=railFloor;
   auto* brass=color(FLinearColor(.83f,.44f,.095f));
   auto* wood=color(FLinearColor(.19f,.052f,.019f));
   stream=part(tender,cylinder,color(FLinearColor(1.f,.43f,.055f)));
   stream->SetCastShadow(false);
   const double scale=16./FMath::Max(.01,2.*cup->GetBounds().BoxExtent.Z);
   for(auto& pump:pumps)
   {
    pump.handle=part(tender,cylinder,wood);
    pump.knob=part(tender,sphere,brass);
    pump.knob->SetWorldScale3D(FVector(.052,.052,.056));
    pump.mug=part(tender,cup,nullptr);
    pump.mug->SetWorldScale3D(FVector(scale));
    pump.ale=pump.mug->CreateDynamicMaterialInstance(0);
   }
   tender->GetSkeletalMeshComponent()->SetPlayRate(0.f);
   update(tender,0.);
  }
 };
}
