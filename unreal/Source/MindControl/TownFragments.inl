#pragma once

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "KismetProceduralMeshLibrary.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"

// Cosmetic fracture of an individual house. The caller owns visibility,
// collision and the repair clock of the original static mesh.
struct FTownFragments
{
private:
 struct FDraw
 {
  int32 Slot=0;
  TArray<FVector> Vertices,Normals;
  TArray<FVector2D> UV[4];
  TArray<FProcMeshTangent> Tangents;
  TArray<FColor> Colors;
  TArray<int32> Indices;
 };

 struct FCell
 {
  FBox Bounds=FBox(ForceInit);
  TArray<FDraw> Draws;
 };

 struct FPiece
 {
  TWeakObjectPtr<UProceduralMeshComponent> Component;
  FVector Home,Rest,Half,Drift,Axis;
  FQuat Upright,Landed;
  double Wait=0.,SpeedZ=0.,Flight=0.,Bounce=0.,Repair=0.,Arc=0.;
  bool bResting=false,bHome=false;
 };

 TArray<FPiece> Pieces;
 double FloorZ=0.;
 static constexpr double Gravity=980.;
 static constexpr double RaiseTime=5.;

 static double Ease(double T)
 {
  const double U=FMath::Clamp(T,0.,1.);
  return U*U*(3.-2.*U);
 }

 static double Support(const FPiece& P,const FQuat& Orientation)
 {
  // The upright and settled frames put a local principal axis straight up.
  // In between, keep even the rotating corners above the ground plane.
  const FVector Vertical=Orientation.UnrotateVector(FVector::UpVector);
  return FMath::Abs(Vertical.X)*P.Half.X+FMath::Abs(Vertical.Y)*P.Half.Y+FMath::Abs(Vertical.Z)*P.Half.Z;
 }

 static int32 CellFor(const FVector& Point,const FVector& Base,const FVector& Size)
 {
  const FVector U=(Point-Base)/Size;
  const int32 Along=Size.X>Size.Y?3:2, Across=6/Along;
  const int32 X=FMath::Clamp(int32(U.X*Along),0,Along-1);
  const int32 Y=FMath::Clamp(int32(U.Y*Across),0,Across-1);
  const int32 Tier=U.Z<.245?0:(U.Z<.65?1:2);
  return 6*Tier+Y*Along+X;
 }

 static bool Split(UStaticMesh* Source,const FVector& Base,const FVector& Size,TArray<FCell>& Cells)
 {
  const FStaticMeshRenderData* Data=Source->GetRenderData();
  if(!Data || !Data->LODResources.IsValidIndex(0))return false;
  const FStaticMeshLODResources& Lod=Data->LODResources[0];
  const auto& Attr=Lod.VertexBuffers.StaticMeshVertexBuffer;
  const auto& Colors=Lod.VertexBuffers.ColorVertexBuffer;
  if(!Lod.IndexBuffer.GetAllowCPUAccess() || !Lod.IndexBuffer.GetNumIndices() ||
     !Attr.GetNumVertices() || !Attr.GetNumTexCoords())return false;
  const int32 Channels=FMath::Min(4,int32(Attr.GetNumTexCoords()));
  Cells.SetNum(18);
  for(int32 S=0;S<Lod.Sections.Num();++S)
  {
   const FStaticMeshSection& Section=Lod.Sections[S];
   if(!Section.NumTriangles)continue;
   if(uint64(Section.FirstIndex)+3ull*Section.NumTriangles>uint64(Lod.IndexBuffer.GetNumIndices()))return false;
   TArray<FVector> V,N;
   TArray<int32> I;
   TArray<FVector2D> UV;
   TArray<FProcMeshTangent> T;
   UKismetProceduralMeshLibrary::GetSectionFromStaticMesh(Source,0,S,V,I,N,UV,T);
   if(uint64(I.Num())!=3ull*Section.NumTriangles || N.Num()!=V.Num() ||
      UV.Num()!=V.Num() || T.Num()!=V.Num())return false;

   // Kismet supplies compact section indices. Keep seams intact by remapping
   // by source vertex, never by position. The original index stream supplies
   // the corresponding extra UV sets and optional painted vertex colors.
   TMap<int32,int32> Remap[18];
   int32 DrawFor[18];
   for(int32& Id:DrawFor)Id=INDEX_NONE;
   for(int32 K=0;K<I.Num();K+=3)
   {
    if(!V.IsValidIndex(I[K]) || !V.IsValidIndex(I[K+1]) || !V.IsValidIndex(I[K+2]))return false;
    const FVector Center=(V[I[K]]+V[I[K+1]]+V[I[K+2]])/3.;
    const int32 C=CellFor(Center,Base,Size);
    FCell& Cell=Cells[C];
    if(DrawFor[C]==INDEX_NONE)
    {
     // Merge source sections that share a material slot within this chunk.
     int32 D=0;
     while(D<Cell.Draws.Num() && Cell.Draws[D].Slot!=Section.MaterialIndex)++D;
     if(D==Cell.Draws.Num())Cell.Draws.AddDefaulted_GetRef().Slot=Section.MaterialIndex;
     DrawFor[C]=D;
    }
    FDraw& Draw=Cell.Draws[DrawFor[C]];
    for(int32 Corner=K;Corner<K+3;++Corner)
    {
     const int32 J=I[Corner];
     if(const int32* Existing=Remap[C].Find(J))
     {
      Draw.Indices.Add(*Existing);
      continue;
     }
     const uint32 Vertex=Lod.IndexBuffer.GetIndex(Section.FirstIndex+uint32(Corner));
     if(Vertex>=Attr.GetNumVertices())return false;
     const int32 NewIndex=Draw.Vertices.Add(V[J]);
     Remap[C].Add(J,NewIndex);
     Cell.Bounds+=V[J];
     Draw.Normals.Add(N[J]);
     Draw.Tangents.Add(T[J]);
     Draw.UV[0].Add(UV[J]);
     for(int32 Ch=1;Ch<Channels;++Ch)Draw.UV[Ch].Add(FVector2D(Attr.GetVertexUV(Vertex,Ch)));
     if(Colors.GetNumVertices()==Attr.GetNumVertices())Draw.Colors.Add(Colors.VertexColor(Vertex));
     Draw.Indices.Add(NewIndex);
    }
   }
  }
  return true;
 }

public:
 bool Break(UStaticMeshComponent* Building,FVector BlastCenter)
 {
  Close();
  if(!IsValid(Building) || !Building->IsRegistered())return false;
  UStaticMesh* Source=Building->GetStaticMesh();
  AActor* Owner=Building->GetOwner();
  if(!IsValid(Source) || !IsValid(Owner))return false;
  const FTransform Frame=Building->GetComponentTransform();
  const auto Bounds=Source->GetBounds();
  const FVector Base=Bounds.Origin-Bounds.BoxExtent, Size=Bounds.BoxExtent*2.;
  if(Size.GetMin()<=0.)return false;
  const FVector Center=Frame.TransformPosition(Bounds.Origin);
  FloorZ=Frame.TransformPosition(Bounds.Origin-FVector(0.,0.,Bounds.BoxExtent.Z)).Z;
  TArray<FCell> Cells;
  if(!Split(Source,Base,Size,Cells))return false;
  int32 Count=0;
  for(const FCell& Cell:Cells)if(Cell.Draws.Num())++Count;
  if(Count<2)return false;

  Pieces.Reserve(Count);
  for(int32 Id=0;Id<Cells.Num();++Id)
  {
   FCell& Cell=Cells[Id];
   if(!Cell.Draws.Num())continue;
   const FVector Pivot=Cell.Bounds.GetCenter();
   UProceduralMeshComponent* Part=NewObject<UProceduralMeshComponent>(Owner,NAME_None,RF_Transient);
   if(!Part){Close();return false;}
   Owner->AddInstanceComponent(Part);
   Part->SetMobility(EComponentMobility::Movable);
   Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Part->SetGenerateOverlapEvents(false);
   Part->SetCanEverAffectNavigation(false);
   // Independent of visibility propagation from the hidden static component.
   Part->SetAbsolute(true,true,true);
   Part->SetCastShadow(false);
   for(int32 D=0;D<Cell.Draws.Num();++D)
   {
    FDraw& Batch=Cell.Draws[D];
    for(FVector& Vertex:Batch.Vertices)Vertex-=Pivot;
    Part->CreateMeshSection(D,Batch.Vertices,Batch.Indices,Batch.Normals,
      Batch.UV[0],Batch.UV[1],Batch.UV[2],Batch.UV[3],Batch.Colors,Batch.Tangents,false);
    Part->SetMaterial(D,Building->GetMaterial(Batch.Slot));
   }
   Cell.Draws.Empty();

   const int32 Rank=Pieces.Num();
   FPiece& P=Pieces.AddDefaulted_GetRef();
   P.Component=Part;
   P.Home=Frame.TransformPosition(Pivot);
   P.Upright=Frame.GetRotation();
   P.Half=Cell.Bounds.GetExtent()*Frame.GetScale3D().GetAbs();
   Part->SetWorldTransform(FTransform(P.Upright,P.Home,Frame.GetScale3D()));
   Part->RegisterComponent();
   if(!Part->IsRegistered()){Close();return false;}

   FRandomStream Stream(5371+Id*711);
   const FVector Offset=P.Home-BlastCenter;
   FVector Away=Offset.GetSafeNormal2D()*.61+(P.Home-Center).GetSafeNormal2D()*.64;
   if(Away.IsNearlyZero())Away=FVector::ForwardVector;
   Away=Away.GetSafeNormal2D().RotateAngleAxis(Stream.FRandRange(-27.f,27.f),FVector::UpVector);
   P.Axis=FVector::CrossProduct(FVector::UpVector,Away);
   // Land on the broadest face. A random ground-plane heading keeps beams
   // and gables from landing parallel to the standing street.
   FVector Face=FVector::UpVector;
   if(P.Half.X<P.Half.Z && P.Half.X<=P.Half.Y)Face=FVector::ForwardVector;
   else if(P.Half.Y<P.Half.Z)Face=FVector::RightVector;
   if(Face.Z==0. && Stream.FRand()<.5f)Face=-Face;
   P.Landed=FQuat(FVector::UpVector,Stream.FRandRange(-2.8f,2.8f))*P.Upright*
             FQuat::FindBetweenNormals(Face,FVector::UpVector);
   P.Landed.Normalize();
   P.Rest=P.Home;
   P.Rest.Z=FloorZ+Support(P,P.Landed);
   const double Distance=Offset.Size();
   const double Impulse=1./(1.+Distance/740.);
   P.Wait=FMath::Min(.16,Distance/9800.);
   P.SpeedZ=Stream.FRandRange(235.f,345.f)+220.*Impulse;
   P.Drift=Away*(Stream.FRandRange(110.f,240.f)+185.*Impulse);
   const double Impact=FMath::Sqrt(P.SpeedZ*P.SpeedZ+2.*Gravity*FMath::Max(0.,P.Home.Z-P.Rest.Z));
   P.Flight=(P.SpeedZ+Impact)/Gravity;
   P.Bounce=2.*Impact*Stream.FRandRange(.15f,.24f)/Gravity;
   P.Rest+=P.Drift*(P.Flight+.34*P.Bounce+.10*.30*P.Bounce);
   // Row-major spatial ordering gives six staggered picks per occupied
   // floor. The last return always lands exactly at the 76-second cutoff.
   P.Repair=10.+(76.-10.-RaiseTime)*double(Rank)/double(Count-1);
   P.Arc=FMath::Max(110.,P.Half.Size()*.84);
  }
  return true;
 }

 void Animate(double Seconds)
 {
  for(FPiece& P:Pieces)
  {
   UProceduralMeshComponent* Part=P.Component.Get();
   if(!Part)continue;
   const double Age=FMath::Max(0.,Seconds-P.Wait);
   const double After=Age-P.Flight;
   const bool bResting=After>=1.30*P.Bounce && Seconds<P.Repair;
   const bool bHome=Seconds>=P.Repair+RaiseTime;
   if((bResting && P.bResting) || (bHome && P.bHome))continue;
   P.bResting=bResting;
   P.bHome=bHome;
   FVector At=P.Home;
   FQuat Turn=P.Upright;
   if(bResting)
   {
    At=P.Rest;
    Turn=P.Landed;
   }
   else if(!bHome && Seconds>=P.Repair)
   {
    const double A=Ease((Seconds-P.Repair)/RaiseTime);
    At=P.Rest+(P.Home-P.Rest)*A;
    At.Z+=P.Arc*4.*A*(1.-A);
    Turn=FQuat::Slerp(P.Landed,P.Upright,A);
   }
   else if(!bHome && After<0.)
   {
    At=P.Home+P.Drift*Age;
    At.Z+=Age*(P.SpeedZ-.5*Gravity*Age);
    const double A=Ease(Age/P.Flight);
    Turn=FQuat(P.Axis,.77*4.*A*(1.-A))*FQuat::Slerp(P.Upright,P.Landed,A);
   }
   else if(!bHome)
   {
    const bool bFirst=After<P.Bounce;
    const double Span=bFirst?P.Bounce:.30*P.Bounce;
    const double U=bFirst?After:After-P.Bounce;
    const double Slide=bFirst?.34*After:.34*P.Bounce+.10*U;
    At=P.Home+P.Drift*(P.Flight+Slide);
    At.Z=P.Rest.Z+.5*Gravity*U*(Span-U);
    Turn=FQuat(P.Axis,(bFirst?.10:-.027)*4.*U*(Span-U)/(Span*Span))*P.Landed;
   }
   if(!bHome && !bResting)At.Z=FMath::Max(At.Z,FloorZ+Support(P,Turn));
   Part->SetWorldLocationAndRotation(At,Turn,false,nullptr,ETeleportType::TeleportPhysics);
  }
 }

 void Close()
 {
  for(FPiece& P:Pieces)if(UProceduralMeshComponent* Part=P.Component.Get())Part->DestroyComponent();
  Pieces.Reset();
 }
};
