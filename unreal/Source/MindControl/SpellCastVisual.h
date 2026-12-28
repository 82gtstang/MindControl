#pragma once
#include "CoreMinimal.h"

class ACryptHero;
namespace SpellCastVisual
{
 struct FPlayback;
 void PlaySkill(ACryptHero* Caster,TWeakPtr<FPlayback>& Active,int32 Skill,int32 Tier,const FVector& Target,bool bFromStart,float Rate=1.f);
 void Play(ACryptHero* Caster,int32 Spell,const TArray<FVector>& ImpactPoints);
}
