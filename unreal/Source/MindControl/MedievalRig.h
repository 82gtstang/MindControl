#pragma once

namespace FleetPlan
{
// The vertical cloths follow the heraldry. Each row gives the half-width
// of the central charge and both edges of its flanking petal or finial.
// All three outlines share the sail surface, including the leeward side.
struct Embroidery { double centre,inner,outer; };
inline constexpr Embroidery Lily[]={
 {.12,.28,.42},{.06,.22,.39},{.008,.20,.34},{.074,.21,.36},{.135,.24,.37},
 {.161,.26,.38},{.145,.28,.35},{.108,.30,.31},{.078,.207,.431},{.063,.14,.494},
 {.049,.103,.478},{.044,.08,.394},{.05,.068,.223},{.064,.085,.16},{.084,.10,.245},
 {.081,.095,.23},{.107,.13,.202},{.133,.187,.28},{.097,.306,.319},{.01,.28,.37},
 {.05,.24,.43},{.10,.27,.46},{.14,.32,.49}
};
inline constexpr Embroidery Crown[]={
 {.20,.28,.49},{.11,.32,.49},{.012,.32,.49},{.072,.32,.49},{.053,.20,.48},
 {.053,.20,.49},{.050,.29,.47},{.12,.53,.54},{.155,.43,.561},{.114,.40,.508},
 {.094,.34,.468},{.182,.281,.452},{.298,.31,.432},{.246,.285,.416},{.17,.24,.404},
 {.12,.28,.39},{.17,.24,.376},{.18,.24,.391},{.20,.27,.416},{.19,.28,.416},
 {.19,.28,.42},{.20,.29,.43},{.19,.31,.46}
};
inline Embroidery Tracery(int motif,int row)
{
 if(motif==0) return Lily[row];
 if(motif==1) return Crown[row];
 const double f=std::abs(row-11.)/11.;
 if(motif==2) // Cross pattée
  return {.097+.25*f*f,.405,.71};
 // A saltire with a gold centre on the second war cog.
 return {.045,.069+.57*f,.292+.49*f};
}

// Embroider the flagship's skull and crossed bones directly into the curved
// cloth. Each row specifies the drop and six seams in thousandths of the
// half-sail. The mask gives the ivory inlay between each pair of seams.
// Mirroring the panels also reverses their winding, with no overlaid decal.
template<class Sail,class Emit>
void BlackFlag(Sail sail,Emit face)
{
 struct Band { int drop,seam[6];const char* ink; };
 constexpr Band pattern[]={
  {   0,{ 45,110,210,320,466,628},"......"},
  {  26,{ 40, 83,150,230,430,600},"......"},
  {  86,{ 22, 45, 67, 93,327,565},"####.."},
  { 105,{ 30, 78,136,191,382,594},"####.."},
  { 148,{ 34,104,188,276,442,627},"####.."},
  { 211,{ 38,175,243,339,493,670},"####.."},
  { 261,{ 39,218,261,365,508,652},"##.#.."},
  { 290,{ 33,140,294,377,527,680},"##.#.."},
  { 322,{ 22, 66,300,376,517,655},"##.#.."},
  { 357,{ 14, 68,284,359,514,651},".#.#.."},
  { 392,{ 43, 99,245,327,504,666},".#.#.."},
  { 408,{ 55,144,201,347,518,670},".###.."},
  { 434,{ 66,142,234,344,511,672},"####.."},
  { 462,{ 48,137,222,313,475,651},"####.."},
  { 475,{ 44, 92,154,240,243,630},"#####."},
  { 501,{ 42, 63,124,146,204,528},"#.#.#."},
  { 554,{ 39, 62,121,145,199,501},"......"},
  { 574,{ 63,142,254,451,526,673},"....#."},
  { 588,{ 75,158,287,421,556,651},"....#."},
  { 616,{ 66,151,258,342,565,574},"....##"},
  { 630,{ 49,116,204,294,507,630},"....##"},
  { 664,{ 39, 83,132,178,406,626},"....##"},
  { 684,{ 23, 44, 81,109,342,526},"....#."},
  { 716,{  2,  4,  6,  8,227,466},"#####."},
  { 742,{ 12, 32, 54, 76,123,433},"#####."},
  { 769,{  2,  4,  6,  8,225,460},"....#."},
  { 803,{ 25, 48, 88,119,338,522},"....##"},
  { 823,{ 38, 80,131,184,405,622},"....##"},
  { 856,{ 60,118,202,294,507,626},"....##"},
  { 871,{ 65,152,261,354,574,583},"....#."},
  { 902,{ 68,158,281,424,557,653},"....#."},
  { 917,{ 73,140,255,449,519,662},"......"},
  { 974,{ 47,110,210,356,516,677},"......"},
  {1000,{ 47,110,210,356,516,677},"......"}
 };
 constexpr int rows=int(sizeof(pattern)/sizeof(*pattern))-1;
 constexpr V ivory{.98,.89,.69};
 for(double side:{-1.,1.})
 {
  V edge[2][10];
  for(int j=0;j<=rows;++j)
  {
   const Band& b=pattern[j];
   auto& below=edge[j%2];
   for(int i=0;i<10;++i)
   {
    const double u=i==0?0.:i<7?b.seam[i-1]*.001:i==7?.84:i==8?.96:1.;
    // Counter the rising foot of the square sail under the coat of arms.
    const double v=b.drop*.001;
    const double f=j>1 && j<rows-1?v/(1.+u*u*.10):v;
    below[i]=sail(side*u,f);
   }
   if(!j)continue;
   const auto& above=edge[1-j%2];
   for(int i=0;i<9;++i)
   {
    const int left=side>0?i:i+1,right=side>0?i+1:i;
    V color=i<6 && pattern[j-1].ink[i]=='#'?ivory:BlackSail;
    if(i==7)color=Crimson*.67;
    if(i==8 || j==1 || j==rows)color=Gilt;
    face(above[left],below[left],below[right],above[right],color*(i%2?.96:1.),Cloth);
   }
  }
 }
}

template<class Emit,class Rod,class Rail>
void Rig(int number,Emit face,Rod rod,Rail rail)
{
 const bool carrack=Carrack(number),war=number==2 || number==3;
 const V dye=Pennants[number];
 constexpr V gold{.99,.61,.095},scarlet{.61,.024,.018},flax{.53,.33,.145};
 constexpr int charges[]={0,1,2,3,0,1,1,0,1};
 const int charge=charges[number];
 const double centre=carrack?-50.:0.;
 const double high=carrack?1370.:war?1400.:1260.+16.*number;
 const V beak{1160.,0.,509.};
 const auto cord=[&](V a,V b,double r=3.){ rod(a,b,r,Pitch,3); };

 // A striped wind streamer, with separate tapering tails beyond the fork.
 const auto streamer=[&](V pivot,double length,double depth)
 {
  const auto cut=[&](int i,double h)
  {
   const double t=i/15.;
   return pivot+V{-t*length,.094*length*std::sin(8.*t),
     depth*(-h*(1.-.53*t)-.25*t+.095*std::sin(10.*t))};
  };
  for(int i=0;i<15;++i)
  {
   const double a=i<=9?.5:.5-.078*(i-9),b=i<9?.5:.5-.078*(i-8);
   const V field=i==2 || i==9?gold:dye;
   face(cut(i,0.),cut(i,a),cut(i+1,b),cut(i+1,0.),field,Cloth);
   face(cut(i,1.-a),cut(i,1.),cut(i+1,1.),cut(i+1,1.-b),i<3?field:number==0?Crimson:gold,Cloth);
  }
 };

 const auto mast=[&](double x,double top,double width,double foot,bool main)
 {
  const double size=main?1.:.75;
  const V crown{x,0,top+98.*size},peak{x,0,top+338.*size};
  rod({x,0,Deck},peak,27.*size,Oak,10,.31);
  rod({x,0,Deck},{x,0,Deck+65.},33.*size,Pitch,8);
  rod(peak,peak+Up*29.,15.,Gilt,6,.09);
  streamer(peak,main?480.:280.,main?119.:79.);

  // The projecting timber fighting top sits above the yard. Gilt bands
  // frame its painted bulwark and braces carry it back to the mast.
  const auto rim=[&](int i,double radius,double rise)
  {
   const double t=6.283185307179586*i/12.;
   return crown+V{radius*std::cos(t),radius*std::sin(t),rise}*size;
  };
  for(int i=0;i<12;++i)
  {
   const auto stave=[&](double r0,double z0,double r1,double z1,V tint)
   {
    face(rim(i,r0,z0),rim(i+1,r0,z0),rim(i+1,r1,z1),rim(i,r1,z1),tint,Hardware);
   };
   face(crown,rim(i,82,0),rim(i+1,82,0),rim(i+1,82,0),Oak,Timber);
   stave(82,0,84,11,Gilt);
   stave(84,11,94,72,i%2?dye:Oak);
   stave(94,72,94,81,gold);
   if(war && i%2==0) stave(94,81,94,111,dye);
   if(i%2==0) rod(crown-Up*(62.*size),rim(i,78,0),6.,Oak,3);
  }

  const double drop=top-foot;
  const auto sail=[&](double u,double v)
  {
   const double arch=1.-u*u;
   const double belly=drop*v*(1.-v)*(.48+.46*arch);
   const double pleats=4.*std::sin(31.416*u)*v*(1.-v);
   return V{x+27.*size+belly+pleats+34.*v*arch,
    u*width*(1.+.13*v-.21*v*(1.-v)),top-v*drop+arch*(v*83.-6.)*size};
  };
  const V axle{x+27.*size,0,top};
  rod(axle-Across*(width+35.),axle+Across*(width+35.),14.*size,Oak,8);
  for(int i=-8;i<=8;++i)
  {
   const V knot=axle+Across*(width*i/8.);
   rod(knot-Across*4.,knot+Across*4.,17.*size,i%4?flax:Gilt,5);
  }
  if(main && number==0)
   BlackFlag(sail,face);
  else if(main)
  {
   // Twelve cloths per side bend around the embroidered figure.
   constexpr int rows=22,panels=12;
   V grid[rows+1][panels+1];
   for(double side:{-1.,1.})
   {
    for(int j=0;j<=rows;++j)
    {
     const auto w=Tracery(charge,j);
     const double cuts[]={0.,w.centre*.5,w.centre,w.inner,w.outer,
       .75*w.outer+.20,.5*w.outer+.4,.25*w.outer+.60,.80,.856,.91,.973,1.};
     for(int i=0;i<=panels;++i) grid[j][i]=sail(side*cuts[i],j/double(rows));
    }
    for(int j=0;j<rows;++j)
    for(int i=0;i<panels;++i)
    {
     V paint=dye;
     if(charge==0)
     {
      if((i<2 && j>=2 && j<19) || (i==3 && j>=7 && j<18) || (i<=3 && j==14)) paint=gold;
      if(i==3 && j==13) paint=dye;
     }
     if(charge==1)
     {
      const bool jewel=j==14 || j==15;
      if((i<2 && j>=2 && j<19) || (i==3 && j>=7 && j<19) ||
         (i==2 && (j==4 || (j>=12 && j<19 && !jewel)))) paint=gold;
      if(jewel && i==2) paint=scarlet;
     }
     if(charge==2)
     {
      paint=Linen;
      if((i<=1 && j>=2 && j<20) || (j>=9 && j<13 && i<=3)) paint=scarlet;
      if(i==0 && j>=10 && j<12) paint=gold;
     }
     if(charge==3)
     {
      if(i==3 || (j>=9 && j<=12 && i<=2)) paint=Linen;
      if(i==0 && j>=10 && j<12) paint=gold;
     }
     if(i>=8) paint=i==8?gold:i==11?dye:((j/2)%2?dye:Linen);
     if(j==0 || j==21) paint=i%2?gold:dye;
     if(j==1 || j==20) paint=gold;
     const int l=side>0?i:i+1,r=side>0?i+1:i;
     face(grid[j][l],grid[j+1][l],grid[j+1][r],grid[j][r],paint*(i%2?.93:1.),Cloth);
    }
   }
  }
  else
  {
   // A shorter forecourse with the alternating colours of its home port.
   for(int i=0;i<16;++i)
   for(int j=0;j<12;++j)
   {
    const double u=i/8.-1.,v=j/12.;
    const int stripe=number==4?(i/4+j/3):number==5?j/2:i/2;
    const V paint=j==0 || j==11?gold:number==0?(i<2 || i>=14?Crimson:dye):stripe%2?dye:Linen;
    face(sail(u,v),sail(u,v+1./12.),sail(u+.125,v+1./12.),sail(u+.125,v),paint,Cloth);
   }
  }

  for(double side:{-1.,1.})
  {
   const V yard=axle+Across*(side*(width+18.));
   const V clew=sail(side,1.);
   cord(yard,peak-Up*(109.*size),4.);
   cord(yard,rail(x-345.,side));
   cord(clew,rail(x-271.,side),4.);
   cord(clew,rail(x+84.,side));
   // The standing rigging stays abaft each course. Ratlines follow the
   // two outer shrouds even where the rail sweeps towards the prow.
   // Tie off on the solid waist between the two gun ports.
   const V aft=rail(main?-119.:306.,side),front=rail(x-14.,side);
   const V head=crown+Across*(side*67.*size);
   for(int k=0;k<3;++k)
   {
    const V eye=aft+(front-aft)*(k*.5);
    const V splice=eye+(head-eye)*.043;
    cord(splice,head,4.);
    rod(splice-Across*5.,splice+Across*5.,10.,Oak,6);
    for(double offset:{-6.,6.})
     rod(eye+Along*offset,splice+Along*offset,2.,flax,3);
   }
   for(int k=1;k<17;++k)
   {
    const double f=k/19.;
    cord(aft+(head-aft)*f,front+(head-front)*f,2.);
   }
   cord(rail(x-390.,side),crown+Up*105.,4.);
  }
  return crown+Up*(107.*size);
 };
 const V truck=mast(centre,high,carrack?530.:war?597.:552.,462.,true);
 if(carrack)
 {
  const V fore=mast(420.,1040.,338.,518.,false);
  cord(truck,fore,5.);
  cord(fore,beak,4.);
  // A single raked lateen yard crosses the short mizzen. Keep the sheet
  // over the aftercastle, away from the player's helm and chase camera.
  const V mizzen{-821.,0.,1190.},tack{-273.,0.,597.},head{-1004.,0.,1066.},clew{-932.,0.,557.};
  rod({mizzen.x,0,421.},mizzen,19.,Oak,8,.38);
  rod(tack,head,10.,Oak,6,.66);
  cord(mizzen,truck,4.);
  cord(mizzen,tack);
  cord(tack,rail(-299.,-1.));
  streamer(mizzen,257.,69.);
  const auto lateen=[&](int i,int j)
  {
   const double a=i/10.,b=j/10.,c=1.-a-b;
   return tack*a+head*b+clew*c+Across*(a*b*c*2150.);
  };
  for(int i=0;i<10;++i)
   for(int j=0;j<10-i;++j)
   {
    const V edge=lateen(i,j+1);
    const V ink=i==0 || j==0?dye:i==1 || j==1?gold:number==0?Crimson*.75:Linen;
    face(lateen(i,j),lateen(i+1,j),i+j<9?lateen(i+1,j+1):edge,edge,ink,Cloth);
   }
 }
 else cord(truck,beak,5.);
}
}
