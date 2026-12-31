#pragma once
#include "CoreMinimal.h"
#include "CryptCombat.h"

class AActor;
class ACryptGameMode;
class ACryptHero;
class UCryptSaveGame;

namespace TownCombat
{
 void Register(AActor* Person,const FString& Caption,bool Guard,bool Sentry=false);
 float Health(AActor* Person);
 bool Down(const AActor* Person);
 bool Stats(AActor* Person,float& HP,float& Maximum,float& Armor,FString& Duty);
 bool Strike(ACryptHero* Hero,FVector Start,FVector Direction,double Reach,double MinCos,float Power,ECryptDamage Kind,bool bAll=false);
 AActor* ArrowTarget(ACryptHero* Hero,FVector Start,FVector End,FVector& Impact);
 bool Hurt(ACryptHero* Hero,AActor* Person,float Power,ECryptDamage Kind);
 void Blast(ACryptHero* Hero,FVector Center,double Radius,float Power);
 void Pose(AActor* Person,FVector& Feet,double& Heading,double& Cycle,double& Weight);
 void Save(ACryptGameMode* Mode,UCryptSaveGame* Slot);
 void Restore(ACryptGameMode* Mode,const UCryptSaveGame* Slot);
}
