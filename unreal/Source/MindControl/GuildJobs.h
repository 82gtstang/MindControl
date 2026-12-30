#pragma once
#include <algorithm>

// Shared by the map, the clerk and the quest board. The original quest
// indices are also the save IDs, so never reorder jobs when filtering.
namespace GuildJobs
{
enum Stage : unsigned char { Available, Objective, Return, Done };
inline constexpr Stage stage(int state,int progress,int goal)
{
 return state==0?Available:state!=1?Done:progress>=goal?Return:Objective;
}
inline constexpr bool marked(Stage current,bool giver)
{
 return current!=Done && giver==(current!=Objective);
}
// Store zero for a direct contract (including legacy saves) and a
// one-based hall number otherwise. Never use the nearest hall as owner.
inline constexpr bool canFinish(Stage current,int origin,int desk)
{
 return current==Return && origin==desk+1;
}
struct Board
{
 double x,y,w,h,row;
 Board(double width,double height)
 {
  h=height*.78;
  w=std::min(width*.74,h*1.57);
  x=(width-w)*.5;y=(height-h)*.5;
  row=h*.14;
 }
 double top(int index) const {return y+h*.15+row*index;}
 int choice(double px,double py,int count) const
 {
  if(px<x || px>=x+w || py<top(0) || py>=top(count))return -1;
  return int((py-top(0))/row);
 }
};
}
