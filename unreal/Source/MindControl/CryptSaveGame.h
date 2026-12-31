#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "CryptSaveGame.generated.h"

UCLASS()
class MINDCONTROL_API UCryptSaveGame : public USaveGame
{
 GENERATED_BODY()

public:
 UPROPERTY(SaveGame) int32 Version=1;
 // Optional tagged fields let older adventures choose a class without restarting.
 UPROPERTY(SaveGame) int32 HeroClassId=INDEX_NONE;
 UPROPERTY(SaveGame) int32 SelectedSpellId=0;
 UPROPERTY(SaveGame) FVector HeroLocation=FVector::ZeroVector;
 UPROPERTY(SaveGame) FRotator HeroRotation=FRotator::ZeroRotator;
 UPROPERTY(SaveGame) FRotator ViewRotation=FRotator::ZeroRotator;
 UPROPERTY(SaveGame) int32 Treasure=0;
 // Optional fields. Earlier adventures start with no horse.
 UPROPERTY(SaveGame) bool bOwnsHorse=false;
 UPROPERTY(SaveGame) bool bHorseOut=false;
 UPROPERTY(SaveGame) bool bRiding=false;
 UPROPERTY(SaveGame) FVector HorseGround=FVector::ZeroVector;
 UPROPERTY(SaveGame) double HorseYaw=0.;
 // Optional tagged field. Older adventures load without an outstanding key.
 UPROPERTY(SaveGame) int32 StagRoom=INDEX_NONE;
 UPROPERTY(SaveGame) TArray<int32> SpellSupplies;
 UPROPERTY(SaveGame) TArray<int32> QuickSpellIds;
 UPROPERTY(SaveGame) double FieldMinutes=540.;
 UPROPERTY(SaveGame) TMap<int32,double> GatherCooldowns;
 UPROPERTY(SaveGame) int32 TrackedIngredient=INDEX_NONE;
 UPROPERTY(SaveGame) int32 BombCount=0;
 UPROPERTY(SaveGame) bool bCastlePassageOpen=false;
 UPROPERTY(SaveGame) bool bPrisonLocked=false;
 UPROPERTY(SaveGame) bool bPrisonStoneOpen=false;
 UPROPERTY(SaveGame) bool bBookshelfOpen=false;
 UPROPERTY(SaveGame) bool bBookshelfGoldClaimed=false;
 UPROPERTY(SaveGame) float HeroHealth=100.f;
 UPROPERTY(SaveGame) float HeroStamina=100.f;
 UPROPERTY(SaveGame) float HeroMana=75.f;
 UPROPERTY(SaveGame) int32 ClearedDungeons=0;
 UPROPERTY(SaveGame) TSet<int32> ChartTiles;
 UPROPERTY(SaveGame) TSet<int32> OpenSecrets;
 UPROPERTY(SaveGame) TArray<FString> EventLog;
 UPROPERTY(SaveGame) TArray<int32> Relics;
 UPROPERTY(SaveGame) int32 HeroLevel=1;
 UPROPERTY(SaveGame) int32 HeroExperience=0;
 UPROPERTY(SaveGame) TArray<int32> CombatRanks;
 UPROPERTY(SaveGame) int32 ArrowType=0;
 UPROPERTY(SaveGame) TArray<int32> Arrows;
 UPROPERTY(SaveGame) int32 LootWeapon=INDEX_NONE;
 UPROPERTY(SaveGame) int32 LootArmor=INDEX_NONE;
 UPROPERTY(SaveGame) int32 Weapons=1;
 UPROPERTY(SaveGame) uint8 Equipped=0;
 UPROPERTY(SaveGame) TArray<uint8> QuestStates;
 UPROPERTY(SaveGame) TArray<uint8> JobOrigins;
 UPROPERTY(SaveGame) TArray<int32> QuestCounts;
 UPROPERTY(SaveGame) TArray<int32> CollectedObjectives;
 // Optional, keyed by permanent spawn caption so stream order never changes HP.
 UPROPERTY(SaveGame) TMap<FString,float> ResidentHealth;
 UPROPERTY(SaveGame) TMap<int32,float> EnemyHealth;
 UPROPERTY(SaveGame) TMap<int32,FVector> EnemyLocations;
};
