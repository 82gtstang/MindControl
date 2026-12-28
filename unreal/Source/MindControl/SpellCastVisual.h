#pragma once
#include "CoreMinimal.h"

class ACryptHero;
namespace SpellCastVisual
{
 void Play(ACryptHero* Caster,int32 Spell,const TArray<FVector>& ImpactPoints);
}
