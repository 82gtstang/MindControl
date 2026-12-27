"""Build the walk-in Crown hall. All modelling coordinates are pub-local cm.
The door stays at (0,-480), floor at zero. No reference planes or lettering.
The Blender file retains editable groups; prepare_gilded_crown joins for mobile.
"""
import math, sys
from pathlib import Path
from math import sin, cos, pi, tau, sqrt
import bpy
from mathutils import Vector, Matrix

out = Path(sys.argv[sys.argv.index("--")+1]).resolve()
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)

sys.path.insert(0,str(Path(__file__).resolve().parent))
import crown_joinery as crown
from crown_joinery import (rng, lamps, groups, block, beam, turn, rod, path, disc, panel,
                           hanging, lantern, rubble, pointed_window, herald, wheel, bottle,
                           tankard, chair, table, build_mesh, part)
crown.finish_materials()

crown.section="Oak floors and hearthstones"
block((0,480,-7),(1300,1920,11),"Mortar")
for i in range(52):
    y=-480
    while y<1440:
        end=min(1440,y+(120+65*(i%3) if y==-480 else rng.randint(180,315)))
        if 1440-end<55:end=1440
        block((-637.5+i*25,(y+end)/2,-1.1),(24.81,end-y-.24,2.2),"Planks",.28)
        y=end


def frame(p,angle):
    x,y=p
    block((x,y,282),(23,24,564),"Oak",1.2,angle)
    for z in (23,262,319,540):
        block((x,y,z),(25,26,12),"Iron",0,angle)
        for sign in (-1,1):
            a=x+sign*7*cos(angle)+12*sin(angle)
            b=y+sign*7*sin(angle)-12*cos(angle)
            rod((a,b,z),(a+3*sin(angle),b-3*cos(angle),z),1.8,"Brass")
    for h in (12,30,300,532):
        block((x,y,h),(30,30,6),"Walnut",1,angle)


def bay(x,y,width,angle,windows=(True,True),sconce=True):
    def q(u,v,z):
        return (x+u*cos(angle)-v*sin(angle),y+u*sin(angle)+v*cos(angle),z)
    block(q(0,1,281),(width,8,562),"Mortar",0,angle)
    for row in range(18):
        z=15.6+row*31.2
        count=round(width/58)+(row%2)
        for k in range(count):
            u=((k+.5)/count-.5)*width
            if windows[row//9] and abs(u)<45 and (112<z<219 or 390<z<492):continue
            block(q(u,-4+rng.uniform(-1,1),z),(width/count-1.15,11,29.8),
                  rng.choices(["Fieldstone","Shale","Limestone"],[5,4,1])[0],1.55,angle,rubble=True)
    for h in (10,75,282,307,543):
        block(q(0,-12,h),(width,14,13),"Walnut",1,angle)
    for h in (279,542):
        for s in (-1,1):
            beam(q(s*(width/2-4),-24,h-(83 if h<300 else 37)),q(s*(width/2-82),-24,h),16,16,"Oak",1)
    for i,b in enumerate(windows):
        if b:
            pointed_window(*q(0,-14,0)[:2],96+284*i,angle)
    if sconce:
        rod(q(-width/2,-21,233),q(-width/2,-61,233),2.6)
        rod(q(-width/2,-21,212),q(-width/2,-44,233),2)
        lantern(q(-width/2,-58,203))
    frame(q(-width/2,-18,0)[:2],angle)


crown.section="Half timbered side walls"
for s in (-1,1):
    for i in range(7):
        y=-465+(i+.5)*270
        bay(s*629,y,270,-s*pi/2,(not (s==1 and i<2 or s==-1 and i in (3,4,5)),True),
            i not in (0,6) and not (s==1 and i in (1,4,5)))
crown.section="Back and entry walls"
for i in range(5):
    bay((i-2)*250,1419,250,0,(i!=2,i!=2),i not in (0,2,3))
for s in (-1,1):
    for k in range(2):
        bay(s*(253+246*k),-459,246,pi,(True,True),k==1)
    frame((s*145,-437),pi)
block((0,-453,424),(275,18,280),"Walnut")
pointed_window(0,-438,367,pi)
for z in (286,308,543):
    block((0,-429,z),(298,20,15),"Oak",1)
for s in (-1,1):
    beam((s*133,-425,229),(s*76,-425,288),13,14,"Oak",1)

# A continuous ridge runs the length of the new nave.
crown.section="Hammerbeams and roof"
for s in (-1,1):
    block((s*310,480,645),(656,1886,12),"Walnut",rot=Matrix.Rotation(s*math.atan(190/620),3,'Y'))
    for x in (128,336,565):
        block((s*x,480,723-.306*x),(19,1890,21),"Oak",1.2)
for y in (-450,1410):
    for i in range(12):
        block((0,y,562+15*i),(1236-100*i,21,16),"Oak")
    for s in (-1,1):
        beam((0,y,727),(s*612,y,550),18,26,"Walnut",1)
for i in range(8):
    y=-465+270*i
    if i==0:y+=46
    if i==7:y-=58
    for s in (-1,1):
        beam((0,y,728),(s*610,y,539),28,22,"Oak",1.6)
        base=413 if s>0 and y<900 else 531
        beam((s*598,y,base),(s*426,y,586),22,23,"Oak",1.4)
        beam((s*598,y,base+28),(s*486,y,587),11,13,"Planks")
        beam((s*234,y,625),(0,y,524),16,18,"Oak",1)
        block((s*434,y,529),(325,26,26),"Oak",1.4)
        block((s*292,y,576),(23,23,141),"Oak",1)
    block((0,y,529),(630,23,24),"Walnut",1.2)
    block((0,y,602),(21,27,231),"Oak",1)
    for x in (-288,0,288):
        block((x,y,525),(24,31,28),"Iron",1)
        rod((x,y-18,525),(x,y+18,525),4,"Brass")

crown.section="Minstrels gallery"
# Rear landing wraps around the chimney and continues along the stage wall.
block((0,1301,314),(1240,232,24),"Oak",1.4)
block((-539,385,314),(162,1600,24),"Oak",1.4)
for j in range(10):
    block((0,1196.5+j*23,324),(1235,22.6,4),"Planks",.28)
for j in range(7):
    block((-469.5-j*23,385,324),(22.6,1598,4),"Planks",.28)


def newel(x,y,z):
    block((x,y,z+44),(14,14,94),"Walnut",1.1)
    for h in (6,84,94):
        block((x,y,z+h),(18,18,5),"Planks",.65)
    turn((x,y,z+96),[(0,6),(4,7),(9,3),(14,6),(21,.7)],"Brass")


def rail(a,b):
    delta=Vector(b)-Vector(a)
    run=delta.length
    for h,w,d,m in ((313,21,26,"Walnut"),(321,4,28,"Planks"),(336,10,12,"Oak"),(411,10,13,"Oak"),(417,4,15,"Planks")):
        beam((*a,h),(*b,h),d,w,m,1)
    n=max(1,round(run/21))
    for i in range(1,n):
        p=Vector(a)+delta*(i/n)
        turn((*p,341),[(0,4),(6,5),(15,2.6),(21,3.4),(32,5.9),(38,5.8),(47,3),(59,2.5),(66,5)],"Oak",8)
        disc((*p,373),6,3,"Brass",8)


for a,b in ((-458,-310),(-310,-158),(158,283),(283,432)):
    rail((a,1186),(b,1186))
for x in (-458,-310,-158,158,283,432,592):
    newel(x,1186,326)
for x in (-435,-190,190,430):
    frame_base=(x,1200)
    block((*frame_base,148),(23,23,296),"Walnut",1.3)
    for s in (-1,1):
        beam((x,1200,223),(x+s*75,1200,301),14,16,"Oak",1.1)
    for z in (24,226,285):
        block((x,1200,z),(29,29,10),"Oak",.9)
    if abs(x)==190:
        lantern((x,1172,216))
for j in range(11):
    y=-414+j*160
    newel(-458,y,326)
    if j<10:rail((-458,y),(-458,y+160))
    if j%2==0:
        beam((-602,y,238),(-467,y,307),14,18,"Oak",1)
rail((-610,-414),(-458,-414))
for y in (-392,395,1128):
    block((-472,y,150),(21,22,300),"Oak",1)
    for z in (21,252,288):block((-472,y,z),(25,27,9),"Iron",.7)

crown.section="Gallery staircase"
for i in range(20):
    h=(i+1)*16.3
    y=600+30*i
    block((512,y,(h-5)*.5),(154,30,h-5),"Oak")
    block((512,y-1,h-2.5),(160,32,5),"Planks",.8)
    block((512,y-17,h-3.5),(151,1.3,1.8),"Brass")
    for x in (432,592):
        turn((x,y,h),[(0,5),(18,3),(36,5),(49,5),(63,2.8),(83,4)],"Oak",8)
for x in (432,592):
    beam((x,585,92),(x,1185,418),11,11,"Walnut",1)
    beam((x,585,99),(x,1185,425),4,11,"Planks",.65)
    beam((x,585,8),(x,1185,334),11,12,"Oak")
    newel(x,585,0)

# Front-facing trim and heraldry. Work in a local plane with -V towards viewer.
crown.section="Standards"
for x,mat in ((-309,"Sapphire"),(286,"Claret")):
    herald(x,1164,351,0,82,159,mat)
for i,y in enumerate((-270,235,1110)):
    herald(-439,y,355,pi/2,76,148,"Claret" if i%2==0 else "Sapphire")
for i,y in enumerate((84,517,961)):
    herald(564,y,495,-pi/2,78,141,"Sapphire" if i%2==0 else "Claret")

crown.section="Grand inglenook"
# Gallery passage continues behind the tapering chimney.
block((0,1273,150),(299,22,300),"Shale")
block((0,1231,96),(204,24,163),"Mortar")
for i in range(8):
    for s in (-1,1):
        rubble((s*129,1189,12+i*23.5),(56,143,22.5),True)
        block((s*126,1194,91),(47,135,181),"Shale")
for i in range(7):
    rubble(((i-3)*48,1173,7),(47,169,14),True)
    rubble(((i-3)*48,1175,235),(47,135,30),True)
for s in (-1,1):
    for j in range(2):
        rubble((s*132,1189,193+j*18),(54,130,18),True)
    rubble((s*87,1190,199),(38,120,23),True)
for i in range(13):
    u=(i-6)*16
    h=173+32*(1-(u/100)**2)
    block((u,1183,h),(16.6,127,40),"Limestone" if i%3 else "Fieldstone",1.7,
          rot=Matrix.Rotation(math.atan(u*.006),3,'Y'),rubble=True)
block((0,1184,214),(316,122,26),"Shale")
for i in range(18):
    z=262+26*i
    w=max(74,143-i*6.1)
    block((0,1209,z),(w*2-8,133,26),"Shale")
    count=4+i%2
    for k in range(count):
        rubble(((k-(count-1)/2)*w*2/count,1145,z),(w*2/count-1.3,26,24.9),True)
    for s in (-1,1):
        for k in range(3):
            rubble((s*w,1164+k*44,z),(20,43,25))
for s in (-1,1):
    rod((s*87,1111,253),(-s*60,1111,412),5.2,"Silver",6)
    rod((-s*60,1111,412),(-s*82,1111,440),4.6,"Brass")
    rod((-s*83,1111,394),(-s*39,1111,431),4.5,"Gold")
    hanging((s*123,1129,250),32,6)
    hanging((s*145,1143,250),19,5)
herald(0,1101,409,0,99,124,"Sapphire",True)
# Flames render independently above the fuel in M_CrownHearth. Leave
# silhouettes of charred oak and glowing split bark against the hot bed.
crown.surface("Char",(.031,.018,.012),.94)
crown.surface("Cinder",(.73,.043,.003),.79,0.,.79)
for i in range(9):
    x=(i-4)*19
    y=1143+9*sin(i*1.7)
    rod((x-9,y-9,23),(x+9,1201,28),10,"Char",9)
    for j in range(4):
        block((x+7,1135+j*17,24+2*sin(i+j)),(8,13,9),"Coal" if (i+j)%3 else "Cinder",1)
for i in range(3):
    y=1143+i*23
    z=34+3*i
    rod((-81,y-6,z),(82,y+5,z+8),9,"Char",10)
    for j in range(11):
        x=j*14-74
        p=y-15+j
        h=z+j*.73+2*sin(j*7+i)
        rod((x,p,h),(x+7+4*cos(j+i),p+.8,h+1.7*cos(j*3)),.82,"Cinder" if j%3 else "Coal",5)
for x in range(-90,91,18):
    rod((x,1121,14),(x,1121,55),2.6)
for h in (23,43):
    rod((-98,1121,h),(98,1121,h),3)
lamps.extend([((0,1100,89),370,51,(1,.31,.046)),((0,1061,300),145,88,(1,.52,.23))])

crown.section="Velvet theatre"
# The gallery underside is only 302 cm above the floor. Keep the entire
# raised deck forward of it, with a paneled back wall below the rail.
deck=182.88
block((-317,765,(deck-8)/2),(254,600,deck-8),"Walnut",1.6)
for i in range(20):
    block((-317,480+30*i,deck-4),(254,29.7,8),"Planks",.6)
    block((-441,480+30*i,deck+125),(6,29.6,250),"Oak",.6)
for z in (deck+8,deck+121,deck+241):
    block((-437,765,z),(6,600,9),"Walnut",.7)
# Enter from the dining-room wing. The deck itself is the ninth rise.
for i in range(8):
    y=265+25*(i+.5)
    top=deck*(i+1)/9
    block((-310,y,(top-4)/2),(180,25,top-4),"Oak",.5)
    block((-310,y-1,top-2),(180,27,4),"Planks",.6)
    block((-310,y-13,top-4),(180,1,2),"Brass")
# Continuous panelled apron faces the audience. Carry the brass nosing
# around the top rail, leaving the walking surface flush.
for j in range(12):
    yy=490+j*50
    block((-189,yy,deck/2),(4,43,145),"Oak",1)
    block((-186,yy,deck/2),(3,17,17),"Brass",rot=Matrix.Rotation(pi/4,3,'X'))
for z in (11,deck-11):
    block((-188,765,z),(7,600,14),"Oak",.75)
    block((-184,765,z),(1.5,600,2),"Brass")
for side in (-1,1):
    y=765+side*288
    for j in range(5):
        x=-215-51*j
        if side<0 and j!=4:continue
        block((x,y+side*12,deck/2),(44,4,145),"Oak",1)
        block((x,y+side*15,deck/2),(14,3,14),"Brass",rot=Matrix.Rotation(pi/4,3,'Y'))
    front,rear=(-204,-424) if side<0 else (-220,-398)
    for x in (front,rear):
        turn((x,y,deck),[(0,18),(12,18),(18,13),(33,11),(180,10),(197,16),(211,13),(225,20),(244,20)],"Oak",12)
        for z in (20,45,183,209,233):
            disc((x,y,deck+z),16,4,"Brass",12)
    lantern((front+23,y,deck+173))
    rod((front,y,deck+202),(front+23,y,deck+202),2,"Brass")
    beam((front,y,deck+196),(front,y-side*78,deck+267),12,12,"Walnut",1)
    for k in range(3):
        block((-316,y+side*6,deck+242+10*k),(237,28,10),"Oak" if k!=1 else "Brass",1)
# Volumetric gathered wings with braided tiebacks and scalloped pelmet.
for s in (-1,1):
    for x in ((-424,-212) if s<0 else (-394,-228)):
        folds=[]
        for k in range(21):
            t=k/20
            width=113-60*sin(pi*t)**1.7
            row=[]
            for j in range(25):
                u=j/24
                a=tau*u*5
                row.append((x+8*cos(a)+8*sin(t*pi),765+s*(288-width*u),deck+4+238*t+2*sin(a)))
            folds.append(row)
        for k in range(20):
            for j in range(24):
                panel([folds[k][j],folds[k][j+1],folds[k+1][j+1],folds[k+1][j]],"Claret" if j%5==0 else "Velvet")
        path([row[-1] for row in folds],1.6,"Gold")
        for k in (9,10):
            path([(a+2,b,c) for a,b,c in folds[k]],2.2,"Brass")
        _,yy,zz=folds[9][-1]
        tie=x+18 if x==-424 else x+23
        rod((tie,yy,zz),(tie,yy,zz-34),1.7,"Brass")
        turn((tie,yy,zz-50),[(0,5),(11,2),(13,4),(16,2)],"Gold")
block((-220,765,deck+273),(29,616,28),"Oak",1)
for j in range(3):
    edge=[]
    for i in range(33):
        t=i/32
        y=477+192*j+t*192
        x=-199+4*cos(8*tau*t)
        p=(x,y,deck+262-41*sin(pi*t))
        if i:panel([last,top,(x,y,deck+282),p],"Velvet")
        edge.append(p)
        last,top=p,(x,y,deck+282)
    path(edge,1.7,"Gold")
for y in (523,765,1007):
    herald(-424,y,deck+239,pi/2,93,160,"Sapphire" if y==765 else "Claret")
    rod((-441,y,deck+247),(-424,y,deck+244),3,"Brass")
for y in (581,948):
    x=-417 if y==581 else -412
    lantern((x,y,deck+177))
    rod((-441,y,deck+207),(x,y,deck+207),3)
for x,y in ((-302,665),(-326,765),(-326,865)):
    # Leave a clear passage behind the nearer performer's mark.
    def tip(radius,angle):
        return (x+radius*cos(angle),y+radius*sin(angle),deck+.18)
    for s in range(8):
        a=s*tau/8
        panel([tip(8,a-pi/7),tip(40 if not s%2 else 25,a),tip(8,a+pi/7)],"Brass")
    path([tip(43,k*tau/32) for k in range(33)],.51,"Brass")
lamps.append(((-155,765,deck+217),176,180,(1,.60,.30)))

crown.section="Chandeliers"
wheel(0,75,344,95,16)
wheel(-36,615,397,108,16)
wheel(295,885,372,58,12)
for y in (-286,298):
    wheel(398,y,315,51,8)


crown.section="Cellar and fittings"
# Only the service controller places mugs at (476,-318) and (476,-118).
block((488,-228,43),(66,446,86),"Walnut",1.5)
for z,d,h,m in ((7,74,13,"Oak"),(82,72,7,"Planks"),(90,76,10,"Oak"),(94,77,1,"Brass"),(95.5,77,1,"Planks")):
    block((488,-228,z),(d,452,h),m,.28)
rod((433,-444,16),(433,-10,16),2.6,"Brass")
for j in range(7):
    y=-420+j*64
    block((454,y,47),(6,56,56),"Oak",1.6)
    block((450,y,47),(3,45,45),"Walnut",1)
    block((448,y,47),(3,24,24),"Oak",.9,rot=Matrix.Rotation(pi/4,3,'Y'))
    rod((445,y,47),(451,y,47),4,"Gold")
    rod((433,y,16),(454,y,16),2.3,"Brass")
for y in (-441,-15):
    block((556,y,46),(110,13,92),"Oak",.8)
    block((556,y,94),(110,15,4),"Planks",.6)
    hanging((485,y,96),22)
for i in range(3):
    y=-372+i*145
    block((608,y,122),(12,142,244),"Walnut",.8)
    for s in (-1,1):
        block((594,y+s*69,125),(31,8,249),"Oak",1)
    for z in (90,135,180,225):
        block((593,y,z),(34,140,6),"Planks",.7)
        block((575,y,z),(2,139,2),"Brass")
        for k in range(8):
            if rng.random()<.13:continue
            bottle(rng.uniform(585,595),y+15*k-51,z+3,rng.choice(["Claret","Sapphire","Emerald","Honey"]))
for y in (-397,-211,-65):
    hanging((512,y,96),18)

crown.section="Tables and seats"
# Keep the existing gameplay centers and heights. Only the game owns live dice.
table(-400,-245,58,82.43,"Emerald")
table(298,-245,47,80.43,"Planks")
for i in range(4):
    a=i*pi/2
    chair(-400+86*sin(a),-245-86*cos(a),a)
for s in (-1,1):
    chair(298,-245+s*82,pi if s>0 else 0.)
hanging((274,-245,81),13,3)
# All nine chairs face straight toward the apron. The chair's local +Y
# points out over the cushion, so rotating by 90 degrees makes that -X.
for index in range(-4,5):
    chair(-72,765+61*index,pi/2)
for x,y in ((-480,155),(491,280)):
    table(x,y,51,77.43,"Planks")
    for s in (-1,1):
        chair(x,y+s*82,pi if s>0 else 0.)
        tankard(x+18*s,y+23*s,78)
        disc((x-3,y+24*s,78),11,1,"Vellum",16)
    bottle(x-24,y,78,"Emerald")
    hanging((x+18,y,78),17,3)
    lamps.append(((x+18,y,116),26,16,(1,.5,.15)))

# The wall is also furnished outside the central sightline.
for x,y in ((-542,1316),(-563,1230),(-468,1314),(546,58),(546,127)):
    turn((x,y,0),[(0,30),(10,32),(42,35),(74,32),(83,29)],"Oak",14)
    for h,r in ((6,32.5),(23,34.6),(59,34.6),(74,32.5)):
        disc((x,y,h),r,4,"Iron",14)
    disc((x,y,83),28,2,"Planks",14)
    tankard(x,y,85)
for x,y in ((-475,1110),(418,1126),(-460,-58),(516,449)):
    turn((x,y,0),[(0,20),(6,20),(14,10),(19,6),(74,4),(83,10),(91,6),(123,5),(131,10)],"Brass",12)
    for i in (-1,0,1):
        rod((x,y,108),(x+20*i,y,125),2,"Brass")
        rod((x+20*i,y,125),(x+20*i,y,133),2,"Brass")
        hanging((x+20*i,y,133),24-9*abs(i),4)
    lamps.append(((x,y,170),34,27,(1,.48,.19)))
crown.section="Crown poker"
block((0,100,.3),(336,282,.6),"Claret")
for w,h in ((158,128),(164,135)):
    for s in (-1,1):
        block((0,100+s*h,.73),(2*w,1,.2),"Brass")
        block((s*w,100,.73),(1,h*2,.2),"Brass")
table(0,100,108,67.79,"Claret",.616)
for i in range(6):
    a=i*pi/3
    chair(118.4*sin(a),100-94.4*cos(a),a,small=True)
    for k in range(4):
        u=77*sin(a)+5.8*(k-1.5)*cos(a)
        v=100-46*cos(a)+5.8*(k-1.5)*sin(a)
        for j in range(1+(i*3+k*2)%8):
            disc((u,v,68.36+.81*j),2.64,.8,"Brass" if j%2 else "Gold",10)
for j in range(72):
    a=j*tau/72
    block((63*cos(a),100+36*sin(a),68.44),(2.4,.73,.12),"Gold",yaw=a+1)
for s in (-1,1):
    hanging((s*94,115,68.36),9,2.4)

# Keep the fittings separate in the editable scene. The staged mobile hall
# joins them into the existing material slots with the rest of the joinery.
from crown_fittings import beer_tap, prop_barrel
crown.section="Crown ale fonts"
beer_tap(-318, "Claret")
beer_tap(-118, "Emerald")
crown.section="Players' barrel"
prop_barrel(-310,217)

# Calculate UVs before bevels. Align grain with each plank's own long axis.
# UV1 carries a low-frequency pool of amber bounce light for mobile renderers
# that can only evaluate a few dynamic lights per primitive.
built=[build_mesh(label,edge,data) for (label,edge),data in groups.items()]
# Apply once in a batch so the edited scene and mobile mesh share rounded edges.
bpy.ops.object.select_all(action='SELECT')
bpy.context.view_layer.objects.active=built[0]
bpy.ops.object.convert(target='MESH')
counts=sum(len(obj.data.polygons) for obj in bpy.context.scene.objects if obj.type=='MESH')
print("CROWN_GREAT_HALL",len(built),"groups",counts,"polygons",len(lamps),"light pools")
if counts>178000:raise RuntimeError("Pub geometry budget exceeded")
for position,power,radius,tint in lamps:
    light=bpy.data.lights.new("Lamp","POINT")
    light.energy=power
    light.color=tint
    light.shadow_soft_size=radius*.01
    obj=bpy.data.objects.new("Lamp",light)
    obj.location=Vector(position)*.01
    bpy.context.collection.objects.link(obj)
bpy.ops.wm.save_as_mainfile(filepath=str(out/"Gilded_Crown_Props.blend"))
bpy.ops.export_scene.gltf(filepath=str(out/"Gilded_Crown_Props.glb"),export_format="GLB",
                          export_apply=True,export_lights=False,export_yup=True)
