"""Single-draw river plants for raven_grove.py. Units are metres."""
from math import cos, sin, tau
from random import Random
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
            tree.links.new(tex.outputs["Alpha"],bsdf.inputs["Alpha"])
        return mat
    return surface('RavenRiver_Leaves',True),surface('RavenRiver_Grass',False)


def build(Plant,trunk,radial,up):
    leaves,grass=paint_atlas()
    rng=Random(73518)
    u=rng.uniform
    oak=Plant('RiverOak')
    core=trunk(oak,[(0,0,0),(.06,.03,.33),(-.085,.01,1.52),(.044,.09,2.31),
                    (.17,-.13,3.47),(-.04,-.23,4.88),(.37,.01,5.92)],.31)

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
            oak.limb([start,fork,twig,tip],[.17-.03*level,.113,.061,.014],5)
            bouquet(tip,a,level)
            for s in (-1,1):
                branch=tip+radial(a+s*1.89,u(.69,1.02),u(-.42,.58))
                oak.limb([fork,branch],[.071,.013],4)
                bouquet(branch,a+s,level)
    bouquet(core[-1],.52,2)
    oak.export(leaves)

    for sedge in (True,False):
        tuft=Plant("Sedge" if sedge else "Meadow")
        for n in range(23 if sedge else 36):
            a=n*2.39996
            reach=u(.08,.36) if sedge else u(.045,.19)
            height=u(.42,.83)-reach*.57 if sedge else u(.09,.26)
            p=radial(a,u(.01,.086) if sedge else u(.01,.34))
            w=radial(a+1.57,u(.011,.025) if sedge else u(.007,.017))
            k=rng.choice((7,7,8,9,9))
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
        for j in range(3 if sedge else 2):
            a=j*2.4
            base=radial(a,.072 if sedge else .215)
            top=base+radial(a,.09,u(.61,.79) if sedge else u(.24,.34))
            tuft.limb([base,top],[.006,.004],3,7)
            if sedge:
                tuft.spray(top,top+radial(a,.083,.096),.019,10,4)
            else:
                for i in range(6):
                    tuft.spray(top,top+radial(i*tau/6,.033,.008),.011,11,3)
                tuft.spray(top,top+up*.015,.012,12,4)
        tuft.export(grass)
