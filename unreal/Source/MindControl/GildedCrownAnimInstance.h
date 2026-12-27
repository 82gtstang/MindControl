#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "GildedCrownAnimInstance.generated.h"

class UAnimSequence;
class FCrownServiceProxy;

// The service route owns the clock. An animation tick never independently
// advances the feet while the actor is waiting or yielding to the player.
UCLASS(Transient)
class MINDCONTROL_API UGildedCrownAnimInstance : public UAnimInstance
{
 GENERATED_BODY()
public:
 void InitializeService(UAnimSequence* WalkClip,UAnimSequence* ServeClip,const TArray<int32>& RightArm);
 void SetServicePose(double WalkPhase,double WalkAlpha,double ServePhase,double HoldAlpha);
 void SetDancePose(double Seconds,double Weight,bool bEast);
 // Roles 0..8 are idle, apothecary, talk, inspect, beckon, bake, sentry, scout and porter.
 void SetMarketPose(double Seconds,int32 Role,double WalkPhase=0.,double WalkAlpha=0.,double LookYaw=0.);
protected:
 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
 virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
private:
 friend class FCrownServiceProxy;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> Walk=nullptr;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> Serve=nullptr;
 TArray<int32> Arm;
 int32 MarketRole=INDEX_NONE;
 double MarketSeconds=0.,MarketLook=0.,MarketPhase=0.;
 double DanceSeconds=0.,DanceWeight=0.;
 bool East=false;
 float WalkTime=0.f,ServeTime=0.f,StrideWeight=0.f,GripWeight=0.f;
};
