#include "CoopFraming.h"
#include <array>
#include <cassert>
#include <cstring>

int main()
{
 using namespace CoopFraming;
 for(const auto* IP : {"192.168.1.2", "172.16.0.1", "172.31.255.254", "10.0.0.1", "100.64.0.1", "100.127.0.5"})
  assert(AddressScore(IP, int(std::strlen(IP))) > 0);
 for(const auto* IP : {"", "0.0.0.0", "127.0.0.1", "192.168.256.1", "192.168.2", "10.00.0.1", "8.8.8.8", "10..0.1",
                      "10.0.0.1.", "10.0.0.1:123", "172.15.0.1", "172.32.0.1", "100.63.0.1", "100.128.1.1", "localhost"})
  assert(AddressScore(IP, int(std::strlen(IP))) == 0);
 assert(ValidCode(L"123456", 6) && !ValidCode("12345", 5) && !ValidCode("12345x", 6));
 std::array<std::uint8_t, HeaderSize + MaxPayload> Bytes{};
 auto* Data = Bytes.data();
 Header(Data, Hello, 6);
 assert(FrameSize(Data, 11, true, false) == 11);
 assert(FrameSize(Data, 11, false, false) < 0);
 assert(FrameSize(Data, 11, true, true) < 0);
 for(int I = 0; I < 11; ++I) assert(FrameSize(Data, I, true, false) == 0);
 Header(Data, Welcome, 0);
 Header(Data + HeaderSize, Gameplay, 1);
 assert(FrameSize(Data, 11, false, false) == 5);
 assert(FrameSize(Data + 5, 6, false, true) == 6);
 assert(FrameSize(Data + 5, 6, true, false) < 0);
 Header(Data, Gameplay, MaxPayload);
 assert(FrameSize(Data, HeaderSize + MaxPayload - 1, true, true) == 0);
 assert(FrameSize(Data, HeaderSize + MaxPayload, true, true) == HeaderSize + MaxPayload);
 Header(Data, Gameplay, 0);
 assert(FrameSize(Data, HeaderSize, true, true) < 0);
 Header(Data, Heartbeat, 0);
 assert(FrameSize(Data, HeaderSize, false, true) == HeaderSize);
 Data[1] = Version + 1;
 assert(FrameSize(Data, HeaderSize, false, true) < 0);
 Header(Data, Hello, 5);
 assert(FrameSize(Data, 10, true, false) < 0);
}
