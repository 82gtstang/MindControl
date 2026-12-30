#include "CoopPackets.h"
#include "GuildJobs.h"
#include "GuildSites.h"
#include <cassert>
#include <iostream>
int main()
{
 using namespace CoopNet;
 static_assert(GuildHall::Count==9);
 for(int desk=-1;desk<GuildHall::Count;++desk)
 {
  Frame sent,received;
  sent.player.clip=Byte(Motion::Ride);
  for(int i=0;i<Quests;++i)
  {
   sent.states[i]=1;
   sent.counts[i]=i<2?3:1;
   sent.issuers[i]=Byte(desk+1);
  }
  const auto data=encode(sent);
  assert(data.size()==WorldBytes && decode(data.data(),data.size(),false,received));
  assert(received.player.clip==Byte(Motion::Ride));
  for(int i=0;i<Quests;++i)
  {
   assert(received.issuers[i]==desk+1);
   for(int visit=-1;visit<GuildHall::Count;++visit)
   {
    const auto state=GuildJobs::stage(received.states[i],received.counts[i],i<2?3:1);
    assert(GuildJobs::canFinish(state,received.issuers[i],visit)==(desk==visit));
   }
  }
  sent.issuers[0]=10;
  assert(encode(sent).empty());
 }
 std::cout<<"Verified mounted partner and original issuer for all guilds and direct jobs.\n";
}
