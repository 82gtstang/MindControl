#pragma once
#include "RavenshollowPlan.h"

namespace RavenBanks
{
// Fraction of the 400 cm cut between town level and the bed. Retain the
// deep channel and dry rim. Ease just the ends of a constant-grade bank so
// even the outside of a bend stays below the hero's 48 degree walking limit.
inline double Cut(double offset)
{
 constexpr double Bed=150., Rim=690., Ease=42.;
 constexpr double Run=Rim-Bed-Ease;
 const double distance=std::abs(offset);
 if(distance<=Bed) return 1.;
 if(distance>=Rim) return 0.;
 if(distance<Bed+Ease) return 1.-RavenPlan::Sq(distance-Bed)/(2.*Ease*Run);
 if(distance>Rim-Ease) return RavenPlan::Sq(Rim-distance)/(2.*Ease*Run);
 return (Rim-distance-Ease*.5)/Run;
}

// Stand before the capsule runs into the slope. Require deeper water to
// start swimming again so small changes of direction don't flicker the mode.
inline bool Swim(double depth,bool swimming)
{
 return depth>(swimming?75.:95.);
}
}
