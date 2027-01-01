// Included by PassageBlast.cpp. The shell stays static while the rope, ember,
// and smoke share three recycled buffers. All distances are in centimetres.
namespace PassageBlast
{
 namespace Firepot
 {
  struct FSurface
  {
   TArray<FVector> P,N;
   TArray<FVector2D> UV,Flow;
   TArray<FLinearColor> Color;
   TArray<int32> Tri;
   void Reset()
   {
    P.Reset();N.Reset();UV.Reset();Flow.Reset();Color.Reset();Tri.Reset();
   }
   void Vertex(FVector At,FVector Normal,FVector2D St,FLinearColor Dye,FVector2D Phase=FVector2D::ZeroVector)
   {
    P.Add(At);N.Add(Normal);UV.Add(St);Color.Add(Dye);Flow.Add(Phase);
   }
   void Quad(int32 A,int32 B,int32 C,int32 D)
   {
    Tri.Append({A,B,C,C,B,D});
   }
   void Draw(UProceduralMeshComponent* Mesh,int32 Section,bool bNew)
   {
    if(Tri.IsEmpty())return;
    if(bNew)Mesh->CreateMeshSection_LinearColor(Section,P,Tri,N,UV,Flow,{},{},Color,{},false,false);
    else Mesh->UpdateMeshSection_LinearColor(Section,P,N,UV,Flow,{},{},Color,{},false);
   }
   // A bent, tapering strand. Keep the cross section stable along its path.
   template<class Curve,class Paint>
   void Thread(int32 Steps,int32 Sides,double Radius,Curve Path,Paint Tint,bool bEmber)
   {
    FVector Side=FVector::ForwardVector;
    for(int32 J=0;J<=Steps;++J)
    {
     const double T=double(J)/Steps;
     const FVector Center=Path(T);
     const FVector Axis=(Path(T+.001)-Path(T-.001)).GetSafeNormal();
     if(FMath::Abs(FVector::DotProduct(Side,Axis))>.97)Side=FVector::RightVector;
     const FVector Cross=FVector::CrossProduct(Axis,Side).GetSafeNormal();
     Side=FVector::CrossProduct(Cross,Axis);
     const int32 Base=P.Num();
     for(int32 I=0;I<Sides;++I)
     {
      const double A=I*(2.*PI/Sides);
      const FVector Radial=Side*FMath::Cos(A)+Cross*FMath::Sin(A);
      const double R=Radius*(bEmber?1.-.88*T:1.+.061*FMath::Cos(3.*A+T*88.));
      Vertex(Center+Radial*R,Radial,bEmber?FVector2D(.12*T,0):FVector2D(I*.2,T*3.),Tint(T));
      const int32 K=Base+I,L=Base+(I+1)%Sides;
      if(J)Quad(K-Sides,K,L-Sides,L);
     }
    }
   }
   // A rotating wisp with a soft, ragged boundary on all four edges.
   void Wisp(FVector At,FVector Right,FVector Up,double R,double H,double Roll,double Age,FLinearColor Dye)
   {
    const FVector X=(Right*FMath::Cos(Roll)+Up*FMath::Sin(Roll))*R;
    const FVector Y=(Up*FMath::Cos(Roll)-Right*FMath::Sin(Roll))*H;
    const int32 B=P.Num();
    for(double V:{-1.,1.})for(double U:{-1.,1.})
     Vertex(At+X*U+Y*V,FVector::UpVector,{U,V},Dye,{1.,Age});
    Quad(B,B+1,B+2,B+3);
   }
  };

  static FVector Cord(double T)
  {
   return FVector(4.*T*T,14.*T*T,30.+24.*T-10.*T*T*T);
  }
  static FVector Ply(double T,double Angle)
  {
   const FVector Axis=FVector(8.*T,28.*T,24.-30.*T*T).GetSafeNormal();
   const FVector U=FVector::CrossProduct(FVector::ForwardVector,Axis).GetSafeNormal();
   const double A=Angle+9.*PI*T;
   return U*FMath::Cos(A)+FVector::CrossProduct(Axis,U)*FMath::Sin(A);
  }

  struct FCharge
  {
   FSurface Hemp,Fire,Vapor,Mark;
   TWeakObjectPtr<ACharacter> Planter;
   TFunction<void(FVector)> OnBlast;
   FFirepotRoll Motion;
   bool bThrown=false;
   struct FTracePoint {double Age;FVector At;};
   TArray<FTracePoint> Trail;
   FTimerHandle Timer;
   double Start=0.,LastFade=-1.;
   bool bStairs=false,bSpent=false,bHasSmoke=false;
   FVector Right=FVector::RightVector,Up=FVector::UpVector;

   void Burn(UProceduralMeshComponent* Mesh,UPointLightComponent* Lamp,double Age,bool bFirst)
   {
    Hemp.Reset();Fire.Reset();Vapor.Reset();
    const double Left=PassagePlan::WickLeft(Age);
    // Resolve contact against the ground at the rolling shell, independent
    // of the camera. Bend the wick before fitting all three plies and sparks.
    const auto& Pose=Mesh->GetComponentTransform();
    FVector Contact=FVector::ZeroVector,Normal=FVector::ZeroVector,Along=FVector::ZeroVector;
    bool bBend=false;
    if(bThrown)
    {
     const FVector At=Motion.ShellCenter();
     FHitResult Floor;
     const FCollisionQueryParams Query(SCENE_QUERY_STAT(FirepotThread),false,Planter.Get());
     if(Mesh->GetWorld()->LineTraceSingleByChannel(Floor,At,At-FVector(0,0,39.),ECC_Visibility,Query)
        && !Floor.bStartPenetrating && Floor.ImpactNormal.Z>.45)
     {
      Contact=Pose.InverseTransformPosition(Floor.ImpactPoint);
      Normal=Pose.InverseTransformVectorNoScale(Floor.ImpactNormal);
      Along=FVector::VectorPlaneProject(FVector::RightVector,Normal).GetSafeNormal();
      bBend=true;
     }
    }
    const auto Path=[&](double T)
    {
     const FVector P=Cord(T);
     if(!bBend || T<=0.)return P;
     const double Depth=FMath::Max(0.,1.58+FVector::DotProduct(Contact-P,Normal));
     const double Span=FMath::Clamp(T*16.,0.,1.);
     return P+(Normal+Along*.88)*(Depth*Span);
    };
    const FVector Head=Path(Left);
    const FVector Tip=(Path(Left+.001)-Path(Left-.001)).GetSafeNormal();
    const double Pulse=.79+.13*FMath::Sin(39.*Age)+.08*FMath::Sin(83.*Age);
    for(int32 I=0;I<3;++I)
    {
     const double Angle=I*(2.*PI/3.);
     const auto Strand=[&](double T){return Path(T)+Ply(T,Angle)*.82;};
     // Tuck the fixed end into the recessed socket. Only burn the exposed braid.
     Hemp.Thread(48,6,.77,[&](double U){return Strand(-.058+U*(Left+.058));},[&](double U)
     {
      const float Light=float((.79+.12*I)*FMath::Clamp((1.-U)*Left*11.,.06,1.));
      return FLinearColor(.61f*Light,.34f*Light,.12f*Light,.31f);
     },false);
     for(int32 J=0;J<5;++J)
     {
      const double Id=5.*I+J;
      const double Phase=Angle+J*1.25664;
      const FVector Radial=Ply(Left,Phase);
      const double Length=1.8+.92*FMath::Sin(13.*Age+Id*5.1)+.21*J;
      Fire.Thread(5,4,.34,[&](double U)
      {
       const double T=Left-.047*(1.-U);
       const FVector Curl=Ply(T,Phase+U*.83+Age*4.);
       return Strand(T)+Radial*(.42+.67*U*U)+Tip*(Length*U)+Curl*(.39*U*U)
              +FVector(0,0,U*U*(.68+.43*FMath::Sin(28.*Age+Id)));
      },[&](double U)
      {
       const float Hot=float(Pulse*FMath::Sin(PI*U));
       return FLinearColor(float(.31+.68*Pulse),.037f+.78f*Hot,.006f+.32f*Hot*Hot);
      },true);
     }
    }
    // Each spark departs from the tip's earlier position, trailing a bent,
    // cooling tail rather than following the ember back down the cord.
    for(int32 I=0;I<12;++I)
    {
     const double Life=.19+.084*FMath::Sin(I*2.4);
     const double F=FMath::Fmod(Age/Life+.618*I,1.);
     const double A=I*2.4+Age-F*Life;
     const FVector From=Path(PassagePlan::WickLeft(Age-F*Life));
     const FVector V=FVector(49.*FMath::Cos(A),56.*FMath::Sin(A),84.+34.*FMath::Cos(9.*A));
     Fire.Thread(3,3,.24*(1.-F),[&](double U)
     {
      const double T=F*Life*(1.-.46*U);
      return From+V*T+FVector(34.*T*T,1.7*T*FMath::Sin(51.*T),-228.*T*T);
     },[&](double U)
     {
      const float Hot=float((1.-U*.93)*(1.-F));
      return FLinearColor(Hot,.54f*Hot*Hot,.065f*Hot);
     },true);
    }
    Lamp->SetRelativeLocation(Head+Tip*1.3);
    Lamp->SetIntensity(float(510.*Pulse));
    Hemp.Draw(Mesh,1,bFirst);Fire.Draw(Mesh,2,bFirst);
    if(!bHasSmoke)return;
    // Store emissions in world space so a rolling shell cannot rotate the trail.
    Trail.Add(FTracePoint{Age,Pose.TransformPosition(Head)});
    while(Trail.Num()>1 && (Trail.Num()>32 || Trail[1].Age<Age-.76))Trail.RemoveAt(0,1,EAllowShrinking::No);
    for(int32 I=0;I<12;++I)
    {
     const double T=FMath::Fmod(Age*1.42+I/12.,1.);
     const double When=Age-T/1.42;
     FVector Prev=Trail[0].At;
     for(int32 K=Trail.Num()-1;K>0;--K)
      if(Trail[K-1].Age<=When)
      {
       Prev=FMath::Lerp(Trail[K-1].At,Trail[K].At,(When-Trail[K-1].Age)/FMath::Max(.0001,Trail[K].Age-Trail[K-1].Age));
       break;
      }
     const FVector At=Pose.InverseTransformPosition(Prev+FVector(7.*T*T+1.7*T*FMath::Sin(Age*7.-T*8.),3.*T*FMath::Cos(T*5.-Age*4.),1.+22.*T));
     Vapor.Wisp(At,Right,Up,1.65+4.4*T,3.1+4.9*T,T*2.+I,Age+I*.37,
       FLinearColor(.32f,.28f,.23f,float(.31*(1.-T)*FMath::Clamp((Age-T/1.42)*15.,0.,1.))));
    }
    Vapor.Draw(Mesh,3,bFirst);
   }

   // Cross-sections curl and split as they rise. Turbulent fire travels
   // continuously over their fitted UVs, independent of the camera angle.
   void Plume(UProceduralMeshComponent* Mesh,double T,bool bFirst)
   {
    if(!bHasSmoke)return;
    Vapor.Reset();
    const double Rise=1.-FMath::Exp(-10.*T);
    const double Heat=FMath::Clamp(1.-T/.86,0.,1.);
    if(Heat>0.)
    {
     for(int32 I=0;I<9;++I)
     {
      const double A=2.39996*I;
      const FVector Ray(FMath::Cos(A),FMath::Sin(A),0.);
      const double Reach=I?(.68+.23*FMath::Sin(A*2.1)):1.15;
      for(int32 J=0;J<=10;++J)
      {
       const double V=J*.1;
       const double Twist=A+V*1.9+T*4.7;
       const FVector At=Ray*(I?Rise*(24.+74.*V):0.)+
        FVector(18.*V*FMath::Sin(Twist)+24.*T,21.*V*FMath::Cos(Twist),10.+T*79.+(26.+174.*Rise)*V*Reach);
       const double R=(12.+51.*Rise)*(.45+.65*FMath::Sin(PI*V))*(1.-.65*V*V);
       for(int32 K=0;K<=14;++K)
       {
        const double U=K/14.;
        const double Azimuth=2.*PI*U;
        const double Wrinkle=1.+.21*FMath::Cos(3.*Azimuth+Twist)+.14*FMath::Sin(5.*Azimuth-Twist*2.);
        const FVector Out(FMath::Cos(Azimuth),FMath::Sin(Azimuth),.22*FMath::Sin(4.*Azimuth+Twist));
        const int32 B=Vapor.P.Num();
        Vapor.Vertex(At+Out*(R*Wrinkle),Out.GetSafeNormal(),{U,V},
         FLinearColor(float(Heat),0,0,float(.79*FMath::Min(1.,Heat*3.))),{2.,T+I*.43});
        if(J && K)Vapor.Quad(B-16,B-15,B-1,B);
       }
      }
     }
    }
    for(int32 I=0;I<RealmEffects::Some(17);++I)
    {
     const double A=2.39996*I;
     const double Age=FMath::Max(0.,T-.034*I);
     const double F=FMath::Clamp(Age/(1.76+.033*I),0.,1.);
     const double Size=19.+82.*(1.-FMath::Exp(-4.*Age))+42.*F;
     const double Reach=(1.-FMath::Exp(-5.*Age))*(59.+30.*FMath::Sin(A*3.));
     const FVector At(Reach*FMath::Cos(A)+62.*Age,Reach*FMath::Sin(A)+19.*Age,34.+Reach*.72+Age*(90.+27.*FMath::Sin(A)));
     const float Tone=float(.032+.12*F+.038*FMath::Cos(A));
     const float Fade=float(.62*FMath::Min(1.,Age*4.)*(1.-F)*(1.-F));
     Vapor.Wisp(At,Right,Up,Size,Size*1.18,A+Age*.89,T+I*.61,FLinearColor(Tone,Tone*.85f,Tone*.71f,Fade));
    }
    const auto* Old=Mesh->GetProcMeshSection(3);
    Vapor.Draw(Mesh,3,bFirst || !Old || Old->ProcVertexBuffer.Num()!=Vapor.P.Num());
   }

   // Fit the stain to the actual triangles at the hit point. Never bridge
   // unsupported edges (including a stairwell that has just broken open).
   void Patch(UProceduralMeshComponent* Mesh,const FHitResult& Root,double Radius,const FCollisionQueryParams& Query)
   {
    const FVector Normal=Root.ImpactNormal;
    FVector Across,Along;
    Normal.FindBestAxisVectors(Across,Along);
    const FVector Origin=Mesh->GetComponentLocation();
    const FVector At=Root.ImpactPoint;
    constexpr int32 Count=16;
    int32 Previous[Count]={};
    const int32 Center=Mark.P.Num();
    Mark.Vertex(At-Origin+Normal*.64,Normal,{0.,0.},FLinearColor(.006f,.004f,.003f,.95f));
    for(int32 Ring=1;Ring<=3;++Ring)
    {
     int32 Row[Count];
     for(int32 I=0;I<Count;++I)
     {
      const double A=(2.*PI/Count)*I;
      const double F=Ring/3.;
      const double R=Radius*(.96+.094*FMath::Cos(7.*A)+.069*FMath::Sin(3.*A));
      const FVector Spot=At+(Across*FMath::Cos(A)+Along*FMath::Sin(A))*(R*F);
      FHitResult Hit;
      Row[I]=INDEX_NONE;
      if(!Mesh->GetWorld()->LineTraceSingleByChannel(Hit,Spot+Normal*9.,Spot-Normal*9.,ECC_Visibility,Query)
         || Hit.bStartPenetrating || FVector::DotProduct(Hit.ImpactNormal,Normal)<.88 ||
         Hit.GetComponent()!=Root.GetComponent())continue;
      Row[I]=Mark.P.Num();
      Mark.Vertex(Hit.ImpactPoint-Origin+Hit.ImpactNormal*.64,Hit.ImpactNormal,
       {F*FMath::Cos(A),F*FMath::Sin(A)},FLinearColor(.008f,.005f,.004f,.95f));
     }
     for(int32 I=0;I<Count;++I)
     {
      const int32 J=(I+1)%Count;
      if(Row[I]<0 || Row[J]<0)continue;
      if(Ring==1)Mark.Tri.Append({Center,Row[I],Row[J]});
      else if(Previous[I]>=0 && Previous[J]>=0)Mark.Quad(Previous[I],Previous[J],Row[I],Row[J]);
     }
     for(int32 I=0;I<Count;++I)Previous[I]=Row[I];
    }
   }

   void Stain(UProceduralMeshComponent* Mesh,FVector Center)
   {
    FCollisionQueryParams Query(SCENE_QUERY_STAT(FirepotSoot),false,Planter.Get());
    Query.AddIgnoredActor(Mesh->GetOwner());
    FHitResult Ground,Nearest;
    UWorld* World=Mesh->GetWorld();
    if(World->LineTraceSingleByChannel(Ground,Center,Center-FVector(0,0,105.),ECC_Visibility,Query)
       && !Ground.bStartPenetrating && Ground.ImpactNormal.Z>.5 && !Cast<ACharacter>(Ground.GetActor()))
     Patch(Mesh,Ground,93.,Query);
    double Closest=108.;
    for(int32 I=0;I<12;++I)
    {
     const double A=(2.*PI/12.)*I;
     const FVector Base=Center+FVector(0,0,10.);
     const FVector To=Base+FVector(FMath::Cos(A),FMath::Sin(A),.14)*Closest;
     FHitResult Hit;
     if(World->LineTraceSingleByChannel(Hit,Base,To,ECC_Visibility,Query) && !Hit.bStartPenetrating &&
        FMath::Abs(Hit.ImpactNormal.Z)<.65 && !Cast<ACharacter>(Hit.GetActor()) && Hit.Distance<Closest)
     {
      Closest=Hit.Distance;Nearest=Hit;
     }
    }
    if(Nearest.bBlockingHit)Patch(Mesh,Nearest,71.,Query);
    Mark.Draw(Mesh,4,true);
   }

   void Frame(UProceduralMeshComponent* Mesh,UPointLightComponent* Lamp,bool bFirst)
   {
    UWorld* World=Mesh->GetWorld();
    const double Age=World->GetTimeSeconds()-Start;
    const double T=Age-PassagePlan::FuseSeconds;
    auto* Actor=Mesh->GetOwner();
    if(T>=PassagePlan::SootSeconds || (!bSpent && !Planter.IsValid()))
    {
     World->GetTimerManager().ClearTimer(Timer);
     Actor->Destroy();return;
    }
    if(bThrown && !bSpent)Motion.Move(Mesh,FMath::Min(Age,PassagePlan::FuseSeconds));
    const bool bIgnite=!bSpent && T>=0.;
    if(bIgnite)
    {
     bSpent=true;
     const FVector Center=bThrown?Motion.ShellCenter():Mesh->GetComponentTransform().TransformPosition(FVector(0,0,15.));
     Lamp->SetIntensity(0.f);
     Mesh->ClearAllMeshSections();
     Mesh->SetWorldLocationAndRotation(Center-FVector(0,0,15.),FRotator::ZeroRotator);
     if(OnBlast)OnBlast(Center);
     TownRepairs::Blast(World,Center);
     PassageBlast::Play(World,Center,bStairs,bHasSmoke);
     if(bHasSmoke)Stain(Mesh,Center);
    }
    if(T<2.9)
    {
     if(auto* PC=World->GetFirstPlayerController())
     {
      FVector Eye;FRotator View;
      PC->GetPlayerViewPoint(Eye,View);
      const auto& Pose=Mesh->GetComponentTransform();
      Right=Pose.InverseTransformVectorNoScale(View.RotateVector(FVector::RightVector));
      Up=Pose.InverseTransformVectorNoScale(View.RotateVector(FVector::UpVector));
     }
     if(!bSpent)Burn(Mesh,Lamp,Age,bFirst);
     else Plume(Mesh,T,bIgnite);
    }
    else if(Mesh->GetProcMeshSection(3) && !Vapor.P.IsEmpty())
    {
     Vapor.Reset();
     Mesh->ClearMeshSection(3);
    }
    if(T>2. && T-LastFade>=.083 && !Mark.Tri.IsEmpty())
    {
     LastFade=T;
     const float Opacity=float(.95*PassagePlan::Soot(T));
     for(auto& C:Mark.Color)C.A=Opacity;
     Mark.Draw(Mesh,4,false);
    }
   }
  };

  static bool Footing(ACharacter* User,FVector& At,FRotator& Pose)
  {
   const auto* Body=User->GetCapsuleComponent();
   const FVector Feet=User->GetActorLocation()-FVector(0,0,Body->GetScaledCapsuleHalfHeight());
   const FVector Facing=User->GetActorForwardVector();
   const FVector Side=User->GetActorRightVector();
   const double Gap=Body->GetScaledCapsuleRadius()+16.;
   FCollisionQueryParams Query(SCENE_QUERY_STAT(FirepotFooting),false,User);
   const FVector Lift(0,0,36.);
   for(const FVector& Dir:{(Facing+Side).GetSafeNormal(),(Facing-Side).GetSafeNormal(),Facing,Side,-Side,FVector::ZeroVector})
   {
    const FVector Spot=Feet+Dir*Gap;
    FHitResult Hit;
    if(!User->GetWorld()->LineTraceSingleByChannel(Hit,Spot+Lift,Spot-Lift,ECC_Visibility,Query)
       || Hit.bStartPenetrating || Hit.ImpactNormal.Z<.67 || Cast<ACharacter>(Hit.GetActor()))continue;
    const FVector End=Hit.ImpactPoint+Hit.ImpactNormal*15.;
    FHitResult Block;
    if(User->GetWorld()->SweepSingleByChannel(Block,Feet+FVector(0,0,27.),End,
       FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(11.9f),Query))continue;
    At=Hit.ImpactPoint;
    Pose=FRotationMatrix::MakeFromZX(Hit.ImpactNormal,Dir.IsNearlyZero()?Facing:Dir).Rotator();
    return true;
   }
   return false;
  }
 }

 AActor* Plant(ACharacter* User,bool bStairs,TFunction<void(FVector)> OnBlast,bool bThrown)
 {
  if(!IsValid(User) || !User->GetWorld())return nullptr;
  UWorld* World=User->GetWorld();
  FVector At=User->GetActorLocation();
  FRotator Pose=User->GetActorRotation();
  if(!bThrown && !Firepot::Footing(User,At,Pose))return nullptr;
  auto* Rope=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_FleetLivery.M_FleetLivery"));
  auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/M_SpellLight.M_SpellLight"));
  auto* Body=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/M_RavenFirepot.M_RavenFirepot"));
  auto* Smoke=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/M_RavenCombustion.M_RavenCombustion"));
  if(!Rope || !Glow)return nullptr;
  auto* Actor=World->SpawnActor<AActor>();
  if(!Actor)return nullptr;
  auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
  Actor->SetRootComponent(Mesh);
  Actor->AddInstanceComponent(Mesh);
  Mesh->SetMobility(EComponentMobility::Movable);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->SetCanEverAffectNavigation(false);
  Mesh->SetCastShadow(false);
  Mesh->SetMaterial(1,Rope);Mesh->SetMaterial(2,Glow);
  if(Smoke){Mesh->SetMaterial(3,Smoke);Mesh->SetMaterial(4,Smoke);}
  Mesh->RegisterComponent();
  Mesh->SetWorldLocationAndRotation(At,Pose);
  BuildRavenFirepot(Mesh,Body?Body:Rope);
  if(!Mesh->GetProcMeshSection(0) || Mesh->GetProcMeshSection(0)->ProcVertexBuffer.IsEmpty())
  {
   Actor->Destroy();return nullptr;
  }
  auto* Lamp=NewObject<UPointLightComponent>(Actor);
  Actor->AddInstanceComponent(Lamp);
  Lamp->SetupAttachment(Mesh);
  Lamp->SetMobility(EComponentMobility::Movable);
  Lamp->SetLightColor(FLinearColor(1.f,.29f,.04f));
  Lamp->SetAttenuationRadius(119.f);
  Lamp->SetCastShadows(false);
  Lamp->RegisterComponent();
  auto Charge=MakeShared<Firepot::FCharge>();
  Charge->Planter=User;
  Charge->OnBlast=MoveTemp(OnBlast);
  Charge->bStairs=bStairs;
  Charge->bHasSmoke=Smoke!=nullptr;
  Charge->bThrown=bThrown;
  if(bThrown)
  {
   Charge->Motion.Launch(User,Mesh);
   if(!Charge->Motion.bLaunched){Actor->Destroy();return nullptr;}
  }
  Charge->Start=World->GetTimeSeconds();
  Charge->Frame(Mesh,Lamp,true);
  World->GetTimerManager().SetTimer(Charge->Timer,FTimerDelegate::CreateWeakLambda(Actor,
   [Charge,Mesh,Lamp](){Charge->Frame(Mesh,Lamp,false);}),1.f/30.f,true);
  Actor->SetLifeSpan(float(PassagePlan::FuseSeconds+PassagePlan::SootSeconds+1.));
  return Actor;
 }
}
