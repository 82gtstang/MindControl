#include "GildedCrownAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "BoneContainer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
#include "GildedCrownService.h"
#include "MarketGestures.h"

namespace CrownPerformance
{
 // Use the same upright frame that places the merchant at the stall.
 // The import can leave a quarter-turn above the pelvis. In that frame
 // mesh Z may point backwards, so a downward reach would go straight out.
 struct FMarketRig
 {
  struct FJoint
  {
   int32 Index=INDEX_NONE;
   FVector Bind=FVector::ZeroVector;
   FTransform Parent=FTransform::Identity;
  };
  struct FLimb { FJoint Shoulder,Elbow,Wrist,Hip,Knee,Ankle; };
  FJoint Hips,Waist,Chest,Neck,Head;
  FLimb LegsAndArms[2];
  double RightSign=1.,HandSlope=0.;
  bool Ready=false,Checked=false;

  void Cache(const USkeletalMesh* Mesh,const FQuat& MeshToFacing,bool bGloves)
  {
   if(!Mesh) return;
   Checked=true;
   const auto& Ref=Mesh->GetRefSkeleton();
   // Include placement in each parent space just once. Stall heading stays
   // on the actor itself, so turning a stall never turns its gesture twice.
   const FTransform Upright(MeshToFacing);
   auto Frames=Ref.GetRefBonePose();
   for(int32 I=0;I<Frames.Num();++I)
   {
    const int32 P=Ref.GetParentIndex(I);
    Frames[I]=Frames[I]*(P==INDEX_NONE?Upright:Frames[P]);
   }
   bool Complete=true;
   auto Read=[&](const FString& Name)
   {
    FJoint Joint;
    for(int32 I=0;I<Frames.Num();++I)
    {
     const auto Key=Ref.GetBoneName(I).ToString().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT("")).Replace(TEXT("-"),TEXT(""));
     if(!Key.EndsWith(Name)) continue;
     Joint.Index=I;
     Joint.Bind=Frames[I].GetTranslation();
     const int32 P=Ref.GetParentIndex(I);
     Joint.Parent=P==INDEX_NONE?Upright:Frames[P];
     return Joint;
    }
    Complete=false;
    return Joint;
   };
   Hips=Read(TEXT("Pelvis"));
   Waist=Read(TEXT("Spine"));
   Chest=Read(TEXT("Chest"));
   Neck=Read(TEXT("Neck"));
   Head=Read(TEXT("Head"));
   for(int32 I=0;I<2;++I)
   {
    const FString Suffix=I==0?TEXT("L"):TEXT("R");
    auto& Limb=LegsAndArms[I];
    Limb.Shoulder=Read(FString(TEXT("UpperArm"))+Suffix);
    Limb.Elbow=Read(FString(TEXT("Forearm"))+Suffix);
    Limb.Wrist=Read(FString(TEXT("Hand"))+Suffix);
    Limb.Hip=Read(FString(TEXT("Thigh"))+Suffix);
    Limb.Knee=Read(FString(TEXT("Shin"))+Suffix);
    Limb.Ankle=Read(FString(TEXT("Foot"))+Suffix);
   }
   const auto& L=LegsAndArms[0];
   const auto& R=LegsAndArms[1];
   const double Width=R.Shoulder.Bind.Y-L.Shoulder.Bind.Y;
   RightSign=Width<0.?-1.:1.;
   // The fitted gloves hang nearly vertically. The two bare-handed meshes
   // have a pronounced outward splay in the bind pose.
   HandSlope=bGloves?.04:.54;
   // Leave an unknown rig in its natural rest pose instead of twisting it.
   Ready=Complete && Head.Bind.Z>Hips.Bind.Z && Hips.Bind.Z>L.Ankle.Bind.Z &&
         Hips.Bind.Z>R.Ankle.Bind.Z && FMath::Abs(Width)>KINDA_SMALL_NUMBER;
   if(!Ready) UE_LOG(LogTemp,Warning,TEXT("Market gestures require the approved bind pose on %s"),*Mesh->GetName());
  }

  void Trade(FPoseContext& Output,double Seconds,int32 Role,double LookYaw=0.) const
  {
   if(!Ready) return;
   auto Turn=[&](const FJoint& Joint,const FQuat& Delta)
   {
    const auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Joint.Index));
    if(Index.GetInt()==INDEX_NONE) return;
    const FQuat Basis=Joint.Parent.GetRotation();
    auto& Pose=Output.Pose[Index];
    Pose.SetRotation((Basis.Inverse()*Delta*Basis*Pose.GetRotation()).GetNormalized());
   };
   auto Motion=MarketGestures::sample(Role,Seconds);
   Motion.yaw=std::clamp(Motion.yaw+LookYaw,-.79,.79);
   const FVector Forward=FVector::ForwardVector,Right=FVector::RightVector,Up=FVector::UpVector;
   // Move the hips across the supporting leg without dragging either boot.
   const double LegHeight=Hips.Bind.Z-LegsAndArms[0].Ankle.Bind.Z;
   const FVector Shift=LegHeight*(Right*(.026*Motion.balance)-Forward*(.029*Motion.lean)-Up*Motion.settle);
   const auto Pelvis=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Hips.Index));
   if(Pelvis.GetInt()!=INDEX_NONE)
    Output.Pose[Pelvis].AddToTranslation(Hips.Parent.InverseTransformVector(Shift));
   for(const auto& Leg:LegsAndArms)
   {
    const FVector Thigh=Leg.Knee.Bind-Leg.Hip.Bind,Shin=Leg.Ankle.Bind-Leg.Knee.Bind;
    const FVector Neutral=Leg.Ankle.Bind-Leg.Hip.Bind,Span=Neutral-Shift;
    const double A=Thigh.Size(),B=Shin.Size();
    if(A<=1.e-4 || B<=1.e-4 || Span.IsNearlyZero()) continue;
    const FVector Axis=Span.GetSafeNormal(),Rest=Neutral.GetSafeNormal();
    const FVector Pole=Thigh-Rest*FVector::DotProduct(Thigh,Rest);
    const FVector Bend=(Pole-Axis*FVector::DotProduct(Pole,Axis)).GetSafeNormal();
    const double D=std::clamp(Span.Size(),std::abs(A-B)+1.e-6,A+B);
    const double Along=(A*A-B*B+D*D)/(2.*D);
    const FVector Knee=Axis*Along+(Bend.IsNearlyZero()?Forward:Bend)*std::sqrt(std::max(0.,A*A-Along*Along));
    const FQuat Upper=FQuat::FindBetweenNormals(Thigh/A,Knee.GetSafeNormal());
    const FQuat Lower=FQuat::FindBetweenNormals(Shin/B,(Axis*D-Knee).GetSafeNormal());
    Turn(Leg.Hip,Upper);
    Turn(Leg.Knee,Upper.Inverse()*Lower);
    Turn(Leg.Ankle,Lower.Inverse());
   }
   const FQuat Spine=FQuat(Forward,Motion.tilt)*FQuat(Right,.64*Motion.lean)*FQuat(Up,.56*Motion.turn);
   const FQuat Ribcage=FQuat(Right,.36*Motion.lean)*FQuat(Up,.44*Motion.turn);
   Turn(Waist,Spine);
   Turn(Chest,Ribcage);
   Turn(Neck,FQuat(Right,.34*Motion.gaze)*FQuat(Up,.41*Motion.yaw));
   Turn(Head,FQuat(Right,.66*Motion.gaze+Motion.nod)*FQuat(Up,.59*Motion.yaw)*FQuat(Forward,-.77*Motion.tilt));
   const FQuat Torso=Spine*Ribcage;
   for(int32 I=0;I<2;++I)
   {
    const auto& Limb=LegsAndArms[I];
    const auto& Action=I==0?Motion.left:Motion.right;
    const double Side=I==0?-RightSign:RightSign;
    const FVector Upper=Limb.Elbow.Bind-Limb.Shoulder.Bind;
    const FVector Lower=Limb.Wrist.Bind-Limb.Elbow.Bind;
    const double A=Upper.Size(),B=Lower.Size();
    if(A<=1.e-4 || B<=1.e-4) continue;
    // Solve for the shoulder-to-wrist vector in the imported actor's frame.
    // A stable elbow pole and a short extension reserve avoid snapping straight.
    const FVector Span=(Forward*Action.reach+Right*(Side*Action.spread)+Up*Action.rise)*((A+B)/48.7);
    const double D=std::clamp(Span.Size(),std::abs(A-B)+1.e-6,.988*(A+B));
    const FVector Axis=Span.GetSafeNormal();
    const double Along=(A*A-B*B+D*D)/(2.*D);
    const FVector Pole=Right*(Side*.38)-Forward*.52-Up*.92;
    const FVector Bend=(Pole-Axis*FVector::DotProduct(Pole,Axis)).GetSafeNormal();
    const FVector Elbow=Axis*Along+Bend*std::sqrt(std::max(0.,A*A-Along*Along));
    const FQuat Humerus=FQuat::FindBetweenNormals(Upper/A,Elbow.GetSafeNormal());
    const FQuat Forearm=FQuat::FindBetweenNormals(Lower/B,(Axis*D-Elbow).GetSafeNormal());
    // Centre the fingers, roll about their long axis, then lift the hand.
    // Folding roll into the lateral bend used to turn the fingers sideways.
    const FQuat Hand=FQuat(Up,-Side*Action.inward)*FQuat(Right,-Action.pitch)*
                     FQuat(Up,Side*Action.roll)*FQuat(Forward,-Side*HandSlope);
    Turn(Limb.Shoulder,Torso.Inverse()*Humerus);
    Turn(Limb.Elbow,Humerus.Inverse()*Forearm);
    Turn(Limb.Wrist,Forearm.Inverse()*Hand);
   }
  }

  void Travel(FPoseContext& Output,double Seconds,int32 Role,double Phase,double LookYaw) const
  {
   if(!Ready) return;
   // Work on the sampled walk before blending. Hip and ankle keys always
   // belong to the calibrated walking clip, including the change of support.
   auto Add=[&](const FJoint& Joint,const FQuat& Delta)
   {
    const auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Joint.Index));
    if(Index.GetInt()==INDEX_NONE) return;
    const FQuat Basis=Joint.Parent.GetRotation();
    auto& Pose=Output.Pose[Index];
    Pose.SetRotation((Basis.Inverse()*Delta*Basis*Pose.GetRotation()).GetNormalized());
   };
   const auto Flow=MarketGestures::walk(Role,Seconds,Phase,LookYaw);
   const FVector Forward=FVector::ForwardVector,Right=FVector::RightVector,Up=FVector::UpVector;
   Add(Waist,FQuat(Right,Flow.lean)*FQuat(Up,.46*Flow.twist));
   Add(Chest,FQuat(Forward,Flow.tilt)*FQuat(Up,.54*Flow.twist));
   Add(Neck,FQuat(Up,.38*Flow.yaw)*FQuat(Right,.32*Flow.chin));
   Add(Head,FQuat(Up,.62*Flow.yaw)*FQuat(Right,.68*Flow.chin-.77*Flow.lean)*FQuat(Forward,-.82*Flow.tilt));
   for(int32 I=0;I<2;++I)
   {
    const auto& Arm=LegsAndArms[I];
    const double Side=I==0?-RightSign:RightSign;
    Add(Arm.Shoulder,FQuat(Right,Side*Flow.swing-.46*Flow.elbow));
    Add(Arm.Elbow,FQuat(Right,Flow.elbow));
    Add(Arm.Wrist,FQuat(Right,Side*Flow.wrist-.18*Flow.elbow));
   }
  }
 };
}

class FCrownServiceProxy final : public FAnimInstanceProxy
{
public:
 explicit FCrownServiceProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance){}
 virtual void PreUpdate(UAnimInstance* Instance,float DeltaSeconds) override
 {
  FAnimInstanceProxy::PreUpdate(Instance,DeltaSeconds);
  auto* Anim=CastChecked<UGildedCrownAnimInstance>(Instance);
  Walk=Anim->Walk.Get();
  Serve=Anim->Serve.Get();
  Arm=Anim->Arm;
  WalkTime=Anim->WalkTime;
  ServeTime=Anim->ServeTime;
  StrideWeight=Anim->StrideWeight;
  GripWeight=Anim->GripWeight;
  Props=Anim->Props.Get();
  KitArm=Anim->KitArm;
  Cane=Anim->Cane;
  KitTime=Anim->KitTime;
  bAtBarrel=Anim->bAtBarrel;
  bHoldingKit=Anim->bHoldingKit;
  Dance=Anim->Dance.Get();
  DanceTime=Anim->DanceTime;
  DanceWeight=Anim->DanceWeight;
  MarketRole=Anim->MarketRole;
  MarketSeconds=Anim->MarketSeconds;
  MarketPhase=Anim->MarketPhase;
  MarketLook=Anim->MarketLook;
  if(MarketRole!=INDEX_NONE && !MarketRig.Checked)
  {
   if(auto* Body=Anim->GetOwningComponent()) MarketRig.Cache(Body->GetSkeletalMeshAsset(),Anim->MarketAlignment,Anim->bMarketGloves);
  }
 }
 virtual bool Evaluate(FPoseContext& Output) override
 {
  Output.ResetToRefPose();
  // Merchants start at their imported bind pose. Neither the tavern's tray
  // animation nor its dance clock contributes to this character.
  if(MarketRole!=INDEX_NONE)
  {
   auto TakeStep=[&](FPoseContext& Target)
   {
    Sample(Target,Walk,WalkTime);
    MarketRig.Travel(Target,MarketSeconds,MarketRole,MarketPhase,MarketLook);
   };
   if(Walk && StrideWeight>=1.f) TakeStep(Output);
   else
   {
    MarketRig.Trade(Output,MarketSeconds,MarketRole,MarketLook);
    if(Walk && StrideWeight>0.f)
    {
     FPoseContext Step(this);
     Step.ResetToRefPose();
     TakeStep(Step);
     for(const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
      Blend(Output.Pose[Index],Step.Pose[Index],StrideWeight);
    }
   }
   return true;
  }
  // The first and last dance keys match the full-size carry pose.
  // During the lift use the entire clip, feet included. At contact the
  // kit replaces its barrel twin without scaling up through the floor.
  if(Props && (bAtBarrel || (Dance && DanceWeight>0.f)))
  {
   Sample(Output,Props,KitTime);
   if(bAtBarrel && !bHoldingKit && Serve)
   {
    FPoseContext Rest(this);
    Rest.ResetToRefPose();
    Sample(Rest,Serve,0.f);
    const float Amount=1.f-FMath::Clamp(KitTime/.15f,0.f,1.f);
    if(Amount>0.f)
     for(const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
      Blend(Output.Pose[Index],Rest.Pose[Index],Amount);
    const auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Cane));
    if(Index.GetInt()!=INDEX_NONE) Output.Pose[Index]=Rest.Pose[Index];
   }
   else if(Dance && DanceWeight>0.f)
   {
    if(DanceWeight>=1.f) Sample(Output,Dance,DanceTime);
    else
    {
     FPoseContext Duet(this);
     Duet.ResetToRefPose();
     Sample(Duet,Dance,DanceTime);
     for(const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
      Blend(Output.Pose[Index],Duet.Pose[Index],DanceWeight);
    }
   }
   return true;
  }
  if(!Walk || !Serve) return true;
  // Serve frame zero is the relaxed standing pose. Fade into shorter steps
  // when slowing or pivoting, instead of freezing a leg in midair.
  if(StrideWeight>=1.f) Sample(Output,Walk,WalkTime);
  else
  {
   Sample(Output,Serve,ServeTime);
   if(StrideWeight>0.f)
   {
    FPoseContext Step(this);
    Step.ResetToRefPose();
    Sample(Step,Walk,WalkTime);
    for(const FCompactPoseBoneIndex Index : Output.Pose.ForEachBoneIndex())
     Blend(Output.Pose[Index],Step.Pose[Index],StrideWeight);
   }
  }
  // Keep the cane, its gripping arm and the upper body in the same
  // pelvis-relative frame while the feet walk and climb the side stairs.
  if(Props && bHoldingKit)
  {
   FPoseContext Grip(this);
   Grip.ResetToRefPose();
   Sample(Grip,Props,KitTime);
   for(int32 MeshIndex:KitArm)
   {
    const auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
    if(Index.GetInt()!=INDEX_NONE) Output.Pose[Index]=Grip.Pose[Index];
   }
   return true;
  }
  // Only the right arm holds the tankard. Keep the left arm, shoulders and
  // hips in motion. The serve clip takes over the hand during transfer.
  if(GripWeight>0.f)
  {
   FPoseContext Held(this);
   Held.ResetToRefPose();
   Sample(Held,Serve,.17f*Serve->GetPlayLength());
   for(int32 MeshIndex:Arm)
   {
    const auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
    if(Index.GetInt()!=INDEX_NONE) Blend(Output.Pose[Index],Held.Pose[Index],GripWeight);
   }
  }
  return true;
 }
private:
 CrownPerformance::FMarketRig MarketRig;
 static void Sample(FPoseContext& Out,UAnimSequence* Clip,float Time)
 {
  FAnimationPoseData Pose(Out);
  // Preserve pelvis motion in the pose. The service controller places the actor.
  Clip->GetAnimationPose(Pose,FAnimExtractContext(double(Time),/*bExtractRootMotion=*/false,FDeltaTimeRecord(),false));
 }
 static void Blend(FTransform& Dest,const FTransform& Source,float Weight)
 {
  FTransform Result;
  Result.Blend(Dest,Source,Weight);
  Result.NormalizeRotation();
  Dest=Result;
 }
 UAnimSequence *Walk=nullptr,*Serve=nullptr,*Dance=nullptr,*Props=nullptr;
 TArray<int32> Arm,KitArm;
 int32 Cane=INDEX_NONE;
 float KitTime=0.f;
 bool bAtBarrel=false,bHoldingKit=false;
 int32 MarketRole=INDEX_NONE;
 double MarketSeconds=0.,MarketLook=0.,MarketPhase=0.;
 float DanceTime=0.f,DanceWeight=0.f;
 float WalkTime=0.f,ServeTime=0.f,StrideWeight=0.f,GripWeight=0.f;
};

FAnimInstanceProxy* UGildedCrownAnimInstance::CreateAnimInstanceProxy(){return new FCrownServiceProxy(this);}
void UGildedCrownAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCrownServiceProxy*>(Proxy);}

void UGildedCrownAnimInstance::InitializeService(UAnimSequence* WalkClip,UAnimSequence* ServeClip,const TArray<int32>& RightArm,UAnimSequence* InDance)
{
 Dance=InDance;
 Walk=WalkClip;
 Serve=ServeClip;
 Arm=RightArm;
}

void UGildedCrownAnimInstance::SetServicePose(double WalkPhase,double WalkAlpha,double ServePhase,double HoldAlpha)
{
 if(!Walk||!Serve) return;
 WalkTime=float(WalkPhase)*Walk->GetPlayLength();
 ServeTime=float(ServePhase)*Serve->GetPlayLength();
 StrideWeight=float(WalkAlpha);
 GripWeight=float(HoldAlpha);
}

void UGildedCrownAnimInstance::InitializeProps(UAnimSequence* KitClip,const TArray<int32>& GripChain,int32 CaneIndex)
{
 Props=KitClip;
 KitArm=GripChain;
 Cane=CaneIndex;
}

void UGildedCrownAnimInstance::SetShowPose(double Seconds,double Weight,double KitSeconds,bool AtBarrel,bool Holding)
{
 bAtBarrel=AtBarrel;
 bHoldingKit=Holding;
 if(Props) KitTime=float(std::clamp(KitSeconds/CrownService::PropDuration,0.,1.))*Props->GetPlayLength();
 DanceWeight=Dance?float(std::clamp(Weight,0.,1.)):0.f;
 if(DanceWeight>0.f)
  DanceTime=float(std::clamp(Seconds/CrownService::DanceDuration,0.,1.))*Dance->GetPlayLength();
}

void UGildedCrownAnimInstance::InitializeMarket(UAnimSequence* WalkClip,const FQuat& MeshToFacing,bool bGloves)
{
 Walk=WalkClip;
 MarketAlignment=MeshToFacing;
 bMarketGloves=bGloves;
}

void UGildedCrownAnimInstance::SetMarketPose(double Seconds,int32 Role,double WalkPhase,double WalkAlpha,double LookYaw)
{
 MarketRole=std::clamp(Role,0,MarketGestures::Count-1);
 MarketSeconds=Seconds;
 MarketLook=LookYaw;
 MarketPhase=WalkPhase-std::floor(WalkPhase);
 StrideWeight=Walk?float(std::clamp(WalkAlpha,0.,1.)):0.f;
 WalkTime=Walk?float(MarketPhase)*Walk->GetPlayLength():0.f;
}
