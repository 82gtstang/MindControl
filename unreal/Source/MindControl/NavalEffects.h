#pragma once
#include "CoreMinimal.h"

class UWorld;

namespace NavalEffects
{
 // World-space centimetres. Direction points out of the gun barrel.
 void Muzzle(UWorld* World,const FVector& At,const FVector& Direction);
 void Splash(UWorld* World,const FVector& At);
 void Hit(UWorld* World,const FVector& At);
}
