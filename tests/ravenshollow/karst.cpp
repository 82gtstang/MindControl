#include "RavenKarst.h"
#include "RavenPrisonPlan.h"
#include "RavenCavePlan.h"
#include <cassert>
#include <iostream>
#include <vector>

int main()
{
 using namespace RavenKarst;
 int faces=0,outcrops=0,veins=0,links=0,risers=0,vaults=0;
 int batches[19]={};
 std::vector<Pt> first;
 const auto check=[&](const Part& p)
 {
  const int cell=std::max(0,int(-p.y/3600.));
  assert(cell>=0 && cell<19);
  Frame frame(p);
  first.clear();
  int count=0;
  const auto emit=[&](Pt a,Pt b,Pt c,Tint tint)
  {
   assert(tint.finish>0);
   const Pt normal=(b-a).Cross(c-a);
   assert(normal.Dot(normal)>1.e-14);
   for(const auto& v:{a,b,c})
   {
    assert(std::isfinite(v.x+v.y+v.z));
    const Pt local=v-frame.origin;
    assert(std::abs(local.Dot(frame.u))<=p.dx*.5+.001);
    assert(std::abs(local.Dot(frame.v))<=p.dy*.5+.001);
    assert(std::abs(local.Dot(frame.w))<=p.dz*.5+.001);
    first.push_back(v);
   }
   ++faces;++count;++batches[cell];
  };
  RavenKarst::Build(p,emit);
  // A second generation on another sector boundary cannot shuffle the seam.
  std::size_t next=0;
  const auto again=[&](Pt a,Pt b,Pt c,Tint)
  {
   for(const auto& v:{a,b,c})
   {
    const auto d=first.at(next++)-v;
    assert(d.Dot(d)<1.e-14);
   }
  };
  RavenKarst::Build(p,again);
  assert(next==first.size());
  if(p.kind==F::Rock){assert(count>=80);++outcrops;}
  if(p.kind==F::Crystal){assert(count>=24);++veins;}
  if(p.kind==F::Tread){assert(count>=60);++risers;}
  if(p.kind==F::Vault){assert(count==180);++vaults;}
  if(p.kind==F::Bars && p.dz==16. && p.dx+p.dy==14.){assert(count>66);++links;}
  if(p.kind==F::Gate || p.kind==F::Seal || p.kind==F::Ramp)assert(!count);
 };
 RavenPrison::Build(check);
 RavenCave::Build(check);
 assert(veins>105 && outcrops>300 && links==40 && risers==92 && vaults==6);
 int largest=0;
 for(int n:batches){assert(n>0);largest=std::max(n,largest);}
 assert(largest*3<65536);
 std::cout<<outcrops<<" fractured outcrops, "<<veins<<" quartz facets, "<<risers<<" steps, "
          <<faces<<" triangles, peak sector "<<largest*3<<" vertices\n";
}
