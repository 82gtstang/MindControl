#pragma once
#include "CoreMinimal.h"
#include "FrontierCountryPlan.h"
#include "FordAssets.h"
#include "FrontierTownPlan.h"
#include "RavenMarket.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include <initializer_list>

namespace Frontier::Country
{
struct FCountryMesh
{
 using Group=UHierarchicalInstancedStaticMeshComponent;
 AActor* Owner;
 UMaterialInterface* Stone;
 const FProcMeshSection* Terrain;
 FVector Origin;
 TArray<Group*> Batches;
 Group* Flora[Ford::Details]{};
 Group* Pines=nullptr;
 Group* Stems=nullptr;
 int Style;
 FRandomStream Rng;
 FCountryMesh(AActor* actor,UMaterialInterface* stone,const FProcMeshSection* surface,FIntPoint cell)
  : Owner(actor),Stone(stone),Terrain(surface),Origin(actor->GetActorLocation()),
    Style(CottageStyle(cell.X,cell.Y)),Rng((cell.X+200)*13681+(cell.Y+200)*7919)
 {}

 Group* Batch(UStaticMesh* model,UMaterialInterface* surface,int32 range,bool solid=false,bool shadow=false)
 {
  if(!model) return nullptr;
  auto* parts=NewObject<Group>(Owner);
  Owner->AddInstanceComponent(parts);
  parts->SetupAttachment(Owner->GetRootComponent());
  parts->SetMobility(EComponentMobility::Static);
  parts->SetStaticMesh(model);
  if(surface) parts->SetMaterial(0,surface);
  parts->SetCollisionProfileName(solid?TEXT("BlockAll"):TEXT("NoCollision"));
  parts->SetCanEverAffectNavigation(false);
  parts->SetCastShadow(shadow);
  parts->SetCullDistances(range*4/5,range);
  parts->bAutoRebuildTreeOnInstanceChanges=false;
  Batches.Add(parts);
  return parts;
 }
 void Finish()
 {
  for(auto* piece:Batches)
  {
   piece->bAutoRebuildTreeOnInstanceChanges=true;
   piece->RegisterComponent();
   piece->BuildTreeIfOutdated(true,true);
  }
 }

 FVector Ground(const FVector& point) const
 {
  // Every stand fits in the terrain tile that owns it, so we never trace
  // through props or depend on a neighbour having streamed in already.
  const double x=FMath::Clamp(point.X,0.,Tile-.001),y=FMath::Clamp(point.Y,0.,Tile-.001);
  const double z=Floor(x,y,[this](int i){return Terrain->ProcVertexBuffer[i].Position.Z;});
  return FVector(x,y,z);
 }
 FVector Center(const Site& site) const
 {
  return Ground(FVector(site.at.x-Origin.X,site.at.y-Origin.Y,0.));
 }
 static FVector Radial(double a) {return FVector(std::cos(a),std::sin(a),0.);}
 static void Box(Group* parts,FVector center,FVector size,FQuat q=FQuat::Identity)
 {
  if(parts) parts->AddInstance(FTransform(q,center,size/100.));
 }
 static void Rail(Group* parts,FVector a,FVector b,double width,double height)
 {
  const auto step=b-a;
  Box(parts,(a+b)*.5,FVector(step.Size()+2.,width,height),step.Rotation().Quaternion());
 }
 void Scatter(int kind,FVector at,double scale)
 {
  auto*& group=Flora[kind];
  const bool rock=kind==Ford::MossRock || kind==Ford::Limestone;
  if(!group) group=Batch(Ford::Understory(kind),nullptr,rock?9300:5300,Ford::SolidDetail(kind),rock);
  if(!group) return;
  const double yaw=Rng.FRandRange(0.f,360.f);
  const auto z=FVector(0,0,1);
  const auto normal=FVector::CrossProduct(Ground(at+FVector(28,0,0))-Ground(at-FVector(28,0,0)),
                                         Ground(at+FVector(0,28,0))-Ground(at-FVector(0,28,0))).GetSafeNormal();
  const auto rot=FQuat::FindBetweenNormals(z,normal)*FRotator(0,yaw,0).Quaternion();
  const auto sink=(rock?6.:2.5)*scale;
  group->AddInstance(FTransform(rot,Ground(at)-z*sink,FVector(scale)));
 }

 void Stand(const Site& site)
 {
  const FVector base=Center(site);
  if(site.kind==Kind::Pines)
  {
   if(!Pines) Pines=Batch(Ford::Canopy(Ford::Spruce),nullptr,16100,false,true);
   if(!Pines) return;
   if(!Stems)
   {
    Stems=Batch(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),nullptr,16100,true);
    if(Stems) Stems->SetVisibility(false);
   }
   for(int i=0;i<5;++i)
   {
    const auto p=Ground(base+Radial(site.yaw+2.39996*i)*(i?460.+68.*i:0.));
    const double s=i?Rng.FRandRange(.78f,1.29f):1.55;
    const auto facing=FRotator(0,Rng.FRandRange(0.f,360.f),0);
    Pines->AddInstance(FTransform(facing,p-FVector(0,0,8.),FVector(s)));
    Box(Stems,p+FVector(0,0,147.*s),FVector(36,36,310)*s);
   }
   Scatter(Ford::MossRock,base+Radial(site.yaw+1.)*261.,1.32);
  }
  else if(site.kind==Kind::Heath)
  {
   for(int j=0;j<13;++j)
   {
    const auto offset=Radial(site.yaw+2.39996*j);
    const auto p=base+offset*std::sqrt(1.+j)*99.+Radial(site.yaw)*(j-6)*20.;
    Scatter(j%6==0?Ford::Meadow:Ford::Heather,p,Rng.FRandRange(1.12f,1.84f));
   }
  }
  else
  {
   for(int j=0;j<6;++j)
    Scatter(j%2?Ford::MossRock:Ford::Limestone,base+Radial(site.yaw+2.39996*j)*(j*56.),
            (j?.7:2.4)+Rng.FRandRange(.2f,1.1f));
   Scatter(Ford::Heather,base+Radial(site.yaw)*355.,1.44);
  }
 }

 // Tapered mill tower and stepped tile roof. Each course has its own
 // normals at the rim and smooth circumferential normals around the shaft.
 void Mill(FVector base,FVector face,Group* boards,Group* blocks,UStaticMesh* cube)
 {
  auto* plaster=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Plaster.M_Raven_Plaster"));
  auto* tiles=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Terracotta1.M_Raven_Terracotta1"));
  auto* cloth=Batch(cube,plaster,20900);
  auto* shell=NewObject<UProceduralMeshComponent>(Owner);
  Owner->AddInstanceComponent(shell);
  shell->SetupAttachment(Owner->GetRootComponent());
  shell->SetMobility(EComponentMobility::Static);
  shell->SetRelativeLocation(base);
  shell->SetCanEverAffectNavigation(false);
  shell->SetCastShadow(true);
  shell->SetCullDistance(22500.f);
  shell->SetCollisionProfileName(TEXT("BlockAll"));
  shell->bUseComplexAsSimpleCollision=true;
  shell->RegisterComponent();
  int32 section=0;
  const auto lathe=[&](UMaterialInterface* finish,std::initializer_list<FVector2D> path)
  {
   constexpr int sides=36;
   TArray<FVector> vertices,normals;
   TArray<FVector2D> uv;
   TArray<int32> indices;
   TArray<FProcMeshTangent> tangents;
   auto a=*path.begin();
   for(auto it=path.begin()+1;it!=path.end();++it)
   {
    const auto b=*it,d=b-a;
    const int32 start=vertices.Num();
    for(int i=0;i<=sides;++i)
    {
     const auto dir=Radial(6.283185307179586*i/sides);
     const auto normal=(dir*d.Y-FVector(0,0,d.X)).GetSafeNormal();
     for(auto edge:{a,b})
     {
      vertices.Add(dir*edge.X+FVector(0,0,edge.Y));
      normals.Add(normal);
      uv.Emplace(i*7./sides,edge.Y/225.);
      tangents.Emplace(FVector(-dir.Y,dir.X,0),false);
     }
     const int32 k=start+i*2;
     if(i==sides) continue;
     indices.Append({k,k+1,k+2});
     if(b.X>0.) indices.Append({k+2,k+1,k+3});
    }
    a=b;
   }
   shell->CreateMeshSection_LinearColor(section,vertices,indices,normals,uv,{},tangents,true);
   shell->SetMaterial(section++,finish?finish:Stone);
  };
  lathe(Stone,{{330.,-135.},{330.,128.},{338.,140.},{338.,155.},{306.,161.}});
  lathe(plaster,{{306.,161.},{229.,918.}});
  lathe(tiles,{{229.,918.},{294.,918.},{294.,939.},{224.,1010.},{231.,1010.},
               {161.,1070.},{167.,1070.},{73.,1152.},{29.,1170.},{0.,1178.}});

  const FVector up(0,0,1),side(-face.Y,face.X,0.);
  const FQuat turn=face.Rotation().Quaternion();
  Box(boards,base+face*316.+up*108.,FVector(48,130,220),turn);
  Box(blocks,base+face*326.+up*225.,FVector(62,165,28),turn);
  for(double s:{-1.,1.}) Box(blocks,base+face*322.+side*(s*73.)+up*103.,FVector(47,23,227),turn);
  for(int j=0;j<4;++j)
  {
   const auto outward=Radial(j*1.57079632679+std::atan2(face.Y,face.X));
   const auto point=base+up*450.+outward*273.;
   const auto rotation=outward.Rotation().Quaternion();
   Box(boards,point,FVector(23,86,138),rotation);
   Box(cloth,point+outward*13.,FVector(8,54,98),rotation);
   Box(boards,point+outward*19.,FVector(8,7,98),rotation);
   Box(boards,point+outward*19.,FVector(8,54,8),rotation);
  }
  // Ribbed sails all meet the same timber axle. A seeded orientation
  // avoids four repeated silhouettes without a per-frame movement tick.
  const auto axle=base+up*803.+face*367.;
  Box(boards,axle-face*73.,FVector(272,68,68),turn);
  const double phase=Rng.FRandRange(.16f,1.38f);
  for(int j=0;j<4;++j)
  {
   const double a=phase+j*1.57079632679;
   const FVector spoke=side*std::cos(a)+up*std::sin(a),normal=up*std::cos(a)-side*std::sin(a);
   Rail(boards,axle,axle+spoke*570.,24.,22.);
   Rail(boards,axle+spoke*156.+normal*99.,axle+spoke*551.+normal*99.,10.,10.);
   for(int k=0;k<8;++k)
   {
    const auto slat=axle+spoke*(164.+k*53.);
    Box(cloth,slat+normal*51.,FVector(11,49.,92.),turn*FQuat(FVector::ForwardVector,a));
    Rail(boards,slat+spoke*24.,slat+spoke*24.+normal*108.,12.,9.);
   }
  }
 }

 void Farm(const Site& site,UStaticMesh* cube)
 {
  auto* basic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
  auto* timber=LoadObject<UMaterialInterface>(nullptr,
   TEXT("/Game/Environment/MindControl/Medieval/MobileMaterials/M_Raven_Oak.M_Raven_Oak"));
  const auto tint=[&](FLinearColor c)->UMaterialInterface*
  {
   if(!basic) return timber;
   auto* mat=UMaterialInstanceDynamic::Create(basic,Owner);
   if(mat) mat->SetVectorParameterValue(TEXT("Color"),c);
   return mat;
  };
  auto* boards=Batch(cube,timber,20200,false,true);
  auto* blocks=Batch(cube,Stone,16100,true,true);
  auto* grass=Ford::Understory(Ford::Sedge);
  // The curved river grass has stalks and seed heads modelled in 3D.
  auto* ripe=tint(FLinearColor(.69f,.414f,.074f));
  Group* crops[]={Batch(grass,ripe,10400),Batch(grass,tint(FLinearColor(.405f,.26f,.046f)),10400)};
  const auto base=Center(site),front=Radial(site.yaw),side=FVector(-front.Y,front.X,0);
  const auto at=[&](double a,double b){return Ground(base+front*a+side*b);};
  const auto turn=front.Rotation().Quaternion();
  const auto up=FVector(0,0,1);
  for(int row=0;row<16;++row)
   for(int i=0;i<17;++i)
   {
    const auto p=at((i-8)*129.+Rng.FRandRange(-12.f,12.f),-460.+row*102.+(row>=8?98.:0.));
    if(auto* clump=crops[(row/3)%2])
     clump->AddInstance(FTransform(FRotator(0,Rng.FRandRange(0.f,360.f),0),p-up*5.,
                                  FVector(1.86,1.82,Rng.FRandRange(1.14f,1.49f))));
   }
  // Split-rail fences follow the sampled ground. Both ends of the path
  // between the fields are left open and no rail blocks a traveller.
  for(double sign:{-1.,1.})
  {
   FVector prev=FVector::ZeroVector;
   for(int i=0;i<=8;++i)
   {
    const auto foot=at(sign*1230.,i<5?-602.+i*212.:454.+(i-5)*277.);
    Box(boards,foot+up*49.,FVector(14,14,130),turn);
    if(i && i!=5)
     for(double z:{42.,94.}) Rail(boards,prev+up*z,foot+up*z,12.,16.);
    prev=foot;
   }
   for(int i=1;i<=5;++i)
   {
    const auto foot=at(sign*1230.*(1.-i*.18),1285.);
    Box(boards,foot+up*49.,FVector(14,14,130),turn);
    for(double z:{42.,94.}) Rail(boards,prev+up*z,foot+up*z,12.,16.);
    prev=foot;
   }
  }
  if(site.kind==Kind::Windmill) Mill(at(0.,-1170.),front,boards,blocks,cube);

  // Loaded two-wheeled harvest cart. Seat the wheels independently, then
  // pitch the oak drawbars down from the bed to their resting pegs.
  const auto cart=at(925.,-1040.);
  const double height=std::max(Ground(cart-side*101.).Z,Ground(cart+side*101.).Z)+64.;
  const FVector bed(cart.X,cart.Y,height);
  Box(boards,bed,FVector(300,170,18),turn);
  auto* hay=Batch(cube,ripe,10200);
  for(int i=-1;i<=1;++i)
   for(double s:{-1.,1.})
   {
    const FVector bale=bed+front*(i*88.)+side*(s*37.)+up*46.;
    Box(hay,bale,FVector(86,71,70),turn);
    for(double k:{-25.,25.}) Box(boards,bale+front*k,FVector(4,73,72),turn);
   }
  for(double s:{-1.,1.})
  {
   for(int k=0;k<3;++k) Box(boards,bed+side*(87.*s)+up*(21.+k*18.),FVector(299,7,12),turn);
   const auto peg=Ground(bed+side*(69.*s)+front*346.);
   Rail(boards,bed+side*(69.*s),peg+up*6.,10.,13.);
   const auto hub=Ground(cart+side*(101.*s))+up*61.;
   const auto rim=[&](int i)
   {
    const double angle=i*.392699081698724;
    return hub+(front*std::cos(angle)+up*std::sin(angle))*58.;
   };
   for(int i=0;i<16;++i)
   {
    Rail(boards,rim(i),rim(i+1),11.,7.);
    if(i%2==0) Rail(boards,hub,rim(i),6.,5.);
   }
   Rail(boards,bed,hub+side*(s*9.),20.,18.);
  }
 }

 void Cottage(const Site& site,UStaticMesh* cube)
 {
  const auto& model=Borough::Models[Style];
  auto* home=Batch(Ford::Model(UTF8_TO_TCHAR(model.mesh)),nullptr,24500,true,true);
  if(!home) return;
  const auto base=Center(site),front=Radial(site.yaw),side=FVector(-front.Y,front.X,0);
  const FVector up(0,0,1);
  const auto facing=front.Rotation().Quaternion();
  // The stall and house meshes have the same authored front. Interchange
  // can rotate that axis, so use the same reference as the town renderer.
  double axis=-90.;
  if(auto* stall=RavenFair::Prop(TEXT("Produce")))
  {
   const auto back=stall->GetBounds().Origin.GetSafeNormal2D();
   if(!back.IsNearlyZero()) axis=(-back).Rotation().Yaw;
  }
  const FRotator turn(0,front.Rotation().Yaw-axis,0.);
  const auto bounds=home->GetStaticMesh()->GetBounds();
  const FVector pivot=bounds.Origin-up*bounds.BoxExtent.Z;
  // Seat the floor just above the highest point of its footprint. A
  // low masonry plinth fills the downhill edge without tilting the house.
  const double depth=Style==1?575.:Style==2?600.:550.;
  const double width=Style==0?450.:500.;
  double high=base.Z,low=base.Z;
  for(int a=-2;a<=2;++a)
   for(int b=-2;b<=2;++b)
   {
    const double z=Ground(base+front*(depth*a*.5)+side*(width*b*.5)).Z;
    high=std::max(high,z);
    low=std::min(low,z);
   }
  const auto floor=base+up*(high-base.Z+3.);
  home->AddInstance(FTransform(turn,floor-turn.RotateVector(pivot)));
  auto* footing=Batch(cube,Stone,24500,true,true);
  const double lift=high-low+70.;
  Box(footing,floor-up*(lift*.5),FVector(2.*depth+19.,2.*width+19.,lift),facing);
  const auto door=floor+front*(depth+115.);
  Box(footing,door-up*(lift*.5-9.),FVector(215.,281.,lift),facing);
  // Follow the slope back to grade in shallow, capsule-sized treads.
  const double end=Ground(door+front*445.).Z;
  for(int j=0;j<6;++j)
  {
   const auto center=door+front*(134.+j*57.);
   const double top=Mix(door.Z+9.,end+4.,(j+1)/6.);
   const double bottom=Ground(center).Z-45.;
   if(top>bottom)
    Box(footing,FVector(center.X,center.Y,(top+bottom)*.5),FVector(59.,232.,top-bottom),facing);
  }
  for(double sign:{-1.,1.})
   for(int j=0;j<4;++j)
    Scatter(j%2?Ford::Heather:Ford::Meadow,door+side*(sign*(205.+j*84.)),1.1+.09*j);
 }

 void Arcade(const Site& site,UStaticMesh* cube)
 {
  const auto base=Center(site),front=Radial(site.yaw),side=FVector(-front.Y,front.X,0);
  const auto up=FVector(0,0,1);
  const auto turn=front.Rotation().Quaternion();
  auto* masonry=Batch(cube,Stone,20600,true,true);
  // Vary the survival of the outer two spans. The centre arch always
  // clears a standing capsule, with both impost stones at the same height.
  const double spring=base.Z+505.;
  const bool second=Rng.FRand()<.53f;
  for(int j=-2;j<=2;++j)
  {
   const auto foot=Ground(base+side*(510.*j));
   const bool broken=j==-2 || (j==2 && !second);
   const double h=broken?Rng.FRandRange(95.f,301.f):spring-foot.Z;
   Box(masonry,foot+up*13.,FVector(218,210,155),turn);
   Box(masonry,foot+up*(h*.5),FVector(143,129,h),turn);
   Box(masonry,foot+up*(h-16.),FVector(175,173,40),turn);
   Box(masonry,foot+up*(h-46.),FVector(156,149,24),turn);
   for(int m=0;m<3;++m)
    Scatter(m==1?Ford::Fern:Ford::MossRock,foot+front*(114.+m*48.)+side*(m*113.-121.),1.31);
  }
  for(int bay=-2;bay<=1;++bay)
  {
   const auto middle=base+side*((bay+.5)*510.);
   const auto crown=FVector(middle.X,middle.Y,spring);
   const int count=bay==-2 || (bay==1 && !second)?4:19;
   for(int j=0;j<count;++j)
   {
    // The broken eastern half must spring from its surviving left pier.
    const int stone=bay==1?18-j:j;
    const double angle=(stone+.5)*.165346981767884;
    const auto dir=side*std::cos(angle)+up*std::sin(angle);
    const auto q=turn*FQuat(FVector::ForwardVector,angle);
    const double width=(stone==9?172.:stone%2?143.:149.)+3.*(bay+1);
    Box(masonry,crown+dir*251.,FVector(width,stone==9?143.:123.,54.),q);
   }
   if(count==19)
    for(int j=-2;j<=2;++j)
    {
     const double lower=std::sqrt(309.*309.-j*j*10000.);
     const double cap=357.+Rng.FRandRange(-17.f,19.f);
     Box(masonry,crown+side*(j*100.)+up*((cap+lower)*.5),FVector(131.,102.,cap-lower+28.),turn);
    }
  }
  for(int i=0;i<6;++i)
  {
   const auto p=Ground(base+front*(i*146.+103.)-side*1020.);
   Box(masonry,p+up*(150.-i*23.),FVector(155.,147.,409.-i*55.),turn);
   Scatter(Ford::Heather,p+side*148.,1.5);
  }
 }

 void Build(const Plan& layout)
 {
  if(layout.holding.kind!=Kind::Empty)
   if(auto* cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")))
   {
    if(layout.holding.kind==Kind::Abbey) Arcade(layout.holding,cube);
    else if(layout.holding.kind==Kind::Homestead) Cottage(layout.holding,cube);
    else Farm(layout.holding,cube);
   }
  for(int i=0;i<layout.used;++i) Stand(layout.verge[i]);
  Finish();
 }
};
}

namespace Frontier
{
inline void DressCountry(AActor* owner,FIntPoint cell,UMaterialInterface* stone,const Country::Plan& layout)
{
 if(!owner || (!layout.used && layout.holding.kind==Country::Kind::Empty)) return;
 auto* surface=Cast<UProceduralMeshComponent>(owner->GetRootComponent());
 auto* section=surface?surface->GetProcMeshSection(0):nullptr;
 if(!section || section->ProcVertexBuffer.Num()!=(Cells+1)*(Cells+1)) return;
 Country::FCountryMesh scenery(owner,stone,section,cell);
 scenery.Build(layout);
}
}
