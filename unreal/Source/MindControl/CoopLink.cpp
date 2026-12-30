#include "CoopLink.h"
#include "CoopFraming.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Misc/Guid.h"

namespace
{
constexpr int32 MaxCoopBacklog = 256 * 1024;

bool CoopSocketPending(ISocketSubsystem* Subsystem)
{
 const auto Error = Subsystem->GetLastErrorCode();
 return Error == SE_EWOULDBLOCK || Error == SE_EINPROGRESS || Error == SE_EALREADY || Error == SE_EINTR;
}
}

void FCoopLink::Close(FSocket*& Socket)
{
 if(!Socket) return;
 Socket->Close();
 Net->DestroySocket(Socket);
 Socket = nullptr;
}

void FCoopLink::Stop()
{
 Close(Peer);
 Close(Listener);
 Net = nullptr;
 bConnected = bHost = bDialing = false;
 Attempts = PendingBytes = 0;
 Input.Reset();
 Output.Reset();
 Pending.Reset();
 ListingKey.Reset();
 PairCode.Reset();
 LocalIP.Reset();
 Message.Reset();
}

void FCoopLink::Fail(const TCHAR* Reason)
{
 Stop();
 Message = Reason;
}

void FCoopLink::Reject(const TCHAR* Reason)
{
 // A mistyped PIN must not force the host to restart the lobby.
 if(!Listener || bConnected) return Fail(Reason);
 if(++Attempts >= 5) return Fail(TEXT("Too many attempts. Host again."));
 Close(Peer);
 Input.Reset();
 Output.Reset();
 Message = TEXT("Join failed. Waiting for a retry.");
}

void FCoopLink::Host()
{
 Stop();
 Net = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
 if(!Net) return Fail(TEXT("Networking unavailable."));
 TArray<TSharedPtr<FInternetAddr>> Addresses;
 Net->GetLocalAdapterAddresses(Addresses);
 int Best = 0;
 for(const auto& Adapter : Addresses)
 {
  if(!Adapter.IsValid()) continue;
  const FString IP = Adapter->ToString(false);
  const int Score = CoopFraming::AddressScore(*IP, IP.Len());
  if(Score > Best) { Best = Score; LocalIP = IP; }
 }
 if(!Best) return Fail(TEXT("Connect to Wi-Fi or a private VPN."));
 auto BindAddr = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
 bool bValid = false;
 BindAddr->SetIp(*LocalIP, bValid);
 BindAddr->SetPort(CoopFraming::Port);
 Listener = Net->CreateSocket(NAME_Stream, TEXT("Co-op lobby"), FNetworkProtocolTypes::IPv4);
 if(!bValid || !Listener || !Listener->SetNonBlocking(true)) return Fail(TEXT("Could not open the lobby."));
 Listener->SetReuseAddr(true);
 if(!Listener->Bind(*BindAddr) || !Listener->Listen(1)) return Fail(TEXT("Cannot host on this address."));
 PairCode = FString::FromInt(100000 + int32(FGuid::NewGuid().A % 900000u));
 bHost = true;
 HostUntil = FPlatformTime::Seconds() + 300.;
 Message = TEXT("Waiting for a friend...");
}

void FCoopLink::Join(const FString& Address, const FString& Code)
{
 Stop();
 if(!CoopFraming::AddressScore(*Address, Address.Len())) return Fail(TEXT("Enter a private IPv4 address."));
 if(!CoopFraming::ValidCode(*Code, Code.Len()) && !CoopFraming::ValidTicket(*Code, Code.Len()))
  return Fail(TEXT("Enter the six-digit code."));
 Net = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
 if(!Net) return Fail(TEXT("Networking unavailable."));
 auto Target = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
 bool bValid = false;
 Target->SetIp(*Address, bValid);
 Target->SetPort(CoopFraming::Port);
 Peer = Net->CreateSocket(NAME_Stream, TEXT("Co-op host"), FNetworkProtocolTypes::IPv4);
 if(!bValid || !Peer || !Peer->SetNonBlocking(true)) return Fail(TEXT("Could not start co-op."));
 if(!Peer->Connect(*Target) && !CoopSocketPending(Net)) return Fail(TEXT("Cannot reach host. Check Wi-Fi."));
 bDialing = true;
 PeerUntil = FPlatformTime::Seconds() + 12.;
 Message = TEXT("Joining...");
 uint8 Digits[CoopFraming::TicketSize];
 for(int32 I = 0; I < Code.Len(); ++I) Digits[I] = uint8(Code[I]);
 Queue(CoopFraming::Hello, Digits, Code.Len());
}

void FCoopLink::Queue(uint8 Kind, const uint8* Data, int32 Size)
{
 const int32 Offset = Output.AddUninitialized(CoopFraming::HeaderSize);
 CoopFraming::Header(Output.GetData() + Offset, static_cast<CoopFraming::Kind>(Kind), Size);
 if(Size) Output.Append(Data, Size);
}

bool FCoopLink::Send(const TArray<uint8>& Packet)
{
 if(!bConnected || Packet.IsEmpty() || Packet.Num() > CoopFraming::MaxPayload) return false;
 if(Output.Num() + CoopFraming::HeaderSize + Packet.Num() > MaxCoopBacklog)
 {
  Fail(TEXT("Connection too slow. Reconnect."));
  return false;
 }
 Queue(CoopFraming::Gameplay, Packet.GetData(), Packet.Num());
 return true;
}

bool FCoopLink::Receive(TArray<uint8>& Packet)
{
 if(Pending.IsEmpty()) return false;
 Packet = MoveTemp(Pending[0]);
 Pending.RemoveAt(0, 1, EAllowShrinking::No);
 PendingBytes -= Packet.Num();
 return true;
}

void FCoopLink::ReadFrames(double Now)
{
 int32 Used = 0;
 while(Used < Input.Num())
 {
  const uint8* Frame = Input.GetData() + Used;
  const int32 Length = CoopFraming::FrameSize(Frame, Input.Num() - Used, bHost, bConnected);
  if(Length < 0) return Reject(TEXT("Check game version and rejoin."));
  if(!Length) break;
  const uint8* Data = Frame + CoopFraming::HeaderSize;
  if(!bConnected)
  {
   if(bHost)
   {
    const auto Ticket = ListingKey.Pin();
    const int32 Count = Length - CoopFraming::HeaderSize;
    const FString* Expected = Count == 6 ? &PairCode : Ticket.Get();
    if(!Expected || Count != Expected->Len()) return Reject(TEXT("Room no longer listed."));
    for(int32 I = 0; I < Count; ++I)
     if(Data[I] != uint8((*Expected)[I])) return Reject(TEXT("Check the room code."));
    ListingKey.Reset();
    Close(Listener);
    Queue(CoopFraming::Welcome);
   }
   PairCode.Reset();
   bConnected = true;
   NextPulse = Now + 2.;
   Message = TEXT("Connected");
  }
  else if(Frame[2] == CoopFraming::Gameplay)
  {
   const int32 Size = Length - CoopFraming::HeaderSize;
   if(Pending.Num() >= 256 || PendingBytes + Size > MaxCoopBacklog)
    return Fail(TEXT("Too much data. Reconnect."));
   Pending.Emplace(Data, Size);
   PendingBytes += Size;
  }
  PeerUntil = Now + 15.;
  Used += Length;
 }
 if(Used) Input.RemoveAt(0, Used, EAllowShrinking::No);
}

void FCoopLink::Tick()
{
 if(!IsBusy()) return;
 const double Now = FPlatformTime::Seconds();
 if(Listener && Now >= HostUntil) return Fail(TEXT("Lobby timed out. Host again."));
 if(Listener && !Peer)
 {
  bool bWaiting = false;
  if(!Listener->WaitForPendingConnection(bWaiting, FTimespan::Zero())) return Fail(TEXT("Lobby unavailable. Host again."));
  if(!bWaiting) return;
  auto Remote = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
  Peer = Listener->Accept(*Remote, TEXT("Co-op guest"));
  if(!Peer) return;
  const FString IP = Remote->ToString(false);
  if(!CoopFraming::AddressScore(*IP, IP.Len()) || !Peer->SetNonBlocking(true))
   return Reject(TEXT("Private addresses only."));
  Peer->SetNoDelay(true);
  PeerUntil = Now + 6.;
 }
 if(Now >= PeerUntil) return Reject(TEXT("Timed out. Check address and Wi-Fi."));
 if(bDialing)
 {
  if(!Peer->Wait(ESocketWaitConditions::WaitForWrite, FTimespan::Zero())) return;
  auto Remote = Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
  if(!Peer->GetPeerAddress(*Remote)) return Fail(TEXT("Host unavailable. Check address."));
  Peer->SetNoDelay(true);
  bDialing = false;
 }
 if(bConnected && Now >= NextPulse)
 {
  if(Output.IsEmpty()) Queue(CoopFraming::Heartbeat);
  NextPulse = Now + 2.;
 }
 // Drain a bounded amount per game tick. Never discard a partial TCP write.
 if(!Output.IsEmpty())
 {
  int32 Sent = 0;
  if(!Peer->Send(Output.GetData(), Output.Num(), Sent))
  {
   if(!CoopSocketPending(Net)) return Reject(TEXT("Connection lost. Rejoin."));
  }
  else if(Sent > 0) Output.RemoveAt(0, Sent, EAllowShrinking::No);
 }
 for(int32 Pass = 0; Pass < 8; ++Pass)
 {
  if(!Peer->Wait(ESocketWaitConditions::WaitForRead, FTimespan::Zero())) break;
  uint8 Buffer[8192];
  int32 Got = 0;
  if(!Peer->Recv(Buffer, sizeof(Buffer), Got) || Got <= 0)
   return Reject(bConnected ? TEXT("Partner disconnected.") : TEXT("Check room code and game version."));
  Input.Append(Buffer, Got);
  if(Got < int32(sizeof(Buffer))) break;
 }
 if(!Input.IsEmpty()) ReadFrames(Now);
}
