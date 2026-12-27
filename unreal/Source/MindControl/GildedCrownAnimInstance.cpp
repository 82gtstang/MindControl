#include "GildedCrownAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "BoneContainer.h"

class FCrownServiceProxy final : public FAnimInstanceProxy
{
public:
 explicit FCrownServiceProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance){}
 virtual void PreUpdate(UAnimInstance* Instance,float DeltaSeconds) override
 {
  FAnimInstanceProxy::PreUpdate(Instance,DeltaSeconds);
  const auto* Anim=CastChecked<UGildedCrownAnimInstance>(Instance);
  Walk=Anim->Walk.Get();
  Serve=Anim->Serve.Get();
  Arm=Anim->Arm;
  WalkTime=Anim->WalkTime;
  ServeTime=Anim->ServeTime;
  StrideWeight=Anim->StrideWeight;
  GripWeight=Anim->GripWeight;
 }
 virtual bool Evaluate(FPoseContext& Output) override
 {
  Output.ResetToRefPose();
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
  return true;
 }
private:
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
