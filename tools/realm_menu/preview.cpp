// Draws the menus to pictures, using the triangles that the game draws.
// preview LETTERS DAWN OAK OUT PAGE WIDTH HEIGHT [FOCUS]
// The first three are raw files from preview.py. PAGE is start, pause, panel, graphics, sound or controls.
#include <cstdlib>
#include <fstream>
#include <iterator>
#include "RealmPaint.h"

using namespace RealmPaint;

struct Picture
{
 int w=0,h=0;
 std::vector<float> rgba;
 Ink at(int x,int y) const
 {
  x=std::clamp(x,0,w-1);y=std::clamp(y,0,h-1);
  const float* p=&rgba[std::size_t(4)*(std::size_t(y)*w+x)];
  Ink c(0);c.r=p[0];c.g=p[1];c.b=p[2];c.a=p[3];
  return c;
 }
 Ink sample(float u,float v) const
 {
  const float x=u*w-.5f,y=v*h-.5f;
  const int i=int(std::floor(x)),j=int(std::floor(y));
  return at(i,j).mix(at(i+1,j),x-i).mix(at(i,j+1).mix(at(i+1,j+1),x-i),y-j);
 }
 Picture half() const
 {
  Picture o;o.w=std::max(1,w/2);o.h=std::max(1,h/2);
  for(int y=0;y<o.h;++y)for(int x=0;x<o.w;++x)
  {
   const Ink c=at(2*x,2*y).mix(at(2*x+1,2*y),.5f).mix(at(2*x,2*y+1).mix(at(2*x+1,2*y+1),.5f),.5f);
   for(float f:{c.r,c.g,c.b,c.a})o.rgba.push_back(f);
  }
  return o;
 }
};

static Picture load(const char* file)
{
 std::ifstream in(file,std::ios::binary);
 Picture p;
 in.read(reinterpret_cast<char*>(&p.w),4);in.read(reinterpret_cast<char*>(&p.h),4);
 const std::vector<char> raw((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
 for(char c:raw)p.rgba.push_back(static_cast<unsigned char>(c)/255.f);
 return p;
}

int main(int argc,char** argv)
{
 if(argc<8)return 1;
 std::vector<Picture> sheets[3];
 for(int i=0;i<3;++i)
 {
  sheets[i].push_back(load(argv[1+i]));
  for(int k=0;k<4;++k)sheets[i].push_back(sheets[i].back().half());
 }
 const std::string page=argv[5];
 const int W=std::atoi(argv[6]),H=std::atoi(argv[7]);
 const float wide=float(W),high=float(H);
 FRealmMenu menu;
 Painter paint(1.f);
 std::vector<float> out(std::size_t(3)*W*H,.35f);
 if(page=="start")
 {
  const RealmUI::StartMenu layout(wide,high);
  paint.scale=layout.frame.scale;
  StartWords words;
  const char* labels[]={"Continue","Co-op","Options","Quit game"};
  const char* hints[]={"Solo, Knight","Play with a friend","Graphics, sound and controls","Close MindControl"};
  for(int i=0;i<4;++i){words.label[i]=labels[i];words.hint[i]=hints[i];}
  words.pad=true;
  RealmPaint::start(paint,layout,words);
 }
 else
 {
  const char* names[]={"","pause","panel","graphics","sound","controls"};
  for(int i=1;i<6;++i)if(page==names[i])menu.Open(RealmUI::Page(i),false);
  menu.Choose(1);
  menu.RateMask=15;
  paint.scale=menu.Scale(wide,high);
  RealmWords words;
  words.fps=60;
  words.focus=argc>8?std::atoi(argv[8]):-1;
  words.note="Adventure saved.";
  realm(paint,menu,wide,high,words);
 }
 for(const auto& run:paint.runs)
  for(int i=run.first;i<run.first+run.count;i+=3)
  {
   const Dot* d=&paint.dots[i];
   const double area=double(d[1].x-d[0].x)*(d[2].y-d[0].y)-double(d[2].x-d[0].x)*(d[1].y-d[0].y);
   if(std::abs(area)<1e-9)continue;
   const auto& sheet=sheets[int(run.sheet)];
   const double texels=std::abs((double(d[1].u-d[0].u)*(d[2].v-d[0].v)-double(d[2].u-d[0].u)*(d[1].v-d[0].v))*sheet[0].w*sheet[0].h);
   const double lod=texels>0?std::clamp(.5*std::log2(texels/std::abs(area)),0.,3.99):0.;
   const int level=int(lod);
   const int x0=std::max(0,int(std::floor(std::min({d[0].x,d[1].x,d[2].x})))),x1=std::min(W-1,int(std::ceil(std::max({d[0].x,d[1].x,d[2].x}))));
   const int y0=std::max(0,int(std::floor(std::min({d[0].y,d[1].y,d[2].y})))),y1=std::min(H-1,int(std::ceil(std::max({d[0].y,d[1].y,d[2].y}))));
   const double sign=area>0?1.:-1.;
   for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)
   {
    double k[3];
    bool in=true;
    for(int e=0;e<3 && in;++e)
    {
     const Dot &a=d[(e+1)%3],&b=d[(e+2)%3];
     const double ex=(b.x-a.x)*sign,ey=(b.y-a.y)*sign;
     const double c=ex*(y+.5-a.y)-ey*(x+.5-a.x);
     // Top-left rule, so neighbouring triangles never share a pixel.
     in=c>0 || (c==0 && (ey<0 || (ey==0 && ex>0)));
     k[e]=c/std::abs(area);
    }
    if(!in)continue;
    const float u=float(d[0].u*k[0]+d[1].u*k[1]+d[2].u*k[2]),v=float(d[0].v*k[0]+d[1].v*k[1]+d[2].v*k[2]);
    const Ink t=sheet[level].sample(u,v).mix(sheet[level+1].sample(u,v),float(lod-level));
    const auto part=[&](float Ink::* m){return float(d[0].ink.*m*k[0]+d[1].ink.*m*k[1]+d[2].ink.*m*k[2]);};
    const float a=t.a*part(&Ink::a);
    float* o=&out[std::size_t(3)*(std::size_t(y)*W+x)];
    o[0]+=(t.r*part(&Ink::r)-o[0])*a;o[1]+=(t.g*part(&Ink::g)-o[1])*a;o[2]+=(t.b*part(&Ink::b)-o[2])*a;
   }
  }
 std::ofstream file(argv[4],std::ios::binary);
 file<<"P6\n"<<W<<" "<<H<<"\n255\n";
 for(float f:out)file.put(char(static_cast<unsigned char>(std::clamp(f,0.f,1.f)*255.f+.5f)));
 std::printf("%s: %d triangles in %d draws\n",page.c_str(),int(paint.dots.size()/3),int(paint.runs.size()));
}
