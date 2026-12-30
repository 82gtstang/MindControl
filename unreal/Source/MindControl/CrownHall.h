#pragma once
#include "BlenderScenery.h"
#include "RavenCitadelPlan.h"

namespace CrownHall
{
inline bool Spawn(AActor* fort,USceneComponent* root)
{
 return BlenderScenery::Spawn(fort,root,TEXT("CrownHall/Hall.bin"),
                                FVector(0.,0.,RavenCitadel::Lookout),15000.f,BlenderScenery::Kind::Building);
}
}
