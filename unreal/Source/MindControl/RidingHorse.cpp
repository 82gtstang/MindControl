#include "RidingHorse.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include <cmath>
#include <initializer_list>

namespace MountShape
{
using V=FVector;
using C=FLinearColor;
constexpr double Tau=6.283185307179586;
// Reuse the fleet shader's cloth grain and plain metal bands, never the
// plank grooves or the emissive lantern range.
const C Coat(.315f,.082f,.032f,.33f),Flank(.368f,.11f,.039f,.33f),Bay(.207f,.047f,.021f,.33f);
const C Hair(.054f,.018f,.011f,.33f),Lock(.107f,.034f,.017f,.33f),Hoof(.052f,.042f,.039f,.66f);
const C Hide(.093f,.034f,.014f,.33f),Seat(.176f,.07f,.025f,.33f),Iron(.32f,.31f,.285f,.66f);
const C Blue(.013f,.085f,.128f,.33f),Gold(.81f,.402f,.079f,.66f),Sock(.78f,.655f,.47f,.33f);
const C Ink(.005f,.004f,.003f,.66f),Muzzle(.096f,.057f,.045f,.33f);

enum { Body, Head, Tail, FirstLeg, Links=4, BoneCount=FirstLeg+4*Links };
struct Ring { V P; double Width,Depth; };
struct Joint
{
 FQuat Rotation=FQuat::Identity;
 V Shift=V::ZeroVector;
 void turn(V Pivot,V At,FQuat Q)
 {
  Rotation=Q;
  Shift=At-Q.RotateVector(Pivot);
 }
 void align(V A,V B,V Start,V End)
 {
  turn(A,Start,FQuat::FindBetweenNormals((B-A).GetSafeNormal(),(End-Start).GetSafeNormal()));
 }
};

// Each cross section has an explicit width and depth. The first axis is
// normally transverse, so angled neck and limb sections retain their shape.
struct Builder
{
 TArray<V> P,N;
 TArray<int32> Faces;
 TArray<FVector2D> UV;
 TArray<C> Tint;
 TArray<uint8> Skin;
 int32 Bone=Body;
 void point(V Pos,C Color)
 {
  P.Add(Pos); N.Add(V::ZeroVector); Tint.Add(Color); Skin.Add(uint8(Bone));
  UV.Emplace((Pos.X+Pos.Y*.62)*.019,Pos.Z*.024);
 }
 void tri(int32 A,int32 B,int32 D)
 {
  const V Out=V::CrossProduct(P[B]-P[A],P[D]-P[A]);
  N[A]+=Out; N[B]+=Out; N[D]+=Out;
  Faces.Append({A,D,B}); // clockwise front faces
 }
 void surface(const Ring* Rows,int32 Count,C Paint,int32 Sides)
 {
  const int32 Base=P.Num();
  V Across=V::RightVector;
  for(int32 I=0;I<Count;++I)
  {
   const auto& Row=Rows[I];
   const V Axis=(Rows[I+1<Count?I+1:I].P-Rows[I?I-1:I].P).GetSafeNormal();
   if(FMath::Abs(Axis|Across)>.99)Across=FMath::Abs(Axis.Z)<.9?V::UpVector:V::ForwardVector;
   const V Deep=V::CrossProduct(Axis,Across).GetSafeNormal();
   Across=V::CrossProduct(Deep,Axis);
   for(int32 K=0;K<Sides;++K)
   {
    const double A=Tau*K/Sides;
    point(Row.P+Across*(Row.Width*std::cos(A))+Deep*(Row.Depth*std::sin(A)),Paint);
   }
   if(I>0)for(int32 K=0;K<Sides;++K)
   {
    const int32 A=Base+(I-1)*Sides+K,B=Base+(I-1)*Sides+(K+1)%Sides;
    tri(A,B,A+Sides); tri(B,B+Sides,A+Sides);
   }
  }
  const int32 Top=Base+(Count-1)*Sides;
  for(int32 K=1;K<Sides-1;++K){tri(Base,Base+K+1,Base+K);tri(Top,Top+K,Top+K+1);}
 }
 void loft(C Paint,std::initializer_list<Ring> Rows,int32 Sides=12)
 {
  surface(Rows.begin(),int32(Rows.size()),Paint,Sides);
 }
 void oval(C Paint,V Center,V Extent,int32 Sides=10)
 {
  Ring Rows[7];
  for(int32 I=0;I<7;++I)
  {
   const double A=1.48*(I-3)/3.;
   Rows[I]={Center+V(0,0,Extent.Z*std::sin(A)),Extent.Y*std::cos(A),Extent.X*std::cos(A)};
  }
  surface(Rows,7,Paint,Sides);
 }
 void cord(C Paint,double Radius,std::initializer_list<V> Points)
 {
  Ring Rows[12];
  check(Points.size()<=12);
  int32 Count=0;
  for(V Pnt:Points)Rows[Count++]={Pnt,Radius,Radius};
  surface(Rows,Count,Paint,6);
 }
 void barrel()
 {
  loft(Coat,{{{-101,0,113},6,12},{{-95,0,114},23,28},{{-79,0,114},34,37},
   {{-63,0,115},37,37},{{-42,0,114},33,33},{{-16,0,111},36,34},
   {{8,0,109},38,36},{{34,0,111},36,37},{{54,0,115},32,37},
   {{70,0,119},24,29},{{78,0,120},10,16}},20);
  // Girth follows the lower barrel. Saddle centre at (0,0,152).
  loft(Hide,{{{15,0,109},39,37.5},{{23,0,110},39,37.5}},20);
  loft(Blue,{{{-38,0,127},31,14},{{-32,0,127},38,20},{{0,0,127},41,21},
             {{27,0,127},38,21},{{34,0,127},31,17}},16);
  oval(Seat,{0,0,145},{31,27,7},16);
  oval(Hide,{-25,0,151},{8,25,11},14);
  oval(Hide,{23,0,150},{7,19,8},14);
  for(double S:{-1.,1.})
  {
   // Draped saddle cloth, piping, buckled leather, stirrup irons.
   loft(Blue,{{{-34,S*32,122},2,14},{{-24,S*35,123},3,17},
             {{0,S*38,124},3,18},{{27,S*34,124},3,16}},10);
   cord(Gold,1.1,{{-34,S*34,136},{-34,S*34,109},{-26,S*37,106},{-2,S*40,106},{27,S*36,108},{27,S*36,138}});
   oval(Hide,{3,S*36,130},{17,7,17});
   cord(Seat,2.25,{{8,S*26,148},{7,S*43,130},{5,S*43,112},{3,S*43,101}});
   oval(Gold,{8,S*43,127},{3,1.5,3},8);
   cord(Iron,1.18,{{3,S*43,101},{-3,S*43,97},{-4,S*43,88},{10,S*43,88},{9,S*43,97},{3,S*43,101}});
   oval(Seat,{-24,S*34,125},{9,8,12});
   oval(Gold,{-24,S*42,127},{1.8,1,1.8},7);
  }
 }
 void crest(bool bRidden)
 {
  Bone=Head;
  loft(Coat,{{{47,0,121},27,33},{{60,0,139},25,31},{{68,0,155},21,26},
     {{81,0,172},16,21},{{96,0,181},13,16}},16);
  loft(Hair,{{{34,0,145},3,4},{{42,0,154},7,7},{{55,0,172},7,8},{{73,0,187},6,7},{{94,0,194},5,5}});
  for(int32 I=0;I<11;++I)
  {
   const double T=I/10.,X=42.+T*49.,Z=154.+T*(61.-21.*T);
   const double Drop=19.+(I%3)*2.-T*9.;
   loft(I%3==0?Lock:Hair,{{{X,0,Z},4,4},{{X-1.,-9,Z-4},5,5},
       {{X-7.,-17.+T*7.,Z-Drop*.84},4,3},{{X-12.,-18.+T*7.,Z-Drop},.5,.6}},7);
  }
  // Poll, jowls, tapered bridge, soft nose and lower lip.
  loft(Flank,{{{90,0,184},11,12},{{101,0,181},16,17},{{112,0,176},15,15},
              {{122,0,165},12,12},{{132,0,153},10,9}},16);
  oval(Muzzle,{135,0,150},{12,12,10},14);
  oval(Muzzle,{131,0,143},{10,10,5});
  cord(Sock,2.55,{{103,0,197},{113,0,193},{125,0,180},{132,0,168},{141,0,157}});
  for(double S:{-1.,1.})
  {
   oval(Coat,{99,S*7,172},{14,10,15});
   loft(Coat,{{{93,S*8,191},4,6},{{93,S*9,200},4.4,5},{{96,S*12,209},2.7,3.5},{{99,S*13,214},.4,.6}},9);
   loft(Muzzle,{{{98,S*9,198},2.6,1.2},{{99,S*11,205},2.6,1.2},{{99.7,S*12,210},.5,.5}},7);
   oval(Muzzle,{111,S*14,182},{5,2.6,4});
   oval(Ink,{112,S*15.8,182},{3.65,1.9,2.68});
   oval(Sock,{113.2,S*17.35,183},{.8,.45,.75},6);
   oval(Ink,{140,S*9.6,152},{3.3,1.6,2.3},8);
   cord(Ink,.55,{{128,S*9,144},{136,S*10,144},{144,S*6,146}});
   cord(Hide,1.45,{{90,S*9,191},{99,S*17,184},{107,S*16,169},{124,S*12,151},{131,S*10,145}});
   cord(Hide,1.2,{{98,S*17,185},{110,S*14,191},{114,0,193}});
   cord(Hide,1.4,{{127,S*10,149},{129,S*12,156},{137,S*8,163},{137,0,164}});
   oval(Gold,{125,S*13,152},{2.9,1.1,2.9},8);
   if(bRidden)cord(Hide,.94,{{125,S*13,152},{107,S*18,149},{78,S*26,151},{52,S*25,166},{36,S*12,182}});
   else cord(Hide,.94,{{125,S*13,152},{107,S*18,142},{76,S*28,126},{45,S*31,134},{22,S*15,156}});
   for(int32 K=Skin.Num()-12;K<Skin.Num();++K)Skin[K]=Body; // hands stay on the reins
  }
  loft(Hair,{{{96,0,197},6,5},{{107,2,197},6,3},{{117,4,190},3,1.4},{{120,5,185},.5,.5}},9);
  Bone=Tail;
  loft(Hair,{{{-90,0,132},6,7},{{-105,0,126},8,10},{{-113,0,110},8,9},
       {{-115,1,83},10,10},{{-119,3,53},9,8},{{-125,5,26},2,3}},10);
  for(int32 I=-2;I<=2;++I)
  {
   const double Y=I*3.5;
   loft(I%2?Lock:Hair,{{{-103,Y*.45,130},3,4},{{-118,Y,112},4,5},
       {{-121,Y*1.2,82},4,5},{{-124,Y*1.3+3,48},4,4},{{-132+Y,Y+5,24+Y},.6,.6}},7);
  }
 }
};

struct Limb
{
 V Hip,Elbow,Knee,Fetlock;
 bool Front;
 explicit Limb(int32 Index) : Front(Index<2)
 {
  const double S=Index%2?-1.:1.;
  Hip=Front?V(61,19*S,124):V(-65,21*S,122);
  Elbow=Front?V(47,19*S,89):V(-46,21*S,86);
  Knee=Front?V(63,19*S,53):V(-74,21*S,53);
  Fetlock=Front?V(59,19*S,16):V(-68,21*S,16);
 }
 void build(Builder& B,int32 Index) const
 {
  const double Y=Hip.Y;
  B.Bone=FirstLeg+Index*Links;
  B.loft(Coat,{{Hip+V(0,0,15),8,11},{Hip,16,Front?20.:25.},
       {Hip*.55+Elbow*.45,15,Front?19.:24.},{Elbow,10,13},{Elbow-V(0,0,5),7,8}},13);
  ++B.Bone;
  B.loft(Bay,{{Elbow,10,12},{Elbow*.76+Knee*.24,10,12},
      {Elbow*.3+Knee*.7,6,7},{Knee,5,6}},10);
  B.oval(Bay,Knee,{7,6,7},8);
  ++B.Bone;
  B.loft(Hair,{{Knee,5.1,5.7},{Knee*.6+Fetlock*.4,4.1,4.7},{Fetlock,4.7,5.1}},9);
  const C Mark=Index==0 || Index==3?Sock:Hair;
  B.loft(Mark,{{Knee*.36+Fetlock*.64,4.8,5.3},{Fetlock,5.6,6.3},
               {Fetlock+V(3,0,-7),5,5}},9);
  ++B.Bone;
  B.oval(Mark,Fetlock,{6.1,5.7,5.5},8);
  B.loft(Mark,{{Fetlock,5.1,5.4},{Fetlock+V(5,0,-9),5.6,6.3}},9);
  const double X=Fetlock.X;
  B.loft(Hoof,{{{X+6,Y,0},7.4,8.6},{{X+6,Y,2},7.7,8.7},{{X+4,Y,9},6,6.5}},12);
 }
 void stride(Joint* J,int32 Index,double Phase,double Blend,double Amount,double Stride) const
 {
  // Four-beat walk blends into a three-beat lead canter. The stance foot
  // travels backward by precisely the ground displacement, not a sine arc.
  const double Offset[]={.25-.01*Blend,.75-.27*Blend,0.,.5-.26*Blend};
  const double U=Phase+Offset[Index]-std::floor(Phase+Offset[Index]);
  const double Stance=.60-.31*Blend;
  const double Swing=FMath::Clamp((U-Stance)/(1.-Stance),0.,1.);
  const double Reach=Stride*Stance*.5;
  const double X=Amount*Reach*(U<Stance?1.-2.*U/Stance:-std::cos(Swing*Tau*.5));
  const double Lift=Amount*(15.+14.*Blend)*std::sin(Tau*.5*Swing);
  const V Foot=Fetlock+V(X,0,Lift);
  const V Pivot=Elbow+V(X*.39,0,Lift*.27);
  const V Axis=(Foot-Pivot).GetSafeNormal();
  const double Span=(Foot-Pivot).Size();
  const double A2=(Knee-Elbow).SizeSquared(),B2=(Fetlock-Knee).SizeSquared();
  const double Along=.5*(Span+(A2-B2)/Span);
  const double Bend=std::sqrt(FMath::Max(0.,A2-Along*Along));
  const V JointPos=Pivot+Axis*Along+V(-Axis.Z,0,Axis.X)*(Front?Bend:-Bend);
  J[0].align(Hip,Elbow,Hip,Pivot);
  J[1].align(Elbow,Knee,Pivot,JointPos);
  J[2].align(Knee,Fetlock,JointPos,Foot);
  J[3].turn(Fetlock,Foot,FQuat(V::RightVector,Lift*.013));
 }
};
}

// Keep vertex topology and weights for the lifetime of the actor. One draw
// per horse. No per-limb components, timers, collision meshes or physics bodies.
struct FRidingHorseRig
{
 TArray<FVector> Rest,Normals,Pos,OutNormals;
 TArray<uint8> Skin;
 double Phase=0.,Last=0.,Motion=0.;
 bool bStarted=false;

 void build(UProceduralMeshComponent* Mesh,bool bRidden)
 {
  using namespace MountShape;
  Builder Model;
  Model.barrel();
  Model.crest(bRidden);
  for(int32 I=0;I<4;++I)Limb(I).build(Model,I);
  TArray<FProcMeshTangent> Tangents;
  Tangents.Reserve(Model.N.Num());
  for(V& Normal:Model.N)
  {
   if(!Normal.Normalize())Normal=V::UpVector;
   Tangents.Emplace(V::CrossProduct(FMath::Abs(Normal.Z)>.91?V::RightVector:V::UpVector,Normal).GetSafeNormal(),false);
  }
  Mesh->CreateMeshSection_LinearColor(0,Model.P,Model.Faces,Model.N,Model.UV,Model.Tint,Tangents,false);
  if(!bRidden)return; // display horses keep no CPU animation buffers
  Rest=MoveTemp(Model.P);
  Normals=MoveTemp(Model.N);
  Skin=MoveTemp(Model.Skin);
  Pos.SetNumUninitialized(Rest.Num());
  OutNormals.SetNumUninitialized(Rest.Num());
 }

 void pose(UProceduralMeshComponent* Mesh,double Distance,double Speed)
 {
  using namespace MountShape;
  if(!std::isfinite(Distance) || !std::isfinite(Speed))return;
  const double Travel=bStarted?Distance-Last:0.;
  bStarted=true;
  Last=Distance;
  const double Amt=FMath::Clamp(std::abs(Speed)/95.,0.,1.);
  if(Amt==Motion && Travel==0.)return;
  Motion=Amt;
  const double Blend=FMath::Clamp((std::abs(Speed)-245.)/265.,0.,1.);
  const double Stride=148.+Blend*170.;
  Phase+=Travel/Stride;
  Phase-=std::floor(Phase);
  Joint Bones[BoneCount];
  const double Wave=std::sin(Phase*Tau),Nod=std::sin(Phase*Tau*2.);
  const V Poll(45,0,131);
  Bones[Head].turn(Poll,Poll,FQuat(V::RightVector,Amt*(Nod*.032+Blend*Wave*.052)));
  const V Dock(-91,0,131);
  Bones[Tail].turn(Dock,Dock,FQuat(V::ForwardVector,.135*Wave*Amt)*FQuat(V::RightVector,(.11+.28*Blend+.04*Nod)*Amt));
  for(int32 I=0;I<4;++I)Limb(I).stride(Bones+FirstLeg+I*Links,I,Phase,Blend,Amt,Stride);
  for(int32 I=0;I<Rest.Num();++I)
  {
   const Joint& J=Bones[Skin[I]];
   Pos[I]=J.Rotation.RotateVector(Rest[I])+J.Shift;
   OutNormals[I]=J.Rotation.RotateVector(Normals[I]);
  }
  // Empty optional streams retain the original UVs and packed vertex colors.
  Mesh->UpdateMeshSection_LinearColor(0,Pos,OutNormals,{}, {},{});
 }
};

ARidingHorseVisual::ARidingHorseVisual()
{
 PrimaryActorTick.bCanEverTick=false;
 HorseMesh=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("SaddledHorse"));
 SetRootComponent(HorseMesh);
 HorseMesh->SetMobility(EComponentMobility::Movable);
 HorseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 HorseMesh->SetGenerateOverlapEvents(false);
 HorseMesh->SetCanEverAffectNavigation(false);
 HorseMesh->SetCullDistance(19000.f);
}

void ARidingHorseVisual::BuildHorse()
{
 if(Rig.IsValid())return;
 Rig=MakeShared<FRidingHorseRig>();
 Rig->build(HorseMesh.Get(),false);
 if(auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_FleetLivery.M_FleetLivery")))
  HorseMesh->SetMaterial(0,Paint);
}

void ARidingHorseVisual::MoveHorse(double DistanceCm,double SpeedCmPerSec)
{
 if(!Rig.IsValid())return;
 if(Rig->Rest.Num()==0)Rig->build(HorseMesh.Get(),true);
 Rig->pose(HorseMesh.Get(),DistanceCm,SpeedCmPerSec);
}

AActor* RidingHorse::Spawn(UWorld* World,const FVector& Ground,double Yaw)
{
 if(!World || Ground.ContainsNaN() || !std::isfinite(Yaw))return nullptr;
 auto* Mount=World->SpawnActor<ARidingHorseVisual>(Ground,FRotator(0.,Yaw,0.));
 if(Mount)Mount->BuildHorse();
 return Mount;
}

void RidingHorse::Pose(AActor* Horse,double DistanceCm,double SpeedCmPerSec)
{
 if(IsValid(Horse))
  if(auto* Mount=Cast<ARidingHorseVisual>(Horse))Mount->MoveHorse(DistanceCm,SpeedCmPerSec);
}
