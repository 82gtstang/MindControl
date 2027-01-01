#include "CryptHero.h"
#include "Components/InputComponent.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputCoreTypes.h"

void ACryptHero::BindGamepad(UInputComponent* Input)
{
 // Do not bind the mouse Attack action. It hit-tests the mouse position
 // against the map before starting an attack.
 for(const FKey& Button:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,
     EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Top,
     EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,
     EKeys::Gamepad_Special_Left,EKeys::Gamepad_Special_Right,
     EKeys::Gamepad_DPad_Left,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_DPad_Down})
  Input->BindKey(Button,IE_Pressed,this,&ACryptHero::GamepadPress);
 for(const FKey& Button:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder})
  Input->BindKey(Button,IE_Released,this,&ACryptHero::GamepadRelease);

 auto& Changes=IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange();
 if(!Changes.IsBoundToObject(this))
  Changes.AddWeakLambda(this,[this](EInputDeviceConnectionState State,FPlatformUserId,FInputDeviceId)
  {
   if(State==EInputDeviceConnectionState::Disconnected && IsLocallyControlled())CancelGamepad();
  });
}

bool ACryptHero::GamepadMenuOpen() const
{
 return MenuOpen() || bInventoryOpen || bSpellBookOpen || bReagentShop ||
        GuildDesk!=INDEX_NONE || Inn.desk() || bRavenLiftOpen || bPokerOpen;
}

void ACryptHero::CancelPadDrag()
{
 PadCursor.pressed=false;
 Realm.Release(HeroPad::Pointer);
 if(SkillDrag.finger==HeroPad::Pointer)SkillDrag.cancel();
 if(SpellDrag.finger==HeroPad::Pointer)SpellDrag.reset();
 if(OrbitFinger==HeroPad::Pointer)OrbitFinger=INDEX_NONE;
}

void ACryptHero::CancelGamepad()
{
 CancelPadDrag();
 PadCursor={};
 PadAim.cancel();
 PadAttack.cancel();
 if(SwordInputFinger==HeroPad::Attack)CancelSwordInput();
 if(BowAimFinger==HeroPad::Aim || BowAimFinger==HeroPad::Attack)EndBowAim(false);
 Guns.cancel(HeroPad::Port);
 Guns.cancel(HeroPad::Starboard);
}

void ACryptHero::TickGamepad(float DeltaSeconds)
{
 const auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 const auto Axis=[PC](FKey Key){return PC->GetInputAnalogKeyState(Key);};
 const auto Down=[PC](FKey Key){return PC->IsInputKeyDown(Key) || PC->WasInputKeyJustPressed(Key);};
 const int AimEdge=PadAim.update(Down(EKeys::Gamepad_LeftTrigger),Axis(EKeys::Gamepad_LeftTriggerAxis));
 const int AttackEdge=PadAttack.update(Down(EKeys::Gamepad_RightTrigger),Axis(EKeys::Gamepad_RightTriggerAxis));
 const bool bMenu=GamepadMenuOpen();
 const bool bBlocked=bMenu || IsSeated() || IsPreviewingSkill() || IsClimbingStern() || IsRiding() || Health<=0.f;
 if(bBlocked)
 {
  if(SwordInputFinger==HeroPad::Attack)CancelSwordInput();
  if(BowAimFinger==HeroPad::Aim || BowAimFinger==HeroPad::Attack)EndBowAim(false);
 }
 else
 {
  if(AimEdge>0 || AttackEdge>0)PadCursor.active=true;
  if(AimEdge>0 && EquippedWeapon==ECryptWeapon::Bow)BeginBowAim(HeroPad::Aim);
  if(EquippedWeapon==ECryptWeapon::Bow)
  {
   using Action=HeroPad::BowAction;
   switch(HeroPad::bowAction(AttackEdge,bBowAiming?BowAimFinger:INDEX_NONE,PadAim.held,AttackCooldown))
   {
    case Action::Draw: BeginBowAim(HeroPad::Attack);break;
    case Action::Shoot: FireBow(true,GetBowAimOrigin(),GetControlRotation().Vector());break;
    case Action::Release: EndBowAim(true);break;
    case Action::Ignore: break;
   }
   if(AimEdge<0 && BowAimFinger==HeroPad::Aim)EndBowAim(false);
  }
  else if(AttackEdge>0)
  {
   if(EquippedWeapon==ECryptWeapon::Sword)BeginSwordInput(HeroPad::Attack);
   else Attack();
  }
  else if(AttackEdge<0)EndSwordInput(HeroPad::Attack);
 }

 if(!bMenu || IsPreviewingSkill())
 {
  if(PadCursor.pressed)CancelPadDrag();
  return;
 }
 // Read the physical stick keys here, even while TickCoop holds gameplay
 // at the title. The two virtual sticks do not accept touches in menus.
 int32 W=0,H=0;
 PC->GetViewportSize(W,H);
 if(W<=0 || H<=0)return;
 const double Aspect=double(W)/H;
 const bool Moved=PadCursor.move(Axis(EKeys::Gamepad_LeftX),Axis(EKeys::Gamepad_LeftY),DeltaSeconds,Aspect,1.25);
 const bool Fine=PadCursor.move(Axis(EKeys::Gamepad_RightX),Axis(EKeys::Gamepad_RightY),DeltaSeconds,Aspect,.40);
 if(Moved || Fine)
 {
  PadCursor.active=true;
  bPadSteps=false;
  if(PadCursor.pressed)PointerMoved(HeroPad::Pointer,FVector(PadCursor.x*W,PadCursor.y*H,0.));
  if(Realm.IsOpen())Realm.Hover(PadCursor.x*W,PadCursor.y*H,W,H);
  else if(CoopMenu.Screen==CoopUI::Page::Title)
   for(int32 I=0;I<RealmUI::StartMenu::Rows;++I)
    if(CoopUI::Layout(W,H).title(I).hit(PadCursor.x*W,PadCursor.y*H))CoopMenu.TitleRow=I;
 }
}

// Put the pointer on the marked row of the start menu, or on the first
// control of an options page that has just opened.
void ACryptHero::PointAtMenu(float W,float H)
{
 bPadSteps=true;
 if(Realm.IsOpen())
 {
  double X=0.,Y=0.;
  Realm.Home(X,Y,W,H);
  PadCursor.x=X/W;PadCursor.y=Y/H;
 }
 else if(CoopMenu.Screen==CoopUI::Page::Title)PadCursor.center(CoopUI::Layout(W,H).title(CoopMenu.TitleRow),W,H);
}

void ACryptHero::GamepadBack(float W,float H)
{
 if(PadCursor.pressed){CancelPadDrag();return;}
 if(Realm.IsOpen())
 {
  HandleRealm(Realm.Back());
  PointAtMenu(W,H);
  return;
 }
 if(CoopMenu.IsOpen())
 {
  const CoopUI::Layout UI(W,H);
  const bool Busy=CoopMenu.bOnline?CoopOnline.IsBusy():CoopLink.IsBusy();
  auto Target=UI.back();
  if(CoopMenu.Screen==CoopUI::Page::Title)return;
  if(CoopMenu.Screen==CoopUI::Page::Classes)Target=UI.classBack();
  else if(CoopMenu.Screen==CoopUI::Page::Mode)
  {
   if(Busy)Target=UI.stopHost();
   else if(CoopMenu.bFromGame)Target=UI.right();
  }
  else if(!Busy)Target=CoopMenu.Screen==CoopUI::Page::Entry?UI.editBack():UI.returnToMode();
  CoopPress(FVector2D(Target.x+Target.w*.5,Target.y+Target.h*.5),W,H);
  if(CoopMenu.Screen==CoopUI::Page::Title)PointAtMenu(W,H);
  return;
 }
 if(GuildDesk!=INDEX_NONE){CloseGuild();return;}
 if(bRavenLiftOpen){SetLiftMenu(false);return;}
 if(Inn.desk()){LeaveDesk();return;}
 if(bPokerRaiseEntry){bPokerRaiseEntry=false;PokerRaiseDigits.Reset();return;}
 if(bPokerOpen){LeavePoker();return;}
 if(bWatchingStage){StandUpFromSeat();return;}
 if(bInspectPlant || bInspectSpell)
 {
  bInspectPlant=bInspectSpell=false;
  PlantYaw=PlantPitch=0.f;
  ++PreviewRevision;
  return;
 }
 if(bSpellBookOpen || bReagentShop){CloseBook();return;}
 if(bInventoryOpen)
 {
  if(SkillDetail!=INDEX_NONE)SkillDetail=INDEX_NONE;
  else if(SkillPage!=INDEX_NONE)SkillPage=INDEX_NONE;
  else if(bGearPage || bSatchelJournal)bGearPage=bSatchelJournal=false;
  else ToggleInventory();
  return;
 }
 if(BowAimFinger==HeroPad::Aim || BowAimFinger==HeroPad::Attack)EndBowAim(false);
 else if(SwordInputFinger==HeroPad::Attack)CancelSwordInput();
 else if(IsClimbingStern())LeaveStern();
 else MapGesture.reset();
}

void ACryptHero::GamepadPress(FKey Key)
{
 if(bLeaving || IsPreviewingSkill() || Inn.sleeping() || !bHeroReady)return;
 const auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 int32 W=0,H=0;
 PC->GetViewportSize(W,H);
 if(W<=0 || H<=0)return;
 const bool bFirst=!PadCursor.active;
 PadCursor.active=true;
 const bool A=Key==EKeys::Gamepad_FaceButton_Bottom;
 const bool X=Key==EKeys::Gamepad_FaceButton_Left;
 const bool Menu=Key==EKeys::Gamepad_Special_Right;
 const bool LB=Key==EKeys::Gamepad_LeftShoulder;
 const bool RB=Key==EKeys::Gamepad_RightShoulder;
 const int DX=Key==EKeys::Gamepad_DPad_Left?-1:Key==EKeys::Gamepad_DPad_Right?1:0;
 const int DY=Key==EKeys::Gamepad_DPad_Up?-1:Key==EKeys::Gamepad_DPad_Down?1:0;
 if(Key==EKeys::Gamepad_FaceButton_Right){GamepadBack(W,H);return;}
 if(bWatchingStage){if(X || A)StandUpFromSeat();return;}

 if(Realm.IsOpen())
 {
  if(Menu && !Realm.bFromTitle){CancelPadDrag();Realm.Close();return;}
  if(LB || RB)
  {
   if(PadCursor.pressed || !Realm.IsBoard())return;
   Realm.Turn(RB?1:-1);
   PointAtMenu(W,H);
   return;
  }
  // A touch may have opened this page, with the pointer left elsewhere.
  if(bFirst){PointAtMenu(W,H);return;}
  if(DX || DY)
  {
   if(PadCursor.pressed)return;
   double Across=PadCursor.x*W,Along=PadCursor.y*H;
   HandleRealm(Realm.Pad(Across,Along,DX,DY,W,H));
   PadCursor.x=Across/W;PadCursor.y=Along/H;
   bPadSteps=true;
   return;
  }
  if(!A || PadCursor.pressed)return;
  const auto Before=Realm.Screen;
  PadCursor.pressed=true;
  PointerPressed(HeroPad::Pointer,FVector(PadCursor.x*W,PadCursor.y*H,0.));
  if(Before!=Realm.Screen)PointAtMenu(W,H);
  return;
 }

 if(GamepadMenuOpen())
 {
  if(Menu && !CoopMenu.IsOpen() && !IsSeated())
  {
   CancelPadDrag();
   ToggleInventory();
   return;
  }
  const CoopUI::Layout UI(W,H);
  if(CoopMenu.Screen==CoopUI::Page::Title && (DX || DY || bFirst))
  {
   if(!bFirst)CoopMenu.TitleRow=FMath::Clamp(CoopMenu.TitleRow+(DY?DY:DX),0,int32(RealmUI::StartMenu::Rows)-1);
   PointAtMenu(W,H);
  }
  else if(DX || DY)
  {
   PadCursor.nudge(.032*DX,.032*DY,double(W)/H);
   if(PadCursor.pressed)PointerMoved(HeroPad::Pointer,FVector(PadCursor.x*W,PadCursor.y*H,0.));
  }
  if(!A || PadCursor.pressed)return;
  // A touch-opened menu must reveal the cursor before a press can buy,
  // save, restore or confirm anything at an unseen position.
  if(bFirst && CoopMenu.Screen!=CoopUI::Page::Title)return;
  const auto Before=CoopMenu.Screen;
  PadCursor.pressed=true;
  PointerPressed(HeroPad::Pointer,FVector(PadCursor.x*W,PadCursor.y*H,0.));
  if(Realm.IsOpen())PointAtMenu(W,H);
  if(Before!=CoopMenu.Screen && CoopMenu.Screen==CoopUI::Page::Classes)
   PadCursor.center(UI.heroClass(CoopMenu.ClassIndex),W,H);
  return;
 }

 if(IsClimbingStern()){if(X || A)LeaveStern();return;}
 if(Menu){ToggleInventory();return;}
 if(bBowAiming || Health<=0.f)return;
 if(Key==EKeys::Gamepad_Special_Left)
 {
  const auto At=GetActorLocation();
  HeroPad::map(MapGesture,ChartIndex!=INDEX_NONE,HasCastleChart() || TravelMap::InRaven(At.X,At.Y) ||
               RavenTravel::KeepChart(At.X,At.Y,At.Z));
  return;
 }
 if((DX || DY) && MapGesture.page!=TravelMap::Page::Closed)
 {
  if(MapGesture.page==TravelMap::Page::Town)MapGesture.page=TravelMap::Page::Realm;
  else MapGesture.reset();
  return;
 }
 if(A){JumpOrSwim();return;}
 if(X){Interact();return;}
 if(IsRiding())return;
 if(Key==EKeys::Gamepad_FaceButton_Top){CycleWeapon();return;}
 if(IsSailing() && (LB || RB))
 {
  if(IsCrewHelm())return;
  const int Side=LB?-1:1;
  if(!IsCoopGuest() || Guns.press(Side,LB?HeroPad::Port:HeroPad::Starboard,0.,0.,1.,CannonReload(Side)))
   FireBroadside(Side);
  return;
 }
 if(LB)
 {
  if(AssignedSkill()!=INDEX_NONE)StartSkillStrike();
  else {ToggleInventory();if(bInventoryOpen)SkillPage=0;}
 }
 else if(RB)CastFormula(SelectedSpell);
 else if(DY<0)ToggleTorch();
 else if(DY>0){ToggleInventory();if(bInventoryOpen)bSatchelJournal=true;}
 else if(DX<0)BookShortcut();
 else if(DX>0)
 {
  if(IsSailing() && IsCoopGuest()){Guns.toggle();return;}
  const int Next=HeroPad::nextSpell(QuickSpells,SelectedSpell,GetLevel());
  if(Next==INDEX_NONE){BookShortcut();return;}
  SelectedSpell=Next;
  AppendEvent(FString(TEXT("Ready: "))+UTF8_TO_TCHAR(Spellcraft::Spells[Next].name));
 }
}

void ACryptHero::GamepadRelease(FKey Key)
{
 if(Key==EKeys::Gamepad_FaceButton_Bottom && PadCursor.pressed)
 {
  int32 W=0,H=0;
  if(const auto* PC=Cast<APlayerController>(GetController()))PC->GetViewportSize(W,H);
  if(!GamepadMenuOpen() || bLeaving || W<=0 || H<=0){CancelPadDrag();return;}
  PadCursor.pressed=false;
  PointerReleased(HeroPad::Pointer,FVector(PadCursor.x*W,PadCursor.y*H,0.));
 }
 else if(IsCoopGuest() && IsSailing() && Guns.manual &&
         (Key==EKeys::Gamepad_LeftShoulder || Key==EKeys::Gamepad_RightShoulder))
  HeroPad::releaseBank(Guns,Key==EKeys::Gamepad_LeftShoulder?-1:1);
}
