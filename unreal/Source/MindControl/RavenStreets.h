#pragma once
#include "RavenshollowPlan.h"
#include <vector>
#include <algorithm>

namespace RavenPlan
{
struct Plot {Point lo,hi;};
struct Lane {Point a,b; double width;};
inline bool Contains(Plot box,Point p,double pad)
{
 return p.x>=box.lo.x-pad && p.x<=box.hi.x+pad && p.y>=box.lo.y-pad && p.y<=box.hi.y+pad;
}
inline double Segment2(Point p,Point a,Point b)
{
 const double x=b.x-a.x,y=b.y-a.y;
 const double t=std::clamp(((p.x-a.x)*x+(p.y-a.y)*y)/std::max(1.,x*x+y*y),0.,1.);
 return Dist2(p,{a.x+t*x,a.y+t*y});
}
inline bool OnBridge(Point p,double offset)
{
 for(double y:Bridges) if(std::abs(p.y-y)<=offset) return true;
 return false;
}
inline bool StreetBlocked(Point p,const std::vector<Plot>& plots)
{
 const bool quay=p.x<=-35000. && p.y>=-6900. && p.y<=-4700.;
 if(p.y>SideAt(EastWall,p.x)-360. || (!quay && p.y<SideAt(WestWall,p.x)+360.)) return true;
 if(std::max(std::abs(p.x-Castle.x),std::abs(p.y))<2070. || Harbor2(p)<1.10 ||
    (InChannel(p,1010.) && !OnBridge(p,100.))) return true;
 if(Dist2(p,Market)<Sq(600.)) return true;
 for(int i=0;i<8;i++) if(Dist2(p,Stall(i))<Sq(320.)) return true;
 for(auto t:WestWall) if(Dist2(p,t)<Sq(480.)) return true;
 for(auto t:EastWall) if(Dist2(p,t)<Sq(480.)) return true;
 for(auto box:plots) if(Contains(box,p,155.)) return true;
 return false;
}

// Route construction and NPC trips use the same grid, including the diagonal corner rule.
class Streets
{
 static constexpr int NX=170, NY=117, Count=NX*NY;
 static constexpr unsigned char Closed=0, Open=1, Paved=2;
 std::vector<unsigned char> cells;
 static Point Pos(int i) {return {-38800.+(i%NX)*200.,-11600.+(i/NX)*200.};}
 int Nearest(Point p,unsigned char minimum) const
 {
  int result=-1;
  double best=1.e18;
  for(int i=0;i<Count;++i) if(cells[i]>=minimum)
  {
   const double d=Dist2(p,Pos(i));
   if(d<best) {best=d;result=i;}
  }
  return result;
 }
 std::vector<int> Path(int start,int goal) const
 {
  if(start<0) return {};
  std::vector<int> parent(Count,-1), queue;
  queue.reserve(Count);
  parent[start]=start;queue.push_back(start);
  const auto pass=goal<0?Open:Paved;
  for(std::size_t h=0;h<queue.size();++h)
  {
   const int i=queue[h];
   if(i==goal || (goal<0 && cells[i]==Paved))
   {
    std::vector<int> result;
    for(int j=i;;j=parent[j]) {result.push_back(j);if(j==start) break;}
    std::reverse(result.begin(),result.end());
    return result;
   }
   for(int delta:{1,-1,NX,-NX,NX+1,NX-1,-NX+1,-NX-1})
   {
    const int j=i+delta;
    if(j<0 || j>=Count || std::abs(i%NX-j%NX)>1 || parent[j]>=0 || cells[j]<pass) continue;
    const int dx=j%NX-i%NX;
    if(dx && delta!=dx && (cells[i+dx]==Closed || cells[j-dx]==Closed)) continue;
    parent[j]=i;queue.push_back(j);
   }
  }
  return {};
 }
public:
 std::vector<Lane> lanes;
 explicit Streets(const std::vector<Plot>& plots):cells(Count,Open)
 {
  for(int i=0;i<Count;++i)
  {
   const Point p=Pos(i);
   if(StreetBlocked(p,plots)) cells[i]=Closed;
   else if(Dist2(p,Market)<=Sq(1880.)) cells[i]=Paved;
  }
 }
 bool Connect(Point p,double width)
 {
  const int start=Nearest(p,Open);
  const auto route=Path(start,-1);
  if(route.empty() || Dist2(p,Pos(start))>Sq(350.)) return false;
  if(Dist2(p,Pos(start))>4.) lanes.push_back({p,Pos(start),width});
  // Merge consecutive collinear tiles so long avenues need only one instance.
  std::vector<Point> points{Pos(start)};
  for(std::size_t k=0;k<route.size();)
  {
   cells[route[k]]=Paved;
   if(k+1==route.size()) break;
   const auto first=k++;
   const int step=route[k]-route[first];
   while(k+1<route.size() && route[k+1]-route[k]==step) cells[route[k++]]=Paved;
   points.push_back(Pos(route[k]));
  }
  // Ease turns within the footprint of the road, keeping junctions and crossings fixed.
  Point last=points.front();
  for(std::size_t k=1;k+1<points.size();++k)
  {
   const Point a=points[k-1],b=points[k],c=points[k+1];
   const auto mix=[](Point u,Point v,double t){return Point{u.x+t*(v.x-u.x),u.y+t*(v.y-u.y)};};
   const double r=InChannel(b,1100.)?0.:std::min(166.,.43*std::sqrt(std::min(Dist2(a,b),Dist2(b,c))));
   const Point begin=mix(b,a,r/std::sqrt(Dist2(a,b))),end=mix(b,c,r/std::sqrt(Dist2(b,c)));
   lanes.push_back({last,begin,width});
   last=begin;
   if(r>0.) for(int j=1;j<=3;++j)
   {
    const double t=j/3.;
    const Point next=mix(mix(begin,b,t),mix(b,end,t),t);
    lanes.push_back({last,next,width});last=next;
   }
  }
  if(points.size()>1) lanes.push_back({last,points.back(),width});
  return true;
 }
 bool Arteries()
 {
  bool ok=Connect(Gate,500.);
  ok=Connect({-10600,0},480.) && ok;
  for(double y:Bridges) if(y!=0.)
  {
   // Start on the bridge so all four channels have paved access to both banks.
   ok=Connect({Canal(y),y},300.) && ok;
   ok=Connect({Canal(y)-1200.,y},300.) && ok;
  }
  for(double x:{-35900.,-37200.,-38500.})
  {
   ok=Connect({x,-6800},260.) && ok;
   lanes.push_back({{x,-6800},{x,-7050},260.});
  }
  return ok;
 }
 bool Link(Point threshold,Point outside)
 {
  lanes.push_back({threshold,outside,200.});
  return Connect(outside,220.);
 }
 std::vector<Point> Commute(Point a,Point b) const
 {
  std::vector<Point> result;
  for(int i:Path(Nearest(a,Paved),Nearest(b,Paved))) result.push_back(Pos(i));
  return result;
 }
};
}
