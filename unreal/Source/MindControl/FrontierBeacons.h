#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include <cmath>
#include <initializer_list>

namespace Frontier
{
// Saltmere's island light and Cliffhaven's taller headland light. All
// dimensions are local centimetres. The only collision is the base, shaft,
// gallery and stone steps. Both beacons are static from construction on.
inline void SpawnBeacon(UWorld* World,FVector Base,UMaterialInterface* Stone,bool bOnIsland)
{
 if(!World) return;
 auto* tower=World->SpawnActor<AActor>();
 if(!tower) return;
 auto* shell=NewObject<UProceduralMeshComponent>(tower);
 tower->AddInstanceComponent(shell);
 tower->SetRootComponent(shell);
 shell->SetMobility(EComponentMobility::Static);
 shell->SetRelativeLocation(Base);
 shell->SetRelativeRotation(FRotator(0,bOnIsland?45.:-135.,0));
 shell->SetCanEverAffectNavigation(false);
 shell->SetCollisionProfileName(TEXT("BlockAll"));
 shell->bUseComplexAsSimpleCollision=true;
 shell->SetCullDistance(180000.f);
 shell->RegisterComponent();

 auto* basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 const auto color=[&](FLinearColor rgb)->UMaterialInterface*
 {
  if(!basic) return Stone;
  auto* tint=UMaterialInstanceDynamic::Create(basic,tower);
  tint->SetVectorParameterValue(TEXT("Color"),rgb);
  return tint;
 };
 auto* red=color(bOnIsland?FLinearColor(.51f,.046f,.021f):FLinearColor(.38f,.024f,.015f));
 auto* iron=color(FLinearColor(.039f,.032f,.029f));
 auto* oak=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
 auto* lime=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Plaster.M_Raven_Plaster"));
 auto* brass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/M_HeroSwordBrass.M_HeroSwordBrass"));
 // Reuse the imported amber emission rather than depending on a particular
 // Android lighting mode. Material slot numbers can change on reimport.
 UMaterialInterface* glass=nullptr;
 if(auto* booth=LoadObject<UStaticMesh>(nullptr,
    TEXT("/Game/Environment/MindControl/Medieval/Market_Bakery/Market_Bakery.Market_Bakery")))
  for(const auto& slot:booth->GetStaticMaterials())
   if(slot.MaterialSlotName.ToString().Contains(TEXT("Lantern"))) glass=slot.MaterialInterface;
 if(!glass) glass=color(FLinearColor(1.f,.63f,.15f));

 // Turn a radius/height profile. Share normals around each course but
 // split the joins so the sill, molding and roof lips catch separate light.
 constexpr int sides=48;
 constexpr double circle=6.283185307179586;
 const auto radial=[](double angle){return FVector(std::cos(angle),std::sin(angle),0);};
 int32 section=0;
 const auto lathe=[&](UMaterialInterface* finish,std::initializer_list<FVector2D> profile,
                       bool solid=false,bool glow=false)
 {
  TArray<FVector> vertices,normals;
  TArray<int32> faces;
  TArray<FVector2D> uv;
  TArray<FProcMeshTangent> tangents;
  TArray<FLinearColor> colors;
  auto a=*profile.begin();
  for(auto node=profile.begin()+1;node!=profile.end();++node)
  {
   const auto b=*node;
   const auto delta=b-a;
   const double slope=delta.Size();
   const int32 start=vertices.Num();
   for(int i=0;i<=sides;++i)
   {
    const FVector dir=radial(circle*i/sides);
    const FVector normal=(dir*delta.Y-FVector(0,0,delta.X))/slope;
    for(int edge=0;edge<2;++edge)
    {
     const auto p=edge?b:a;
     vertices.Add(dir*p.X+FVector(0,0,p.Y));
     normals.Add(normal);
     tangents.Emplace(FVector(-dir.Y,dir.X,0),false);
     if(glow)
     {
      uv.Emplace(0.,edge?.47:-.47);
      colors.Emplace(1.f,.58f,.16f,1.f);
     }
     else uv.Emplace(8.*i/sides,edge?slope/260.:0.);
    }
    if(i==sides) continue;
    const int32 k=start+i*2;
    if(a.X>0.) faces.Append({k,k+1,k+2});
    if(b.X>0.) faces.Append({k+2,k+1,k+3});
   }
   a=b;
  }
  shell->CreateMeshSection_LinearColor(section,vertices,faces,normals,uv,colors,tangents,solid);
  shell->SetMaterial(section++,finish?finish:Stone);
 };

 const double deck=bOnIsland?1970.:2370.;
 const double shoulder=deck-163.;
 const double eaves=deck+340.;
 lathe(Stone,{{480,-550},{480,39},{460,58},{460,115},{444,128},{424,128}},true);
 lathe(lime?lime:Stone,{{424,128},{271,shoulder}},true);
 lathe(Stone,{{271,shoulder},{294,shoulder},{305,shoulder+16.},{305,shoulder+43.},
              {394,deck-45.},{406,deck-37.},{406,deck},{0,deck}},true);
 lathe(red,{{307,shoulder+19.},{307,shoulder+42.},{303,shoulder+47.}});
 lathe(iron,{{224,deck},{224,deck+45.},{205,deck+57.},{205,deck+72.},{185,deck+72.}});
 lathe(glass,{{185,deck+72.},{185,eaves-20.}});
 if(auto* halo=LoadObject<UMaterialInterface>(nullptr,
    TEXT("/Game/Environment/MindControl/Medieval/M_SpellLight.M_SpellLight")))
  lathe(halo,{{187,deck+72.},{187,eaves-20.}},false,true);
 lathe(brass,{{194,eaves-23.},{194,eaves-15.},{271,eaves-5.},{271,eaves+5.}});
 // Overlapping red tile courses taper to a turned brass finial.
 lathe(red,{{278,eaves},{278,eaves+17.},{210,eaves+54.},{217,eaves+54.},
            {217,eaves+63.},{160,eaves+104.},{167,eaves+104.},{167,eaves+113.},
            {108,eaves+165.},{114,eaves+165.},{114,eaves+174.},{32,eaves+277.}});
 lathe(brass,{{34,eaves+270.},{34,eaves+288.},{14,eaves+298.},{26,eaves+325.},
              {21,eaves+344.},{7,eaves+350.},{0,eaves+416.}});

 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 using FParts=UInstancedStaticMeshComponent;
 const auto batch=[&](UStaticMesh* mesh,UMaterialInterface* finish,bool solid=false)
 {
  auto* part=NewObject<FParts>(tower);
  tower->AddInstanceComponent(part);
  part->SetupAttachment(shell);
  part->SetMobility(EComponentMobility::Static);
  part->SetStaticMesh(mesh);
  part->SetMaterial(0,finish?finish:Stone);
  part->SetCollisionProfileName(solid?TEXT("BlockAll"):TEXT("NoCollision"));
  part->SetCanEverAffectNavigation(false);
  part->SetCullDistances(24000,33000);
  part->RegisterComponent();
  return part;
 };
 auto* bars=batch(cube,iron);
 auto* gilt=batch(cube,brass);
 auto* wood=batch(cube,oak);
 auto* trim=batch(cube,Stone);
 auto* steps=batch(cube,Stone,true);
 auto* panes=batch(cube,glass);
 auto* arches=batch(drum,iron);
 const auto block=[](FParts* parts,FVector center,FVector size,FQuat rot=FQuat::Identity)
 {
  parts->AddInstance(FTransform(rot,center,size/100.));
 };
 for(int i=0;i<24;++i)
 {
  const FVector dir=radial(circle*i/24.);
  const FQuat turn=dir.Rotation().Quaternion();
  block(bars,dir*389.+FVector(0,0,deck+53.),FVector(7,7,106),turn);
  for(double h:{48.,104.})
   block(h>90.?gilt:bars,radial(circle*(i+.5)/24.)*385.7+FVector(0,0,deck+h),FVector(8,104,8),
         FRotator(0,15.*(i+.5),0).Quaternion());
  if(i%2==0)
  {
   block(bars,dir*189.+FVector(0,0,deck+196.),FVector(14,14,251),turn);
   block(gilt,dir*194.+FVector(0,0,deck+85.),FVector(17,24,24),turn);
  }
 }

 // Align each recess to the taper. A round transom meets a rectangular
 // panel, with individual stone voussoirs and iron glazing bars.
 const double taper=153./(shoulder-128.);
 const auto arch=[&](double yaw,double foot,bool entrance)
 {
  const double width=entrance?162.:77.,height=entrance?182.:115.;
  const FQuat frame=FRotator(FMath::RadiansToDegrees(std::atan(taper)),yaw,0).Quaternion();
  const FVector base=radial(yaw*circle/360.)*(424.-(foot-128.)*taper)+FVector(0,0,foot);
  const auto at=[&](double x,double y,double z){return base+frame.RotateVector(FVector(x,y,z));};
  block(arches,at(2,0,height),FVector(width,width,12),frame*FRotator(90,0,0).Quaternion());
  block(entrance?wood:panes,at(2,0,height*.5),FVector(14,width,height),frame);
  for(double s:{-1.,1.})
   block(trim,at(2,s*(width*.5+11.),height*.5),FVector(38,22,height),frame);
  for(int i=-5;i<=5;++i)
  {
   const double angle=i*circle/22.,r=width*.5+11.;
   block(trim,at(2,r*std::sin(angle),height+r*std::cos(angle)),FVector(38,r*.28,i?22:31),
         frame*FRotator(0,0,angle*360./circle).Quaternion());
  }
  block(bars,at(12,0,height*.5),FVector(6,7,height),frame);
  for(double h:{.22,.8}) block(bars,at(12,0,height*h),FVector(7,width,9),frame);
  block(trim,at(6,0,0),FVector(48,width+64.,16),frame);
 };
 arch(0,128.,true);
 for(int level=0;level<3;++level)
  for(int face=0;face<4;++face)
   arch(face*90.+(level%2)*45.,542.+level*(shoulder-822.)*.5,false);
 for(int j=0;j<6;++j)
  block(steps,FVector(463.+j*36.,0,52.-j*10.),FVector(66,248+j*9,134.-j*20.));

 auto* light=NewObject<UPointLightComponent>(tower);
 tower->AddInstanceComponent(light);
 light->SetupAttachment(shell);
 light->SetMobility(EComponentMobility::Movable);
 light->SetRelativeLocation(FVector(0,0,deck+192.));
 light->SetLightColor(FLinearColor(1.f,.56f,.19f));
 light->SetIntensity(18000.f);
 light->SetAttenuationRadius(810.f);
 light->SetCastShadows(false);
 light->MaxDrawDistance=12500.f;
 light->RegisterComponent();
}
}
