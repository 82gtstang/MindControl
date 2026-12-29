#include "RavenshollowBanks.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

static double ground(double x,double y)
{
 return -20.-400.*RavenBanks::Cut(x-RavenPlan::Canal(y));
}

int main()
{
 using RavenBanks::Swim;
 assert(!Swim(95.,false) && Swim(96.,false));
 assert(!Swim(75.,true) && Swim(76.,true));
 assert(Swim(85.,true) && !Swim(85.,false));
 // South bank beside the central bridge, estimated from the reported minimap.
 assert(!Swim(-110.-ground(-33556.,-1280.),true));
 for(double y:RavenPlan::Bridges)
 {
  const double center=RavenPlan::Canal(y);
  assert(ground(center,y)==-420.);
  for(double side:{-1.,1.}) assert(ground(center+side*940.,y)==-20.);
 }

 // Follow the water out to both lips, away from the harbor and end blends.
 double maxGrade=0.;
 for(double y=-6400.;y<=10500.;y+=100.)
 {
  const double center=RavenPlan::Canal(y);
  for(double side:{-1.,1.})
  {
   bool swimming=true;
   double previous=-420.;
   for(int d=0;d<=690;d+=5)
   {
    const double z=ground(center+side*d,y);
    assert(z>=previous && z<=-20.);
    previous=z;
    const bool next=Swim(-110.-z,swimming);
    if(d<=150) assert(next && z==-420.);
    if(swimming && !next) assert(d<580 && z<-110.);
    assert(!next || swimming);
    swimming=next;
   }
   assert(!swimming && previous==-20.);
  }
  // The bends add a Y gradient. Check both A-C-B and B-C-D triangle
  // normals at representative terrain grid spacings, including sparse rows.
  for(double dy:{100.,150.,300.}) for(double dx:{25.,100.})
   for(double x=center-950.;x<center+950.;x+=dx)
   {
    const double a=ground(x,y), b=ground(x+dx,y);
    const double c=ground(x,y+dy), d=ground(x+dx,y+dy);
    maxGrade=std::max({maxGrade,std::hypot((b-a)/dx,(c-a)/dy),
                       std::hypot((d-c)/dx,(d-b)/dy)});
   }
 }
 const double angle=std::atan(maxGrade)*180./std::acos(-1.);
 assert(angle<48.);
 std::cout<<"Canal exits on both banks passed, steepest sampled triangle "<<angle<<" degrees\n";
}
