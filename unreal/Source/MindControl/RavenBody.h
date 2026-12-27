#pragma once
#include "CoreMinimal.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"

namespace RavenFair
{
// Import can leave the upright axis on a parent joint. Compute placement from
// component space, before applying any yaw, and never scale by a prone Z depth.
struct FBodyFit
{
 FQuat Align=FQuat::Identity;
 FVector Sole=FVector::ZeroVector;
 double Scale=1.;
 void Measure(const USkeletalMesh* Mesh,double Target,double FallbackYaw=0.)
 {
  const auto& Ref=Mesh->GetRefSkeleton();
  auto Pose=Ref.GetRefBonePose();
  FVector Head=FVector::ZeroVector,Feet=FVector::ZeroVector,Toes=FVector::ZeroVector;
  int32 Ankles=0,Balls=0;
  for(int32 I=0;I<Pose.Num();++I)
  {
   const int32 ParentIndex=Ref.GetParentIndex(I);
   if(ParentIndex!=INDEX_NONE) Pose[I]=Pose[I]*Pose[ParentIndex];
   const FString Name=Ref.GetBoneName(I).ToString().ToLower().Replace(TEXT("_"),TEXT("")).Replace(TEXT("."),TEXT("")).Replace(TEXT("-"),TEXT(""));
   const FVector P=Pose[I].GetTranslation();
   if(Name.EndsWith(TEXT("head"))) Head=P;
   if(Name.EndsWith(TEXT("footl")) || Name.EndsWith(TEXT("footr"))) {Feet+=P;++Ankles;}
   if(Name.EndsWith(TEXT("toel")) || Name.EndsWith(TEXT("toer")) ||
      Name.EndsWith(TEXT("balll")) || Name.EndsWith(TEXT("ballr"))) {Toes+=P;++Balls;}
  }
  const auto B=Mesh->GetBounds();
  if(Ankles) Feet/=double(Ankles);
  FVector HeightAxis=Ankles && !Head.IsNearlyZero()?Head-Feet:B.BoxExtent;
  // Preserve natural lean. Only undo an actual axis swap or flip.
  const FVector Abs=HeightAxis.GetAbs();
  FVector Up=Abs.Z>=Abs.X && Abs.Z>=Abs.Y?FVector::UpVector:
       Abs.X>=Abs.Y?FVector::ForwardVector:FVector::RightVector;
  if(FVector::DotProduct(HeightAxis,Up)<0.) Up=-Up;
  const FQuat Upright=FQuat::FindBetweenNormals(Up,FVector::UpVector);
  const FVector Forward=Ankles && Balls?Upright.RotateVector(Toes/double(Balls)-Feet):FVector::ZeroVector;
  Align=FRotator(0,Forward.SizeSquared2D()>1.e-8?-Forward.Rotation().Yaw:FallbackYaw,0).Quaternion()*Upright;
  const double Half=FVector::DotProduct(B.BoxExtent,Up.GetAbs());
  const double Height=FMath::Max(B.BoxExtent.GetMax()*2.,.001);
  Scale=FMath::Clamp(Target,160.,184.)/Height;
  Sole=Ankles?Align.RotateVector(Feet):FVector::ZeroVector;
  Sole.Z=FVector::DotProduct(B.Origin,Up)-Half;
  Sole*=Scale;
 }
};
}
