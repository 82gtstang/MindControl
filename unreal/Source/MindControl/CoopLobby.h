#pragma once
#include "CoreMinimal.h"

class FCoopLink;
class FSocket;
class ISocketSubsystem;

struct FCoopRoom
{
 FString Name, Address, Code;
 double LastSeen = 0.;
};

// Opt-in, one-hop LAN discovery. No service, account, or device name required.
class FCoopLobby final
{
public:
 FCoopLobby();
 ~FCoopLobby() { Stop(); }
 FCoopLobby(const FCoopLobby&) = delete;
 FCoopLobby& operator=(const FCoopLobby&) = delete;

 void SetListed(bool bEnabled);
 bool IsListed() const { return bListed; }
 const TArray<FCoopRoom>& Rooms() const { return Visible; }
 void Browse(bool bEnabled);
 FString Name() const;
 void Tick(FCoopLink& Link);
 void Stop();

private:
 bool Open(const FString& HostIP);
 void Announce(FCoopLink& Link, double Now);
 void Scan(double Now);

 ISocketSubsystem* Net = nullptr;
 FSocket* Socket = nullptr;
 bool bListed = false, bBrowsing = false;
 int32 Alias = 0, Number = 10;
 TSharedPtr<FString> Ticket;
 TArray<FCoopRoom> Visible;
 double NextBeacon = 0.;
};
