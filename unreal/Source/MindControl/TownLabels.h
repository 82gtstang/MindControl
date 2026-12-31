#pragma once
#include "TownNames.h"
#include "TownCombat.h"
#include "CryptGameMode.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

namespace TownLabels
{
// Only the ordinary resident spawn sites opt in. Unique captions replace stale
// weak references when a streamed market returns. Stock and quest tags stay intact.
inline void Register(AActor* Person,const char* Name,const TCHAR* Role=nullptr,bool Sentry=false)
{
 if(!Person) return;
 if(auto* Mode=Person->GetWorld()->GetAuthGameMode<ACryptGameMode>())
 {
  FString Caption=UTF8_TO_TCHAR(Name);
  if(Role) { Caption+=TEXT("  /  "); Caption+=Role; }
  Mode->NamedResidents.Add(Caption,TWeakObjectPtr<AActor>(Person));
  TownCombat::Register(Person,Caption,Role && FCString::Strcmp(Role,TEXT("Guard"))==0,Sentry);
 }
}

inline bool Project(const APlayerController* PC,const AActor* Person,float W,float H,FVector& Head,FVector2D& Pin)
{
 if(!Person || Person->IsHidden() || TownCombat::Down(Person)) return false;
 FVector Center,Extent;
 Person->GetActorBounds(false,Center,Extent);
 Head=Center+FVector(0.,0.,Extent.Z+8.);
 return PC->ProjectWorldLocationToScreen(Head,Pin) &&
        Pin.X>.15*W && Pin.X<.83*W && Pin.Y>.12*H && Pin.Y<.8*H;
}

// Limit obstruction tests to a single trace every 0.2 s, even in a busy plaza.
inline void Select(APlayerController* PC,const AActor* Hero,float W,float H,
                   TWeakObjectPtr<AActor>& Target,FString& Caption)
{
 Target.Reset();
 auto* World=PC->GetWorld();
 const auto* Mode=World->GetAuthGameMode<ACryptGameMode>();
 if(!Mode) return;
 const FVector Here=Hero->GetActorLocation();
 double Best=500.*500.;
 FVector Head=FVector::ZeroVector;
 const FString* Label=nullptr;
 for(const auto& Entry:Mode->NamedResidents)
 {
  auto* Person=Entry.Value.Get();
  if(!Person) continue;
  const double Dist=FVector::DistSquared(Here,Person->GetActorLocation());
  if(Dist>=Best) continue;
  FVector Top;
  FVector2D Pin;
  if(!Project(PC,Person,W,H,Top,Pin)) continue;
  Best=Dist;
  Head=Top;
  Target=Person;
  Label=&Entry.Key;
 }
 if(!Label) return;
 FVector Eye;
 FRotator Facing;
 PC->GetPlayerViewPoint(Eye,Facing);
 FCollisionQueryParams Query(SCENE_QUERY_STAT(ResidentSight),false,Hero);
 Query.AddIgnoredActor(Target.Get());
 if(World->LineTraceTestByChannel(Eye,Head-FVector(0.,0.,32.),ECC_Visibility,Query)) Target.Reset();
 else Caption=*Label;
}
}
