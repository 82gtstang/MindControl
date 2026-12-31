#include "PassagePlan.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
 using namespace PassagePlan;
 assert(WickLeft(0.)==1. && WickLeft(FuseSeconds*.5)==.5 && WickLeft(FuseSeconds)==0.);
 assert(Soot(-1.)==0. && Soot(0.)==1. && Soot(2.)==1. && Soot(SootSeconds)==0.);
 for(int hz:{15,30,60,120})
 {
  double previous=1.;int firings=0;
  for(int frame=0;frame<hz*14;++frame)
  {
   const double age=frame/double(hz);
   const double left=WickLeft(age);
   assert(left<=previous && left>=0.);
   if(previous>0. && left==0.)++firings;
   previous=left;
   assert(Soot(age)>=Soot(age+1./hz) && Soot(age)>=0.);
  }
  assert(firings==1);
 }
 for(int id=0;id<30;++id)
  for(int side:{-1,1})
   for(int row=0;row<Rows;++row)
   {
    const double edge=Edge(row,side,id);
    assert(edge>0. && edge<Width*.5);
    if(row<7)assert(edge>=170.);
   }
 assert(7*Course>=300.);
 assert(StairWidth>=320. && Drop/Run<std::tan(48.*3.14159265/180.));
 assert(700.-22.5-StairBottom>=100.); // turn off either side of the landing
 assert(StairX+StairWidth*.5<-300.); // table edge on the ground floor
 assert(InReach(true,0.,-Run*.5-100.,0.));
 assert(InReach(true,0.,Run*.5,0.));
 assert(!InReach(true,0.,0.,-Drop) && !InReach(true,0.,0.,Drop));
 for(int side:{-1,1})assert(InReach(false,side*105.,120.,2.));
 assert(!InReach(false,0.,500.,0.) && !InReach(false,300.,0.,0.));
 for(double z:{0.,40.,150.,180.})for(double speed:{120.,260.,385.})
 {
  auto prev=Shard(0.,z,speed);
  assert(prev.z==z);
  for(int i=1;i<=1700;++i)
  {
   const auto p=Shard(i*.001,z,speed);
   assert(std::isfinite(p.z) && p.z>=0. && std::abs(p.z-prev.z)<1.);
   assert(p.seconds>=prev.seconds && p.seconds-prev.seconds<.001001);
   prev=p;
  }
  assert(prev.z==0.);
 }
 std::cout<<"Checked 30 wall profiles, keep stairs, bomb reach and rubble motion\n";
}
