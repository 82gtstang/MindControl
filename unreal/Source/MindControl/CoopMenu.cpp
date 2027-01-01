#include "CoopMenu.h"
#include "CryptHero.h"
#include "CryptMobileHUD.h"
#include "Engine/Engine.h"
#include "HAL/PlatformTime.h"

namespace CoopUI
{
// A discovery update can move a row between its last draw and the next touch.
// Never select the new occupant of a row the player has not seen.
static std::string RoomKey(const FCoopRoom& Room)
{
 const FString Key=Room.Address+TEXT("/")+Room.Code;
 return TCHAR_TO_UTF8(*Key);
}
}

bool ACryptHero::CoopPress(FVector2D Point,float W,float H)
{
 const auto Handle=[&](auto& Link,auto& Lobby)
 {
  const bool bBag=ShowsInnList();
  if(bBag && !CoopMenu.IsOpen() && !Link.IsConnected() && CoopUI::Layout(W,H).leave.hit(Point.X,Point.Y))
   ToggleInventory();
  const auto Result=CoopMenu.Press(Point.X,Point.Y,W,H,Link.IsConnected(),
                                  Link.IsBusy(),bBag,FPlatformTime::Seconds(),Lobby.Rooms().Num(),CoopOnline.Enabled(),
                                  {HeroClassId,bHasAdventure,bHeroReady});
  switch(Result)
  {
   case CoopUI::Action::Pass: return false;
   case CoopUI::Action::ChooseClass:
    ChooseHeroClass(CoopMenu.ClassIndex);
    if(HeroClasses::valid(HeroClassId)) CoopMenu.ContinueFromTitle();
    break;
   case CoopUI::Action::Host:
    Lobby.SetListed(false);
    Link.Host();
    break;
   case CoopUI::Action::ToggleList:
    Lobby.SetListed(!Lobby.IsListed());
    break;
   case CoopUI::Action::Browse:
    Link.Stop();
    Lobby.Browse(true);
    break;
   case CoopUI::Action::Manual:
    Lobby.Browse(false);
    break;
   case CoopUI::Action::SelectRoom:
   {
    const FCoopRoom Room=Lobby.Rooms()[CoopMenu.Offset+CoopMenu.Selected];
    if(CoopUI::RoomKey(Room)!=CoopMenu.Displayed[CoopMenu.Selected]) break;
    CoopMenu.Address=TCHAR_TO_UTF8(*(CoopMenu.bOnline?Room.Name:Room.Address));
    CoopMenu.bShowStatus=CoopMenu.bResumeBrowse=true;
    Lobby.Browse(false);
    Link.Join(Room.Address,Room.Code);
    break;
   }
   case CoopUI::Action::Join:
    Link.Join(UTF8_TO_TCHAR(CoopMenu.Address.c_str()),UTF8_TO_TCHAR(CoopMenu.Code.c_str()));
    break;
   case CoopUI::Action::Stop:
    Lobby.Browse(false);
    Lobby.SetListed(false);
    Link.Stop();
    break;
   default: break;
  }
  return true;
 };
 return CoopMenu.bOnline?Handle(CoopOnline,CoopOnline):Handle(CoopLink,CoopLobby);
}

bool ACryptMobileHUD::DrawCoop(ACryptHero& Hero,float W,float H)
{
 auto& Menu=Hero.CoopMenu;
 auto& Lobby=Hero.CoopLobby;
 const auto& Link=Hero.CoopLink;
 auto& Online=Hero.CoopOnline;
 const bool bNet=Menu.bOnline;
 const bool bHost=bNet?Online.IsHost():Link.IsHost();
 const bool bConnected=bNet?Online.IsConnected():Link.IsConnected();
 const bool bBusy=bNet?Online.IsBusy():Link.IsBusy();
 if(!Menu.IsOpen() && !Hero.ShowsInnList()) return false;
 using CoopUI::Box;
 const CoopUI::Layout UI(W,H);
 const Box Panel=UI.panel;
 const FLinearColor Gold(.97f,.72f,.32f),Bronze(.51f,.32f,.14f),Cream(.98f,.92f,.76f);
 const FLinearColor Ink(.025f,.012f,.008f),Blue(.075f,.035f,.018f),Teal(.16f,.045f,.025f);
 const FLinearColor Dim(.72f,.61f,.43f),Warning(1.f,.52f,.31f);
 const float Edge=FMath::Max(1.f,Panel.h*.0025f);
 UFont* Font=GEngine?GEngine->GetMediumFont():nullptr;
 const auto Fill=[&](Box Area,FLinearColor Color){DrawRect(Color,Area.x,Area.y,Area.w,Area.h);};
 const auto Frame=[&](Box Area,FLinearColor Color,FLinearColor Line)
 {
  Fill(Area,Color);
  DrawGoldBorder(Area.x,Area.y,Area.w,Area.h,Line==Gold);
  if(Area.h>H*.08f) DrawMapEdge(Area.x+2.f,Area.y+2.f,Area.w-4.f,Area.h-4.f);
 };
 const auto Label=[&](Box Area,const FString& Value,FLinearColor Color)
 {
  if(Value.IsEmpty()) return;
  float TW=0.f,TH=0.f;
  GetTextSize(Value,TW,TH,Font,1.f);
  const float Fit=FMath::Min(Area.w/FMath::Max(TW,1.f),Area.h/FMath::Max(TH,1.f));
  DrawText(Value,Color,Area.x+(Area.w-TW*Fit)*.5f,Area.y+(Area.h-TH*Fit)*.5f,Font,Fit,false);
 };
 const auto Button=[&](Box Area,const FString& Value,bool bPrimary=false)
 {
  Frame(Area,bPrimary?Teal:Blue,bPrimary?Gold:Bronze);
  const float Inset=Menu.Screen==CoopUI::Page::Classes?.11f:.06f;
  Label(Area.part(Inset,.275f,1.f-2.f*Inset,.45f),Value,bPrimary?Gold:Cream);
 };

 if(!Menu.IsOpen())
 {
  if(!bConnected)
  {
   Button(UI.leave,bBusy?TEXT("Party settings"):TEXT("Co-op"),bBusy);
   return false;
  }
  const bool bConfirm=FPlatformTime::Seconds()<Menu.LeaveUntil;
  Button(UI.leave,bConfirm?TEXT("Tap again to confirm"):
   (bHost?TEXT("End co-op"):TEXT("Leave co-op")),bConfirm);
  return false;
 }

 DrawRect(FLinearColor(.002f,.008f,.015f,.67f),0.f,0.f,W,H);
 Frame(Panel,Ink,Bronze);
 const auto Line=[&](float Y,float Height,const FString& Value,FLinearColor Color)
 {
  Label(Panel.part(.05f,Y,.90f,Height),Value,Color);
 };
 if(!Hero.bHeroReady)
 {
  Line(.45f,.10f,TEXT("Loading hero..."),Gold);
  return true;
 }
 if(Menu.Screen==CoopUI::Page::Classes)
 {
  Label(Panel.part(.236f,.017f,.528f,.067f),TEXT("CHOOSE YOUR CLASS"),Gold);
  if(Hero.IsSaveProtected())Line(.087f,.039f,TEXT("Save unreadable. This session cannot be saved."),Warning);
  else Line(.087f,.039f,TEXT("Your class is permanent once saved."),Dim);
  Fill(Panel.part(.046f,.051f,.176f,.003f),Bronze);
  Fill(Panel.part(.778f,.051f,.176f,.003f),Bronze);

  // Sword, arrow and star mark the martial, agility and magic rows.
  const float D=FMath::Min(Panel.h*.075f,Panel.w*.049f);
  const float CX=Panel.x+Panel.w*.046f;
  const auto Emblem=[&](int32 Row,float X,float Y,float U,float V)
  {
   const Box First=UI.heroClass(Row*CoopUI::ClassColumns);
   const float CY=First.y+First.h*.5f;
   DrawLine(CX+D*X,CY+D*Y,CX+D*U,CY+D*V,Gold,FMath::Max(1.4f,D*.069f));
  };
  Emblem(0,0.f,-.5f,0.f,.51f);
  Emblem(0,-.29f,.19f,.29f,.19f);
  Emblem(0,-.09f,.47f,.09f,.47f);
  Emblem(1,-.42f,.42f,.42f,-.42f);
  Emblem(1,-.40f,.40f,-.40f,.10f);
  Emblem(1,-.40f,.40f,-.10f,.40f);
  for(int32 Side=-1;Side<=1;Side+=2)
  {
   Emblem(0,0.f,-.5f,Side*.12f,-.32f);
   Emblem(0,Side*.12f,-.32f,Side*.08f,.19f);
   Emblem(2,0.f,-.50f,Side*.13f,-.13f);
   Emblem(2,Side*.13f,-.13f,Side*.44f,0.f);
   Emblem(2,Side*.44f,0.f,Side*.13f,.13f);
   Emblem(2,Side*.13f,.13f,0.f,.50f);
  }
  Emblem(1,.42f,-.42f,.03f,-.36f);
  Emblem(1,.42f,-.42f,.36f,-.03f);

  for(int32 I=0;I<HeroClasses::Count;++I)
  {
   const auto& Entry=HeroClasses::get(I);
   Button(UI.heroClass(I),UTF8_TO_TCHAR(Entry.name),I==Menu.ClassIndex);
  }
  const auto& Pick=HeroClasses::get(Menu.ClassIndex);
  const FString ClassName=UTF8_TO_TCHAR(Pick.name);
  Line(.561f,.064f,ClassName+TEXT("   /   ")+UTF8_TO_TCHAR(Pick.role),Gold);
  Line(.636f,.055f,UTF8_TO_TCHAR(Pick.perk),Cream);
  Line(.697f,.055f,UTF8_TO_TCHAR(Pick.kit),Cream);
  Line(.764f,.042f,Hero.bHasAdventure?TEXT("Gear goes in your bag. You keep your weapon and quick slots."):
       TEXT("You can still train in any skill."),Dim);
  Button(UI.classBack(),TEXT("Back"));
  if(Hero.bHasAdventure) Button(UI.skipClass(),TEXT("Skip for now"));
  Button(UI.confirmClass(),FString(TEXT("Choose "))+ClassName,true);
  return true;
 }
 FString Status=Menu.bShowStatus?(bNet?Online.Status():Link.Status()):FString();
 if(Menu.Screen==CoopUI::Page::Title && Status.IsEmpty() && Online.Enabled()) Status=Online.Status();
 if(bBusy)
 {
  if(bHost)
  {
   const bool bListed=bNet?Online.IsListed():Lobby.IsListed();
   Line(.045f,.085f,FString(TEXT("Host game   /   "))+(bNet?Online.Name():Lobby.Name()),Gold);
   const auto Detail=[&](Box Area,const TCHAR* Name,const FString& Value)
   {
    Frame(Area,Blue,Bronze);
    Label(Area.part(.04f,.15f,.92f,.19f),Name,Dim);
    Label(Area.part(.04f,.43f,.92f,.41f),Value,Gold);
   };
   if(bNet)
    Detail(Panel.part(.12f,.16f,.76f,.235f),TEXT("Internet"),bListed?TEXT("Looking for players"):TEXT("Not listed"));
   else
   {
    Detail(Panel.part(.055f,.16f,.54f,.235f),TEXT("Host address"),Link.LocalAddress());
    Detail(Panel.part(.615f,.16f,.33f,.235f),TEXT("Join code"),Link.Pin());
   }
   const auto Check=UI.listing();
   Frame(Check,bListed?Teal:Blue,bListed?Gold:Bronze);
   const float D=Check.h*.52f;
   const Box Mark={Check.x+.041f*Check.w,Check.y+.24f*Check.h,D,D};
   Frame(Mark,Ink,Gold);
   if(bListed)
   {
    DrawLine(Mark.x+D*.18f,Mark.y+D*.45f,Mark.x+D*.42f,Mark.y+D*.72f,Gold,Edge*2.2f);
    DrawLine(Mark.x+D*.42f,Mark.y+D*.72f,Mark.x+D*.82f,Mark.y+D*.23f,Gold,Edge*2.2f);
   }
   Label(Check.part(.17f,.21f,.78f,.58f),TEXT("Looking for a partner"),Cream);
   if(bNet)
    Line(.602f,.052f,bListed?TEXT("Anyone on the list can tap to join."):TEXT("Check the box to let anyone online join."),Gold);
   else Line(.602f,.052f,bListed?TEXT("Anyone on this Wi-Fi can tap to join."):TEXT("Private game. Share the address and code."),Gold);
   Line(.68f,.049f,Status,Cream);
   Button(UI.stopHost(),TEXT("Stop hosting"));
   Button(UI.play(),TEXT("Play while waiting"),true);
  }
  else
  {
   Line(.21f,.095f,TEXT("JOIN GAME"),Gold);
   Line(.415f,.075f,UTF8_TO_TCHAR(Menu.Address.c_str()),Cream);
   Line(.55f,.06f,Status,Dim);
   Button(UI.back(),TEXT("Cancel"));
  }
  return true;
 }

 if(Menu.Screen==CoopUI::Page::Nearby)
 {
  if(Menu.bResumeBrowse)
  {
   Menu.BrowseFailure=TCHAR_TO_UTF8(*Status);
   if(bNet) Online.Browse(true);
   else Lobby.Browse(true);
   Menu.bResumeBrowse=false;
  }
  const auto& Rooms=bNet?Online.Rooms():Lobby.Rooms();
  Menu.FitList(Rooms.Num());
  Line(.034f,.09f,bNet?TEXT("Online players"):TEXT("Nearby players"),Gold);
  if(!Menu.BrowseFailure.empty()) Line(.131f,.052f,UTF8_TO_TCHAR(Menu.BrowseFailure.c_str()),Warning);
  else if(!Status.IsEmpty()) Line(.131f,.052f,Status,Warning);
  else Line(.131f,.052f,bNet?TEXT("Looking for a partner online"):TEXT("Looking for a partner on this Wi-Fi"),Cream);
  if(!Rooms.Num())
  {
   Line(.347f,.071f,TEXT("Searching for open games..."),Cream);
   Line(.485f,.047f,TEXT("Your friend can host and check Looking for a partner."),Dim);
   if(!bNet) Line(.56f,.047f,TEXT("For a private game, use the address and code."),Dim);
  }
  for(int32 I=0;I<CoopUI::Rows;++I)
  {
   Menu.Displayed[I].clear();
   if(I+Menu.Offset>=Rooms.Num()) continue;
   const auto& Room=Rooms[I+Menu.Offset];
   Menu.Displayed[I]=CoopUI::RoomKey(Room);
   const auto Area=UI.row(I);
   Frame(Area,Blue,Bronze);
   Label(Area.part(.02f,.19f,bNet?.69f:.39f,.62f),Room.Name,Cream);
   if(!bNet) Label(Area.part(.43f,.285f,.29f,.43f),Room.Address,Dim);
   Button(Area.part(.748f,.063f,.242f,.874f),TEXT("Join"),true);
  }
  Button(UI.returnToMode(),TEXT("Back"));
  if(Menu.Offset>0) Button(UI.previous(),TEXT("Prev"));
  if(Menu.Offset+CoopUI::Rows<Rooms.Num()) Button(UI.next(),TEXT("Next"));
  if(Rooms.Num()>CoopUI::Rows)
   Label(Panel.part(.391f,.835f,.103f,.06f),FString::Printf(TEXT("%d/%d"),
    1+Menu.Offset/CoopUI::Rows,1+(Rooms.Num()-1)/CoopUI::Rows),Cream);
  Button(UI.manual(),bNet?TEXT("Refresh"):TEXT("IP + code"),!bNet);
  return true;
 }

 if(Menu.Screen==CoopUI::Page::Entry)
 {
  Line(.036f,.084f,TEXT("JOIN GAME"),Gold);
  const auto Field=[&](Box Area,const TCHAR* Name,const std::string& Value,bool bActive)
  {
   Label(Area.part(.015f,-.423f,.97f,.34f),Name,bActive?Gold:Dim);
   Frame(Area,bActive?Teal:Blue,bActive?Gold:Bronze);
   FString ValueText=UTF8_TO_TCHAR(Value.c_str());
   if(bActive) ValueText+=TEXT("_");
   if(ValueText.IsEmpty()) ValueText=TEXT("Tap to enter");
   Label(Area.part(.04f,.24f,.92f,.52f),ValueText,Value.empty()&&!bActive?Dim:Cream);
  };
  Field(UI.address(),TEXT("Host address"),Menu.Address,!Menu.bCode);
  Field(UI.code(),TEXT("6-digit code"),Menu.Code,Menu.bCode);
  for(int32 I=0;I<12;++I)
  {
   FString Glyph;
   if(I==11) Glyph=TEXT("Del");
   else if(I==9) Glyph=Menu.bCode?TEXT("IP"):TEXT(".");
   else Glyph=FString::FromInt(I==10?0:I+1);
   Button(UI.key(I),Glyph);
  }
  const Box Help=Panel.part(.035f,.655f,.48f,.078f);
  if(!Status.IsEmpty()) Label(Help,Status,Warning);
  else if(Menu.Ready()) Label(Help,TEXT("Ready to join"),Gold);
  else Label(Help,Menu.bCode?TEXT("Enter the host's six digits"):TEXT("Enter the IP, then tap code"),Dim);
  Button(UI.editBack(),TEXT("Back"));
  if(Menu.Ready()) Button(UI.join(),TEXT("Join"),true);
  else {Frame(UI.join(),Ink,Blue); Label(UI.join().part(.07f,.275f,.86f,.45f),TEXT("Join"),Dim);}
  return true;
 }

 const bool bTitle=Menu.Screen==CoopUI::Page::Title;
 if(!bTitle && Online.Enabled())
 {
  Line(.052f,.10f,TEXT("CO-OP"),Gold);
  Button(UI.nearby(),TEXT("Nearby"),!bNet);
  Button(UI.internet(),TEXT("Internet"),bNet);
  if(!Status.IsEmpty()) Line(.35f,.055f,Status,Warning);
  else Line(.35f,.048f,bNet?TEXT("Play with people online"):TEXT("Use the same Wi-Fi or a shared private VPN"),Cream);
 }
 else
 {
  // A small three-tower silhouette above the title, drawn from the same palette as the map.
  const float Crest=Panel.h*.09f;
  const Box Seal{W*.5f-Crest*.75f,Panel.y+Panel.h*.055f,Crest*1.5f,Crest};
  for(int32 I=0;I<3;++I)
  {
   const float Base=I==1?.035f:.27f;
   const float X=.04f+I*.33f;
   Fill(Seal.part(X,Base,.26f,.96f-Base),Gold);
   Fill(Seal.part(X+.085f,Base,.09f,.14f),Ink);
   Fill(Seal.part(X+.105f,Base+.26f,.05f,.18f),Ink);
  }
  Fill(Seal.part(0.f,.73f,1.f,.23f),Gold);
  Fill(Seal.part(.44f,.69f,.12f,.31f),Ink);
  Line(.176f,.12f,bTitle?TEXT("SHADOW OF RAVENHOLLOW"):TEXT("CO-OP"),Gold);
  if(bTitle) Line(.285f,.038f,TEXT("THE REALM OF ELDENSHIRE"),Gold);
  if(!Status.IsEmpty()) Line(.326f,.059f,Status,Warning);
  else if(!bTitle) Line(.326f,.055f,TEXT("Use the same Wi-Fi or a shared private VPN"),Cream);
 }
 const auto Choice=[&](Box Area,const TCHAR* Name,const TCHAR* Hint,bool bPrimary)
 {
  Frame(Area,bPrimary?Teal:Blue,bPrimary?Gold:Bronze);
  Label(Area.part(.05f,.18f,.90f,.37f),Name,Cream);
  Label(Area.part(.05f,.64f,.90f,.20f),Hint,bPrimary?Gold:Dim);
 };
 if(bTitle)
 {
  Choice(UI.left(),TEXT("Solo"),TEXT("Play on your own"),false);
  Choice(UI.right(),TEXT("Co-op"),TEXT("Play with a friend"),true);
  if(Hero.IsSaveProtected()) Line(.784f,.055f,TEXT("Save unreadable. This session cannot be saved."),Warning);
  else if(HeroClasses::valid(Hero.HeroClassId))
   Line(.781f,.068f,FString(TEXT("Class   /   "))+UTF8_TO_TCHAR(HeroClasses::get(Hero.HeroClassId).name),Gold);
  else Line(.784f,.055f,Hero.bHasAdventure?TEXT("Choose a class or keep your current hero."):
            TEXT("Pick a class on the next screen."),Dim);
  Line(.892f,.042f,TEXT("Xbox     D-pad to choose     A to select     B to go back"),Hero.UsingGamepad()?Gold:Dim);
 }
 else
 {
  Choice(UI.left(),TEXT("Host game"),TEXT("Share your world"),true);
  if(Menu.bFromGame)
   Choice(UI.right(),TEXT("Resume"),TEXT("Return to your game"),false);
  else
  {
   Choice(UI.right(),TEXT("Join game"),bNet?TEXT("Find an online player"):TEXT("Find players or use a code"),false);
   Button(UI.back(),TEXT("Back"));
  }
 }
 return true;
}
