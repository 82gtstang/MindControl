#include "CoopFraming.h"
#include <array>
#include <cassert>
#include <cstring>

int main()
{
 using namespace CoopFraming;
 constexpr char Ticket[] = "F002feDEA9015661B07f03F1d19f7A01";
 static_assert(sizeof(Ticket) == TicketSize + 1);
 assert(ValidTicket(Ticket, TicketSize) && !ValidTicket("123456", 6));
 assert(!ValidCode(Ticket, TicketSize));
 std::array<std::uint8_t, BeaconSize + 1> Bytes{};
 auto* Data = Bytes.data();
 WriteBeacon(Data, 0, 42, Ticket);
 assert(ValidBeacon(Data, BeaconSize));
 assert(std::memcmp(Data + 7, Ticket, TicketSize) == 0);
 for(int Length = 0; Length < BeaconSize; ++Length) assert(!ValidBeacon(Data, Length));
 assert(!ValidBeacon(Data, BeaconSize + 1));
 for(int I = 0; I < BeaconSize; ++I)
 {
  const auto Old = Data[I];
  Data[I] = 255;
  assert(!ValidBeacon(Data, BeaconSize));
  Data[I] = Old;
 }
 Data[5] = AliasCount;
 assert(!ValidBeacon(Data, BeaconSize));
 Data[5] = AliasCount - 1;
 Data[6] = 9;
 assert(!ValidBeacon(Data, BeaconSize));
 Data[6] = 99;
 assert(ValidBeacon(Data, BeaconSize));
 Header(Data, Hello, TicketSize);
 assert(FrameSize(Data, HeaderSize + TicketSize, true, false) == HeaderSize + TicketSize);
 assert(FrameSize(Data, HeaderSize + TicketSize, false, false) < 0);
 assert(FrameSize(Data, HeaderSize + TicketSize, true, true) < 0);
 assert(ExpiresAfter > 2 * BeaconInterval && ExpiresAfter <= 3.);
}
