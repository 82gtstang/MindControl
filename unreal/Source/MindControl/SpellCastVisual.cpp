#include "SpellCastVisual.h"
#include "RealmEffects.h"
#include "CryptHero.h"
#include "SpellAnimation.h"
#include "SkillAnimation.h"
#include "SkillAttack.h"
#include "ProceduralMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace SpellCastVisual
{
 using SpellAnimation::V;
 // Each cast is a single unlit, collision-free mesh with a bounded number of
 // camera-facing quads. Reuse all buffers while the effect is alive.
 struct FPlayback
 {
  int32 Spell=0,Capacity=0;
  float Started=0.f,Rate=1.f;
  double HalfHeight=0.;
  FVector Start;
  FRotator Bearing;
  TArray<V> Impacts;
  struct FLayer
  {
   int32 Skill,Tier;
   float StartTime;
   V Target;
  };
  // Several passives can trigger on a single hit. Batch at most four
  // concurrent effects into one component, one timer and one draw call.
  TArray<FLayer,TInlineAllocator<4>> Layers;
  SpellAnimation::Frame Strokes,LayerStrokes;
  V Local(const FVector& Point) const
  {
   const FVector Offset=Bearing.UnrotateVector(Point-Start)*.01;
   return {float(Offset.X),float(Offset.Y),float(Offset.Z)};
  }
  SpellAnimation::Palms Hands;
  TArray<FVector> Points;
  TArray<FVector2D> UV;
  TArray<FLinearColor> Colors;
  TArray<int32> Faces;
  FTimerHandle Timer;

  void Allocate(int32 Count)
  {
   Capacity=Count;
   Points.SetNum(Count*4);
   Colors.SetNum(Count*4);
   UV.SetNum(Count*4);
   Faces.Reset(Count*6);
   for(int32 I=0;I<Count;++I)
   {
    const int32 K=I*4;
    Faces.Append({K,K+1,K+2,K+2,K+1,K+3});
   }
  }

  void Update(UProceduralMeshComponent* Mesh)
  {
   UWorld* World=Mesh->GetWorld();
   if(!World)return;
   const float Age=World->GetTimeSeconds()-Started;
   const bool bSkill=Spell==INDEX_NONE;
   if(Age*Rate>=(bSkill?SkillAnimation::Duration:SpellAnimation::Duration))
   {
    World->GetTimerManager().ClearTimer(Timer);
    Mesh->DestroyComponent();
    return;
   }
   auto* Hero=Cast<ACryptHero>(Mesh->GetOwner());
   if(!IsValid(Hero)){Mesh->DestroyComponent();return;}
   if(!bSkill && !Spellcraft::targeted(Spell))Start=Hero->GetActorLocation()-FVector(0,0,HalfHeight);
   auto* Body=Hero->GetMesh();
   if(bSkill)
   {
    const V Feet=Local(Hero->GetActorLocation()-FVector(0,0,HalfHeight));
    const V RightPalm=Body && Body->DoesSocketExist(TEXT("hand_R"))?
      Local(Body->GetSocketLocation(TEXT("hand_R"))):Feet+V{.34f,.24f,1.15f};
    const V LeftPalm=Body && Body->DoesSocketExist(TEXT("hand_L"))?
      Local(Body->GetSocketLocation(TEXT("hand_L"))):Feet+V{.34f,-.24f,1.15f};
    Strokes.clear();
    for(const auto& Layer:Layers)
    {
     const V Hand=SwordSlot::isBow(Layer.Skill)?LeftPalm:RightPalm;
     SkillAnimation::sample(LayerStrokes,Layer.Skill,Layer.Tier,(World->GetTimeSeconds()-Layer.StartTime)*Rate,Layer.Target,Feet,Hand);
     if(Strokes.size()+LayerStrokes.size()<=SpellAnimation::Limit)
      Strokes.insert(Strokes.end(),LayerStrokes.begin(),LayerStrokes.end());
    }
   }
   else if(Body && Age<1.26f && Body->DoesSocketExist(TEXT("hand_R")) && Body->DoesSocketExist(TEXT("hand_L")))
   {
    const auto Palm=[&](FName Wrist,FName Elbow)
    {
     FVector P=Body->GetSocketLocation(Wrist);
     if(Body->DoesSocketExist(Elbow))P+=(P-Body->GetSocketLocation(Elbow)).GetSafeNormal()*5.;
     const FVector Local=Bearing.UnrotateVector(P-Start)*.01;
     return V{float(Local.X),float(Local.Y),float(Local.Z)};
    };
    Hands.record(Age,Palm(TEXT("hand_R"),TEXT("forearm_R")),Palm(TEXT("hand_L"),TEXT("forearm_L")));
   }
   if(!bSkill) SpellAnimation::sample(Strokes,Spell,Age,Impacts.GetData(),Impacts.Num(),&Hands);
   RealmEffects::Thin(Strokes);
   const int32 Count=int32(Strokes.size());
   if(!Count){Mesh->SetVisibility(false);return;}
   Mesh->SetVisibility(true);
   Mesh->SetWorldLocationAndRotation(Start,Bearing);
   FVector Eye=Start+FVector(-420,0,210);
   FRotator View=Bearing;
   if(auto* PC=World->GetFirstPlayerController())PC->GetPlayerViewPoint(Eye,View);
   Eye=Bearing.UnrotateVector(Eye-Start);
   const FVector Right=Bearing.UnrotateVector(View.RotateVector(FVector::RightVector));
   const FVector Up=Bearing.UnrotateVector(View.RotateVector(FVector::UpVector));
   const bool bGrow=Count>Capacity;
   if(bGrow)Allocate(FMath::Min(SpellAnimation::Limit,FMath::Max(256,Count*2)));
   for(int32 I=0;I<Count;++I)
   {
    const auto& Stroke=Strokes[I];
    const auto Position=[](V P){return FVector(P.x,P.y,P.z)*100.;};
    FVector A=Position(Stroke.a),B=Position(Stroke.b);
    const double R=Stroke.radius*100.;
    const FVector D=B-A;
    const bool bSprite=D.SizeSquared()<.0001;
    const int32 K=I*4;
    FVector Across=Right;
    if(bSprite){A-=Up*R;B+=Up*R;}
    else
    {
     Across=FVector::CrossProduct(D,Eye-(A+B)*.5).GetSafeNormal();
     const FVector Pad=D.GetSafeNormal()*FMath::Min(R*.085,D.Size()*.065);
     A-=Pad;B+=Pad;
    }
    Across*=R;
    Points[K]=A-Across;Points[K+1]=A+Across;
    Points[K+2]=B-Across;Points[K+3]=B+Across;
    const double X=bSprite?1.:0.;
    UV[K]={-X,-1};UV[K+1]={-X,1};UV[K+2]={X,-1};UV[K+3]={X,1};
    const auto& C=Stroke.tint;
    const FLinearColor Color(C.x,C.y,C.z,1.f);
    for(int32 J=0;J<4;++J)Colors[K+J]=Color;
   }
   for(int32 K=Count*4;K<Points.Num();++K)
   {
    Points[K]=FVector::ZeroVector;
    Colors[K]=FLinearColor::Transparent;
    UV[K]=FVector2D::ZeroVector;
   }
   if(bGrow)
    Mesh->CreateMeshSection_LinearColor(0,Points,Faces,{},UV,{},{},{},Colors,{},false,false);
   else Mesh->UpdateMeshSection_LinearColor(0,Points,{},UV,{},{},{},Colors,{},false);
  }
 };

 static TSharedPtr<FPlayback> Create(ACryptHero* Caster,int32 Spell)
 {
  auto* Material=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/M_SpellLight.M_SpellLight"));
  if(!Material)return nullptr;
  auto Playhead=MakeShared<FPlayback>();
  Playhead->Spell=Spell;
  Playhead->Started=Caster->GetWorld()->GetTimeSeconds();
  Playhead->HalfHeight=Caster->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
  Playhead->Start=Caster->GetActorLocation()-FVector(0,0,Playhead->HalfHeight);
  Playhead->Bearing=FRotator(0,Caster->GetActorRotation().Yaw,0);
  auto* Mesh=NewObject<UProceduralMeshComponent>(Caster);
  Mesh->SetMobility(EComponentMobility::Movable);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);
  Mesh->SetCastShadow(false);
  Mesh->SetMaterial(0,Material);
  Mesh->RegisterComponent();
  Caster->GetWorldTimerManager().SetTimer(Playhead->Timer,
   FTimerDelegate::CreateWeakLambda(Mesh,[Playhead,Mesh](){Playhead->Update(Mesh);}),RealmEffects::Beat(),true);
  return Playhead;
 }

 void Play(ACryptHero* Caster,int32 Spell,const TArray<FVector>& ImpactPoints)
 {
  if(auto Playhead=Create(Caster,Spell))
   for(const FVector& P:ImpactPoints) Playhead->Impacts.Add(Playhead->Local(P));
 }

 void PlaySkill(ACryptHero* Caster,TWeakPtr<FPlayback>& Active,int32 Skill,int32 Tier,const FVector& Target,bool bFromStart,float Rate)
 {
  auto Playhead=Active.Pin();
  if(!Playhead)
  {
   Playhead=Create(Caster,INDEX_NONE);
   if(!Playhead)return;
   Active=Playhead;
  }
  Playhead->Rate=Rate;
  auto& Layers=Playhead->Layers;
  if(bFromStart)
  {
   Layers.Reset();
   Playhead->Bearing=FRotator(0,Caster->GetActorRotation().Yaw,0);
   Playhead->Start=Caster->GetActorLocation()-FVector(0,0,Playhead->HalfHeight);
  }
  const float Now=Caster->GetWorld()->GetTimeSeconds();
  const float StartTime=bFromStart?Now:Now-SkillAnimation::Contact+.1f;
  Layers.RemoveAll([&](const FPlayback::FLayer& Layer){
   return Layer.Skill==Skill || Now-Layer.StartTime>=SkillAnimation::Duration;
  });
  if(Layers.Num()==4) Layers.RemoveAt(0);
  Layers.Add(FPlayback::FLayer{Skill,Tier,StartTime,Playhead->Local(Target)});
  Playhead->Started=StartTime;
 }
}
