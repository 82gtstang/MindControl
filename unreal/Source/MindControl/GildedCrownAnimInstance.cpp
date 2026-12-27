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
 // The approved Serve_Drinks opening pose is the bind pose on both rigs.
 // Cache the imported bind frames on the game thread. Component-space angles
 // then work across the glTF axis conversion without guessing local bone rolls.
 struct FCrownDuet
 {
  struct FJoint
  {
   int32 Index=INDEX_NONE;
   FVector Bind=FVector::ZeroVector;
   FTransform Parent=FTransform::Identity;
  };
  struct FLimb { FJoint Shoulder,Elbow,Wrist,Hip,Knee,Ankle,Toe; };
  FJoint Hips,Waist,Chest,Neck,Head;
  FLimb LegsAndArms[2];
  FVector Forward=FVector::ForwardVector,Right=FVector::RightVector;
  bool Ready=false,Checked=false;

  void Cache(const USkeletalMesh* Mesh)
  {
   if(!Mesh) return;
   Checked=true;
   const auto& Ref=Mesh->GetRefSkeleton();
   auto Frames=Ref.GetRefBonePose();
   for(int32 I=0;I<Frames.Num();++I)
   {
    const int32 P=Ref.GetParentIndex(I);
    if(P!=INDEX_NONE) Frames[I]=Frames[I]*Frames[P];
   }
   bool Complete=true;
   auto Read=[&](const FString& Name,bool bOptional=false)
   {
    FJoint Joint;
    for(int32 I=0;I<Frames.Num();++I)
    {
     const auto Key=Ref.GetBoneName(I).ToString().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT("")).Replace(TEXT("-"),TEXT(""));
     if(!Key.EndsWith(Name)) continue;
     Joint.Index=I;
     Joint.Bind=Frames[I].GetTranslation();
     const int32 P=Ref.GetParentIndex(I);
     if(P!=INDEX_NONE) Joint.Parent=Frames[P];
     return Joint;
    }
    if(!bOptional) Complete=false;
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
    Limb.Toe=Read(FString(TEXT("Toe"))+Suffix,true);
   }
   const auto& L=LegsAndArms[0];
   const auto& R=LegsAndArms[1];
   Forward=((L.Toe.Bind-L.Ankle.Bind)+(R.Toe.Bind-R.Ankle.Bind)).GetSafeNormal2D();
   Right=(R.Hip.Bind-L.Hip.Bind).GetSafeNormal2D();
   // Interchange can prune unweighted end joints on enclosed riding boots.
   if(L.Toe.Index==INDEX_NONE || R.Toe.Index==INDEX_NONE)
    Forward=FVector::CrossProduct(Right,FVector::UpVector).GetSafeNormal2D();
   Ready=Complete && !Forward.IsNearlyZero() && !Right.IsNearlyZero();
   if(!Ready) UE_LOG(LogTemp,Warning,TEXT("Pub dance requires the approved barmaid bind pose on %s"),*Mesh->GetName());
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
   const FVector Up=FVector::UpVector;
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
    const double Side=I==0?-1.:1.;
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
    // The bind hand slopes outward. First centre it, then articulate the palm
    // independently of the elbow so a carried object stays upright.
    const FQuat Hand=FQuat(Up,-Side*Action.inward)*FQuat(Right,-Action.pitch)*
                     FQuat(Forward,-Side*(.42+Action.roll));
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
   const FVector Up=FVector::UpVector;
   Add(Waist,FQuat(Right,Flow.lean)*FQuat(Up,.46*Flow.twist));
   Add(Chest,FQuat(Forward,Flow.tilt)*FQuat(Up,.54*Flow.twist));
   Add(Neck,FQuat(Up,.38*Flow.yaw)*FQuat(Right,.32*Flow.chin));
   Add(Head,FQuat(Up,.62*Flow.yaw)*FQuat(Right,.68*Flow.chin-.77*Flow.lean)*FQuat(Forward,-.82*Flow.tilt));
   for(int32 I=0;I<2;++I)
   {
    const auto& Arm=LegsAndArms[I];
    const double Side=I==0?-1.:1.;
    Add(Arm.Shoulder,FQuat(Right,Side*Flow.swing-.46*Flow.elbow));
    Add(Arm.Elbow,FQuat(Right,Flow.elbow));
    Add(Arm.Wrist,FQuat(Right,Side*Flow.wrist-.18*Flow.elbow));
   }
  }

  void Perform(FPoseContext& Output,double Seconds,double Weight,bool bEast) const
  {
   if(!Ready || Weight<=0.) return;
   const FVector Up=FVector::UpVector;
   auto Bone=[&](const FJoint& Joint)->FTransform*
   {
    const auto Index=Output.Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Joint.Index));
    return Index.GetInt()==INDEX_NONE?nullptr:&Output.Pose[Index];
   };
   auto Rotate=[&](const FJoint& Joint,const FQuat& Delta,bool bSolved=false)
   {
    if(auto* Pose=Bone(Joint))
    {
     const FQuat Basis=Joint.Parent.GetRotation();
     const FQuat Local=Basis.Inverse()*Delta*Basis;
     Pose->SetRotation(((bSolved ? Local : FQuat::Slerp(FQuat::Identity,Local,Weight))*Pose->GetRotation()).GetNormalized());
    }
   };

   // Mirrored 4/4 figures. One beat per step, one pair of steps per second.
   const double T=std::clamp(Seconds,0.,16.);
   const double Partner=bEast?-1.:1.;
   const double Beat=std::floor(T*2.);
   const double Lead=std::fmod(Beat,2.)<1.?Partner:-Partner;
   const double U=std::clamp((T-.5*Beat-.055)/.39,0.,1.);
   const double Arc=std::sin(UE_DOUBLE_PI*U);
   const double Lift=Arc*Arc;
   const double Phase=T*2.*UE_DOUBLE_PI;
   const double Sway=-Partner*std::sin(Phase);
   auto BowAt=[T](double Centre)
   {
    const double X=std::clamp((T-Centre)/.85,-1.,1.);
    return .5+.5*std::cos(UE_DOUBLE_PI*X);
   };
   const double Bow=.65*BowAt(1.15)+BowAt(14.85);
   const double Height=Hips.Bind.Z-LegsAndArms[0].Ankle.Bind.Z;
   const FVector Shift=Weight*Height*(Right*(.034*Sway)+Forward*(.010*std::sin(Phase*.5)-.018*Bow)
                             -Up*(.014+.013*(1.-Lift)+.04*Bow));
   if(auto* Pose=Bone(Hips)) Pose->AddToTranslation(Hips.Parent.InverseTransformVector(Shift));

   const double Phrase=Phase*.25+(bEast?-.12:.10);
   const double Sweep=Partner*std::sin(Phase*.5-.3);
   Rotate(Waist,FQuat(Forward,-.06*Sway)*FQuat(Right,.17*Bow)*FQuat(Up,.08*Sweep));
   Rotate(Chest,FQuat(Right,.11*Bow-.04)*FQuat(Up,.09*Sweep));
   Rotate(Neck,FQuat(Forward,.04*Sway)*FQuat(Right,.11*Bow));
   Rotate(Head,FQuat(Up,Partner*(.10+.09*std::cos(Phrase))-.16*Sweep)*FQuat(Right,.035*std::sin(Phase-.5)));

   for(int32 I=0;I<2;++I)
   {
    const auto& Limb=LegsAndArms[I];
    const double Side=I==0?-1.:1.;
    // Offer one hand, fan out the other, then gather both at the curtsy.
    const double Offer=.5+.5*Side*Partner*std::sin(Phrase-.45);
    const double Open=.5+.5*std::sin(Phase*.125+.7);
    const double Spread=.10+.34*Open+.20*Offer+.075*Side*Sway-.08*Bow;
    const double Reach=.06+.35*Offer-.13*Bow+.065*Side*Sweep;
    Rotate(Limb.Shoulder,FQuat(Forward,Side*Spread)*FQuat(Right,-Reach));
    Rotate(Limb.Elbow,FQuat(Right,-.30-.92*Offer+.13*Side*Sway+.24*Bow));
    Rotate(Limb.Wrist,FQuat(Forward,-Side*.17)*FQuat(Right,.21*std::cos(Phase*.5-.7)));

    // Target the landing in stage space. The stance foot retains that exact
    // position and heading through the partner turn until its next pickup.
    const bool Swing=Side==Lead;
    auto Yaw=[&](double B){return B<=.5||B>=31.5 ? 0. : CrownService::danceYaw(B*.5,bEast);};
    const double Earlier=Swing?Beat-.5:Beat+.5;
    const double Later=Swing?Beat+1.5:Earlier;
    const double Step=CrownService::smooth(U);
    const double Bearing=Yaw(Earlier)+(Yaw(Later)-Yaw(Earlier))*Step;
    const FQuat Plant(Up,(Bearing-CrownService::danceYaw(T,bEast))*UE_DOUBLE_PI/180.);
    const double Tap=Swing?Lift*Weight:0.;
    const FVector Goal=Plant.RotateVector(Limb.Ankle.Bind)+
     Height*Tap*(Forward*(.09+.055*std::cos(Phase*.25))+Right*(Side*.04)+Up*.082);
    const FVector Span=Goal-(Limb.Hip.Bind+Shift);
    const FVector Thigh=Limb.Knee.Bind-Limb.Hip.Bind;
    const FVector Shin=Limb.Ankle.Bind-Limb.Knee.Bind;
    const double A=Thigh.Size(),B=Shin.Size();
    if(A<=1.e-4 || B<=1.e-4 || Span.IsNearlyZero()) continue;
    // Analytic two-link IK, knee pointed along the approaching foot.
    const double D=std::clamp(Span.Size(),FMath::Abs(A-B)+1.e-6,A+B);
    const double Along=(A*A-B*B+D*D)/(2.*D);
    const FVector Axis=Span.GetSafeNormal();
    // Blend the goals before solving. A post-solve blend at the opening
    // and closing beats would draw the loaded foot across the stage.
    const FVector Neutral=(Limb.Ankle.Bind-Limb.Hip.Bind).GetSafeNormal();
    const FVector RestPole=(Thigh-Neutral*FVector::DotProduct(Thigh,Neutral)).GetSafeNormal();
    const FVector Pole=RestPole*(1.-Weight)+Plant.RotateVector(Forward)*Weight;
    const FVector Bend=(Pole-Axis*FVector::DotProduct(Pole,Axis)).GetSafeNormal();
    const FVector Knee=Axis*Along+Bend*std::sqrt(std::max(0.,A*A-Along*Along));
    const FQuat Upper=FQuat::FindBetweenNormals(Thigh/A,Knee.GetSafeNormal());
    const FQuat Lower=FQuat::FindBetweenNormals(Shin/B,(Axis*D-Knee).GetSafeNormal());
    Rotate(Limb.Hip,Upper,true);
    Rotate(Limb.Knee,Upper.Inverse()*Lower,true);
    Rotate(Limb.Ankle,Lower.Inverse()*Plant*FQuat(Right,.13*Tap),true);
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
  DanceSeconds=Anim->DanceSeconds;
  DanceWeight=Anim->DanceWeight;
  East=Anim->East;
  MarketRole=Anim->MarketRole;
  MarketSeconds=Anim->MarketSeconds;
  MarketPhase=Anim->MarketPhase;
  MarketLook=Anim->MarketLook;
  if((DanceWeight>0. || MarketRole!=INDEX_NONE) && !Duet.Checked)
  {
   if(auto* Body=Anim->GetOwningComponent()) Duet.Cache(Body->GetSkeletalMeshAsset());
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
    Duet.Travel(Target,MarketSeconds,MarketRole,MarketPhase,MarketLook);
   };
   if(Walk && StrideWeight>=1.f) TakeStep(Output);
   else
   {
    Duet.Trade(Output,MarketSeconds,MarketRole,MarketLook);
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
  Duet.Perform(Output,DanceSeconds,DanceWeight,East);
  return true;
 }
private:
 CrownPerformance::FCrownDuet Duet;
 static void Sample(FPoseContext& Out,UAnimSequence* Clip,float Time)
 {
  FAnimationPoseData Pose(Out);
  Clip->GetAnimationPose(Pose,FAnimExtractContext(double(Time),false,FDeltaTimeRecord(),false));
 }
 static void Blend(FTransform& Dest,const FTransform& Source,float Weight)
 {
  FTransform Result;
  Result.Blend(Dest,Source,Weight);
  Result.NormalizeRotation();
  Dest=Result;
 }
 UAnimSequence *Walk=nullptr,*Serve=nullptr;
 TArray<int32> Arm;
 int32 MarketRole=INDEX_NONE;
 double MarketSeconds=0.,MarketLook=0.,MarketPhase=0.;
 double DanceSeconds=0.,DanceWeight=0.;
 bool East=false;
 float WalkTime=0.f,ServeTime=0.f,StrideWeight=0.f,GripWeight=0.f;
};

FAnimInstanceProxy* UGildedCrownAnimInstance::CreateAnimInstanceProxy(){return new FCrownServiceProxy(this);}
void UGildedCrownAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCrownServiceProxy*>(Proxy);}

void UGildedCrownAnimInstance::InitializeService(UAnimSequence* WalkClip,UAnimSequence* ServeClip,const TArray<int32>& RightArm)
{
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

void UGildedCrownAnimInstance::SetDancePose(double Seconds,double Weight,bool bEast)
{
 DanceSeconds=Seconds;
 DanceWeight=std::clamp(Weight,0.,1.);
 East=bEast;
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
