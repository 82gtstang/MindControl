#include "GuildJobs.h"
#include <cassert>
#include <iostream>
using namespace GuildJobs;
int main()
{
 for(int target:{1,3})
 {
  assert(stage(0,target,target)==Available);
  assert(marked(Available,true) && !marked(Available,false));
  for(int i=0;i<target;++i)
  {
   auto current=stage(1,i,target);
   assert(current==Objective && marked(current,false) && !marked(current,true));
  }
  assert(stage(1,target,target)==Return && !marked(Return,false) && marked(Return,true));
  assert(stage(2,target,target)==Done && !marked(Done,true) && !marked(Done,false));
 }
 for(int issuer=-1;issuer<9;++issuer)
 {
  const unsigned char saved=static_cast<unsigned char>(issuer+1);
  for(int visit=-1;visit<9;++visit)
  {
   assert(canFinish(Return,saved,visit)==(issuer==visit));
   for(auto current:{Available,Objective,Done})assert(!canFinish(current,saved,visit));
  }
 }
 for(int w:{640,1080,1600,2176,2400})
  for(int h:{360,900,1080,1812})
  {
   Board board(w,h);
   assert(board.x>=0 && board.y>=0 && board.top(5)<h);
   for(int i=0;i<5;++i)
    assert(board.choice(w*.5,board.top(i)+board.row*.5,5)==i);
   assert(board.choice(w*.5,board.top(5),5)==-1 && board.choice(0,board.top(0),5)==-1);
  }
 std::cout<<"Guild board UI, marker transitions and completion filters passed.\n";
}
