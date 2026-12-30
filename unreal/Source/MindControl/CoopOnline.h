#pragma once
#include "CoreMinimal.h"
#include "CoopLobby.h"

class IWebSocket;

// Optional online mode. All traffic is outbound via the configured TLS relay.
// Callbacks never execute gameplay. Only TickCoop consumes queued packets.
class FCoopOnline final
{
public:
 FCoopOnline()=default;
 ~FCoopOnline(){Stop();}
 FCoopOnline(const FCoopOnline&)=delete;
 FCoopOnline& operator=(const FCoopOnline&)=delete;
 void Configure();
 bool Enabled() const {return !Url.IsEmpty();}
 void Host();
 void Join(const FString& Address,const FString& Code);
 void Stop();
 void Tick();
 void Browse(bool bEnable);
 void SetListed(bool bEnable);
 bool IsListed() const {return bListed;}
 bool IsHost() const {return bHost;}
 bool IsBusy() const {return Socket.IsValid() && !bBrowsing;}
 bool IsConnected() const {return bConnected;}
 FString Name() const {return Alias;}
 FString Status() const {return Message;}
 FString LocalAddress() const {return FString();}
 FString Pin() const {return FString();}
 const TArray<FCoopRoom>& Rooms() const {return Entries;}
 bool Send(const TArray<uint8>& Data);
 bool Receive(TArray<uint8>& Data);
private:
 void Start(const FString& Command);
 void MessageReceived(const FString& Text);
 void Fail(const TCHAR* Reason);
 TSharedPtr<IWebSocket> Socket;
 FDelegateHandle ConnectedHandle,ErrorHandle,ClosedHandle,MessageHandle;
 FString Url,Message,Alias;
 TArray<FCoopRoom> Entries;
 TArray<TArray<uint8>> Queue;
 bool bBrowsing=false,bListed=false,bConnected=false,bHost=false,bFailed=false,bWantListed=false;
 double Deadline=0,NextList=0;
};
