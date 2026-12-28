#include "HerbPortrait.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <iterator>

int main(int argc,char** argv)
{
 HerbPortrait::Album album;
 std::vector<uint8_t> bytes;
 if(argc>1)
 {
  std::ifstream input(argv[1],std::ios::binary);
  bytes.assign(std::istreambuf_iterator<char>(input),{});
 }
 else
 {
  // Small asymmetric test mesh for CI machines without Blender.
  bytes.resize(8+512*1024*6,130);
  std::memcpy(bytes.data(),"MCBK0001",8);
  const auto write=[&](const void* src,size_t len)
  {
   const auto* p=static_cast<const uint8_t*>(src);
   bytes.insert(bytes.end(),p,p+len);
  };
  uint32_t size[]={3,3};
  uint16_t index[]={0,1,2};
  HerbPortrait::Vertex triangle[]={{{-.4f,0,0},{0,0,1},0,0},{{.5f,.3f,.1f},{0,0,1},1,0},{{-.2f,1,.1f},{0,0,1},0,1}};
  for(int i=0;i<Spellcraft::Wood;++i)
  {
   write(size,sizeof(size));write(triangle,sizeof(triangle));write(index,sizeof(index));
  }
 }
 assert(!bytes.empty());
 assert(!album.load(nullptr,0));
 assert(!album.load(bytes.data(),bytes.size()-1));
 assert(album.load(bytes.data(),bytes.size()));
 constexpr int side=128;
 std::vector<uint8_t> a(side*side*4),b(a.size());
 assert(!album.render(-1,side,0,0,a.data()) && !album.render(Spellcraft::Wood,side,0,0,a.data()));
 for(int i=0;i<Spellcraft::Wood;++i)
 {
  assert(album.render(i,side,0,0,a.data()) && album.render(i,side,1.2f,.4f,b.data()));
  assert(a!=b);
  int opaque=0;
  for(int p=3;p<int(a.size());p+=4)opaque+=a[p]!=0;
  assert(opaque>100 && opaque<side*side);
 }
 std::cout<<"3D inspection: all 15 views rotate, transparent margins preserved.\n";
}
