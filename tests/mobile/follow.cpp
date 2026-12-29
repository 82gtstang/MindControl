#include "TravelCamera.h"
#include "MeleeMovement.h"
#include <cassert>
#include <cmath>
#include <iostream>

static double distance(double a,double b){return std::abs(std::remainder(a-b,360.));}

int main()
{
 const double rad=std::acos(-1.)/180.;
 for(int fps:{15,24,30,60,90,120})
 {
  const double dt=1./fps;
  for(double start:{-179.,0.,179.})for(int offset=-135;offset<=180;offset+=45)
  {
   TravelCamera::Follow camera;
   const double target=start+offset,right=std::sin(offset*rad),forward=std::cos(offset*rad);
   double view=start;
   for(int i=0;i<5*fps;++i)
   {
    const double last=view;
    view=camera.update(view,right,forward,dt);
    assert(distance(last,view)<=260.*dt+1e-6);
    assert(distance(view,target)<=distance(last,target)+1e-6);
    // Slide and Roll must use the same world direction even mid-turn.
    const double basis=camera.basis(view)*rad;
    const auto move=MeleeMovement::direction(right,forward,{std::cos(basis),std::sin(basis)},{0,0},{1,0});
    assert(distance(std::atan2(move.y,move.x)/rad,target)<1e-5);
    if(i>=2*fps)assert(distance(view,target)<.1);
   }
   assert(distance(camera.update(view,.02,-.02,dt),view)<1e-6);
   assert(distance(camera.basis(view),view)<1e-6);
   const double next=camera.update(view,1.,0.,dt);
   assert(distance(camera.basis(next),view)<1e-6);
   assert(distance(camera.update(next,0.,0.,dt),next)<1e-6);
   assert(distance(camera.basis(next),next)<1e-6);
  }

  TravelCamera::Follow camera;
  double yaw=0.;
  for(int i=0;i<2*fps;++i)yaw=camera.update(yaw,1.,0.,dt);
  // Rolling the stick back to the top should keep the new heading.
  for(int i=1;i<=fps;++i)
  {
   const double angle=90.*rad*(1.-i*dt);
   yaw=camera.update(yaw,std::sin(angle),std::cos(angle),dt);
   assert(distance(yaw,90.)<1.);
  }
  // Without releasing, keep sweeping past the top to a full left turn.
  for(int i=1;i<=fps;++i)
  {
   const double angle=-90.*rad*i*dt;
   yaw=camera.update(yaw,std::sin(angle),std::cos(angle),dt);
  }
  for(int i=0;i<fps;++i)yaw=camera.update(yaw,-1.,0.,dt);
  assert(distance(yaw,0.)<1.);

  camera.reset();
  yaw=camera.update(179.,1.,0.,dt);
  assert(distance(yaw,179.)>0. && distance(yaw,179.)<90.);
  camera.manualLook();
  const double adjusted=camera.update(yaw+12.,1.,0.,dt);
  assert(distance(adjusted,yaw+12.)<1e-6);
  assert(distance(camera.basis(adjusted),179.+12.)<1e-6);
  camera.reset();
  for(int i=0;i<fps;++i)assert(distance(camera.update(50.,1.,0.,dt,false),50.)<1e-6);
  camera.reset();
  camera.manualLook();
  for(int i=1;i*dt<=.6;++i)assert(distance(camera.update(50.,1.,0.,dt),50.)<1e-6);
  yaw=50.;
  for(int i=0;i<2*fps;++i)yaw=camera.update(yaw,1.,0.,dt);
  assert(distance(yaw,140.)<.1);
  // A right-stick adjustment mid-run gets priority without adding another 90 degrees.
  camera.manualLook();
  yaw=camera.update(yaw+15.,1.,0.,dt);
  assert(distance(yaw,155.)<.1 && distance(camera.basis(yaw)+90.,155.)<.1);

  // A little side-to-side thumb movement should never accumulate into a circle.
  camera.reset();
  yaw=0.;
  for(int i=0;i<5*fps;++i)
  {
   const double angle=(90.+2.*std::sin(720.*rad*i*dt))*rad;
   yaw=camera.update(yaw,std::sin(angle),std::cos(angle),dt);
   if(i>=2*fps)assert(distance(yaw,90.)<3.);
  }
  camera.reset();
  yaw=0.;
  for(int i=0;i<5*fps;++i)
  {
   const double angle=(2.+5.*std::sin(720.*rad*i*dt))*rad;
   yaw=camera.update(yaw,std::sin(angle),std::cos(angle),dt);
   assert(distance(yaw,2.)<6.);
  }
 }
 std::cout<<"Travel camera passed eight headings, wrap, held travel, manual look, release and dodge checks at six frame rates.\n";
}
