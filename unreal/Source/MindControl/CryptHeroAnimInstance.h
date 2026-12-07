#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CryptHeroAnimInstance.generated.h"
class UAnimSequence;
class FCryptHeroAnimProxy;
UCLASS(Transient)
class MINDCONTROL_API UCryptHeroAnimInstance : public UAnimInstance
{
 GENERATED_BODY()
public:
 void SetClip(UAnimSequence* Clip,bool bLoop,float Position,float BlendSeconds);
 void SetRate(float Rate){CurrentRate=Rate;}
 void SetGaitBlend(UAnimSequence* Clip,float Weight);
 void SetTime(float Position){CurrentTime=Position;}
 float GetTime() const{return CurrentTime;}
 void Advance(float DeltaSeconds);
protected:
 virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
 virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
private:
 friend class FCryptHeroAnimProxy;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> Current=nullptr;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> Previous=nullptr;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> CurrentGait=nullptr;
 UPROPERTY(Transient) TObjectPtr<UAnimSequence> PreviousGait=nullptr;
 float CurrentGaitWeight=0.f, PreviousGaitWeight=0.f;
 float CurrentTime=0.f, PreviousTime=0.f;
 float CurrentRate=1.f, PreviousRate=1.f;
 float BlendElapsed=0.f, BlendDuration=0.f;
 bool bCurrentLoop=true,bPreviousLoop=true;
};
