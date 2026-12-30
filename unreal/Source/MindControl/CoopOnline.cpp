#include "CoopOnline.h"
#include "CoopFraming.h"
#include "IWebSocket.h"
#include "WebSocketsModule.h"
#include "Misc/Base64.h"
#include "Misc/ConfigCacheIni.h"

void FCoopOnline::Configure()
{
 FString Value;
 if(GConfig && GConfig->GetString(TEXT("Eldenreach.Coop"),TEXT("Relay"),Value,GGameIni) &&
    Value.StartsWith(TEXT("wss://")) && Value.EndsWith(TEXT("/coop")))Url=Value;
}

void FCoopOnline::Stop()
{
 if(Socket)
 {
  Socket->OnConnected().Remove(ConnectedHandle);
  Socket->OnConnectionError().Remove(ErrorHandle);
  Socket->OnClosed().Remove(ClosedHandle);
  Socket->OnMessage().Remove(MessageHandle);
  Socket->Close();
  Socket.Reset();
 }
 bBrowsing=bListed=bConnected=bHost=bFailed=bWantListed=false;
 Queue.Reset();Entries.Reset();Alias.Reset();Message.Reset();
 Deadline=NextList=0;
}

void FCoopOnline::Fail(const TCHAR* Reason)
{
 // Defer delegate removal until the next tick outside the callback.
 bFailed=true;Message=Reason;
}

void FCoopOnline::Start(const FString& Command)
{
 if(!Enabled()){Fail(TEXT("Online co-op is unavailable."));return;}
 Deadline=FPlatformTime::Seconds()+12.;
 Socket=FWebSocketsModule::Get().CreateWebSocket(Url);
 ConnectedHandle=Socket->OnConnected().AddLambda([this,Command]()
 {
  if(!bFailed)Socket->Send(Command);
 });
 ErrorHandle=Socket->OnConnectionError().AddLambda([this](const FString&){Fail(TEXT("Can't reach the co-op service."));});
 ClosedHandle=Socket->OnClosed().AddLambda([this](int32,const FString&,bool){Fail(TEXT("Co-op connection closed."));});
 MessageHandle=Socket->OnMessage().AddRaw(this,&FCoopOnline::MessageReceived);
}

void FCoopOnline::Host()
{
 Stop();bHost=true;Message=TEXT("Creating a party...");
 Start(TEXT("HOST"));if(Socket)Socket->Connect();
}

void FCoopOnline::Browse(bool bEnable)
{
 if(!bEnable){if(bBrowsing)Stop();return;}
 if(bBrowsing)return;
 Stop();bBrowsing=true;Message=TEXT("Finding parties...");
 Start(TEXT("LIST"));if(Socket)Socket->Connect();
}

void FCoopOnline::Join(const FString&,const FString& Code)
{
 const FString Id=Code;
 Stop();
 if(!CoopFraming::ValidCode(*Id,Id.Len())){Message=TEXT("Refresh the list and retry.");return;}
 Message=TEXT("Joining party...");
 Start(FString(TEXT("JOIN "))+Id);if(Socket)Socket->Connect();
}

void FCoopOnline::SetListed(bool bEnable)
{
 if(!bHost || bConnected || !Socket)return;
 bWantListed=bEnable;
 if(!Alias.IsEmpty())Socket->Send(bEnable?FString(TEXT("OPEN")):FString(TEXT("HIDE")));
}

void FCoopOnline::MessageReceived(const FString& Text)
{
 if(bFailed)return;
 if(Text.Len()>11000 || Text.StartsWith(TEXT("ERROR")))return Fail(TEXT("Party unavailable. Try again."));
 const double Now=FPlatformTime::Seconds();
 if(bBrowsing && (Text==TEXT("ROOMS") || Text.StartsWith(TEXT("ROOMS "))))
 {
  TArray<FString> List;
  Text.Mid(5).ParseIntoArrayWS(List);
  Entries.Reset();
  for(const auto& Id:List)
  {
   if(!CoopFraming::ValidCode(*Id,Id.Len()) || Entries.Num()>=256)break;
   FCoopRoom Room;
   Room.Code=Id;Room.Name=FString(TEXT("Party "))+Id;
   Entries.Add(MoveTemp(Room));
  }
  Message.Reset();NextList=Now+2.;Deadline=Now+12.;return;
 }
 if(!bConnected && bHost && Text.StartsWith(TEXT("HOSTED ")))
 {
  const FString Id=Text.Mid(7);
  if(!CoopFraming::ValidCode(*Id,Id.Len()))return Fail(TEXT("Invalid party."));
  Alias=FString(TEXT("Party "))+Id;Message=TEXT("Hosting privately");
  Deadline=Now+600.;
  if(bWantListed)SetListed(true);
  return;
 }
 if(!bConnected && bHost && (Text==TEXT("OPENED") || Text==TEXT("HIDDEN")))
 {
  bListed=Text==TEXT("OPENED");
  Message=bListed?TEXT("Waiting for a partner"):TEXT("Hosting privately");
  return;
 }
 if(!bBrowsing && !bConnected && Text==TEXT("PAIRED"))
 {
  bConnected=true;bListed=false;Deadline=Now+20.;Message=TEXT("Connected");return;
 }
 if(bConnected && Text.StartsWith(TEXT("DATA ")) && Queue.Num()<64)
 {
  TArray<uint8> Data;
  if(FBase64::Decode(Text.Mid(5),Data) && Data.Num()>0 && Data.Num()<=4096)
  {
   Queue.Add(MoveTemp(Data));Deadline=Now+20.;return;
  }
 }
 Fail(TEXT("Co-op version mismatch."));
}

void FCoopOnline::Tick()
{
 const double Now=FPlatformTime::Seconds();
 if(Socket && Now>=Deadline)Fail(TEXT("Connection timed out."));
 if(bFailed)
 {
  const FString Reason=Message;
  Stop();Message=Reason;return;
 }
 if(bBrowsing && Socket && NextList>0 && Now>=NextList)
 {
  NextList=0;Socket->Send(FString(TEXT("LIST")));
 }
}

bool FCoopOnline::Send(const TArray<uint8>& Data)
{
 if(!bConnected || bFailed || Data.IsEmpty() || Data.Num()>4096)return false;
 Socket->Send(FString(TEXT("DATA "))+FBase64::Encode(Data));
 return true;
}

bool FCoopOnline::Receive(TArray<uint8>& Data)
{
 if(Queue.IsEmpty())return false;
 Data=MoveTemp(Queue[0]);Queue.RemoveAt(0,1,EAllowShrinking::No);return true;
}
