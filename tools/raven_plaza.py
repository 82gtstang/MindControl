"""The well of the Golden Hart, rain-washed pavement and heraldic cloth.

Run Blender in background with --python-exit-code 1 -P tools/raven_plaza.py -- OUTDIR.
Lengths here are in metres. Water discs, ripples and droplets are supplied by the game.
"""
from math import tau, sin, cos, pi, sqrt
from pathlib import Path
from random import Random
import sys
import json
import struct

import bpy
import numpy as np
from mathutils import Vector

out=Path(sys.argv[sys.argv.index("--")+1]).resolve()
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng=Random(82411)
u=rng.uniform
gen=np.random.default_rng(86803)
up=Vector((0,0,1))


def radial(t,r=1,z=0):
    return Vector((r*cos(t),r*sin(t),z))


def material(label,rough,metal=0.,color=(1.,1.,1.)):
    m=bpy.data.materials.new("Mkt_"+label)
    m.use_nodes=True
    s=m.node_tree.nodes.get("Principled BSDF")
    s.inputs['Base Color'].default_value=(*color,1.)
    s.inputs['Roughness'].default_value=rough
    s.inputs['Metallic'].default_value=metal
    return m


def raster(m,rgb,bump=None):
    graph=m.node_tree
    shader=graph.nodes.get("Principled BSDF")
    def tex(pixels,suffix):
        h,w=pixels.shape[:2]
        image=bpy.data.images.new(m.name+'_'+suffix,w,h,alpha=False)
        if suffix=='Normal':image.colorspace_settings.name='Non-Color'
        pix=np.ones((h,w,4),np.float32)
        pix[:,:,:3]=np.clip(pixels,0.,1.)
        image.pixels.foreach_set(pix.ravel())
        image.pack()
        t=graph.nodes.new("ShaderNodeTexImage")
        t.image=image
        t.location=(-560,280 if suffix=='Color' else -140)
        return t.outputs['Color']
    graph.links.new(tex(rgb,'Color'),shader.inputs['Base Color'])
    if bump is None:return
    dy,dx=[(np.roll(bump,1,i)-np.roll(bump,-1,i))*.5 for i in (0,1)]
    normal=np.stack((dx,dy,np.ones_like(dx)),axis=-1)
    normal*=.5/np.sqrt(1.+dx*dx+dy*dy)[...,None]
    node=graph.nodes.new("ShaderNodeNormalMap")
    node.location=(-220,-140)
    graph.links.new(tex(normal+.5,'Normal'),node.inputs['Color'])
    graph.links.new(node.outputs['Normal'],shader.inputs['Normal'])


def noise(x,y,nx,ny=None):
    # Wrap both axes, including tangent-space derivatives at tile boundaries.
    ny=ny or nx
    tex=gen.normal(0,1,(ny,nx)).astype('f')
    xx,yy=x*nx,y*ny
    i,j=xx.astype(np.int32),yy.astype(np.int32)
    fx,fy=xx-i,yy-j
    fx,fy=(a*a*(3.-2.*a) for a in (fx,fy))
    return (((1-fx)*tex[j,i]+fx*tex[j,(i+1)%nx])*(1-fy)+
            ((1-fx)*tex[(j+1)%ny,i]+fx*tex[(j+1)%ny,(i+1)%nx])*fy).astype('f')


def cobbles():
    # Unequal courses of individually coloured, rounded, chipped basalt setts.
    n=1536
    y,x=np.mgrid[:n,:n].astype('f')/n
    coarse=noise(x,y,6)
    undulate=noise(x,y,16)
    grit=noise(x,y,158)
    grain=gen.standard_normal(x.shape).astype('f')
    chips=noise(x,y,345)
    xx=(x+.0014*noise(x,y,17)+.00074*grit+.00045*chips)%1.
    yy=(y+.0011*noise(x,y,14)+.00067*noise(x,y,137)+.00042*chips)%1.
    heights=gen.uniform(.74,1.26,19)
    row=np.cumsum(np.r_[0,heights])/sum(heights)
    variation=np.zeros_like(x)
    tint=np.zeros_like(x)
    edge=np.zeros_like(x)
    for i in range(len(heights)):
        active=(yy>=row[i])&(yy<row[i+1])
        cols=gen.uniform(.69,1.26,gen.integers(11,15))
        borders=np.cumsum(np.r_[0,cols])/sum(cols)
        k=(xx[active]+.043*(i%2))%1.
        c=np.searchsorted(borders,k,side='right')-1
        variation[active]=gen.uniform(.61,1.42,len(cols))[c]
        tint[active]=gen.uniform(-1.,1.,len(cols))[c]
        radius=gen.uniform(.005,.013,len(cols))[c]
        dx=np.minimum(k-borders[c],borders[c+1]-k)-radius
        dy=np.minimum(yy[active]-row[i],row[i+1]-yy[active])-radius
        edge[active]=(np.minimum(np.maximum(dx,0.),np.maximum(dy,0.))+radius-
                      np.hypot(np.minimum(dx,0.),np.minimum(dy,0.)))
    edge=edge*n-grain*.38-np.maximum(chips-.77,0.)*1.25
    t=np.clip((edge-1.1)/6.,0.,1.)
    bound=np.clip((edge-1.)/2.,0.,1.)
    lum=(.89+.065*coarse+.061*undulate+.10*grit+.10*grain+.084*chips)
    lum*=variation*(.184+.51*bound+.31*t)
    grey=lum[:,:,None]*np.array([.208,.198,.187],dtype='f')
    grey*=1.+tint[:,:,None]*np.array([.146,.019,-.17],dtype='f')
    grey+=.010*np.maximum(0.,grain-1.7)[:,:,None]
    height=(3.85*t*(2.-t)+.34*bound+.47*noise(x,y,56)+.27*grit+.14*chips+.073*grain)
    m=material('RainSetts',.293)
    raster(m,grey,height)
    return m


def dressed(name,color,n=768,rough=.59,metal=0.):
    y,x=np.mgrid[:n,:n].astype('f')/n
    grain=gen.normal(0.,1.,x.shape).astype('f')
    slab=noise(x,y,5,8)
    vein=noise(x,y,8,42)
    speckle=noise(x,y,148)
    striation=np.abs(np.sin((y*27.+.18*vein+.26*slab)*tau))
    pits=(speckle>1.4)&(vein<0)
    lum=.94+.117*slab+.088*vein+.074*speckle+.109*grain-.34*pits+.062*striation
    rgb=lum[...,None]*np.array(color,dtype='f')
    if metal:
        patina=np.clip((slab+vein-1.4)*.35,0.,.86)[...,None]
        rgb=rgb*(1.-patina)+patina*(.08,.168,.122)
    m=material(name,rough,metal)
    raster(m,rgb,(.055*grain+.155*speckle-.38*pits+.11*striation+.25*vein)*(.36 if metal else 1))
    return m


class Mesh:
    def __init__(self,name):
        self.name=name
        self.pts=[]
        self.polys=[]
        self.mats=[]
        self.indices=[]
        self.smooth=[]
        self.uv=[]

    def vertex(self,p):
        self.pts.append(tuple(p))
        return len(self.pts)-1

    def face(self,ids,m,uv,smooth=False):
        assert len(ids)==len(uv) and len(set(ids))==len(ids)
        if m not in self.mats:self.mats.append(m)
        self.polys.append(ids)
        self.indices.append(self.mats.index(m))
        self.smooth.append(smooth)
        self.uv.extend(uv)

    def turn(self,profile,m,n=48,origin=(0,0,0),tiles=1.,lobes=0,flute=0.):
        # Closed pole fans eliminate collapsed quads at centres. Separate UV
        # coordinates on the end loops avoid a streak down the back of each rim.
        center=Vector(origin)
        rings=[]
        for row in profile:
            r,z=row[:2]
            a=row[2] if len(row)>2 else flute
            rings.append([self.vertex(center+radial(tau*i/n,r*(1+a*cos(tau*lobes*i/n)),z))
                          for i in range(n if r else 1)])
        h=0.
        period=max(1,round(tau*max(p[0] for p in profile)/tiles))
        for j,(a,b) in enumerate(zip(rings,rings[1:])):
            d=Vector(profile[j][:2])-Vector(profile[j+1][:2])
            new=h+d.length/tiles
            for i in range(n):
                k=(i+1)%n
                l,r=period*i/n,period*(i+1)/n
                if len(a)==1:
                    self.face((a[0],b[k],b[i]),m,[((l+r)*.5,h),(r,new),(l,new)])
                elif len(b)==1:
                    self.face((a[i],a[k],b[0]),m,[(l,h),(r,h),((l+r)*.5,new)])
                else:
                    self.face((a[i],a[k],b[k],b[i]),m,[(l,h),(r,h),(r,new),(l,new)],abs(d.y)>abs(d.x)*.15)
            h=new

    def tube(self,points,w,m,n=6,ref=up):
        previous=None
        at=0.
        for i,p in enumerate(points):
            d=(points[min(len(points)-1,i+1)]-points[max(0,i-1)]).normalized()
            tangent=ref.cross(d).normalized()
            across=d.cross(tangent)
            r=w[i] if isinstance(w,list) else w
            ring=[self.vertex(p+(tangent*cos(tau*j/n)+across*sin(tau*j/n))*r) for j in range(n)]
            if previous is not None:
                end=at+(p-points[i-1]).length
                for j in range(n):
                    k=(j+1)%n
                    self.face((previous[j],previous[k],ring[k],ring[j]),m,[(0,at),(.056,at),(.056,end),(0,end)],True)
                at=end
            previous=ring

    def export(self,budget):
        me=bpy.data.meshes.new(self.name)
        me.from_pydata(self.pts,[],self.polys)
        me.update()
        uv=me.uv_layers.new(name="UVMap")
        uv.data.foreach_set("uv",np.array(self.uv,dtype='f').ravel())
        for m in self.mats:me.materials.append(m)
        me.polygons.foreach_set("material_index",np.asarray(self.indices,np.int32))
        me.polygons.foreach_set("use_smooth",np.asarray(self.smooth,bool))
        me.calc_loop_triangles()
        n=len(me.loop_triangles)
        assert n<=budget and all(f.area>1.e-10 for f in me.loop_triangles),(self.name,n)
        assert not me.validate(),self.name
        ob=bpy.data.objects.new(self.name,me)
        bpy.context.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        bpy.context.view_layer.objects.active=ob
        bpy.context.view_layer.update()
        filepath=out/(self.name+'.glb')
        bpy.ops.export_scene.gltf(filepath=str(filepath),export_format='GLB',use_selection=True,
                                  export_materials='EXPORT',export_yup=True,export_tangents=True)
        with filepath.open('rb') as f:
            head=f.read(20)
            doc=json.loads(f.read(struct.unpack('<I',head[12:16])[0]))
        assert len(doc['nodes'])==len(doc['meshes'])==1
        primitives=doc['meshes'][0]['primitives']
        assert len(primitives)==len(self.mats) and all('TEXCOORD_0' in p['attributes'] for p in primitives)
        print(f'PLAZA {self.name}  {n} triangles  {len(self.mats)} slots  {tuple(round(v,3) for v in ob.dimensions)} m',flush=True)
        return ob


def apron():
    pavement=Mesh('Market_Cobbles')
    sets=cobbles()
    # Use tangent-mapped pavement with a smooth walkable surface. Inlay bands
    # are coplanar, sharing their circular edges with the adjoining courses.
    n=160
    base=[pavement.vertex(radial(tau*i/n,19.50,0)) for i in range(n)]
    center=pavement.vertex((0,0,.12))
    foot=pavement.vertex((0,0,0))
    courses=[(4.31,sets),(4.49,ashlar),(4.522,brass),(4.67,ashlar),
             (10.94,sets),(11.08,ashlar),(18.97,sets),(19.05,brass),(19.50,ashlar)]
    def coord(idx):
        x,y,z=pavement.pts[idx]
        return ((x+.4)/4.8,(y+.7)/4.8)
    prev=None
    for r,m in courses:
        ring=[pavement.vertex(radial(tau*i/n,r,.12)) for i in range(n)]
        for i in range(n):
            k=(i+1)%n
            ids=(center,ring[i],ring[k]) if prev is None else (prev[i],ring[i],ring[k],prev[k])
            if m==sets:uv=[coord(j) for j in ids]
            else:uv=[(i*.46,.0),(i*.46,.23),((i+1)*.46,.23),((i+1)*.46,.0)]
            pavement.face(ids,m,uv)
        prev=ring
    for i in range(n):
        k=(i+1)%n
        pavement.face((base[i],base[k],ring[k],ring[i]),ashlar,[(0,0),(.62,0),(.62,.12),(0,.12)])
        pavement.face((base[k],base[i],foot),ashlar,[(0,.5),(.1,.5),(.4,0)])
    pavement.export(3400)


ashlar=dressed("SpringLimestone",(.397,.338,.29),1024)
brass=dressed("SpringGilt",(.726,.388,.132),384,.285,.8)
apron()


def botany():
    # Stem, five leaf pigments, three petal ramps and a honey-coloured eye.
    rgb=np.ones((256,256,3),'f')
    y,x=np.mgrid[:64,:64]/63.
    for i,tint in enumerate(((.064,.13,.015),(.028,.147,.019),(.112,.218,.028),(.155,.262,.057),
                             (.033,.089,.014),(.079,.226,.054),(.77,.012,.017),(.85,.03,.082),
                             (.77,.008,.023),(.88,.415,.046),(.93,.764,.495),(.91,.08,.397),
                             (.94,.365,.655),(.718,.051,.21),(.497,.051,.715))):
        lum=(.30+.87*y+.22*np.abs(.5-x)+.068*gen.standard_normal((64,64)))
        if i<=5:
            lum+=.19*(np.abs(x-.5)<.047)+.06*np.cos((y-np.abs(x-.5)*.51)*tau*8.)
        else:
            lum+=.15*np.sin(pi*x)+.07*np.cos((x+.13*y)*tau*6)
        rgb[(i//4)*64:(i//4+1)*64,(i%4)*64:(i%4+1)*64]=lum[...,None]*np.array(tint)
    m=material('DogRoses',.57)
    raster(m,rgb)
    return m


def petal_uv(slot,x,y):
    return ((slot%4+.07+.86*x)*.25,(slot//4+.07+.86*y)*.25)


def urn(ob,center,leaf):
    ob.turn([(0,0),(.37,0),(.39,.044),(.38,.095),(.31,.134),(.28,.20),(.24,.286),
             (.25,.33),(.285,.36),(.39,.51),(.389,.535),(.346,.56),(.37,.6),
             (.399,.62),(.395,.672),(.34,.672),(.317,.54),(0,.54)],ashlar,20,center,.76)
    ob.turn([(.278,.33),(.299,.35),(.299,.375),(.287,.382)],brass,20,center)
    ob.turn([(.355,.566),(.37,.576),(.37,.595)],brass,20,center)
    # Tangled clusters of folded, pointed leaves arc over the rims.
    def blade(at,along,width,bow,slot):
        axis=up.cross(along).normalized()*width
        tip=at+along
        mid=at+along*.5+up*bow
        p=[at,mid-axis,tip,mid+axis,mid+up*width*.46]
        k=[ob.vertex(v) for v in p]
        tex=[petal_uv(slot,x,y) for x,y in ((.5,0),(0,.5),(.5,1),(1,.5),(.5,.5))]
        for j in range(4):
            order=(j,(j+1)%4,4)
            ob.face(tuple(k[i] for i in order),leaf,[tex[i] for i in order])
        ob.face((k[3],k[2],k[1],k[0]),leaf,tex[3::-1])
    for i in range(108):
        a=i*2.39996
        r=u(.04,.28)
        start=center+radial(a,r,.56+u(0,.17))
        blade(start,radial(a+u(-.6,.6),u(.155,.32),.38-r*u(.7,2.25)),u(.042,.088),u(.065,.16),rng.randint(1,5))
    for i in range(7):
        a=i*tau/7+u(-.3,.3)
        for j in range(5):
            v=center+radial(a,.386+.031*j,.71-.061*j)
            blade(v,radial(a+(-1)**j, .115,-.105),.043,.033,2+j%4)
    for i in range(24):
        az=i*2.39996
        rr=sqrt((i+.3)/24.)
        bud=center+radial(az,rr*.447,1.195-rr*.28+u(-.087,.077))
        start=center+radial(az,rr*.17,.54)
        axis=(bud-start).normalized()
        side=axis.cross(Vector((0,1,0))).normalized()
        across=axis.cross(side)
        # Crossed triangular stem with a leaf at its upper node.
        for j in range(3):
            a=j*tau/3
            b=(j+1)*tau/3
            va=(side*cos(a)+across*sin(a))*.007
            vb=(side*cos(b)+across*sin(b))*.007
            ob.face(tuple(ob.vertex(t) for t in (start+va,start+vb,bud+vb,bud+va)),leaf,
                    [petal_uv(0,x,y) for x,y in ((0,0),(1,0),(1,1),(0,1))])
        blade(bud-axis*.145,radial(az+.76,.104,.084),.047,.021,rng.randint(1,3))
        size=u(.061,.093)
        color=rng.choice((6,7,6,8,6,8,7,6,6,8))
        for ring in range(2):
            scale=size*(1. if not ring else .65)
            offset=az+ring*.74
            base=bud-axis*size*.72
            ids=[]
            for k in range(10):
                angle=k*tau/10+offset
                p=bud+(side*cos(angle)+across*sin(angle))*scale*(1. if k%2 else .675)
                p+=axis*size*(.48*ring+(.45 if k%2 else .252))
                ids.append(ob.vertex(p))
            tip=ob.vertex(base)
            inner=ob.vertex(bud+axis*size*(.34+ring*.41))
            for k in range(10):
                ob.face((tip,ids[(k+1)%10],ids[k]),leaf,
                        [petal_uv(color,x,y) for x,y in ((.5,0),(1,1),(0,1))])
                ob.face((ids[k],ids[(k+1)%10],inner),leaf,
                        [petal_uv(color,x,y) for x,y in ((0,1),(1,1),(.5,.43 if ring else .19))])


def tracery(ob):
    # An architrave of raised fleurs-de-lis over dark, recessed ogee panels.
    for i in range(20):
        a=tau*i/20.
        normal=radial(a)
        def site(x,z,depth):
            return radial(a+x/2.50,2.50+depth,z)
        panel=[(-.31,.244),(-.31,.489),(-.246,.628),(-.147,.719),(0,.811),
               (.147,.719),(.246,.628),(.31,.489),(.31,.244)]
        ids=[ob.vertex(site(x,z,.024)) for x,z in panel]
        mid=ob.vertex(site(0,.476,.015))
        for j in range(len(ids)):
            k=(j+1)%len(ids)
            ob.face((mid,ids[k],ids[j]),shadow,[(.5,.35),panel[k],panel[j]],True)
        ob.tube([site(x,z,.039) for x,z in panel],.034,ashlar,6,normal)
        ob.tube([site(x*.929,z*.947,.042) for x,z in panel],.0095,brass,4,normal)
        ob.tube([site(.361,z,.03) for z in (.194,.253,.703,.786)],
                [.064,.04,.039,.07],ashlar,6,normal)
        for branch in (0,-1,1):
            # A real raised spine catches light at oblique viewing angles.
            path=[(0,.271,0.),(.002,.423,.045),(.001,.577,.087),(0,.692,0.)] if not branch else [
                (0,.272,0.),(.063*branch,.416,.048),(.177*branch,.485,.084),(.213*branch,.400,0.)]
            prev=[]
            for j,(x,z,w) in enumerate(path):
                x0,z0,_=path[max(0,j-1)]
                x1,z1,_=path[min(len(path)-1,j+1)]
                d=Vector((z1-z0,x0-x1)).normalized()*w
                row=[ob.vertex(site(x+d.x*k,z+d.y*k,.047 if k else .099)) for k in (-1,0,1)] if w else [ob.vertex(site(x,z,.047))]
                if j:
                    for k in (0,1):
                        if len(prev)==1:
                            face=(prev[0],row[k+1],row[k])
                        elif len(row)==1:
                            face=(prev[k],prev[k+1],row[0])
                        else:
                            face=(prev[k],prev[k+1],row[k+1],row[k])
                        ob.face(face,ashlar,[(0,0),(.1,0),(.1,.15),(0,.15)][:len(face)])
                prev=row
        ob.tube([site(x,.342,.081) for x in (-.087,0,.087)],.018,brass,5,normal)


def fountain():
    ob=Mesh('Market_RoyalFountain')
    # Broad battered plinth, hollow central basin and rolled coping.
    ob.turn([(0,0),(2.694,0),(2.72,.064),(2.708,.145),(2.664,.184),(2.553,.185),
             (2.565,.223),(2.512,.245),(2.50,.25),(2.50,.799),(2.575,.827),
             (2.58,.853),(2.642,.884),(2.675,.912),(2.689,.958),(2.657,.997),
             (2.568,1.013),(2.406,1.012),(2.348,.996),(2.303,.969),(2.301,.918),
             (2.272,.242),(0,.242)],ashlar,80,tiles=1.67)
    for r,z in ((2.58,.848),(2.569,.194)):
        ob.turn([(r-.012,z-.012),(r+.006,z-.012),(r+.006,z+.012),(r-.012,z+.012)],brass,80)
    tracery(ob)
    # Column and two bowls. Lips are separate from the animated water.
    ob.turn([(.91,.234),(.91,.87),(.855,.965),(.716,.976),(.704,1.085),(.664,1.135),
             (.483,1.20),(.415,1.446),(.479,1.681),(.555,1.745),(.633,1.78),(.632,1.86)],
            ashlar,48)
    ob.turn([(.472,1.629),(.49,1.66),(.544,1.68),(.531,1.72),(.439,1.73)],brass,48)
    ob.turn([(0,1.781),(.627,1.781),(.791,1.851,.028),(.994,1.994,.027),
             (1.214,2.179,.018),(1.301,2.31),(1.301,2.35),(1.374,2.385),(1.371,2.435),
             (1.325,2.48),(1.24,2.48),(1.179,2.30),(.99,2.161),(0,2.161)],
            ashlar,72,tiles=1.48,lobes=18)
    ob.turn([(1.301,2.31),(1.32,2.319),(1.32,2.342),(1.299,2.357)],brass,72)
    ob.turn([(.506,2.151),(.496,2.514),(.389,2.594),(.281,2.64),(.247,2.761),
             (.236,2.862),(.276,2.993),(.351,3.04),(.357,3.104)],ashlar,36)
    ob.turn([(.291,2.994),(.328,3.005),(.347,3.025),(.31,3.038)],brass,36)
    ob.turn([(0,3.078),(.35,3.078),(.48,3.16,.024),(.617,3.28,.02),
             (.686,3.467),(.74,3.487),(.743,3.54),(.687,3.584),
             (.623,3.584),(.595,3.471),(.51,3.361),(0,3.361)],ashlar,48,lobes=12)
    ob.turn([(.681,3.44),(.714,3.45),(.72,3.48),(.685,3.485)],brass,48)
    ob.turn([(.273,3.352),(.262,3.603),(.149,3.665),(.109,3.715),
             (.215,3.843),(.183,3.918),(.109,4.037),(.064,4.107),(.023,4.107),(.023,3.833)],brass,24)
    rose=petals
    for i in range(4):
        urn(ob,radial(tau*(i+.5)/4.,3.252),rose)
    assert max(sqrt(x*x+y*y) for x,y,z in ob.pts)<4.05
    ob.export(31500)


petals=botany()
shadow=dressed("Recess",(.099,.083,.065),384)
fountain()


def cascade():
    # Static sheaths for the moving waterfall material. Equal vertical UV
    # distances let a single panner scroll continuously across all tiers.
    ob=Mesh('Market_Cascade')
    flow=material("SilverSpray",.168,.21,(.48,.697,.756))
    shader=flow.node_tree.nodes.get("Principled BSDF")
    shader.inputs['IOR'].default_value=1.333
    shader.inputs['Transmission Weight'].default_value=.61
    for count,r0,r1,z0,z1,lift,thick in ((36,1.315,1.95,2.48,.866,.044,.047),
                                       (21,.68,1.055,3.583,2.415,.039,.037),
                                       (7,.035,.413,4.08,3.53,.312,.034)):
        for i in range(count):
            az=(i+u(-.305,.305))*tau/count
            span=r1+u(-.174,.101)-r0
            rnd=u(.65,1.23)
            width=thick*u(.38,1.38)
            curve=[]
            w=[]
            for k in range(8):
                p=k/7.
                z=z0+(z1-z0)*p*p+4.*lift*rnd*p*(1.-p)
                radius=r0+span*p
                angle=az+.014*sin(k*.67+i)
                curve.append(radial(angle,radius,z))
                w.append(width*(1.32-.85*p+.19*cos(k*1.39+i)))
            ob.tube(curve,w,flow,n=4,ref=radial(az+pi*.5))
            if i%3!=2 and count>8:
                # Catch light where thinner broken threads shear off a fall.
                fork=[v+radial(az+1.85,.009+.009*k,.019*cos(k*.62)) for k,v in enumerate(curve)]
                widths=[.038,.022,.012,.007,.013,.009,.006,.016]
                ob.tube(fork,widths,flow,n=3,ref=radial(az+pi*.5))
    ob.export(5500)


def heraldry():
    # Stitched double band and the winged lightning of the royal household.
    h,w=1024,512
    y,x=np.mgrid[:h,:w].astype('f')
    x=x/w*2.-1.
    y=y/h*4.
    warp=.065*np.cos(x*tau*58)+.072*np.sin(y*tau*45)
    grain=gen.standard_normal(x.shape).astype('f')
    tone=1.03+.109*np.sin(11.*x+np.sin(y*4.)*.5)+warp+.066*grain
    rgb=tone[...,None]*np.array((.009,.034,.144),'f')
    # The hem is a shallow swallow point.
    t=y-.83*np.abs(x)
    d=np.minimum(np.minimum(t*.79,1.-np.abs(x)),4.-y)
    gold=np.logical_or(np.logical_and(d>.045,d<.079),np.logical_and(d>.113,d<.129))
    for offset in (-.6,0.,.6):
        gold |= (np.abs(x-offset)+np.abs(y-3.74)<.096)
    gold |= (np.abs(x)+np.abs(y-.397)<.13)
    # Profile vertices use the crest's local half-width and height.
    def shape(pts,xx=x):
        inside=np.zeros_like(x,dtype='?')
        for a,b in zip(pts,pts[1:]+pts[:1]):
            if abs(a[1]-b[1])<1.e-6:continue
            inside^=((y>a[1])!=(y>b[1]))&(xx<(a[0]+(y-a[1])*(b[0]-a[0])/(b[1]-a[1])))
        return inside
    gold |= shape([(.18,3.261),(-.261,2.226),(-.077,2.258),(-.212,1.916),
                   (-.058,1.959),(-.221,1.109),(.307,2.12),(.084,2.08),(.236,2.488),(.081,2.432)])
    wing=[(.191,2.483),(.346,2.707),(.482,2.792),(.692,2.859),(.822,3.116),
          (.787,2.76),(.679,2.606),(.546,2.532),(.428,2.53),(.489,2.45),
          (.718,2.491),(.60,2.323),(.48,2.299),(.342,2.39),(.404,2.198),
          (.292,2.271)]
    gold |= shape(wing,np.abs(x))
    gold |= shape([(.295,1.948),(.497,1.834),(.736,1.883),(.488,1.702),
                   (.614,1.501),(.348,1.658),(.183,1.575)],np.abs(x))
    gold |= (np.abs(np.hypot(x,y-2.20)-.694)<.014)
    gold |= ((np.abs(x)<.032)&(np.abs(y-1.039)<.148))
    gold |= np.logical_and(np.abs(x)<.08,np.abs(np.abs(y-.922)-np.abs(x))<.031)
    cog=.82+warp*.82+.075*grain+.125*np.cos(x*23.+y*3.)
    rgb[gold]=(cog[:,:,None]*np.array((.927,.522,.113),'f'))[gold]
    m=material("BlueStandard",.674)
    raster(m,rgb,1.46*gold+.379*warp+.075*grain)
    return m


def pennant():
    ob=Mesh('Market_Pennant')
    cloth=heraldry()
    cols,rows=24,14
    grid=[]
    tex=[]
    for j in range(rows+1):
        row=[]
        uv=[]
        for i in range(cols+1):
            x=2.*i/cols-1.
            f=j/rows
            t=(1.-f)*.83*abs(x)+4.*f
            v=-.086-.08*(1.-f)+(.036+.035*(1.-f))*cos(x*11.+2.*f+.35*sin(f*5))
            z=t*.619
            row.append(ob.vertex((x*.617+.032*(1-f),v,z)))
            uv.append((i/cols,t*.25))
        grid.append(row)
        tex.append(uv)
    back=[ob.vertex((x,y+.004,z)) for x,y,z in ob.pts[:]]
    for j in range(rows):
        for i in range(cols):
            face=(grid[j][i],grid[j][i+1],grid[j+1][i+1],grid[j+1][i])
            uv=[tex[j][i],tex[j][i+1],tex[j+1][i+1],tex[j+1][i]]
            ob.face(face,cloth,uv,True)
            ob.face(tuple(back[k] for k in reversed(face)),cloth,uv[::-1],True)
    # Riveted suspension rail, hammered finials and three embroidered tabs.
    def rod(y,z,profile):
        ring=[]
        for x,r in profile:
            new=[ob.vertex((x,y+r*cos(tau*i/12),z+r*sin(tau*i/12))) for i in range(12)]
            if ring:
                for j in range(12):
                    k=(j+1)%12
                    ob.face((ring[j],ring[k],new[k],new[j]),brass,[(0,0),(.07,0),(.07,.19),(0,.19)],True)
            ring=new
    rod(0,2.55,[(-.795,.007),(-.73,.068),(-.685,.039),(-.656,.053),(-.639,.029),
                (.639,.029),(.656,.053),(.685,.039),(.73,.068),(.795,.007)])
    for x in (-.604,.0,.604):
        v=-.086+.036*cos(x/.617*11.+2.+.35*sin(5.))
        ob.tube([Vector((x,k,z)) for k,z in ((v,2.423),(v,2.483),(-.046,2.555),(0.,2.605),
                                            (.044,2.56),(.062,2.502),(.145,2.49))],.023,brass,8,Vector((1,0,0)))
    ob.export(1900)


cascade()
pennant()


def hanging_garden():
    # Three hammered baskets on a shared rail. Local Y=0 sits on the
    # facade, Z=0 is the underside of the baskets. The ivy trails below it.
    ob=Mesh('Market_Flowers')
    side=Vector((1,0,0))
    front=Vector((0,-1,0))

    def face(points,uv,slot):
        ob.face(tuple(ob.vertex(p) for p in points),petals,
                [petal_uv(slot,x,y) for x,y in uv])

    def ivy(base,delta,r):
        slot=rng.randint(1,5)
        perp=delta.cross(front)
        if perp.length<.03:perp=side
        perp=perp.normalized()*r
        ridge=base+delta*.36+front*r*.61
        a,b=base+delta*.36-perp,base+delta*.36+perp
        tip=base+delta
        face((base,b,ridge),[(.5,.06),(1,.37),(.5,.42)],slot)
        face((b,tip,ridge),[(1,.37),(.5,1.),(.5,.42)],slot)
        face((tip,a,ridge),[(.5,1.),(0,.37),(.5,.42)],slot)
        face((a,base,ridge),[(0,.37),(.5,.06),(.5,.42)],slot)
        face((base,a,tip,b),[(.5,.06),(0,.37),(.5,1.),(1,.37)],slot)

    def bloom(p,axis,r,color):
        # Folds on both the lower and the visible side of every flower read
        # as petal cups from the street and from the balcony above.
        a=axis.cross(up).normalized()
        b=axis.cross(a)
        offset=u(-.3,.3)
        rim=[]
        for k in range(10):
            t=tau*k/10+offset
            rim.append(p+(a*cos(t)+b*sin(t))*r*(.61 if k%2 else 1.)+axis*(.012 if k%2 else .024))
        for k in range(10):
            s,e=rim[k],rim[(k+1)%10]
            face((p+axis*.014,s,e),[(.5,.28),(0,.98),(1,.98)],color)
            face((p-axis*.052,e,s),[(.5,.01),(1,.86),(0,.86)],color)
        face((p+axis*.019+a*r*.21,p+axis*.019+b*r*.21,p+axis*.019-a*r*.21,p+axis*.019-b*r*.21),
             [(0,.4),(.5,1.),(1.,.4),(.5,.11)],9)

    ob.tube([Vector((x,-.081,.124)) for x in (-1.5,1.5)],.024,brass,8)
    for x in (-1.,0.,1.):
        # Pressed metal body, raised moulding, vertical ribs and trailing clips.
        origin=Vector((x,-.24,0))
        start=len(ob.pts)
        ob.turn([(0,0),(.117,0),(.149,.035),(.193,.134),(.194,.162),(.213,.178),
                 (.215,.215),(.19,.23),(0,.23)],brass,14,origin,.56)
        for j in range(start,len(ob.pts)):
            px,py,pz=ob.pts[j]
            ob.pts[j]=(x+(px-x)*2.17,py,pz)
        for dx in (-.265,.265):
            ob.tube([Vector((x+dx,0,.162)),Vector((x+dx,-.22,.07)),Vector((x+dx,-.22,-.011))],
                    .021,brass,5,side)
        # Two overlapping tiers of leaves make a full canopy. Pink spathes
        # are naturally interspersed with ivory accents, darker pink at edges.
        for k in range(57):
            angle=k*2.399963
            r=sqrt((k+1.)/57.)
            base=origin+Vector((r*cos(angle)*.243,r*sin(angle)*.117,.206))
            ivy(base,Vector((cos(angle)*.21,sin(angle)*.102,.203-r*r*.176)),u(.044,.084))
        for k in range(7):
            dx=(k-3)*.142
            length=.228+.143*abs(cos(k*2.24))
            last=origin+Vector((dx*.82,-.112,.252))
            count=5
            root=origin+Vector((dx*.74,-.088,.218))
            for j in range(count):
                t=j/(count-1)
                p=origin+Vector((dx+.022*sin(t*7.+k),-.203-.036*t,.259-length*t*.76))
                ivy(last,p-last+Vector((.087*(-1)**j,-.03,-.063)),.052-.013*t)
                # Keep the outside runners attached when viewed from below.
                w=.012*(1.-.45*t)
                a=side*w
                profile=[(.01,.11),(.98,.11),(.98,.82),(.01,.82)]
                face((root+a,root-a,last-a,last+a),profile,1)
                face((root-a,root+a,last+a,last-a),profile,1)
                root=last
                last=p
        for k in range(22):
            angle=k*2.399963
            r=sqrt((k+.34)/22.)
            p=origin+Vector((r*cos(angle)*.411,r*sin(angle)*.157,.445-.121*r*r+u(-.021,.025)))
            axis=Vector((.32*cos(angle),-.84+.37*sin(angle),.65+.21*sin(angle))).normalized()
            bloom(p,axis,u(.046,.085),rng.choice((10,11,12,11,13,11,14)))
    ob.export(4300)


hanging_garden()
