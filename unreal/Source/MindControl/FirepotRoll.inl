// PassageBlast.cpp includes this before FirepotEffects.inl. Positions and
// velocities are in world centimetres. The mesh pivot is at its lower pole.
struct FFirepotRoll
{
 bool bLaunched=false;
 FVector ShellCenter() const {return Center;}

 void Launch(ACharacter* User,UProceduralMeshComponent* Mesh)
 {
  bLaunched=false;
  if(!User || !Mesh || !Mesh->GetWorld())return;
  Query=FCollisionQueryParams(SCENE_QUERY_STAT(FirepotThrow),false,User);
  Query.AddIgnoredActor(Mesh->GetOwner());
  const FRotator Aim=User->GetControlRotation().GetNormalized();
  Pose=FRotator(0.,Aim.Yaw,0.).Quaternion();
  const FVector Ahead=Pose.RotateVector(FVector::ForwardVector);
  const FVector Start=User->GetActorLocation()+FVector(0.,0.,28.);
  const FVector End=Start+Ahead*62.;
  FHitResult Hit;
  Center=End;
  // Sweep outward from inside the thrower's capsule. A wall at arm's
  // length shortens the release, it never spawns the shell behind it.
  if(Mesh->GetWorld()->SweepSingleByChannel(Hit,Start,End,FQuat::Identity,
     ECC_Visibility,FCollisionShape::MakeSphere(15.4f),Query))
  {
   if(Hit.bStartPenetrating || Hit.Time*62.<12.)return;
   Center=Start+Ahead*(62.*Hit.Time-.25);
  }
  Velocity=Ahead*295.+FVector(0.,0.,180.+3.*FMath::Clamp(double(Aim.Pitch),-35.,40.));
  Spin=Pose.RotateVector(FVector::RightVector)*6.2;
  Ground=FVector::UpVector;
  Elapsed=0.;
  bRolling=false;
  bLaunched=true;
  Display(Mesh);
 }

 void Move(UProceduralMeshComponent* Mesh,double Age)
 {
  if(!bLaunched || !Mesh || !Mesh->GetWorld())return;
  const double Until=FMath::Clamp(Age,0.,PassagePlan::FuseSeconds);
  // Integrate the actual game clock, including a late final timer callback.
  while(Elapsed<Until)
  {
   const double Next=FMath::Min(Until,Elapsed+1./90.);
   Step(Mesh->GetWorld(),Next-Elapsed);
   Elapsed=Next;
  }
  Display(Mesh);
 }

private:
 FVector Center=FVector::ZeroVector,Velocity=FVector::ZeroVector;
 FVector Spin=FVector::ZeroVector,Ground=FVector::UpVector;
 FQuat Pose=FQuat::Identity;
 FCollisionQueryParams Query;
 double Elapsed=0.;
 bool bRolling=false;
 static constexpr double Skin=.34;

 void Display(UProceduralMeshComponent* Mesh) const
 {
  Mesh->SetWorldLocationAndRotation(Center-Pose.RotateVector(FVector(0.,0.,15.)),Pose);
 }

 // Exact distance from the centre to a supporting plane for a 12x12x15
 // ellipsoid. The contact point rises and falls as it tumbles end over end.
 static double Radius(const FQuat& Q,const FVector& Normal)
 {
  const double C=FVector::DotProduct(Q.RotateVector(FVector::UpVector),Normal);
  return FMath::Sqrt(144.+81.*C*C);
 }

 // A stack of meridian-tangent spheres fits the oval at pole, shoulder and
 // belly. Sweeping each centre also tests the rotating ends against scenery.
 bool Sweep(UWorld* World,const FVector& End,const FQuat& EndPose,FHitResult& First) const
 {
  const FVector A=Pose.RotateVector(FVector::UpVector);
  const FVector B=EndPose.RotateVector(FVector::UpVector);
  bool bFound=false;
  for(int32 I=-3;I<=3;++I)
  {
   const double Z=I*5.;
   const double Offset=.36*Z;
   const float R=float(12.*FMath::Sqrt(1.-.36*Z*Z/225.)+.18);
   FHitResult Hit;
   if(!World->SweepSingleByChannel(Hit,Center+A*Offset,End+B*Offset,FQuat::Identity,
         ECC_Visibility,FCollisionShape::MakeSphere(R),Query))continue;
   if(!bFound || Hit.Time<First.Time || (Hit.bStartPenetrating && Hit.PenetrationDepth>First.PenetrationDepth))
   {
    First=Hit;
    bFound=true;
   }
  }
  return bFound;
 }

 void Step(UWorld* World,double Dt)
 {
  const FVector Gravity(0.,0.,World->GetGravityZ());
  const bool bWasRolling=bRolling;
  FVector Delta;
  if(bRolling)
  {
   const FVector Before=FVector::VectorPlaneProject(Velocity,Ground);
   Velocity=Before+FVector::VectorPlaneProject(Gravity,Ground)*(.71*Dt);
   const double Speed=Velocity.Size();
   Velocity=Velocity.GetSafeNormal()*FMath::Clamp(Speed-92.*Dt,0.,395.);
   Delta=(Before+Velocity)*(.5*Dt);
   const FVector Axis=FVector::CrossProduct(Ground,Delta).GetSafeNormal();
   const double R=Radius(Pose,Ground);
   if(Delta.SizeSquared()>1.e-10)
   {
    const FQuat Half=FQuat(Axis,.5*Delta.Size()/R)*Pose;
    Spin=Axis*(Delta.Size()/(Dt*Radius(Half,Ground)));
   }
   else Spin=FVector::ZeroVector;
  }
  else
  {
   Delta=Velocity*Dt+Gravity*(.5*Dt*Dt);
   Velocity+=Gravity*Dt;
  }

  const double Rate=Spin.Size();
  const FVector Axis=Rate>1.e-7?Spin/Rate:FVector::RightVector;
  const FQuat EndPose=(FQuat(Axis,Rate*Dt)*Pose).GetNormalized();
  if(bRolling)Delta+=Ground*(Radius(EndPose,Ground)-Radius(Pose,Ground));
  FHitResult Hit;
  const bool bHit=!Delta.IsNearlyZero(1.e-7) && Sweep(World,Center+Delta,EndPose,Hit);
  const double Travel=bHit?double(Hit.Time):1.;
  Center+=Delta*Travel;
  Pose=bHit?(FQuat(Axis,Rate*Dt*Travel)*Pose).GetNormalized():EndPose;
  if(bHit)
  {
   const FVector N=Hit.Normal.GetSafeNormal();
   const double Gap=FVector::DotProduct(Center-Hit.ImpactPoint,N);
   Center+=N*(Hit.bStartPenetrating?double(Hit.PenetrationDepth)+Skin:
              FMath::Max(.04,Radius(Pose,N)+Skin-Gap));
   const double Inward=FMath::Max(0.,-FVector::DotProduct(Velocity,N));
   if(N.Z>.55)
   {
    Ground=N;
    const FVector Along=FVector::VectorPlaneProject(Velocity,N);
    bRolling=bWasRolling || Inward<125.;
    Velocity=bRolling?Along*(bWasRolling?1.:.82):Along*.79+N*(Inward*.23);
    Spin=FVector::CrossProduct(N,Velocity)/Radius(Pose,N);
   }
   else if(Inward>0.)
   {
    Velocity=FVector::VectorPlaneProject(Velocity,N)*.8+N*(.17*Inward);
    Spin*=.62;
   }
  }

  if(bRolling)
  {
   // Follow a changing grade, but leave the ground at step edges. A probe
   // from the belly, rather than the pivot, also works while inverted.
   FHitResult Floor;
   const bool bFloor=World->SweepSingleByChannel(Floor,Center,Center-Ground*5.,
      FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(11.85f),Query);
   if(!bFloor || Floor.bStartPenetrating || Floor.Normal.Z<=.55)
   {
    bRolling=false;
    return;
   }
   Ground=Floor.Normal.GetSafeNormal();
   const double Gap=FVector::DotProduct(Center-Floor.ImpactPoint,Ground);
   const double Correction=Radius(Pose,Ground)+Skin-Gap;
   if(Correction<-.85){bRolling=false;return;}
   Center+=Ground*Correction;
   Velocity=FVector::VectorPlaneProject(Velocity,Ground);
  }
 }
};
