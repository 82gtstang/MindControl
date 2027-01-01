#pragma once

#include <array>
#include <cmath>
#include <vector>
#include "MenuFrame.h"

// Options, the pause menu and the graphics panel beside the game. This file
// has no engine types, so the same rectangles draw, take touches and are tested.
namespace RealmUI
{
struct Option
{
 const char* name;
 const char* key;
 int count;             // 0 is a slider, otherwise the number of words.
 const char* words[4];
 int low,high,normal;
};

enum Picture {Resolution,View,Rate,Green,Bright,Magic,Shadows,Edges,Glow,Counter,Pictures};
inline constexpr Option PictureOptions[Pictures]={
 {"Resolution","Resolution",0,{"","","",""},50,100,100},
 {"View distance","ViewDistance",3,{"Near","Medium","Far",""},0,2,2},
 {"Frame rate","FrameRate",4,{"30","60","90","120"},0,3,1},
 {"Trees and grass","Foliage",3,{"Few","Some","Many",""},0,2,2},
 {"Brightness","Brightness",0,{"","","",""},0,100,50},
 {"Magic and fire","Effects",3,{"Low","Medium","High",""},0,2,2},
 {"Shadows","Shadows",3,{"Off","Low","High",""},0,2,2},
 {"Smooth edges","SmoothEdges",2,{"Off","On","",""},0,1,1},
 {"Glow","Glow",2,{"Off","On","",""},0,1,1},
 {"Frame counter","FrameCounter",2,{"Off","On","",""},0,1,0}
};

enum Sound {Sounds=6};
inline constexpr const char* SoundNames[Sounds]={
 "Master volume","Music","Battle music","Footsteps","Combat effects","Swimming"};

enum Control {Look,ButtonSize,ButtonClear,Flip,Shake,Controls};
inline constexpr Option ControlOptions[Controls]={
 {"Camera speed","CameraSpeed",0,{"","","",""},0,100,50},
 {"Button size","ButtonSize",0,{"","","",""},0,100,80},
 {"Button visibility","ButtonVisibility",0,{"","","",""},20,100,100},
 {"Flip up and down","FlipLook",2,{"Off","On","",""},0,1,0},
 {"Vibration","Vibration",2,{"Off","On","",""},0,1,1}
};

inline constexpr int Presets=4,Rates[4]={30,60,90,120};
inline constexpr const char* PresetNames[Presets]={"Low","Medium","High","Ultra"};
inline constexpr int PresetValues[Presets][Pictures]={
 //   resolution view rate green bright magic shadows edges glow counter
 {60,0,0,0,-1,0,0,0,0,-1},
 {80,1,1,1,-1,1,1,1,1,-1},
 {100,2,1,2,-1,2,2,1,1,-1},
 {100,2,3,2,-1,2,2,1,1,-1}
};

enum class Page {Closed,Pause,Panel,Graphics,Sound,Controls};
enum class Kind {Tab,Back,Reset,Preset,Pick,Slide,Act,More,Done};
enum Act {Resume,OpenGraphics,OpenSound,Save,Leave,Acts};
enum class Change {None,Used,Picture,Sound,Control,Resume,Save,Leave};
struct Event {Change change=Change::None;int row=-1;};

struct Item
{
 Kind kind;
 int row,option;
 Box box;      // Drawn and highlighted.
 Box touch;    // Accepts the press.
 bool on=false,open=true;
};

// Full-width options page.
struct Board
{
 Frame frame;
 float left,right,top,foot;
 Board(float width,float height):frame(width,height,1480.f)
 {
  const float wide=std::min(frame.w,1680.f);
  left=(frame.w-wide)*.5f+(wide<1560.f?48.f:72.f);
  right=frame.w-left;
  top=(frame.h-720.f)*.42f;
  foot=frame.h-90.f;
 }
 Box tab(int i,bool on) const {return {left+398.f+248.f*i,20.f,232.f,on?116.f:98.f};}
 Box back() const {return {left,foot,200.f,64.f};}
 Box reset() const {return {right-236.f,foot,236.f,64.f};}
 float side() const {return right-left<1440.f?340.f:372.f;}
 Box preset(int i) const {return {left,top+156.f+116.f*i,side(),104.f};}
 Box picture(int i) const
 {
  const float x=left+side()+(side()<350.f?32.f:40.f),gap=side()<350.f?28.f:36.f;
  const float w=(right-x-gap)*.5f;
  return {x+(w+gap)*(i%2),top+156.f+94.f*(i/2),w,84.f};
 }
 Box sound(int i) const
 {
  const float w=(right-left-40.f)*.5f;
  return {left+(w+40.f)*(i%2),top+168.f+148.f*(i/2),w,128.f};
 }
 float half() const {return (right-left-40.f)*.494f;}
 Box control(int i) const {return {left,top+204.f+82.f*i,half(),72.f};}
 Box pad() const {return {left+half()+40.f,top+204.f,right-left-half()-40.f,400.f};}
};

struct PauseBoard
{
 Frame frame;
 Box panel;
 PauseBoard(float width,float height):frame(width,height,760.f),
  panel{(frame.w-600.f)*.5f,(frame.h-672.f)*.5f,600.f,672.f} {}
 Box row(int i) const {return {panel.x+56.f,panel.y+114.f+100.f*i,488.f,88.f};}
};

// Beside the game, so each change can be seen as it is made.
struct SidePanel
{
 static constexpr int Rows=6;
 static constexpr int Order[Rows]={-1,Resolution,Bright,Rate,Shadows,Glow};
 Frame frame;
 Box panel;
 SidePanel(float width,float height):frame(width,height,1240.f),panel{frame.w-664.f,0.f,664.f,frame.h} {}
 Box row(int i) const {return {panel.x+36.f,96.f+84.f*i,572.f,76.f};}
 Box more() const {return {panel.x+36.f,frame.h-86.f,280.f,62.f};}
 Box done() const {return {panel.x+328.f,frame.h-86.f,280.f,62.f};}
};
}

struct FRealmMenu
{
 using Page=RealmUI::Page;
 Page Screen=Page::Closed;
 bool bFromTitle=false;
 std::array<int,RealmUI::Pictures> Picture{};
 std::array<int,RealmUI::Controls> Control{};
 std::array<int,RealmUI::Sounds> Sound{{100,45,45,33,65,65}};
 // One bit for each frame rate that this screen can show.
 unsigned RateMask=3;
 int Finger=-1,DragRow=-1;
 int Selected=0;
 double LeaveUntil=0.;

 FRealmMenu(){ResetPicture();ResetControls();}
 bool IsOpen() const {return Screen!=Page::Closed;}
 bool IsBoard() const {return Screen==Page::Graphics || Screen==Page::Sound || Screen==Page::Controls;}

 void Open(Page page,bool fromTitle)
 {
  Screen=page;
  bFromTitle=fromTitle;
  Selected=0;
  LeaveUntil=0.;
  Drop();
 }
 void Close(){Open(Page::Closed,bFromTitle);}
 void Drop(){Finger=DragRow=-1;}

 bool CanShow(int rate) const {return rate>=0 && rate<4 && (RateMask>>rate&1u);}
 int BestRate(int rate) const
 {
  while(rate>0 && !CanShow(rate))--rate;
  return rate;
 }
 // Ultra only differs on a screen that shows more than 60 frames.
 bool PresetOpen(int preset) const {return preset<3 || BestRate(3)>1;}
 void Choose(int preset)
 {
  if(preset<0 || preset>=RealmUI::Presets || !PresetOpen(preset))return;
  for(int i=0;i<RealmUI::Pictures;++i)
  {
   const int value=RealmUI::PresetValues[preset][i];
   if(value>=0)Picture[i]=i==RealmUI::Rate?BestRate(value):value;
  }
 }
 int Preset() const
 {
  for(int preset=0;preset<RealmUI::Presets;++preset)
  {
   bool same=PresetOpen(preset);
   for(int i=0;i<RealmUI::Pictures && same;++i)
   {
    const int value=RealmUI::PresetValues[preset][i];
    same=value<0 || Picture[i]==(i==RealmUI::Rate?BestRate(value):value);
   }
   if(same)return preset;
  }
  return -1;
 }
 void ResetPicture(){for(int i=0;i<RealmUI::Pictures;++i)Picture[i]=RealmUI::PictureOptions[i].normal;}
 void ResetControls(){for(int i=0;i<RealmUI::Controls;++i)Control[i]=RealmUI::ControlOptions[i].normal;}
 void SetPicture(int row,int value)
 {
  const auto& option=RealmUI::PictureOptions[row];
  Picture[row]=std::clamp(value,option.low,option.high);
  if(row==RealmUI::Rate)Picture[row]=BestRate(Picture[row]);
 }
 void SetControl(int row,int value)
 {
  const auto& option=RealmUI::ControlOptions[row];
  Control[row]=std::clamp(value,option.low,option.high);
 }

 // Camera speed runs from a third of the normal rate to three times it.
 float LookScale() const {return std::pow(3.f,(Control[RealmUI::Look]-50)/50.f);}
 // From 76% to 106%. Any bigger and the bag button meets the camera stick.
 float ButtonScale() const {return 1.f+(Control[RealmUI::ButtonSize]-80)*.003f;}
 float ButtonOpacity() const {return Control[RealmUI::ButtonClear]*.01f;}
 float Brightness() const {return std::pow(2.f,(Picture[RealmUI::Bright]-50)/50.f*.62f);}

 static constexpr int SliderStep=5;
 static RealmUI::Box Track(RealmUI::Box box){return {box.x+18.f,box.y,box.w-36.f,box.h};}
 static int Snap(float at,int low,int high)
 {
  const float value=low+std::clamp(at,0.f,1.f)*(high-low);
  return std::clamp(int(std::lround(value/SliderStep))*SliderStep,low,high);
 }

 float Scale(float w,float h) const
 {
  using namespace RealmUI;
  return Screen==Page::Pause?PauseBoard(w,h).frame.scale:Screen==Page::Panel?SidePanel(w,h).frame.scale:Board(w,h).frame.scale;
 }

 // Every control on the page that is open, in units.
 std::vector<RealmUI::Item> Items(float w,float h) const
 {
  using namespace RealmUI;
  std::vector<Item> list;
  const auto add=[&](Kind kind,int row,int option,Box box,bool on=false,bool open=true)
  {
   list.push_back({kind,row,option,box,box,on,open});
  };
  // A finger may land anywhere in the row, above or below the drawn button.
  const auto reach=[&](Box around)
  {
   auto& item=list.back();
   item.touch={item.box.x-2.f,around.y,item.box.w+4.f,around.h};
  };
  const auto picks=[&](int row,const Option& option,int value,Box area,Box around)
  {
   const float wide=(area.w-4.f*(option.count-1))/option.count;
   for(int i=0;i<option.count;++i)
   {
    add(Kind::Pick,row,i,{area.x+(wide+4.f)*i,area.y,wide,area.h},value==i,
        Screen==Page::Controls || row!=Rate || CanShow(i));
    reach(around);
   }
  };
  const auto slide=[&](int row,Box box,Box around)
  {
   add(Kind::Slide,row,0,box);
   list.back().touch={box.x-8.f,around.y,box.w+16.f,around.h};
  };
  if(Screen==Page::Pause)
  {
   const PauseBoard board(w,h);
   for(int i=0;i<Acts;++i)add(Kind::Act,i,0,board.row(i),i==Selected);
  }
  else if(Screen==Page::Panel)
  {
   const SidePanel side(w,h);
   for(int i=0;i<SidePanel::Rows;++i)
   {
    const Box row=side.row(i);
    const int what=SidePanel::Order[i];
    const Box picker{row.x+row.w-384.f,row.y+10.f,372.f,56.f};
    if(what<0)
    {
     const float wide=(picker.w-12.f)/Presets;
     for(int k=0;k<Presets;++k)
     {
      add(Kind::Preset,0,k,{picker.x+(wide+4.f)*k,picker.y,wide,picker.h},Preset()==k,PresetOpen(k));
      reach(row);
     }
    }
    else if(PictureOptions[what].count)picks(what,PictureOptions[what],Picture[what],picker,row);
    else slide(what,{row.x+row.w-364.f,row.y+8.f,352.f,60.f},row);
   }
   add(Kind::More,0,0,side.more());
   add(Kind::Done,0,0,side.done());
  }
  else if(IsBoard())
  {
   const Board board(w,h);
   for(int i=0;i<3;++i)
   {
    const bool on=int(Screen)-int(Page::Graphics)==i;
    add(Kind::Tab,0,i,board.tab(i,on),on);
   }
   if(Screen==Page::Graphics)
   {
    for(int i=0;i<Presets;++i)add(Kind::Preset,0,i,board.preset(i),Preset()==i,PresetOpen(i));
    for(int i=0;i<Pictures;++i)
    {
     const Box row=board.picture(i);
     if(PictureOptions[i].count)picks(i,PictureOptions[i],Picture[i],{row.x+row.w-304.f,row.y+12.f,290.f,60.f},row);
     else slide(i,{row.x+row.w-290.f,row.y+12.f,276.f,60.f},row);
    }
   }
   else if(Screen==Page::Sound)
    for(int i=0;i<Sounds;++i)
    {
     const Box row=board.sound(i);
     slide(i,{row.x+30.f,row.y+56.f,row.w-60.f,56.f},row);
    }
   else
    for(int i=0;i<Controls;++i)
    {
     const Box row=board.control(i);
     if(ControlOptions[i].count)picks(i,ControlOptions[i],Control[i],{row.x+row.w-256.f,row.y+8.f,240.f,56.f},row);
     else slide(i,{row.x+row.w-398.f,row.y+6.f,300.f,60.f},row);
    }
   add(Kind::Back,0,0,board.back());
   add(Kind::Reset,0,0,board.reset());
  }
  return list;
 }

 int Value(int row) const {return Screen==Page::Sound?Sound[row]:Screen==Page::Controls?Control[row]:Picture[row];}
 int Low(int row) const {return Screen==Page::Sound?0:Screen==Page::Controls?RealmUI::ControlOptions[row].low:RealmUI::PictureOptions[row].low;}
 float Fraction(int row) const {return float(Value(row)-Low(row))/(100-Low(row));}

 RealmUI::Event Set(int row,int value)
 {
  using RealmUI::Change;
  if(value==Value(row))return {Change::Used,row};
  if(Screen==Page::Sound){Sound[row]=std::clamp(value,0,100);return {Change::Sound,row};}
  if(Screen==Page::Controls){SetControl(row,value);return {Change::Control,row};}
  SetPicture(row,value);
  return {Change::Picture,row};
 }

 // Where a page goes when the player backs out of it.
 RealmUI::Event Back()
 {
  using RealmUI::Change;
  if(Screen==Page::Pause){Close();return {Change::Resume};}
  if(bFromTitle)Close();
  else Screen=Page::Pause;
  return {Change::Used};
 }

 RealmUI::Event Use(const RealmUI::Item& item,double now)
 {
  using namespace RealmUI;
  if(!item.open)return {Change::Used};
  switch(item.kind)
  {
   case Kind::Tab: Screen=Page(int(Page::Graphics)+item.option);return {Change::Used};
   case Kind::Back: case Kind::Done: return Back();
   case Kind::More: Screen=Page::Graphics;return {Change::Used};
   case Kind::Preset: Choose(item.option);return {Change::Picture};
   case Kind::Pick: return Set(item.row,item.option);
   case Kind::Reset:
    if(Screen==Page::Graphics){ResetPicture();return {Change::Picture};}
    if(Screen==Page::Controls){ResetControls();return {Change::Control};}
    Sound=FRealmMenu().Sound;
    return {Change::Sound};
   case Kind::Act:
    Selected=item.row;
    if(item.row!=Act::Leave)LeaveUntil=0.;
    if(item.row==Act::Resume){Close();return {Change::Resume};}
    if(item.row==OpenGraphics){Screen=Page::Panel;return {Change::Used};}
    if(item.row==OpenSound){Screen=Page::Sound;return {Change::Used};}
    if(item.row==Act::Save)return {Change::Save};
    if(now<LeaveUntil)return {Change::Leave};
    LeaveUntil=now+4.;
    return {Change::Used};
   case Kind::Slide: break;
  }
  return {Change::Used};
 }

 RealmUI::Event Press(int finger,double x,double y,float w,float h,double now)
 {
  using namespace RealmUI;
  if(!IsOpen())return {};
  // The first finger keeps its slider. A second one cannot press past it.
  if(Finger>=0 && Finger!=finger)return {Change::Used};
  Drop();
  const float scale=Scale(w,h);
  x/=scale;y/=scale;
  for(const auto& item:Items(w,h))
   if(item.touch.hit(x,y))
   {
    if(item.kind!=Kind::Slide)return Use(item,now);
    Finger=finger;
    DragRow=item.row;
    return Slide(x,item.box);
   }
  LeaveUntil=0.;
  return {Change::Used};
 }
 RealmUI::Event Move(int finger,double x,float w,float h)
 {
  using namespace RealmUI;
  if(!IsOpen())return {};
  if(Finger!=finger || DragRow<0)return {Change::Used};
  for(const auto& item:Items(w,h))
   if(item.kind==Kind::Slide && item.row==DragRow)return Slide(x/Scale(w,h),item.box);
  return {Change::Used};
 }
 RealmUI::Event Release(int finger)
 {
  if(!IsOpen())return {};
  if(Finger==finger)Drop();
  return {RealmUI::Change::Used};
 }

 // A controller's D-pad. Left and right move a slider, everything else steps
 // to the nearest control on that side.
 int Under(double x,double y,float w,float h) const
 {
  const float scale=Scale(w,h);
  const auto list=Items(w,h);
  for(int i=0;i<int(list.size());++i)if(list[i].touch.hit(x/scale,y/scale))return i;
  return -1;
 }
 static int Step(const std::vector<RealmUI::Item>& list,double x,double y,int dx,int dy)
 {
  int best=-1;
  double least=1e9;
  for(int i=0;i<int(list.size());++i)
  {
   if(!list[i].open)continue;
   const auto& b=list[i].box;
   const double u=b.x+b.w*.5-x,v=b.y+b.h*.5-y;
   const double ahead=u*dx+v*dy;
   if(ahead<6.)continue;
   // Distance to the near edge across the direction of travel, so a wide
   // row is as close as a small button directly in line with it.
   const double across=dx?std::max(0.,std::abs(v)-b.h*.5):std::max(0.,std::abs(u)-b.w*.5);
   const double drift=dx?std::abs(v):std::abs(u);
   const double cost=ahead+across*3.+drift*.15;
   if(cost<least){least=cost;best=i;}
  }
  return best;
 }


 // The pointer rests on the knob of a slider, so that A never moves it.
 void Rest(const RealmUI::Item& item,double& x,double& y,float w,float h)
 {
  const float scale=Scale(w,h);
  const auto track=Track(item.box);
  x=(item.kind==RealmUI::Kind::Slide?track.x+track.w*Fraction(item.row):item.box.x+item.box.w*.5f)*scale;
  y=(item.box.y+item.box.h*.5f)*scale;
  if(item.kind==RealmUI::Kind::Act)Selected=item.row;
 }
 // Where the pointer starts on a page that has just opened.
 void Home(double& x,double& y,float w,float h)
 {
  const auto list=Items(w,h);
  if(list.empty())return;
  int at=0;
  for(int i=int(list.size())-1;i>=0;--i)
   if(list[i].kind==RealmUI::Kind::Slide || (list[i].on && list[i].kind!=RealmUI::Kind::Tab))at=i;
  Rest(list[at],x,y,w,h);
 }
 RealmUI::Event Pad(double& x,double& y,int dx,int dy,float w,float h)
 {
  using namespace RealmUI;
  const int at=Under(x,y,w,h);
  if(at<0){Home(x,y,w,h);return {Change::Used};}
  auto list=Items(w,h);
  if(dx && list[at].kind==Kind::Slide)
  {
   const int value=Value(list[at].row);
   const int next=dx>0?(value/SliderStep+1)*SliderStep:((value+SliderStep-1)/SliderStep-1)*SliderStep;
   const Event result=Set(list[at].row,std::clamp(next,Low(list[at].row),100));
   Rest(list[at],x,y,w,h);
   return result;
  }
  const auto& box=list[at].box;
  const int next=Step(list,box.x+box.w*.5,box.y+box.h*.5,dx,dy);
  Rest(list[next<0?at:next],x,y,w,h);
  return {Change::Used};
 }
 // The stick moves the pointer freely. Only the pause menu marks the row below it.
 void Hover(double x,double y,float w,float h)
 {
  if(Screen!=Page::Pause)return;
  const int at=Under(x,y,w,h);
  if(at>=0)Selected=Items(w,h)[at].row;
 }
 // The shoulder buttons turn the pages of Options.
 void Turn(int step)
 {
  if(IsBoard())Screen=Page(int(Page::Graphics)+(int(Screen)-int(Page::Graphics)+step+3)%3);
 }

private:
 RealmUI::Event Slide(double x,RealmUI::Box box)
 {
  const auto track=Track(box);
  return Set(DragRow,Snap(float((x-track.x)/track.w),Low(DragRow),100));
 }
};
