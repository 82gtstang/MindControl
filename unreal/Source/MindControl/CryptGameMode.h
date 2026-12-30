#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "CryptGameMode.generated.h"
class UMaterialInterface;
class UStaticMesh;
struct FFrontierStream;
class UHierarchicalInstancedStaticMeshComponent;

// The patrol timer and the gunners share the same motion estimate. Berths
// and ships under player control have no patrol velocity.
struct FOceanVessel
{
 TWeakObjectPtr<AActor> Ship;
 FVector Drift=FVector::ZeroVector;
 int32 Route=INDEX_NONE;
 double Clock=0.,StoppedUntil=0.;
};

UCLASS()
class MINDCONTROL_API ACryptPlayerController : public APlayerController
{
 GENERATED_BODY()
protected:
 virtual void CreateTouchInterface() override;
 virtual TSharedPtr<class SVirtualJoystick> CreateVirtualJoystick() override;
};

UCLASS()
class MINDCONTROL_API ACryptGameMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 ACryptGameMode();
 bool PrepareFrontier(const FVector& Destination);
 // The interaction prompt runs every frame. Keep it independent of the
 // number of decorative static meshes in the streamed world.
 TArray<TWeakObjectPtr<AActor>> PassageSeals;
 TArray<FOceanVessel> Fleet;
 bool bFleetFromHost=false;
 TWeakObjectPtr<UHierarchicalInstancedStaticMeshComponent> PrisonGate,PrisonStone;
 void SetPrisonState(bool bLocked,bool bOpen);
private:
 TSharedPtr<FFrontierStream> Country;
protected:
 virtual void BeginPlay() override;
 void PlaceBlock(const FVector& Location,const FVector& Scale,const FRotator& Rotation=FRotator::ZeroRotator,
  UMaterialInterface* Material=nullptr,UStaticMesh* Mesh=nullptr);
};
