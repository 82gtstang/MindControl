#include "CryptHero.h"
#include "GuildHall.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"

GuildJobs::Stage ACryptHero::JobStage(int32 Index) const
{
 if(Index<0 || Index>=CryptQuests::Count)return GuildJobs::Done;
 return GuildJobs::stage(QuestState[Index],QuestProgress[Index],CryptQuests::Data[Index].Target);
}

bool ACryptHero::IsJobIssuer(int32 Index,int32 Desk) const
{
 return Index>=0 && Index<CryptQuests::Count && JobOrigins[Index]==Desk+1;
}

FString ACryptHero::JobReturnName(int32 Index) const
{
 if(Index<0 || Index>=CryptQuests::Count)return {};
 const int32 Hall=int32(JobOrigins[Index])-1;
 if(!GuildHall::Valid(Hall))return CryptQuests::Data[Index].Giver;
 if(Hall==GuildHall::Raven)return TEXT("Ravenshollow Guild Hall");
 return FString(UTF8_TO_TCHAR(Frontier::Towns[Hall].name))+TEXT(" Guild Hall");
}

bool ACryptHero::OpenGuild()
{
 if(IsSeated() || IsRiding() || IsSailing() || bSwimmingPool || bBowAiming || Health<=0.f ||
    IsPreviewingSkill() || StrikeDuration>0.f || !GetCharacterMovement()->IsMovingOnGround())return false;
 const int32 Desk=GuildHall::Nearest(GetActorLocation());
 if(Desk==INDEX_NONE)return false;
 GuildDesk=Desk;
 GuildSelection=0;
 for(int32 I=0;I<CryptQuests::Count;++I)
 {
  if(JobStage(I)==GuildJobs::Return && IsJobIssuer(I,Desk)){GuildSelection=I;break;}
  if(JobStage(GuildSelection)!=GuildJobs::Available && JobStage(I)==GuildJobs::Available)GuildSelection=I;
 }
 CancelSwordInput();
 GetCharacterMovement()->StopMovementImmediately();
 MoveAxes=FVector2D::ZeroVector;
 ConsumeMovementInputVector();
 MapGesture.interrupt(FPlatformTime::Seconds());
 if(auto* PC=Cast<APlayerController>(Controller))PC->SetVirtualJoystickVisibility(false);
 return true;
}

void ACryptHero::CloseGuild()
{
 if(GuildDesk==INDEX_NONE)return;
 GuildDesk=INDEX_NONE;
 MoveAxes=FVector2D::ZeroVector;
 ConsumeMovementInputVector();
 if(auto* PC=Cast<APlayerController>(Controller))PC->SetVirtualJoystickVisibility(!bInventoryOpen && !CoopMenu.IsOpen());
}
void ACryptHero::PreviousJob()
{
 if(GuildDesk!=INDEX_NONE)GuildSelection=(GuildSelection+CryptQuests::Count-1)%CryptQuests::Count;
}
void ACryptHero::NextJob()
{
 if(GuildDesk!=INDEX_NONE)GuildSelection=(GuildSelection+1)%CryptQuests::Count;
}

void ACryptHero::ChooseGuildJob(int32 Index)
{
 const int32 Desk=GuildDesk;
 CloseGuild();
 if(Desk==INDEX_NONE || Index<0 || Index>=CryptQuests::Count || Health<=0.f ||
    GuildHall::Nearest(GetActorLocation())!=Desk)return;
 if(JobStage(Index)==GuildJobs::Return && !IsJobIssuer(Index,Desk))
 {
  Dialogue=FString::Printf(TEXT("Turn this in at %s."),*JobReturnName(Index));
  DialogueTime=4.f;
  return;
 }
 if(bGuestSession)
 {
  if(JobStage(Index)==GuildJobs::Available || JobStage(Index)==GuildJobs::Return)
   SendVisit(CoopNet::Action::Talk,Index);
  else
  {
   Dialogue=JobStage(Index)==GuildJobs::Done?TEXT("Contract completed."):CryptQuests::Data[Index].Objective;
   DialogueTime=4.f;
  }
  return;
 }
 PresentJob(Index,Desk);
}

// The clerk and the original giver share one state transition. A second
// visit, even through another hall, cannot pay the same bounty twice.
void ACryptHero::PresentJob(int32 Index,int32 Desk)
{
 if(Index<0 || Index>=CryptQuests::Count || bGuestSession)return;
 if(Desk!=INDEX_NONE && !GuildHall::Valid(Desk))return;
 const auto& Job=CryptQuests::Data[Index];
 switch(JobStage(Index))
 {
  case GuildJobs::Available:
   JobOrigins[Index]=uint8(Desk+1);
   QuestState[Index]=1;
   Dialogue=FString::Printf(TEXT("%s  -  %s"),Job.Giver,Job.Offer);
   break;
  case GuildJobs::Objective:
   Dialogue=FString::Printf(TEXT("%s  -  %s (%d/%d)"),Job.Giver,Job.Objective,QuestProgress[Index],Job.Target);
   break;
  case GuildJobs::Return:
   if(!GuildJobs::canFinish(JobStage(Index),JobOrigins[Index],Desk))
   {
    Dialogue=FString::Printf(TEXT("Return to %s for payment."),*JobReturnName(Index));
    break;
   }
   QuestState[Index]=2;
   AddExperience(75);
   AddTreasure(Job.Treasure);
   ActiveWeaponMask|=1<<int32(Job.Reward);
   Dialogue=FString::Printf(TEXT("%s  -  %s  +%d gold"),Job.Giver,Job.Thanks,Job.Treasure);
   break;
  case GuildJobs::Done:
   Dialogue=FString::Printf(TEXT("%s completed"),Job.Title);
   break;
 }
 AppendEvent(Dialogue);
 DialogueTime=7.f;
}
