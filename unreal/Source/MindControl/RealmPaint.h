#pragma once

#include <cstdint>
#include <cstdio>
#include <string>
#include "RealmLetters.h"
#include "RealmMenu.h"

// Turns a menu page into coloured, textured triangles. Every shape fades out
// over the last pixel of its edge, because the game draws menus without
// smoothing. tools/realm_menu/preview.cpp draws the same triangles to a picture.
namespace RealmPaint
{
using RealmLetters::Type;
using RealmUI::Box;

struct Ink
{
 float r,g,b,a;
 Ink(std::uint32_t hex,float alpha=1.f):
  r((hex>>16&255)/255.f),g((hex>>8&255)/255.f),b((hex&255)/255.f),a(alpha) {}
 Ink fade(float k) const {Ink c=*this;c.a*=k;return c;}
 Ink mix(Ink o,float t) const
 {
  Ink c=*this;
  c.r+=(o.r-r)*t;c.g+=(o.g-g)*t;c.b+=(o.b-b)*t;c.a+=(o.a-a)*t;
  return c;
 }
};
struct Dot {float x,y,u,v;Ink ink;};
enum class Sheet {Letters,Dawn,Oak};
struct Run {Sheet sheet;int first,count;};
struct Point {float x,y;};
using Shape=std::vector<Point>;

inline const Ink Gold(0xE9BC5C),Cream(0xF3E3BE),Glare(0xFFF3D2),Sand(0xD8BE8E),Straw(0xE6CFA0);
inline const Ink Rim(0xD9A441),RowLine(0x7A5726),CellLine(0x6B4C22),Brass(0xA87B36),Row(0x0E0806,.72f);

struct Painter
{
 std::vector<Dot> dots;
 std::vector<Run> runs;
 float scale,dx=0.f,dy=0.f;
 explicit Painter(float k):scale(k) {dots.reserve(12000);}

 void start(Sheet sheet)
 {
  if(runs.empty() || runs.back().sheet!=sheet)runs.push_back({sheet,int(dots.size()),0});
 }
 void dot(float x,float y,float u,float v,Ink ink)
 {
  dots.push_back({(x+dx)*scale,(y+dy)*scale,u,v,ink});
  ++runs.back().count;
 }
 void tile(Sheet sheet,Box b,float u0,float v0,float u1,float v1,Ink ink)
 {
  start(sheet);
  const float x1=b.x+b.w,y1=b.y+b.h;
  dot(b.x,b.y,u0,v0,ink);dot(x1,b.y,u1,v0,ink);dot(b.x,y1,u0,v1,ink);
  dot(x1,b.y,u1,v0,ink);dot(x1,y1,u1,v1,ink);dot(b.x,y1,u0,v1,ink);
 }
 // A plain corner samples the middle of the white patch on the lettering sheet.
 void plain(Point p,Ink ink)
 {
  constexpr auto w=RealmLetters::White;
  dot(p.x,p.y,(w.x+w.w*.5f)/RealmLetters::Width,(w.y+w.h*.5f)/RealmLetters::Height,ink);
 }
 void quad(Point a,Point b,Point c,Point d,Ink ia,Ink ib,Ink ic,Ink id)
 {
  start(Sheet::Letters);
  plain(a,ia);plain(b,ib);plain(c,ic);
  plain(b,ib);plain(d,id);plain(c,ic);
 }

 // Move each edge of a clockwise outline outward. Edges in `fixed` stay put.
 static Shape grow(const Shape& s,float out,unsigned fixed=0)
 {
  const int n=int(s.size());
  Shape r(s);
  for(int i=0;i<n;++i)
  {
   const Point a=s[(i+n-1)%n],b=s[i],c=s[(i+1)%n];
   float ux=b.x-a.x,uy=b.y-a.y,vx=c.x-b.x,vy=c.y-b.y;
   const float ul=std::hypot(ux,uy),vl=std::hypot(vx,vy);
   if(ul<1e-4f || vl<1e-4f)continue;
   ux/=ul;uy/=ul;vx/=vl;vy/=vl;
   const float p=fixed>>((i+n-1)%n)&1u?0.f:out,q=fixed>>i&1u?0.f:out;
   const float turn=ux*vy-uy*vx;
   // Outward of a clockwise edge (y down) is (uy,-ux).
   if(std::abs(turn)<1e-3f){r[i]={b.x+uy*p,b.y-ux*p};continue;}
   r[i]={b.x+(ux*q-vx*p)/turn,b.y+(uy*q-vy*p)/turn};
  }
  return r;
 }
 template<class Shade> void band(const Shape& a,const Shape& b,Shade shade,float ka,float kb,unsigned skip=0)
 {
  const int n=int(a.size());
  for(int i=0;i<n;++i)
  {
   if(skip>>i&1u)continue;
   const int j=(i+1)%n;
   quad(a[i],a[j],b[i],b[j],shade(a[i]).fade(ka),shade(a[j]).fade(ka),shade(b[i]).fade(kb),shade(b[j]).fade(kb));
  }
 }
 template<class Shade> void fill(const Shape& s,Shade shade,unsigned fixed=0)
 {
  const float half=.5f/scale;
  const Shape in=grow(s,-half,fixed),out=grow(s,half,fixed);
  start(Sheet::Letters);
  for(int i=2;i<int(in.size());++i)
  {
   plain(in[0],shade(in[0]));plain(in[i-1],shade(in[i-1]));plain(in[i],shade(in[i]));
  }
  band(out,in,shade,0.f,1.f,fixed);
 }
 static auto flat(Ink ink){return [ink](Point){return ink;};}
 static auto down(float y,float h,Ink top,Ink bottom)
 {
  return [=](Point p){return top.mix(bottom,std::clamp((p.y-y)/h,0.f,1.f));};
 }
 static Shape rounded(Box b,float r)
 {
  if(r<=.01f)return {{b.x,b.y},{b.x+b.w,b.y},{b.x+b.w,b.y+b.h},{b.x,b.y+b.h}};
  Shape s;
  const int steps=r>12.f?8:3;
  const float cx[4]={b.x+r,b.x+b.w-r,b.x+b.w-r,b.x+r},cy[4]={b.y+r,b.y+r,b.y+b.h-r,b.y+b.h-r};
  for(int k=0;k<4;++k)
   for(int i=0;i<=steps;++i)
   {
    const float a=3.14159265f*(1.f+.5f*(k+float(i)/steps));
    const Point p{cx[k]+r*std::cos(a),cy[k]+r*std::sin(a)};
    // A pill has no straight side left. Its two corners meet at one point.
    if(s.empty() || std::hypot(p.x-s.back().x,p.y-s.back().y)>.01f)s.push_back(p);
   }
  if(std::hypot(s[0].x-s.back().x,s[0].y-s.back().y)<=.01f)s.pop_back();
  return s;
 }
 void rect(Box b,Ink ink,float r=0.f){fill(rounded(b,r),flat(ink));}
 void rect(Box b,Ink top,Ink bottom,float r=0.f){fill(rounded(b,r),down(b.y,b.h,top,bottom));}
 void ring(Box b,float wide,Ink ink,float r=0.f)
 {
  const Shape s=rounded(b,r);
  const float half=.5f/scale;
  const auto shade=flat(ink);
  const Shape a=grow(s,half),c=grow(s,-half),d=grow(s,-wide+half),e=grow(s,-wide-half);
  band(a,c,shade,0.f,1.f);
  band(c,d,shade,1.f,1.f);
  band(d,e,shade,1.f,0.f);
 }
 void cell(Box b,Ink back,Ink line,float wide,float r){rect(b,back,r);ring(b,wide,line,r);}
 // Soft shadow of a board.
 void shadow(Box b,float reach,Ink ink)
 {
  const auto shade=flat(ink);
  Shape last=rounded(b,14.f);
  fill(last,shade);
  float from=1.f;
  for(int i=1;i<=5;++i)
  {
   const float t=i/5.f,to=(1.f-t)*(1.f-t);
   const Shape next=rounded({b.x-reach*t,b.y-reach*t,b.w+2.f*reach*t,b.h+2.f*reach*t},14.f+reach*t);
   if(next.size()==last.size())band(next,last,shade,to,from);
   last=next;from=to;
  }
 }
 void stroke(Point a,Point b,float wide,Ink ink)
 {
  const float l=std::max(1e-3f,std::hypot(b.x-a.x,b.y-a.y)),r=wide*.5f;
  const float ux=(b.x-a.x)/l,uy=(b.y-a.y)/l;
  Shape s;
  for(int side=0;side<2;++side)
   for(int i=0;i<=6;++i)
   {
    const float t=3.14159265f*(i/6.f-.5f)+(side?3.14159265f:0.f);
    const Point c=side?a:b;
    s.push_back({c.x+r*(ux*std::cos(t)-uy*std::sin(t)),c.y+r*(uy*std::cos(t)+ux*std::sin(t))});
   }
  fill(s,flat(ink));
 }
 void path(Point at,float k,std::initializer_list<std::initializer_list<Point>> lines,float wide,Ink ink)
 {
  for(const auto& line:lines)
   for(const Point* p=line.begin();p+1<line.end();++p)
    stroke({at.x+p[0].x*k,at.y+p[0].y*k},{at.x+p[1].x*k,at.y+p[1].y*k},wide,ink);
 }

 static const RealmLetters::Glyph& glyph(const RealmLetters::Face& face,char c)
 {
  const int i=int(static_cast<unsigned char>(c))-32;
  return face.glyphs[i>=0 && i<95?i:'?'-32];
 }
 static float kern(const RealmLetters::Face& face,char a,char b)
 {
  int low=0,high=face.count;
  while(low<high)
  {
   const int mid=(low+high)/2;
   const auto& p=face.pairs[mid];
   if(p.a<a || (p.a==a && p.b<b))low=mid+1;
   else high=mid;
  }
  return low<face.count && face.pairs[low].a==a && face.pairs[low].b==b?face.pairs[low].shift:0.f;
 }
 static float measure(Type type,float size,const std::string& text)
 {
  const auto& face=RealmLetters::Faces[int(type)];
  float w=0.f;
  for(std::size_t i=0;i<text.size();++i)
   w+=glyph(face,text[i]).advance+(i?kern(face,text[i-1],text[i]):0.f);
  return w*size/face.em;
 }
 void letter(float x,float y,float k,const RealmLetters::Glyph& g,Ink ink)
 {
  if(!g.w)return;
  // One clear pixel around the letter keeps its edge whole when it is scaled.
  tile(Sheet::Letters,{x+(g.left-1)*k,y+(g.top-1)*k,(g.w+2)*k,(g.h+2)*k},
   float(g.x-1)/RealmLetters::Width,float(g.y-1)/RealmLetters::Height,
   float(g.x+g.w+1)/RealmLetters::Width,float(g.y+g.h+1)/RealmLetters::Height,ink);
 }
 // Centred on y, like one line of a page. align 0 left, .5 centre, 1 right.
 void text(const std::string& words,Type type,float size,float x,float y,Ink ink,float align=0.f,float most=0.f)
 {
  const auto& face=RealmLetters::Faces[int(type)];
  float w=measure(type,size,words);
  if(most>0.f && w>most){size*=most/w;w=most;}
  x-=w*align;
  y+=(face.base-.5f)*size;
  const float k=size/face.em;
  for(std::size_t i=0;i<words.size();++i)
  {
   if(i)x+=kern(face,words[i-1],words[i])*k;
   const auto& g=glyph(face,words[i]);
   letter(x,y,k,g,ink);
   x+=g.advance*k;
  }
 }

 // Cover the whole screen with a picture, cropping the sides that do not fit.
 void cover(Sheet sheet,Box b,float aspect,float across,float along,Ink ink)
 {
  const float have=b.w/b.h;
  float u=1.f,v=1.f;
  if(have>aspect)v=aspect/have;
  else u=have/aspect;
  tile(sheet,b,(1.f-u)*across,(1.f-v)*along,(1.f-u)*across+u,(1.f-v)*along+v,ink);
 }
};

// ---- pieces shared by the pages

inline void knob(Painter& p,float x,float y,float half,bool focus)
{
 const auto diamond=[&](float r){return Shape{{x,y-r},{x+r,y},{x,y+r},{x-r,y}};};
 const float r=half*1.41421f;
 if(focus)p.fill(diamond(r+5.f),Painter::flat(Ink(0xFFE08A)));
 p.fill(diamond(r),Painter::flat(Gold));
 const float in=r-4.2f;
 p.fill(diamond(in),[=](Point q)
 {
  const float t=std::clamp((q.y-y+in)/(2.f*in),0.f,1.f);
  return t<.6f?Ink(0xD2384A).mix(Ink(0x8E1626),t/.6f):Ink(0x8E1626).mix(Ink(0x5B0C17),(t-.6f)/.4f);
 });
}
inline void slider(Painter& p,Box box,float at,bool thick,bool focus)
{
 const float h=thick?14.f:12.f,y=box.y+box.h*.5f;
 p.cell({box.x,y-h*.5f,box.w,h},Ink(0x0D0A09),Ink(0x8C6630),2.f,h*.5f);
 const auto track=FRealmMenu::Track(box);
 const float x=track.x+track.w*at;
 if(at>.01f)p.rect({box.x+2.f,y-h*.5f+2.f,x-box.x-2.f,h-4.f},Gold,(h-4.f)*.5f);
 knob(p,x,y,thick?18.f:16.f,focus);
}
inline void crimson(Painter& p,Box b,float r=4.f)
{
 p.rect(b,Ink(0x9C1C2C),Ink(0x6E101D),r);
 p.ring(b,3.f,Gold,r);
}
inline void choice(Painter& p,Box b,const char* word,bool on,bool open)
{
 p.cell(b,Ink(on?0x8E1626:0x1C110B),on?Gold:CellLine,2.f,3.f);
 p.text(word,Type::Bold,24.f,b.x+b.w*.5f,b.y+b.h*.5f,on?Glare:open?Straw:Ink(0x7E6A4C),.5f,b.w-8.f);
}
inline void focusRing(Painter& p,Box b){p.ring({b.x-5.f,b.y-5.f,b.w+10.f,b.h+10.f},3.f,Ink(0xFFE08A),6.f);}
inline void xboxA(Painter& p,float x,float y)
{
 p.rect({x,y-18.f,36.f,36.f},Ink(0x1F5B2E),18.f);
 p.ring({x,y-18.f,36.f,36.f},2.f,Rim,18.f);
 p.text("A",Type::Bold,22.f,x+18.f,y,Ink(0xFFFFFF),.5f);
}
// Wood with the edges in shadow.
inline void oak(Painter& p,Box b,Box whole,bool vignette)
{
 const float aspect=1600.f/720.f,have=whole.w/whole.h;
 const float u=have>aspect?1.f:have/aspect,v=have>aspect?aspect/have:1.f;
 const float u0=(1.f-u)*.5f+u*(b.x-whole.x)/whole.w,v0=(1.f-v)*.5f+v*(b.y-whole.y)/whole.h;
 p.tile(Sheet::Oak,b,u0,v0,u0+u*b.w/whole.w,v0+v*b.h/whole.h,Ink(0xFFFFFF));
 if(!vignette)return;
 constexpr int X=16,Y=8;
 const auto shade=[&](int i,int j)
 {
  const float s=(float(i)/X-.6f)/.849f,t=(float(j)/Y-.45f)/.778f;
  return Ink(0x120708,.30f+.48f*std::min(1.f,std::hypot(s,t)));
 };
 const auto at=[&](int i,int j){return Point{b.x+b.w*i/X,b.y+b.h*j/Y};};
 for(int j=0;j<Y;++j)for(int i=0;i<X;++i)
  p.quad(at(i,j),at(i+1,j),at(i,j+1),at(i+1,j+1),shade(i,j),shade(i+1,j),shade(i,j+1),shade(i+1,j+1));
}
inline std::string percent(int value){return std::to_string(value)+"%";}

// ---- pages

struct StartWords
{
 std::string label[RealmUI::StartMenu::Rows],hint[RealmUI::StartMenu::Rows];
 std::string note;
 std::string wait;      // Replaces the rows while the game is loading.
 bool warning=false,pad=false;
 int at=0;
};
inline void start(Painter& p,const RealmUI::StartMenu& menu,const StartWords& words)
{
 const auto& f=menu.frame;
 p.cover(Sheet::Dawn,{0,0,f.w,f.h},1920.f/1080.f,.5f,1.f,Ink(0xFFFFFF));
 const Ink dark(0x0E0506);
 const float a=470.f,b=980.f;
 p.quad({0,0},{a,0},{0,f.h},{a,f.h},dark.fade(.90f),dark.fade(.74f),dark.fade(.90f),dark.fade(.74f));
 p.quad({a,0},{b,0},{a,f.h},{b,f.h},dark.fade(.74f),dark.fade(0.f),dark.fade(.74f),dark.fade(0.f));

 p.dy=menu.top;
 using namespace RealmLetters;
 const float k=124.f/LogoEm,x=96.f+LogoLeft*k,y=52.f+56.f+(Faces[0].base-.5f)*124.f+LogoTop*k;
 const auto logo=[&](Spot s,Box at,Ink ink)
 {
  p.tile(Sheet::Letters,at,float(s.x)/Width,float(s.y)/Height,float(s.x+s.w)/Width,float(s.y+s.h)/Height,ink);
 };
 const float m=ShadeMargin*k;
 logo(LogoShade,{x-m,y-m+6.f,Logo.w*k+2*m,Logo.h*k+2*m},Ink(0x000000,.85f));
 logo(Logo,{x,y+3.f,Logo.w*k,Logo.h*k},Ink(0x4A2410));
 logo(Logo,{x,y,Logo.w*k,Logo.h*k},Gold);
 p.text("Shadow of Ravenhollow",Type::Lead,42.f,96.f,189.f,Cream);
 if(!words.wait.empty())
 {
  p.text(words.wait,Type::Title,46.f,96.f,308.f,Cream);
  p.dy=0.f;
  return;
 }

 for(int i=0;i<RealmUI::StartMenu::Rows;++i)
 {
  Box r=menu.row(i);
  r.y-=menu.top;
  const bool on=words.at==i;
  const auto tail=[&](Box c,float cut,Ink top,Ink bottom)
  {
   const float mid=c.y+c.h*.5f;
   const auto shade=Painter::down(c.y,c.h,top,bottom);
   p.fill({{c.x,c.y},{c.x+c.w,c.y},{c.x+c.w-cut,mid},{c.x,mid}},shade,4u);
   p.fill({{c.x,mid},{c.x+c.w-cut,mid},{c.x+c.w,c.y+c.h},{c.x,c.y+c.h}},shade,1u);
  };
  if(on)
  {
   tail(r,44.f,Rim,Rim);
   tail({r.x+3.f,r.y+3.f,r.w-10.f,r.h-6.f},42.f,Ink(0x9C1C2C),Ink(0x6E101D));
  }
  const Ink ink=on?Glare:Cream;
  const Point at{r.x+28.f,r.y+24.f};
  const float w=2.6f;
  if(i==RealmUI::StartMenu::Play)
   p.path(at,1.f,{{{20,4},{24,9},{24,25},{16,25},{16,9},{20,4}},{{10,25},{30,25}},{{20,25},{20,35}},{{16,36},{24,36}}},w,ink);
  else if(i==RealmUI::StartMenu::Coop)
   p.path(at,1.f,{{{6,8},{20,5},{20,20},{18.4f,26},{13,32},{7.6f,26},{6,20},{6,8}},{{24,10},{34,12},{34,22},{32.6f,28},{28,33},{24.6f,29.4f},{23,27}}},w,ink);
  else if(i==RealmUI::StartMenu::Options)
   p.path(at,1.f,{{{5,11},{21,11}},{{29,11},{35,11}},{{25,7},{25,15}},{{5,20},{9,20}},{{17,20},{35,20}},{{13,16},{13,24}},{{5,29},{23,29}},{{31,29},{35,29}},{{27,25},{27,33}}},w,ink);
  else
   p.path(at,1.f,{{{8,36},{8,15},{9.6f,9},{14,5.2f},{20,4},{26,5.2f},{30.4f,9},{32,15},{32,36}},{{4,36},{36,36}},{{25,21},{25,24}}},w,ink);
  p.text(words.label[i],Type::Title,46.f,r.x+92.f,r.y+30.f,ink,0.f,r.w-190.f);
  p.text(words.hint[i],Type::Body,24.f,r.x+92.f,r.y+66.f,on?Ink(0xFFDFA0):Sand,0.f,r.w-190.f);
 }
 p.dy=0.f;
 if(!words.note.empty())
  p.text(words.note,Type::Bold,24.f,124.f,std::min(f.h-34.f,menu.top+672.f),words.warning?Ink(0xFF9A62):Gold,0.f,f.w-420.f);
 if(words.pad)
 {
  xboxA(p,f.w-310.f,f.h-74.f);
  p.text("Select",Type::Bold,24.f,f.w-264.f,f.h-74.f,Cream);
 }
}

struct RealmWords
{
 std::string note;      // Result of the last save.
 int fps=0,focus=-1;
 double now=0.;
 bool partner=false;
};

inline void heading(Painter& p,const char* word,float size,float x,float y,float align)
{
 p.text(word,Type::Title,size,x,y+3.f,Ink(0x2A1208),align);
 p.text(word,Type::Title,size,x,y,Gold,align);
}
inline void rowBack(Painter& p,Box b,float alpha=.72f){p.cell(b,Ink(0x0E0806,alpha),RowLine,1.f,4.f);}

inline void shield(Painter& p,float x,float y,int preset,Ink back)
{
 const auto at=[&](float u,float v){return Point{x+u,y+v};};
 const Shape s={at(3,4),at(51,4),at(51,30),at(49.3f,38.5f),at(44,46),at(36.5f,54),at(27,61),
                at(17.5f,54),at(10,46),at(4.7f,38.5f),at(3,30)};
 p.fill(Painter::grow(s,1.5f),Painter::flat(Gold));
 p.fill(Painter::grow(s,-1.5f),Painter::flat(back));
 const Ink mark(0xFFE7AE);
 const Point o{x,y};
 if(preset==0)p.path(o,1.f,{{{15,34},{27,24},{39,34}}},5.f,mark);
 if(preset==1)p.path(o,1.f,{{{15,28},{27,18},{39,28}},{{15,40},{27,30},{39,40}}},5.f,mark);
 if(preset==2)p.path(o,1.f,{{{15,24},{27,14},{39,24}},{{15,35},{27,25},{39,35}},{{15,46},{27,36},{39,46}}},5.f,mark);
 if(preset==3)p.path(o,1.f,{{{14,42},{11,20},{21,29},{27,15},{33,29},{43,20},{40,42},{14,42}}},5.f,mark);
}

inline std::string rateWords(const FRealmMenu& menu)
{
 return std::to_string(RealmUI::Rates[menu.BestRate(3)]);
}

// The label and, for a slider, its value. The control itself is drawn with the items.
inline void pictureRow(Painter& p,const FRealmMenu& menu,int row,Box b,float wide,float alpha)
{
 const auto& option=RealmUI::PictureOptions[row];
 rowBack(p,b,alpha);
 const float mid=b.y+b.h*.5f;
 p.text(option.name,Type::Heavy,26.f,b.x+20.f,option.count?mid:mid-12.f,Cream,0.f,wide);
 if(!option.count)p.text(percent(menu.Picture[row]),Type::Body,22.f,b.x+20.f,mid+14.f,Gold);
}

inline void board(Painter& p,const FRealmMenu& menu,const RealmUI::Board& b)
{
 using namespace RealmUI;
 const auto& f=b.frame;
 oak(p,{0,0,f.w,f.h},{0,0,f.w,f.h},true);
 p.rect({-4.f,-4.f,f.w+8.f,24.f},Ink(0x4A443E),Ink(0x1B1613));
 p.rect({-4.f,18.f,f.w+8.f,8.f},Ink(0x1B1613),Ink(0x0D0A09));
 p.rect({-4.f,24.f,f.w+8.f,2.f},Rim);
 heading(p,"Options",76.f,b.left,78.f,0.f);
 if(menu.Screen==Page::Graphics)
 {
  for(int i=0;i<Pictures;++i)pictureRow(p,menu,i,b.picture(i),168.f,.72f);
  const int preset=menu.Preset();
  const std::string name=preset<0?std::string("Custom"):PresetNames[preset];
  p.text(name+" quality. Changes show right away.",Type::Body,24.f,(b.left+200.f+b.right-236.f)*.5f,b.foot+32.f,Straw,.5f);
 }
 else if(menu.Screen==Page::Sound)
  for(int i=0;i<Sounds;++i)
  {
   const Box r=b.sound(i);
   rowBack(p,r);
   p.text(SoundNames[i],Type::Heavy,30.f,r.x+30.f,r.y+33.f,Cream);
   p.text(menu.Sound[i]?percent(menu.Sound[i]):"Off",Type::Bold,28.f,r.x+r.w-30.f,r.y+33.f,Gold,1.f);
  }
 else
 {
  heading(p,"Touch and camera",40.f,b.left,b.top+173.f,0.f);
  for(int i=0;i<Controls;++i)
  {
   const Box r=b.control(i);
   rowBack(p,r);
   p.text(ControlOptions[i].name,Type::Heavy,26.f,r.x+20.f,r.y+r.h*.5f,Cream,0.f,r.w-430.f);
   if(!ControlOptions[i].count)
    p.text(percent(menu.Control[i]),Type::Bold,24.f,r.x+r.w-16.f,r.y+r.h*.5f,Gold,1.f);
  }
  const Box pad=b.pad();
  heading(p,"Controller",40.f,pad.x,b.top+173.f,0.f);
  rowBack(p,pad);
  struct Key {const char* name;const char* does;std::uint32_t back;};
  constexpr std::uint32_t dark=0x2B211A;
  constexpr Key keys[]={
   {"A","Jump or swim",0x1F5B2E},{"RT","Attack",dark},{"B","Back",0x7E1822},{"LT","Aim the bow",dark},
   {"X","Talk or use",0x1F4A86},{"LB","Skill attack",dark},{"Y","Change weapon",0x8A6512},{"RB","Cast spell",dark},
   {"Menu","Open satchel",dark},{"View","Map",dark},{"D-pad up","Torch",dark},{"D-pad down","Journal",dark}};
  const float half=(pad.w-60.f)*.5f;
  for(int i=0;i<12;++i)
  {
   const float x=pad.x+20.f+(half+20.f)*(i%2),y=pad.y+46.f+61.6f*(i/2);
   p.cell({x,y-22.f,138.f,44.f},Ink(keys[i].back),Brass,2.f,22.f);
   p.text(keys[i].name,Type::Heavy,23.f,x+69.f,y,Ink(0xFFFFFF),.5f);
   p.text(keys[i].does,Type::Body,25.f,x+152.f,y,Cream,0.f,half-152.f);
  }
 }
}

inline void controls(Painter& p,const FRealmMenu& menu,const std::vector<RealmUI::Item>& items,const RealmWords& words)
{
 using namespace RealmUI;
 const bool wide=menu.Screen==Page::Sound,side=menu.Screen==Page::Panel;
 for(int n=0;n<int(items.size());++n)
 {
  const Item& item=items[n];
  const Box b=item.box;
  const float mx=b.x+b.w*.5f,my=b.y+b.h*.5f;
  const bool focus=n==words.focus;
  switch(item.kind)
  {
   case Kind::Tab:
   {
    const auto flag=[&](Box c,Ink top,Ink bottom)
    {
     const float half=c.x+c.w*.5f,foot=c.y+c.h;
     const auto shade=Painter::down(c.y,c.h,top,bottom);
     p.fill({{c.x,c.y},{half,c.y},{half,foot-24.f},{c.x,foot}},shade,2u);
     p.fill({{half,c.y},{c.x+c.w,c.y},{c.x+c.w,foot},{half,foot-24.f}},shade,8u);
    };
    flag(b,item.on?Gold:RowLine,item.on?Gold:RowLine);
    flag({b.x+4.f,b.y,b.w-8.f,b.h-7.f},Ink(item.on?0x7E1422:0x2C1216),Ink(item.on?0xA31D2E:0x43161D));
    constexpr const char* names[]={"Graphics","Sound","Controls"};
    p.text(names[item.option],Type::Title,38.f,mx,b.y+42.f,item.on?Glare:Straw,.5f);
    if(focus)focusRing(p,{b.x+6.f,b.y+10.f,b.w-12.f,b.h-44.f});
    break;
   }
   case Kind::Back:
   case Kind::Done:
    crimson(p,b);
    p.text(item.kind==Kind::Back?"Back":"Done",Type::Title,item.kind==Kind::Back?36.f:34.f,mx,my,Cream,.5f);
    if(focus)focusRing(p,b);
    break;
   case Kind::Reset:
   case Kind::More:
    p.cell(b,Ink(0x0E0806,.78f),Brass,2.f,4.f);
    p.text(item.kind==Kind::More?"More settings":menu.Screen==Page::Graphics?"Reset graphics":
           menu.Screen==Page::Sound?"Reset sound":"Reset controls",Type::Bold,26.f,mx,my,Cream,.5f);
    if(focus)focusRing(p,b);
    break;
   case Kind::Preset:
    if(side){choice(p,b,PresetNames[item.option],item.on,item.open);}
    else
    {
     if(item.on)p.rect(b,Ink(0x8A1725),Ink(0x5F0E19),4.f);
     else p.rect(b,Row,4.f);
     p.ring(b,3.f,item.on?Gold:RowLine,4.f);
     shield(p,b.x+23.f,b.y+20.f,item.option,Ink(item.on?0xB3202F:0x3A2A1C));
     std::string hints[]={"Smoothest play","Good picture, less battery","Full detail","Full detail at "+rateWords(menu)+" frames"};
     if(!item.open)hints[3]="Needs a 90 or 120 Hz screen";
     p.text(PresetNames[item.option],Type::Title,38.f,b.x+97.f,b.y+38.f,item.open?Cream:Sand);
     p.text(hints[item.option],Type::Body,24.f,b.x+97.f,b.y+71.f,item.on?Ink(0xFFDFA0):Sand,0.f,b.w-113.f);
    }
    if(focus)focusRing(p,b);
    break;
   case Kind::Pick:
    choice(p,b,menu.Screen==Page::Controls?ControlOptions[item.row].words[item.option]:
           PictureOptions[item.row].words[item.option],item.on,item.open);
    if(focus)focusRing(p,b);
    break;
   case Kind::Slide:
    slider(p,b,menu.Fraction(item.row),wide,focus);
    break;
   case Kind::Act:
   {
    const bool sure=item.row==Act::Leave && words.now<menu.LeaveUntil;
    if(item.on)crimson(p,b);
    else p.cell(b,Ink(0x0E0806,.78f),RowLine,2.f,4.f);
    const char* names[]={"Resume","Graphics","Sound and controls","Save game","Leave to start menu"};
    p.text(sure?"Tap again to leave":words.partner && item.row==Act::Leave?"End co-op and leave":names[item.row],
           Type::Title,44.f,mx,my,item.on?Glare:Cream,.5f,b.w-28.f);
    if(focus)focusRing(p,b);
    break;
   }
  }
 }
}

inline void fps(Painter& p,float x,float y,int frames)
{
 const std::string count=std::to_string(frames);
 const float a=Painter::measure(Type::Heavy,26.f,count),b=Painter::measure(Type::Heavy,26.f,"frames a second");
 p.cell({x,y,a+b+54.f,52.f},Ink(0x0E0806,.82f),Brass,2.f,4.f);
 p.text(count,Type::Heavy,26.f,x+20.f,y+26.f,Gold);
 p.text("frames a second",Type::Heavy,26.f,x+34.f+a,y+26.f,Cream);
}

// The frame counter that stays on during play.
inline void counter(Painter& p,float middle,int frames)
{
 const std::string text=std::to_string(frames)+" fps";
 const float w=Painter::measure(Type::Heavy,20.f,text)+24.f;
 p.rect({middle-w*.5f,5.f,w,26.f},Ink(0x0E0806,.66f),4.f);
 p.text(text,Type::Heavy,20.f,middle,18.f,Gold,.5f);
}

inline void realm(Painter& p,const FRealmMenu& menu,float width,float height,const RealmWords& words)
{
 using namespace RealmUI;
 const auto items=menu.Items(width,height);
 if(menu.Screen==Page::Pause)
 {
  const PauseBoard b(width,height);
  const Ink dark(0x0E0506);
  const float mid=b.frame.w*.5f;
  p.quad({0,0},{mid,0},{0,b.frame.h},{mid,b.frame.h},dark.fade(.30f),dark.fade(.62f),dark.fade(.30f),dark.fade(.62f));
  p.quad({mid,0},{b.frame.w,0},{mid,b.frame.h},{b.frame.w,b.frame.h},dark.fade(.62f),dark.fade(.30f),dark.fade(.62f),dark.fade(.30f));
  p.shadow({b.panel.x,b.panel.y+20.f,b.panel.w,b.panel.h},50.f,Ink(0x000000,.55f));
  oak(p,b.panel,{b.panel.x-500.f,b.panel.y-24.f,1600.f,720.f},false);
  p.ring(b.panel,4.f,Rim,5.f);
  for(int i=0;i<4;++i)
  {
   const float x=b.panel.x+(i%2?571.f:29.f),y=b.panel.y+(i/2?643.f:29.f);
   p.rect({x-11.f,y-11.f,22.f,22.f},Ink(0x5C3D14),11.f);
   p.rect({x-10.f,y-10.5f,18.5f,18.5f},Ink(0xC48F3C),9.f);
   p.rect({x-7.5f,y-8.f,10.f,10.f},Ink(0xF3D592),5.f);
  }
  heading(p,"Paused",78.f,mid,b.panel.y+63.f,.5f);
  controls(p,menu,items,words);
  const std::string note=words.now<menu.LeaveUntil?"Save first to keep your progress.":words.note;
  p.text(note,Type::Bold,22.f,mid,b.panel.y+640.f,Straw,.5f,500.f);
 }
 else if(menu.Screen==Page::Panel)
 {
  const SidePanel s(width,height);
  const Ink none(0x000000,0.f),dark(0x000000,.55f);
  p.quad({s.panel.x-50.f,0},{s.panel.x,0},{s.panel.x-50.f,s.frame.h},{s.panel.x,s.frame.h},none,dark,none,dark);
  oak(p,s.panel,{s.frame.w-1600.f,s.frame.h-std::max(720.f,s.frame.h),1600.f,std::max(720.f,s.frame.h)},false);
  p.rect({s.panel.x,-2.f,4.f,s.frame.h+4.f},Rim);
  heading(p,"Graphics",60.f,s.panel.x+36.f,55.f,0.f);
  const int preset=menu.Preset();
  p.text((preset<0?std::string("Custom"):PresetNames[preset])+" quality",Type::Bold,26.f,s.panel.x+608.f,55.f,Cream,1.f);
  for(int i=0;i<SidePanel::Rows;++i)
  {
   const int what=SidePanel::Order[i];
   if(what>=0)pictureRow(p,menu,what,s.row(i),160.f,.78f);
   else
   {
    const Box r=s.row(i);
    rowBack(p,r,.78f);
    p.text("Quality",Type::Heavy,26.f,r.x+20.f,r.y+r.h*.5f,Cream);
   }
  }
  controls(p,menu,items,words);
  fps(p,56.f,36.f,words.fps);
  const float w=std::min(486.f,s.panel.x-56.f-40.f);
  const bool two=w<486.f;
  const float h=two?124.f:92.f,y=s.frame.h-36.f-h;
  p.cell({56.f,y,w,h},Ink(0x0E0806,.82f),Brass,2.f,4.f);
  if(two)
  {
   p.text("The game stays on screen,",Type::Body,26.f,76.f,y+30.f,Cream);
   p.text("so you see each change",Type::Body,26.f,76.f,y+62.f,Cream);
   p.text("as you make it.",Type::Body,26.f,76.f,y+94.f,Cream);
  }
  else
  {
   p.text("The game stays on screen, so you see each",Type::Body,26.f,76.f,y+30.f,Cream);
   p.text("change as you make it.",Type::Body,26.f,76.f,y+62.f,Cream);
  }
 }
 else
 {
  board(p,menu,Board(width,height));
  controls(p,menu,items,words);
 }
}
}
