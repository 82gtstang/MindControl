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
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from river_grove import build

def radial(a, w, z=0):
    return Vector((cos(a)*w, sin(a)*w, z))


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

    def export(self,material):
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
        assert tris<={'Meadow':2160,'Sedge':240}[self.species]
        assert span<=.56
        assert min(p[2] for p in self.points)>=-.015
        bpy.ops.export_scene.gltf(filepath=str(out/(name+".glb")),use_selection=True,
                                  export_format='GLB',export_animations=False)


def nursery():
    """Optional planting study. Keep all set dressing out of runtime assets."""
    # Dress the nursery with the exact game exports, including materials.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    plants={}
    shrub_names=('Hazel','Juniper','Rose','Heather')
    for name in ('Willow','Oak','Birch','Spruce','Apple','Maple')+shrub_names:
        asset='Bank_Heather' if name=='Heather' else 'Grove_Ford'+name
        bpy.ops.object.select_all(action='DESELECT')
        bpy.ops.import_scene.gltf(filepath=str(out/(asset+'.glb')))
        obj,=[obj for obj in bpy.context.selected_objects if obj.type=='MESH']
        obj.data.transform(obj.matrix_world)
        obj.matrix_world.identity()
        plants[name]=obj
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.samples=6 if '--draft' in sys.argv else 28
    scene.cycles.max_bounces=2
    scene.cycles.transparent_max_bounces=20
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
    cam.data.ortho_scale=42.
    scene.camera=cam

    def place(name,x,y,scale=1.,z=0.,main=False):
        obj=plants[name]
        if not main:
            obj=obj.copy()
            bpy.context.collection.objects.link(obj)
        obj.location=(x,y,z)
        obj.rotation_euler.z=u(-pi,pi)
        obj.scale=(scale,)*3
    for n,x,y in [('Oak',-15.,1.4),('Maple',-8.6,5.),('Birch',-3.,1.7),
                  ('Spruce',2.8,5.1),('Apple',8.1,1.8),('Willow',14.6,.6)]:
        place(n,x,y,.81,main=True)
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


if '--nursery' in sys.argv:
    nursery()
else:
    build(Plant,radial,up)
