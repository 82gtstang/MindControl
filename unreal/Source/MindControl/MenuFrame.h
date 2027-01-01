#pragma once

#include <algorithm>

// Rectangles shared by the renderers and the touch handlers.
namespace CoopUI
{
struct Box
{
 float x,y,w,h;
 bool hit(double px,double py) const
 {
  return x<=px && px<x+w && y<=py && py<y+h;
 }
 Box part(float u,float v,float width,float height) const
 {
  return {x+u*w,y+v*h,width*w,height*h};
 }
};
}

namespace RealmUI
{
using CoopUI::Box;

// The menus are laid out in units. A phone held sideways is 720 units tall.
// A squarer screen keeps the page whole by making it taller instead of cropping.
struct Frame
{
 float scale,w,h;
 Frame(float width,float height,float least):
  scale(std::min(height/720.f,width/least)),w(width/scale),h(height/scale) {}
 Box pixels(Box b) const {return {b.x*scale,b.y*scale,b.w*scale,b.h*scale};}
};

struct StartMenu
{
 enum Row {Play,Coop,Options,Quit,Rows};
 Frame frame;
 float top;
 StartMenu(float width,float height):frame(width,height,960.f),top((frame.h-720.f)*.42f) {}
 Box row(int i) const {return {96.f,top+264.f+96.f*i,560.f,88.f};}
};
}
