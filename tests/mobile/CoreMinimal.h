#pragma once
// Minimal value types used to test the production HUD geometry without the editor.
#include <algorithm>
#include <cmath>
using int32=int;
constexpr int32 INDEX_NONE=-1;
struct FVector2D
{
 double X=0.,Y=0.;
 FVector2D()=default;
 FVector2D(double x,double y):X(x),Y(y){}
 FVector2D operator+(FVector2D v) const{return {X+v.X,Y+v.Y};}
 FVector2D operator-(FVector2D v) const{return {X-v.X,Y-v.Y};}
 FVector2D operator*(FVector2D v) const{return {X*v.X,Y*v.Y};}
 FVector2D operator*(double k) const{return {X*k,Y*k};}
 double SizeSquared() const{return X*X+Y*Y;}
};
namespace FMath
{
 template<class A,class B> auto Min(A a,B b){return a<b?a:b;}
 template<class A,class B> auto Max(A a,B b){return a>b?a:b;}
 template<class T> T Abs(T a){return std::abs(a);}
 template<class T> T Clamp(T a,T low,T high){return std::clamp(a,low,high);}
}
