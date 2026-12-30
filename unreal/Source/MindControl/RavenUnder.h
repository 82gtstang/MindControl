#pragma once

// Local centimetres relative to the keep. The same dimensions drive the
// underground meshes, their collision bodies and the clearance tests.
namespace RavenUnder
{
enum class Finish { Stone, Paving, Iron, Wood, Rock, Ramp, Trim, Bars, Plank, Tread, Boulder, Crystal, Flame, Gate, Seal, Vault, Basket, Hawser, Strap, Pennon, Count };
struct Part {Finish kind; double x,y,z,dx,dy,dz,yaw=0.,pitch=0.,roll=0.;};
inline constexpr bool Solid(Finish kind)
{
 return kind<=Finish::Ramp || kind==Finish::Gate || kind==Finish::Seal;
}
}
