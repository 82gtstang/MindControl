#include "CryptHeroAnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

class FCryptHeroAnimProxy final : public FAnimInstanceProxy
{
public:
 explicit FCryptHeroAnimProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance){}
 virtual void PreUpdate(UAnimInstance* Instance,float DeltaSeconds) override
 {
  FAnimInstanceProxy::PreUpdate(Instance,DeltaSeconds);
  const auto* Anim=CastChecked<UCryptHeroAnimInstance>(Instance);
  Current=Anim->Current.Get(); Previous=Anim->Previous.Get();
  CurrentTime=Anim->CurrentTime; PreviousTime=Anim->PreviousTime;
  CurrentGait=Anim->CurrentGait.Get(); PreviousGait=Anim->PreviousGait.Get();
  CurrentGaitWeight=Anim->CurrentGaitWeight; PreviousGaitWeight=Anim->PreviousGaitWeight;
  const float T=Anim->BlendDuration>0.f?FMath::Clamp(Anim->BlendElapsed/Anim->BlendDuration,0.f,1.f):1.f;
  Alpha=T*T*(3.f-2.f*T);
 }
 virtual bool Evaluate(FPoseContext& Output) override
 {
  Output.ResetToRefPose();
  if(!Current) return true;
  SampleGait(Output,Current,CurrentTime,CurrentGait,CurrentGaitWeight);
  if(Previous && Previous->GetSkeleton()==Current->GetSkeleton() && Alpha<1.f)
  {
   FPoseContext Old(this);
   Old.ResetToRefPose();
   SampleGait(Old,Previous,PreviousTime,PreviousGait,PreviousGaitWeight);
   // UE 5.7 does not provide the newer in-place AnimationRuntime helper.
   // Crossfade local bone transforms with the existing eased weight.
   for (const FCompactPoseBoneIndex BoneIndex : Output.Pose.ForEachBoneIndex())
   {
    FTransform Blended;
    Blended.Blend(Old.Pose[BoneIndex],Output.Pose[BoneIndex],Alpha);
    Blended.NormalizeRotation();
    Output.Pose[BoneIndex]=Blended;
   }
   // Keep the current clip's animation curves and custom attributes.
  }
  return true;
 }
private:
 void SampleGait(FPoseContext& Out,UAnimSequence* Base,float Time,UAnimSequence* Gait,float Weight)
 {
  FAnimationPoseData Pose(Out);
  Base->GetAnimationPose(Pose,FAnimExtractContext(double(Time),false,FDeltaTimeRecord(),false));
  if(!Gait || Weight<=KINDA_SMALL_NUMBER || Gait->GetSkeleton()!=Base->GetSkeleton()) return;
  FPoseContext Other(this);
  Other.ResetToRefPose();
  FAnimationPoseData OtherPose(Other);
  const float Phase=Time/FMath::Max(.01f,Base->GetPlayLength());
  Gait->GetAnimationPose(OtherPose,FAnimExtractContext(double(Phase*Gait->GetPlayLength()),false,FDeltaTimeRecord(),false));
  for(const FCompactPoseBoneIndex BoneIndex : Out.Pose.ForEachBoneIndex())
  {
   FTransform Blended;
   Blended.Blend(Out.Pose[BoneIndex],Other.Pose[BoneIndex],Weight);
   Blended.NormalizeRotation();
   Out.Pose[BoneIndex]=Blended;
  }
 }
 UAnimSequence* CurrentGait=nullptr;
 UAnimSequence* PreviousGait=nullptr;
 float CurrentGaitWeight=0.f,PreviousGaitWeight=0.f;
 UAnimSequence* Current=nullptr;
 UAnimSequence* Previous=nullptr;
 float CurrentTime=0.f,PreviousTime=0.f,Alpha=1.f;
};

FAnimInstanceProxy* UCryptHeroAnimInstance::CreateAnimInstanceProxy(){return new FCryptHeroAnimProxy(this);}
void UCryptHeroAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy){delete static_cast<FCryptHeroAnimProxy*>(Proxy);}

void UCryptHeroAnimInstance::SetClip(UAnimSequence* Clip,bool bLoop,float Position,float BlendSeconds)
{
 if(!Clip) return;
 Previous=Current; PreviousTime=CurrentTime; PreviousRate=CurrentRate; bPreviousLoop=bCurrentLoop;
 PreviousGait=CurrentGait; PreviousGaitWeight=CurrentGaitWeight;
 CurrentGait=nullptr; CurrentGaitWeight=0.f;
 Current=Clip; CurrentTime=FMath::Clamp(Position,0.f,Clip->GetPlayLength());
 CurrentRate=1.f; bCurrentLoop=bLoop;
 BlendElapsed=0.f; BlendDuration=Previous?FMath::Max(0.f,BlendSeconds):0.f;
 if(BlendDuration<=0.f){Previous=nullptr;PreviousGait=nullptr;}
}
void UCryptHeroAnimInstance::SetGaitBlend(UAnimSequence* Clip,float Weight)
{
 CurrentGait=Clip; CurrentGaitWeight=FMath::Clamp(Weight,0.f,1.f);
}
void UCryptHeroAnimInstance::Advance(float DeltaSeconds)
{
 const auto Step=[DeltaSeconds](UAnimSequence* Clip,float& Position,float Rate,bool bLoop)
 {
  if(!Clip) return;
  const float Length=Clip->GetPlayLength();
  if(Length<=KINDA_SMALL_NUMBER){Position=0.f;return;}
  Position+=FMath::Max(0.f,DeltaSeconds)*Rate;
  Position=bLoop?FMath::Fmod(Position,Length):FMath::Clamp(Position,0.f,Length);
 };
 Step(Current.Get(),CurrentTime,CurrentRate,bCurrentLoop);
 Step(Previous.Get(),PreviousTime,PreviousRate,bPreviousLoop);
 BlendElapsed+=FMath::Max(0.f,DeltaSeconds);
 if(BlendElapsed>=BlendDuration){Previous=nullptr;PreviousGait=nullptr;}
}
