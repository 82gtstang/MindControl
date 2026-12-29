#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "CryptGameMode.generated.h"
class UMaterialInterface;
class UStaticMesh;
struct FFrontierStream;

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
private:
 TSharedPtr<FFrontierStream> Country;
protected:
 virtual void BeginPlay() override;
 void PlaceBlock(const FVector& Location,const FVector& Scale,const FRotator& Rotation=FRotator::ZeroRotator,
  UMaterialInterface* Material=nullptr,UStaticMesh* Mesh=nullptr);
};
