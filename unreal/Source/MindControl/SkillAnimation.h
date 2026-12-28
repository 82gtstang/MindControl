#pragma once
#include "CryptAbilities.h"
#include "SpellAnimation.h"

// Metres in the same coordinate frame as SpellCastVisual. Each unlock pairs a
// track-specific gesture with its actual combat outcome. Both are functions of
// age so combat can start at contact without replaying the wind-up.
namespace SkillAnimation
{
 constexpr float Duration=1.5f;
 constexpr float Contact=.45f;

 inline SpellAnimation::V tone(CryptSkills::Effect kind)
 {
  using namespace SpellAnimation;
  using E=CryptSkills::Effect;
  switch(kind)
  {
   case E::Stamina:case E::Heal:case E::Mend:return Leaf;
   case E::Mana:case E::Shockwave:case E::Bolt:return Ice;
   case E::Stagger:case E::Block:case E::Arrow:return Sun;
   case E::Root:case E::Guard:case E::Quick:return Aqua;
   case E::Expose:case E::Drain:return Crimson;
   case E::Flame:case E::Blast:case E::Burn:return Flame;
   case E::Bounce:case E::Recharge:return Lilac;
   case E::Poison:return {.51f,1.f,.05f};
  }
  return Pearl;
 }

 // Movement is oriented along local +X, even when the hero faces another
 // direction. Keep the wake at the moving feet, independent of combat aim.
 inline void wake(SpellAnimation::Painter& draw,SpellAnimation::V feet,bool rolling,int tier,float age)
 {
  using namespace SpellAnimation;
  const float strength=pulse(age,0.f,Contact,SkillAnimation::Duration);
  const float progress=ramp(age,0.f,SkillAnimation::Duration);
  const V wind=between(Pearl,Ice,.33f*tier)*(.34f*strength);
  for(float sign:{-1.f,1.f})
  {
   if(rolling)
   {
    // A short ribbon curls over each shoulder and folds beneath the roll.
    draw.trail(15,[&](float u)
    {
     const float a=Tau*(progress-.29f*(1.f-u));
     const float radius=.49f+.025f*tier;
     return feet+V{radius*std::sin(a),sign*(.25f+.055f*u),.55f+radius*std::cos(a)};
    },.019f,wind,true);
   }
   else
   {
    draw.trail(10,[&](float u)
    {
     const float tail=1.f-u;
     return feet+V{.10f-tail*(.38f+strength+.13f*tier),sign*(.18f+.17f*tail*tail),
                   .055f+tail*(.12f+.04f*std::sin(Tau*(progress+u)))};
    },.014f,wind,true);
   }
  }
  // The dust lifts, falls and fades behind the player without a hit flash.
  for(int i=0;i<10+4*tier;++i)
  {
   const float t=(age-.85f*rand01(i+53))/.64f;
   if(t<=0.f || t>=1.f)continue;
   const float spread=(.06f+.22f*rand01(i+28))*(1.f+t);
   const V at=feet+V{-.08f-t*(.54f+.7f*rand01(i)),(i%2?spread:-spread),
                    .025f+(.31f+.52f*rand01(i+19))*t*(1.f-t)};
   draw.glow(at,.04f+.095f*t,V{.45f,.33f,.19f}*(strength*pulse(t,0,.24f,1.f)));
  }
 }

 inline void sample(SpellAnimation::Frame& out,int skill,int tier,float age,
                    SpellAnimation::V target,SpellAnimation::V caster,SpellAnimation::V hand)
 {
  using namespace SpellAnimation;
  using Id=CryptSkills::Id;
  using E=CryptSkills::Effect;
  out.clear();
  if(skill<0 || skill>=CryptSkills::Count || tier<0 || tier>=3 ||
     !(age>0.f && age<SkillAnimation::Duration))return;
  const auto& track=CryptSkills::Tracks[skill];
  const E kind=track.Tiers[tier].Kind;
  Painter draw{out};
  if(track.Skill==Id::Slide || track.Skill==Id::Roll)
  {
   wake(draw,caster,track.Skill==Id::Roll,tier,age);
   return;
  }
  const V chest=caster+up(1.05f),feet=caster+up(.09f);
  const V delta=target-chest;
  const float distance=std::sqrt(delta.x*delta.x+delta.y*delta.y);
  const V forward=distance>.001f?V{delta.x/distance,delta.y/distance,0}:V{1,0,0};
  const V side{-forward.y,forward.x,0};
  const float size=.84f+.13f*tier;
  const float travel=ramp(age,.03f,Contact);
  const float strike=pulse(age,0,Contact,.88f);
  const V hue=tone(kind),edge=between(hue,Pearl,.27f)*strike;
  const float turn=Tau*age;
  const V tip=between(hand,target,travel);

  // A curved cut sweeps through the point of impact and follows through.
  const auto cut=[&](V across,float at,V color)
  {
   draw.trail(16,[&](float u)
   {
    const float a=at+(u-1.f)*1.65f;
    return target+(across*std::sin(a)+forward*(std::cos(a)-1.f))*(size*.89f);
   },.058f*size,color,true);
  };
  const auto shaft=[&](V point,V axis,float length,V color)
  {
   const V tail=point-axis*length;
   draw.line(tail,point,.024f,color);
   for(float sign:{-1.f,1.f})
   {
    const V fin=side*(sign*.083f);
    draw.line(point-axis*.15f+fin,point,.032f,color);
    draw.line(tail+fin,tail+axis*.13f,.02f,color);
   }
  };
  const float swing=3.65f*(age-Contact);
  if(strike>.003f || track.Skill==Id::Flurry)switch(track.Skill)
  {
   case Id::Fists:
    for(int i=-1;i<=1;++i)
    {
     const V knuckle=tip+side*(i*.095f*size);
     draw.line(knuckle-forward*(.12f+.24f*travel),knuckle,.039f,edge);
     draw.glow(knuckle,.077f,Sun*strike);
    }
    break;
   case Id::Sword:
    cut(side*.8f-up(.6f),swing+.13f,Honey*strike);
    cut(side*.8f-up(.6f),swing,edge);
    break;
   case Id::Axe:
    cut(up(-1),swing,edge);
    for(int i=-1;i<=1;++i)
     draw.line(target+up(-swing),target+side*(.28f*i)+up(-swing-.18f+.1f*i*i),.045f,edge);
    break;
   case Id::Spear:
    shaft(tip,forward,.93f*size,edge);
    draw.trail(22,[&](float u)
    {
     const float a=2*Tau*u-turn;
     return tip-forward*(1-u)*.83f+(side*std::cos(a)+up(std::sin(a)))*(.16f*(1-u));
    },.032f,edge,true);
    break;
   case Id::Thrust:
    for(float sign:{-1.f,1.f})
     draw.line(hand+side*(sign*.17f),tip+forward*(.17f*travel),.027f,edge);
    draw.star(tip,.14f*size,Sun*strike);
    break;
   case Id::Combo:
    for(int i=-1;i<=1;++i)cut(side*.74f+up(.65f*(i==0?1.f:-1.f)),swing-.54f*i,i==0?edge:Sun*strike);
    break;
   case Id::Whirlwind:
    for(int i=0;i<2;++i)
     draw.trail(24,[&](float u)
     {
      return chest+radial(2*turn+Tau*(u+.5f*i),size*(.46f+.82f*u),(.36f-.84f*u)*(i?1:-1));
     },.055f,edge,true);
    break;
   case Id::Sweep:
    draw.trail(28,[&](float u)
    {
     const float a=2.f*swing+3.4f*(u-1.f);
     const float reach=std::min(2.6f,std::max(1.2f,distance));
     return target-forward*reach+(forward*std::cos(a)+side*std::sin(a))*reach-up(.42f*u);
    },.063f*size,edge,true);
    break;
   case Id::Balance:
    for(float sign:{-1.f,1.f})
     draw.trail(20,[&](float u)
     {
      const float a=Tau*u+sign*turn;
      return chest+radial(a,.71f*size,.35f*sign*std::sin(a));
     },.036f,edge,true);
    break;
   case Id::Technique:
    draw.trail(32,[&](float u)
    {
     const float a=u*Tau+turn;
     return hand+side*(.49f*std::sin(a))+up(.26f*std::sin(2*a))+forward*(.28f*std::cos(a));
    },.033f,edge,true);
    break;
   case Id::Critical:
    for(float sign:{-1.f,1.f})cut(side*.71f+up(sign*.71f),swing,edge);
    break;
   case Id::Execute:
    shaft(target+up(1.34f*(1-travel)),up(-1),.74f*size,edge);
    for(float sign:{-1.f,1.f})
     draw.line(target+side*(sign*.51f)+up(.84f-.61f*travel),target+up(.49f-.61f*travel),.05f,edge);
    break;

   case Id::Bow:
    shaft(tip+up(.28f*std::sin(travel*Tau*.5f)),forward,.63f,edge);
    break;
   case Id::Aim:
    draw.trail(24,[&](float u)
    {
     const float a=u*Tau;
     return target+(side*std::cos(a)+up(std::sin(a)))*(.23f+.36f*(1-travel));
    },.028f,edge);
    for(V axis:{side,up(1),side*(-1),up(-1)})draw.line(target+axis*.12f,target+axis*.36f,.025f,edge);
    break;
   case Id::Range:
    draw.trail(18,[&](float u)
    {
     const float v=travel*u;
     return between(hand,target,v)+up(4.2f*v*(1-v));
    },.048f,edge,true);
    shaft(tip+up(4.2f*travel*(1-travel)),forward*.86f+up(.55f-1.1f*travel),.66f,Sun*strike);
    break;
   case Id::Draw:
    for(int i=0;i<3;++i)
     shaft(between(hand,target,ramp(age,.06f*i,Contact+.07f*i))+up(.15f*(i-1)),forward,.43f,edge);
    break;
   case Id::Quiver:
    for(int i=-1;i<=1;++i)
     shaft(tip+side*(.31f*i*(1-travel)),forward-side*(.35f*i),.63f,edge);
    break;
   case Id::Breath:
    for(float sign:{-1.f,1.f})
     draw.trail(20,[&](float u)
     {
      const float a=Tau*(u*.5f-.25f);
      return chest+side*(sign*(.28f+.27f*std::cos(a))*strike)+up(.45f*std::sin(a))+forward*(.41f*u);
     },.03f,edge,true);
    break;

   case Id::Fire:
    draw.glow(tip,.24f*size,Honey*strike);
    for(int i=0;i<3;++i)
     draw.trail(12,[&](float u)
     {
      return tip+radial(turn+Tau*(i+u)/3,.26f*size*(1-u),.59f*(1-u))-forward*(.33f*(1-u));
     },.061f,Flame*strike,true);
    break;
   case Id::Storm:
    draw.arc(target+up(2.32f),target+up(1.78f*(1-travel)),age,11,Ice,strike);
    break;
   case Id::Chain:
    for(float sign:{-1.f,1.f})
     draw.arc(tip+side*(sign*.82f)+up(.45f),tip,age,sign>0?3:7,Lilac,strike);
    break;
   case Id::Reach:
    for(int i=-1;i<=1;++i)
    {
     const V start=target+side*(i*.84f)-forward*.48f+up(1.59f-.18f*i*i);
     const V end=between(start,target,travel);
     draw.line(between(start,end,.36f),end,.039f,edge);
     draw.star(end,.16f,Sun*strike);
    }
    break;
   case Id::Focus:
    for(int i=0;i<6;++i)
    {
     const V gem=hand+radial(turn+Tau*i/6,.39f*size,.08f*std::cos(turn));
     draw.line(hand+up(.48f),gem,.027f,edge);
     draw.line(hand-up(.48f),gem,.027f,edge);
    }
    break;
   case Id::Haste:
    for(float sign:{-1.f,1.f})
     draw.trail(22,[&](float u)
     {
      const float v=u*travel,a=Tau*v+turn;
      return between(hand,target,v)+(side*std::cos(a)+up(std::sin(a)))*(.26f*sign*(1-v));
     },.044f,edge,true);
    break;

   case Id::Armor:
    for(int i=-2;i<=2;++i)
    {
     const V panel=chest+side*(.21f*i)+forward*(.38f-.044f*i*i+.15f*travel);
     draw.line(panel+up(.37f*travel),panel-up((.57f-.064f*i*i)*travel),.075f,edge);
    }
    break;
   case Id::Dodge:
    for(int i=0;i<4;++i)
    {
     const V step=feet+side*(.87f*(travel-1.f))+up(.21f*i);
     draw.trail(8,[&](float u)
     {
      return step-side*((.97f-.11f*i)*(1-u))+forward*(.26f*std::sin(Tau*.5f*u));
     },.048f,edge,true);
    }
    break;
   case Id::FlameWard:
    for(int i=0;i<6;++i)
     draw.trail(8,[&](float u)
     {
      return feet+radial(turn+Tau*i/6+u,.55f+.18f*std::sin(4*u),1.38f*(1-u)*travel);
     },.057f,(i%2?Honey:Flame)*strike,true);
    break;
   case Id::StormWard:
    for(int i=0;i<2;++i)
     draw.arc(feet+radial(turn+Tau*i/2,.53f,.14f),chest+radial(turn+Tau*i/2+.94f,.58f,.63f),age,i,Ice,strike);
    break;
   case Id::Recovery:
    draw.trail(42,[&](float u)
    {
     return feet+radial(3*Tau*u-turn,.5f*size,.39f+1.02f*u*travel);
    },.038f,edge,true);
    break;
   case Id::Siphon:
    for(int i=0;i<3;++i)
     draw.trail(15,[&](float u)
     {
      const float v=u*travel;
      return between(target,chest,v)+radial(2*turn+Tau*i/3+4*v,.39f*(1-v),1.4f*v*(1-v));
     },.046f,Plum*strike,true);
    break;

   // Weapon moves. The leading edge crosses the target at Contact, with
   // enough follow-through for a playback that starts on the combat hit.
   case Id::Cleave:
   {
    const float reach=std::clamp(distance,1.05f,2.15f);
    const float angle=2.36f*ramp(age,.13f,.77f)-1.18f;
    const V pivot=target-forward*reach;
    const auto blade=[&](float u,float radius)
    {
     const float a=angle-(1-u)*std::min(1.37f,angle+1.18f);
     return pivot+(forward*std::cos(a)-side*std::sin(a))*radius-up(.19f*a);
    };
    draw.trail(22,[&](float u){return blade(u,reach);},.081f*size,edge,true);
    draw.trail(18,[&](float u){return blade(u,reach*.79f);},.032f,Sun*strike,true);
    draw.line(blade(1,.38f),blade(1,reach),.042f,Pearl*strike);
    break;
   }
   case Id::Riposte:
   {
    const V guard=chest+forward*.52f;
    const float deflect=pulse(age,0,.28f,.6f);
    for(float sign:{-1.f,1.f})
    {
     const V span=side*(.33f*sign)+up(.48f);
     draw.line(guard-span,guard+span,.055f,Ice*deflect);
    }
    draw.star(guard,.21f,Sun*deflect);
    const float thrust=ramp(age,.28f,Contact)-ramp(age,.51f,.84f);
    draw.line(guard,between(guard,target,thrust),.053f,edge);
    cut(up(.81f)-side*.58f,swing,edge);
    break;
   }
   case Id::Flurry:
    // Space the follow-up cuts like the three contacts in SkillAttack.
    for(int i=0;i<3;++i)
    {
     const float beat=age-.20f*i;
     const float follow=pulse(beat,0,Contact,.71f);
     if(follow<=.003f)continue;
     const V across=i==1?side:side*(-.64f)+up(i==0?.77f:-.77f);
     cut(across,6.f*(beat-Contact),between(hue,Sun,.35f*i)*follow);
     if(i)draw.star(target,.16f,Pearl*pulse(beat,.34f,Contact,.54f));
    }
    break;
   case Id::SplitShot:
    for(int i=-1;i<=1;++i)
    {
     const V hit=target+side*(.88f*i)-forward*(.16f*i*i);
     const V head=between(hand,hit,travel);
     draw.line(between(hand,head,.21f),head,.023f,edge);
     shaft(head,forward+side*(.49f*i),.49f,Sun*strike);
    }
    break;
   case Id::PiercingShot:
   {
    const float through=ramp(age,Contact,.79f);
    const V head=tip+forward*(1.31f*through);
    draw.line(between(hand,target,through),head,.048f,edge);
    shaft(head,forward,.74f,Pearl*strike);
    for(int i=0;i<2;++i)
     draw.trail(16,[&](float u)
     {
      const float a=Tau*u;
      return head-forward*(.25f+.33f*i)+(side*std::cos(a)+up(std::sin(a)))*(.12f+.11f*i);
     },.025f,edge);
    break;
   }
   case Id::ArrowRain:
    for(int i=0;i<9;++i)
    {
     const float hitTime=Contact+i*.029f;
     const float fall=ramp(age,hitTime-.41f,hitTime+.11f);
     const V base=target+radial(i*2.4f,.35f*std::sqrt(float(i)),0);
     const V axis=forward*.23f-up(.97f);
     const V head=base+axis*(2.91f*fall-2.18f);
     const float light=pulse(age,hitTime-.41f,hitTime,hitTime+.22f);
     shaft(head,axis,.61f,Sun*light);
     draw.line(head-axis*1.01f,head-axis*.6f,.034f,hue*light);
    }
    break;
   case Id::Slide:case Id::Roll:case Id::Count:return;
  }

  // The payoff persists after contact. Buffs follow the caster, debuffs and
  // damage stay at the hit, and stolen resources travel back to the caster.
  const float flash=pulse(age,.30f,Contact,.68f);
  const float fade=pulse(age,.32f,.56f,SkillAnimation::Duration);
  if(fade<=.001f)return;
  const float progress=ramp(age,.36f,1.38f);
  const float spread=ramp(age,.36f,.82f);
  const V color=hue*fade;
  const V ground=target-up(.93f);
  V center=target;
  switch(kind)
  {
   case E::Stamina:
    center=chest;
    for(int i=0;i<3;++i)
    {
     const V peak=feet+up(.27f+1.04f*progress+i*.22f)-forward*.28f;
     for(float sign:{-1.f,1.f})
      draw.line(peak+side*(sign*.24f)+up(-.17f),peak,.04f,color);
    }
    draw.halo(feet,.34f+spread*.24f,.04f,color,18);
    break;
   case E::Mana:
    center=chest;
    for(int i=0;i<3;++i)
     draw.trail(14,[&](float u)
     {
      const float v=progress+.34f*(u-1);
      return feet+radial(Tau*(i/3.f+v),.57f-.22f*v,.48f+1.14f*v);
     },.047f,color,true);
    break;
   case E::Heal:case E::Mend:
    center=chest;
    for(int i=0;i<4;++i)
    {
     const V cross=feet+radial(i*Tau/4+turn*.32f,.53f,.48f+progress+(i%2)*.29f);
     draw.line(cross-up(.15f),cross+up(.15f),.039f,color);
     draw.line(cross-side*.12f,cross+side*.12f,.039f,color);
    }
    if(kind==E::Mend)draw.halo(feet,.37f+.36f*progress,.046f,color,24,.08f,turn);
    break;
   case E::Stagger:
    center=target+up(.74f);
    for(int i=0;i<3;++i)
    {
     const float angle=turn*1.4f+Tau*i/3;
     const auto orbit=[&](float u)
     {
      const float a=angle+1.48f*(u-1.f);
      return center+radial(a,.37f*size,.09f*std::sin(2*a));
     };
     draw.trail(9,orbit,.026f,color,true);
     draw.star(orbit(1),.112f,color);
    }
    break;
   case E::Root:
    center=ground+up(.21f);
    draw.halo(ground,.47f*size,.043f,color,18);
    for(int i=0;i<5;++i)
     draw.trail(10,[&](float u)
     {
      return ground+radial(Tau*i/5+1.64f*(1-u)+.38f*progress,.27f+.25f*u,.72f*(1-u)*spread);
     },.052f,color,true);
    break;
   case E::Expose:
    for(int i=0;i<6;++i)
    {
     const float a=Tau*i/6;
     const V outward=side*std::cos(a)+up(std::sin(a));
     const V base=target+outward*(.06f+.39f*progress)-forward*(.2f*spread);
     const V crack=base+outward*.16f+forward*(.1f+.04f*(i%2));
     draw.line(base,crack,.036f,color);
     draw.line(crack,base+outward*.37f,.023f,color);
     draw.line(crack,crack+side*(.13f*std::sin(a))-up(.13f*std::cos(a)),.019f,Sun*fade);
    }
    break;
   case E::Flame:
    // A direct fire hit fans out in a single flash. Lingering burns below
    // instead climb vertically, shedding embers throughout their lifetime.
    for(int i=0;i<7;++i)
    {
     const float a=Tau*i/7;
     draw.trail(8,[&](float u)
     {
      const float v=(1-u)*(.44f+.56f*spread);
      return target+radial(a+v*.85f,.11f+.58f*v,.46f*v*v+.29f*progress);
     },.061f,(i%2?hue:Honey)*fade,true);
    }
    break;
   case E::Burn:
    for(int i=0;i<6;++i)
    {
     const float a=Tau*i/6+.56f*progress;
     const float flicker=std::sin(3*turn+i);
     const float height=.74f+.23f*flicker;
     draw.trail(9,[&](float u)
     {
      return target+radial(a+.21f*std::sin(turn*2+u*5),.26f+.11f*u,
                           -.37f+(1-u)*height+.36f*progress);
     },.079f,(i%2?hue:Honey)*fade,true);
    }
    draw.drift(target,age-.34f,1.16f,.55f,1.12f,Honey,12);
    break;
   case E::Bolt:
    draw.arc(target+side*.36f+up(1.72f-progress),target,age,93,Ice,fade);
    draw.halo(ground,.17f+.42f*spread,.034f,color,18,.07f,turn);
    break;
   case E::Shockwave:
    for(int i=0;i<2;++i)
    {
     const float wave=ramp(age,.36f+.16f*i,1.31f+.16f*i);
     draw.halo(ground+up(.12f+i*.17f),(.18f+wave*1.55f)*size,.056f,i?Pearl*fade:color,27,.08f,turn);
    }
    break;
   case E::Blast:
    draw.burst(target,age-.40f,.66f*size,Honey);
    draw.halo(ground,.19f+1.12f*spread,.061f,color,20,.07f,turn);
    break;
   case E::Bounce:
    // Secondary victims aren't supplied here. Keep the fork local to the hit.
    for(float sign:{-1.f,1.f})
    {
     const V joint=target+side*(sign*.51f*spread)+up(.39f);
     const V end=joint+side*(sign*.39f*spread)-up(.32f+.39f*progress);
     draw.arc(target,joint,age,sign>0?21:36,Lilac,fade);
     draw.line(joint,end,.037f,Pearl*fade);
     draw.glow(end,.094f,color);
    }
    break;
   case E::Drain:case E::Arrow:
   {
    const V destination=kind==E::Drain?chest:hand;
    const auto returning=[&](float u)
    {
     const float v=std::max(0.f,progress+.29f*(u-1));
     return between(target,destination,v)+(up(.47f)+side*.41f)*(4*v*(1-v));
    };
    draw.trail(16,returning,.053f,color,true);
    if(kind==E::Arrow)shaft(returning(1),forward*(-1),.49f,Sun*fade);
    else draw.glow(returning(1),.18f,between(hue,Leaf,progress)*fade);
    break;
   }
   case E::Poison:
    for(int i=0;i<14;++i)
    {
     const float v=progress*(.73f+.55f*rand01(i));
     const V bubble=target+radial(i*2.4f+.57f*v,.22f+.27f*rand01(i+37),v-.47f);
     draw.glow(bubble,.045f+.051f*rand01(i+9),color);
     draw.glow(bubble+up(.034f),.022f,Pearl*fade);
    }
    break;
   case E::Guard:case E::Block:
    center=chest+forward*.45f;
    for(int i=0;i<3;++i)
     draw.trail(16,[&](float u)
     {
      const float a=(u-.5f)*2.85f;
      return chest+(forward*std::cos(a)+side*std::sin(a))*(.51f+.17f*spread-.13f*progress)
              +up((i-1)*(.27f+.19f*std::cos(a))*spread);
     },.038f,color);
    if(kind==E::Guard)draw.halo(feet,.66f*size,.035f,color,22,.031f,turn);
    break;
   case E::Quick:
    center=hand;
    for(int i=-1;i<=1;++i)
    {
     const V point=hand+forward*(.11f+.52f*progress+i*.23f);
     for(float sign:{-1.f,1.f})
      draw.line(point-forward*.16f+up(sign*.17f),point,.033f,color);
    }
    break;
   case E::Recharge:
    center=hand;
    for(float sign:{-1.f,1.f})
     draw.trail(21,[&](float u)
     {
      const float a=turn+Tau*u;
      return hand+(side*std::cos(a)+up(std::sin(a)))*(.41f*sign*(1-u*spread));
     },.034f,color,true);
    break;
  }
  draw.glow(center,.41f*size,hue*(.55f*flash));
  draw.star(center,.27f*size,Pearl*flash);
 }
}
