#include "SpellPreview.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main()
{
 using namespace SpellPreview;
 Playback clock;
 Clip clip;
 assert(clock.frame(-1,0,0.)==-1);
 assert(clock.frame(Spellcraft::SpellCount,0,0.)==-1);
 assert(!clip.load(nullptr,0,0));
 for(int i=0;i<Spellcraft::SpellCount;++i)
 {
  const std::string path="unreal/Content/SpellBook/Cast"+std::string(i<10?"0":"")+std::to_string(i)+".bin";
  std::ifstream input(path,std::ios::binary);
  assert(input);
  std::vector<uint8_t> bytes(std::istreambuf_iterator<char>{input},{});
  assert(!clip.load(bytes.data(),bytes.size(),(i+1)%Spellcraft::SpellCount));
  assert(!clip.load(bytes.data(),bytes.size()-1,i));
  assert(clip.load(bytes.data(),bytes.size(),i));
  const double selected=i*10.;
  // All spells play even at level 1 with an empty pouch. A tap on the
  // selected row or opening the larger view restarts the same clip.
  assert(clock.frame(i,0,selected)==0);
  for(int j=0;j<Frames;++j)
  {
   const double t=(j+.25)/Fps;
   assert(clock.frame(i,0,selected+t)==j);
   assert(clip.offsets[j+1]>clip.offsets[j]+100);
  }
  assert(clock.frame(i,0,selected+LoopSeconds-.005)==Frames-1);
  assert(clock.frame(i,0,selected+LoopSeconds+.005)==0);
  assert(clock.frame(i,0,selected+LoopSeconds+.51)==15);
  assert(clock.frame(i,1,selected+4.)==0);
  assert(clock.frame(i,1,selected+4.51)==15);
  assert(clock.frame(i,2,selected+5.)==0);
  // Invalid JPEG marker, bad offset, or short header must not reach the decoder.
  bytes[clip.offsets[10]]=0;
  assert(!clip.load(bytes.data(),bytes.size(),i));
  bytes[clip.offsets[10]]=0xff;
  for(int n=16;n<20;++n)bytes[n]=0xff;
  assert(!clip.load(bytes.data(),bytes.size(),i));
  assert(!clip.load(bytes.data(),Header-1,i));
 }
 std::cout<<Spellcraft::SpellCount<<" preview clips, "<<Frames*Spellcraft::SpellCount
          <<" indexed frames. Selection, restart, loop, and malformed clip tests passed.\n";
}
