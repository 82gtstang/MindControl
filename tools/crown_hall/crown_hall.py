"""Ravenhollow Crown Hall. Build in Blender in metres (+Y toward the throne).
blender -b -t 2 --python-exit-code 1 -P crown_hall.py -- OUTPUT_DIR [--studio | --wagon | --floors] [--check]
"""
import bpy, math, random, sys, struct, os
from pathlib import Path
from mathutils import Vector, Euler
from math import pi, sin, cos, sqrt, radians, atan2, degrees
from collections import defaultdict
base=Path(__file__).resolve().parent
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]).resolve()
out.mkdir(parents=True,exist_ok=True)
studio='--studio' in args
wagon='--wagon' in args
if studio and wagon:raise ValueError('Use --wagon for the mobile export only')
binary=out/('StonebrookWagon.bin' if wagon else 'Hall.bin')
bpy.ops.wm.read_factory_settings(use_empty=True)
random.seed(3829)
scene=bpy.context.scene
palette=dict(stone='c9b698',trim='e9d5ac',shade='a28b72',tile='d7c9b9',marble='f1dfc6',coal='413936',oak='7d4928',wood='ad7040',dark='4d2c21',gold='efb64b',brass='b07633',blue='174493',navy='102856',sky='559ce1',iron='3b424c',steel='a0afbd',linen='ffedcb',red='a32e30',green='427537',leaf='83a64b',wine='701838',amber='ffa73a',flame='ffb527',glass='8ed8ff',white='fff8e9',black='1e1b20',clay='b76138',bread='e4a64f')
sys.path.insert(0,str(base))
import court_finishes as finish
import object_index,prop_refine,raven_assets
catalog=None if studio or wagon else raven_assets.load()
def srgb(m):
    h=palette.get(m,m.lstrip('#'))
    return tuple(bytes.fromhex(h))
def linear(c):
    v=c/255.
    return v/12.92 if v<.04045 else ((v+.055)/1.055)**2.4
materials={}
def mat(m):
    if m in materials:return materials[m]
    item=bpy.data.materials.new(m)
    color=tuple(linear(ch) for ch in srgb(m))+(1.,)
    item.diffuse_color=color
    item.use_nodes=True
    nodes=item.node_tree.nodes
    p=nodes.get('Principled BSDF')
    p.inputs['Base Color'].default_value=color
    if not wagon:
        if studio:finish.studio_finish(item,m,color)
        materials[m]=item
        return item
    metal=m in ('gold','brass','iron','steel')
    p.inputs['Metallic'].default_value=.76 if metal else .0
    p.inputs['Roughness'].default_value=.28 if metal else (.46 if m in ('tile','marble','oak','wood') else .75)
    if m in ('flame','amber','glass','sky'):
        p.inputs['Emission Color'].default_value=color
        p.inputs['Emission Strength'].default_value={'flame':6,'amber':1.05,'glass':1.35,'sky':.36}[m]
    if studio and m in ('stone','trim','shade','tile','marble','wood','oak','dark','navy','blue'):
        links=item.node_tree.links
        coord=nodes.new('ShaderNodeTexCoord')
        noise=nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value=5 if m in ('wood','oak','dark') else 10
        noise.inputs['Detail'].default_value=4
        links.new(coord.outputs['Object'],noise.inputs['Vector'])
        ramp=nodes.new('ShaderNodeValToRGB')
        for el,scale in zip(ramp.color_ramp.elements,(.54,1.22)):
            el.color=tuple(scale*c for c in color[:3])+(1.,)
        links.new(noise.outputs['Fac'],ramp.inputs[0])
        links.new(ramp.outputs[0],p.inputs['Base Color'])
        bump=nodes.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.3
        bump.inputs['Distance'].default_value=.018
        links.new(noise.outputs['Fac'],bump.inputs['Height'])
        links.new(bump.outputs['Normal'],p.inputs['Normal'])
        for i,node in enumerate([coord,noise,ramp,bump]):node.location=(-1040+i*185,140-160*(i%2))
    materials[m]=item
    return item
groups=defaultdict(lambda: ([],[],[]))
colliders=[]
def group(name):
    global g
    g=groups[name]
def poly(m,verts,faces,shape=None):
    if not wagon and shape:prop_refine.mark(verts,faces,shape)
    if not wagon:object_index.record(g,verts,faces,m)
    v,f,c=g
    start=len(v)
    v.extend(verts)
    f.extend(tuple(i+start for i in loop) for loop in faces)
    c.extend([m]*len(faces))
def face(m,pts):
    poly(m,pts,[tuple(range(len(pts)))])
def box(m,x,y,z,w,d,h,yaw=0,pitch=0,roll=0):
    a,b,c=w*.5,d*.5,h*.5
    loc=Vector((x,y,z))
    verts=[(-a,-b,-c),(a,-b,-c),(a,b,-c),(-a,b,-c),(-a,-b,c),(a,-b,c),(a,b,c),(-a,b,c)]
    if yaw or pitch or roll:
        rot=Euler((radians(roll),radians(pitch),radians(yaw)),'XYZ').to_matrix()
        verts=[tuple(loc+rot@Vector(p)) for p in verts]
    else:verts=[(x+u,y+v,z+s) for u,v,s in verts]
    poly(m,verts,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],('box',w,d,h))
def circles(m,A,B,r,n,rt):
    line=B-A
    if line.length<1e-6:return
    line.normalize()
    u=Vector((1,0,0)) if abs(line.z)>.999999 else Vector((0,0,1)).cross(line).normalized()
    v=line.cross(u)
    sun=[u*cos(i*2*pi/n)+v*sin(i*2*pi/n) for i in range(n)]
    pts=[tuple(A+t*r) for t in sun]+[tuple(B+t*max(.00015,rt)) for t in sun]
    poly(m,pts,[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,n+(i+1)%n,n+i) for i in range(n)],('rod',A,B,r,n,rt))
def rod(m,a,b,radius,n=6,rt=None):
    circles(m,Vector(a),Vector(b),radius,n,rt if rt is not None else radius)
def cyl(m,x,y,z,radius,height,n=10,rt=None):
    rod(m,(x,y,z-height/2),(x,y,z+height/2),radius,n,rt)
def ball(m,x,y,z,rx,ry,rz,n=8,rings=4):
    vs=[(x,y,z-rz)]
    fs=[]
    for j in range(1,rings):
        phi=pi*(j/rings-.5)
        for i in range(n):
            a=i*2*pi/n
            vs.append((x+rx*cos(phi)*cos(a),y+ry*cos(phi)*sin(a),z+rz*sin(phi)))
    vs.append((x,y,z+rz))
    for i in range(n):
        k=(i+1)%n
        fs.append((0,1+k,1+i))
        for j in range(rings-2):
            t=1+n*j
            fs.append((t+i,t+k,t+k+n,t+i+n))
        t=1+n*(rings-2)
        fs.append((t+i,t+k,len(vs)-1))
    poly(m,vs,fs,('ball',x,y,z,rx,ry,rz,n,rings))
def block(x,y,z,width,depth,height,pitch=0):
    assert min(width,depth,height)>0
    if wagon:
        colliders.append((-100*x,100*y,100*z,100*width,100*depth,100*height,pitch))
    else:
        colliders.append((-100*y,-100*x,100*z,100*depth,100*width,100*height,pitch))
def solid(m,x,y,z,w,d,h):
    box(m,x,y,z,w,d,h)
    block(x,y,z,w,d,h)
def light(name,xyz,energy,radius=.3,tint=(1,.49,.12)):
    if not studio or "--floors" in args:return
    l=bpy.data.lights.new(name,'POINT')
    l.energy=energy
    l.shadow_soft_size=radius
    l.color=tint
    o=bpy.data.objects.new(name,l)
    scene.collection.objects.link(o)
    o.location=xyz
def loadpart(f):
    path=base/f
    exec(compile(path.read_text(encoding='utf-8'),str(path),'exec'),globals().copy())
if '--floors' in args:
    loadpart('raven_floors.py')
else:
    sources=('stonebrook_wagon.py',) if wagon else ('architecture.py','banquet.py','side_rooms.py')
    for src in sources:
        if (base/src).is_file() or '--draft' not in args:loadpart(src)
    # The mobile stream is the triangulated source mesh. Use a single vertex
    # colour section and separate low-cost collision for the player capsule.
    if not wagon:
        level=16
        loadpart("high_carving.py")
        object_index.split(globals(),16)
        if catalog:catalog.prepare(16,groups)
        prop_refine.refine(groups,palette,16)
        finish.dress(groups,palette,16)
        lamps=finish.sources(groups,16)
    verts={}
    indices=[]
    if catalog:catalog.emit(groups,verts,indices)
    collections={}
    for name,(vs,fs,ms) in groups.items():
        if not vs:continue
        mesh=bpy.data.meshes.new(name)
        mesh.from_pydata(vs,[],fs)
        slots={m:i for i,m in enumerate(dict.fromkeys(ms))}
        for m in slots:mesh.materials.append(mat(m))
        mesh.polygons.foreach_set('material_index',[slots[m] for m in ms])
        mesh.update()
        smooth=prop_refine.normals(name,mesh) if not wagon else None
        mesh.calc_loop_triangles()
        obj=bpy.data.objects.new(name,mesh)
        section=name.split(' | ')[0].split(' / ')[0]
        if section not in collections:
            collections[section]=bpy.data.collections.new(section)
            scene.collection.children.link(collections[section])
        collections[section].objects.link(obj)
        if studio:
            bevel=obj.modifiers.new('Edge highlights','BEVEL')
            bevel.width=.011 if section in ('Keep','Stairs','Gallery') else .0045
            bevel.segments=2
            bevel.limit_method='ANGLE'
            bevel.harden_normals=True
            bevel.show_viewport=False
        for tri in mesh.loop_triangles:
            if tri.area<1e-10:continue
            m=ms[tri.polygon_index]
            col=srgb(m)+(255 if m=='flame' else (104 if m in ('glass','amber') else (42 if m=='sky' else (188 if m in ('steel','brass','iron','gold','tire','rim') else 0))),)
            if not wagon:col=srgb(m)+(finish.treatment(m),)
            nx,ny,nz=tri.normal
            uvplane=prop_refine.projection(nx,ny,nz)
            for loop,idx in zip(tri.loops,tri.vertices):
                if smooth is not None:
                    i=3*loop
                    nx,ny,nz=smooth[i],smooth[i+1],smooth[i+2]
                    if nx*nx+ny*ny+nz*nz<.99:nx,ny,nz=tri.normal
                x,y,z=vs[idx]
                # Both axes conventions switch handedness once for Unreal.
                key=((-x*100,y*100,z*100,-nx,ny,nz,*col) if wagon else
                     (-y*100,-x*100,z*100,-ny,-nx,nz,*col,uvplane))
                indices.append(verts.setdefault(key,len(verts)))
    with binary.open('wb') as f:
        f.write(struct.pack('<4sIII',b'RH01',len(verts),len(indices)//3,len(colliders)))
        if wagon:
            for v in verts:f.write(struct.pack('<6f4B',*v))
        else:finish.write_vertices(f,prop_refine.stream(verts),indices,lamps,True)
        f.write(struct.pack('<%dI'%len(indices),*indices))
        for c in colliders:f.write(struct.pack('<7f',*c))
    if catalog:
        catalog.split(binary,verts)
        catalog.receipt(binary)
    print(binary.name,len(groups),'objects',len(verts),'vertices',len(indices)//3,'triangles',len(colliders),'colliders',flush=True)
    if '--check' in args:
        import runpy
        probe=runpy.run_path(str(base.parents[1]/'tests'/'ravenshollow'/'check_crown_hall.py'))
        boxes=probe['read_hall'](binary)
        if wagon:
            wagon_test=runpy.run_path(str(base.parents[1]/'tests'/'frontier'/'check_wagon.py'))
            wagon_test['check_wagon'](boxes,binary)
        else:
            probe['check_routes'](boxes)
    if studio:
        # Center each object's pivot to make local edits and rotations practical.
        bpy.ops.object.select_all(action='SELECT')
        bpy.ops.object.origin_set(type='ORIGIN_GEOMETRY',center='BOUNDS')
        bpy.ops.object.select_all(action='DESELECT')
        loadpart('studio.py')
