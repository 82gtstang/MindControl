#include "RavenshollowSurface.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <set>
#include <utility>
#include <vector>

struct Point { double x,y; };

int main()
{
 using RavenSurface::Offshore;
 assert(Offshore(1.1)==0. && Offshore(.95)==0.);
 assert(Offshore(.45)==1. && Offshore(0.)==1.);
 assert(std::abs(Offshore(.7)-.5)<1.e-10);
 for(int i=1;i<=11000;++i)
 {
  const double r=i*.0001;
  const double delta=Offshore(r-.0001)-Offshore(r);
  assert(delta>=-1.e-12 && delta<.00038);
 }
 // The ship and far water have full exposure. Neither the banks nor the canal do.
 assert(Offshore(std::sqrt(RavenPlan::Harbor2({-37200.,-10500.})))==1.);
 assert(Offshore(std::sqrt(RavenPlan::Harbor2({RavenPlan::Canal(-6400.),-6400.})))==0.);
 for(double crossing:RavenPlan::Bridges)
 {
  assert(RavenSurface::BridgeLight(crossing)==0.);
  assert(RavenSurface::BridgeLight(crossing+440.)==1.);
 }
 std::vector<Point> points;
 std::set<std::pair<double,double>> positions;
 std::map<std::pair<int,int>,int> edges;
 int faces=0;
 RavenSurface::Build([&](double x,double y,double u,double v,double gain,double shade)
 {
  assert(positions.emplace(x,y).second);
  assert(std::abs((x-RavenPlan::Canal(y))-(u-.5)*1240.)<1.e-7);
  assert(std::abs(y-RavenPlan::RiverWest-1000.*v)<1.e-7);
  assert(gain>=0. && gain<=1. && shade>=0. && shade<=1.);
  points.push_back({x,y});
  return int(points.size()-1);
 },[&](int i,int j,int k)
 {
  const auto a=points.at(i),b=points.at(j),c=points.at(k);
  assert((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)<-1.);
  for(auto e:{std::minmax(i,j),std::minmax(j,k),std::minmax(k,i)})
   assert(++edges[e]<=2);
  ++faces;
 });
 // A single disk with no duplicate vertices, inner holes or open inlet edge.
 assert(int(points.size())-int(edges.size())+faces==1);
 assert(points.size()<65536 && points.size()>40000);
 for(const auto& e:edges)
 {
  if(e.second==2) continue;
  const auto a=points[e.first.first], b=points[e.first.second];
  const double x=(a.x+b.x)*.5,y=(a.y+b.y)*.5;
  assert(RavenPlan::Harbor2({x,y})>=1.04*1.04);
  assert(!RavenPlan::InChannel({x,y},615.) || y==RavenPlan::RiverEast);
 }
 std::cout<<points.size()<<" shared vertices, "<<faces<<" faces, one continuous harbor and canal\n";
}
