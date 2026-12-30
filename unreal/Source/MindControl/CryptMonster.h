#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CryptCombat.h"
#include "CryptMonster.generated.h"
UCLASS()
class MINDCONTROL_API ACryptMonster : public AActor
{
 GENERATED_BODY()
public:
 ACryptMonster();
 virtual void Tick(float DeltaSeconds) override;
 void ApplyArrowEffect(bool bFire,int32 Ticks=0);
 void ExposeArmor(float Seconds) { Exposed=FMath::Max(Exposed,Seconds); }
 void Pin(float Seconds) { RootTime=FMath::Max(RootTime,Seconds); }
 void Stagger(float Seconds) { AttackTimer+=Seconds; }
 virtual bool CanBeTargeted() const { return Health>0.f && (!bCoopReplica || bCoopTargetable); }
 virtual bool TakeHit(float Rating,float Dexterity,ECryptDamage Element);
 void ConfigureCreature(int32 Index,int32 InDungeon=INDEX_NONE,bool bInBoss=false);
 const CryptCombat::FCreature& Stats() const { return Profile; }
 bool IsBoss() const { return bBoss; }
 int32 GetDungeon() const { return Dungeon; }
 bool bRoadRaider=false;
 int32 SaveId=INDEX_NONE;
 float GetRemainingHealth() const { return Health; }
 virtual void RestoreState(float SavedHealth,const FVector& Location);
 virtual void ApplyCoopState(const FVector& At,float Yaw,float HP,bool bTargetable,int32 Clip,float Phase);
 virtual int32 CoopClip() const { return 0; }
 virtual float CoopPhase() const { return 0.f; }
protected:
 bool bCoopReplica=false;
 bool bCoopTargetable=false;
 virtual void UpdateCombat(class ACryptHero* Player,float Dt);
 UPROPERTY(VisibleAnywhere) class USphereComponent* Collision;
 UPROPERTY(VisibleAnywhere) class UStaticMeshComponent* Body;
 int32 Creature=0;
 bool bBoss=false;
 CryptCombat::FCreature Profile=CryptCombat::Creatures[0];
 int32 Dungeon=INDEX_NONE;
 float Health=30.f, Stamina=45.f, Mana=0.f, AttackTimer=0.f;
 float RootTime=0.f, Exposed=0.f;
 float EffectTimer=0.f;
 int32 PoisonTicks=0, BurnTicks=0;
 FVector Home=FVector::ZeroVector;
};
