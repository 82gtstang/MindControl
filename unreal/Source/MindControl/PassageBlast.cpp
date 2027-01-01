#include "PassageBlast.h"
#include "PassagePlan.h"
#include "RealmEffects.h"
#include "TownRepairs.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

#include "RavenFirepot.inl"

namespace PassageBlast
{
 void Mark(AStaticMeshActor* Panel,bool bFloor)
 {
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  if(!Base)return;
  auto* Seams=NewObject<UInstancedStaticMeshComponent>(Panel);
  Panel->AddInstanceComponent(Seams);
  Seams->SetupAttachment(Panel->GetRootComponent());
  Seams->SetMobility(EComponentMobility::Movable);
  Seams->SetAbsolute(false,false,true); // work in cm, independent of slab scale
  Seams->SetStaticMesh(Panel->GetStaticMeshComponent()->GetStaticMesh());
  Seams->SetCanEverAffectNavigation(false);
  Seams->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Seams->SetCastShadow(false);
  auto* Tint=UMaterialInstanceDynamic::Create(Base,Panel);
  Tint->SetVectorParameterValue(TEXT("Color"),FLinearColor(.027f,.014f,.009f));
  Seams->SetMaterial(0,Tint);
  Seams->RegisterComponent();
  for(int32 Side : {-1,1})
  {
   if(bFloor && Side<0)continue;
   const FVector Center=bFloor?FVector(0,0,10.):FVector(Side*PassagePlan::Thickness*.5,0,-58.);
   const FVector Across=bFloor?FVector::ForwardVector:FVector::UpVector;
   FRandomStream Noise(483);
   for(int32 I=0;I<6;++I)
   {
    FVector A=Center;
    for(int32 J=0;J<5;++J)
    {
     const double Angle=I*1.0472+Noise.FRandRange(-.72f,.72f);
     const FVector B=A+(Across*FMath::Cos(Angle)+FVector::RightVector*FMath::Sin(Angle))*Noise.FRandRange(13.f,26.f);
     const double Width=4.-J*.63;
     Seams->AddInstance(FTransform((B-A).Rotation(),(A+B)*.5,FVector((B-A).Size()+2.,Width,Width)/100.));
     A=B;
    }
   }
  }
 }

 // Two draws per explosion. Each piece is a closed, irregular 3D solid.
 // Reuse the topology and vertex buffers across every frame of the burst.
 struct FCloud
 {
  TArray<FVector> Vertices,Normals;
  TArray<FVector2D> UV;
  TArray<FLinearColor> Colors;
  TArray<int32> Indices;
  void Reset()
  {
   Vertices.Reset();Normals.Reset();UV.Reset();Colors.Reset();
  }
  void Add(const FVector& At,const FVector& Radii,const FQuat& Rot,FLinearColor Dye,int32 Seed,bool bStone=false)
  {
   constexpr double A=.5257311121,B=.8506508084;
   static const FVector Directions[]={
    {-A,B,0},{A,B,0},{-A,-B,0},{A,-B,0},{0,-A,B},{0,A,B},{0,-A,-B},{0,A,-B},
    {B,0,-A},{B,0,A},{-B,0,-A},{-B,0,A}};
   static constexpr int32 Faces[]={0,5,11, 0,1,5, 0,7,1, 0,10,7, 0,11,10,
    1,9,5, 5,4,11, 11,2,10, 10,6,7, 7,8,1, 3,4,9, 3,2,4, 3,6,2, 3,8,6, 3,9,8,
    4,5,9, 2,11,4, 6,10,2, 8,7,6, 9,1,8};
   int32 K=Seed;
   for(const FVector& D : Directions)
   {
    const double Noise=((K++*17+Seed*3)%13)/12.;
    const FVector Normal=Rot.RotateVector(D);
    const FVector P=Rot.RotateVector(D*Radii)*(.77+.39*Noise);
    Vertices.Add(At+P);
    Normals.Add(Normal);
    // M_SpellLight uses distance from UV zero as a glow falloff.
    UV.Add(bStone?FVector2D(D.X+D.Z*.4,D.Y+D.Z*.4):FVector2D(.21+Noise*.25,0.));
    Colors.Add(Dye);
   }
   if(Indices.Num()<Vertices.Num()*5)
    for(int32 Index:Faces)Indices.Add(Vertices.Num()-12+Index);
  }
  void Draw(UProceduralMeshComponent* Mesh,int32 Section,bool bFirst)
  {
   if(bFirst)Mesh->CreateMeshSection_LinearColor(Section,Vertices,Indices,Normals,UV,{},{},{},Colors,{},false,false);
   else Mesh->UpdateMeshSection_LinearColor(Section,Vertices,Normals,UV,{},{},{},Colors,{},false);
  }
 };

 struct FBurst
 {
  FCloud Glow,Rubble;
  bool bFloor=false,bAtFeet=false;
  double Start=0.;
  FTimerHandle Timer;
  void Frame(UProceduralMeshComponent* Mesh,UPointLightComponent* Flash,bool bFirst)
  {
   UWorld* World=Mesh->GetWorld();
   const double T=World->GetTimeSeconds()-Start;
   if(T>=1.7)
   {
    World->GetTimerManager().ClearTimer(Timer);
    Mesh->GetOwner()->Destroy();
    return;
   }
   Flash->SetIntensity(float(26000.*FMath::Exp(-10.*T)));
   Glow.Reset();Rubble.Reset();
   FRandomStream Rng(2911);
   const auto Ring=[](int32 I)
   {
    const double Angle=I*2.399963;
    return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0);
   };
   // A hot core splits into rolling lobes, then cools to drifting ash.
   if(!bAtFeet)for(int32 I=0;I<15;++I)
   {
    const double Age=FMath::Max(0.,T-I*.006);
    const double Growth=1.-FMath::Exp(-12.*Age);
    const float Heat=float(FMath::Exp(-4.5*Age));
    const float Dust=.022f*float(Growth)*float(FMath::Max(0.,1.-Age/.98));
    const double Radius=Rng.FRandRange(47.f,83.f)*(.14+.86*Growth);
    const FVector Drift=Ring(I)*(Growth*Rng.FRandRange(14.f,94.f));
    const FVector Center=Drift+FVector(0,0,Growth*Rng.FRandRange(-35.f,54.f)+Age*75.);
    const FLinearColor Color(Heat*.84f+Dust,Heat*Heat*.37f+.78f*Dust,Heat*Heat*Heat*.09f+.68f*Dust);
    Glow.Add(Center,FVector(Radius,Radius,Radius*1.15),FQuat(Ring(I),Age*2.7+I),Color,I);
   }
   for(int32 I=0;I<34;++I)
   {
    const double Spread=Rng.FRandRange(135.f,455.f);
    const FVector V=Ring(I)*Spread+FVector(0,0,Rng.FRandRange(90.f,485.f));
    const FVector At=V*T-FVector(0,0,490.*T*T);
    const float Heat=FMath::Max(0.f,1.f-float(T)/Rng.FRandRange(.38f,.88f));
    const FQuat Bearing=(V-FVector(0,0,980.*T)).Rotation().Quaternion();
    Glow.Add(At,FVector(18.*Heat,2.2,2.2),Bearing,FLinearColor(Heat,.57f*Heat,.12f*Heat),I);
   }
   for(int32 I=0;I<24;++I)
   {
    const double Speed=Rng.FRandRange(100.f,295.f),Lift=Rng.FRandRange(120.f,385.f);
    const double Size=Rng.FRandRange(6.f,19.f)*FMath::Clamp((1.7-T)*3.,0.,1.);
    const FVector V=Ring(I)*Speed;
    const double Ground=bAtFeet?15.:(bFloor?18.:140.);
    const auto Drop=PassagePlan::Shard(T,Ground,Lift);
    FVector At=V*Drop.seconds+FVector(0,0,Drop.z-Ground+Size*.55);
    // Stones directly above the opened stairwell fall through the hole.
    if(bFloor && FMath::Abs(At.X)<PassagePlan::StairWidth*.5 && FMath::Abs(At.Y)<PassagePlan::Run*.5)
     At.Z=FMath::Min(At.Z,Lift*T-490.*T*T);
    Rubble.Add(At,FVector(Size,Size*.66,Size*.86),FQuat(Ring(I+8),I+Drop.seconds*12.),FLinearColor::White,I,true);
   }
   Glow.Draw(Mesh,0,bFirst);
   Rubble.Draw(Mesh,1,bFirst);
  }
 };

 void Play(UWorld* World,const FVector& Center,bool bFloor,bool bAtFeet)
 {
  auto* Actor=World->SpawnActor<AActor>();
  if(!Actor)return;
  auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
  Actor->SetRootComponent(Mesh);
  Actor->AddInstanceComponent(Mesh);
  Mesh->SetMobility(EComponentMobility::Movable);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);
  Mesh->SetCastShadow(false);
  Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/M_SpellLight.M_SpellLight")));
  Mesh->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/M_CastleStone.M_CastleStone")));
  Mesh->RegisterComponent();
  Mesh->SetWorldLocation(Center);
  auto* Flash=NewObject<UPointLightComponent>(Actor);
  Actor->AddInstanceComponent(Flash);
  Flash->SetupAttachment(Mesh);
  Flash->SetMobility(EComponentMobility::Movable);
  Flash->SetLightColor(FLinearColor(1.f,.38f,.07f));
  Flash->SetAttenuationRadius(650.f);
  Flash->SetCastShadows(false);
  Flash->RegisterComponent();
  auto Burst=MakeShared<FBurst>();
  Burst->Start=World->GetTimeSeconds();
  Burst->bFloor=bFloor;
  Burst->bAtFeet=bAtFeet;
  Burst->Frame(Mesh,Flash,true);
  World->GetTimerManager().SetTimer(Burst->Timer,FTimerDelegate::CreateWeakLambda(Actor,
   [Burst,Mesh,Flash](){Burst->Frame(Mesh,Flash,false);}),RealmEffects::Beat(),true);
  Actor->SetLifeSpan(2.f);
 }
}

#include "FirepotRoll.inl"
#include "FirepotEffects.inl"
