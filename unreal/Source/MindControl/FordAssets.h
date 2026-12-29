#pragma once
#include "FordLandscape.h"
#include "CryptDungeons.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"

namespace Ford
{
inline UStaticMesh* Model(const TCHAR* id)
{
 const FString path=FString::Printf(TEXT("/Game/Environment/MindControl/Medieval/%s/%s.%s"),id,id,id);
 auto* mesh=LoadObject<UStaticMesh>(nullptr,*path);
 if(!mesh) UE_LOG(LogTemp,Error,TEXT("Missing Ford scenery %s"),id);
 return mesh;
}
inline UStaticMesh* Canopy(int kind)
{
 static const TCHAR* const names[]={TEXT("Grove_FordWillow"),TEXT("Grove_FordOak"),TEXT("Grove_FordBirch"),
   TEXT("Grove_FordSpruce"),TEXT("Grove_FordApple"),TEXT("Grove_FordMaple")};
 static_assert(UE_ARRAY_COUNT(names)==Trees);
 return Model(names[kind]);
}
inline UStaticMesh* Understory(int kind)
{
 static const TCHAR* const names[]={TEXT("Bank_Fern"),TEXT("Bank_Heather"),TEXT("Bank_MossRock"),
   TEXT("Bank_Limestone"),TEXT("Bank_Pebbles"),TEXT("Bank_Rush"),TEXT("Bank_Cobbles"),TEXT("Bank_Wall"),
   TEXT("Grove_Meadow"),TEXT("Grove_Sedge")};
 static_assert(UE_ARRAY_COUNT(names)==Details);
 return Model(names[kind]);
}

// Interchange may preserve the artist's longitudinal Y axis or rotate it
// to the engine's forward axis. Derive the tile axes from the actual mesh.
inline void Course(UInstancedStaticMeshComponent* group,FVector center,FVector along,FVector normal,
                   bool wall,double width,double length)
{
 const FVector extent=group->GetStaticMesh()->GetBounds().BoxExtent*2.;
 const bool xLong=wall?(extent.X>extent.Y):(extent.X<extent.Y);
 const auto rot=xLong?FRotationMatrix::MakeFromZX(normal,along):FRotationMatrix::MakeFromZY(normal,along);
 const FVector scale((xLong?length:width)/FMath::Max(1.,extent.X),
                     (xLong?width:length)/FMath::Max(1.,extent.Y),1.);
 group->AddInstance(FTransform(rot.ToQuat(),center,scale));
}
inline void Dress(UInstancedStaticMeshComponent* group,const Accent& accent)
{
 const auto p=accent.foot;
 const auto ground=[](double x,double y){return CryptDungeons::GetGroundHeight(x,y);};
 const double z=ground(p.x,p.y);
 const double dx=(ground(p.x+35,p.y)-ground(p.x-35,p.y))/70.;
 const double dy=(ground(p.x,p.y+35)-ground(p.x,p.y-35))/70.;
 const FVector normal=FVector(-dx,-dy,1).GetSafeNormal();
 const double a=accent.yaw*.017453292519943295;
 const FVector along(-std::sin(a),std::cos(a),0.);
 const bool wall=accent.kind==Wall;
 if(wall || accent.kind==Cobbles)
 {
  Course(group,FVector(p.x,p.y,z-(wall?2.:.8)),along,normal,wall,wall?40.:198.,wall?153.:99.);
  return;
 }
 const bool rock=accent.kind==Pebbles || accent.kind==MossRock || accent.kind==Limestone;
 const auto rotation=rock ? FRotationMatrix::MakeFromZY(normal,along).ToQuat() : FRotator(0.,accent.yaw,0.).Quaternion();
 const double sink=(accent.kind==Pebbles?1.:rock?4.:2.)*accent.size;
 group->AddInstance(FTransform(rotation,FVector(p.x,p.y,z-sink),FVector(accent.size)));
}
}
