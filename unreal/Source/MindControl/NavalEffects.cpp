#include "NavalEffects.h"
#include "RealmEffects.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "TimerManager.h"

namespace NavalEffects
{
 enum class EKind : uint8 { Gun,Water,Timber };

 // All droplets, smoke lobes and flash tongues share one draw. Timber
 // splinters use a second, lit section with the ship's own grain material.
 struct FBatch
 {
  TArray<FVector> Positions,Normals;
  TArray<FVector2D> UV;
  TArray<FLinearColor> Colors;
  TArray<int32> Indices;

  void Begin()
  {
   Positions.Reset(); Normals.Reset(); UV.Reset(); Colors.Reset();
  }

  // A solid with a tapered tip and a rotating, slightly irregular cross
  // section. Axis is a unit vector in the burst's local space.
  void Piece(FVector Center,FVector Axis,double Length,double Radius,double Phase,FLinearColor Tint,bool bWood=false)
  {
   constexpr int32 Sides=7;
   const FVector Across=FVector::CrossProduct(Axis,FMath::Abs(Axis.Z)>.94?FVector::RightVector:FVector::UpVector).GetSafeNormal();
   const FVector Lift=FVector::CrossProduct(Axis,Across);
   const int32 Base=Positions.Num();
   const bool bBuild=Indices.Num()<=Base/(Sides+2)*Sides*6;
   for(double Sign:{-1.,1.})
   {
    Positions.Add(Center+Axis*(Sign*Length));
    Normals.Add(Axis*Sign);
    UV.Add(bWood?FVector2D(Sign,.08):FVector2D(.58,0.));
    Colors.Add(Tint);
   }
   for(int32 I=0;I<Sides;++I)
   {
    const double Angle=Phase+I*(2.*PI/Sides);
    const FVector Radial=Across*FMath::Cos(Angle)+Lift*FMath::Sin(Angle);
    Positions.Add(Center+Radial*(Radius*(.95+.16*FMath::Cos(3.*Angle)))-Axis*(Length*.18));
    Normals.Add(Radial);
    UV.Add(bWood?FVector2D(0.,I*.017):FVector2D(.215+.069*FMath::Cos(Angle),0.));
    Colors.Add(Tint);
    if(bBuild)
    {
     const int32 A=Base+2+I,B=Base+2+(I+1)%Sides;
     Indices.Append({Base,A,B,Base+1,B,A});
    }
   }
  }

  void Draw(UProceduralMeshComponent* Mesh,int32 Slot,bool bFirst)
  {
   if(bFirst) Mesh->CreateMeshSection_LinearColor(Slot,Positions,Indices,Normals,UV,{},{},{},Colors,{},false,false);
   else Mesh->UpdateMeshSection_LinearColor(Slot,Positions,Normals,UV,{},{},{},Colors,{},false);
  }
 };

 struct FBurst
 {
  FBatch Glow,Wood;
  EKind Kind=EKind::Gun;
  FVector Forward=FVector::ForwardVector;
  double Start=0.;
  FTimerHandle Timer;

  static FVector Radial(double Angle)
  {
   return FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.);
  }

  void Water(double T,FRandomStream& Random)
  {
   const FVector Up=FVector::UpVector;
   // Break the crown into arcing jets. Fast droplets separate, fall back
   // under gravity and disappear at the surface, leaving an expanding ring.
   for(int32 I=0;I<32;++I)
   {
    const FVector Ray=Radial(I*2.399963);
    const bool bJet=I<10;
    const double Lift=Random.FRandRange(325.f,676.f);
    const double Speed=Random.FRandRange(55.f,265.f);
    const double Z=T*(Lift-490.*T);
    const float Fade=float(FMath::Clamp((Z+9.)/41.,0.,1.));
    const FVector Velocity=Ray*Speed+Up*(Lift-980.*T);
    const FVector Tip=Ray*(Speed*T)+Up*Z;
    const double Tail=bJet?.44*FMath::Max(Z,0.):12.;
    const FVector Axis=bJet?(Ray*Speed+Up*Lift).GetSafeNormal():Velocity.GetSafeNormal();
    const double Radius=(bJet?17.:4.)*Fade;
    Glow.Piece(Tip-Axis*Tail,Axis,Tail*Fade,Radius,I+.4*T,FLinearColor(.18f,.34f,.43f)*Fade);
   }
   const float Foam=float(FMath::Clamp(1.-T/1.48,0.,1.));
   const double Spread=28.+300.*(1.-FMath::Exp(-1.8*T));
   for(int32 I=0;I<26;++I)
   {
    const FVector Ray=Radial(I*(2.*PI/26.));
    const FVector Center=Ray*(Spread+9.*FMath::Sin(2.6*I))+Up*(14.+8.*FMath::Cos(I+T*4.));
    Glow.Piece(Center,FVector::CrossProduct(Up,Ray),Spread*.165,18.*Foam,I,FLinearColor(.20f,.38f,.47f)*Foam);
   }
  }

  void Powder(double T,FRandomStream& Random)
  {
   const bool bGun=Kind==EKind::Gun;
   const FVector Up=FVector::UpVector;
   const FQuat Aim=Forward.Rotation().Quaternion();
   const double Spread=1.-FMath::Exp(-7.*T);
   const float Heat=float(FMath::Exp(-12.*T));
   for(int32 I=0;I<10;++I)
   {
    const FVector Ray=Radial(I*2.399963);
    const FVector Side=Aim.RotateVector(FVector(0.,Ray.X,Ray.Y));
    const FVector Axis=(bGun?Forward+Side*Random.FRandRange(.07f,.52f):
                        Ray+Up*Random.FRandRange(-.70f,.92f)).GetSafeNormal();
    const double Reach=Random.FRandRange(42.f,105.f)*(1.+Spread*.8);
    const FLinearColor Fire(Heat,.41f*Heat*Heat,.062f*Heat*Heat);
    Glow.Piece(Axis*Reach*.64,Axis,Reach*.65*Heat,17.*Heat,I+3.*T,Fire);
    const float Haze=float((1.-FMath::Exp(-15.*T))*FMath::Clamp(1.-T/1.42,0.,1.));
    const double Size=Random.FRandRange(31.f,55.f)*(.18+Spread+T*.46);
    const FVector Drift=Axis*(Spread*Reach)+Up*(T*99.)+FVector::RightVector*(T*42.);
    Glow.Piece(Drift,Side,Size,Size*.89,I+T*1.7,FLinearColor(.044f,.046f,.046f)*Haze);
   }
   if(bGun)return;
   for(int32 I=0;I<19;++I)
   {
    const FVector Ray=Radial(I*2.399963);
    const FVector Initial=Ray*Random.FRandRange(130.f,370.f)+Up*Random.FRandRange(100.f,515.f);
    const FVector Position=Initial*T-Up*(490.*T*T);
    const double Size=Random.FRandRange(7.f,24.f)*FMath::Clamp((1.18-T)*3.,0.,1.);
    const FVector Spin=FQuat(Ray,I+T*13.).RotateVector(Up);
    Wood.Piece(Position,Spin,Size,Size*.17,I+T*5.,FLinearColor(.33f,.117f,.03f,.06f),true);
   }
  }

  void Frame(UProceduralMeshComponent* Mesh,UPointLightComponent* Flash,bool bFirst)
  {
   UWorld* World=Mesh->GetWorld();
   if(!World)return;
   const double T=World->GetTimeSeconds()-Start;
   if(T>=1.48)
   {
    World->GetTimerManager().ClearTimer(Timer);
    Mesh->GetOwner()->Destroy();
    return;
   }
   if(Flash) Flash->SetIntensity(T<.28?float(19500.*FMath::Exp(-19.*T)):0.f);
   FRandomStream Random(2397);
   Glow.Begin(); Wood.Begin();
   if(Kind==EKind::Water) Water(T,Random);
   else Powder(T,Random);
   Glow.Draw(Mesh,0,bFirst);
   if(Kind==EKind::Timber) Wood.Draw(Mesh,1,bFirst);
  }
 };

 static void Play(UWorld* World,const FVector& At,EKind Kind,const FVector& Direction)
 {
  if(!World || World->GetNetMode()==NM_DedicatedServer)return;
  auto* Light=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/M_SpellLight.M_SpellLight"));
  if(!Light)return;
  auto* Actor=World->SpawnActor<AActor>();
  if(!Actor)return;
  auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
  Actor->SetRootComponent(Mesh);
  Actor->AddInstanceComponent(Mesh);
  Mesh->SetMobility(EComponentMobility::Movable);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);
  Mesh->SetCastShadow(false);
  Mesh->SetMaterial(0,Light);
  if(Kind==EKind::Timber)
   Mesh->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,
    TEXT("/Game/Environment/MindControl/M_FleetLivery.M_FleetLivery")));
  Mesh->RegisterComponent();
  Mesh->SetWorldLocation(At);
  UPointLightComponent* Flash=nullptr;
  if(Kind!=EKind::Water)
  {
   Flash=NewObject<UPointLightComponent>(Actor);
   Actor->AddInstanceComponent(Flash);
   Flash->SetupAttachment(Mesh);
   Flash->SetMobility(EComponentMobility::Movable);
   Flash->SetCastShadows(false);
   Flash->SetLightColor(FLinearColor(1.f,.42f,.10f));
   Flash->SetAttenuationRadius(530.f);
   Flash->RegisterComponent();
  }
  auto Burst=MakeShared<FBurst>();
  Burst->Kind=Kind;
  Burst->Forward=Direction.GetSafeNormal();
  if(Burst->Forward.IsNearlyZero())Burst->Forward=FVector::ForwardVector;
  Burst->Start=World->GetTimeSeconds();
  Burst->Frame(Mesh,Flash,true);
  World->GetTimerManager().SetTimer(Burst->Timer,FTimerDelegate::CreateWeakLambda(Actor,
   [Burst,Mesh,Flash](){Burst->Frame(Mesh,Flash,false);}),RealmEffects::Beat(),true);
  Actor->SetLifeSpan(1.8f);
 }

 void Muzzle(UWorld* World,const FVector& At,const FVector& Direction){Play(World,At,EKind::Gun,Direction);}
 void Splash(UWorld* World,const FVector& At){Play(World,At,EKind::Water,FVector::UpVector);}
 void Hit(UWorld* World,const FVector& At){Play(World,At,EKind::Timber,FVector::ForwardVector);}
}
