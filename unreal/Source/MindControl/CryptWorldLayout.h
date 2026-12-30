#pragma once

#include "CoreMinimal.h"
#include "RavenshollowPlan.h"
#include "FrontierPlan.h"
#include "CrewPlan.h"

namespace CryptWorld
{
 inline constexpr float HalfWorldX=Frontier::LandNorth;
 inline constexpr float HalfWorldY=Frontier::MaxY;
 inline constexpr float West=-6000.f;
 inline constexpr float CastleOffsetX=-13040.f;
 inline constexpr float MainRoadEnd=12300.f;
 inline constexpr float East=13200.f;
 inline constexpr float South=-5500.f;
 inline constexpr float North=5500.f;
 inline const FVector2D Castle(RavenPlan::Castle.x,RavenPlan::Castle.y);
 // Ravenshollow inn: upstairs room spawn, one-time relocation for old saves.
 inline constexpr float InnX=RavenPlan::Inn.x, InnY=RavenPlan::Inn.y, InnGround=-20.f;
 inline FVector InnBedroom(double HalfHeight) { return FVector(InnX-730,InnY+205,InnGround+340+HalfHeight+4); }
 inline constexpr float CastleWallRadius=1200.f, MoatInner=1380.f, MoatOuter=1940.f, MoatSurface=-125.f;
 inline double CastleRadius(double X,double Y) { return FMath::Max(FMath::Abs(X-Castle.X),FMath::Abs(Y-Castle.Y)); }
 inline constexpr float RavenMarketX=RavenPlan::Market.x;
 inline constexpr float GildedCrownX=RavenPlan::Pub.x, GildedCrownY=RavenPlan::Pub.y;
 inline constexpr float GildedCrownTableOffsetY=100.f;
 inline constexpr const TCHAR* GildedCrownPlayers[]={TEXT("Borin"),TEXT("Elira"),TEXT("Thorn"),TEXT("Raven"),TEXT("Kellan")};
 inline constexpr double GildedCrownFeltHeight(bool bFurnished) { return bFurnished?12.+85.45*.8:93.; }
 inline FVector GildedCrownChairOffset(int32 Seat,bool bFurnished)
 {
  const double Angle=Seat*PI/3.-PI/2.;
  return FVector(FMath::Cos(Angle)*(bFurnished?118.4:158.),
   FMath::Sin(Angle)*(bFurnished?94.4:158.),0);
 }
 inline constexpr float RavenWaterZ=-110.f;
 inline double RavenCanalX(double Y) { return RavenPlan::Canal(Y); }
 inline double RavenHarborRadius(double X,double Y) { return FMath::Sqrt(RavenPlan::Harbor2({X,Y})); }
 inline bool RavenCanalWater(double X,double Y) { return RavenPlan::InChannel({X,Y},580.); }
 inline bool RavenHarborWater(double X,double Y) { return RavenHarborRadius(X,Y)<1.04; }
 inline bool RavenWater(double X,double Y) { return RavenCanalWater(X,Y) || RavenHarborWater(X,Y); }
 struct FRavenRoad { FVector A,B; };
 inline TArray<FRavenRoad> RavenRoads;
 inline TArray<FBox2D> RavenPlots;
 inline TArray<FVector2D> RavenTrees;
 inline constexpr float TownNorth=4800.f;
 inline constexpr float TownRoadX=3650.f;
 inline constexpr float RuinOffsetX=5500.f;
 inline const FVector2D Town(2420,TownNorth);

 // The pool sits on the north bank of the Gravehollow entrance trench.
 inline constexpr float PoolX=-1950.f, PoolY=2200.f;
 inline constexpr float PoolRadiusX=950.f, PoolRadiusY=740.f;
 inline constexpr float PoolSurface=-90.f;
 inline double PoolRadius(double X,double Y)
 {
  return FMath::Sqrt(FMath::Square((X-PoolX)/PoolRadiusX)+FMath::Square((Y-PoolY)/PoolRadiusY));
 }

 inline constexpr float OceanLimit=-Frontier::MinY;
 inline constexpr float SeaLevel=Frontier::Sea;
 struct FIsland
 {
  const TCHAR* Name;
  FVector2D Center;
  float Radius;
 };
 inline FIsland MakeIsland(const TCHAR* Name,const Frontier::Isle& Data)
 {
  return {Name,{Data.center.x,Data.center.y},float(Data.radius)};
 }
 inline const FIsland Islands[]={
  MakeIsland(TEXT("Gull Cay"),Frontier::Isles[0]),
  MakeIsland(TEXT("Lantern Isle"),Frontier::Isles[1]),
  MakeIsland(TEXT("Saltwind Key"),Frontier::Isles[2]),
  MakeIsland(TEXT("Black Sail Isle"),Frontier::Isles[3]),
  MakeIsland(TEXT("Driftwood Cay"),Frontier::Isles[4]),
  MakeIsland(TEXT("Pearl Shoal"),Frontier::Isles[5]),
  MakeIsland(TEXT("Stormhook Isle"),Frontier::Isles[6])
 };
 static_assert(UE_ARRAY_COUNT(Islands)==UE_ARRAY_COUNT(Frontier::Isles));
 inline constexpr int32 FirstPort=1+UE_ARRAY_COUNT(Islands);
 inline constexpr int32 DockCount=FirstPort+UE_ARRAY_COUNT(Frontier::Ports);
 inline FString DockName(int32 Index)
 {
  if(Index==0) return TEXT("the mainland");
  if(Index<FirstPort) return Islands[Index-1].Name;
  return UTF8_TO_TCHAR(Frontier::Towns[Frontier::Ports[Index-FirstPort].town].name);
 }
 inline FVector DockDirection(int32 Index)
 {
  if(Index==0) return FVector::ForwardVector;
  if(Index>=FirstPort) return FVector(0,Frontier::Ports[Index-FirstPort].side,0);
  return FVector(0,Frontier::Offshore(Frontier::Isles[Index-1]),0);
 }
 inline FVector DockEnd(int32 Index)
 {
  if(Index==0) return FVector(HalfWorldX,0,SeaLevel+90.f);
  if(Index>=FirstPort)
  {
   const auto P=Frontier::PortEnd(Frontier::Ports[Index-FirstPort]);
   return FVector(P.x,P.y,SeaLevel+90.f);
  }
  const auto& Island=Islands[Index-1];
  return FVector(Island.Center.X,Island.Center.Y,SeaLevel+90.f)+DockDirection(Index)*Island.Radius;
 }
 inline FVector ShipBerth(int32 Index,double Size=1.)
 {
  const auto Out=DockDirection(Index);
  FVector Berth=DockEnd(Index)+Out*CrewPlan::berth(Size)+FVector(-Out.Y,Out.X,0.)*CrewPlan::side(Index,Size);
  Berth.Z=SeaLevel;
  return Berth;
 }

 struct FRiver
 {
  float Start,End,Center,Width,Phase;
  bool bFalls;

  float BedWidth() const { return Width + 125.f; }

  float X(float Y) const { return Center+220.f*FMath::Sin(Y/590.f+Phase); }
  float Height(float Y) const
  {
   const float T=FMath::Clamp((Y-Start)/(End-Start),0.f,1.f);
   if(bFalls)
    return -88.f+80.f*T+320.f*FMath::SmoothStep(.47f,.53f,T);
   return -155.f+125.f*T;
  }
 };
 inline constexpr FRiver Rivers[]={
  {1600.f,5200.f,-4180.f,195.f,0.f,true},
  {-5200.f,-1350.f,900.f,180.f,1.1f,false},
  {-5200.f,-1300.f,4710.f,175.f,2.4f,false}
 };

 inline FVector2D MapPoint(const FVector& Location,bool bOverview=false)
 {
  if(bOverview)
   return FVector2D(FMath::Clamp((Location.X+OceanLimit)/(2*OceanLimit),0.,1.),
     FMath::Clamp((OceanLimit-Location.Y)/(2*OceanLimit),0.,1.));
  return FVector2D(FMath::Clamp((Location.X-West)/(East-West),0.,1.),
    FMath::Clamp((North-Location.Y)/(North-South),0.,1.));
 }
}
