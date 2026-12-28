#pragma once
#include "CryptSkills.h"

namespace CryptSkills
{
 inline constexpr int Gates[]={10,25,50};
 enum class Effect { Stamina, Mana, Heal, Stagger, Root, Expose, Flame, Bolt, Shockwave, Blast, Bounce, Drain, Burn, Poison, Guard, Quick, Recharge, Block, Mend, Arrow };
 struct Ability { const char* Name; const char* Description; Effect Kind; float Amount; };
 struct Track { Id Skill; const char* Trigger; Ability Tiers[3]; };
 inline constexpr Track Tracks[]={
  {Id::Fists, "Unarmed hit", {
   {"Knuckle Tap", "Restore 2 stamina", Effect::Stamina, 2.0f},
   {"Bell Ringer", "Interrupt attacks for 0.45s", Effect::Stagger, 0.45f},
   {"Thunder Palm", "Shock nearby foes for 16 power", Effect::Shockwave, 16.0f},
  }},
  {Id::Sword, "Sword hit", {
   {"Flame Edge", "Strike with 4 fire power", Effect::Flame, 4.0f},
   {"Burning Blade", "Ignite for 3 ticks", Effect::Burn, 3.0f},
   {"Solar Cleave", "Blast nearby foes for 16 fire power", Effect::Blast, 16.0f},
  }},
  {Id::Axe, "Axe hit", {
   {"Sunder", "Weaken armor for 3s", Effect::Expose, 3.0f},
   {"Heavy Chop", "Interrupt attacks for 0.55s", Effect::Stagger, 0.55f},
   {"Headsman", "Heal for 12% of damage dealt", Effect::Drain, 12.0f},
  }},
  {Id::Spear, "Spear hit", {
   {"Barbed Tip", "Poison for 3 ticks", Effect::Poison, 3.0f},
   {"Pinning Strike", "Stop movement for 0.65s", Effect::Root, 0.65f},
   {"Lightning Rod", "Arc to another foe for 20 storm power", Effect::Bounce, 20.0f},
  }},
  {Id::Thrust, "Sword thrust hit", {
   {"Needle Point", "Weaken armor for 2s", Effect::Expose, 2.0f},
   {"Heartseeker", "Heal for 8% of damage dealt", Effect::Drain, 8.0f},
   {"Piercing Flash", "Strike with 20 storm power", Effect::Bolt, 20.0f},
  }},
  {Id::Combo, "Second or third sword hit", {
   {"Rhythm", "Restore 3 stamina", Effect::Stamina, 3.0f},
   {"Battle Trance", "Restore 5 mana", Effect::Mana, 5.0f},
   {"Final Chorus", "Shock nearby foes for 18 power", Effect::Shockwave, 18.0f},
  }},
  {Id::Whirlwind, "Spin hit", {
   {"Vortex", "Interrupt attacks for 0.25s", Effect::Stagger, 0.25f},
   {"Cinder Wheel", "Strike with 7 fire power", Effect::Flame, 7.0f},
   {"Wildfire", "Ignite for 4 ticks", Effect::Burn, 4.0f},
  }},
  {Id::Sweep, "Spin hit beyond 240 cm", {
   {"Hooking Arc", "Stop movement for 0.7s", Effect::Root, 0.7f},
   {"Outer Edge", "Weaken armor for 4s", Effect::Expose, 4.0f},
   {"Ring of Storms", "Arc to another foe for 18 storm power", Effect::Bounce, 18.0f},
  }},
  {Id::Balance, "Spin hit", {
   {"Poise", "Restore 3 stamina", Effect::Stamina, 3.0f},
   {"Wind Guard", "Gain 0.4s of hit protection", Effect::Guard, 0.4f},
   {"Second Wind", "Restore 6 HP", Effect::Heal, 6.0f},
  }},
  {Id::Technique, "Non-spin melee hit", {
   {"Flow", "Restore 1 mana", Effect::Mana, 1.0f},
   {"Blood Draw", "Heal for 4% of damage dealt", Effect::Drain, 4.0f},
   {"Dueling Guard", "Gain 0.3s of hit protection", Effect::Guard, 0.3f},
  }},
  {Id::Critical, "Critical melee hit", {
   {"Open Wound", "Weaken armor for 3s", Effect::Expose, 3.0f},
   {"Nerve Strike", "Interrupt attacks for 0.6s", Effect::Stagger, 0.6f},
   {"Death Spark", "Strike with 25 storm power", Effect::Bolt, 25.0f},
  }},
  {Id::Execute, "Melee hit below 30% enemy HP", {
   {"Pursuit", "Stop movement for 1s", Effect::Root, 1.0f},
   {"Last Rites", "Heal for 12% of damage dealt", Effect::Drain, 12.0f},
   {"Judgment", "Blast nearby foes for 22 fire power", Effect::Blast, 22.0f},
  }},
  {Id::Bow, "Arrow hit", {
   {"Broadhead", "Weaken armor for 2s", Effect::Expose, 2.0f},
   {"Venom String", "Poison for 4 ticks", Effect::Poison, 4.0f},
   {"Explosive Arrow", "Blast nearby foes for 22 fire power", Effect::Blast, 22.0f},
  }},
  {Id::Aim, "Manually aimed arrow hit", {
   {"Deadeye", "Interrupt attacks for 0.35s", Effect::Stagger, 0.35f},
   {"Ankle Shot", "Stop movement for 0.8s", Effect::Root, 0.8f},
   {"Split Shaft", "Arc to another foe for 20 storm power", Effect::Bounce, 20.0f},
  }},
  {Id::Range, "Arrow hit beyond 900 cm", {
   {"Windfall", "Restore 5 mana", Effect::Mana, 5.0f},
   {"Distant Thunder", "Strike with 10 storm power", Effect::Bolt, 10.0f},
   {"Meteor Tip", "Blast nearby foes for 24 fire power", Effect::Blast, 24.0f},
  }},
  {Id::Draw, "Arrow hit", {
   {"Fast Hands", "Restore 1 stamina", Effect::Stamina, 1.0f},
   {"Snap Shot", "Cut attack cooldown by 0.06s", Effect::Quick, 0.06f},
   {"Flash Volley", "Arc to another foe for 12 storm power", Effect::Bounce, 12.0f},
  }},
  {Id::Quiver, "Standard arrow hit", {
   {"Kindling", "Strike with 4 fire power", Effect::Flame, 4.0f},
   {"Scavenger", "Recover 1 standard arrow", Effect::Arrow, 1.0f},
   {"Alchemist", "Ignite for 3 ticks", Effect::Burn, 3.0f},
  }},
  {Id::Breath, "Arrow hit", {
   {"Calm", "Restore 2 mana", Effect::Mana, 2.0f},
   {"Steady Pulse", "Restore 2 HP", Effect::Heal, 2.0f},
   {"Silent Veil", "Gain 0.35s of hit protection", Effect::Guard, 0.35f},
  }},
  {Id::Fire, "Ember hit", {
   {"Ignition", "Ignite for 3 ticks", Effect::Burn, 3.0f},
   {"Fireball", "Blast nearby foes for 14 fire power", Effect::Blast, 14.0f},
   {"Phoenix Bite", "Heal for 18% of damage dealt", Effect::Drain, 18.0f},
  }},
  {Id::Storm, "Chain storm or Tempest hit", {
   {"Static Lock", "Stop movement for 0.6s", Effect::Root, 0.6f},
   {"Overload", "Interrupt attacks for 0.5s", Effect::Stagger, 0.5f},
   {"Thunderclap", "Shock nearby foes for 20 power", Effect::Shockwave, 20.0f},
  }},
  {Id::Chain, "Chain storm hits a second foe", {
   {"Arc Return", "Restore 4 mana", Effect::Mana, 4.0f},
   {"Grounding", "Stop movement for 1s", Effect::Root, 1.0f},
   {"Chain Lightning", "Arc to another foe for 22 storm power", Effect::Bounce, 22.0f},
  }},
  {Id::Reach, "Spell hit beyond 6 m", {
   {"Astral Mark", "Weaken armor for 3s", Effect::Expose, 3.0f},
   {"Remote Siphon", "Heal for 12% of damage dealt", Effect::Drain, 12.0f},
   {"Starfall", "Shock nearby foes for 22 power", Effect::Shockwave, 22.0f},
  }},
  {Id::Focus, "Any successful cast", {
   {"Channel", "Restore 3 stamina", Effect::Stamina, 3.0f},
   {"Arcane Rebate", "Restore 3 mana", Effect::Mana, 3.0f},
   {"Prism Shield", "Gain 0.45s of hit protection", Effect::Guard, 0.45f},
  }},
  {Id::Haste, "Any successful cast", {
   {"Spark Step", "Cut attack cooldown by 0.05s", Effect::Quick, 0.05f},
   {"Echo Cast", "Cut spell cooldown by 0.12s", Effect::Recharge, 0.12f},
   {"Spell Twin", "Arc to another foe for 16 storm power", Effect::Bounce, 16.0f},
  }},
  {Id::Armor, "Taking a physical hit", {
   {"Brace", "Prevent up to 1 damage", Effect::Block, 1.0f},
   {"Iron Reprisal", "Strike with 6 storm power", Effect::Bolt, 6.0f},
   {"Bastion", "Gain 0.7s of hit protection", Effect::Guard, 0.7f},
  }},
  {Id::Dodge, "Evading an attack", {
   {"Footwork", "Restore 5 stamina", Effect::Stamina, 5.0f},
   {"Riposte", "Strike with 9 storm power", Effect::Bolt, 9.0f},
   {"Ghost Step", "Gain 0.9s of hit protection", Effect::Guard, 0.9f},
  }},
  {Id::FlameWard, "Taking a fire hit", {
   {"Heat Sink", "Restore 4 mana", Effect::Mana, 4.0f},
   {"Backdraft", "Ignite for 3 ticks", Effect::Burn, 3.0f},
   {"Fire Mirror", "Blast nearby foes for 17 fire power", Effect::Blast, 17.0f},
  }},
  {Id::StormWard, "Taking a storm hit", {
   {"Capacitor", "Restore 6 stamina", Effect::Stamina, 6.0f},
   {"Reversal", "Interrupt attacks for 0.7s", Effect::Stagger, 0.7f},
   {"Storm Mirror", "Arc to another foe for 21 storm power", Effect::Bounce, 21.0f},
  }},
  {Id::Recovery, "Taking a hit below half HP", {
   {"Field Dressing", "Start healing in 1s", Effect::Mend, 1.0f},
   {"Endure", "Prevent up to 2 damage", Effect::Block, 2.0f},
   {"Sanctuary", "Gain 1.2s of hit protection", Effect::Guard, 1.2f},
  }},
  {Id::Siphon, "Defeating an enemy", {
   {"Reap", "Restore 6 stamina", Effect::Stamina, 6.0f},
   {"Soul Harvest", "Restore 8 mana", Effect::Mana, 8.0f},
   {"Deathless", "Gain 1.5s of hit protection", Effect::Guard, 1.5f},
  }},
  {Id::Cleave, "Sword / Slash a wide arc", {
   {"Rending Cut", "Weaken armor for 2s", Effect::Expose, 2.0f},
   {"Guard Break", "Interrupt attacks for 0.5s", Effect::Stagger, 0.5f},
   {"Thunder Sweep", "Shock nearby foes for 16 power", Effect::Shockwave, 16.0f},
  }},
  {Id::Riposte, "Sword / Guard then counter", {
   {"Firm Stance", "Restore 4 stamina", Effect::Stamina, 4.0f},
   {"Steel Resolve", "Gain 0.6s of hit protection", Effect::Guard, 0.6f},
   {"Storm Counter", "Strike with 21 storm power", Effect::Bolt, 21.0f},
  }},
  {Id::Flurry, "Sword / Strike three times", {
   {"Swift Cuts", "Cut attack cooldown by 0.06s", Effect::Quick, 0.06f},
   {"Ember Dance", "Ignite for 3 ticks", Effect::Burn, 3.0f},
   {"Crimson Waltz", "Heal for 12% of damage dealt", Effect::Drain, 12.0f},
  }},
  {Id::SplitShot, "Bow / Fan out to 3 foes", {
   {"Snaring Shot", "Stop movement for 0.5s", Effect::Root, 0.5f},
   {"Viper Fangs", "Poison for 3 ticks", Effect::Poison, 3.0f},
   {"Forked Storm", "Arc to another foe for 16 storm power", Effect::Bounce, 16.0f},
  }},
  {Id::PiercingShot, "Bow / Pierce foes in a line", {
   {"Armor Needle", "Weaken armor for 3s", Effect::Expose, 3.0f},
   {"Molten Shaft", "Strike with 9 fire power", Effect::Flame, 9.0f},
   {"Sky Lance", "Strike with 23 storm power", Effect::Bolt, 23.0f},
  }},
  {Id::ArrowRain, "Bow / Rain arrows around target", {
   {"Pinning Hail", "Stop movement for 0.7s", Effect::Root, 0.7f},
   {"Cinder Shower", "Ignite for 4 ticks", Effect::Burn, 4.0f},
   {"Firestorm", "Blast nearby foes for 18 fire power", Effect::Blast, 18.0f},
  }},
  {Id::Slide, "Slide in the direction of movement", {
   {"Easy Glide", "Restore 3 stamina", Effect::Stamina, 3.f},
   {"Low Profile", "Gain 0.25s of hit protection", Effect::Guard, .25f},
   {"Slip Away", "Gain 0.4s of hit protection", Effect::Guard, .40f},
  }},
  {Id::Roll, "Roll in the direction of movement", {
   {"Soft Landing", "Restore 3 stamina", Effect::Stamina, 3.f},
   {"Tuck and Turn", "Gain 0.25s of hit protection", Effect::Guard, .25f},
   {"Clean Escape", "Gain 0.45s of hit protection", Effect::Guard, .45f},
  }},
 };
 constexpr bool Ordered()
 {
  if(sizeof(Tracks)/sizeof(Tracks[0])!=Count) return false;
  for(int i=0;i<Count;++i) if(static_cast<int>(Tracks[i].Skill)!=i) return false;
  return true;
 }
 static_assert(Ordered());

 // No separate unlock flags. Save loading and refunds use the very same ranks.
 template<class Apply> inline void Trigger(const Training& build,Id skill,Apply apply)
 {
  const int i=static_cast<int>(skill);
  if(i<0 || i>=Count) return;
  for(int t=0;t<3 && build.Ranks[i]>=Gates[t];++t) apply(Tracks[i].Tiers[t]);
 }
}
