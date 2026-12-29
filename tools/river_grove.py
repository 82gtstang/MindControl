"""Single-draw river plants for raven_grove.py. Units are metres."""
from math import cos, sin, tau
from random import Random
from mathutils import Vector
from river_wood import Wood, grow_oak
import bpy
import numpy as np


def paint_atlas():
    # Bark, six cut-out sprays and solid colour ramps for curled grass blades.
    size=256
    pixels=np.ones((size*4,size*4,4),np.float32)
    pixels[:,:,:3]=(.095,.226,.038)
    x,y=np.meshgrid(np.linspace(-.56,.56,size),np.linspace(-.06,1.06,size))
    rng=Random(616)
    u=rng.uniform
    noise=np.random.default_rng(718).standard_normal(x.shape)
    def tile(i):
        a,b=i%4*size,i//4*size
        return pixels[b:b+size,a:a+size]
    grain=26*x+.43*np.sin(9*y+11*x)+.53*np.sin(18*x-6*y)+.12*np.cos(23*y+31*x)
    ridges=np.abs(np.cos(grain*3.14))**.7
    tile(0)[:,:,:3]=(.24+.85*ridges+.22*np.sin(74*x)+.13*noise)[...,None]*(.124,.078,.04)
    for k in range(1,7):
        patch=tile(k)
        patch[:]=(.089,.164,.025,0.)
        def mark(a,b,w,colour,leaf=False):
            dx,dy=b[0]-a[0],b[1]-a[1]
            length=(dx*dx+dy*dy)**.5
            pos=((x-a[0])*dx+(y-a[1])*dy)/length**2
            cross=((y-a[1])*dx-(x-a[0])*dy)/(w*length)
            if leaf:
                d=np.abs(2*pos-1)**1.5+cross**2
                mask=d<1.+.09*np.sin(pos*22)
                light=.58+.52*pos+.15*(cross>.05)+.49*(np.abs(cross)<.065)+.072*noise
                patch[mask,:3]=light[mask,None]*colour
            else:
                mask=(pos>=0.)&(pos<=1.)&(np.abs(cross)<1.)
                patch[mask,:3]=colour
            patch[mask,3]=1.
        tone=np.array([(.104,.238,.032),(.167,.313,.051),(.245,.382,.047)][(k-1)//2])
        stem=(.072,.041,.014)
        mark((0.,-.06),(0.,.88),.009,stem)
        for i in range(9):
            side=(-1)**i
            h=.085+i*.081
            tip=(side*(.394-.187*h)*u(.77,1.),h+u(.12,.22))
            mark((0.,h),tip,.005,stem)
            for n in range(6):
                t=.19+n*.145
                base=(t*tip[0],h+(tip[1]-h)*t)
                a=(-.17 if n%2 else 1.14)+u(-.37,.43)
                r=u(.087,.171)
                end=(base[0]+side*r*cos(a),base[1]+r*sin(a))
                mark(base,end,r*u(.18,.32),tone*u(.52,1.53),True)
        mark((0.,.78),(.035,1.),.06,tone,True)
    for k,c in enumerate([(.17,.37,.047),(.36,.5,.063),(.064,.23,.04),
                          (.62,.40,.135),(.98,.92,.72),(.98,.54,.046)],7):
        tile(k)[:,:,:3]=(.27+.76*y+.17*(np.abs(x)<.057)+.045*noise)[...,None]*c
    # The meadow uses the same opaque atlas as the sedge. Keep the vein
    # shading, bud bracts and hundreds of disk florets in its unused tiles.
    t=np.clip(y,0.,1.)
    w=x*2.
    silk=w*(1.+.088*t)-.023*np.sin(4.9*t+3.*w)-.006*np.cos(14.*t+w)
    light=.932+.032*np.cos(74.*silk)+.018*np.cos(157.*silk)+.017*noise
    light-=.175*np.cos(10.3*silk+.24*np.sin(2.7*t))**10+.04*w*w
    tile(11)[:,:,:3]=light[...,None]*(1.,.993,.965)-np.exp(-6.*t[...,None])*(.08,.15,.287)
    # A spiral of raised, gold-tipped florets projected onto the curved dome.
    disk=tile(12)[:,:,:3]
    disk[:]=(.58,.327,.03)
    for i in range(257):
        a=i*2.399963
        r=.428*((i+.3)/257)**.5
        dx=(x-cos(a)*r)/.029
        dy=(y-.5-sin(a)*r)/.029
        d=dx*dx+dy*dy
        keep=d<1.
        glow=.79+.2*np.sqrt(np.maximum(0.,1.-d))+.13*dy-.18*dx+.05*noise
        disk[keep]=glow[keep,None]*(1.,.823,.283)
    midrib=np.exp(-w*w/.003)
    veins=np.exp(-np.sin((t-.207*np.abs(w)-.057*w*w)*tau*4.5)**2/.016)
    tile(13)[:,:,:3]=(.54+.4*t+.32*midrib+.12*veins+.04*noise)[...,None]*(.49,.643,.241)
    folds=np.cos(tau*11.*(x+.5+.019*y))
    bract=y<.57+.197*folds
    tile(14)[:,:,:3]=(.89+.09*folds+.02*noise)[...,None]*np.where(
        bract[...,None],(.466,.61,.184),(.978,.967,.894))
    tile(15)[:,:,:3]=(.43+.51*t+.23*midrib+.046*noise)[...,None]*(.567,.629,.224)
    image=bpy.data.images.new('RiverBotany',4*size,4*size,alpha=True)
    image.pixels.foreach_set(np.clip(pixels,0.,1.).ravel())
    image.pack()
    def surface(name,mask):
        mat=bpy.data.materials.new(name)
        mat.use_nodes=True
        tree=mat.node_tree
        bsdf=tree.nodes.get("Principled BSDF")
        bsdf.inputs["Roughness"].default_value=.82
        tex=tree.nodes.new("ShaderNodeTexImage")
        tex.image=image
        tree.links.new(tex.outputs["Color"],bsdf.inputs["Base Color"])
        if mask:
            cutout=tree.nodes.new("ShaderNodeMath")
            cutout.operation='GREATER_THAN'
            cutout.inputs[1].default_value=.38
            tree.links.new(tex.outputs['Alpha'],cutout.inputs[0])
            tree.links.new(cutout.outputs[0],bsdf.inputs['Alpha'])
        return mat
    return surface('RavenRiver_Leaves',True),surface('RavenRiver_Grass',False),pixels


# Cubic stems digitized from the seven open oxeye daisies and three buds in
# the riverbank study. Each row gives root, two handles, centre, normal,
# radius and ray count. The pendant flower curves back towards the ground.
_DAISIES=(
    ((736,1152,44),(623,771,80),(778,382,87),(457,122,60),(-.541,-.295,.92),155,15),
    ((655,1152,91),(586,742,147),(450,444,160),(266,348,157),(-.482,-.31,.782),120,13),
    ((746,1152,75),(825,742,74),(860,405,57),(966,218,106),(.355,-.296,.886),89,13),
    ((832,1152,14),(965,623,18),(1075,359,25),(1292,290,74),(.917,.196,.548),135,14),
    ((809,1152,-25),(840,917,-82),(1025,632,-113),(1174,547,-102),(.546,-.618,.663),96,12),
    ((783,1152,3),(858,666,3),(1023,222,22),(1144,157,36),(.82,-.31,.68),89,0),
    ((674,1152,113),(610,768,165),(594,452,138),(642,293,135),(.147,-.18,.951),75,0),
    ((829,1152,44),(957,888,72),(1235,514,48),(1331,689,77),(.55,-.151,-.791),90,0),
    ((710,1152,-32),(681,639,-52),(449,362,-130),(331,635,-122),(-.199,-.493,-.917),130,16),
    ((739,1152,-32),(638,791,-39),(759,506,-115),(820,353,-133),(.025,-.886,.551),149,13),
)


def daisy_head(plant,top,normal,radius,petals,u):
    front=Vector((0,1,0)).cross(normal).normalized()
    side=normal.cross(front)
    def radial(a):
        return front*cos(a)+side*sin(a)

    # The outer edge and cap share a radial UV projection so the pollen
    # pattern stays continuous over the shoulder of the disk.
    n=9 if petals else 7
    profile=([(-.172,.065),(.024,.29),(.146,.180)] if petals else
             [(-.19,.086),(.104,.279),(.363,.206),(.513,.073)])
    for j,(h,r) in enumerate(profile):
        ring=[plant.point(top+radius*(normal*h+radial(i*tau/n)*r)) for i in range(n)]
        if not j:
            plant.cap(ring,13,False)
        elif not petals:
            plant.sleeve(prev,ring,14,(j-1)/3,j/3)
        elif j==1:
            plant.sleeve(prev,ring,13,.12,.84)
        else:
            outer=[(.5+.43*cos(i*tau/n),.5+.43*sin(i*tau/n)) for i in range(n)]
            inner=[(.5+.27*cos(i*tau/n),.5+.27*sin(i*tau/n)) for i in range(n)]
            for i in range(n):
                plant.face((prev[i-1],prev[i],ring[i],ring[i-1]),12,
                           (outer[i-1],outer[i],inner[i],inner[i-1]))
        prev=ring
    if not petals:
        plant.cap(ring,11,True)
        return
    plant.face(ring,12,inner)

    # Eleven triangles per ray. A lengthwise crease and a five-point curved
    # end give each petal a cupped silhouette even in an edge-on view.
    phase=u(0,tau/petals)
    for i in range(petals):
        axis=radial(phase+i*tau/petals+u(-.041,.041))
        across=normal.cross(axis)
        width=tau*.5/petals*u(.597,.755)
        length=u(.945,1.062)
        lift=u(.564,.769) if normal.z<0 else u(-.097,.201)
        if normal.x>.7:
            lift+=.192
        arc=-.055 if normal.z<0 else u(.069,.182)
        twist=u(-.17,.37)
        sway=u(-.39,.39)*width
        ids=[]
        uv=[]
        for t,w in ((0.,.39),(.42,.84),(.779,1.),(.925,.82),(.982,.456),(1.,0.)):
            for k in ((0.,) if not w else (-1.,0.,1.) if w==1. else (-1.,1.)):
                h=lift*t+arc*sin(.5*tau*t)+(.038 if i%2 else -.009)
                h+=width*w*(twist*t*k+.19*abs(k))
                v=axis*(.19+(length-.19)*t)+across*(k*w*width+sway*t*t)+normal*h
                ids.append(plant.point(top+v*radius))
                uv.append((.5+.5*k*w,t))
        for f in ((0,2,3,1),(2,4,5),(2,5,3),(3,5,6),(4,7,5),(5,7,8),
                  (5,8,6),(7,9,10,8),(9,11,10)):
            plant.face([ids[k] for k in f],11,[uv[k] for k in f])


def oxeye_clump(plant,up,radial):
    u=Random(8372061).uniform
    scale=.00031
    def position(p):
        x,y,d=p
        # Screen coordinates plus a small depth correction for the study lens.
        return Vector((x-768,d,(1152-y)*(1.-.165*d/900.)))*scale

    for root,b,c,centre,axis,r,count in _DAISIES:
        a,b,c,top=map(position,(root,b,c,centre))
        normal=Vector(axis).normalized()
        radius=r*scale
        end=top-normal*(radius*.117)
        def stem(t):
            s=1.-t
            return a*s**3+b*(3*t*s*s)+c*(3*t*t*s)+end*t**3
        segments=9 if normal.z<0 else 5
        ts=[i/segments for i in range(segments+1)]
        plant.limb([stem(t) for t in ts],[.00165-.00051*t for t in ts],3,13)
        for i in (1,2):
            p=stem(ts[i])
            angle=u(0,tau)
            span=radial(angle+tau/4,.0076)
            direction=radial(angle,.053,u(.032,.062))
            for j,(t,w) in enumerate(((0.,.12),(.4,1.),(.75,.72),(1.,.065))):
                mid=p+direction*t+up*(.021*sin(t*tau*.5))
                pair=[plant.point(mid+span*k*w) for k in (-1.,1.)]
                if j:
                    plant.face((prev[0],pair[0],pair[1],prev[1]),13,
                               ((0,last),(0,t),(1,t),(1,last)))
                prev,last=pair,t
        daisy_head(plant,top,normal,radius,count,u)


def build(Plant,trunk,radial,up):
    leaves,grass,pixels=paint_atlas()
    rng=Random(73518)
    u=rng.uniform
    oak=Plant('RiverOak')
    core=list(map(Vector,[(0,0,0),(.06,.03,.33),(-.085,.01,1.52),(.044,.09,2.31),
                    (.17,-.13,3.47),(-.04,-.23,4.88),(.37,.01,5.92)]))
    wood=Wood()
    wood.build_trunk(core,radial)

    def bouquet(c,a,layer):
        # Crossed, folded shoots show open sky through the canopy even
        # when viewed from directly underneath the branches.
        for j in range(7):
            az=a+j*2.39996
            direction=radial(az,u(.28,.88),u(-.72,.95)).normalized()
            across=radial(az+1.57,u(.435,.65))
            base=c-.31*direction
            mid=c+direction*.39+up*.14
            tip=c+direction*.93+up*u(-.28,.14)
            left,right=across,across+up*u(-.28,.29)
            ids=[oak.point(p) for p in (base-left*.67,base+left*.67,mid-right,mid+right,
                                       tip-right*.87,tip+right*.87)]
            k=1+2*max(0,min(2,layer+rng.choice((-1,0,0,1))))+rng.randrange(2)
            for q in (0,2):
                oak.face([ids[q],ids[q+1],ids[q+3],ids[q+2]],k,
                         ((0,q/4),(1,q/4),(1,q/4+.5),(0,q/4+.5)))

    for level,(count,reach,z) in enumerate(((6,2.31,3.88),(5,1.96,5.07),(3,1.04,6.03))):
        for n in range(count):
            a=tau*n/count+1.29*level+u(-.21,.21)
            start=core[level+2].lerp(core[level+3],u(.04,.65))
            tip=radial(a,reach*u(.86,1.05),z+u(-.33,.35))
            fork=start.lerp(tip,.48)+radial(a+1,.32,u(-.31,.22))
            twig=fork.lerp(tip,.6)+up*.084
            elbow=start.lerp(fork,.46)+radial(a+.9,.063,-.075)
            wood.grow([start,elbow,fork,twig,tip],[.189-.029*level,.151-.024*level,.111,.063,.035],.136)
            bouquet(tip,a,level)
            for s in (-1,1):
                branch=tip+radial(a+s*1.89,u(.69,1.02),u(-.42,.58))
                bend=fork.lerp(branch,.52)+radial(a+s*1.68,.131,-.083)
                wood.grow([fork,bend,branch],[.084,.061,.035],.076)
                bouquet(branch,a+s,level)
    bouquet(core[-1],.52,2)
    grow_oak(oak,wood,leaves,pixels)

    for sedge in (True,False):
        tuft=Plant("Sedge" if sedge else "Meadow")
        for n in range(23 if sedge else 36):
            a=n*2.39996
            reach=u(.08,.36) if sedge else u(.034,.142)
            height=u(.42,.83)-reach*.57 if sedge else u(.057,.137)
            p=radial(a,u(.01,.086) if sedge else u(.01,.34))
            w=radial(a+1.57,u(.011,.025) if sedge else u(.0021,.0054))
            k=rng.choice((7,7,8,9,9))
            # Shorter, narrow meadow blades frame the pendant flower and
            # bud while keeping the sedge and its original growth intact.
            if not sedge:
                k=13 if k==7 else 15
            pair=[tuft.point(p-w),tuft.point(p+w)]
            prev=0.
            for t in ((.38,.74) if sedge else (.56,)):
                bend=p+radial(a,t*t*reach,height*(1.5*t-.5*t*t))
                width=w*(1.-.64*t)
                ids=[tuft.point(bend-width),tuft.point(bend+width)]
                tuft.face(pair+ids[::-1],k,((0,prev),(1,prev),(1,t),(0,t)))
                pair=ids
                prev=t
            tuft.face(pair+[tuft.point(p+radial(a,reach,height))],k,
                      ((0,prev),(1,prev),(.5,1)))
        if sedge:
            for j in range(3):
                a=j*2.4
                base=radial(a,.072)
                top=base+radial(a,.09,u(.61,.79))
                tuft.limb([base,top],[.006,.004],3,7)
                tuft.spray(top,top+radial(a,.083,.096),.019,10,4)
        else:
            oxeye_clump(tuft,up,radial)
        tuft.export(grass)
