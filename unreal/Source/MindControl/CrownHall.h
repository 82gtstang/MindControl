#pragma once
#include "BlenderScenery.h"
#include "RavenCitadelPlan.h"

namespace CrownHall
{
inline bool Spawn(AActor* fort,USceneComponent* root)
{
 const FVector place(0.,0.,RavenCitadel::Lookout);
 if(!BlenderScenery::Spawn(fort,root,TEXT("CrownHall/Hall.bin"),place,15000.f,BlenderScenery::Kind::Building))
  return false;
 BlenderScenery::SpawnTextured(fort,root,16,place,15000.f);
 return true;
}
}
