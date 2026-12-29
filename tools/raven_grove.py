"""Ravenshollow's single-material botanical meshes, including the canal banks.

Blender -b --python raven_grove.py -- OUTDIR [--nursery]
The street system supplies placement, instancing, ground and collision.
Positive Z is up in the editable scene; numbers here are metres.
"""
from math import cos, sin, pi, tau
from pathlib import Path
from random import Random
import sys
import bpy
import numpy as np
from mathutils import Vector

out = Path(sys.argv[sys.argv.index('--') + 1])
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = Random(5584)
u = rng.uniform
up = Vector((0,0,1))
tree_names = ('Oak','Elm','Birch','Pine','Willow')
shrub_names = ('Hazel','Juniper','Rose','Heather')


def radial(a, w, z=0):
    return Vector((cos(a)*w, sin(a)*w, z))


# Linear colours, shadow to tip. All species share one packed atlas. Keeping
# their ramps distinct lets a mixed grove read from the town overview camera.
def atlas():
    N=256
    cells=np.ones((4*N,4*N,4),np.float32)
    gen=np.random.default_rng(228)
    y,x=np.mgrid[0:N,0:N]/N

    def noise(nx,ny):
        grid=gen.standard_normal((ny,nx))
        i,j=(x*nx).astype(int),(y*ny).astype(int)
        a,b=x*nx-i,y*ny-j
        a,b=a*a*(3-2*a),b*b*(3-2*b)
        return ((1-a)*grid[j,i]+a*grid[j,(i+1)%nx])*(1-b)+b*((1-a)*grid[(j+1)%ny,i]+a*grid[(j+1)%ny,(i+1)%nx])

    def tile(k):
        a,b=N*(k%4),N*(k//4)
        return cells[b:b+N,a:a+N,:3]

    bark=noise(54,5)
    cut=np.cos(tau*(x*19+.18*noise(15,8)+.1*noise(4,3)))
    grain=gen.normal(0,.075,(N,N))
    wood=.94+.16*noise(10,2)+.26*bark+.14*cut+grain
    wood-=.38*(cut>.79)
    wood+=.29*(np.abs(cut+.6)<.14)
    tile(0)[:]=wood[...,None]*(.146,.066,.027)
    birch=.85+grain*.65+.11*noise(5,22)+.10*bark
    birch*=np.where((noise(9,86)>1.19)|(noise(9,28)>.75)&(noise(3,12)>1),.081,1)
    tile(1)[:]=birch[...,None]*(.649,.531,.38)

    colors=[
        (.079,.231,.025),(.194,.391,.048),(.091,.242,.049),(.33,.47,.043),
        (.082,.220,.104),(.163,.319,.121),(.176,.323,.062),(.214,.42,.091),
        (.046,.195,.047),(.069,.219,.157),(.125,.235,.025),(.149,.207,.079),
        (.71,.023,.074),(.436,.113,.524)]
    for k,c in enumerate(colors,2):
        d=tile(k)
        broad=noise(6,7)*.16+noise(14,19)*.11+noise(36,26)*.10
        # Layer tapered leaf and needle strokes with offset highlights. Local
        # shadows under each tier are baked into the texture, including GLB.
        d[:]=(.53+broad[...,None]) * np.array(c)
        pine=k in (6,7,11)
        willow=k in (8,9)
        for side in (1,-1):
            n=950 if not pine else 1240
            for az,ix,iy,r,br in zip(gen.uniform(-1,1,n),gen.integers(0,N,n),gen.integers(0,N,n),
                                      gen.uniform(3,10,n),gen.uniform(.52,1.5,n)):
                a=az*(.35 if willow else .86 if pine else 1.14)+side*.36
                w=r*(.19 if pine else .23 if willow else .52)
                hh=r*(1.64 if willow or pine else 1)
                b=round(hh+1)
                l,t=max(ix-b,0),max(iy-b,0)
                rr,bb=min(ix+b+1,N),min(iy+b+1,N)
                dx=x[t:bb,l:rr]*N-ix
                dy=y[t:bb,l:rr]*N-iy
                across=(dx*cos(a)-dy*sin(a))/w
                along=(dx*sin(a)+dy*cos(a))/hh
                shape=np.abs(across)**1.45+np.abs(along)**1.6
                d0=d[t:bb,l:rr]
                d0[shape<1.5]*=.77
                mask=shape<1.
                val=(br+.23*along+.12*(across>0)+.05*(np.abs(across)<.18)+.77*broad[iy,ix])
                d0[mask]=np.maximum(.06,val[mask,None])*np.array(c)
        d[:]*=(.43+.87*y[...,None])
    image=bpy.data.images.new('RavenGrove_LeavesAndBark',4*N,4*N,alpha=False)
    image.pixels.foreach_set(np.clip(cells,.002,.99).ravel())
    image.pack()
    mat=bpy.data.materials.new("RavenGrove_MixedWoodland")
    mat.use_nodes=True
    tree=mat.node_tree
    bsdf=tree.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value=.82
    tex=tree.nodes.new("ShaderNodeTexImage")
    tex.image=image
    tree.links.new(tex.outputs["Color"],bsdf.inputs["Base Color"])
    return mat


green=atlas()
plants={}


class Plant:
    def __init__(self, species):
        self.species=species
        self.points=[]
        self.polys=[]
        self.uv=[]

    def point(self,p):
        self.points.append(tuple(p))
        return len(self.points)-1

    def face(self,ids,k,coords):
        self.polys.append(tuple(ids))
        self.uv.extend([((k%4+.055+x*.89)/4,(k//4+.055+y*.89)/4) for x,y in coords])

    def sleeve(self,lo,hi,k,y0,y1):
        n=len(lo)
        for j in range(n):
            m=(j+1)%n
            self.face((lo[j],lo[m],hi[m],hi[j]),k,
                      ((j/n,y0),((j+1)/n,y0),((j+1)/n,y1),(j/n,y1)))

    def cap(self,ring,k,top):
        n=len(ring)
        idx=list(range(n)) if top else list(reversed(range(n)))
        self.face([ring[j] for j in idx],k,
                  [(.5+.39*cos(j*tau/n),.5+.39*sin(j*tau/n)) for j in idx])

    def limb(self,path,radii,n=6,bark=0):
        # Parallel-transport the cross-section to avoid twists at branch forks.
        axis=Vector((1,0,0))
        angle=u(0,tau)
        flute=[u(.83,1.12) for i in range(n)]
        for i,(p,r) in enumerate(zip(path,radii)):
            t=(path[min(i+1,len(path)-1)]-path[max(i-1,0)]).normalized()
            if abs(axis.dot(t))>.95:
                axis=t.orthogonal()
            axis=(axis-t*axis.dot(t)).normalized()
            side=t.cross(axis)
            ring=[]
            for j in range(n):
                turn=angle+j*tau/n
                v=p+(axis*cos(turn)+side*sin(turn))*r*flute[j]
                v.z=max(0.,v.z)
                ring.append(self.point(v))
            if i==0:self.cap(ring,bark,False)
            else:self.sleeve(prev,ring,bark,(i-1)/(len(path)-1),i/(len(path)-1))
            prev=ring
        self.cap(prev,bark,True)

    def spray(self,a,b,r,k,n=4,sag=0.):
        # A creased, opaque terminal shoot. Used for individual leaf sprays,
        # needles, flower heads and the hanging willow branchlets.
        tangent=(b-a).normalized()
        axis=tangent.orthogonal().normalized()
        side=tangent.cross(axis)
        start,end=self.point(a),self.point(b)
        mid=a.lerp(b,.42)-up*sag
        ring=[]
        for j in range(n):
            phase=tau*j/n
            ring.append(self.point(mid+r*(axis*cos(phase)+side*sin(phase))*u(.77,1.13)))
        for j in range(n):
            d=(j+1)%n
            self.face((start,ring[d],ring[j]),k,(((j+.5)/n,.01),((j+1)/n,.43),(j/n,.43)))
            self.face((ring[j],ring[d],end),k,((j/n,.43),((j+1)/n,.43),((j+.5)/n,.99)))

    def crown(self,c,w,h,k,n=6,tufts=1,layer=3):
        # Unequal, spiralling lobes avoid a round ball silhouette. Upper
        # surfaces carry brighter leaf tips, lower ones retain deep shade.
        a=u(0,tau)
        b=u(.72,1.04)
        base=self.point(c+radial(a,.14*w,-h*.72))
        top=self.point(c+radial(a+1.9,.18*w,h))
        anchors=[]
        for i,(z,r,t) in enumerate(((-.4,.75,.17),(.09,1.,.49),(.57,.66,.81)) if layer==3
                                    else ((-.22,1.,.27),(.48,.78,.72))):
            ring=[]
            for j in range(n):
                theta=a+j*tau/n+i*2.45/n+u(-.16,.16)
                v=radial(theta,r*w*u(.86,1.19),h*(z+u(-.185,.185)))
                v.y*=b
                p=c+v
                ring.append(self.point(p))
                anchors.append(v)
            if i==0:
                for j in range(n):
                    self.face((base,ring[(j+1)%n],ring[j]),k,
                              (((j+.5)/n,0),((j+1)/n,t),(j/n,t)))
            else:self.sleeve(prev,ring,k,ty,t)
            prev,ty=ring,t
        for j in range(n):
            self.face((prev[j],prev[(j+1)%n],top),k,
                      ((j/n,ty),((j+1)/n,ty),((j+.5)/n,1)))
        for i,v in enumerate(rng.sample(anchors,tufts)):
            self.spray(c+.56*v,c+1.40*v+up*(.17*h),.24*min(w,h),k,3)

    def export(self,material=green):
        name="Grove_"+self.species
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(self.points,[],self.polys)
        mesh.update()
        uv=mesh.uv_layers.new(name="UVMap")
        assert len(mesh.loops)==len(self.uv)
        uv.data.foreach_set("uv",np.asarray(self.uv,dtype=np.float32).ravel())
        mesh.materials.append(material)
        mesh.polygons.foreach_set('use_smooth',np.ones(len(mesh.polygons),dtype=bool))
        obj=bpy.data.objects.new(name,mesh)
        bpy.context.collection.objects.link(obj)
        bpy.ops.object.select_all(action='DESELECT')
        obj.select_set(True)
        bpy.context.view_layer.objects.active=obj
        mesh.calc_loop_triangles()
        tris=len(mesh.loop_triangles)
        span=max(Vector(p).xy.length for p in self.points)
        height=max(p[2] for p in self.points)
        print(f"GROVE {name} {tris} triangles, height {height:.2f} m, radius {span:.2f} m",flush=True)
        # Reserve more detail for the welds and curved petals seen from the water.
        limits={'RiverOak':11500,'Meadow':2160,'Sedge':240}
        assert tris<=limits.get(self.species,3200 if self.species in tree_names else 980)
        if self.species=='RiverOak':assert span<=3.45 and 6.<height<8.
        if self.species in ('Sedge','Meadow'):assert span<=.56
        assert min(p[2] for p in self.points)>=-.015
        bpy.ops.export_scene.gltf(filepath=str(out/(name+".glb")),use_selection=True,
                                  export_format='GLB',export_animations=False)
        plants[self.species]=obj


def trunk(tree,path,thickness,bark=0):
    pts=list(map(Vector,path))
    tree.limb(pts,[thickness*r for r in (1.6,1.14,.90,.73,.5,.26,.08)],9,bark)
    for i in range(6):
        a=tau*i/6+u(-.2,.2)
        tree.limb([radial(a,u(2.1,3.1)*thickness,.04),radial(a,1.22*thickness,.14),pts[1]+up*.23],
                  [.035,.52*thickness,.24*thickness],4,bark)
    return pts


def deciduous(kind):
    tree=Plant(kind)
    oak=kind=="Oak"
    birch=kind=="Birch"
    bark=int(birch)
    if oak:
        path=[(0,0,0),(.05,0,.4),(-.19,.04,1.66),(.16,.11,2.68),(-.15,.12,4.1),(.17,-.16,5.36),(.23,.03,6.96)]
        thick=.405
        params=[(6,2.65,4.32,1.43,1.26),(5,1.93,5.53,1.5,1.21),(3,1.07,6.52,1.31,1.1)]
    elif birch:
        path=[(0,0,0),(.02,0,.36),(.21,.07,1.86),(.28,.07,3.25),(.16,-.05,5.24),(.37,.01,6.36),(.48,.21,8.35)]
        thick=.185
        params=[(5,1.32,3.64,.95,1.15),(5,1.19,5.28,1.12,1.39),(4,.86,6.93,1.08,1.35)]
    else:
        path=[(0,0,0),(-.05,.04,.39),(-.12,.18,1.86),(.02,.14,3.04),(.26,.12,4.92),(.21,-.16,6.36),(.14,.05,8.12)]
        thick=.30
        params=[(5,1.82,4.87,1.24,1.6),(5,1.64,6.48,1.28,1.69),(4,1.26,7.78,1.19,1.44)]
    t=trunk(tree,path,thick,bark)
    for layer,(count,rad,z,w,h) in enumerate(params):
        for i in range(count):
            a=tau*i/count+layer*2.27+u(-.19,.19)
            end=radial(a,rad*u(.82,1.06),z+u(-.5,.47))
            start=t[layer+2].lerp(t[layer+3],u(.05,.76))
            knee=start.lerp(end,.45)+radial(a+1.22,.38,u(-.21,.25))
            twig=knee.lerp(end,.68)+radial(a-.81,.34,.10)
            r=thick*u(.37,.61)/(1+layer*.22)
            tree.limb([start,knee,twig,end],[r,r*.65,r*.32,.035],5,bark)
            color=(rng.choice((2,3,3,5)) if birch else (rng.choice((4,4,2,3)) if not oak else rng.choice((2,2,4,3))))
            tree.crown(end,w,h,color,7,3)
            for s in (-1,1):
                branch=end+radial(a+s*1.58,w*.77,h*u(-.41,.51))
                tree.limb([twig,branch],[.063,.012],4,bark)
                tree.crown(branch,w*.62,h*.67,color if s<0 else rng.choice((color,3)),5,1,2)
    tree.crown(t[-1],1.38 if oak else 1.17,1.24 if oak else 1.57,3,7,3)
    tree.export()


def conifer():
    tree=Plant("Pine")
    trunk(tree,[(0,0,0),(0,0,.42),(.05,0,1.94),(.09,0,4.1),(.08,.07,5.82),(.01,.01,8.8),(0,0,10.72)],.34)
    for i in range(10):
        h=2.+i*.863
        count=7-i//3
        for j in range(count):
            a=j*tau/count+i*2.4+u(-.19,.19)
            r=(2.12-i*.154)*u(.85,1.06)
            base=Vector((0,0,h+u(.17,.42)))
            tip=radial(a,r,h-u(.18,.74))
            mid=base.lerp(tip,.49)
            tree.limb([base,mid,tip],[r*.077,.052,.022],4)
            # Swept sprays on an upswept, fibrous lateral bough.
            for s in (-1,1):
                start=base.lerp(mid,u(.06,.38))
                end=tip+radial(a+s*1.38,r*.16,u(-.5,.06))
                tree.spray(start,end,r*.237,6 if i<4 else 7,4,.09)
            tree.spray(mid,tip+up*.37,r*.157,7,3)
        tree.crown(Vector((0,0,h+.2)),1.24-i*.094,.82,6 if i<6 else 7,5,0,2)
    tree.spray(Vector((0,0,9.35)),Vector((0,0,11.65)),.53,7,7)
    tree.export()


def willow():
    tree=Plant('Willow')
    t=trunk(tree,[(0,0,0),(.02,.02,.3),(-.21,0,1.32),(-.43,.13,2.16),(-.12,.23,3.33),(-.45,.14,4.29),(-.09,.09,5.34)],.422)
    for i in range(13):
        a=tau*i/13
        r=u(2.42,2.99)
        tip=radial(a,r,u(3.88,5.43))
        elbow=tip*.44+radial(a+.9,.22,2)
        tree.limb([t[2].lerp(t[3],u(0,1)),elbow,tip],[.18,.106,.04],5)
        tree.crown(tip,1.12,1.47,8 if i%2 else 9,6,2)
        tree.crown(elbow+up*1.08,1.09,1.44,rng.choice((8,9)),6,1)
        for j in range(5):
            v=radial(a+u(-1.7,1.7),u(.29,.91),u(-.31,.22))
            start=tip+v
            end=start+radial(a+.14,u(.04,.29),-u(2.14,3.4))
            end.z=max(.72,end.z)
            p=start.lerp(end,.52)+radial(a,.22)
            tree.spray(start,p-up*.55,u(.25,.43),8,4)
            tree.spray(p+up*.6,end,u(.14,.28),9,4)
    tree.crown(t[6],1.83,1.66,9,7,4)
    tree.export()


def shrub(kind):
    bush=Plant(kind)
    heather=kind=="Heather"
    juniper=kind=="Juniper"
    rose=kind=="Rose"
    k=13 if heather else 11 if juniper else 12 if rose else 10
    wide,h=(.56,.37) if heather else (.91,.62) if juniper else (.73,.69) if rose else (.83,.90)
    for j in range(9):
        angle=j*2.4
        frac=(j/9)**.5
        tip=radial(angle,wide*frac,h*(1.15-.42*frac**2))
        start=radial(angle,.09,0.)
        bush.limb([start,tip],[.047,.01],4)
        bush.crown(tip,wide*.58,h*.68,k,5,1,2)
        for i in range(3):
            a=angle+i*1.79
            vex=tip+radial(a,wide*.56,h*u(.19,.71))
            if rose or heather:
                bud=tip.lerp(vex,.62)
                bush.spray(bud,vex+up*(.18 if heather else .03),.051 if heather else .10,15 if heather else 14,5)
                if heather:bush.limb([tip,bud],[.013,.01],3)
                else:bush.spray(vex-up*.075,vex+up*.033,.046,5,3)
            else:
                bush.spray(tip,vex+up*.14,wide*.19,k if juniper else 3,4)
    bush.export()


for species in tree_names[:3]:deciduous(species)
conifer()
willow()
for species in shrub_names:shrub(species)


def nursery():
    """Optional planting study. Keep all set dressing out of runtime assets."""
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.samples=6 if '--draft' in sys.argv else 28
    scene.cycles.max_bounces=2
    scene.cycles.use_denoising=False
    scene.cycles.use_adaptive_sampling=True
    scene.cycles.sample_clamp_indirect=1.5
    scene.render.resolution_x=960 if '--draft' in sys.argv else 1664
    scene.render.resolution_y=576 if '--draft' in sys.argv else 998
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGB'
    scene.world=bpy.data.worlds.new('High summer')
    scene.world.color=(.56,.68,.93)
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.48
    bpy.ops.object.light_add(type='SUN', location=(-15,-7,20))
    light=bpy.context.object
    light.rotation_euler=(-light.location).to_track_quat('-Z','Y').to_euler()
    light.data.energy=4.25
    light.data.color=(1,.82,.53)
    light.data.angle=.16
    bpy.ops.object.camera_add(location=(2.5,-42,24.5))
    cam=bpy.context.object
    cam.rotation_euler=(Vector((0,0,4.15))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=34.
    scene.camera=cam

    def place(name,x,y,scale=1.,z=0.,main=False):
        obj=plants[name]
        if not main:
            obj=obj.copy()
            bpy.context.collection.objects.link(obj)
        obj.location=(x,y,z)
        obj.rotation_euler.z=u(-pi,pi)
        obj.scale=(scale,)*3
    for n,x,y in [('Oak',-11.7,1.2),('Elm',-4.55,4.75),('Birch',1.14,1.78),('Pine',6,4.65),('Willow',11.93,.42)]:
        place(n,x,y,main=True)
    for n,x,y in [('Hazel',-7.7,-6.6),('Juniper',-2.4,-6.9),('Rose',2.8,-6.48),('Heather',7,-6.65)]:
        place(n,x,y,main=True)

    def paint(name,color,light=None,scale=4):
        mat=bpy.data.materials.new(name)
        mat.diffuse_color=(*color,1)
        mat.use_nodes=True
        nodes=mat.node_tree.nodes
        p=nodes.get("Principled BSDF")
        p.inputs['Base Color'].default_value=(*color,1)
        p.inputs['Roughness'].default_value=.91
        if light:
            g=nodes.new('ShaderNodeNewGeometry')
            noise=nodes.new('ShaderNodeTexNoise')
            noise.inputs['Scale'].default_value=scale
            noise.inputs['Detail'].default_value=6.
            noise.inputs['Roughness'].default_value=.78
            ramp=nodes.new('ShaderNodeValToRGB')
            ramp.color_ramp.elements[0].position=.28
            ramp.color_ramp.elements[1].position=.68
            ramp.color_ramp.elements[0].color=(*color,1)
            ramp.color_ramp.elements[1].color=(*light,1)
            mat.node_tree.links.new(g.outputs['Position'],noise.inputs['Vector'])
            mat.node_tree.links.new(noise.outputs[0],ramp.inputs[0])
            mat.node_tree.links.new(ramp.outputs[0],p.inputs['Base Color'])
        return mat

    grass=paint('Spring grass',(.038,.091,.014),(.28,.342,.054),.78)
    rock=paint('Dusty limestone',(.101,.086,.077),(.34,.27,.19),3.4)
    ochre=paint('Sandstone',(.14,.103,.062),(.47,.34,.20),2.6)
    earth=paint('Soil',(.065,.043,.024),(.19,.108,.047),2.1)
    rough=paint('Hills',(.043,.092,.042),(.23,.277,.088),.34)
    verdure=paint('Grass tips',(.232,.373,.04))
    stem=paint('Grass',(.084,.165,.018))
    daisy=paint('Meadow daisies',(.98,.762,.34))
    bpy.ops.mesh.primitive_plane_add(size=124)
    bpy.context.object.name="Nursery lawn"
    bpy.context.object.data.materials.append(grass)

    def source(name,m,d):
        bpy.ops.mesh.primitive_cube_add(size=1)
        obj=bpy.context.object
        obj.name=name
        obj.dimensions=d
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        obj.data.materials.append(m)
        mod=obj.modifiers.new("Worn arris",'BEVEL')
        mod.width=.028
        mod.segments=1
        bpy.ops.object.modifier_apply(modifier=mod.name)
        obj.location.z=-10
        return obj
    pavers=[source('Cobble',m,(.405,.31,.12)) for m in (rock,ochre,ochre)]
    stones=[source('Boundary',m,(.7,.46,.266)) for m in (rock,rock,ochre)]
    def put(obj,xyz,size=(1,1,1),yaw=0.):
        piece=obj.copy()
        bpy.context.collection.objects.link(piece)
        piece.location=xyz
        piece.scale=size
        piece.rotation_euler=(u(-.032,.032),u(-.05,.05),yaw)
    def path(x):
        return -3.45+.6*sin(x*.265)
    for i in range(-44,45):
        for j in range(-3,4):
            x=(i+(j%2)*.5)*.43
            put(rng.choice(pavers),(x,path(x)+j*.334,u(-.031,-.003)),yaw=.158*cos(x*.265))
        for s in (-1,1):
            x=i*.43
            put(pavers[0],(x,path(x)+s*1.34,.047),(1,.9,1.38),.158*cos(x*.265))
    for i in range(-30,31):
        x=i*.71
        for j in range(6):
            put(rng.choice(stones),(x+.35*(j%2),9.1+u(-.025,.025),.125+.271*j))
        put(stones[1],(x,9.1,1.76),(.997,1.32,.82))
        if not i%8:
            for j in range(8):
                put(stones[0],(x,9,j*.26+.12),(1.46,2.26,1.))
            put(stones[1],(x,9,2.18),(1.67,2.58,.72))
    for i in range(42):
        place(rng.choice(shrub_names),i-21,u(11,25),u(.65,1.9),z=-.1)
    for i in range(27):
        place(rng.choice(shrub_names),1.46*i-19,7.82,u(.65,1.1))
    for i in range(38):
        x=u(-18,18)
        if abs(x)<11 and i%4==0:continue
        y=path(x)+u(1.91,3.97) if abs(x)<11 else u(-10,1)
        if abs(y-path(x))<2:continue
        place(rng.choice(shrub_names),x,y,u(.45,.95))
    for i in range(50):
        x=u(-20,20)
        y=rng.choice((u(-10,-5.6),u(-1.3,8)))
        if abs(y-path(x))<1.72:continue
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=u(.21,.58),location=(x,y,0))
        obj=bpy.context.object
        obj.data.materials.append(rock)
        obj.scale.z=u(.38,.75)
        obj.rotation_euler.z=u(0,tau)
    verts=[]
    faces=[]
    indices=[]
    for i in range(16000):
        x,y=u(-18,18),u(-14,10)
        if abs(y-path(x))<1.41:continue
        h=u(.039,.19)
        for j in range(4):
            a=u(0,tau)
            p=Vector((x,y,-.016))+radial(a,.031)
            tangent=radial(a+pi/2,.017)
            tip=p+radial(a,.073,h)
            count=len(verts)
            verts.extend([p-tangent,p+tangent,tip])
            faces.append((count,count+1,count+2))
            indices.append(rng.randrange(2))
        if rng.random()<.071:
            count=len(verts)
            verts.extend([tip+radial(j*tau/5,.047,.008*j) for j in range(5)])
            faces.append(tuple(range(count,count+5)))
            indices.append(2)
    mesh=bpy.data.meshes.new("Herbage")
    mesh.from_pydata(verts,[],faces)
    for m in (stem,verdure,daisy):
        mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',np.array(indices,np.int32))
    obj=bpy.data.objects.new("Wildflower meadow",mesh)
    bpy.context.collection.objects.link(obj)
    scene.render.filepath=str((out/("study.png" if '--draft' in sys.argv else "Ravenshollow-Grove.png")).resolve())
    bpy.ops.object.select_all(action='DESELECT')
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type=='VIEW_3D':
                a.spaces.active.region_3d.view_perspective='CAMERA'
                a.spaces.active.shading.color_type='TEXTURE'
                a.spaces.active.overlay.show_overlays=False
    if '--draft' not in sys.argv:
        bpy.ops.wm.save_as_mainfile(filepath=str((out/'Ravenshollow-Grove.blend').resolve()),compress=True)
    bpy.ops.render.render(write_still=True)


if '--nursery' in sys.argv:nursery()

# Build these last so the town nursery and all nine original meshes keep
# their original random sequence and UV atlas.
sys.path.insert(0,str(Path(__file__).resolve().parent))
from river_grove import build
build(Plant,trunk,radial,up)
