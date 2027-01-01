#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UObject/ObjectKey.h"
#include "CryptQuestData.h"
#include "CryptCombat.h"
#include "CryptSkills.h"
#include "SkillAttack.h"
#include "GildedCrownTable.h"
#include "GildedCrownDice.h"
#include "StagStay.h"
#include "Spellcraft.h"
#include "HeroClasses.h"
#include "QuickSpells.h"
#include "TravelCamera.h"
#include "TravelMap.h"
#include "RavenTravel.h"
#include "CoopMenu.h"
#include "CoopLink.h"
#include "CoopLobby.h"
#include "CoopOnline.h"
#include "CoopPackets.h"
#include "GunnerLoad.h"
#include "SternBoarding.h"
#include "GuildJobs.h"
#include "StableTrade.h"
#include "GamepadControls.h"
#include "RealmMenu.h"
#include "CryptHero.generated.h"
namespace SpellCastVisual { struct FPlayback; }
struct FCryptQuestMarker
{
 FVector Location;
 int32 QuestIndex;
 uint8 Stage=GuildJobs::Objective;
};

UCLASS()
class MINDCONTROL_API ACryptHero : public ACharacter
{
 GENERATED_BODY()
public:
 ACryptHero();
 bool IsRiding() const {return bMounted;}
 FVector RiderSeat() const;
 StableTrade::Action HorseAction() const;
 int32 GuildDesk=INDEX_NONE,GuildSelection=0;
 GuildJobs::Stage JobStage(int32 Index) const;
 FString JobReturnName(int32 Index) const;
 bool IsJobIssuer(int32 Index,int32 Desk) const;
 void ChooseGuildJob(int32 Index);
 void PreviousJob();
 void NextJob();
 void CloseGuild();
 int32 HeroClassId=INDEX_NONE;
 bool bHasAdventure=false,bHeroReady=false;
 bool IsSaveProtected() const {return bProtectSave;}
 void ChooseHeroClass(int32 Choice);
 FCoopMenu CoopMenu;
 // Options, pause and the graphics panel. See RealmSettings.cpp.
 FRealmMenu Realm;
 bool MenuOpen() const {return CoopMenu.IsOpen() || Realm.IsOpen();}
 bool IsLeaving() const {return bLeaving;}
 bool HasPartner() const {return bCoopActive;}
 bool PadSteps() const {return bPadSteps;}
 void OpenPause();
 FCoopLink CoopLink;
 FCoopLobby CoopLobby;
 FCoopOnline CoopOnline;
 bool CoopPress(FVector2D Point,float W,float H);
 bool IsCoopGuest() const {return bGuestSession;}
 void PushCoopShelf(){SendVisit(CoopNet::Action::Shelf);}
 ACryptHero* CoopTarget(const class ACryptMonster* Foe);
 bool CoopStrike(class ACryptMonster* Enemy,float Rating,float Dexterity,ECryptDamage Element);
 const ACryptHero* Partner() const {return CoopPartner.Get();}
 virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
 bool bSpellBookOpen=false,bReagentShop=false,bPlantPage=false;
 bool bInspectPlant=false;
 bool bInspectSpell=false;
 uint32 PreviewRevision=0;
 SpellShortcuts::Bar QuickSpells;
 SpellShortcuts::Gesture SpellDrag;
 float PlantYaw=0.f,PlantPitch=0.f;
 int32 SelectedSpell=0,SelectedPlant=0,TrackedPlant=INDEX_NONE;
 FString SpellFeedback;
 FString BookClock() const;
 bool IsMidnight() const { return Ingredients.midnight(); }
 bool IsVeiled() const { return VeilTime>0.f || IsSneakingAboard(); }
 bool IsClimbingStern() const {return SternVisit.climbing() || (bCoopProxy && PartnerOnRope);}
 bool IsSneakingAboard() const {return SternVisit.quiet && SternVessel.IsValid();}
 AActor* GetSneakShip() const {return SternVessel.Get();}
 float SternClimbPhase() const;
 float SternClimbWeight() const;
 void StopSneaking() {SternVisit.quiet=false;}
 float NightFactor() const;
 FString TrackHint() const;
 FString SpellEffects() const;
 FString CastIssue(int32 Index) const;
 float ManaCost(int32 Index) const;
 bool HasHerbShop() const { return MerchantId!=INDEX_NONE && bHerbVendor; }
 int32 StockCount(int32 Kind) const { return Spellcraft::valid(Kind)?Ingredients.count[Kind]:0; }
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
 virtual void CalcCamera(float DeltaTime,struct FMinimalViewInfo& OutResult) override;
 virtual void Tick(float DeltaSeconds) override;
 UFUNCTION(BlueprintCallable) void Attack();
 UFUNCTION(BlueprintCallable) void SpinAttack();
 UFUNCTION(BlueprintCallable) void Interact();
 UFUNCTION(BlueprintCallable) void EquipSword(bool bEquip);
 void DefeatedRoadRaider();
 bool bPokerOpen=false;
 bool bWatchingStage=false;
 bool IsSeated() const { return bPokerOpen || bWatchingStage || Inn.busy() || bRavenLiftOpen || GuildDesk!=INDEX_NONE; }
 bool bRavenLiftOpen=false;
 int32 RavenLiftStop() const;
 bool IsInEscapeCave() const { return bInEscapeCave; }
 bool HasCastleChart() const
 {
  const auto At=GetActorLocation();
  return bInPrison || bInEscapeCave || RavenTravel::HighChart(At.X,At.Y,At.Z);
 }
 bool IsInPrison() const { return bInPrison; }
 bool IsCellLocked() const { return Prison.locked; }
 bool IsStoneOpen() const { return Prison.opened; }
 const StagStay::Stay& GetInnStay() const {return Inn;}
 static const TCHAR* RoomName(int32 Number);
 int32 InnTarget() const;
 AActor* FindAudienceSeat() const;
 void SitDown(const FVector& Location,const FRotator& Facing);
 void StandUpFromSeat();
 bool bDiceGame=false;
 CrownDice::Game DiceGame;
 GildedCrown::Table Poker;
 FVector SeatExit=FVector::ZeroVector;
 FRotator SeatExitRotation=FRotator::ZeroRotator;
 FVector PokerTableSurface=FVector::ZeroVector;
 bool bSeatWasHidden=false;
 bool bPokerFurnished=false;
 UPROPERTY() class UAnimSequence* OceanPokerSit=nullptr;
 float PokerDelay=0;
 float PokerTurnInterval=.65f;
 bool bHeardPubWelcome=false;
 uint8 PubPlayerGreetings=0;
 float PlayPubVoice(const TCHAR* Speaker,const TCHAR* Cue);
 void TickPoker(float DeltaSeconds);
 void TryPubWelcome();
 int32 PokerButton=0;
 void StartPoker();
 void RefreshCrownDiceMeshes();
 void PokerAction(int32 Choice);
 int32 PokerRaiseTarget=0;
 bool bPokerRaiseEntry=false;
 FString PokerRaiseDigits;
 bool CanPokerRaise() const;
 int32 PokerMinRaiseTarget() const;
 int32 PokerMaxRaiseTarget() const;
 int32 GetPokerRaiseTarget() const;
 void PokerRaiseInput(int32 Choice);
 void LeavePoker();
 AActor* FindPokerSeat() const;
 int32 BombCount=0;
 bool bCastlePassageOpen=false;
 bool bBookshelfOpen=false;
 bool bBookshelfGoldClaimed=false;
 void AddBomb();
 void BuyBomb();
 void UseBomb(bool bThrown=false);
 TWeakObjectPtr<AActor> BurningBomb,GuestBombSeal;
 double GuestBlastUntil=0.;
 void SecretNotice(const FString& Message) { AppendEvent(Message); }
 void WatchNotice(const FString& Message)
 {
  AppendEvent(Message);
  if(!IsSeated()) {Dialogue=Message; DialogueTime=3.f;}
 }
 void ReceiveCombatHit(float Rating,float Dexterity,ECryptDamage Element);
 void CheckDungeonClear(int32 Dungeon);
 void ShowSpell(FVector From,FVector To,ECryptDamage Element,FLinearColor Color);
 int32 SkillPage=INDEX_NONE, SkillDetail=INDEX_NONE;
 int32 SkillPoints() const { return Training.Available(Level); }
 bool IsSkillTrialAvailable() const { return bSkillTrialAvailable; }
 bool IsSkillTrial() const { return bSkillTrial; }
 bool IsPreviewingSkill() const { return SkillPreviewTime>0.f; }
 void ToggleSkillTrial() { if(IsSkillTrialAvailable() && !IsPreviewingSkill()) bSkillTrial=!bSkillTrial; }
 void PreviewAbility(int32 SkillIndex,int32 Tier);
 int32 AssignedSkill() const {return AttackSlot.available(GetTraining())?AttackSlot.skill:INDEX_NONE;}
 int32 AssignedTier() const {return AssignedSkill()!=INDEX_NONE?AttackSlot.tier:INDEX_NONE;}
 int32 DraggedSkill() const {return SkillDrag.moving?SkillDrag.skill:INDEX_NONE;}
 int32 DraggedTier() const {return SkillDrag.moving?SkillDrag.tier:INDEX_NONE;}
 FVector2D SkillDragPoint() const {return FVector2D(SkillDrag.x,SkillDrag.y);}
 float SkillAttackCooldown() const {return FMath::Max(AttackCooldown,StrikeDuration-StrikeAge);}
 const CryptSkills::Training& GetTraining() const { return CryptSkills::Effective(Training,IsSkillTrial()); }
 int32 GetLevel() const { return Level; }
 int32 GetExperience() const { return Experience; }
 int32 ExperienceNeeded() const { return CryptSkills::Need(Level); }
 FString GetArrowLabel() const;
 bool IsSwimmingInPool() const { return bSwimmingPool; }
 bool IsBowAiming() const { return bBowAiming; }
 bool IsSailing() const { return SailingShip.IsValid(); }
 GunnerLoad::Controls Guns;
 bool IsCrewHelm() const {return IsSailing() && bCoopActive && !bGuestSession;}
 float CannonReload(int32 Side) const {return ReloadTime[Side>0?1:0];}
 float GetHealth() const { return Health; }
 float GetStamina() const { return Stamina; }
 float GetMana() const { return Mana; }
 float GetArmorRating() const;
 float GetDexterity() const;
 float WeaponDamage() const;
 FString GetCombatTarget() const;
 int32 GetChartIndex() const { return ChartIndex; }
 const TSet<int32>& GetChartTiles() const { return ChartTiles; }
 const TArray<FString>& GetEventLog() const { return EventLog; }
 void ReportGateTaunt(const FString& Line) { AppendEvent(FString(TEXT("Gate warden: "))+Line); }
 int32 GetLogOffset() const { return LogOffset; }
 FString GetRelicSummary() const;
 FString GetGearSelection() const;
 FString GetMerchantStock() const;
 FString GetEquippedGear() const;
 FString GetGearAction() const;
 bool IsTorchEquipped() const { return bTorchEquipped; }
 void ToggleTorch();
 bool bGearPage=false;
 bool ShowsInnList() const
 {
  return bInventoryOpen && SkillPage==INDEX_NONE && !bSpellBookOpen && !bReagentShop && !IsSeated();
 }
 TravelMap::Gesture MapGesture;
 bool PressMap(int32 Finger,FVector2D Point,const struct FCryptHudLayout& Layout);
 void TravelToInn(int32 Destination);
 int32 MerchantId=INDEX_NONE;
 const class ACryptMonster* GetCombatEnemy() const;
 void NoticeEnemy(class ACryptMonster* Enemy);
 void ReportEnemyHit(class ACryptMonster* Enemy,float Damage);
 void EquipWeapon(ECryptWeapon Weapon);
 bool OwnsWeapon(ECryptWeapon Weapon) const;
 FString GetQuestJournal() const;
 FString GetInteractionLabel() const;
 void SaveProgress();
 void RestoreProgress();
 void GetQuestMapMarkers(TArray<FCryptQuestMarker>& Markers) const;
 const TArray<FVector>& GetStrikeTrail() const { return StrikeTrail; }
 float GetStrikeStrength() const;
 FString SaveStatus;
 bool bSatchelJournal=false;
 int32 GetPackedObjectiveCount(int32 Index) const;
 FString InspectedItem;
 FString Dialogue;
 ECryptWeapon EquippedWeapon = ECryptWeapon::Unarmed;
 UPROPERTY(BlueprintReadOnly) bool bSwordEquipped = false;
 UPROPERTY(BlueprintReadOnly) int32 TreasureCount = 0;
 UPROPERTY(BlueprintReadOnly) bool bInventoryOpen = false;
 UFUNCTION(BlueprintCallable) void ToggleInventory();
 UFUNCTION(BlueprintCallable) void AddTreasure(int32 Amount = 1) { TreasureCount += Amount; }
 bool UsingGamepad() const {return PadCursor.active;}
 bool GamepadMenuOpen() const;
 bool AimingWithLT() const {return bBowAiming && BowAimFinger==HeroPad::Aim;}
 const HeroPad::Cursor& GamepadCursor() const {return PadCursor;}
 void TouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
 void TouchReleased(ETouchIndex::Type FingerIndex,FVector Location);
 void TouchMoved(ETouchIndex::Type FingerIndex,FVector Location);
 float GetAudioSetting(int32 Index) const;
 void SetAudioSetting(int32 Index,float Value);
protected:
 void LoadRealm();
 void SaveRealm() const;
 void TickRealm();
 void HandleRealm(const RealmUI::Event& Event);
 void ApplyPicture();
 void ApplyControls();
 void SweepScenery();
 void LeaveToTitle();
 void PhoneBack();
 void Buzz(float Strength);
 std::array<int,RealmUI::Pictures> ShownPicture{};
 struct FReach {float Start=0.f,Far=0.f,Scale=1.f;bool bGreen=false;};
 TMap<TObjectKey<class UPrimitiveComponent>,FReach> SceneryReach;
 struct FSunlight {bool bShadow=true;float Moving=0.f,Still=0.f;};
 TMap<TObjectKey<class UDirectionalLightComponent>,FSunlight> Sunlight;
 double NextSweep=0.;
 bool bRealmStale=false,bTouchStale=false,bWorldHeld=false,bPadSteps=false;
 HeroPad::Cursor PadCursor;
 HeroPad::Trigger PadAim,PadAttack;
 void BindGamepad(UInputComponent* Input);
 void TickGamepad(float DeltaSeconds);
 void GamepadPress(FKey Key);
 void GamepadRelease(FKey Key);
 void GamepadBack(float W,float H);
 void PointAtMenu(float W,float H);
 void CancelGamepad();
 void CancelPadDrag();
 void PointerPressed(int32 FingerIndex,FVector Location);
 void PointerMoved(int32 FingerIndex,FVector Location);
 void PointerReleased(int32 FingerIndex,FVector Location);
 StableTrade::Contract HorseTrade;
 TWeakObjectPtr<AActor> PersonalHorse;
 bool bMounted=false;
 FVector PreRideMeshLocation=FVector::ZeroVector;
 FVector FootCamera=FVector::ZeroVector;
 float FootArm=0.f;
 double HorseTravel=0.;
 void HorseMessage(const FString& Message);
 bool UseHorse();
 void SetRiding(bool bRide);
 void UpdateHorse(float DeltaSeconds);
 void StableHorse();
 bool DeliverHorse(const FVector& At,double Yaw);
 bool StepDown();
 bool OpenGuild();
 uint8 JobOrigins[CryptQuests::Count]{};
 void PresentJob(int32 Index,int32 Desk);
 virtual void BeginPlay() override;
 bool bProtectSave=false,bPendingClassSave=false;
 float ClassBonus(HeroClasses::Trait Kind) const {return HeroClasses::bonus(HeroClassId,Kind);}
 bool bCoopProxy=false,bCoopActive=false,bGuestSession=false,bGameShown=false,bLeaving=false;
 TWeakObjectPtr<ACryptHero> CoopPartner,CoopOwner;
 TMap<int32,TWeakObjectPtr<ACryptMonster>> CoopEnemies;
 TArray<TWeakObjectPtr<class ACryptTownActor>> CoopObjectives;
 TMap<int32,double> LastVisitorHit;
 double NextSnapshot=0.,LastSnapshot=0.;
 FVector PartnerAt=FVector::ZeroVector;
 float PartnerYaw=0.f;
 int32 PartnerClip=INDEX_NONE;
 bool TickCoop(float DeltaSeconds);
 bool SendCoop(const CoopNet::Frame& Data);
 void SendSnapshot();
 bool ReadCoop(const CoopNet::Frame& Data);
 bool SetPartnerPose(const CoopNet::Frame& Data);
 bool ArriveAtHost(const FVector& At,float Yaw);
 void ApplyCoopWorld(const CoopNet::Frame& Data,bool bInitial);
 void SendVisit(CoopNet::Action Action,int32 Target=0);
 void ReceiveVisit(CoopNet::Action Action,int32 Target);
 void FinishCoop();
 StagStay::Stay Inn;
 bool bInnWasHidden=false;
 FTransform StandingMesh=FTransform::Identity;
 UPROPERTY() class UAnimSequence* OceanSleep=nullptr;
 bool InteractAtInn();
 void BeginInnVisit();
 void EndInnVisit();
 void ConfirmRoom();
 void LeaveDesk();
 void PreviousRoom();
 void NextRoom();
 void TickInn(float DeltaSeconds);
 void SetLyingDown(bool bInBed);
 void SetRestGearHidden(bool bHide);
 void InnCamera(struct FMinimalViewInfo& OutResult) const;
 int32 OrbitFinger=INDEX_NONE;
 float OrbitRate=0.f;
 FVector2D OrbitStart=FVector2D::ZeroVector;
 FVector2D BowDragPoint=FVector2D::ZeroVector;
 SternBoarding::Passage SternVisit;
 bool PartnerOnRope=false;
 TWeakObjectPtr<AActor> SternVessel;
 FVector SternStart=FVector::ZeroVector;
 FVector SternLast=FVector::ZeroVector;
 int32 NearbyStern() const;
 void BeginSternClimb(int32 Slot);
 void UpdateSternClimb(float DeltaSeconds);
 void LeaveStern();
 bool InteractWithShip();
 int32 SailingIndex() const;
 void TakeStation(AActor* Vessel);
 void PlaceCrew();
 void LandCrew(int32 Pier);
 void CaptureVoyage(CoopNet::Voyage& Sea) const;
 bool ApplyVoyage(const CoopNet::Frame& Data,bool bInitial);
 int32 LastPier=INDEX_NONE;
 FVector RemoteHull=FVector::ZeroVector;
 float RemoteHeading=0.f;
 bool bPartnerOnDeck=false;
 AActor* FindBoardableShip() const;
 void UpdateSailing(float DeltaSeconds);
 void ReturnVessel();
 void FirePort() { if(!IsCoopGuest() || !Guns.manual) FireBroadside(-1); }
 void FireStarboard() { if(!IsCoopGuest() || !Guns.manual) FireBroadside(1); }
 void FireBroadside(int32 Side);
 void LaunchBroadside(int32 Side);
 void ReplayBroadside(const CoopNet::Frame& Data);
 void UpdateCannonballs(float DeltaSeconds);
 void ClearCannonballs();
 float ReloadTime[2]={0.f,0.f};
 struct FRoundShot
 {
  TWeakObjectPtr<AActor> Ball,Source;
  bool bWarning=false;
  FVector Origin,Initial;
  double Age=0.,WaterTime=0.;
 };
 TArray<FRoundShot> FlyingShots;
 TWeakObjectPtr<AActor> SailingShip;
 FTransform Embarkation=FTransform::Identity;
 bool bWasClaimed=false;
 float SailThrottle=0.f;
 float HelmInput=0.f;
 float ShipSpeed=0.f;
 void JumpOrSwim();
 void UpdateSwimming(float DeltaSeconds);
 UPROPERTY() class USoundBase* FantasyMusic=nullptr;
 UPROPERTY() class USoundBase* BattleMusic=nullptr;
 UPROPERTY() class USoundBase* FootstepSound=nullptr;
 UPROPERTY() class USoundBase* SwimSound=nullptr;
 UPROPERTY() class USoundBase* PunchSound=nullptr;
 UPROPERTY() class USoundBase* SwordSound=nullptr;
 UPROPERTY() class UAudioComponent* MusicPlayer=nullptr;
 float MusicVolume=.45f;
 float EffectsVolume=.65f;
 float MasterVolume=1.f, BattleVolume=.45f, FootstepVolume=.325f, SwimmingVolume=.65f;
 float StepAudioTime=0.f;
 bool bSwimmingPool=false;
 float SwimDepthInput=0.f;
 double SwimTargetZ=0.;
 float SwimBurstTime=0.f;
 float SwimBurstCooldown=0.f;
 FVector SwimBurstDirection=FVector::ZeroVector;
 void MoveForward(float Value);
 void MoveRight(float Value);
 void Turn(float Value);
 void LookUp(float Value);
 void TurnRate(float Value);
 void LookUpRate(float Value);
 void ApplyPrecisionMovement(float DeltaSeconds);
 TravelCamera::Follow TravelView;
 FVector2D MoveAxes=FVector2D::ZeroVector;
 UPROPERTY() class USpringArmComponent* CameraBoom;
 UPROPERTY() class UCameraComponent* FollowCamera;
 UPROPERTY() class UStaticMeshComponent* SwordVisual;
 UPROPERTY() class UProceduralMeshComponent* SwordBlade=nullptr;
 void BuildSwordBlade();
 void UpdateSwordVisual();
 UPROPERTY() class UStaticMeshComponent* WeaponHead;
 UPROPERTY() class UStaticMeshComponent* WeaponGrip;
 class ACryptTownActor* GetInteractionTarget() const;
 int32 ActiveWeaponMask = 17;
 int32 QuestProgress[CryptQuests::Count] = {};
 uint8 QuestState[CryptQuests::Count] = {};
 void AppendEvent(const FString& Message);
 void UpdateChart();
 RavenTravel::Cell Prison;
 bool bInEscapeCave=false,bInPrison=false;
 UPROPERTY(Transient) class UPointLightComponent* UndercroftLight=nullptr;
 void TickUndercroft();
 void ApplyCellState();
 bool NearCellStone() const;
 void SetLiftMenu(bool bOpen);
 void ChooseLiftStop(int32 Index);
 AActor* FindSecret(const FVector* Blast=nullptr) const;
 void ScrollLog(int32 Delta);
 TSet<int32> ChartTiles;
 TSet<int32> OpenSecrets;
 TArray<FString> EventLog;
 TArray<int32> Relics;
 int32 GearIndex=0, StockIndex=0;
 CryptSkills::Training Training;
 bool bSkillTrialAvailable=false,bSkillTrial=false;
 float SkillPreviewTime=0.f;
 TWeakPtr<SpellCastVisual::FPlayback> SkillVisuals;
 uint8 SkillVisualCycle[CryptSkills::Count]={};
 SwordSlot::Slot AttackSlot;
 SwordSlot::Drag SkillDrag;
 SwordSlot::Sequence SkillStrike;
 TWeakObjectPtr<ACryptMonster> SkillVictim;
 TWeakPtr<SpellCastVisual::FPlayback> AttackVisuals;
 float SkillDragThreshold=0.f,PendingBlock=0.f;
 int32 MotionSkill=INDEX_NONE;
 void SetAttackSlot(const SwordSlot::Slot& Slot);
 void EndSkillDrag(int32 Finger,FVector2D Point);
 UAnimSequence* FindSkillClip(int32 SkillIndex);
 void ShowSkillWeapon(int32 SkillIndex);
 ECryptWeapon VisibleWeapon() const;
 UPROPERTY(Transient) class UCurveFloat* SkillTravelCurve=nullptr;
 void BeginSkillTravel(CryptSkills::Id Id);
 void ResetSkillStrike();
 void StartSkillStrike();
 void UpdateSkillStrike();
 void ResolveSkillContact();
 bool InSkillRange(ACryptMonster* Foe,CryptSkills::Id Id) const;
 void ApplyAbility(const CryptSkills::Ability& Ability,ACryptMonster* Enemy,float DamageDealt,ACryptMonster* Exclude);
 void TriggerSkill(CryptSkills::Id Skill,ACryptMonster* Enemy,float DamageDealt=0.f,ACryptMonster* Exclude=nullptr);
 float Bonus(CryptSkills::Id Skill) const { return GetTraining().Fraction(Skill); }
 int32 Level=1, Experience=0;
 int32 ArrowType=0;
 int32 Arrows[3]={30,10,10};
 UPROPERTY() class UStaticMeshComponent* BowVisual=nullptr;
 UPROPERTY() class UStaticMeshComponent* ArmorVisual=nullptr;
 UPROPERTY() class UStaticMeshComponent* QuiverVisual=nullptr;
 UPROPERTY() class UStaticMeshComponent* TorchVisual=nullptr;
 UPROPERTY() class UPointLightComponent* TorchLight=nullptr;
 bool bTorchEquipped=false;
 void UpdateTorch();
 void AddExperience(int32 Points);
 void UpdateGearVisuals();
 void FireBow(bool bPrecise=false,FVector ShotStart=FVector::ZeroVector,FVector ShotDirection=FVector::ForwardVector);
 void AttackPressed();
 void AttackReleased();
 void BeginSwordInput(int32 Finger);
 void EndSwordInput(int32 Finger);
 void UpdateSwordInput();
 void CancelSwordInput();
 void RequestSwordStrike(bool bFullSwing);
 bool bSwordInputHeld=false;
 bool bSwordHoldFired=false;
 int32 SwordInputFinger=INDEX_NONE;
 double SwordInputStart=0.;
 FVector GetBowAimOrigin() const;
 void BeginBowAim(int32 Finger);
 void EndBowAim(bool bShoot);
 bool bBowAiming=false;
 bool bAimWasHidden=false;
 int32 BowAimFinger=INDEX_NONE;
 FRotator PreAimRotation=FRotator::ZeroRotator;
 struct FFlameVisual
 {
  FVector Start=FVector::ZeroVector;
  FVector End=FVector::ZeroVector;
  TArray<TWeakObjectPtr<class AStaticMeshActor>> Parts;
  double Radius=0.;
  float Age=0.f;
  float Duration=0.f;
  bool bRising=false;
 };
 TArray<FFlameVisual> Flames;
 void SpawnFlame(FVector Start,FVector End,double Radius,float Duration,bool bRising=false,float Delay=0.f,bool bArrow=false);
 void UpdateFlames(float DeltaSeconds);
 void IgniteBuilding(FVector Position);
 void BuyArrows();
 int32 LootWeapon=INDEX_NONE, LootArmor=INDEX_NONE;
 int32 FindMerchant(bool* Reagents=nullptr) const;
 bool bHerbVendor=false;
 Spellcraft::Pouch Ingredients;
 TMap<int32,double> PickedUntil;
 float WardTime=0.f,SwiftTime=0.f,CleanTime=0.f,VeilTime=0.f;
 float FieldUpdate=0.f,ChopTime=0.f;
 FVector TrackedSite=FVector::ZeroVector;
 bool bFoundSite=false;
 void ToggleBook();
 void BookShortcut() {if(!IsClimbingStern())ToggleBook();}
 void CloseBook();
 void OpenReagents();
 void CampUntilMidnight();
 bool HandleBookTouch(float W,float H,const FVector2D& Point);
 void TickSpellcraft(float DeltaSeconds);
 bool BeginSpellDrag(int32 Finger,float W,float H,const FVector2D& Point);
 bool EndSpellDrag(int32 Finger,float W,float H,const FVector2D& Point);
 void UpdateField();
 void RefreshTracking();
 bool GatherNearby();
 FString GatherLabel() const;
 void CastFormula(int32 Index);
 void RefreshHandWeapon(ECryptWeapon Weapon);
 int32 StockItem() const;
 void UseGear();
 void BuyGear();
 void SellGear();
 int32 ChartIndex=INDEX_NONE;
 int32 LogOffset=0;
 TWeakObjectPtr<class ACryptMonster> CombatEnemy;
 float CombatEnemyTime=0.f;
 void CastSpell(ECryptDamage Element);
 void CastFire() { CastSpell(ECryptDamage::Fire); }
 void CastStorm() { CastSpell(ECryptDamage::Storm); }
 float Health=100.f, Stamina=100.f, Mana=75.f;
 float RecoveryDelay=0.f, HurtCooldown=0.f, SpellCooldown=0.f;
 uint32 ClearedDungeons=0;
 float WeaponReach() const;
 float WeaponDamageFor(ECryptWeapon Weapon) const;
 void CycleWeapon();
 void StartStrike(bool bSpin,bool bContinueSwordCombo=false,bool bFullSwing=false);
 int32 SwordComboStep=0;
 TArray<bool> QueuedSwordModes;
 bool bSwordThrust=false;
 void UpdateStrike(float DeltaSeconds);
 void ResolveStrike();
 FName GripBone;
 TArray<FVector> StrikeTrail;
 float StrikeAge=0.f;
 float StrikeDuration=0.f;
 float TrailSampleTime=0.f;
 bool bSpinStrike=false;
 bool bStrikeResolved=false;
 ECryptWeapon StrikeWeapon=ECryptWeapon::Unarmed;
 float AttackCooldown = 0;
 float DialogueTime = 0.f;
 UPROPERTY() class UAnimSequence* OceanIdle = nullptr;
 UPROPERTY() class UAnimSequence* OceanWalk = nullptr;
 UPROPERTY() class UAnimSequence* OceanRun = nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkDiagonal = nullptr;
 UPROPERTY() class UAnimSequence* OceanRunDiagonal = nullptr;
 UPROPERTY() class UAnimSequence* OceanSwim = nullptr;
 UPROPERTY() class UAnimSequence* OceanTreadWater = nullptr;
 UPROPERTY() class UAnimSequence* OceanJump = nullptr;
 UPROPERTY() class UAnimSequence* OceanAttack = nullptr;
 UPROPERTY() class UAnimSequence* OceanCast=nullptr;
 UPROPERTY() class UAnimSequence* OceanCastAura=nullptr;
 UPROPERTY() class UAnimSequence* OceanCastLeap=nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkCast=nullptr;
 UPROPERTY() class UAnimSequence* OceanRunCast=nullptr;
 bool IsCastingMotion() const;
 UPROPERTY() class UAnimSequence* OceanSwordThrust = nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkSwordThrust = nullptr;
 UPROPERTY() class UAnimSequence* OceanRunSwordThrust = nullptr;
 UPROPERTY() class UAnimSequence* OceanSwordAttack = nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkSwordAttack = nullptr;
 UPROPERTY() class UAnimSequence* OceanRunSwordAttack = nullptr;
 UPROPERTY() class UAnimSequence* OceanSwordAttack2=nullptr;
 UPROPERTY() class UAnimSequence* OceanSwordAttack3=nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkSwordAttack2=nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkSwordAttack3=nullptr;
 UPROPERTY() class UAnimSequence* OceanRunSwordAttack2=nullptr;
 UPROPERTY() class UAnimSequence* OceanRunSwordAttack3=nullptr;
 UPROPERTY() class UAnimSequence* OceanWalkAttack = nullptr;
 UPROPERTY() class UAnimSequence* OceanRunAttack = nullptr;
 UPROPERTY() class UAnimSequence* OceanSpin = nullptr;
 UPROPERTY() class UAnimSequence* ActiveOceanAnimation = nullptr;
 float OceanActionTime = 0.f;
 float OceanRunMorph=0.f;
 float OceanFootPhase=-1.f;
 float OceanJumpPhase=0.f;
 void StartOceanClip(class UAnimSequence* Sequence,bool bLoop,float Position,float BlendSeconds);
 float OceanClipPosition() const;
 void SetOceanClipRate(float Rate);
 void PlayOceanAction(class UAnimSequence* Sequence, float Duration);
};
