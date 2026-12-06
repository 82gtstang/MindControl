#pragma once
#include "CoreMinimal.h"
namespace CryptPrecision
{
 inline FVector2D RadialStick(FVector2D Raw)
 {
  const double Length=Raw.Size();
  constexpr double DeadZone=.055;
  if(Length<=DeadZone) return FVector2D::ZeroVector;
  const double Strength=FMath::Pow(FMath::Clamp((Length-DeadZone)/(1.-DeadZone),0.,1.),1.45);
  return Raw*(Strength/Length);
 }
 inline float CameraAxis(float Raw)
 {
  const float Strength=FMath::Clamp((FMath::Abs(Raw)-.045f)/.955f,0.f,1.f);
  return FMath::Sign(Raw)*FMath::Pow(Strength,1.65f);
 }
}
