#pragma once
#include "CoreMinimal.h"

class FSocket;
class ISocketSubsystem;

// Game-thread only. One guest on a trusted LAN or private VPN. The short
// pairing code prevents accidental joins. The transport does not encrypt data.
class FCoopLink final
{
public:
 FCoopLink() = default;
 ~FCoopLink() { Stop(); }
 FCoopLink(const FCoopLink&) = delete;
 FCoopLink& operator=(const FCoopLink&) = delete;

 void Host();
 void Join(const FString& Address, const FString& Code);
 void Stop();
 void Tick();
 bool Send(const TArray<uint8>& Packet);
 bool Receive(TArray<uint8>& Packet);
 bool IsConnected() const { return bConnected; }
 bool IsHost() const { return bHost; }
 bool IsBusy() const { return Listener || Peer; }
 FString Status() const { return Message; }
 FString LocalAddress() const { return LocalIP; }
 FString Pin() const { return PairCode; }

private:
 friend class FCoopLobby;
 // Only the active opt-in lobby owns this key. Unlisting revokes it immediately.
 TWeakPtr<FString> ListingKey;
 void Close(FSocket*& Socket);
 void Fail(const TCHAR* Reason);
 void Reject(const TCHAR* Reason);
 void Queue(uint8 Kind, const uint8* Data = nullptr, int32 Size = 0);
 void ReadFrames(double Now);

 ISocketSubsystem* Net = nullptr;
 FSocket* Listener = nullptr;
 FSocket* Peer = nullptr;
 FString Message, LocalIP, PairCode;
 bool bHost = false, bDialing = false, bConnected = false;
 double HostUntil = 0., PeerUntil = 0., NextPulse = 0.;
 int32 Attempts = 0, PendingBytes = 0;
 TArray<uint8> Input, Output;
 TArray<TArray<uint8>> Pending;
};
