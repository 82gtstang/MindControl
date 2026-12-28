"""Bake all fifteen reagents to one opaque mesh each and shared atlases.

blender -b -t 2 --python-exit-code 1 -P tools/spell_botany.py -- OUTPUTDIR
Distances in metres. The foot of each plant is at its local origin.
"""
import json
import math
from math import cos, sin, pi, tau
from pathlib import Path
from random import Random
import struct
import sys

import bpy
from mathutils import Vector
import numpy as np


# The 4 x 8 atlas contains 128 px botanical swatches. The perimeter of
# each swatch repeats its nearest sample for mip-safe padding around UV islands.
SAGE, TEAL, CHIVE, RUBY, OCHRE, IVORY, BULB, STEM, BERRY, MOSS, CAP, GILLS, POLLEN, PETAL, IRIS, BARK = range(16)
LILAC, CAMOMILE, CRIMSON, MINT, SILVER, AZURE, FLAME, LUNAR = range(16,24)
CITRON, LACE, MAUVE, GREEN, SEA, MIDNIGHT, COPPER, FERN = range(24,32)
COLORS = (
    ("17502e", "b9ec5f"), ("123838", "84d797"), ("1f5753", "cced89"), ("600b2b", "ff6247"),
    ("8a4320", "ffcc66"), ("9a5533", "f5da98"), ("854e8a", "fff4d8"), ("5c3b7d", "fde6ff"),
    ("700c22", "ff4937"), ("460322", "ff3127"), ("38207b", "bb57ff"), ("592699", "92f5ff"),
    ("d0360f", "fff18a"), ("893968", "ffe9ea"), ("401776", "d189ff"), ("28182b", "966339"),
    ("391872", "efafff"), ("f5ad4c", "fffded"), ("35062e", "eb2542"), ("083c3c", "68ed8c"),
    ("2c6375", "e6fdff"), ("141b8a", "71d2ff"), ("e20c10", "ffdf21"), ("912278", "ffedf5"),
    ("284c14", "d6f65b"), ("b06d52", "fffddf"), ("3e1837", "a1515b"), ("164428", "729732"),
    ("104651", "7ec4a4"), ("0a1c37", "516c94"), ("50101d", "ff7b3b"), ("234a31", "a6db6c"),
)


def color_hex(s):
    return np.array(list(bytes.fromhex(s)), np.float32)/255


def make_atlas():
    n, border = 128, 5
    pixels = np.ones((n*8, n*4, 4), np.float32)
    normals = np.ones_like(pixels)
    rng = np.random.default_rng(8823)
    y, x = np.clip((np.mgrid[:n, :n].astype(np.float32)-border)/(n-2*border-1), 0, 1)
    u = abs(2*x-1)
    for tile, (dark, light) in enumerate(COLORS):
        grain = rng.standard_normal(y.shape).astype(np.float32)
        brush = np.sin(tau*(x*30+.17*np.sin(y*16)+.2*grain))
        tone = np.sqrt(y)
        if tile in (SAGE, TEAL, CHIVE, RUBY, PETAL, IRIS, CRIMSON, MINT, SILVER,
                    CITRON, GREEN, SEA, MIDNIGHT, COPPER, FERN):
            # Winding secondary veins branch off a light midrib.
            vein = np.maximum(0, np.cos(tau*(y*7-u*(.72+1.25*y)+.06*grain)))**6
            tone = .25+.55*y+.25*(1-u)+.15*vein+.03*brush+.04*grain
            tone += np.exp(-u*26)*.45-.17*(u<.13)+.12*(u>.93)
            if tile == CHIVE:
                tone = .19+.66*y+.09*brush+.12*(u>.89)+.08*np.cos(34*u)
            elif tile == IRIS:
                tone += .28*np.sin(7*(y-.5))+.07*brush
            elif tile in (MINT, CITRON, CRIMSON):
                # Puckered cells in the foliage and veins that reach the margin.
                tone += .13*np.sin(41*u+9*y)*np.sin(42*y-8*u)+.12*vein
                if tile==CRIMSON:
                    tone -= .4*u
            elif tile in (SILVER, SEA, FERN):
                tone += .14*np.cos(10*u+3*y)+.11*brush+.11*(tile==SILVER)
        elif tile in (LILAC, CAMOMILE, AZURE, FLAME, LUNAR, LACE):
            # Silky rays, longitudinal striping and a pale margin.
            ribs = np.cos(tau*(5*u+.33*y+.032*grain))
            tone = .23+.47*y+.17*(1-u)+.11*ribs+.05*brush+.025*grain
            if tile in (CAMOMILE,LACE):
                tone += .31-.24*np.exp(-6*y)
            if tile==FLAME:
                tone = .69-.45*y+.27*(1-u)+.09*ribs+.06*brush
            if tile==LUNAR:
                tone = .81+.28*y-.52*u**2-.4*np.exp(-u*20)+.08*ribs
            if tile==LILAC:
                tone += .23*np.sin(tau*(3*y+.31*np.cos(8*pi*x)))
        elif tile in (IVORY, OCHRE, BARK, MAUVE):
            rings = (np.sin(tau*(13*y+.4*np.sin(14*x)+.12*np.sin(50*x)+.04*grain))+1)/2
            tone = .52+.29*y-.28*rings**4+.105*brush+.048*grain
            tone += .05*np.sin(6*tau*x+.18+3*y)
        elif tile in (BULB, STEM):
            flutes = np.abs(np.sin(tau*x*(3 if tile == BULB else 6)+.08*brush))
            tone = .74+.19*np.sin(pi*y)+.04*brush-.39*(1-flutes)**3+.02*grain
            if tile == BULB:
                tone -= .22*np.abs(y-.46)**1.2
        elif tile in (MOSS, BERRY):
            tone = .06+.94*np.sin(pi*y*.68)+.14*grain*(tile==MOSS)
            tone -= .09*np.cos(12*tau*x)
            if tile == MOSS:
                tone += .11*np.cos(tau*(11*x+8*y))+.065*brush
        elif tile == CAP:
            tone = .19+.75*y+.08*np.sin(5*tau*x+.3*np.sin(11*y))+.04*brush
            tone += .12*np.sin(tau*(2*y+.24*np.cos(6*tau*x)))+.36*np.exp(-y*9)
        elif tile == GILLS:
            tone = .46+.22*y+.29*np.sin(tau*27*x)+.03*grain
        rgb = color_hex(dark)+(color_hex(light)-color_hex(dark))*tone[:,:,None]
        if tile == CAP:
            # Rings of mint-blue lunar spots on the crown, with a pale rim.
            d = np.ones_like(x)
            for k, yc in ((14,.19),(10,.40),(7,.61),(4,.79)):
                for j in range(k):
                    xc=(j+.5)/k
                    rad=rng.uniform(.024,.055)
                    d=np.minimum(d,np.hypot((x-xc)*(.27+3.5*(1-yc)),y-yc)/rad)
            mask = np.clip(np.maximum((1-d)*4, (.06-y)*35),0,1)
            rgb = rgb*(1-mask[:,:,None])+mask[:,:,None]*color_hex("a8fffc")
        if tile == TEAL:
            rgb += np.exp(-(u*23)**2)[:,:,None]*color_hex("75608c")
        if tile in (MINT,CITRON,CRIMSON,SILVER):
            tint="ffbe8d" if tile==CRIMSON else "b3e99a"
            rgb += (.48*np.exp(-u*17)+.21*vein)[:,:,None]*color_hex(tint)
        # Bake subtle raised veins, bark, gills and growth rings. The normal
        # map shares the same UVs as the diffuse paint. Smooth out fine grain.
        height_field = np.mean(rgb,axis=2)
        for _ in range(2):
            height_field = sum(np.roll(height_field,d,axis) for d in (-1,1) for axis in (0,1))*.25
        dy,dx=np.gradient(height_field)
        normal=np.stack([-dx*2.3,-dy*2.3,np.ones_like(dx)],axis=2)
        normal /= np.linalg.norm(normal,axis=2)[:,:,None]
        # Blender image data uses linear RGB.
        row, col = divmod(tile,4)
        pixels[row*n:(row+1)*n,col*n:(col+1)*n,:3] = np.clip(rgb,0,1)**2.2
        normals[row*n:(row+1)*n,col*n:(col+1)*n,:3] = .5+.5*normal
    bump=bpy.data.images.new("BotanyVeins", n*4, n*8, alpha=False)
    bump.colorspace_settings.name="Non-Color"
    bump.pixels.foreach_set(normals.ravel())
    bump.pack()
    image=bpy.data.images.new("FieldBotany", n*4, n*8, alpha=False)
    image.pixels.foreach_set(pixels.ravel())
    image.pack()
    material=bpy.data.materials.new("FieldBotany")
    material.use_nodes=True
    shader=material.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value=.72
    sample=material.node_tree.nodes.new("ShaderNodeTexImage")
    sample.image=image
    material.node_tree.links.new(sample.outputs["Color"],shader.inputs["Base Color"])
    veins=material.node_tree.nodes.new("ShaderNodeTexImage")
    veins.image=bump
    mapping=material.node_tree.nodes.new("ShaderNodeNormalMap")
    material.node_tree.links.new(veins.outputs["Color"],mapping.inputs["Color"])
    material.node_tree.links.new(mapping.outputs["Normal"],shader.inputs["Normal"])
    return material


def polar(angle,radius,z):
    return Vector((radius*cos(angle),radius*sin(angle),z))


class Plant:
    def __init__(self):
        self.vertices=[]
        self.faces=[]
        self.uv=[]
        self.rng=Random(114)

    def vertex(self, pt):
        self.vertices.append(Vector(pt))
        return len(self.vertices)-1

    def face(self,tile,indices,coords):
        row,col=divmod(tile,4)
        self.faces.append(indices)
        self.uv.extend(((col*128+5.5+s*117)/512,(row*128+5.5+t*117)/1024) for s,t in coords)

    def stem(self, tile, path, segments=6, squash=1., ridges=0, twist=0., underside=None):
        """A stack of section rings, with a single point at either end.

        Each (x, y, z, radius) can shift relative to its predecessor, giving a
        curved silhouette without a separate mesh per limb or berry.
        """
        pts=[]
        for j,(x,y,z,r) in enumerate(path):
            if r==0:
                pts.append([self.vertex((x,y,z))]*segments)
                continue
            ring=[]
            for i in range(segments):
                a=tau*i/segments+twist
                amp=1+ridges*(-1 if i%2==0 else 1)
                ring.append(self.vertex((x+amp*r*cos(a), y+amp*r*squash*sin(a), z)))
            pts.append(ring)
        for j,(a,b) in enumerate(zip(pts,pts[1:])):
            low,high=j/(len(pts)-1),(j+1)/(len(pts)-1)
            shade=tile
            if underside is not None:
                if j<2:
                    low,high,shade=j/2,(j+1)/2,underside
                else:
                    low,high=(j-2)/(len(pts)-3),(j-1)/(len(pts)-3)
            for i in range(segments):
                k=(i+1)%segments
                u,v=i/segments,(i+1)/segments
                if a[i]==a[k]:
                    self.face(shade,(a[i],b[k],b[i]),(((u+v)/2,low),(v,high),(u,high)))
                elif b[i]==b[k]:
                    self.face(shade,(a[i],a[k],b[i]),((u,low),(v,low),((u+v)/2,high)))
                else:
                    self.face(shade,(a[i],a[k],b[k],b[i]),((u,low),(v,low),(v,high),(u,high)))

    def berry(self, tile, center, radius, height, sides=5):
        x,y,z=center
        self.stem(tile,[(x,y,z-height,0),(x,y,z-height*.33,radius),
                        (x,y,z+height*.42,radius*.93),(x,y,z+height,0)],sides)

    def leaf(self, tile, start, angle, length, rise, width, bow, steps=4, curl=0.):
        """A curved, folded blade. Its slender closed cross section keeps
        both sides readable with the game's single-sided mobile material."""
        p=Vector(start)
        rings=[]
        for j in range(steps+1):
            t=j/steps
            arc=sin(t*pi)
            center=p+polar(angle+curl*t,length*t,rise*t+bow*arc)
            if j==0 or j==steps:
                rings.append([self.vertex(center)]*4)
                continue
            w=width*arc**.66*(.97+.35*t)
            if tile in (MINT,CITRON):
                w*=.84 if j%2==0 else 1.08
            elif tile in (CAMOMILE,LUNAR,LACE):
                w*=.5+t
            tangent=polar(angle+curl*t,1,0)
            edge=polar(angle+curl*t+pi/2,w,.18*w)
            edge2=polar(angle+curl*t-pi/2,w,.18*w)
            # Cross-section wound around the long axis.
            normal=Vector((-tangent.x*(rise+bow*pi*cos(pi*t)),-tangent.y*(rise+bow*pi*cos(pi*t)),length)).normalized()
            rings.append([self.vertex(center+edge),self.vertex(center+normal*w*.10),
                          self.vertex(center+edge2),self.vertex(center-normal*w*.18)])
        for j,(a,b) in enumerate(zip(rings,rings[1:])):
            low,high=j/steps,(j+1)/steps
            for i in range(4):
                k=(i+1)%4
                u,v=(1,.5,0,.5)[i],(1,.5,0,.5)[k]
                if j==0:
                    self.face(tile,(a[i],b[k],b[i]),((.5,low),(v,high),(u,high)))
                elif j==steps-1:
                    self.face(tile,(a[i],a[k],b[i]),((u,low),(v,low),(.5,high)))
                else:
                    self.face(tile,(a[i],a[k],b[k],b[i]),((u,low),(v,low),(v,high),(u,high)))


def blood_moss(p):
    # Velvet red cushions with a fringe of lancelets and raised spore cases.
    for k in range(7):
        a=k*tau/6
        base=polar(a,.123 if k<6 else 0,0)
        h=.116 if k==6 else p.rng.uniform(.06,.091)
        r=.115 if k==6 else p.rng.uniform(.071,.098)
        x,y,_=base
        p.stem(MOSS,[(x,y,0,0),(x,y,.012,r),(x,y,h*.72,.89*r),(x,y,h,0)],7,squash=.9,ridges=.115,twist=a)
        for side in (-1,1):
            p.leaf(RUBY,(x,y,h*.42),a+side*.54,.103,h*.88,.032,.025,3)
    for k in range(5):
        a=k*tau/5
        x,y,_=polar(a,.043,0)
        u,v,h=polar(a+.16,.106,p.rng.uniform(.16,.24))
        p.stem(RUBY,[(x,y,.068,.007),(u,v,h,.004)],4)
        p.berry(POLLEN if k%2 else BERRY,(u,v,h+.014),.017,.035,5)


def garlic(p):
    for x,y,s in ((0,.033,1.),(-.109,-.054,.65),(.107,-.063,.53)):
        p.stem(BULB,[(x,y,0,0),(x,y,.024*s,.075*s),(x,y,.081*s,.101*s),
                    (x,y,.145*s,.083*s),(x,y,.178*s,.033*s),(x,y,.236*s,.021*s)],
               12 if s==1 else 8,ridges=.119,twist=.26)
        p.stem(CHIVE,[(x,y,.21*s,.023*s),(x,y,.305*s,.012*s),(x+.014,y,.349*s,0)],5)
        for k in range(5 if s==1 else 3):
            a=k*2.4+1.13+x*17
            p.leaf(CHIVE,(x,y,.201*s),a,(.073+.031*k)*s,(.322-.041*k)*s,.021*s,.079*s,4, .27*cos(a))


def ginseng(p):
    p.stem(OCHRE,[(-.042,0,0,0),(-.034,0,.049,.018),(-.028,0,.137,.058),
                  (0,0,.209,.068),(.025,0,.26,.045),(.018,0,.301,.027)],8)
    for s in (-1,1):
        p.stem(OCHRE,[(.112*s,-.032,.003,0),(.071*s,-.016,.061,.022),
                      (.081*s,-.018,.123,.027),(.019*s,0,.193,.038)],5)
        p.stem(IVORY,[(.148*s,.015,.014,0),(.112*s,.033,.07,.011),(.069*s,.001,.105,.015)],4)
    p.stem(SAGE,[(.018,0,.287,.016),(-.016,0,.434,.009),(-.012,0,.512,.005)],6)
    # Two palmate fans framing the red fruit cluster.
    for side in (-1,1):
        angle=0 if side==1 else pi
        p.stem(SAGE,[(-.014,0,.31,.011),(.101*side,0,.411,.008)],4)
        for j in range(-2,3):
            p.leaf(SAGE,(.101*side,0,.41),angle+j*.78,.173-abs(j)*.019,
                   -.034-.03*abs(j)+.043*j*side,.046,.053,4)
    p.berry(BERRY,(-.012,0,.499),.028,.028,3)
    for i in range(8):
        a=i*2.4
        pt=polar(a,.039 if i<6 else .020,.501 if i<6 else .537)
        p.berry(BERRY,pt+Vector((-.012,0,0)),.024,.026,5)


def mandrake(p):
    # Twisted bifurcated root and violet flowers on a dark rosette.
    for s in (-1,1):
        p.stem(IVORY,[(.115*s,.022,0,0),(.084*s,-.006,.035,.018),(.098*s,0,.092,.028),
                      (.062*s,0,.165,.045),(.038*s,.005,.221,.059)],7)
        p.stem(OCHRE,[(.18*s,.03,.111,0),(.135*s,-.014,.147,.018),(.129*s,0,.213,.026),
                      (.06*s,0,.248,.024)],5)
    p.stem(IVORY,[(0,0,.151,0),(0,0,.202,.096),(0,0,.28,.078),
                 (0,0,.337,.064),(0,0,.385,.042)],9,squash=.83)
    for i in range(8):
        a=2.4*i
        p.leaf(TEAL,(0,0,.356),a,.233-.052*(i%3),-.077+.081*(i%3),.069,.092,4,.31*sin(a))
    for i in range(2):
        x=.079 if i else -.062
        h=.509 if i else .548
        p.stem(TEAL,[(0,0,.361,.008),(x*.67,-.023,.493,.007),(x,-.041,h,.005)],4)
        for k in range(5):
            p.leaf(IRIS,(x,-.041,h),tau*k/5,.064,.041,.024,-.007,2)
        p.berry(POLLEN,(x,-.041,h+.017),.015,.021,4)


def nightshade(p):
    for x,y,s,angle,n in ((0,.022,1.,.8,12),(-.134,-.086,.53,.33,9),(.159,-.057,.39,2.6,8)):
        shift=polar(angle,.036*s,0)
        u,v=x+shift.x,y+shift.y
        p.stem(STEM,[(x,y,0,0),(x,y,.035*s,.069*s),(x,y,.116*s,.049*s),
                     (u,v,.265*s,.032*s),(u,v,.36*s,.052*s)],7)
        p.stem(CAP,[(u,v,.339*s,0),(u,v,.307*s,.088*s),(u,v,.291*s,.18*s),
                    (u,v,.32*s,.188*s),(u,v,.391*s,.149*s),
                    (u,v,.448*s,.081*s),(u,v,.485*s,0)],n,squash=.93,twist=angle,underside=GILLS)
    for i in range(6):
        a=2.4*i
        p.leaf(TEAL,(0,0,.011),a,.155,.094+.035*sin(a),.034,.023,3)


def lavender(p):
    for i in range(4):
        a=2.4*i+.09
        x,y,h=polar(a,.167 if i else .019,.4-.035*i)
        p.stem(SEA,[(0,0,0,.009),(x,y,h,.005)],4)
        # Scaled spike with alternating pairs of projecting florets.
        layers=[(x,y,h-.047,0)]
        for j in range(4):
            z=h-.034+j*.028
            layers.append((x,y,z,.03-j*.003))
            for side in (0,pi):
                p.leaf(LILAC,(x,y,z),a+j*1.57+side,.035-j*.004,.033,.015,.001,2)
        p.stem(LILAC,layers+[(x,y,h+.096,0)],5)
        for j in range(3):
            t=.18+j*.19
            p.leaf(SEA,(t*x,t*y,t*h),a-1.9*j,.089,.094,.018,.013,2)


def chamomile(p):
    for i in range(3):
        a=2.28*i+.57
        x,y,h=polar(a,.109,.38-.063*i)
        p.stem(FERN,[(0,0,0,.008),(x,y,h,.006)],4)
        for j in range(3):
            t=.17+.25*j
            p.leaf(FERN,(x*t,y*t,h*t),a+2.61*j,.105,.045,.022,.026,3)
        for j in range(7):
            p.leaf(CAMOMILE,(x,y,h),a+tau*j/7,.095,-.024+.023*cos(j),.024,.022,3,.14)
        p.berry(POLLEN,(x,y,h+.009),.032,.029,5)


def bloodleaf(p):
    for i in range(3):
        a=i*2.4
        x,y,h=polar(a,.095,.32-i*.055)
        p.stem(MAUVE,[(0,0,0,.011),(x,y,h,.006)],5)
        for j in range(6):
            t=.15+.16*j
            p.leaf(CRIMSON,(x*t,y*t,h*t),a+2.12*j,.175-.019*j,.018+.021*j,.065-.007*j,.046,4,.21)
    # Ruby seed capsules.
    for j in range(6):
        x,y,z=polar(j*2.4,.021,.334-.022*(j%3))
        p.berry(BERRY,(x+.095,y,z),.023,.036,5)


def mint(p):
    # Two stems with opposite pairs of wrinkled, toothed leaves.
    for i in (-1,1):
        x,y,h=.083*i,.022*i,.343+.029*i
        p.stem(MAUVE,[(0,0,0,.012),(x,y,h,.006)],5)
        for j in range(3):
            t=.3+.295*j
            for side in (0,pi):
                p.leaf(MINT,(x*t,y*t,h*t),.35+i*.54+j*1.57+side,
                       .149-.017*j,.036+.019*j,.061-.004*j,.035,6,.21)
        for j in range(3):
            p.berry(PETAL,polar(j*tau/3,.016,h+.009)+Vector((x,y,0)),.019,.026,4)


def silverleaf(p):
    # Silvery lances unfurling from a single basal fan.
    for j in range(15):
        i=j//3
        p.leaf(SILVER,(0,0,.004),j*2.4,.234-.03*i,.068+.062*i,.039,.09,5,.43)
    for side in (-1,1):
        x=.084*side
        h=.32+.033*side
        p.stem(SEA,[(0,0,0,.008),(x,0,h,.005)],4)
        for j in range(3):
            pt=polar(j*2.4,.019,h+j*.019)
            p.berry(GILLS,pt+Vector((x,0,0)),.021,.034,4)


def blue_sage(p):
    for i in range(3):
        a=i*2.3+.23
        x,y,h=polar(a,.115,.45-i*.055)
        p.stem(SEA,[(0,0,0,.011),(x,y,h,.006)],4)
        for j in range(3):
            t=.19+.14*j
            p.leaf(SEA,(x*t,y*t,h*t),a+j*1.9,.143,.032,.049,.043,3)
        for j in range(4):
            t=.66+.11*j
            for side in (0,pi):
                p.leaf(AZURE,(x*t,y*t,h*t),a+side+j*1.56,
                       .099-.018*j,.042+.005*j,.029,-.014,3,.24)


def firebloom(p):
    # Sword leaves around a spire of curled scarlet and saffron petals.
    p.stem(COPPER,[(0,0,0,.026),(0,0,.23,.018)],6)
    for j in range(7):
        p.leaf(COPPER if j%3==0 else GREEN,(0,0,.004),j*2.4,.215-.011*j,
               .039+.021*j,.041,.078,4,.33)
    for j in range(13):
        p.leaf(FLAME,(0,0,.194),2.4*j,.159-.012*j,.071+.014*j,
               .057-.002*j,-.029,4,.79)
    for j in range(4):
        x,y,h=polar(j*tau/4,.068,.373+.027*sin(j*2))
        p.stem(FLAME,[(0,0,.208,.006),(x,y,h,.003)],4)
        p.berry(POLLEN,(x,y,h),.012,.019,4)


def moonflower(p):
    for i in (-1,1):
        x,y,h=.106*i,.033*i,.269+.036*i
        p.stem(MIDNIGHT,[(0,0,0,.012),(x,y,h,.008)],5)
        for j in range(4):
            t=.18+.19*j
            p.leaf(MIDNIGHT,(x*t,y*t,h*t),j*2.4+i,.144,.018,.075,.042,4,.28)
        # A five-pointed, tightly twisted trumpet with a golden heart.
        for j in range(5):
            p.leaf(LUNAR,(x,y,h-.015),j*tau/5,.149,.104+.036*sin(j),.078,-.01,5,.72)
        p.stem(POLLEN,[(x,y,h-.01,.009),(x,y,h+.092,.004)],4)
        p.berry(POLLEN,(x,y,h+.096),.015,.024,4)


def lemon_balm(p):
    for i in range(3):
        a=2.22*i+.3
        x,y,h=polar(a,.116,.349-i*.065)
        p.stem(GREEN,[(0,0,0,.009),(x,y,h,.005)],4)
        for j in range(4):
            t=.23+.196*j
            p.leaf(CITRON,(x*t,y*t,h*t),a+2.4*j,.141-.015*j,.021+.014*j,
                   .071-.005*j,.023,5,-.29)
        for j in range(5):
            p.leaf(LACE,(x,y,h),a+j*tau/5,.053,.032,.021,-.009,2)
        p.berry(POLLEN,(x,y,h+.012),.014,.019,4)


def yarrow(p):
    # Flat-topped white umbels above sprays of pinnate leaflets.
    for i in range(3):
        a=i*2.4+.48
        x,y,h=polar(a,.132,.45-.072*i)
        p.stem(FERN,[(0,0,0,.011),(x,y,h,.005)],4)
        p.berry(GREEN,(x,y,h-.022),.074,.029,6)
        for j in range(7):
            pt=polar(j*tau/6,.052 if j<6 else 0,h if j<6 else h+.014)
            p.berry(LACE,pt+Vector((x,y,0)),.035,.027,4)
        for j in range(2):
            t=.15+.22*j
            for k in (-1,0,1):
                p.leaf(FERN,(x*t,y*t,h*t),a+2.6*j+.36*k,.127-abs(k)*.024,.064,.019,.017,2)


def save_plant(directory, material, name, make, height):
    p=Plant()
    make(p)
    label="Herb_"+name
    mesh=bpy.data.meshes.new(label)
    scale=height/max(v.z for v in p.vertices)
    mesh.from_pydata([v*scale for v in p.vertices],[],p.faces)
    mesh.update()
    uv=mesh.uv_layers.new(name="UVMap")
    uv.data.foreach_set("uv",np.array(p.uv,np.float32).ravel())
    mesh.materials.append(material)
    obj=bpy.data.objects.new(label,mesh)
    bpy.context.collection.objects.link(obj)
    for face in mesh.polygons:
        face.use_smooth=True
    mesh.calc_loop_triangles()
    triangles=len(mesh.loop_triangles)
    if triangles>=600 or any(f.area<1.e-11 for f in mesh.polygons):
        raise RuntimeError(f"{label} invalid geometry ({triangles} triangles)")
    dest=directory/(label+".glb")
    bpy.ops.export_scene.gltf(filepath=str(dest), export_format="GLB", export_materials="EXPORT")
    bpy.data.objects.remove(obj,do_unlink=True)
    with dest.open("rb") as stream:
        stream.seek(12)
        length,kind=struct.unpack("<II",stream.read(8))
        doc=json.loads(stream.read(length))
    if (len(doc["meshes"])!=1 or len(doc["meshes"][0]["primitives"])!=1
            or len(doc["images"])!=2 or len(doc["materials"])!=1):
        raise RuntimeError("Expected one atlased mobile primitive: "+label)
    print(f"SPELL_PLANT {label} {triangles} triangles, {height:.2f} m",flush=True)


if __name__=="__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    base=Path(sys.argv[sys.argv.index("--")+1])
    base.mkdir(parents=True,exist_ok=True)
    atlas=make_atlas()
    for plant,args in (("Lavender",(lavender,.53)),("Chamomile",(chamomile,.42)),
                       ("Bloodleaf",(bloodleaf,.39)),("Mint",(mint,.41)),("Silverleaf",(silverleaf,.38)),
                       ("BlueSage",(blue_sage,.51)),("Firebloom",(firebloom,.46)),
                       ("Moonflower",(moonflower,.44)),("LemonBalm",(lemon_balm,.38)),("Yarrow",(yarrow,.47)),
                       ("BloodMoss",(blood_moss,.31)),("Garlic",(garlic,.50)),
                       ("Ginseng",(ginseng,.56)),("Mandrake",(mandrake,.59)),("Nightshade",(nightshade,.49))):
        save_plant(base,atlas,plant,*args)


def write_book(directory):
    # Use the exported GLB index buffers, normals and UV seams without
    # re-tessellating. A single uncompressed atlas pair lets the HUD draw
    # into a small transparent texture without reading Android GPU textures.
    def attribute(selector):
        entry = doc["accessors"][selector]
        view = doc["bufferViews"][entry["bufferView"]]
        dims = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[entry["type"]]
        dtype = np.dtype({5126: "<f4", 5125: "<u4", 5123: "<u2", 5121: "u1"}[entry["componentType"]])
        start = data_start + view.get("byteOffset", 0) + entry.get("byteOffset", 0)
        return np.ndarray((entry["count"], dims), dtype, data, start,
                          (view.get("byteStride", dims*dtype.itemsize), dtype.itemsize))

    def rgb(image_name, gamma):
        image = bpy.data.images[image_name]
        if tuple(image.size) != (512, 1024):
            raise ValueError("Spell book atlas dimensions changed")
        channels = np.empty(512*1024*4, np.float32)
        image.pixels.foreach_get(channels)
        linear = channels.reshape(1024, 512, 4)[::-1, :, :3].clip(0, 1)
        return np.rint(255*linear**gamma).astype(np.uint8)

    kinds = ("Lavender", "Chamomile", "Bloodleaf", "Mint", "Silverleaf",
             "BlueSage", "Firebloom", "Moonflower", "LemonBalm", "Yarrow",
             "BloodMoss", "Garlic", "Ginseng", "Mandrake", "Nightshade")
    with (directory / "Book.bin").open('wb') as book:
        book.write(b'MCBK0001')
        book.write(np.concatenate([rgb("FieldBotany", 1/2.2), rgb("BotanyVeins", 1.)], 2).tobytes())
        for plant in kinds:
            data = (directory / ("Herb_"+plant+".glb")).read_bytes()
            end = 20+struct.unpack_from("<I", data, 12)[0]
            doc = json.loads(data[20:end])
            data_start = end+8
            prim = doc["meshes"][0]["primitives"][0]
            v = np.concatenate([attribute(prim["attributes"][key])
                                for key in ("POSITION", "NORMAL", "TEXCOORD_0")], axis=1)
            idx = attribute(prim["indices"])
            if (len(v) > 4096 or len(idx) > 6000 or not len(idx) or idx.max() >= len(v)
                    or not np.isfinite(v).all() or (v[:, 6:] > 1).any() or (v[:, 6:] < 0).any()):
                raise ValueError("Invalid spell book geometry for "+plant)
            book.write(struct.pack("<II", len(v), len(idx)))
            book.write(v.astype("<f4").tobytes())
            book.write(idx.astype("<u2").tobytes())
    print("SPELL_BOOK_MESHES", len(kinds), (directory / "Book.bin").stat().st_size)


if __name__ == "__main__":
    write_book(base)
