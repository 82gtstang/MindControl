#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "FordAssets.h"
#include <cmath>

namespace Frontier
{
// Dimensions are in local centimetres from the central court.
// The crossing follows -X in this frame. Rotating the entire frame keeps
// the western gate of Sunderfall on the same axis as its road and gorge.
inline void SpawnCastle(UWorld* World,int32 Index,FVector Base,UMaterialInterface* Stone,UMaterialInterface* Paving,
                        UMaterialInterface* Water,UMaterialInterface* Falls)
{
 if(!World || Index<0 || Index>1) return;
 auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 if(!cube || !drum || !basic) return;
 auto* fort=World->SpawnActor<AActor>();
 if(!fort) return;
 const bool royal=Index==0;
 auto* roof=NewObject<UProceduralMeshComponent>(fort);
 fort->AddInstanceComponent(roof);
 fort->SetRootComponent(roof);
 roof->SetMobility(EComponentMobility::Static);
 roof->SetRelativeLocation(Base);
 roof->SetRelativeRotation(FRotator(0,royal?0.:90.,0));
 roof->SetCollisionProfileName(TEXT("NoCollision"));
 roof->SetCanEverAffectNavigation(false);
 roof->SetCullDistance(128000.f);
 roof->RegisterComponent();

 const auto paint=[&](FLinearColor color)->UMaterialInterface*
 {
  auto* tint=UMaterialInstanceDynamic::Create(basic,fort);
  if(!tint) return basic;
  tint->SetVectorParameterValue(TEXT("Color"),color);
  return tint;
 };
 auto* slate=paint(royal?FLinearColor(.031f,.095f,.245f):FLinearColor(.33f,.036f,.018f));
 auto* silk=paint(royal?FLinearColor(.019f,.081f,.38f):FLinearColor(.56f,.016f,.012f));
 auto* gilt=paint(FLinearColor(.89f,.465f,.080f));
 auto* iron=paint(FLinearColor(.041f,.032f,.029f));
 auto* ashlar=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Limestone.M_Raven_Limestone"));
 auto* timber=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
 auto* plaster=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Plaster.M_Raven_Plaster"));
 UMaterialInterface* glow=nullptr;
 if(auto* stall=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Environment/MindControl/Medieval/Market_Bakery/Market_Bakery.Market_Bakery")))
  for(const auto& slot:stall->GetStaticMaterials())
   if(slot.MaterialSlotName.ToString().Contains(TEXT("Lantern"))) glow=slot.MaterialInterface;
 if(!glow) glow=paint(FLinearColor(1.f,.49f,.14f));
 if(!ashlar) ashlar=Stone;
 if(!plaster) plaster=ashlar;

 using Group=UHierarchicalInstancedStaticMeshComponent;
 TArray<Group*> batches;
 const auto batch=[&](UStaticMesh* model,UMaterialInterface* finish,int32 range,bool solid=false,bool shadows=true)->Group*
 {
  if(!model) return nullptr;
  auto* group=NewObject<Group>(fort);
  fort->AddInstanceComponent(group);
  group->SetupAttachment(roof);
  group->SetMobility(EComponentMobility::Static);
  group->SetStaticMesh(model);
  if(finish) group->SetMaterial(0,finish);
  group->SetCollisionProfileName(solid?TEXT("BlockAll"):TEXT("NoCollision"));
  group->SetCanEverAffectNavigation(false);
  group->SetCastShadow(shadows);
  group->SetCullDistances(range*4/5,range);
  group->bAutoRebuildTreeOnInstanceChanges=false;
  batches.Add(group);
  return group;
 };
 auto* masonry=batch(cube,Stone,128000,true);
 auto* keep=batch(cube,royal?plaster:ashlar,128000,true);
 auto* towers=batch(drum,royal?ashlar:Stone,128000,true);
 auto* stonework=batch(cube,ashlar,68000);
 auto* moulding=batch(drum,ashlar,88000);
 auto* cobbles=batch(cube,Paving,38000,true);
 auto* panes=batch(cube,glow,59000,false,false);
 auto* transoms=batch(drum,glow,59000,false,false);
 auto* bronze=batch(cube,gilt,53000,false,false);
 auto* poles=batch(drum,gilt,100000);
 auto* band=batch(drum,slate,95000);
 auto* lintels=batch(cube,iron,56000);
 auto* doors=batch(cube,timber,33000);
 auto* flags=batch(cube,silk,74000);
 const auto place=[](Group* group,FVector at,FVector dimensions,FRotator turn=FRotator::ZeroRotator)
 {
  if(group) group->AddInstance(FTransform(turn,at,dimensions/100.),false);
 };
 constexpr double tau=6.283185307179586;
 const auto dir=[](double a){return FVector(std::cos(a),std::sin(a),0.);};
 const auto rise=[](double z){return FVector(0,0,z);};

 // Twin cascades spill from below the castle wall. The pool mesh
 // intersects the sloping ends, leaving natural exits on both banks.
 if(Water && Falls)
 {
  auto* pool=NewObject<UProceduralMeshComponent>(fort);
  fort->AddInstanceComponent(pool);
  pool->SetupAttachment(roof);
  pool->SetMobility(EComponentMobility::Static);
  pool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  pool->SetCanEverAffectNavigation(false);
  pool->SetCastShadow(false);
  pool->SetCullDistance(38500.f);
  pool->RegisterComponent();
  TArray<FVector> wave,up;
  TArray<FVector2D> flow;
  TArray<FLinearColor> depth;
  TArray<int32> indices;
  constexpr int across=28,along=92;
  for(int row=0;row<=along;++row)
   for(int col=0;col<=across;++col)
   {
    const double x=6200.+col*3600./across,y=-5850.+row*11700./along;
    wave.Emplace(-x,y,-2420.);
    up.Add(FVector::UpVector);
    flow.Emplace(.5+(x-8000.)/1240.,y/1000.);
    depth.Emplace(.018f,.84f,.46f,1.f);
    if(row<along && col<across)
    {
     const int32 a=row*(across+1)+col,b=a+across+1;
     indices.Append({a,a+1,b,b,a+1,b+1});
    }
   }
  pool->CreateMeshSection_LinearColor(0,wave,indices,up,flow,depth,{},false);
  pool->SetMaterial(0,Water);
  wave.Reset(); up.Reset(); flow.Reset(); indices.Reset();
  for(double side:{-1.,1.})
  {
   const int32 start=wave.Num();
   for(int row=0;row<=36;++row)
    for(int col=0;col<=18;++col)
    {
     const double v=row/36.,u=col/18.;
     const double ruffle=std::sin(u*42.+v*3.)+std::sin(29.*u-6.*v);
     wave.Emplace(-5960.-1540.*v-19.*ruffle,side*2010.+(u-.5)*(670.+390.*v),
                  -18.-2460.*v*v+9.*ruffle);
     up.Add(FVector(-4920.*v,0,1540.).GetSafeNormal());
     flow.Emplace(u,v+v*v);
     if(row<36 && col<18)
     {
      const int32 a=start+row*19+col,b=a+19;
      indices.Append({a,b,a+1,a+1,b,b+1});
     }
    }
  }
  pool->CreateMeshSection_LinearColor(1,wave,indices,up,flow,{}, {},false);
  pool->SetMaterial(1,Falls);
 }

 // Contiguous stone deck and four semicircular arches. The 4 cm threshold
 // at either end is below the normal walking step. Pier sockets are deep
 // enough to bed into the carved valley on both sides of the river.
 place(cobbles,{-8000,0,-54},{4800,1400,116});
 for(int i=0;i<=4;++i)
 {
  const double x=-10400.+i*1200.;
  place(masonry,{x,0,-1847},{230,1360,3560});
  place(stonework,{x,0,-606},{298,1460,101});
  place(stonework,{x,0,-164},{308,1460,108});
  for(double s:{-1.,1.})
  {
   place(masonry,{x,s*624.,67},{135,135,152});
   place(stonework,{x,s*624.,153},{158,158,26});
   place(panes,{x,s*624.,195},{78,78,58});
   place(bronze,{x,s*624.,233},{92,92,18});
  }
  if(i==4) continue;
  const double mid=x+600.;
  for(double s:{-1.,1.})
  {
   place(masonry,{mid,s*628.,49},{1130,106,107});
   place(stonework,{mid,s*628.,111},{1110,128,21});
  }
  for(int j=-9;j<=9;++j)
  {
   const double a=j*tau/38.;
   place(stonework,{mid+526.*std::sin(a),0,-715.+526.*std::cos(a)},
         {175,1408,j==0?221.:133.},FRotator(-a*360./tau,0,0));
  }
  for(int j=-6;j<=6;++j)
  {
   const double t=j*75.;
   const double depth=600.-std::sqrt(509.*509.-t*t);
   place(stonework,{mid+t,0,-109.-depth*.5},{76,1338,depth});
  }
 }

 // Low curtain walls allow the keep and the skyline to remain visible
 // from the road. Split the gate side around the clear entrance.
 const auto curtain=[&](FVector center,double length,double yaw,double top)
 {
  const FRotator q(0,yaw,0);
  place(masonry,center+rise(top*.5-40),{300,length,top+80.},q);
  for(double z:{91.,top-106.,top-14.})
   place(stonework,center+rise(z),{356,length,65},q);
  const int bays=FMath::RoundToInt(length/232.);
  for(int i=0;i<bays;++i)
  {
   const FVector foot=center+q.RotateVector(FVector(0,length*((i+.5)/bays-.5),0));
   place(stonework,foot+rise(top+76),{245,129,153},q);
   if(i%4==1)
   {
    place(stonework,foot+rise(top*.45),{408,160,top*.9},q);
    place(stonework,foot+rise(top*.9),{431,180,49},q);
   }
  }
 };
 const double rampart=royal?975.:1350.;
 curtain({5500,0,0},11000.,0.,rampart);
 for(double side:{-1.,1.})
 {
  curtain({0,side*5500.,0},11000.,90.,rampart);
  curtain({-5500,side*3350.,0},4300.,0.,rampart);
 }

 // The gate arch starts above the character. Gold-edged vertical standards
 // are fixed to the gatehouse and each side of the central doorway.
 const auto standard=[&](FVector top,double h)
 {
  const double w=h*.39;
  place(lintels,top,{31,w+130.,36});
  place(flags,top-rise(h*.5),{18,w,h});
  for(double side:{-1.,1.})
   place(bronze,top+FVector(-11,side*(w*.5-13.),-.5*h),{9,16,h});
  place(bronze,top+FVector(-14.,0.,-h*.41),{13,w*.48,w*.48},FRotator(0,0,45));
  place(flags,top+FVector(-23.,0.,-h*.41),{9,w*.29,w*.29},FRotator(0,0,45));
  place(bronze,top+FVector(-18.,0.,-h*.88),{8,w,19});
 };
 place(masonry,{-5500,0,1460},{610,2590,965});
 for(int i=-10;i<=10;++i)
 {
  const double a=i*tau/42.;
  place(stonework,{-5500,625.*std::sin(a),415.+625.*std::cos(a)},
        {706,95,186},FRotator(0,0,a*360./tau));
 }
 for(int j=-6;j<=6;++j)
 {
  const double y=j*97.;
  const double height=620.-std::sqrt(610.*610.-y*y);
  place(masonry,{-5500,y,1035.-height*.5},{600,98,height});
  place(stonework,{-5500,j*158.,2021},{486,95,177});
 }
 for(double s:{-1.,1.})
 {
  place(masonry,{-5500,s*862.,600},{626,624,1320});
  standard({-6235,s*1320.,1590.},961.);
 }
 // Large paired hall doors, fixed glazing and inset mullions.
 const auto window=[&](FVector foot,double yaw,double width,double height)
 {
  const FRotator rotation(0,yaw,0);
  const auto point=[&](double x,double y,double z){return foot+rotation.RotateVector(FVector(x,y,z));};
  place(lintels,point(0,0,height*.5),{26,width+28.,height+27.},rotation);
  place(panes,point(13,0,height*.5),{15,width,height},rotation);
  place(transoms,point(13,0,height),{width,width,14},FRotator(90,yaw,0));
  place(lintels,point(25,0,height*.5+width*.25),{12,14,height+width*.5},rotation);
  place(lintels,point(25,0,height*.7),{13,width,14},rotation);
  place(stonework,point(0,0,0),{94,width+80.,39},rotation);
 };
 for(int i=-1;i<=1;++i) window({-5810,i*244.,1260},180.,115.,317.);
 place(keep,{2750,0,1610},{3600,3920,3340});
 for(double z:{145.,1090.,2050.,3100.,3270.})
  place(stonework,{2750,0,z},{3790,4140,99});
 for(double side:{-1.,1.})
 {
  standard({813,side*1060.,2830},1520.);
  place(doors,{927,side*198.,382.},{94,390,764});
  for(double h:{214.,580.}) place(lintels,{872,side*198.,h},{28,370,33});
  place(masonry,{867,side*455.,420},{255,131,841});
  for(int j=-2;j<=2;++j)
   for(double z:{465.,1480.,2430.})
    window({2750.+j*481.,side*1968.,z},side*90.,154.,345.);
 }
 place(lintels,{910,0,753},{94,807,90});
 for(int i=-2;i<=2;++i)
  window({939,i*267.,1460.},180.,161.,421.);
 for(int i=-3;i<=3;++i)
  window({939,i*279.,2460.},180.,171.,385.);
 for(int i=-6;i<=6;++i)
 {
  place(stonework,{932,i*228.,3385.},{216,145,216});
  place(stonework,{4550,i*228.,3385.},{216,145,216});
 }
 for(double s:{-1.,1.})
  place(stonework,{871,s*390.,875.},{245,182,325},FRotator(0,0,-s*46.));
 place(stonework,{871,0,977},{237,671,67});
 // Court paving is flush enough to cross without a jump.
 place(cobbles,{-2150,0,-21},{6100,1250,46});
 place(cobbles,{-1700,0,-28},{1780,9820,64});
 place(cobbles,{-5500,0,-29},{622,1190,70});

 // A common mesh for the overlapping, bell-shaped slate courses. Preserve
 // smooth radial normals but split the sharp eaves between successive tiers.
 TArray<FVector> vertices,normals;
 TArray<FProcMeshTangent> tangents;
 TArray<FVector2D> uv;
 TArray<int32> indices;
 const auto course=[&](FVector foot,double r0,double z0,double r1,double z1)
 {
  const bool bSquare=!royal && foot.Z>4800.;
  const int n=bSquare?4:32;
  for(int i=0;i<=n;++i)
  {
   const FVector ray=dir(tau*(i+(bSquare?.5:0.))/n);
   const FVector normal=(ray*(z1-z0)+rise(r0-r1)).GetSafeNormal();
   const int32 k=vertices.Num();
   for(int j=0;j<2;++j)
   {
    vertices.Add(foot+ray*(j?r1:r0)+rise(j?z1:z0));
    normals.Add(normal);
    tangents.Emplace(FVector(-ray.Y,ray.X,0.),false);
    uv.Emplace(8.*i/n,j?1.:0.);
   }
   if(i<n) indices.Append({k,k+1,k+2,k+2,k+1,k+3});
  }
 };
 const auto spire=[&](FVector foot,double r,double h)
 {
  course(foot,.78*r,0.,1.24*r,0.);
  course(foot,1.24*r,0.,1.24*r,47.);
  course(foot,1.24*r,47.,.865*r,.18*h);
  for(int j=1;j<=5;++j)
  {
   const double t=(j-1)*.2,u=j*.2;
   const double radius=.835*r*(1.-t)+.03*r,z=(.18+t*.82)*h;
   course(foot,radius,z,radius+.035*r,z+6.);
   course(foot,radius+.035*r,z+6.,.835*r*(1.-u)+.03*r,(.18+u*.82)*h);
  }
  place(poles,foot+rise(h-22.),{.165*r,.165*r,92.});
 };
 // The citadel has taller spires while the fortress has heavier open
 // battlements and a broader central watch tower.
 TArray<FVector> staffs;
 const auto turret=[&](FVector base,double r,double h,bool pointed,bool fly)
 {
  // Extend the front tower foundations into the gorge shoulder.
  const double cellar=base.X< -5000.?1950.:140.;
  place(towers,base+rise((h-cellar)*.5),{2.*r,2.*r,h+cellar});
  place(moulding,base+rise(91.),{2.19*r,2.19*r,224.});
  for(double z:{h*.31,h*.62,h-217.})
   place(moulding,base+rise(z),{2.092*r,2.092*r,54.});
  place(moulding,base+rise(h-91.),{2.23*r,2.23*r,171.});
  place(band,base+rise(h-22.),{2.255*r,2.255*r,33.});
  const int count=r>950.?12:8;
  for(int j=0;j<count;++j)
  {
   const double a=tau*j/count;
   window(base+dir(a)*r+rise(h-725.),a*360./tau,121.,299.);
   if(h>2750.) window(base+dir(a)*r+rise(h*.44),a*360./tau,95.,226.);
  }
  double peak=h;
  if(pointed)
  {
   const double pitch=(royal?2.61:1.98)*r;
   spire(base+rise(h),r,pitch);
   peak+=pitch;
  }
  else
  {
   for(int i=0;i<16;++i)
   {
    const double a=tau*i/16.;
    place(stonework,base+dir(a)*r*.94+rise(h+92.),{181,r*.205,199},FRotator(0,a*360./tau,0));
   }
  }
  if(fly)
  {
   place(poles,base+rise(peak+238.),{24,24,690});
   place(poles,base+rise(peak+587.),{46,46,42});
   staffs.Add(base+rise(peak+551.));
  }
 };
 for(double s:{-1.,1.})
 {
  turret({-5500,1320.*s,0},681.,royal?2460.:2840.,true,false);
  turret({-5500,5500.*s,0},752.,royal?1920.:2430.,royal,true);
  turret({5500,5500.*s,0},786.,royal?2610.:3020.,true,!royal);
  turret({-450.,5500.*s,0},465.,royal?1450.:1930.,false,false);
  turret({1100,1980.*s,0},564.,royal?3810.:4190.,true,false);
  turret({4430,1980.*s,0},610.,royal?4480.:3890.,true,true);
 }
 if(royal) turret({2770,0,0},963.,5490.,true,true);
 else
 {
  // Sunderfall's square bell tower has a four-sided stepped roof.
  place(keep,{2770,0,4070},{2180,2180,1660});
  for(double z:{3380.,4500.,4850.})
   place(stonework,{2770,0,z},{2350,2350,106});
  for(int face=0;face<4;++face)
  {
   const FRotator q(0,90.*face,0);
   for(int j=-2;j<=2;++j)
    window(FVector(2770,0,3570)+q.RotateVector(FVector(1090,383.*j,0)),q.Yaw,169.,544.);
   for(int j=-3;j<=3;++j)
    place(stonework,FVector(2770,0,4700)+q.RotateVector(FVector(1120,316.*j,0)),{231,130,274},q);
  }
  spire({2770,0,4900},1510.,1540.);
  place(poles,{2770,0,6680},{24,24,690});
  staffs.Add({2770,0,6991});
 }
 roof->CreateMeshSection_LinearColor(0,vertices,indices,normals,uv,{},tangents,false);
 roof->SetMaterial(0,slate);
 vertices.Reset(); normals.Reset(); tangents.Reset(); uv.Reset(); indices.Reset();

 // Two-sided, folded swallowtails at each high point, visible from either
 // side of the road without needing a two-sided material or a cloth solver.
 for(const auto& staff:staffs)
  for(int face:{-1,1})
  {
   constexpr int samples=14;
   for(int j=0;j<=samples;++j)
   {
    const double t=double(j)/samples,a=t*tau*1.4+staff.Y*.0016;
    const int32 k=vertices.Num();
    const FVector top=staff+FVector(72.*t*std::sin(a),660.*t,28.*t*std::cos(a));
    const double dx=72.*(std::sin(a)+t*tau*1.4*std::cos(a));
    for(int b=0;b<=2;++b)
    {
     vertices.Add(top+FVector(0,b==1?-156.*t*t:0.,-148.*b));
     normals.Add(FVector(660.*face,-dx*face,0.).GetSafeNormal());
     tangents.Emplace(FVector(dx,660.,0.).GetSafeNormal(),false);
     uv.Emplace(t,b*.5);
     if(j==samples || b==2) continue;
     const int32 p=k+b;
     if(face==1) indices.Append({p,p+3,p+1,p+1,p+3,p+4});
     else indices.Append({p,p+1,p+3,p+1,p+4,p+3});
    }
   }
  }
 roof->CreateMeshSection_LinearColor(1,vertices,indices,normals,uv,{},tangents,false);
 roof->SetMaterial(1,silk);

 // Pair of shaded gardens around the court and four braziers flanking
 // the avenue. The two real lights switch off at distance on mobile.
 auto* garden=batch(Ford::Canopy(royal?Ford::Birch:Ford::Maple),nullptr,16000);
 auto* hedge=batch(Ford::Bush(royal?Ford::Rose:Ford::Heath),nullptr,6200,false,false);
 for(double side:{-1.,1.})
 {
  for(double x:{-3480.,-180.})
  {
   const FVector center(x,side*3300.,0.);
   place(masonry,center+rise(35.),{1050,2150,86});
   place(garden,center+rise(74.),{132,132,132},FRotator(0,x*.27+side*63.,0));
   for(double y:{-820.,-570.,570.,820.})
    place(hedge,center+FVector(0,y,74),{116,116,116},FRotator(0,y*.24,0));
   const FVector fire(x,side*1090.,0.);
   place(towers,fire+rise(86.),{153,153,181});
   place(band,fire+rise(193.),{235,235,56});
   place(transoms,fire+rise(248.),{159,159,74});
  }
  auto* lantern=NewObject<UPointLightComponent>(fort);
  fort->AddInstanceComponent(lantern);
  lantern->SetupAttachment(roof);
  lantern->SetMobility(EComponentMobility::Movable);
  lantern->SetRelativeLocation(FVector(-3470,side*1080.,333.));
  lantern->SetLightColor(FLinearColor(1.f,.52f,.17f));
  lantern->SetIntensity(8400.f);
  lantern->SetAttenuationRadius(790.f);
  lantern->MaxDrawDistance=11200.f;
  lantern->SetCastShadows(false);
  lantern->RegisterComponent();
 }
 for(auto* group:batches)
 {
  group->bAutoRebuildTreeOnInstanceChanges=true;
  group->RegisterComponent();
  group->BuildTreeIfOutdated(true,true);
 }
}
}
