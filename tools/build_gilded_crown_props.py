"""Build the walk-in Crown hall. All modelling coordinates are pub-local cm.
The door stays at (0,-480), floor at zero. No reference planes or lettering.
The Blender file retains editable groups; prepare_gilded_crown joins for mobile.
"""
import math, random, sys
from pathlib import Path
from math import sin, cos, pi, tau, sqrt
from collections import defaultdict
import numpy as np
import bpy
from mathutils import Vector, Matrix

out = Path(sys.argv[sys.argv.index("--")+1]).resolve()
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = random.Random(8951)
mats = {}
lamps = []


def surface(name, rgb, rough=.56, metal=0., emission=0., pattern=None):
    m = bpy.data.materials.new("Hall_"+name)
    m.use_nodes = True
    mats[name] = m
    node = m.node_tree.nodes.get("Principled BSDF")
    node.inputs["Base Color"].default_value = (*rgb,1)
    node.inputs["Roughness"].default_value = rough
    node.inputs["Metallic"].default_value = metal
    if emission:
        node.inputs["Emission Color"].default_value = (*rgb,1)
        node.inputs["Emission Strength"].default_value = emission
    if not pattern:
        return
    # Tiling color maps are carried inside the GLB; no procedural shader dependency.
    n = 512 if pattern=="weave" else 1024
    y,x = np.mgrid[:n,:n]/n
    gen = np.random.default_rng(439+len(name))

    def noise(w,h):
        a = gen.standard_normal((h,w))
        i,j = (x*w).astype(int),(y*h).astype(int)
        u,v = x*w-i,y*h-j
        u,v = u*u*(3-2*u), v*v*(3-2*v)
        return (1-v)*((1-u)*a[j,i]+u*a[j,(i+1)%w])+v*((1-u)*a[(j+1)%h,i]+u*a[(j+1)%h,(i+1)%w])

    f = gen.standard_normal((n,n))
    if pattern=="grain":
        warp = x*60 + .32*noise(4,8)+.42*np.sin(tau*(4*x+y))
        for u,v in ((.21,.35),(.72,.76)):
            d = ((x-u)/.052)**2+((y-v)/.078)**2
            warp += (x-u)*58*np.exp(-d)
        light = 1+.19*noise(22,3)+.12*noise(210,9)+.11*f+.13*np.sin(tau*warp)
        light -= .29*(np.sin(tau*(warp*3+.18*noise(10,6)))>.9)
        light += .19*noise(6,2)
    elif pattern=="rock":
        light = 1+.13*noise(6,8)+.14*noise(17,13)+.1*noise(47,61)+.15*noise(150,127)+f*.12
        light -= .27*(np.abs(noise(7,9)+.06*noise(71,82))<.06)
    else:
        light = 1+.12*f+.085*np.sin(tau*x*152)*np.cos(tau*y*152)+.09*noise(11,14)
    rgba = np.ones((n,n,4),np.float32)
    rgba[:,:,:3] = np.clip(light[...,None]*np.array(rgb),.002,.98)
    image = bpy.data.images.new("Crown_"+name,n,n,alpha=False)
    image.pixels.foreach_set(rgba.ravel())
    image.pack()
    tex = m.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image = image
    m.node_tree.links.new(tex.outputs["Color"],node.inputs["Base Color"])


surface("Oak",(.155,.055,.023),.43,pattern="grain")
surface("Planks",(.265,.114,.047),.46,pattern="grain")
surface("Walnut",(.071,.024,.012),.38,pattern="grain")
surface("Fieldstone",(.235,.183,.145),.9,pattern="rock")
surface("Limestone",(.365,.286,.212),.82,pattern="rock")
surface("Shale",(.119,.098,.094),.87,pattern="rock")
surface("Mortar",(.044,.032,.023),.93)
surface("Iron",(.047,.038,.034),.34,.63)
surface("Brass",(.61,.302,.067),.29,.68)
surface("Gold",(.88,.492,.115),.31,.49,.17)
surface("Silver",(.39,.39,.42),.27,.66)
surface("Velvet",(.33,.014,.028),.81,pattern="weave")
surface("Claret",(.184,.009,.021),.84,pattern="weave")
surface("Sapphire",(.024,.049,.153),.79,pattern="weave")
surface("Leather",(.174,.031,.019),.48,pattern="weave")
surface("Emerald",(.016,.113,.065),.5,pattern="weave")
surface("Vellum",(.79,.611,.35))
surface("Amber",(1.,.32,.048),.28,0.,3.2)
surface("Fire",(1.,.58,.162),.3,0.,8.)
surface("Blaze",(1.,.207,.012),.35,0.,1.8)
surface("Heart",(1.,.57,.086),.3,0.,3.8)
surface("Coal",(.95,.085,.004),.5,0.,2.)
surface("Twilight",(.074,.155,.325),.22,0.,.62)
surface("Dusk",(.028,.054,.112),.25,0.,.57)
surface("Honey",(.56,.185,.036),.23,0.,.73)

# Avoid thousands of bpy operators and draw calls. Each section is built as
# indexed geometry, with a single chamfer pass per edge size, then merged.
groups = defaultdict(lambda: ([],[],[],[],[]))
section = "Hall"
I = Matrix.Identity(3)


def part(pts, fs, material, bevel=0., smooth=False, axis=2):
    vs,faces,ids,norms,grain = groups[section,bevel]
    base = len(vs)
    vs.extend(pts)
    sh = rng.random()
    vec = tuple(axis) if not isinstance(axis,int) else tuple(I[axis])
    for face in fs:
        faces.append(tuple(i+base for i in face))
        ids.append(material)
        norms.append(smooth and len(face)==4)
        grain.append((*vec,sh))


def block(p, size, mat="Oak", edge=0., yaw=0., rot=None, rubble=False):
    a,b,c = (d/2 for d in size)
    r = rot if rot is not None else (Matrix.Rotation(yaw,3,'Z') if yaw else I)
    verts = [Vector(p)+r@Vector((x,y,z)) for z in (-c,c) for x,y in ((-a,-b),(a,-b),(a,b),(-a,b))]
    if rubble:
        for v in verts:
            for k in range(3):
                v[k] += rng.uniform(-.78,.78)
    if rubble and edge and size[1] == 11:
        # Wall stones have inset backs. Chamfer only the visible rim.
        # Clipped profiles keep two storeys of masonry inexpensive on Android.
        for i in (0,1,4,5):
            sign=-1 if i in (0,4) else 1
            step=1 if i<2 else -1
            verts.append(verts[i]+r@Vector((-sign*edge,0,step*edge)))
            verts[i]+=r@Vector((0,edge,0))
        part(verts,[(3,2,1,0),(4,5,6,7),(8,9,11,10),(1,2,6,5),(2,3,7,6),(3,0,4,7),
                    (0,1,9,8),(1,5,11,9),(5,4,10,11),(4,0,8,10)],mat)
        return
    part(verts,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],
         mat,edge,axis=r.col[max(range(3),key=lambda i:size[i])])


def beam(a,b,w,d,mat="Oak",edge=0):
    a,b = Vector(a),Vector(b)
    block((a+b)*.5,(w,d,(a-b).length),mat,edge,rot=(b-a).to_track_quat('Z','Y').to_matrix())


def turn(pos,profile,mat,n=10,scale=1.,rot=None):
    r = rot if rot is not None else I
    pts = [Vector(pos)+r@Vector((radius*cos(tau*i/n),radius*scale*sin(tau*i/n),z))
           for z,radius in profile for i in range(n)]
    faces = [(i*n+j,i*n+(j+1)%n,(i+1)*n+(j+1)%n,(i+1)*n+j)
             for i in range(len(profile)-1) for j in range(n)]
    faces += [tuple(reversed(range(n))),tuple(range(len(pts)-n,len(pts)))]
    part(pts,faces,mat,smooth=True,axis=r.col[2])


def rod(a,b,r,mat="Iron",n=6):
    v = Vector(b)-Vector(a)
    turn(a,[(0,r),(v.length,r)],mat,5 if r<2 else n,rot=v.to_track_quat('Z','Y').to_matrix())


def path(points,r,mat="Brass",n=6):
    for a,b in zip(points,points[1:]):
        rod(a,b,r,mat,n)


def disc(p,rad,h,mat,n=32,scale=1.):
    turn(p,[(0,rad),(h,rad)],mat,n,scale)


def panel(pts,mat):
    # Double-sided in Blender and in the Android hall materials.
    part(pts,[tuple(range(len(pts)))],mat)


def hanging(p,h=18,r=4):
    x,y,z=p
    turn(p,[(0,r*1.6),(2,r*1.85),(4,r*1.45)],"Brass",10)
    turn((x,y,z+4),[(0,r),(h-1,r),(h,r*.8)],"Vellum",10)
    turn((x,y,z+4+h),[(0,.7),(2,r*.61),(4,r*.48),(9,.12)],"Fire",7)


def lantern(p):
    x,y,z=p
    for h,r in ((-18,12),(15,12)):
        turn((x,y,z+h),[(0,r),(2,r+1),(4,r)],"Iron",8)
    turn((x,y,z),[(-14,8),(0,10),(15,8)],"Amber",8)
    turn((x,y,z+19),[(0,12),(8,4),(11,3)],"Iron",8)
    for i in range(4):
        a=tau*i/4+pi/4
        rod((x+10*cos(a),y+10*sin(a),z-16),(x+10*cos(a),y+10*sin(a),z+16),1.25)
    disc((x,y,z-2),11,2,"Brass",8)
    lamps.append(((x,y,z),55,26,(1,.46,.15)))


def rubble(p, size, pale=False):
    block(p,size,rng.choices(["Fieldstone","Shale","Limestone"],[6,1,4] if pale else [6,3,1])[0],
          1.65,rubble=True)


section="Oak floors and hearthstones"
block((0,480,-7),(1300,1920,11),"Mortar")
for i in range(52):
    y=-480
    while y<1440:
        end=min(1440,y+(120+65*(i%3) if y==-480 else rng.randint(180,315)))
        if 1440-end<55:end=1440
        block((-637.5+i*25,(y+end)/2,-1.1),(24.81,end-y-.24,2.2),"Planks",.28)
        y=end


def pointed_window(x,y,base,angle,wide=61,high=103):
    # Local +Y points towards the wall, -Y into the room.
    def q(u,v,z):
        return (x+u*cos(angle)-v*sin(angle),y+u*sin(angle)+v*cos(angle),base+z)
    outline=[(-wide,0),(wide,0)]+[(wide*cos(i*pi/16),high+wide*sin(i*pi/16)) for i in range(17)]
    panel([q(u,0,z) for u,z in outline],"Dusk")
    path([q(u,-3,z) for u,z in outline+[outline[0]]],5,"Oak",8)
    for k in (-1,0,1):
        a=wide*k*.49
        rod(q(a,-4,0),q(a,-4,high+sqrt(wide**2-a*a)),2.8,"Walnut")
    for dz in (16,high):
        rod(q(-wide,-3,dz),q(wide,-3,dz),2.6,"Oak")
    # Individual cool panes contrast with the warm flame light.
    for i in range(-4,5):
        for j in range(8):
            u,z=i*12,13+j*21+(i%2)*10.5
            if z>high+sqrt(wide**2-u*u)-12: continue
            d=[(u-11,z),(u,z-9.7),(u+11,z),(u,z+9.7)]
            panel([q(a,-.8,b) for a,b in d],rng.choice(["Twilight","Dusk","Twilight","Honey" if abs(i)==4 else "Dusk"]))
    block(q(0,-2,-5),(2*wide+23,22,9),"Planks",1.2,angle)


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


section="Half timbered side walls"
for s in (-1,1):
    for i in range(7):
        y=-465+(i+.5)*270
        bay(s*629,y,270,-s*pi/2,(not (s==1 and i<2 or s==-1 and i in (3,4,5)),True),
            i not in (0,6) and not (s==1 and i in (1,4,5)))
section="Back and entry walls"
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
section="Hammerbeams and roof"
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

section="Minstrels gallery"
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

section="Gallery staircase"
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
def herald(x,y,z,a,wide,drop,mat,shield=False):
    def q(u,v,h):
        return (x+cos(a)*u-sin(a)*v,y+sin(a)*u+cos(a)*v,z+h)
    w=wide*.5
    edge=[(-w,0),(0,w*.32 if shield else 0),(w,0),(w*.86,-.70*drop),(0,-drop),(-w*.86,-.70*drop)]
    if shield:
        panel([q(u,0,h) for u,h in edge],mat)
        path([q(u,-1,h) for u,h in edge+[edge[0]]],3,"Gold")
    else:
        rod(q(-w-10,0,5),q(w+10,0,5),2.8,"Brass")
        hem=[]
        for j in range(17):
            t=j/16
            u=w*(2*t-1)
            v=2.8*cos(t*tau*3)
            h=-(1-.28*abs(2*t-1))*drop
            hem.append(q(.93*u,v-1,h))
            if j:
                panel([up,q(u,v,3),q(.93*u,v,h),low],mat)
            up,low=q(u,v,3),q(.93*u,v,h)
        path([q(-w,1,3)]+hem+[q(w,1,3)],1.8,"Gold")
        for i in (-1,0,1):
            rod(q(i*w*.72,-2,0),q(i*w*.72,-2,9),2.5,"Gold")
    # Applied, cut-metal lilies with an elongated central petal.
    def badge(vertices):
        panel([q(w*t,-5,-.406*drop+w*h) for t,h in vertices],"Gold")
    badge([(0,.8),(.19,.44),(.055,-.12),(.09,-.42),(0,-.68),(-.09,-.42),(-.055,-.12),(-.19,.44)])
    for s in (-1,1):
        badge([(s*u,h) for u,h in ((.08,-.15),(.21,.17),(.36,.31),(.55,.28),(.65,.11),(.52,-.1),(.48,.07),(.35,.085),(.24,-.025),(.19,-.2))])
        badge([(s*u,h) for u,h in ((.08,-.28),(.19,-.28),(.34,-.43),(.18,-.4))])
    rod(q(-.27*w,-6,-drop*.406-w*.22),q(.27*w,-6,-drop*.406-w*.22),w*.056,"Gold")


section="Standards"
for x,mat in ((-309,"Sapphire"),(286,"Claret")):
    herald(x,1164,351,0,82,159,mat)
for i,y in enumerate((-270,235,1110)):
    herald(-439,y,355,pi/2,76,148,"Claret" if i%2==0 else "Sapphire")
for i,y in enumerate((84,517,961)):
    herald(564,y,495,-pi/2,78,141,"Sapphire" if i%2==0 else "Claret")

section="Grand inglenook"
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
for i in range(11):
    x=(i-5)*15
    rod((x-22,1130,20),(x+18,1196,32),10,"Walnut",8)
    block((x,1144,24),(14,34,12),"Coal",1)
    h=rng.uniform(36,107)
    for j,m in enumerate(("Blaze","Heart")):
        xx=x+rng.uniform(-8,8)
        hh=h*(1 if not j else rng.uniform(.35,.82))
        pts=[]
        for k,(t,r) in enumerate(((0,12),(.34,18),(.69,7),(1,.4))):
            dx=sin(i*4.7+k*1.7+j)*t*16
            pts.extend((xx+dx+r*cos(a*tau/7),1169-24*j+cos(i*4.7+k)*t*9+r*sin(a*tau/7),30+t*hh) for a in range(7))
        part(pts,[(k*7+a,k*7+(a+1)%7,k*7+(a+1)%7+7,k*7+a+7) for k in range(3) for a in range(7)],m,0,True)
for x in range(-90,91,18):
    rod((x,1121,14),(x,1121,55),2.6)
for h in (23,43):
    rod((-98,1121,h),(98,1121,h),3)
lamps.extend([((0,1100,89),370,51,(1,.31,.046)),((0,1061,300),145,88,(1,.52,.23))])

section="Velvet theatre"
block((-445,765,20),(330,600,40),"Walnut",1.6)
for i in range(20):
    block((-445,480+30*i,44),(330,29.7,8),"Planks",.6)
for i in range(3):
    x=-205-30*i
    top=12*(i+1)
    block((x,765,(top-4)/2),(30,430,top-4),"Oak",.5)
    block((x+1,765,top-2),(32,430,4),"Planks",.6)
    block((x+15.7,765,top-4),(1,430,2),"Brass")
for side in (-1,1):
    y=765+side*288
    for j in range(6):
        x=-304-54*j
        block((x,y+side*12,21),(47,4,28),"Oak",1)
        block((x,y+side*15,21),(14,3,14),"Brass",rot=Matrix.Rotation(pi/4,3,'Y'))
    for x in (-310,-498):
        turn((x,y,48),[(0,18),(12,18),(18,13),(33,11),(180,10),(197,16),(211,13),(225,20),(244,20)],"Oak",12)
        for z in (68,93,231,257,281):
            disc((x,y,z),16,4,"Brass",12)
    lantern((-288,y,221))
    beam((-310,y,244),(-310,y-side*78,315),12,12,"Walnut",1)
    for k in range(3):
        block((-416,y+side*6,290+10*k),(237,28,10),"Oak" if k!=1 else "Brass",1)
# Volumetric gathered wings with braided tiebacks and scalloped pelmet.
for x in (-493,-318):
    for s in (-1,1):
        folds=[]
        for k in range(21):
            t=k/20
            width=113-60*sin(pi*t)**1.7
            row=[]
            for j in range(25):
                u=j/24
                a=tau*u*5
                row.append((x+8*cos(a)+8*sin(t*pi),765+s*(288-width*u),52+238*t+2*sin(a)))
            folds.append(row)
        for k in range(20):
            for j in range(24):
                panel([folds[k][j],folds[k][j+1],folds[k+1][j+1],folds[k+1][j]],"Claret" if j%5==0 else "Velvet")
        path([row[-1] for row in folds],1.6,"Gold")
        for k in (9,10):
            path([(a+2,b,c) for a,b,c in folds[k]],2.2,"Brass")
        _,yy,zz=folds[9][-1]
        rod((x+23,yy,zz),(x+23,yy,zz-34),1.7,"Brass")
        turn((x+23,yy,zz-50),[(0,5),(11,2),(13,4),(16,2)],"Gold")
block((-310,765,321),(29,616,28),"Oak",1)
for j in range(3):
    edge=[]
    for i in range(33):
        t=i/32
        y=477+192*j+t*192
        x=-289+4*cos(8*tau*t)
        p=(x,y,310-41*sin(pi*t))
        if i:panel([last,top,(x,y,330),p],"Velvet")
        edge.append(p)
        last,top=p,(x,y,330)
    path(edge,1.7,"Gold")
for y in (523,765,1007):
    herald(-546,y,287,pi/2,93,160,"Sapphire" if y==765 else "Claret")
    rod((-615,y,295),(-546,y,292),3,"Brass")
for y in (581,948):
    lantern((-529,y,225))
    rod((-606,y,255),(-529,y,255),3)
for y in (555,765,975):
    # Compass inlay on the dancing surface.
    for s in range(8):
        a=s*tau/8
        def tip(radius,angle):
            return (-396+radius*cos(angle),y+radius*sin(angle),48.18)
        panel([tip(8,a-pi/7),tip(40 if not s%2 else 25,a),tip(8,a+pi/7)],"Brass")
    path([tip(43,k*tau/32) for k in range(33)],.51,"Brass")
lamps.append(((-195,765,265),176,180,(1,.60,.30)))

section="Chandeliers"
def wheel(x,y,z,r,num):
    def ring(radius,h,thick,material):
        path([(x+cos(tau*j/36)*radius,y+sin(tau*j/36)*radius,z+h) for j in range(37)],thick,material,6)
    ring(r,0,4,"Iron")
    ring(r,11,4,"Iron")
    ring(r*.99,5,1.5,"Brass")
    for i in range(num):
        a=i*tau/num
        u=x+r*cos(a)
        v=y+r*sin(a)
        rod((u,v,z-1),(u,v,z+14),3)
        if not i%2:
            rod((x,y,z),(u,v,z),2.3)
        if i%(num//4)==0:
            aa,bb=Vector((u,v,z+5)),Vector((x,y,z+123))
            rod(aa,bb,1.2)
            for j in range(13):
                disc(aa.lerp(bb,j/13),2.1,4,"Brass",6)
        hanging((u,v,z+12),rng.uniform(10,21),4.6)
    turn((x,y,z-17),[(0,2),(9,8),(23,9),(26,5)],"Brass")
    rod((x,y,z+120),(x,y,530),3)
    if x==398:beam((x,y-180,526),(x,y+180,526),12,12,"Oak")
    lamps.append(((x,y,z-25),545,110,(1,.61,.30)))


wheel(0,75,344,95,16)
wheel(-117,615,376,108,16)
wheel(295,885,372,58,12)
for y in (-286,298):
    wheel(398,y,315,51,8)


section="Cellar and fittings"
def bottle(x,y,z,m):
    turn((x,y,z),[(0,4.1),(1,4.8),(16,4.8),(21,1.9),(27,1.9),(28,2.3)],m,8)
    disc((x,y,z+28),1.7,2.6,"Planks",7)
    if rng.random()<.58:disc((x,y,z+6),4.9,6,"Vellum",8)


def tankard(x,y,z):
    turn((x,y,z),[(0,5.6),(2,6.2),(15,5.2),(16,5.4)],"Oak",10)
    for h in (1,12):disc((x,y,z+h),6.3,1.5,"Brass",10)
    disc((x,y,z+16),5.6,1.4,"Vellum",10)
    path([(x+5,y,z+3),(x+9,y,z+3),(x+9,y,z+13),(x+5,y,z+13)],1.1)


# The two unobstructed pickup spots are (468,-318) and (468,-118).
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
    tankard(482,y,96)
for y in (-397,-211,-65):
    hanging((512,y,96),18)

section="Tables and seats"
def chair(x,y,a,z=0,small=False):
    def p(u,v,h):
        return (x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a),z+h)
    top=39 if small else 46
    for s in (-1,1):
        for t in (-1,1):
            turn(p(s*16,t*16,0),[(0,3.3),(6,3),(21,1.9),(27,3.6),(top-6,3.5)],"Walnut",8)
        block(p(s*19,-18,top+16),(5,5,62),"Oak",.9,a)
        disc(p(s*19,-18,top+47),3.5,4,"Brass",8)
        block(p(0,s*16,top-11),(35,4,7),"Walnut",.65,a)
    block(p(0,0,top-7),(43,42,6),"Oak",1.4,a)
    block(p(0,0,top-2),(41,40,5),"Leather",1.6,a)
    block(p(0,-19,top+25),(38,5,42),"Oak",1.6,a)
    block(p(0,-16,top+25),(33,6,37),"Leather",1.55,a)
    for s in (-1,1):
        for h in (11,22,33,41):
            rod(p(14*s,-14,top+h),p(14*s,-11,top+h),1.15,"Brass",6)
    block(p(0,-19,top+46),(40,7,7),"Planks",.9,a)


def table(x,y,r,z,m,scale=1.):
    turn((x,y,0),[(0,31),(6,31),(10,22),(14,16),(20,12),(33,18),(47,13),(z-14,19),(z-10,35)],"Walnut",12)
    for h,w in ((8,27),(32,18.5),(z-14,20)):
        disc((x,y,h),w,2,"Brass",12)
    turn((x,y,z-12),[(0,r-6),(2,r-2),(4,r),(9,r),(11,r-2),(12,r-4)],"Oak",48,scale)
    disc((x,y,z-4),r+.25,1.3,"Brass",48,scale)
    disc((x,y,z),r-6,.23,"Gold",48,scale)
    disc((x,y,z+.22),r-7,.35,m,48,scale)
    for j in range(16):
        a=tau*j/16
        disc((x+(r-5)*cos(a),y+(r-5)*scale*sin(a),z),.78,.6,"Gold",6)


# Keep the existing gameplay centers and heights. Only the game owns live dice.
table(-400,-245,58,82.43,"Emerald")
table(298,-245,47,80.43,"Planks")
for i in range(4):
    a=i*pi/2
    chair(-400+86*sin(a),-245-86*cos(a),a)
for s in (-1,1):
    chair(298,-245+s*82,pi if s>0 else 0.)
hanging((274,-245,81),13,3)
for x,y in ((-480,155),(491,280),(283,898)):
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
section="Crown poker"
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

# Calculate UVs before bevels. Align grain with each plank's own long axis.
# UV1 carries a low-frequency pool of amber bounce light for mobile renderers
# that can only evaluate a few dynamic lights per primitive.
def build_mesh(label,edge,data):
    vs,faces,ids,norms,grain=data
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata([v*.01 if isinstance(v,Vector) else Vector(v)*.01 for v in vs],[],faces)
    mesh.update()
    obj=bpy.data.objects.new(label,mesh)
    bpy.context.collection.objects.link(obj)
    slots={name:i for i,name in enumerate(dict.fromkeys(ids))}
    for name in slots:mesh.materials.append(mats[name])
    mesh.polygons.foreach_set('material_index',np.array([slots[i] for i in ids],dtype=np.int32))
    mesh.polygons.foreach_set('use_smooth',np.array(norms,dtype=bool))
    uv=mesh.uv_layers.new(name="Grain")
    indices=np.empty(len(mesh.loops),np.int32)
    mesh.loops.foreach_get("vertex_index",indices)
    points=np.array(vs,dtype=np.float32)
    normal=np.empty(len(faces)*3,np.float32)
    mesh.polygons.foreach_get("normal",normal)
    normal=normal.reshape(-1,3)
    g=np.array(grain,dtype=np.float32)
    u=np.cross(g[:,:3],normal)
    bad=np.linalg.norm(u,axis=1)<.1
    u[bad]=np.cross(normal[bad],np.array([.39,.59,.72]))
    u/=np.maximum(.001,np.linalg.norm(u,axis=1)[:,None])
    v=np.cross(normal,u)
    repeat=np.array([len(i) for i in faces])
    coords=points[indices]
    col=np.sum(coords*np.repeat(u,repeat,axis=0),axis=1)/99+np.repeat(g[:,3],repeat)
    row=np.sum(coords*np.repeat(v,repeat,axis=0),axis=1)/175+np.repeat(g[:,3],repeat)
    uv.data.foreach_set("uv",np.stack([col,row],axis=1).astype(np.float32).ravel())
    bounce=np.full(len(points),.135,np.float32)
    for source,power,sz,tint in lamps:
        d2=np.sum((points-np.array(source,dtype=np.float32))**2,axis=1)
        bounce+=power*11/(d2+sz*sz+370)
    lumen=mesh.uv_layers.new(name="Candlelight")
    lumen.data.foreach_set("uv",np.stack([np.minimum(bounce[indices],1.75),np.full(len(indices),.5)],axis=1).astype(np.float32).ravel())
    mesh.uv_layers.active_index=0
    if edge:
        mod=obj.modifiers.new("Planed edges","BEVEL")
        mod.width=edge*.01
        mod.segments=1
        mod.limit_method="ANGLE"
        mod.angle_limit=.4
        mod.use_clamp_overlap=False
        mod.harden_normals=True
    return obj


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
