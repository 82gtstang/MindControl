#include "CryptHeroAnimInstance.h"
#include "CryptHero.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "Components/SkeletalMeshComponent.h"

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
  // Read the pawn and mesh on the game thread only. Evaluate can run on a worker.
  LadderWeight=0.f;
  const auto* Hero=Cast<ACryptHero>(Instance->TryGetPawnOwner());
  bRiding=Hero && Hero->IsRiding() && Hero->GetMesh();
  if(Hero && (bRiding || Hero->IsClimbingStern()) && Hero->GetMesh())
  {
   const auto* Mesh=Hero->GetMesh();
   MeshToHero=Mesh->GetRelativeTransform();
   const auto TipIndex=[Mesh](FName Ocean,FName Legacy,FName Mixamo)
   {
    int32 Found=Mesh->GetBoneIndex(Ocean);
    if(Found==INDEX_NONE)Found=Mesh->GetBoneIndex(Legacy);
    return Found==INDEX_NONE?Mesh->GetBoneIndex(Mixamo):Found;
   };
   Hands[0]=TipIndex(TEXT("hand_L"),TEXT("LeftHand"),TEXT("mixamorig:LeftHand"));
   Hands[1]=TipIndex(TEXT("hand_R"),TEXT("RightHand"),TEXT("mixamorig:RightHand"));
   Boots[0]=TipIndex(TEXT("foot_L"),TEXT("LeftFoot"),TEXT("mixamorig:LeftFoot"));
   Boots[1]=TipIndex(TEXT("foot_R"),TEXT("RightFoot"),TEXT("mixamorig:RightFoot"));
   if(bRiding)
   {
    Saddle=Hero->RiderSeat();
    Lean=.045+.15*FMath::Clamp(Hero->GetVelocity().Size2D()/1150.,0.,1.);
    Pelvis=TipIndex(TEXT("pelvis"),TEXT("Hips"),TEXT("mixamorig:Hips"));
    Spine=TipIndex(TEXT("spine"),TEXT("Spine"),TEXT("mixamorig:Spine"));
    Head=TipIndex(TEXT("head"),TEXT("Head"),TEXT("mixamorig:Head"));
    Hips[0]=TipIndex(TEXT("thigh_L"),TEXT("LeftUpLeg"),TEXT("mixamorig:LeftUpLeg"));
    Hips[1]=TipIndex(TEXT("thigh_R"),TEXT("RightUpLeg"),TEXT("mixamorig:RightUpLeg"));
   }
   else
   {
    LadderWeight=FMath::Clamp(float(Hero->SternClimbWeight()),0.f,1.f);
    LadderPhase=Hero->SternClimbPhase();
   }
  }
 }
 virtual bool Evaluate(FPoseContext& Output) override
 {
  Output.ResetToRefPose();
  if(!Current) return true;
  if(bRiding)
  {
   // Keep the breathing, hair and head movement of Ocean_Idle, without
   // carrying a walk/run blend through the first strides on horseback.
   SampleGait(Output,Current,CurrentTime,nullptr,0.f);
   Ride(Output.Pose);
   return true;
  }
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
  if(LadderWeight>KINDA_SMALL_NUMBER)
  {
   for(int32 Side=0;Side<2;++Side)
   {
    ReachRung(Output.Pose,Hands[Side],Side,true);
    ReachRung(Output.Pose,Boots[Side],Side,false);
   }
  }
  return true;
 }
private:
 FTransform ParentFrame(const FCompactPose& Pose,FCompactPoseBoneIndex Bone) const
 {
  const auto& Bones=Pose.GetBoneContainer();
  FTransform Parent=FTransform::Identity;
  for(auto I=Bones.GetParentBoneIndex(Bone);I.GetInt()!=INDEX_NONE;I=Bones.GetParentBoneIndex(I))
   Parent=Parent*Pose[I];
  return Parent*MeshToHero;
 }

 void Ride(FCompactPose& Pose) const
 {
  if(Pelvis==INDEX_NONE || Hips[0]==INDEX_NONE || Hips[1]==INDEX_NONE || Saddle.ContainsNaN())return;
  const auto& Bones=Pose.GetBoneContainer();
  const auto Center=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Pelvis));
  const auto Left=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Hips[0]));
  const auto Right=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Hips[1]));
  if(Center.GetInt()==INDEX_NONE || Left.GetInt()==INDEX_NONE || Right.GetInt()==INDEX_NONE)return;
  // Pin the midpoint of Ocean's hip joints instead of assuming the
  // pelvis origin is at seat height. Keep the root, scale and leg lengths.
  const auto Base=ParentFrame(Pose,Center);
  const FVector HipsAt=((Pose[Left]*ParentFrame(Pose,Left)).GetLocation()+
                        (Pose[Right]*ParentFrame(Pose,Right)).GetLocation())*.5;
  Pose[Center].AddToTranslation(Base.InverseTransformVector(Saddle+FVector(0.,0.,9.)-HipsAt));

  // Move the rider over the withers with speed, keeping the gaze level.
  const auto Tilt=[&](int32 MeshIndex,double Amount)
  {
   if(MeshIndex==INDEX_NONE)return;
   const auto Bone=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
   if(Bone.GetInt()==INDEX_NONE)return;
   const auto Basis=ParentFrame(Pose,Bone).GetRotation();
   const FQuat Pitch=FQuat::FindBetweenNormals(FVector::UpVector,FVector(Amount,0.,1.).GetSafeNormal());
   Pose[Bone].SetRotation((Basis.Inverse()*Pitch*Basis*Pose[Bone].GetRotation()).GetNormalized());
  };
  Tilt(Spine,Lean);
  Tilt(Head,-.85*Lean);

  for(int32 Side=0;Side<2;++Side)
  {
   // The bridle ends 4 cm ahead of each wrist. The ball of the boot
   // rests 8 cm ahead and 10 cm below its ankle on the stirrup iron.
   ReachContact(Pose,Hands[Side],true,FVector(32.,11.,31.),FVector(-.40,.50,-1.),1.);
   ReachContact(Pose,Boots[Side],false,FVector(-5.,43.,-54.),FVector(1.,1.,0.),1.);
  }
 }

 void ReachRung(FCompactPose& Pose,int32 TipIndex,int32 Side,bool bHand) const
 {
  // Phase is signed height from the highest rung, in half-cycles. Hold each
  // contact for one rung, then swing to the next free one. No time integration
  // here: pausing or reversing the climb preserves the same planted contacts.
  const double Rungs=LadderPhase/PI;
  const double Offset=Rungs+(bHand?Side:1-Side);
  const double T=Offset-2.*FMath::FloorToInt(Offset*.5);
  const double Swing=FMath::Max(0.,T-1.);
  const double Travel=T-2.*Swing*Swing*(3.-2.*Swing);
  const double Pull=FMath::Square(FMath::Sin(PI*Swing));
  const double Sign=Side?1.:-1.;
  // Hands hook just below the rung, boot soles rest just above it. Release
  // the hand-over-hand pose at the last rung as the torso clears the stern.
  const double Height=bHand?FMath::Min(3.-Travel,-Rungs)*30.-5.:(-2.-Travel)*30.+9.;
  const double Weight=LadderWeight*(bHand?FMath::Clamp((1.-Rungs)/2.,0.,1.):1.);
  if(Weight<=KINDA_SMALL_NUMBER)return;
  const FVector Target(bHand?41.-10.*Pull:30.-8.*Pull,Sign*(bHand?21.:11.),Height);
  const FVector Pole=bHand?FVector(-.35,Sign*.65,-1.):FVector(1.,Sign*.35,0.);
  ReachContact(Pose,TipIndex,bHand,Target,Pole,Weight);
 }

 // The Ocean rig has two direct joints above each hand and boot.
 // Work in pawn space so the imported mesh's yaw, scale and offset are included.
 void ReachContact(FCompactPose& Pose,int32 TipIndex,bool bHand,FVector Target,FVector Pole,double Weight) const
 {
  if(TipIndex==INDEX_NONE)return;
  const auto& Bones=Pose.GetBoneContainer();
  const auto Tip=Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(TipIndex));
  if(Tip.GetInt()==INDEX_NONE)return; // lower LOD stripped this chain
  const auto Mid=Bones.GetParentBoneIndex(Tip);
  if(Mid.GetInt()==INDEX_NONE)return;
  const auto Start=Bones.GetParentBoneIndex(Mid);
  if(Start.GetInt()==INDEX_NONE)return;
  const FTransform Parent=ParentFrame(Pose,Start);
  const FTransform A=Pose[Start]*Parent,B=Pose[Mid]*A,C=Pose[Tip]*B;
  const FVector Upper=B.GetLocation()-A.GetLocation(),Lower=C.GetLocation()-B.GetLocation();
  const double L1=Upper.Size(),L2=Lower.Size();
  if(FMath::Min(L1,L2)<1.)return;

  // Imported axes may swap which side a named limb occupies. Derive
  // the outward direction from its actual shoulder/hip in pawn space.
  const double Out=A.GetLocation().Y<Saddle.Y?-1.:1.;
  if(bRiding)
  {
   Target.Y*=Out;
   Target+=Saddle;
   Pole.Y*=Out;
  }
  const FVector Delta=Target-A.GetLocation();
  const FVector Direction=Delta.GetSafeNormal();
  const FVector Bend=(Pole-Direction*FVector::DotProduct(Pole,Direction)).GetSafeNormal();
  if(Direction.IsNearlyZero() || Bend.IsNearlyZero())return;
  // Solve the joint triangle without stretching the bones. Elbows trail the
  // grip and knees lead the ankle. Preserve the wrist pose and level the boot.
  const double Distance=FMath::Clamp(Delta.Size(),FMath::Abs(L1-L2)+.1,L1+L2-.1);
  const double Along=(L1*L1-L2*L2+Distance*Distance)/(2.*Distance);
  const FVector Top=Direction*Along+Bend*FMath::Sqrt(FMath::Max(0.,L1*L1-Along*Along));
  const FVector Bottom=Direction*Distance-Top;
  const FQuat TopQ=FQuat::FindBetweenNormals(Upper.GetSafeNormal(),Top.GetSafeNormal())*A.GetRotation();
  const FQuat BottomQ=FQuat::FindBetweenNormals(Lower.GetSafeNormal(),Bottom.GetSafeNormal())*B.GetRotation();
  const auto BlendBone=[&](FCompactPoseBoneIndex Index,const FQuat& Rotation)
  {
   Pose[Index].SetRotation(FQuat::Slerp(Pose[Index].GetRotation(),Rotation,double(Weight)).GetNormalized());
  };
  BlendBone(Start,Parent.GetRotation().Inverse()*TopQ);
  BlendBone(Mid,TopQ.Inverse()*BottomQ);
  if(!bHand)
  {
   // Keep the boot's idle orientation in pawn space. The heels sit
   // below the toes, which turn out slightly away from the flanks.
   const FQuat Sole=bRiding?FQuat::FindBetweenNormals(FVector::ForwardVector,
    FVector(1.,Out*.16,.10).GetSafeNormal()):FQuat::Identity;
   BlendBone(Tip,BottomQ.Inverse()*Sole*C.GetRotation());
  }
 }
 bool bRiding=false;
 int32 Pelvis=INDEX_NONE,Spine=INDEX_NONE,Head=INDEX_NONE,Hips[2]={INDEX_NONE,INDEX_NONE};
 FVector Saddle=FVector::ZeroVector;
 double Lean=0.;
 int32 Hands[2]={INDEX_NONE,INDEX_NONE},Boots[2]={INDEX_NONE,INDEX_NONE};
 float LadderWeight=0.f;
 double LadderPhase=0.;
 FTransform MeshToHero=FTransform::Identity;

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
