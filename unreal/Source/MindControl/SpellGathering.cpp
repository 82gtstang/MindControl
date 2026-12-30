#include "CryptHero.h"
#include "GatheringWorld.h"
#include "GrimoireLayout.h"
#include "CryptDungeons.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

FString ACryptHero::BookClock() const
{
 const int32 Minute=Ingredients.minute();
 return FString::Printf(TEXT("%02d:%02d"),Minute/60,Minute%60);
}

float ACryptHero::NightFactor() const
{
 const float Minute=float(Ingredients.minute());
 return 1.f-FMath::SmoothStep(300.f,420.f,Minute)+FMath::SmoothStep(1080.f,1200.f,Minute);
}

void ACryptHero::TickSpellcraft(float DeltaSeconds)
{
 if(!IsLocallyControlled())return;
 Ingredients.minutes+=DeltaSeconds;
 if(bSpellBookOpen && bPlantPage && !bInspectPlant)
  PlantYaw=FMath::Fmod(PlantYaw+.25f*DeltaSeconds,2.f*PI);
 FieldUpdate-=DeltaSeconds;
 if(FieldUpdate<=0.f)UpdateField();
 if(ChopTime>0.f)
 {
  ChopTime=FMath::Max(0.f,ChopTime-DeltaSeconds);
  if(ChopTime<=0.f)RefreshHandWeapon(EquippedWeapon);
 }
 if(SwiftTime>0.f)
 {
  SwiftTime=FMath::Max(0.f,SwiftTime-DeltaSeconds);
  if(SwiftTime<=0.f && !IsRiding())GetCharacterMovement()->MaxWalkSpeed=520.f;
 }
 WardTime=FMath::Max(0.f,WardTime-DeltaSeconds);
 CleanTime=FMath::Max(0.f,CleanTime-DeltaSeconds);
 VeilTime=FMath::Max(0.f,VeilTime-DeltaSeconds);
}

void ACryptHero::UpdateField()
{
 FieldUpdate=.4f;
 for(auto It=PickedUntil.CreateIterator();It;++It)
  if(It.Value()<=Ingredients.minutes)
  {
   GatheringWorld::Restore(GetWorld(),It.Key());
   It.RemoveCurrent();
  }
 GatheringWorld::SetMidnight(GetWorld(),IsMidnight());
 RefreshTracking();
}

void ACryptHero::RefreshTracking()
{
 bFoundSite=false;
 if(!Spellcraft::valid(TrackedPlant))return;
 const auto Site=GatheringWorld::Nearest(GetWorld(),GetActorLocation(),TrackedPlant);
 bFoundSite=Site.Id!=INDEX_NONE;
 TrackedSite=Site.Position;
}

FString ACryptHero::TrackHint() const
{
 if(!Spellcraft::valid(TrackedPlant))return {};
 if(!bFoundSite)return TEXT("All patches harvested. Allow time for regrowth.");
 const FVector Delta=TrackedSite-GetActorLocation();
 const TCHAR* Directions[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
 const int32 Compass=(FMath::RoundToInt(Delta.Rotation().Yaw/45.)+8)%8;
 const double Turn=FMath::FindDeltaAngleDegrees(GetControlRotation().Yaw,Delta.Rotation().Yaw);
 const TCHAR* Relative=Delta.Size2D()<185.?TEXT("here"):FMath::Abs(Turn)>150.?TEXT("behind"):
  FMath::Abs(Turn)<20.?TEXT("ahead"):Turn>0.?TEXT("right"):TEXT("left");
 return FString::Printf(TEXT("%s   %d m %s   /   %s%s"),UTF8_TO_TCHAR(Spellcraft::Plants[TrackedPlant].name),
  int32(FMath::RoundToInt(Delta.Size2D()/100.)),Directions[Compass],Relative,
  Spellcraft::nocturnal(TrackedPlant) && !IsMidnight()?TEXT("  (00:00)"):TEXT(""));
}

FString ACryptHero::SpellEffects() const
{
 FString Result;
 const auto Add=[&](const TCHAR* Label,float Seconds)
 {
  if(Seconds<=0.f)return;
  if(!Result.IsEmpty())Result+=TEXT("   ");
  Result+=FString::Printf(TEXT("%s %ds"),Label,FMath::CeilToInt(Seconds));
 };
 Add(TEXT("Ward"),WardTime);
 Add(TEXT("Swift"),SwiftTime);
 Add(TEXT("Pure"),CleanTime);
 Add(TEXT("Veil"),VeilTime);
 return Result;
}

FString ACryptHero::GatherLabel() const
{
 const int32 Kind=GatheringWorld::Find(GetWorld(),GetActorLocation()).Kind;
 if(!Spellcraft::valid(Kind))return {};
 if(Kind==Spellcraft::Wood)return TEXT("Chop wood");
 const bool Closed=Spellcraft::nocturnal(Kind) && !IsMidnight();
 return FString::Printf(TEXT("%s%s%s"),Closed?TEXT(""):TEXT("Gather "),UTF8_TO_TCHAR(Spellcraft::Plants[Kind].name),
  Closed?TEXT(" at midnight"):TEXT(""));
}

bool ACryptHero::GatherNearby()
{
 const auto Site=GatheringWorld::Find(GetWorld(),GetActorLocation());
 const int32 Kind=Site.Kind;
 if(!Spellcraft::valid(Kind))return false;
 if(AttackCooldown>0.f || StrikeDuration>0.f || bInventoryOpen || bBowAiming)return true;
 const bool Tree=Kind==Spellcraft::Wood;
 if(Spellcraft::nocturnal(Kind) && !IsMidnight())
  Dialogue=TEXT("Harvest 00:00-00:59. Wait with wood in Spell book > Plants.");
 else if(!Ingredients.canGather(Kind)) Dialogue=TEXT("Pouch full.");
 else if(Tree && Stamina<8.f) Dialogue=TEXT("Chopping requires 8 stamina.");
 else if(GatheringWorld::Harvest(GetWorld(),Site.Id))
 {
  PickedUntil.Add(Site.Id,Ingredients.minutes+Spellcraft::regrow(Kind));
  const int32 Amount=Tree && EquippedWeapon==ECryptWeapon::Axe && Ingredients.count[Kind]<Spellcraft::Capacity-1?2:1;
  Ingredients.count[Kind]+=Amount;
  SelectedPlant=Kind;
  if(Tree)
  {
   CancelSwordInput();
   SetActorRotation((Site.Position-GetActorLocation()).GetSafeNormal2D().Rotation());
   Stamina-=8.f;
   ChopTime=.74f;
   // Lend a hatchet for this swing only. Preserve weapon ownership and loot.
   RefreshHandWeapon(ECryptWeapon::Axe);
   AttackCooldown=.82f;
   PlayOceanAction(OceanAttack,ChopTime);
  }
  const int32 Award=Spellcraft::xp(Kind);
  AddExperience(Award);
  Dialogue=FString::Printf(TEXT("%s +%d   |   %d in pouch   |   +%d XP"),
   UTF8_TO_TCHAR(Spellcraft::Plants[Kind].name),Amount,Ingredients.count[Kind],Award);
  AppendEvent(Dialogue);
  RefreshTracking();
 }
 DialogueTime=2.5f;
 return true;
}

void ACryptHero::CampUntilMidnight()
{
 const FVector Here=GetActorLocation();
 if(IsMidnight())SpellFeedback=TEXT("Midnight harvest is open until 01:00.");
 else if(GetCombatEnemy() || AttackCooldown>0.f)SpellFeedback=TEXT("Finish combat before making camp.");
 else if(SailingShip.IsValid() || bSwimmingPool || !GetCharacterMovement()->IsMovingOnGround() ||
         CryptDungeons::ChartDungeon(Here)!=INDEX_NONE ||
         GetWorld()->LineTraceTestByChannel(Here,Here+FVector(0,0,1050),ECC_WorldStatic,
           FCollisionQueryParams(SCENE_QUERY_STAT(CampRoof),false,this)))
  SpellFeedback=TEXT("Move onto open ground under the sky to camp.");
 else if(!Ingredients.camp())SpellFeedback=TEXT("Chop a tree to collect wood first.");
 else
 {
  UpdateField();
  CloseBook();
  Dialogue=TEXT("Midnight  |  Harvest mandrake and nightshade until 01:00.");
  AppendEvent(Dialogue);
  DialogueTime=4.f;
 }
}

void ACryptHero::ToggleBook()
{
 if(CoopMenu.IsOpen() || bLeaving)return;
 if(bSpellBookOpen || bReagentShop){CloseBook();return;}
 if(IsSeated() || bInventoryOpen || bBowAiming)return;
 CancelSwordInput();
 MoveAxes=FVector2D::ZeroVector;
 ToggleInventory();
 bSpellBookOpen=true;
 ++PreviewRevision;
 SpellFeedback.Reset();
 if(auto* PC=Cast<APlayerController>(GetController()))PC->SetVirtualJoystickVisibility(false);
}

void ACryptHero::OpenReagents()
{
 SpellFeedback.Reset();
 bReagentShop=true;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->SetVirtualJoystickVisibility(false);
}

void ACryptHero::CloseBook()
{
 const bool Trade=bReagentShop;
 SpellDrag.reset();
 bSpellBookOpen=bReagentShop=bInspectPlant=bInspectSpell=false;
 PlantYaw=PlantPitch=0.f;
 OrbitFinger=INDEX_NONE;
 SpellFeedback.Reset();
 if(!Trade)bInventoryOpen=false;
 if(auto* PC=Cast<APlayerController>(GetController()))PC->SetVirtualJoystickVisibility(!bInventoryOpen);
}

// A press on a row still selects and previews it immediately. Defer opening
// the expanded view or clearing a slot until release, so either can be dragged.
bool ACryptHero::BeginSpellDrag(int32 Finger,float W,float H,const FVector2D& Point)
{
 if(SpellDrag.pending())return true;
 if(!bSpellBookOpen || bPlantPage || bInspectSpell || bReagentShop)return false;
 const Grimoire::Layout Page(W,H,true);
 const int32 Slot=Page.slotAt(Point.X,Point.Y);
 const float Slop=FMath::Max(6.f,Page.slot(0).w*.19f);
 if(Slot>=0)
 {
  SpellDrag.begin(Finger,Slot,QuickSpells.at(Slot),Point.X,Point.Y,Slop);
  return true;
 }
 if(Page.preview().hit(Point.X,Point.Y))
 {
  if(!SpellShortcuts::learned(SelectedSpell,GetLevel()))return false;
  SpellDrag.begin(Finger,SpellShortcuts::Preview,SelectedSpell,Point.X,Point.Y,Slop);
  return true;
 }
 if(Page.spellRowAt(Point.X,Point.Y)<0)return false;
 HandleBookTouch(W,H,Point);
 if(SpellShortcuts::learned(SelectedSpell,GetLevel()))
  SpellDrag.begin(Finger,SpellShortcuts::Row,SelectedSpell,Point.X,Point.Y,Slop);
 return true;
}

bool ACryptHero::EndSpellDrag(int32 Finger,float W,float H,const FVector2D& Point)
{
 if(!SpellDrag.move(Finger,Point.X,Point.Y))return false;
 const auto Drag=SpellDrag;
 SpellDrag.reset();
 if(!bSpellBookOpen || bPlantPage || bInspectSpell || bReagentShop || W<=0 || H<=0)return true;
 const Grimoire::Layout Page(W,H,true);
 const int32 Dest=Page.slotAt(Drag.x,Drag.y);
 if(Drag.active())
 {
  if(QuickSpells.bind(Dest,Drag.spell,GetLevel()))
   SpellFeedback=FString::Printf(TEXT("%s assigned to slot %d."),UTF8_TO_TCHAR(Spellcraft::Spells[Drag.spell].name),Dest+1);
 }
 else if(Drag.source==SpellShortcuts::Preview && Page.preview().hit(Drag.x,Drag.y))
  HandleBookTouch(W,H,Point);
 else if(SpellShortcuts::slot(Drag.source) && Drag.source==Dest)
 {
  QuickSpells.clear(Dest);
  SpellFeedback=FString::Printf(TEXT("Slot %d restored."),Dest+1);
 }
 return true;
}

bool ACryptHero::HandleBookTouch(float W,float H,const FVector2D& Point)
{
 const Grimoire::Layout Page(W,H,bSpellBookOpen && !bPlantPage && !bInspectSpell && !bReagentShop);
 const auto Hit=[&](Grimoire::Rect Area){return Area.hit(Point.X,Point.Y);};
 if(!bSpellBookOpen && !bReagentShop)
 {
  if(!bInventoryOpen && !bBowAiming && MapGesture.page==TravelMap::Page::Closed && Hit(Page.quick())){ToggleBook();return true;}
  if(bInventoryOpen && bGearPage && HasHerbShop() && SkillPage==INDEX_NONE &&
     !bAudioSettings && !bSatchelJournal && Hit(Page.shop())){OpenReagents();return true;}
  return false;
 }
 // The enlarged preview owns every touch, including the spot occupied by
 // Cast on the recipe page. Browsing never consults the player's inventory.
 if(bSpellBookOpen && bInspectSpell)
 {
  if(Hit(Page.close()))bInspectSpell=false;
  else if(Hit(Page.previewPrev()))SelectedSpell=(SelectedSpell+Spellcraft::SpellCount-1)%Spellcraft::SpellCount;
  else if(Hit(Page.previewNext()))SelectedSpell=(SelectedSpell+1)%Spellcraft::SpellCount;
  else return true;
  ++PreviewRevision;
  return true;
 }
 // Consume the whole inspection screen. Its arrow buttons browse species,
 // while the centre is reserved for the finger rotating the mesh.
 if(bSpellBookOpen && bInspectPlant)
 {
  if(Hit(Page.close()))bInspectPlant=false;
  else if(Hit(Page.inspectPrev()))SelectedPlant=(SelectedPlant+Spellcraft::Wood-1)%Spellcraft::Wood;
  else if(Hit(Page.inspectNext()))SelectedPlant=(SelectedPlant+1)%Spellcraft::Wood;
  else return true;
  PlantYaw=PlantPitch=0.f;
  return true;
 }
 if(Hit(Page.close())){CloseBook();return true;}
 SpellFeedback.Reset();
 if(bReagentShop)
 {
  for(int32 I=0;I<2;++I)
   if(Hit(Page.buy(I)))
   {
    const int32 Kind=I==0?Spellcraft::Garlic:Spellcraft::Ginseng;
    bool Seller=false;
    if(!HasHerbShop() || FindMerchant(&Seller)!=MerchantId || !Seller)SpellFeedback=TEXT("Return to the merchant.");
    else if(!Ingredients.canGather(Kind))SpellFeedback=TEXT("Pouch full.");
    else if(!Ingredients.buy(Kind,TreasureCount))SpellFeedback=TEXT("Not enough treasure.");
    else
    {
     SpellFeedback=FString::Printf(TEXT("%s +1   /   %d in pouch"),UTF8_TO_TCHAR(Spellcraft::Plants[Kind].name),StockCount(Kind));
     AppendEvent(SpellFeedback);
    }
   }
  return true;
 }
 if(Hit(Page.spells())){bPlantPage=false;++PreviewRevision;return true;}
 if(Hit(Page.plants())){bPlantPage=true;return true;}
 if(bPlantPage && SelectedPlant>=0 && SelectedPlant<Spellcraft::Wood && Hit(Page.specimen()))
 {
  PlantYaw=PlantPitch=0.f;
  bInspectPlant=true;
  return true;
 }
 if(!bPlantPage && Spellcraft::known(SelectedSpell))
 {
  if(Hit(Page.preview()))
  {
   bInspectSpell=true;
   ++PreviewRevision;
   return true;
  }
  int32 IngredientRow=0;
  for(int Kind:Spellcraft::Spells[SelectedSpell].needs)
  {
   if(Kind<0 || Kind>=Spellcraft::Wood)continue;
   if(!Hit(Page.ingredient(IngredientRow++,SelectedSpell)))continue;
   // Leave the highlighted recipe intact so Spells returns to it.
   SelectedPlant=Kind;
   bPlantPage=true;
   return true;
  }
 }
 int32& Choice=bPlantPage?SelectedPlant:SelectedSpell;
 const int32 Total=bPlantPage?int32(Spellcraft::PlantCount):int32(Spellcraft::SpellCount);
 const int32 Start=Choice/Grimoire::Rows*Grimoire::Rows;
 for(int32 I=0;I<Grimoire::Rows && Start+I<Total;++I)
  if(Hit(Page.row(I)))
  {
   Choice=Start+I;
   if(!bPlantPage)++PreviewRevision;
   return true;
  }
 if(Hit(Page.prev()) || Hit(Page.next()))
 {
  const int32 Pages=(Total+Grimoire::Rows-1)/Grimoire::Rows;
  const int32 Next=(Start/Grimoire::Rows+(Hit(Page.prev())?Pages-1:1))%Pages;
  Choice=FMath::Min(Next*Grimoire::Rows+Choice-Start,Total-1);
  if(!bPlantPage)++PreviewRevision;
 }
 else if(bPlantPage && Hit(Page.track()))
 {
  TrackedPlant=TrackedPlant==SelectedPlant?INDEX_NONE:SelectedPlant;
  RefreshTracking();
 }
 else if(bPlantPage && Hit(Page.camp()))CampUntilMidnight();
 else if(!bPlantPage && Hit(Page.cast()))CastFormula(SelectedSpell);
 return true;
}
