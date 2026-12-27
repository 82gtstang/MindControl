"""Emit the Ravenshollow merchant set. Blender -b -P tools/raven_stalls.py -- OUTPUT
Geometry is authored in centimetres. Every kit faces local -Y, with a clear
merchant position behind the counter at (0, 11) and a matching front approach.
"""
import math
from math import pi, tau, sin, cos
from random import Random
from pathlib import Path
import sys
import bpy
import numpy as np
from mathutils import Vector, Matrix

OUT = Path(sys.argv[sys.argv.index('--')+1]).resolve()
OUT.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = Random(8130)
Z = Vector((0,0,1))
X = Vector((1,0,0))
Y = Vector((0,1,0))
I = Matrix.Identity(3)
def spin(a):
    return Matrix.Rotation(a, 3, 'Z')


# Opaque, hand-coloured texture atlas. Each cell has a 5% inset for mipmaps.
palette = {
    'oak':(.165,.057,.018),'honey':(.34,.132,.036),'blackwood':(.074,.024,.008),'chestnut':(.23,.077,.026),
    'burgundy':(.31,.012,.022),'ivory':(.84,.635,.37),'ivy':(.018,.164,.080),'ochre':(.67,.241,.025),
    'blue':(.018,.048,.205),'violet':(.15,.024,.18),'moss':(.083,.217,.023),'sage':(.117,.302,.076),
    'wax':(.90,.622,.223),'rust':(.42,.09,.022),'cherry':(.57,.011,.015),'pear':(.54,.50,.034),
    'cork':(.43,.204,.078),'paper':(.81,.56,.29),'bread':(.72,.31,.085),'flour':(.86,.615,.31),
    'cheese':(.91,.562,.096),'wicker':(.49,.248,.091),'rope':(.57,.311,.111),'charcoal':(.026,.014,.011),
    'leaf':(.042,.178,.035),'lavender':(.346,.124,.497),'rose':(.425,.008,.038),'petal':(.92,.414,.03),
    'seed':(.096,.021,.005),'purple':(.073,.006,.114),'plum':(.134,.027,.067),'malachite':(.01,.123,.09),
    'gold':(.87,.51,.108),'brass':(.58,.286,.069),'bronze':(.299,.132,.03),'iron':(.117,.10,.084),
    'ruby':(.63,.008,.023),'sapphire':(.018,.101,.82),'emerald':(.006,.368,.047),'amber':(.76,.143,.004),
}
metal = {'gold','brass','bronze','iron'}
glass = {'ruby','sapphire','emerald','amber'}
weave = {'ivory','ivy','burgundy','ochre','blue','violet','malachite','plum'}
tile = {k:i for i,k in enumerate(palette)}
def atlas():
    # Pack 40 panels in a power-of-two atlas with embedded glTF PBR maps.
    n=128
    grid=np.ones((n*8,n*8,4),dtype=np.float32)
    relief=np.ones_like(grid)
    g=np.random.default_rng(8130)
    y,x=np.mgrid[:n,:n]/n
    def noise(w,h):
        field=g.normal(size=(h,w))
        i,j=(w*x).astype(int),(h*y).astype(int)
        a,b=x*w-i,y*h-j
        a,b=a*a*(3-2*a),b*b*(3-2*b)
        return ((1-a)*field[j,i]+a*field[j,(i+1)%w])*(1-b)+b*((1-a)*field[(j+1)%h,i]+a*field[(j+1)%h,(i+1)%w])
    for k,base in palette.items():
        ix,iy=(tile[k]%8)*n,(tile[k]//8)*n
        grit=g.standard_normal(x.shape)
        d=grid[iy:iy+n,ix:ix+n,:3]
        normal=relief[iy:iy+n,ix:ix+n,:3]
        light=.97+.053*grit+.095*noise(8,7)+.035*noise(37,35)
        h=light*.45
        if k in ('oak','honey','blackwood','chestnut'):
            dist=np.hypot((x-.43)*.43,y-.63)
            rings=np.cos(tau*(y*22+.15*np.sin(tau*x)+.24*noise(3,8)+1.8*np.exp(-dist*18)))
            light=.91+.14*rings+.23*noise(2,44)+.068*grit+.12*noise(5,9)
            light*=np.where((dist<.073)|(rings<-.92),.60,1)
            light+=.18*(rings>.90)
            h=light*.96
        elif k in weave:
            thread=np.sin(182*x)*np.sin(193*y)+.53*np.cos(235*x+19*y)
            light=.99+.025*noise(5,5)+.098*thread+.064*grit+.06*noise(8,21)
            h=thread*.1+grit*.026
            # Loom stripes and narrow gilt selvages follow the cut of the panel.
            sel=np.minimum(x,1-x)
            light*=np.where((sel<.096)&(sel>.083),.48,1.)
        elif k=='wicker':
            u=y*15
            v=x*18+.5*(np.floor(u)%2)
            light=.81+.32*np.sin(pi*(u%1))+.13*noise(6,67)+.085*grit
            light*=.7+.38*np.sin(pi*(v%1))
            h=light*1.5
        elif k=='rope':
            light=.86+.25*np.cos(tau*(8*x+6*y))+.075*grit
            h=light
        elif k in glass:
            bands=np.sin(tau*(x*3+.025*np.cos(tau*y)))
            light=.45+.35*np.cos(tau*(x*2-.1))+.22*bands+.14*np.sin(y*tau)
            light+=1.6*np.exp(-((y-.16)/.113)**2)
            h=.02*light
        elif k in metal:
            light=.95+.058*grit+.084*noise(11,18)+.1*noise(29,3)
            h=.5*light
        elif k=='bread':
            light=.68+.29*y+.15*noise(7,5)+.083*grit
            light+=.32*(noise(21,19)>1.12)
            h=light
        elif k=='cheese':
            pores=noise(7,6)
            light*=np.where(pores>1.34,.56,1.)
            h=light
        elif k in ('cherry','pear','rose','petal','leaf','lavender'):
            light*=.58+.61*y
        d[:]=light[...,None]*np.array(base)
        if k in glass:
            d[:]+=np.where(((x<.13)&(x>.104)&(y>.37)&(y<.87))|((x<.83)&(x>.80)&(y>.18)&(y<.42)),.36,0)[...,None]
        if k in weave and k!='ivory':
            d[(sel<.076)&(sel>.061)]=(.74,.395,.097)
        gy,gx=np.gradient(h)
        norm=np.stack((-gx,-gy,np.ones_like(gx)),axis=-1)
        normal[:]=.5+.5*norm/np.linalg.norm(norm,axis=-1)[...,None]
    def image(label,pixels):
        im=bpy.data.images.new("RavenBazaar_"+label,width=n*8,height=n*8,alpha=False)
        if label=='Normal':
            im.colorspace_settings.name='Non-Color'
        im.pixels.foreach_set(np.clip(pixels,.001,1.).ravel())
        im.pack()
        return im
    return image('Albedo',grid),image('Normal',relief)

def finishes():
    base,norm=atlas()
    result=[]
    for title,rough,metalness,emit in [('Handwork',.72,0,0),('Brass',.29,.81,0),('CutGlass',.15,.19,0),('Lantern',.37,0,3.)]:
        mat=bpy.data.materials.new("RavenBazaar_"+title)
        mat.use_nodes=True
        nt=mat.node_tree
        bs=nt.nodes.get('Principled BSDF')
        bs.inputs['Roughness'].default_value=rough
        bs.inputs['Metallic'].default_value=metalness
        if emit:
            bs.inputs['Base Color'].default_value=(1,.522,.096,1)
            bs.inputs['Emission Color'].default_value=(1.,.495,.112,1)
            bs.inputs['Emission Strength'].default_value=emit
        else:
            col=nt.nodes.new('ShaderNodeTexImage')
            col.image=base
            nt.links.new(col.outputs['Color'],bs.inputs['Base Color'])
            if title=='CutGlass':
                bs.inputs['Emission Color'].default_value=(.012,.024,.049,1)
                bs.inputs['Emission Strength'].default_value=1.
            else:
                tex=nt.nodes.new('ShaderNodeTexImage')
                tex.image=norm
                nm=nt.nodes.new('ShaderNodeNormalMap')
                nt.links.new(tex.outputs['Color'],nm.inputs['Color'])
                nt.links.new(nm.outputs['Normal'],bs.inputs['Normal'])
        result.append(mat)
    return result

mats=finishes()
class Kit:
    def __init__(self):
        self.vertices=[]
        self.polygons=[]
        self.slots=[]
        self.uv=[]
        self.smooth=[]
    def point(self,p):
        self.vertices.append(tuple(t*.01 for t in p))
        return len(self.vertices)-1
    def face(self,pts,k,coords,smooth=False):
        self.polygons.append(pts)
        self.smooth.append(smooth)
        self.slots.append(3 if k=='glow' else 2 if k in glass else 1 if k in metal else 0)
        index=tile.get(k,0)
        self.uv.extend([((index%8+.055+u*.89)/8,(index//8+.055+v*.89)/8) for u,v in coords])
    def export(self,name):
        me=bpy.data.meshes.new(name)
        me.from_pydata(self.vertices,[],self.polygons)
        me.update()
        layer=me.uv_layers.new(name="UVMap")
        layer.data.foreach_set('uv',np.asarray(self.uv,dtype=np.float32).ravel())
        used=sorted(set(self.slots))
        for i in used:
            me.materials.append(mats[i])
        me.polygons.foreach_set('material_index',np.array([used.index(i) for i in self.slots],dtype=np.int32))
        me.polygons.foreach_set('use_smooth',np.asarray(self.smooth,dtype=bool))
        assert not me.validate(), name+" supplied invalid polygons"
        me.calc_loop_triangles()
        ob=bpy.data.objects.new(name,me)
        bpy.context.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        bpy.context.view_layer.objects.active=ob
        bpy.context.view_layer.update()
        print('BAZAAR',name,tuple(round(x,4) for x in ob.dimensions),len(me.loop_triangles),'triangles',len(used),'materials',flush=True)
        bpy.ops.export_scene.gltf(filepath=str(OUT/(name+'.glb')),use_selection=True,export_format='GLB',export_animations=False)

def plank(center,size,key,rot=I):
    x,y,z=(n*.5 for n in size)
    o=Vector(center)
    v=[mesh.point(o+rot@Vector((s*x,t*y,u*z))) for u in [-1,1] for s,t in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    for inds in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:
        p=[v[j] for j in inds]
        a,b,c=(Vector(mesh.vertices[i]) for i in p[:3])
        vert=(b-a).length<(c-b).length and key not in weave
        mesh.face(p,key,[(0,0),(0,1),(1,1),(1,0)] if vert else [(0,0),(1,0),(1,1),(0,1)])

def brace(a,b,w,d,key):
    a,b=Vector(a),Vector(b)
    plank((a+b)*.5,((b-a).length,w,d),key,(b-a).to_track_quat('X','Z').to_matrix())

def turn(p,profile,key,n=10,rot=I,smooth=False,stretch=1):
    p=Vector(p)
    rings=[]
    disk=[(cos(tau*i/n),sin(tau*i/n)) for i in range(n)]
    for h,r in profile:
        rings.append([mesh.point(p+rot@Vector((r*x,r*y*stretch,h))) for x,y in disk])
    for j in range(len(rings)-1):
        a,b=rings[j:j+2]
        v,w=j/(len(rings)-1),(j+1)/(len(rings)-1)
        for i in range(n):
            h=(i+1)%n
            mesh.face((a[i],a[h],b[h],b[i]),key,[(i/n,v),((i+1)/n,v),((i+1)/n,w),(i/n,w)],smooth)
    coords=[(.5+.495*x,.5+.495*y) for x,y in disk]
    mesh.face(tuple(reversed(rings[0])),key,list(reversed(coords)))
    mesh.face(tuple(rings[-1]),key,coords)

def rod(a,b,r,k,n=6):
    a,b=Vector(a),Vector(b)
    turn(a,[(0,r),((b-a).length,r)],k,n,Z.rotation_difference((b-a).normalized()).to_matrix())

def ring(p,r,h,k,n=12):
    turn(p,[(0,r),(h,r)],k,n)

def lamp(x,y,z):
    p=Vector((x,y,z))
    turn(p,[(-19,3),(-14,12),(-11,10)],'bronze',8)
    turn(p,[(-12,9.2),(1,11.4),(12,9)],'glow',8)
    for h,r in [(-13,12),(0,13),(11,11)]:
        ring(p+h*Z,r,2,'gold',8)
    for i in range(8):
        a=tau*i/8
        d=Vector((cos(a),sin(a),0))
        rod(p+d*10-Z*12,p+d*12,1,'brass',4)
        rod(p+d*12,p+d*10+Z*12,1,'brass',4)
    turn(p,[(12,13),(15,11),(20,6.2),(23,2)],'bronze',8)
    turn(p,[(20,6.5),(23,5),(25,2)],'gold',8)
    rod(p+Z*25,p+Z*49,1.3,'iron')
    plank(p+Z*45,(6,20,5),'bronze')

def strip(x0,x1,yfront,yback,tone):
    # Folded canvas, a peaked ridge and a rounded scalloped valance.
    profile=[(yback,239),(yback,258),(96,269),(47,287),(5,310),
             (-42,287),(-99,268),(yfront,258),(yfront,239)]
    rings=[]
    for j,(y,z) in enumerate(profile):
        ring=[]
        for i in range(5):
            x=x0+(x1-x0)*i/4
            wave=sin(i*pi*.25)
            dz=-(10 if j in (0,len(profile)-1) else 2.7)*wave
            sag=4.7*(1.-(x/176.)**2)
            ring.append(mesh.point((x,y,z+dz-sag)))
        rings.append(ring)
    inner=[]
    for j,row in enumerate(rings):
        delta=Vector((0,-.78 if j<=1 else .78 if j>=7 else 0,-.76 if 1<=j<=7 else 0))
        inner.append([mesh.point(Vector(mesh.vertices[v])*100+delta) for v in row])
    rim=[(0,0),(1,0),(1,1),(0,1)]
    for j in range(len(profile)-1):
        a,b=rings[j:j+2]
        c,d=inner[j:j+2]
        for i in range(4):
            uv=[(i/4,j/8),(i/4,(j+1)/8),((i+1)/4,(j+1)/8),((i+1)/4,j/8)]
            ix=(a[i],b[i],b[i+1],a[i+1])
            mesh.face(ix,tone,uv)
            mesh.face((c[i+1],d[i+1],d[i],c[i]),tone,list(reversed(uv)))
        mesh.face((b[0],a[0],c[0],d[0]),tone,rim)
        mesh.face((a[4],b[4],d[4],c[4]),tone,rim)
    for i in range(4):
        mesh.face((rings[0][i],rings[0][i+1],inner[0][i+1],inner[0][i]),tone,rim)
        mesh.face((rings[-1][i+1],rings[-1][i],inner[-1][i],inner[-1][i+1]),tone,rim)
    for edge in (rings[0],rings[-1]):
        pos=[Vector(mesh.vertices[v])*100 for v in edge]
        for a,b in zip(pos,pos[1:]):
            brace(a.lerp(b,.068)+Z*.45,b.lerp(a,.068)+Z*.45,.92,1.6,'ochre')


def frame(tone):
    for i in range(11):
        strip(i*32-176,(i+1)*32-176,-133.4,133.4,tone if i%2==0 else 'ivory')
    # A projecting rear beam establishes the local +Y direction on import.
    plank((0,124,246),(11,72,12),'oak')
    for y,z in [(-116,248),(92,256),(0,296)]:
        plank((0,y,z),(340,10,12),'oak')
    for side in (-1,1):
        x=side*151
        lamp(side*142,-107,203)
        plank((x,-76,126),(13,13,252),'chestnut')
        plank((x,92,129),(13,13,258),'oak')
        plank((x,0,280),(12,12,49),'oak')
        for y in (-76,92):
            for z,d,h,m in [(13,18,26,'blackwood'),(24,19,6,'bronze'),(219,17,8,'iron'),(224,17,2,'brass')]:
                plank((x,y,z),(d,d,h),m)
        brace((x,-76,208),(x,-38,255),11,10,'oak')
        brace((x,92,219),(x,50,262),11,10,'oak')
        brace((x,-112,252),(x,0,299),10,11,'honey')
        brace((x,108,261),(x,0,299),10,11,'honey')
        brace((x,-76,211),(x-side*39,-76,251),10,11,'chestnut')
        plank((x,-16,250),(12,208,9),'oak')
        turn((x,0,300),[(0,8),(10,6),(13,9),(18,5),(24,5),(30,.96)],'brass',8)
        # Rear stock shelves leave the middle completely open.
        for z in (35,84,135):
            plank((side*112,94,z),(95,39,6),'honey')
            plank((side*112,73,z),(98,4,7),'oak')
            plank((side*112,70.6,z),(98,1.25,1.57),'brass')
        for dx in (64,159):
            plank((side*dx,103,74),(7,13,148),'chestnut')
    plank((0,-60.5,88),(308,66,6),'blackwood')
    for j in range(4):
        plank((0,-85.625+j*16.75,92.5),(308,16.6,3),'honey' if j%2 else 'chestnut')
    for j in range(16):
        plank((18*j-135,-86,45),(17.7,5,83),'chestnut' if j%2 else 'oak')
    for z in (12,80):
        plank((0,-89,z),(296,6,9),'blackwood')
        plank((0,-92.5,z),(292,1.6,2),'brass')
    for x in (-142,-59,59,142):
        plank((x,-91,48),(10,7,74),'honey')
        for z in (16,79):
            rod((x,-94,z),(x,-96,z),2.4,'bronze',8)
    for side in (-1,1):
        for x in (127,47):
            plank((x*side,-36,44),(10,11,88),'oak')
        for y in (-47,-68):
            plank((side*144,y,45),(5,20.5,85),'chestnut')
    # Embroidered front panel. A brass star and two lozenges rather than text.
    plank((0,-93.5,52),(99,2,75),tone)
    for side in (-1,1):
        plank((side*40,-94.7,52),(1.3,.8,75),'ochre')
        for angle in (-1,1):
            brace((0,-95.6,52+angle*28),(side*27,-95.6,52),1.1,1.7,'brass')
    for i in range(8):
        a=i*tau/8
        brace((0,-96.3,52),(sin(a)*16,-96.3,52+cos(a)*16),1,2.1,'gold')
    rod((0,-97,52),(0,-99,52),6,'brass',10)
    for z in (16,22,80):
        plank((0,-95.1,z),(99,1.3,1.8),'gold' if z==16 else 'ochre')
    # Symmetric footprint including a solid stowage plinth on each side.
    for s in (-1,1):
        x=s*136
        plank((x,-111,5),(45,46,10),'oak')
        for h in (10,25,40):
            plank((x,-111,h+7),(44.8,45,13.6),'chestnut' if h==25 else 'honey')
        for dx in (-19,19):
            plank((x+dx,-132.5,31),(6,3,50),'oak')
        for z in (10,51):
            plank((x,-132.65,z),(45,2.7,3),'bronze')


def flask(x,y,z,k,scale=1.):
    # Bulb centre 5.1cm above the base. Thick foiled foot, flared lip, cork.
    p=Vector((x,y,z))
    def body(profile,tone):
        turn(p,[(h*scale,r*scale) for h,r in profile],tone,10)
    body([(0,2.96),(.72,3.72),(2.7,4.68),(5.15,4.92),(7.3,4.39),(9.25,2.04),(9.55,1.48),(11.98,1.48)],k)
    body([(.12,3.51),(.32,3.72),(.68,3.65)],'brass')
    body([(9.71,1.68),(10.5,1.7)],'gold')
    body([(11.42,1.92),(12.35,1.96)],'brass')
    body([(12.3,1.42),(14,1.64)],'cork')
    # A circlet of incised diamonds on the bulb.
    for i in range(5):
        a=tau*i/5
        for s in (-1,1):
            b=a+s*pi/5
            brace(p+scale*Vector((cos(a)*5.2,sin(a)*5.2,4.38)),
                  p+scale*Vector((cos(b)*4.55,sin(b)*4.55,7.4)),.24*scale,.24*scale,'gold')


def ledger(x,y,z,w,rot,t):
    m=spin(rot)
    for dz in (.65,6.3):
        plank((x,y,z+dz),(w,26,1.2),t,m)
    plank((x,y,z+3.4),(w-1.2,24,4.5),'paper',m)
    plank(Vector((x,y,z+3.5))+m@Vector((-w/2+.65,0,0)),(2.1,26,6.6),t,m)
    for dx in (-1,1):
        for dy in (-1,1):
            plank(Vector((x,y,z+7))+m@Vector((dx*(w/2-1.9),dy*11,0)),(3.9,4,.64),'brass',m)
    plank(Vector((x,y,z+3.4))+m@Vector((0,-12.4,0)),(4,2,7),'gold',m)


def scales(x,y,z):
    root=Vector((x,y,z))
    turn(root,[(0,9),(1.2,11),(3,8),(4,5),(10,3),(13,1.8),(45,1.2),(48,3.6),(53,.5)],'brass',12)
    brace(root+Vector((-22,0,41)),root+Vector((22,0,43)),2,1.8,'gold')
    for s in (-1,1):
        top=root+Vector((22*s,0,42+s))
        pan=top-Z*(26+2*s)
        turn(pan,[(0,3.9),(1,6.9),(5,10.9),(5.6,10.7),(4.9,10.3),(1.5,6.4)],'brass',14)
        for i in range(3):
            a=i*tau/3
            rod(pan+Vector((10.5*cos(a),10.5*sin(a),5)),top,.30,'gold',4)


def vial(x,y,z,k):
    turn((x,y,z),[(0,3),(1,3.8),(10,3.8),(13,1.8),(19,1.65)],k,8)
    ring((x,y,z+17.4),2.15,1.6,'gold',8)
    ring((x,y,z+19),1.53,1.4,'cork',8)


def apothecary():
    for s in (-1,1):
        for z in (87,138):
            for i in range(5):
                vial(s*(78+15*i),91+rng.uniform(-6,6),z,rng.choice(sorted(glass)))
        for x in (95,134):
            turn((x*s,90,38),[(0,11),(8,15),(22,16),(34,9),(37,10)],'rust',10)
    # Gilded mirrored display trays let the player inspect each elixir separately.
    for x,z,w in [(-88,94,49),(-115,101,39)]:
        y=-73 if z==94 else -43
        plank((x,y,(z+94)*.5+.8),(w,20,z-94+1.6),'blackwood')
        plank((x,y-10,z+1.3),(w+1,1.3,2.4),'gold')
    for x in (-111,-65):
        for y in (-83,-65):
            rod((x,y,96),(x,y,108),.85,'brass')
            ring((x,y,108),1.4,2,'gold',7)
    for z in (99,106):
        rod((-111,-83,z),(-65,-83,z),.65,'gold')
    for i,k in enumerate(('emerald','ruby','sapphire')):
        flask(-103+i*15,-73,95.6,k,1.45 if i==1 else 1.22)
    for x,k in [(-125,'sapphire'),(-105,'amber')]:
        flask(x,-43,102.6,k,1.76)
    ledger(69,-49,94,40,.08,'blackwood')
    ledger(67,-49,101.2,34,-.24,'burgundy')
    turn((61,-48,108),[(0,5.6),(1,5.6)],'gold',6)
    scales(107,-63,94)
    for i in range(15):
        ring((rng.uniform(49,84),rng.uniform(-89,-71),94+.22*i),rng.uniform(1.07,1.81),.5,'gold',9)
    # Bound lavender, a pestle and a deep, engraved brass mortar.
    for j in range(14):
        x=-105+rng.uniform(-1,1)
        top=Vector((rng.uniform(-80,-60),rng.uniform(-97,-86),rng.uniform(98.5,102)))
        rod((x,-89,96.2),top,.38,'sage',4)
        turn(top,[(0,1),(6,1.3),(11,.5)],'lavender',5,Matrix.Rotation(1.44,3,'Y'))
    rod((-97,-89,96.2),(-94,-89,96.2),2.2,'rope')
    turn((129,-42,94),[(0,7),(2,7),(3,5),(6,9),(16,11),(16.8,9.2),(7,7),(6,2)],'brass',12)
    rod((128,-42,103),(142,-39,125),2.13,'gold')
    for s in (-1,1):
        for i in range(3):
            flask(s*(125+12*i),-112,54,['sapphire','ruby','emerald'][i],1.23)


def loaf(x,y,z,a=0,scale=1.):
    # Full size 24 by 12 by 9cm. The crown is scored through the darker crust.
    p=Vector((x,y,z))
    m=spin(a)
    turn(p,[(h*scale,r*scale) for h,r in [(0,8.7),(1.8,11.55),(3.2,12),(6,10.6),(8,7.8),(9,3.)]],
         'bread',12,m,True,.5)
    for dx in (-5,0,5):
        o=p+m@Vector((dx*scale,0,(8.94-.026*dx*dx)*scale))
        for s in (-1,1):
            v=o+m@Vector((s*1.35*scale,s*2.8*scale,-1.66*scale))
            brace(o-Z*.18*scale,v,1.4*scale,.36*scale,'flour')


def basket(x,y,z,r):
    # Uplifted lip interlocks the visible woven wall, rolled bindings and handles.
    turn((x,y,z),[(0,r*.71),(r*.52,r*.97),(r*.65,r),(r*.67,r*.9),(r*.28,r*.78)],'wicker',16)
    for h,rr in ((0,.76),(.56,1),(.66,1.02)):
        turn((x,y,z+h*r),[(0,r*(rr-.03)),(.98,r*rr),(2,r*(rr-.03))],'rope',16)
    for s in (-1,1):
        p=Vector((x+s*r*.93,y,z+r*.60))
        for k in (-1,1):
            rod(p+Y*7*k,p+Z*7+Y*6*k,1.1,'rope',5)
        rod(p+Z*7-Y*6,p+Z*7+Y*6,1.1,'rope',5)


def fruit(x,y,z,base):
    basket(x,y,z,21)
    for i in range(18):
        r=16*math.sqrt(i/18)
        a=i*2.399963
        p=Vector((x+r*cos(a),y+r*sin(a),z+21.-.56*r+rng.uniform(-1.2,1.2)))
        tone=base if i%5 else ('pear' if base=='cherry' else 'rust')
        turn(p,[(-3.6,1.98),(-.2,4.61),(2.8,4.18),(4.1,2.81),(3.2,1)],tone,7,spin(a),True)
        rod(p+Z*3.1,p+Vector((1,0,5.7)),.37,'oak',4)
        if i%4==0:
            turn(p+Z*4.6,[(0,.73),(3,1.62),(5.5,.37)],'leaf',4,spin(a)@Matrix.Rotation(1.19,3,'Y'))


def flowers(x,y,z,k):
    turn((x,y,z),[(0,10),(4,15),(16,17),(25,10),(28,10),(30,12)],'rust',10)
    ring((x,y,z+19),16,2,'ochre')
    for i in range(4):
        q=Vector((x,y,z+29))
        f=q+Vector((8*cos(i*2.4),8*sin(i*2.4),24+i*11))
        rod(q,f,.93,'leaf',5)
        for s in (-1,1):
            t=q.lerp(f,.62)
            turn(t,[(0,.7),(8,4),(18,.8)],'leaf',5,spin(s*.42)@Matrix.Rotation(s*1.27,3,'Y'),False,.45)
        m=Matrix.Rotation(.87+.17*i,3,'X')@spin(i*1.6)
        for j in range(10):
            a=j*tau/10
            b=m@spin(a)
            turn(f+b@(X*3),[(0,1.18),(4,2.9),(8,.25)],k,4,b@Matrix.Rotation(1.38,3,'Y'),False,.35)
        turn(f,[(0,5.2),(1,4.9),(3,3.3)],'seed' if k=='petal' else 'ochre',10,m)


def cheese(x,y,z):
    turn((x,y,z),[(0,15),(1.6,16.6),(10.2,16.6),(12,15.1)],'ochre',15)
    turn((x,y,z+12),[(0,13),(9,13),(10,12.6)],'cheese',13)
    plank((x,y,z+27),(22,16,9.8),'cheese',spin(.22))


def harvest(baker):
    for s in (-1,1):
        for j in range(3):
            x=s*(80+j*28)
            turn((x,95,38),[(0,11),(17,13),(37,11)],'wicker',10)
            ring((x,95,71),11.6,2,'rope',10)
            if baker:
                for i in range(3):
                    loaf(x,90,87+i*9,(i-j)*.22)
                if j%2:
                    cheese(x,92,138)
                else:
                    turn((x,95,138),[(0,8),(3,11),(16,12),(25,7),(33,6)],'malachite',10)
            else:
                for i in range(3):
                    vial(x+i*8-8,91,87,'ruby' if s<0 else 'amber')
                turn((x,95,138),[(0,8),(3,11),(17,10),(20,5),(26,7)],'rust',10)
                ring((x,95,157),8.8,4,'rope',10)
    fruit(-135,-111,54,'cherry')
    flowers(136,-111,54,'petal' if baker else 'rose')
    if baker:
        basket(-103,-62,94,28)
        for j in range(3):
            for i in (-1,0,1):
                loaf(-103,-62+i*(14-j*2),106+j*8,.2*i+.21*j,1.1)
        cheese(109,-67,94)
        for j in range(3):
            loaf(67,-72+j*12,94,.12*j)
        plank((67,-76,94.3),(37,23,.63),'paper',spin(.09))
        for j in range(2):
            pos=Vector((-59,-76+j*30,94))
            turn(pos,[(0,8),(5,10.5),(15,11.7),(23,8.5),(30,4),(34,6),(36,7)],'ivory',10,smooth=True)
            turn(pos+Z*29,[(0,5.4),(2,5),(3,5.3)],'rope',10)
            for side in (-1,1):
                rod(pos+Z*30,pos+Z*22+Vector((side*3,-10,0)),.54,'rope',4)
    else:
        fruit(71,-69,94,'pear')
        fruit(-73,-64,94,'cherry')
        fruit(-118,-63,94,'purple')
        basket(117,-62,94,21)
        for j in range(9):
            f=Vector((117, -62, 109))+Vector((cos(j*2.4),sin(j*2.4),0))*14*(j/9)**.5
            m=spin(j*2.4)@Matrix.Rotation(j*.12,3,'Y')
            turn(f,[(-9,.38),(9,4.1),(13,3)],'rust',7,m)
            turn(f+m@(Z*11),[(0,1.1),(7,3),(12,.7)],'leaf',5,m)
        for i in range(2):
            turn((-88+i*166,-113,0),[(0,10),(10,15),(27,15),(37,10),(42,8)],'rust',11)
            ring((-88+i*166,-113,39),10,3,'rope')


def cloth():
    colors=('burgundy','malachite','violet','ivory','ochre','blue')
    for s in (-1,1):
        for i in range(6):
            x=s*(76+i*15)
            for j in range(3):
                y=89+(j%2)*4
                k=colors[(i+j)%len(colors)]
                ring((x,y,38+j*49),6.91,40,k,10)
                for h in [4,32]:
                    ring((x,y,38+j*49+h),7.2,2,'gold',10)
        for i in range(4):
            k=colors[(i+2*s)%len(colors)]
            for dx in (-15,15):
                p=(s*132+dx,-91,60.45+13*i)
                turn(p,[(0,6.41),(42,6.41)],k,10,Matrix.Rotation(pi/2,3,'X'))
        for i in range(5):
            x,y,z=s*109,-58,97+6*i
            m=spin(rng.uniform(-.13,.13))
            plank((x,y,z),(55,43,6),colors[(i+s)%len(colors)],m)
            for h in (-1,1):
                plank(Vector((x,y,z))+m@Vector((h*20,0,.26)),(1.74,44,6.5),'ochre',m)
    for i in range(5):
        x=-106+i*53
        t=colors[i]
        length=56+(i%3)*8
        plank((x,112,226-length*.5),(47,3,length),t)
        for j in (-1,1):
            plank((x+18*j,110,226-length*.5),(1.7,2,length),'ochre')
            for d in (-1,1):
                brace((x,110,201+12*d),(x+12*j,110,201),1.8,2,'gold')
    plank((0,112,226),(302,7,7),'oak')
    for x in (-127,127):
        rod((x,112,226),(x,91,255),1.45,'bronze')


for index,(title,pattern) in enumerate([('Apothecary','burgundy'),('Bakery','ivy'),('Produce','ochre'),('Textiles','blue')]):
    mesh=Kit()
    rng.seed(9237+index)
    frame(pattern)
    if title=='Apothecary':
        apothecary()
    elif title=='Textiles':
        cloth()
    else:
        harvest(title=='Bakery')
    mesh.export('Market_'+title)
mesh=Kit()
flask(0,0,-5.1,'sapphire')
mesh.export('Market_Sapphire')
mesh=Kit()
loaf(0,0,-4.5)
mesh.export('Market_Loaf')
