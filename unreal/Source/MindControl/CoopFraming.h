#pragma once
#include <cstdint>

// Keep the TCP envelope separate from gameplay serialization. The length is a
// big-endian byte count, never a native struct or a remotely supplied allocation.
namespace CoopFraming
{
constexpr int Port = 38971;
constexpr int HeaderSize = 5;
constexpr int MaxPayload = 65535;
constexpr int TicketSize = 32;
// Ship snapshots change the wire format. Reject older clients at discovery
// or handshake, before admitting them into a world they cannot read.
constexpr std::uint8_t Version = 2;
enum Kind : std::uint8_t { Hello = 1, Welcome, Heartbeat, Gameplay };

inline void Header(std::uint8_t* Out, Kind Type, int Size)
{
 Out[0] = 0xed;
 Out[1] = Version;
 Out[2] = Type;
 Out[3] = static_cast<std::uint8_t>(Size >> 8);
 Out[4] = static_cast<std::uint8_t>(Size);
}

// -1 rejects a malformed or out-of-order header. 0 waits for more TCP bytes.
inline int FrameSize(const std::uint8_t* In, int Available, bool Host, bool Connected)
{
 if(Available < HeaderSize) return 0;
 if(In[0] != 0xed || In[1] != Version) return -1;
 const int Size = (int(In[3]) << 8) | In[4];
 if(Connected)
 {
  if(!((In[2] == Heartbeat && Size == 0) || (In[2] == Gameplay && Size > 0))) return -1;
 }
 else if(Host ? !(In[2] == Hello && (Size == 6 || Size == TicketSize)) : !(In[2] == Welcome && Size == 0)) return -1;
 return Available >= HeaderSize + Size ? HeaderSize + Size : 0;
}

// Private unicast IPv4 and the shared range used by many personal VPNs.
// Higher scores prefer a typical home Wi-Fi adapter over a mobile interface.
template<typename Char>
int AddressScore(const Char* Text, int Length)
{
 if(Length < 7 || Length > 15) return 0;
 int Octets[4] = {};
 int Index = 0;
 for(int Part = 0; Part < 4; ++Part)
 {
  const int Start = Index;
  while(Index < Length && Text[Index] >= '0' && Text[Index] <= '9')
  {
   if(Index - Start >= 3) return 0;
   Octets[Part] = 10 * Octets[Part] + (Text[Index++] - '0');
  }
  if(Index == Start || (Index > Start + 1 && Text[Start] == '0') || Octets[Part] > 255) return 0;
  if(Part != 3 && (Index == Length || Text[Index++] != '.')) return 0;
 }
 if(Index != Length) return 0;
 const int First = Octets[0], Second = Octets[1];
 if(First == 192 && Second == 168) return 4;
 if(First == 172 && Second >= 16 && Second <= 31) return 3;
 if(First == 10) return 2;
 if(First == 100 && Second >= 64 && Second <= 127) return 1;
 return 0;
}

template<typename Char>
bool ValidCode(const Char* Code, int Length)
{
 if(Length != 6) return false;
 for(int I = 0; I < Length; ++I) if(Code[I] < '0' || Code[I] > '9') return false;
 return true;
}

// Public room tickets have a different length from every private PIN.
// Advertisements contain no arbitrary strings, personal names, or addresses.
// The browser gets the host IP from the actual UDP datagram source.
constexpr int DiscoveryPort = Port + 1;
constexpr int AliasCount = 12;
constexpr int BeaconSize = 7 + TicketSize;
constexpr double BeaconInterval = .65;
constexpr double ExpiresAfter = 2.5;

template<typename Char>
bool ValidTicket(const Char* Code, int Length)
{
 if(Length != TicketSize) return false;
 for(int I = 0; I < Length; ++I)
 {
  const auto C = Code[I];
  if(!((C >= '0' && C <= '9') || (C >= 'A' && C <= 'F') || (C >= 'a' && C <= 'f'))) return false;
 }
 return true;
}

template<typename Char>
void WriteBeacon(std::uint8_t* Out, int Alias, int Number, const Char* Ticket)
{
 Out[0] = 'E'; Out[1] = 'L'; Out[2] = 'D'; Out[3] = 'R'; Out[4] = Version;
 Out[5] = static_cast<std::uint8_t>(Alias);
 Out[6] = static_cast<std::uint8_t>(Number);
 for(int I = 0; I < TicketSize; ++I) Out[7 + I] = static_cast<std::uint8_t>(Ticket[I]);
}

inline bool ValidBeacon(const std::uint8_t* Data, int Size)
{
 return Size == BeaconSize && Data[0] == 'E' && Data[1] == 'L' && Data[2] == 'D' && Data[3] == 'R' &&
        Data[4] == Version && Data[5] < AliasCount && Data[6] >= 10 && Data[6] <= 99 &&
        ValidTicket(Data + 7, TicketSize);
}
}
