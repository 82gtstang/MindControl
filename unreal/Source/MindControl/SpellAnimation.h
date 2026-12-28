#pragma once
#include "Spellcraft.h"
#include <vector>

// World-space strokes in metres, relative to the caster's feet. The same
// deterministic sampler drives both the mobile mesh and the animation reel.
namespace SpellAnimation
{
 constexpr float Tau=6.28318530718f, Duration=1.84f;
 constexpr int Limit=896;
 struct V
 {
  float x=0,y=0,z=0;
  V operator+(V p)const{return {x+p.x,y+p.y,z+p.z};}
  V operator-(V p)const{return {x-p.x,y-p.y,z-p.z};}
  V operator*(float k)const{return {x*k,y*k,z*k};}
 };
 struct Stroke {V a,b;float radius;V tint;};
 using Frame=std::vector<Stroke>;
 inline V up(float z){return {0,0,z};}
 inline V radial(float a,float r,float z){return {r*std::cos(a),r*std::sin(a),z};}
 inline V between(V a,V b,float t){return a+(b-a)*t;}
 inline float sat(float x){return std::clamp(x,0.f,1.f);}
 inline float ramp(float t,float start,float end)
 {
  const float x=sat((t-start)/(end-start));return x*x*(3.f-2.f*x);
 }
 inline float pulse(float t,float start,float peak,float end)
 {return ramp(t,start,peak)*(1.f-ramp(t,peak,end));}
 inline float rand01(unsigned i)
 {
  i+=15883u;i=(i^(i>>16))*0x7feb352du;i=(i^(i>>15))*0x846ca68bu;
  return float((i^(i>>16))&65535u)/65535.f;
 }
 inline constexpr V Honey{1.f,.46f,.068f},Sun{1.f,.83f,.39f},Leaf{.078f,.92f,.31f},
  Ice{.28f,.69f,1.f},Pearl{.70f,.95f,1.f},Aqua{.035f,.87f,.78f},Plum{.47f,.059f,1.f},
  Lilac{.68f,.37f,1.f},Flame{1.f,.135f,.012f},Crimson{1.f,.018f,.083f};
 inline constexpr V Palette[]={Flame,Leaf,Aqua,Honey,Ice,Flame,Ice,{.41f,1.f,.04f},Plum,Crimson,Sun,{.2f,.32f,1.f}};
 static_assert(sizeof(Palette)/sizeof(*Palette)==Spellcraft::SpellCount);

 struct Painter
 {
  Frame& strokes;
  void line(V a,V b,float radius,V rgb)
  {
   if(strokes.size()>=Limit || radius<.0005f || std::max({rgb.x,rgb.y,rgb.z})<.004f)return;
   strokes.push_back({a,b,radius,{sat(rgb.x),sat(rgb.y),sat(rgb.z)}});
  }
  void glow(V p,float radius,V rgb){line(p,p,radius,rgb);}
  void star(V p,float size,V rgb)
  {
   glow(p,size*1.6f,rgb*.36f);glow(p,size*.46f,rgb);
   line(p-up(size),p+up(size),size*.105f,rgb);
   const V span{size*.56f,size*.52f,0};
   line(p-span,p+span,size*.11f,rgb);
  }
  template<class Curve>
  void trail(int segments,Curve at,float width,V rgb,bool taper=false)
  {
   V prev=at(0.f);
   for(int i=1;i<=segments;++i)
   {
    const float u=float(i)/segments;
    const V p=at(u);
    const float f=taper?.08f+.92f*u:1.f;
    line(prev,p,width*f,rgb*f);prev=p;
   }
  }
  void halo(V p,float r,float width,V col,int steps=40,float wave=0.f,float phase=0.f)
  {
   if(r<=.003f)return;
   trail(steps,[&](float u){return p+radial(Tau*u,r,wave*std::sin(phase+Tau*3*u));},width,col);
  }
  void drift(V base,float t,float life,float spread,float height,V color,int count)
  {
   for(int i=0;i<count;++i)
   {
    const float u=(t-.34f*life*rand01(i*7))/(life*(.36f+.30f*rand01(i*5)));
    if(u<=0 || u>=1)continue;
    const float a=2.39996f*i+.8f*u,r=spread*(.27f+.72f*rand01(i+754));
    const V p=base+radial(a,r*(1.f-.21f*u),height*u);
    const float fade=pulse(u,0,.3f,1.f);
    if(i%6==1)star(p,.10f*fade,color*fade);
    else glow(p,(.017f+.044f*rand01(i+13))*fade,color*fade);
   }
  }
  void burst(V center,float t,float scale,V col)
  {
   if(t<0 || t>1.1f)return;
   glow(center,scale*.76f,col*(1.f-ramp(t,0,.35f)));
   for(int i=0;i<36;++i)
   {
    const float life=.35f+.72f*rand01(i+411);
    if(t>=life)continue;
    const V velocity=radial(i*2.39996f,.46f+1.81f*rand01(i),3.5f*rand01(i+31)-.71f);
    const auto pos=[&](float x){return center+(velocity*x-up(2.35f*x*x))*scale;};
    const V p=pos(t),color=col*(1-ramp(t,0,life));
    if(p.z<0)continue;
    line(pos(std::max(0.f,t-.053f)),p,.021f*scale,color);
    glow(p,.05f*scale,color);
   }
  }
  void arc(V from,V to,float t,int seed,V color,float strength)
  {
   if(strength<.01f)return;
   const int tick=int(t*13.f);
   const V d=to-from;
   const float size=std::min(1.f,.28f*std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z));
   V prev=from;
   for(int i=1;i<=16;++i)
   {
    const unsigned k=(seed+tick*19+i)*71u;
    const V jitter={(rand01(k)-.5f)*.32f,(rand01(k+1)-.5f)*.45f,(rand01(k+2)-.5f)*.44f};
    const V p=from+d*(i/16.f)+jitter*(i==16?0.f:size);
    line(prev,p,.125f,color*(.48f*strength));
    line(prev,p,.031f,Pearl*strength);
    if(i%4==2)
    {
     const V tip=p+d*.15f+jitter*(size*2.3f);
     const V joint=between(p,tip,.54f)+V{.02f,-.08f,.05f};
     line(p,joint,.024f,color*strength);line(joint,tip,.012f,color*(.7f*strength));
    }
    prev=p;
   }
  }
 };

 // History in the effect's frame of reference. The projectile keeps its
 // launch point even while the player is running or lowering their wrists.
 struct Palms
 {
  static constexpr int Steps=6;
  V right[Steps]{},left[Steps]{},launch{};
  int size=0;
  float last=-1.f;
  bool released=false;
  void record(float t,V r,V l)
  {
   if(t<last || t-last>.18f)size=0;
   if(t<last)released=false;
   if(!size || t>last+.015f)
   {
    size=std::min(size+1,Steps);
    for(int j=size-1;j>0;--j){right[j]=right[j-1];left[j]=left[j-1];}
    last=t;
   }
   right[0]=r;left[0]=l;
   if(!released){launch=r;released=t>=.36f;}
  }
 };

 inline void flourish(Painter& draw,const Palms& hands,float age,V tint)
 {
  const float glow=pulse(age,.015f,.35f,.79f);
  if(!hands.size || glow<.001f)return;
  for(int side=0;side<2;++side)
  {
   const V* path=side?hands.left:hands.right;
   const V color=side?between(tint,Pearl,.26f):tint;
   const V center=path[0];
   for(int j=1;j<hands.size;++j)
   {
    const V d=path[j]-path[j-1];
    const float len2=d.x*d.x+d.y*d.y+d.z*d.z;
    if(len2>.49f)break;
    if(len2<.00001f)continue;
    const float u=1.f-float(j)/Palms::Steps;
    draw.line(path[j-1],path[j],.090f*u,color*(glow*u*.7f));
    draw.line(path[j-1],path[j],.032f*u,Pearl*(glow*u*.42f));
   }
   draw.glow(center,.226f*glow,color*(glow*.92f));
   draw.star(center,.099f*glow,between(color,Sun,.4f)*glow);
   for(int k=0;k<7;++k)
   {
    const float a=k*2.4f+(side?-1.f:1.f)*age*12.f;
    const float distance=.07f+.085f*(1.f-glow);
    draw.glow(center+radial(a,distance,.112f*std::sin(2*a)),.025f*glow,color*glow);
   }
  }
  const float crest=pulse(age,.27f,.37f,.54f);
  if(crest>0.f)
  {
   draw.glow(hands.right[0],.35f*crest,tint*(.58f*crest));
   draw.glow(hands.left[0],.29f*crest,tint*(.5f*crest));
  }
 }

 inline void sample(Frame& out,int spell,float t,const V* hits=nullptr,int count=0,const Palms* palms=nullptr)
 {
  using namespace Spellcraft;
  out.clear();
  if(!known(spell) || !(t>=0 && t<Duration) || (targeted(spell) && (!hits || count<1)))return;
  Painter draw{out};
  const V tint=Palette[spell],chest{0,0,1.2f};
  const V foot{0,0,.048f};
  const V end=count>0 && hits?hits[0]:V{};
  Palms fallback;
  if(!palms || !palms->size)
  {
   const float lift=pulse(t,0,.36f,.86f);
   fallback.record(t,between({.07f,.28f,.88f},{.65f,-.13f,1.54f},lift),
                     between({.07f,-.28f,.88f},{.11f,-.64f,1.36f},lift));
   palms=&fallback;
  }
  flourish(draw,*palms,t,tint);
  const V hand=(spell==Ember || spell==Venom)?palms->launch:palms->right[0];
  // Reserve the initial sweep for gathering energy. Keep the original impact
  // envelopes and finish on the same last frame as the book demonstrations.
  if(targeted(spell))t=t<.36f?t/3.f:t-.24f+.24f*ramp(t,.9f,Duration);
  const float wave=pulse(t,0,.32f,1.68f);
  switch(spell)
  {
   case Ember:
   case Venom:
   {
    const bool hot=spell==Ember;
    const float u=(t-.12f)/.5f,after=t-.62f;
    const auto path=[&](float p){return between(hand,end,p)+up((hot?.34f:-.19f)*std::sin(p*Tau*.5f));};
    if(u>0 && u<1.6f)
    {
     for(int k=0;k<6;++k)
     {
      const auto plume=[&](float x)
      {
       const float p=sat(u-(1-x)*(.17f+k*.048f));
       const float r=.019f+.14f*(1-x);
       return path(p)+V{0,r*std::cos(k*2.4f+20*p),r*std::sin(k*2.4f+18*p)};
      };
      const V dye=k%2?tint:hot?Honey:Plum;
      draw.trail(14,plume,.086f,dye*(1.f-ramp(u,.96f,1.42f)),true);
     }
     if(u<1.f)
     {
      draw.glow(path(u),.47f,tint);
      draw.glow(path(u),.19f,hot?Sun:Leaf);
      draw.star(path(u),.18f,Pearl*.87f);
     }
    }
    if(after<0)break;
    draw.burst(end,after,.86f,tint);
    if(hot)
    {
     for(int k=0;k<16;++k)
     {
      const float phase=rand01(k)*Tau;
      const float h=.25f+.65f*rand01(48+k);
      const V base=end+radial(phase,.31f,-.36f);
      const float fade=1.f-ramp(after,.12f,.72f+rand01(k)*.45f);
      draw.trail(7,[&](float x)
      {
       const float f=1.f-x;
       return base+V{.08f*f*std::cos(15*after+phase),.095f*f*std::sin(19*after+3*f+phase),
        h*f*fade*(1.f+.2f*std::sin(after*12+phase))};
      },.152f,(k%4?Flame:Honey)*(.64f*fade),true);
     }
    }
    else
    {
     const float fade=pulse(after,0,.16f,1.19f);
     for(int i=0;i<3;++i)
      draw.halo(end+up(-.60f+i*.47f),.55f,.052f,(i==1?Plum:tint)*fade,32,.14f,after*10+i);
     for(int k=0;k<24;++k)
     {
      const float p=sat((after-rand01(k)*.33f)*1.3f);
      const V dot=end+radial(k*2.4f+p,.39f+.24f*rand01(k+6),-1.f+2.02f*p);
      const float f=pulse(p,0,.55f,1);
      draw.glow(dot,.17f*f,tint*(.42f*f));
      draw.glow(dot+up(.035f),.056f*f,Lilac*f);
     }
    }
    break;
   }
   case Mend:
   {
    // Paired leafy streams converge on the heart.
    for(int i=0;i<3;++i)
    {
     const auto vine=[&](float x)
     {
      const float u=sat((t-.042f*i-.66f*(1-x))/.94f);
      return radial(2.0944f*i+u*6.2f,.62f-.47f*u*u,.06f+u*1.19f);
     };
     draw.trail(32,vine,.058f,Leaf*wave,true);
     for(int k=0;k<6;++k)
     {
      const V tip=vine(.2f+k*.152f);
      draw.glow(tip,.084f*wave,(k%2?Honey:Leaf)*wave);
     }
    }
    for(int i=0;i<6;++i)
    {
     const float p=t-.15f*i;
     if(p<0 || p>1.05f)continue;
     const float f=pulse(p,0,.32f,1.05f);
     const V cp=radial(i*2.4f-1.13f,.59f,.48f+p*1.37f);
     const V bar{.087f*f,.071f*f,0};
     draw.glow(cp,.23f,Leaf*(.35f*f));
     draw.line(cp-up(.136f*f),cp+up(.136f*f),.05f,Leaf*f);
     draw.line(cp-bar,cp+bar,.052f,Sun*f);
    }
    draw.drift(foot,t,1.72f,.85f,1.9f,Leaf,35);
    draw.halo(foot,.8f*wave,.043f,Leaf*wave);
    break;
   }
   case Refresh:
   {
    for(int i=0;i<6;++i)
    {
     const float u=sat((t-.10f*i)/1.15f);
     const float f=pulse(u,0,.32f,1.f);
     draw.trail(27,[&](float v)
     {
      const float a=Tau*(1.65f*u-.54f*(1-v))+i*1.0472f;
      return radial(a,.18f+.95f*std::sin(u*3.14f),.15f+1.7f*u+.13f*std::sin(a*2));
     },.082f,(i%2?Aqua:Pearl)*(.8f*f),true);
    }
    draw.drift(foot,t,1.8f,1.1f,2.14f,Aqua,56);
    break;
   }
   case Ward:
   {
    // A growing faceted aegis with staggered layers of luminous wards.
    const float r=.18f+.91f*ramp(t,0,.43f);
    const float f=ramp(t,0,.28f)*(1.f-ramp(t,1.12f,1.79f));
    const auto shell=[&](int i,int j)
    {
     const float a=Tau*(i+.5f*(j%2))/10+t*.57f;
     const float b=Tau*(j/12.f-.25f);
     return up(1.03f)+radial(a,r*std::cos(b),r*std::sin(b));
    };
    for(int j=0;j<6;++j)for(int i=0;i<10;++i)
    {
     const V p=shell(i,j),q=shell(i,j+1);
     const V c=Honey*(f*(.32f+.28f*std::cos(1.1f*j-t*5)));
     draw.line(p,q,.027f,c);draw.line(p,shell(i+(j%2?1:-1),j+1),.027f,c);
     if(j==3 || j==1 || j==5)draw.line(p,shell(i+1,j),.022f,Sun*(.35f*f));
     draw.glow(p,.058f,Sun*(f*.65f));
    }
    draw.halo(foot,.87f*r,.058f,Honey*f);
    draw.halo(foot,.72f*r,.019f,Sun*f);
    draw.drift(foot,t,1.77f,1.06f,1.97f,Honey,32);
    break;
   }
   case Purify:
   {
    for(int i=0;i<38;++i)
    {
     const float u=sat((t-rand01(i)*.9f)/.58f);
     const V p=radial(2.4f*i,.24f+.47f*rand01(i+45),2.52f*(1-u)+.04f);
     draw.line(p,p+up(.27f),.021f,Ice*pulse(u,0,.5f,1.f));
     draw.glow(p,.052f,Pearl*pulse(u,0,.55f,1.f));
    }
    for(int i=0;i<3;++i)
    {
     const float u=sat((t-.10f*i)/1.28f);
     const float f=pulse(u,0,.4f,1.f);
     draw.halo(up(2.24f-2.15f*u),.58f+.25f*u,.065f,(i==1?Pearl:Ice)*f,44,.045f,t*10);
     draw.halo(foot,ramp(t,.59f+.18f*i,1.79f)*1.46f,.044f,Aqua*f);
    }
    draw.drift(foot,t-.15f,1.28f,1.17f,1.71f,Plum*.8f,28);
    break;
   }
   case Haste:
   {
    // Feathered wings at each ankle, with trailing streaks.
    for(float side:{-1.f,1.f})
    {
     const V heel{.03f,.22f*side,.14f};
     const float f=ramp(t,0,.31f)*(1-ramp(t,1.07f,1.65f));
     for(int i=0;i<8;++i)
     {
      const float pitch=.15f+i*.116f+.15f*std::sin(9*t);
      const float len=f*(.71f+i*.073f);
      draw.trail(9,[&](float u)
      {
       const float p=(1-u)*len;
       return heel+V{-p*(.93f-.23f*pitch),side*p*(.42f+.22f*pitch),p*(pitch-.15f*std::sin(u*3.14f))};
      },.072f,(i%2?Flame:Sun)*f,true);
     }
     draw.star(heel,.21f*f,Sun*f);
     for(int i=0;i<19;++i)
     {
      const float u=sat((t-rand01(i)*.88f)/.66f);
      const V p{.38f-2.4f*u,.41f*side+.16f*std::sin(i*3.f),.10f+1.23f*rand01(i+23)};
      draw.line(p,p+V{.34f,0,.04f},.024f,Flame*pulse(u,0,.34f,1.f));
     }
    }
    draw.halo(foot,.46f+.54f*t,.045f,Flame*wave);
    break;
   }
   case Storm:
   {
    for(int i=0;i<std::min(count,2);++i)
    {
     const V a=i?end:hand,b=hits[i];
     const float p=t-i*.28f;
     const float f=(pulse(p,.11f,.19f,.66f)+.78f*pulse(p,.57f,.67f,.96f))*(.85f+.15f*std::sin(97*t));
     draw.arc(a,b,p,37+19*i,Ice,f);
     draw.glow(b,.67f,Ice*(f*.55f));
     draw.burst(b,p-.23f,.69f,Ice);
     for(int j=0;j<4;++j)
     {
      const V spark=b+radial(6*p+1.57f*j,.52f,.45f*std::sin(7*p+j));
      draw.arc(b,spark,p,j+4*i,Ice,f*.47f);
     }
    }
    break;
   }
   case Veil:
   {
    for(int i=0;i<10;++i)
    {
     const float u=sat((t-.043f*i)/1.34f);
     const float f=pulse(u,0,.4f,1.f);
     const auto wrap=[&](float x)
     {
      const float a=2.40f*i+u*6+x*2.84f;
      return radial(a,.73f-.31f*u+.10f*std::sin(a*3),.11f+1.8f*u+.29f*std::sin(2*a+u));
     };
     draw.trail(18,wrap,.145f,Plum*(.46f*f),true);
     draw.trail(18,wrap,.018f,Lilac*(.73f*f),true);
     draw.star(wrap(1),.088f*f,Lilac*f);
    }
    for(int k=0;k<2;k++)
     draw.trail(26,[&](float u)
     {
      const float a=Tau*(.63f+u*.75f);
      return V{.15f*std::cos(a),.18f*std::cos(a),2.02f+.215f*std::sin(a)}+
       V{.024f,.039f,-.038f}*(std::sin(u*3.14f)*k);
     },.036f,Lilac*wave);
    draw.drift(foot,t,Duration,.71f,2.23f,Plum,44);
    break;
   }
   case Drain:
   {
    for(int k=0;k<4;++k)
    {
     const float progress=(t-.12f-.065f*k)/1.06f;
     const auto tether=[&](float x)
     {
      const float u=sat(1-progress+.73f*x);
      const float a=k*1.571f+u*7.f+t*7.1f;
      const float bend=std::sin(u*3.14159f);
      return between(end,chest,1-u)+V{.17f*std::cos(a),.62f*std::cos(a),.57f*std::sin(a)+.17f}*bend;
     };
     const V c=k%2?Crimson:Plum;
     draw.trail(30,tether,.068f,c*wave);
     draw.trail(30,tether,.17f,c*(wave*.17f));
     for(int j=0;j<10;++j)
     {
      const float u=std::fmod(1.f+rand01(j+k*15)+1.3f*t,1.f);
      const V p=tether(1-u);
      draw.glow(p,.113f,c*(wave*std::sin(u*3.14159f)));
     }
    }
    draw.burst(end,t-.18f,.62f,Plum);
    draw.glow(chest,.59f,Crimson*pulse(t,.51f,1.16f,1.76f));
    draw.drift(foot,t-.79f,.95f,.65f,1.8f,Leaf,36);
    break;
   }
   case Restore:
   {
    const float bloom=ramp(t,.1f,.88f);
    for(int k=0;k<12;++k)
    {
     const float a=k*Tau/12+.28f*t;
     for(float side:{-1.f,1.f})
      draw.trail(13,[&](float u)
      {
       const float shape=std::sin(3.14159f*u);
       return radial(a+side*shape*.235f,.16f+(.31f+.69f*bloom)*u,.11f+(.55f+.96f*(1-bloom))*u*u+.22f*shape);
      },.044f,(k%2?Honey:Leaf)*(wave*ramp(t,.18f,.6f)));
     const V base=radial(a,.69f,.052f);
     const float size=(.71f+.67f*std::sin(t*5.f+1.7f*k))*wave;
     draw.line(base,base+up(size),.064f,Leaf*(.36f*wave));
     draw.star(base+up(size),.076f*wave,Sun*wave);
    }
    for(int k=0;k<3;++k)
    {
     const float u=sat((t-.12f*k)/1.36f);
     draw.halo(up(.06f+1.93f*u),.39f+.46f*(1-u),.038f,(k==1?Leaf:Sun)*pulse(u,0,.64f,1.f));
    }
    draw.drift(foot,t,1.81f,1.23f,2.35f,Sun,82);
    draw.halo(foot,1.25f*bloom,.053f,Sun*wave);
    draw.halo(foot,1.17f*bloom,.024f,Leaf*wave);
    break;
   }
   case Tempest:
   {
    draw.arc(hand,end,t,55,Plum,pulse(t,.1f,.23f,.6f));
    // Bound the number of segments even in crowded dungeons. Every hit
    // still gets a bolt, contact flare and root at its own world position.
    for(int i=0;i<count;++i)
    {
     const float p=t-.19f-.12f*(i%4);
     if(p<=0)continue;
     const float flash=pulse(p,0,.13f,.52f)+pulse(p,.43f,.54f,.89f);
     const float bind=pulse(p,.08f,.49f,1.27f);
     const V strike=hits[i];
     const V base=strike-up(1.02f);
     draw.arc(strike+radial(i*2.39f,.31f,3.1f),strike,p,i+8,Ice,flash);
     draw.glow(strike,.78f,Ice*(.74f*flash));
     draw.halo(base,.76f,.064f,Lilac*bind,18,.12f,t*11);
     draw.halo(base+up(.29f),.44f,.04f,Ice*bind,16,.11f,-t*9);
     if(count<=5)
     {
      draw.burst(strike,p-.04f,.78f,Ice);
      for(int j=0;j<5;++j)
       draw.trail(9,[&](float x)
       {
        return base+radial(1.257f*j+2.1f*x+p,.72f-.44f*x,.82f*x*bind);
       },.039f,Plum*bind);
     }
    }
    break;
   }
   default:break;
  }
 }
}
