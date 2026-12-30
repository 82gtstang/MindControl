#include "CoopLobby.h"
#include "CoopFraming.h"
#include "CoopLink.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Misc/Guid.h"

namespace
{
FString CoopRoomName(int32 Alias, int32 Number)
{
 static const TCHAR* const Names[] =
 {
  TEXT("Falcon"), TEXT("Raven"), TEXT("Lynx"), TEXT("Otter"), TEXT("Wolf"), TEXT("Dragon"),
  TEXT("Griffin"), TEXT("Badger"), TEXT("Stag"), TEXT("Fox"), TEXT("Owl"), TEXT("Hawk")
 };
 static_assert(UE_ARRAY_COUNT(Names) == CoopFraming::AliasCount);
 return FString::Printf(TEXT("%s %d"), Names[Alias], Number);
}
}

FCoopLobby::FCoopLobby()
{
 const uint32 Seed = FGuid::NewGuid().A;
 Alias = int32(Seed % CoopFraming::AliasCount);
 Number = 10 + int32((Seed / CoopFraming::AliasCount) % 90u);
}

FString FCoopLobby::Name() const
{
 return CoopRoomName(Alias, Number);
}

void FCoopLobby::Stop()
{
 Ticket.Reset(); // FCoopLink keeps only a weak reference.
 bBrowsing = bListed = false;
 Visible.Reset();
 NextBeacon = 0.;
 if(Socket)
 {
  Socket->Close();
  Net->DestroySocket(Socket);
  Socket = nullptr;
 }
 Net = nullptr;
}

void FCoopLobby::SetListed(bool bEnabled)
{
 if(bEnabled == bListed) return;
 Stop();
 bListed = bEnabled;
}

void FCoopLobby::Browse(bool bEnabled)
{
 if(bEnabled == bBrowsing) return;
 Stop();
 bBrowsing = bEnabled;
}

bool FCoopLobby::Open(const FString& HostIP)
{
 Net = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
 if(!Net) return false;
 Socket = Net->CreateSocket(NAME_DGram, TEXT("Co-op discovery"), FNetworkProtocolTypes::IPv4);
 if(!Socket || !Socket->SetNonBlocking(true)) return false;
 auto Local = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
 if(bListed)
 {
  bool bValid = false;
  Local->SetIp(*HostIP, bValid);
  if(!bValid || !Socket->SetBroadcast(true)) return false;
  Local->SetPort(0);
 }
 else
 {
  Local->SetAnyAddress();
  Local->SetPort(CoopFraming::DiscoveryPort);
 }
 return Socket->Bind(*Local);
}

void FCoopLobby::Announce(FCoopLink& Link, double Now)
{
 if(!Ticket.IsValid())
 {
  Ticket = MakeShared<FString>(FGuid::NewGuid().ToString(EGuidFormats::Digits));
  Link.ListingKey = Ticket;
 }
 if(Now < NextBeacon) return;
 NextBeacon = Now + CoopFraming::BeaconInterval;
 auto Target = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
 Target->SetBroadcastAddress();
 Target->SetPort(CoopFraming::DiscoveryPort);
 uint8 Bytes[CoopFraming::BeaconSize];
 CoopFraming::WriteBeacon(Bytes, Alias, Number, **Ticket);
 int32 Sent = 0;
 if(!Socket->SendTo(Bytes, sizeof(Bytes), Sent, *Target) || Sent != int32(sizeof(Bytes))) Stop();
}

void FCoopLobby::Scan(double Now)
{
 Visible.RemoveAll([Now](const FCoopRoom& Room) { return Now - Room.LastSeen > CoopFraming::ExpiresAfter; });
 auto Source = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
 for(int32 I = 0; I < 16; ++I)
 {
  // One extra byte avoids accepting a truncated prefix of an oversized packet.
  uint8 Bytes[CoopFraming::BeaconSize + 1];
  int32 Received = 0;
  if(!Socket->RecvFrom(Bytes, sizeof(Bytes), Received, *Source) || Received <= 0) break;
  if(!CoopFraming::ValidBeacon(Bytes, Received)) continue;
  const FString HostIP = Source->ToString(false);
  if(!CoopFraming::AddressScore(*HostIP, HostIP.Len())) continue;
  FCoopRoom* Room = Visible.FindByPredicate([&HostIP](const FCoopRoom& R){ return R.Address == HostIP; });
  if(!Room)
  {
   if(Visible.Num() >= 16) continue;
   Room = &Visible.AddDefaulted_GetRef();
  }
  Room->Name = CoopRoomName(Bytes[5], Bytes[6]);
  Room->Address = HostIP;
  Room->Code.Reset();
  for(int32 J = 0; J < CoopFraming::TicketSize; ++J) Room->Code.AppendChar(TCHAR(Bytes[7 + J]));
  Room->LastSeen = Now;
 }
}

void FCoopLobby::Tick(FCoopLink& Link)
{
 if(!bListed && !bBrowsing) return;
 if(Link.IsConnected() || (bListed && (!Link.IsHost() || !Link.IsBusy())) || (bBrowsing && Link.IsBusy())) return Stop();
 if(!Socket && !Open(Link.LocalAddress())) return Stop();
 const double Now = FPlatformTime::Seconds();
 if(bListed) Announce(Link, Now);
 else Scan(Now);
}
