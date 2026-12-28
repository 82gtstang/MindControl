#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CryptMobileHUD.generated.h"
UCLASS()
class MINDCONTROL_API ACryptMobileHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;

private:
 void DrawInn(const class ACryptHero& Hero,float W,float H);
 void DrawGrimoire(const ACryptHero& Hero,float W,float H);
 void DrawBookShortcut(const ACryptHero& Hero,float W,float H);
 UPROPERTY() class UTexture2D* SatchelTexture=nullptr;
 UPROPERTY() class UTexture2D* FantasyControls=nullptr;
 UPROPERTY() class UTexture2D* PokerReference=nullptr;
 bool bPokerReferenceChecked=false;
 bool bFantasyControlsChecked=false;
 bool bSatchelTextureChecked=false;
 float SatchelOpen=0.f;
};
