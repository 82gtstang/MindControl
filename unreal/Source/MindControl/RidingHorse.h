#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RidingHorse.generated.h"

struct FRidingHorseRig;

// Visual only. The rider owns movement and collision, including dismounts.
UCLASS(Transient, NotBlueprintable)
class MINDCONTROL_API ARidingHorseVisual : public AActor
{
 GENERATED_BODY()
public:
 ARidingHorseVisual();
 void BuildHorse();
 void MoveHorse(double DistanceCm,double SpeedCmPerSec);

private:
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> HorseMesh;
 TSharedPtr<FRidingHorseRig> Rig;
};

namespace RidingHorse
{
 AActor* Spawn(UWorld* World,const FVector& Ground,double Yaw);
 void Pose(AActor* Horse,double DistanceCm,double SpeedCmPerSec);
}
