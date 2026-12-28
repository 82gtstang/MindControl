#pragma once
#include "Spellcraft.h"
#include <cstdint>
#include <cstring>

// The page plays a capture of SpellAnimation::sample in a practice courtyard.
// Files contain a spell ID and a little-endian table of JPEG byte offsets.
// Independent frames allow instant replay, or skipping straight to the right
// frame after a slow tick. No actors, world timers or casting calls are involved.
namespace SpellPreview
{
 inline constexpr int Width=576, Height=260, Frames=66, Fps=30;
 inline constexpr double LoopSeconds=double(Frames)/Fps+.4;
 inline constexpr size_t Header=12+(Frames+1)*4;
 struct Clip
 {
  uint32_t offsets[Frames+1]={};
  bool load(const uint8_t* src,size_t size,int index)
  {
   if(!Spellcraft::known(index) || !src || size<Header || std::memcmp(src,"MCPV0001",8)!=0)return false;
   const auto word=[src](size_t pos)
   {
    return uint32_t(src[pos]) | uint32_t(src[pos+1])<<8 | uint32_t(src[pos+2])<<16 | uint32_t(src[pos+3])<<24;
   };
   if(word(8)!=uint32_t(index))return false;
   for(int j=0;j<=Frames;++j)offsets[j]=word(12+4*j);
   if(offsets[0]!=Header || offsets[Frames]!=size)return false;
   for(int i=0;i<Frames;++i)
   {
    const size_t a=offsets[i],b=offsets[i+1];
    if(b>size || b<=a || b-a<4 || src[a]!=0xff || src[a+1]!=0xd8 || src[b-2]!=0xff || src[b-1]!=0xd9)return false;
   }
   return true;
  }
 };

 struct Playback
 {
  int spell=-1;
  uint32_t revision=0;
  double start=0.;
  int frame(int index,uint32_t selection,double now)
  {
   if(!Spellcraft::known(index) || !std::isfinite(now))return -1;
   if(index!=spell || selection!=revision || now<start)
   {
    spell=index;
    revision=selection;
    start=now;
   }
   const double elapsed=std::fmod(now-start,LoopSeconds);
   return std::min(int(elapsed*Fps),Frames-1);
  }
 };
}
