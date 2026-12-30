#pragma once

#include "CryptMonster.h"
#include "MaggieEncounter.h"
#include "RedMaggie.generated.h"

// Uses the standard monster damage, statuses, loot and saved health. Only the
// roadside encounter and its animated representation are specific to Maggie.
UCLASS()
class MINDCONTROL_API ARedMaggie : public ACryptMonster
{
 GENERATED_BODY()
public:
 ARedMaggie();
 bool SetPerch(const FVector& TreeBase,class UInstancedStaticMeshComponent* Leaves);
 virtual bool CanBeTargeted() const override;
 virtual bool TakeHit(float Rating,float Dexterity,ECryptDamage Element) override;
 virtual void RestoreState(float SavedHealth,const FVector& Location) override;
 virtual void ApplyCoopState(const FVector& At,float Yaw,float HP,bool bTargetable,int32 Clip,float Phase) override;
 virtual int32 CoopClip() const override { return int32(Encounter.clip); }
 virtual float CoopPhase() const override { return float(Encounter.phase()); }
protected:
 virtual void UpdateCombat(class ACryptHero* Player,float Dt) override;
private:
 UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Rig;
 UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Clips;
 UPROPERTY() TObjectPtr<class USoundBase> Branches;
 UPROPERTY() TObjectPtr<class USoundAttenuation> RustleRange;
 TWeakObjectPtr<class UInstancedStaticMeshComponent> Sprays;
 FTransform Still[2];
 float Shake=0.f;
 Maggie::Encounter Encounter;
 FVector Tree=FVector::ZeroVector;
 int32 Playing=INDEX_NONE;
 double LastCoopPose=0.;
 Maggie::Target Observe(const class ACryptHero* Player) const;
 void ApplyPose(float Dt=0.f);
 void SampleClip(int32 Clip,float Phase,float Dt);
 void MoveLeaves(float Remaining);
};
