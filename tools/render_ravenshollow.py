"""Blender 4.3.2 overview. Run in town/ after generating the GLBs and plan.txt.
blender -b -t 5 --python-exit-code 1 -P tools/render_ravenshollow.py [-- --draft]
The terrain, water, towers and other native UE props are staging geometry.
"""
import bpy, math, sys, random
from mathutils import Vector
from math import cos,sin,tau,atan2,hypot
from pathlib import Path
from collections import defaultdict
base=Path(__file__).resolve().parents[1]
draft='--draft' in sys.argv
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
rng=random.Random(456)
u=rng.uniform
plan=defaultdict(list)
for line in (base/'plan.txt').read_text().splitlines():
    if line.strip():
        key,*data=line.split()
        plan[key].append(data)
def coords(k):
    return [(float(y)*.01,float(x)*.01) for x,y in plan[k]]
def attach(name,mesh):
    obj=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(obj)
    return obj
models={}
for name in sorted({row[0] for k in ('building','plant') for row in plan[k]} | {'Market_Fountain','Market_Stall_Red','Market_Stall_Green','Market_Stall_Ochre','H5_Cottage','Grove_FordMaple','Grove_FordSpruce','Grove_FordOak'}):
    path=base/('grove' if name.startswith(('Grove_','Bank_')) else 'medieval')/(name+'.glb')
    if not path.exists():
        print('No GLB:',name,flush=True)
        continue
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.gltf(filepath=str(path))
    parts=[o for o in bpy.context.selected_objects if o.type=='MESH']
    obj=parts[0]
    if len(parts)>1:
        bpy.context.view_layer.objects.active=obj
        bpy.ops.object.join()
    me=obj.data
    me.transform(obj.matrix_world)
    me.update()
    bpy.context.view_layer.update()
    if not name.startswith(('Grove_','Bank_')):
        corners=[Vector(c) for c in obj.bound_box]
        center=(corners[0]+corners[6])*.5
        center.z=min(v.z for v in corners)
        from mathutils import Matrix
        me.transform(Matrix.Translation(-center))
    models[name]=me
    print(name,len(me.vertices),[round(v,2) for v in obj.dimensions],flush=True)
    bpy.data.objects.remove(obj,do_unlink=True)

def model(name,x,y,yaw=0,scale=1,z=0):
    if name not in models:
        if name.startswith(('Grove_','Bank_')):raise RuntimeError(name)
        name='H5_Cottage'
    ob=attach(name,models[name])
    ob.location=(x,y,z)
    ob.rotation_euler.z=-math.radians(yaw)
    ob.scale=(scale,)*3
    return ob
for k in ('building','plant'):
    for name,x,y,a,*other in plan[k]:
        model(name,float(y)/100,float(x)/100,float(a),float(other[0]) if other else 1)
print('Placed all buildings & plants',flush=True)

# Shared meshes for the architectural kit and landscaping
def mat(name,c,d=None,sz=1,shine=.83):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    n=m.node_tree.nodes
    p=n['Principled BSDF']
    p.inputs['Base Color'].default_value=(*c,1)
    p.inputs['Roughness'].default_value=shine
    if d:
        w=n.new('ShaderNodeNewGeometry')
        t=n.new('ShaderNodeTexNoise')
        t.inputs['Scale'].default_value=sz
        t.inputs['Detail'].default_value=6
        t.inputs['Roughness'].default_value=.72
        r=n.new('ShaderNodeValToRGB')
        r.color_ramp.elements[0].position=.32
        r.color_ramp.elements[1].position=.67
        for q,color in enumerate((c,d)):
            r.color_ramp.elements[q].color=(*color,1)
        link=m.node_tree.links.new
        link(w.outputs['Position'],t.inputs['Vector'])
        link(t.outputs[0],r.inputs[0])
        link(r.outputs[0],p.inputs['Base Color'])
        bump=n.new('ShaderNodeBump')
        bump.inputs['Strength'].default_value=.29
        bump.inputs['Distance'].default_value=.16
        link(t.outputs[0],bump.inputs['Height'])
        link(bump.outputs[0],p.inputs['Normal'])
    return m
grass=mat('Meadow',(.022,.064,.008),(.206,.294,.023),.17)
moss=mat('Banks',(.037,.076,.016),(.13,.195,.035),.19)
paving=mat('Cobbles',(.153,.118,.079),(.41,.318,.212),1.44)
def flagstones(m):
    tree=m.node_tree
    nodes,link=tree.nodes,tree.links.new
    geo=nodes.new('ShaderNodeNewGeometry')
    noise=nodes.new('ShaderNodeTexVoronoi')
    noise.feature='DISTANCE_TO_EDGE'
    noise.voronoi_dimensions='2D'
    noise.inputs['Scale'].default_value=2.7
    noise.inputs['Randomness'].default_value=.74
    link(geo.outputs['Position'],noise.inputs['Vector'])
    ramp=nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position=.005
    ramp.color_ramp.elements[0].color=(.31,.27,.22,1)
    ramp.color_ramp.elements[1].position=.067
    link(noise.outputs[0],ramp.inputs[0])
    mix=nodes.new('ShaderNodeMixRGB')
    mix.blend_type='MULTIPLY'
    mix.inputs[0].default_value=1.
    link(ramp.outputs[0],mix.inputs[1])
    link(nodes['Color Ramp'].outputs[0],mix.inputs[2])
    link(mix.outputs[0],nodes['Principled BSDF'].inputs[0])
    link(ramp.outputs[0],nodes['Bump'].inputs['Height'])
    nodes['Bump'].inputs['Distance'].default_value=.028
flagstones(paving)
stone=mat('Ashlar',(.174,.148,.128),(.462,.403,.33),1.2)
grey=mat('Rock',(.062,.051,.047),(.31,.273,.214),.43)
trim=mat('Trim',(.65,.504,.342))
timber=mat('Oak',(.088,.037,.018),(.34,.16,.052),1.67)
roof=mat('Slate',(.016,.037,.078),(.088,.121,.21),1.29)
blue=mat('Heraldry',(.018,.067,.34))
gold=mat('Gold',(.91,.47,.038))
flax=mat('Linen',(.89,.74,.511))
shade=mat('Dark',(.043,.022,.013))
water=mat('Sea',(.004,.026,.067),(.012,.122,.15),.31,.44)
river=mat('Fresh Water',(.007,.073,.133),(.029,.23,.268),.31,.38)
foam=mat('Foam',(.39,.67,.654))
wheat=mat('Crops',(.31,.168,.028),(.81,.583,.09),1.8)
batch=defaultdict(lambda:([],[]))
def add(m,v,f):
    vv,ff=batch[m]
    count=len(vv)
    vv.extend(v)
    ff.extend([tuple(count+i for i in p) for p in f])
def block(m,x,y,z,w,d,h,a=0):
    c,s=cos(a),sin(a)
    add(m,[(x+(i*w*c-j*d*s)*.5,y+(i*w*s+j*d*c)*.5,z+k*h*.5) for k in (-1,1) for i,j in [(-1,-1),(1,-1),(1,1),(-1,1)]],
        [(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
def bar(m,p,q,z,w,h,over=.1):
    x,y=p
    dx,dy=q[0]-x,q[1]-y
    block(m,x+dx*.5,y+dy*.5,z,hypot(dx,dy)+over,w,h,atan2(dy,dx))
def roundel(m,x,y,z,r,h,t=None,n=20):
    if t is None:t=r
    add(m,[(x+cos(i*tau/n)*d,y+sin(i*tau/n)*d,z+k*h) for k,d in enumerate((r,t)) for i in range(n)],
        [tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)])
def rock(x,y,r,h,z=-.2):
    n=7
    a=u(0,6)
    add(grey,[(x+cos(i*tau/n+a)*d*u(.77,1.31),y+sin(i*tau/n+a)*d*u(.77,1.21),z+lev+u(-h*.11,h*.11)) for lev,d in [(0,r),(h*.66,r*.73),(h,r*.39)] for i in range(n)],
        [tuple(range(2*n,3*n))]+[(j*n+i,j*n+(i+1)%n,j*n+(i+1)%n+n,j*n+i+n) for j in range(2) for i in range(n)])

block(grass,0,-220,-1.04,465,610,2)
for j,(x1,y1,x2,y2,w) in enumerate(plan['road']):
    a,b,c,d,e=[float(x)*.01 for x in (y1,x1,y2,x2,w)]
    bar(paving,(a,b),(c,d),-.05+j*.00006,e,.22)
    roundel(paving,a,b,.025,e*.5,.033+j*.00003,n=10)
    roundel(paving,c,d,.025,e*.5,.033+j*.00003,n=10)
roundel(paving,0,-245,.058,19.5,.034,n=48)
bar(paving,(0,-385),(0,-473),.015,8,.1)
r=coords('river')
for i,(p,q) in enumerate(zip(r,r[1:])):
    bar(river,p,q,.056,11.6,.14+i*.0001,1)
    for sign in (-1,1):
        for j in range(max(1,int(math.dist(p,q)/1.42))):
            s=u(0,1)
            rock((1-s)*p[0]+s*q[0],(1-s)*p[1]+s*q[1]+sign*u(5.6,6.3),u(.5,1.13),u(.47,1.17))
for x,y in coords('bridge'):
    block(paving,x,y,.37,7.7,15,.52)
    for s in (-1,1):
        block(stone,x+3.68*s,y,.87,.55,15,1.)
        for j in range(-7,8):
            block(trim,x+3.68*s,y+j,1.42,.66,.94,.22)

def tower(x,y,r,h,cap=False,banner=False):
    roundel(stone,x,y,0,r*1.13,1.7,r)
    roundel(stone,x,y,1.7,r,h-1.7)
    roundel(trim,x,y,h-1.48,r,1,r*1.16)
    roundel(stone,x,y,h-.5,r*1.15,.8)
    roundel(roof,x,y,h+.3,r,.04)
    for i in range(14):
        th=i*tau/14
        block(stone,x+r*1.047*cos(th),y+r*1.047*sin(th),h+.77,.217*r,.235*r,1,th)
        if i%2==0:block(shade,x+r*cos(th),y+r*sin(th),h-3.55,.14,.34,1.41,th)
    if cap:
        roundel(roof,x,y,h+.29,r*1.28,r*2.29,.16,12)
        roundel(gold,x,y,h+.29+r*2.29,.129,2.91)
        block(blue,x+1.1,y,h+r*2.29+2.24,2.3,.2,1.22)
    if banner:
        block(blue,x,y-r-.05,h*.55,r*.86,.24,h*.61)
        block(gold,x,y-r-.19,h*.62,.32,.12,2.45)
        block(gold,x,y-r-.19,h*.64,1.53,.12,.37)
def wall(p,q):
    d=math.dist(p,q)
    a=atan2(q[1]-p[1],q[0]-p[0])
    bar(stone,p,q,3.43,2.2,7)
    bar(trim,p,q,6.93,2.59,.52)
    bar(stone,p,q,1.24,2.61,2.49)
    for j in range(int(d/1.89)):
        t=j/int(d/1.89)
        block(stone,p[0]*(1-t)+q[0]*t,p[1]*(1-t)+q[1]*t,7.66,.97,2.37,1.08,a)
for key,gap in [('west',2),('east',4)]:
    w=coords(key)
    for j,(x,y) in enumerate(w):
        tower(x,y,3.47 if j else 4,11 if j else 14,not j,not j)
        if j>0 and j-1!=gap:wall(w[j-1],w[j])
wall(coords('west')[-1],coords('east')[-1])
block(stone,0,-390,9.67,16,4,4.87)
for j in range(-7,8,2):block(trim,j,-390,12.52,1,4.1,1.)
for s in (-1,1):
    block(stone,5.46*s,-390,4,2.2,4,8)
    block(timber,4.19*s,-390,3.51,.48,4,7)
# Castle and drawbridge
block(river,0,-85,.10,41,41,.14)
block(grey,0,-85,.35,32,32,1.34)
block(stone,0,-85,10.48,24,24,19)
for level in range(5):
    z=1+level*3.8
    block(trim,0,-85,z,24.65,24.65,.47)
    for j in range(-4,5):
        block(shade,j*2.32,-97.08,z+2,.87,.46,1.78)
        for s in (-1,1):block(shade,s*12,-85+j*2.32,z+2,.31,.83,1.7)
for i in (-1,1):
    for j in (-1,1):
        tower(i*12,-85+j*12,4.38,21,True,j<0)
    tower(4.8*i,-99,2.61,12,False,True)
    for j in range(12):block(stone,(j-5.5)*2,-85+i*11.5,20.51,1,1,1.31)
block(timber,0,-103,.71,6.3,9.2,.77)
block(shade,0,-97.5,4.4,5,1,8.8)
block(stone,0,-84,21.64,13,14,11)
roundel(roof,0,-84,26.24,11.2,8.34,.38,8)
for i in range(15):
    rock(rng.choice((-1,1))*u(13,16),u(-99,-71),u(1,3.55),u(1.5,4))
model('Market_Fountain',0,-245,z=.11)
for i,name in enumerate('Green Red Ochre Red Green Ochre Red Green'.split()):
    a=(i+.5)*tau/8
    model('Market_Stall_'+name,sin(a)*14.5,-245+14.5*cos(a),math.degrees(a)+270,z=.11)

# South-west marine frontage, pier and dhow
roundel(water,-104,-372,.04,1,.18,n=24)
def harbor(x,y,r1,r2):
    add(water,[(x+r1*cos(a*tau/96),y+r2*sin(a*tau/96),.16+.001*(x+120)) for a in range(96)],[tuple(range(96))])
harbor(-104,-372,34,38)
harbor(-159,-394,63,67)
harbor(-160,-355,54,36)
harbor(-132,-445,82,58)
harbor(-133,-398,59,53)
for j in range(16):
    a=.42+.032*j
    rock(-132+82*cos(a),-445+58*sin(a),u(1.,3.27),u(.85,2.61))
for j in range(33):
    a=.08+.054*j
    rock(-160+54*cos(a),-355+36*sin(a),u(1.,3.27),u(.85,2.62))
for j in range(60):
    a=u(.15,tau)
    x,y=-104+34*cos(a),-372+38*sin(a)
    if x> -72 or x> -106 and y> -357:rock(x,y,u(.74,2.38),u(.87,1.8))
for j in range(3):
    y=-355-j*14
    for i in range(26+j*2):
        block(timber,-71-i*.62,y,1.06,.60,4,.47)
        if i%5==0:
            for s in (-1,1):roundel(timber,-71-i*.62,y+s*1.71,0,.33,1.93)
for i in range(17):
    fac=(i-8)/9
    w=8.4*(1-fac*fac)**.74
    block(timber,-108+i*1.11,-374,1.6,1.17,w,3.16)
    block(gold,-108+i*1.11,-374,2.21,1.17,w+.19,.34)
    for s in (-1,1):block(timber,-108+i*1.11,-374+s*.5*w,3.54,1.17,.41,1.14)
for i in (-1,1):
    x=-99+i*3.34
    h=16-i*2.5
    roundel(timber,x,-374,2,.22,h)
    for j in range(8):
        t=j/8
        m=(j+1)/8
        add(flax,[(x+side*(1-val*.8)*3.46,-374-1.7*sin(val*math.pi),5+val*(h-4)) for val,side in [(t,-1),(t,1),(m,1),(m,-1)]],[(0,1,2,3)])
    block(blue,x+1.4,-374,h+1,3,.06,1.4)

# Windmill and two strips of golden wheat
for x in (35,53):
    block(timber,x,-409,.02,17,26,.23)
    for j in range(14):
        block(wheat,x+j*1.18-7.68,-409,.51,1.11,25,u(.74,1.1))
    for s in (-1,1):
        block(timber,x,-409+s*13,1,17,.25,.27)
        for i in range(6):block(timber,x-8+i*3.2,-409+s*13,.72,.31,.31,1.44)
roundel(trim,69,-405,0,5,11,3)
roundel(roof,69,-405,11,4,5,.1)
for j in range(4):
    a=(j+.5)*tau/4
    for i in range(9):
        x=69+cos(a)*i
        z=10+sin(a)*i
        block(timber,x,-409,z,1,.47,1)
        if i>=3:
            block(flax,x-.79*sin(a),-409.08,z+.79*cos(a),1.39,.26,1.29)

# Exterior fringe to carry the setting beyond the map boundary.
for j in range(3000):
    x,y=u(-170,170),u(-438,-7)
    if (x/128)**2+((y+222)/181)**2<1.05 or y<-373 and -20<x<84 or y<-302 and x< -58:continue
    if j%6==0:
        rock(x,y,u(1.7,6.8),u(2.2,7))
    else:
        model(rng.choice(('Grove_FordMaple','Grove_FordOak','Grove_FordSpruce','Grove_FordSpruce')),x,y,u(0,360),u(.7,1.43))
for i in range(150):
    a=u(0,math.pi)
    x=145*cos(a)
    y=-215+198*sin(a)
    rock(x+u(-6,6),y+u(-6,6),u(4,12),u(3,16))
for j in range(30):
    rock(u(94,119),u(-91,-73),u(3,8),u(8,17))
for j in range(11):
    x=103+j*.63
    block(foam if j%4==0 else river,x,-97+u(-1,1),6,.93,2.3,12+u(-1,1))
roundel(river,105,-100,.02,6.36,.2)
for j in range(100):
    a=u(.15,tau*.46)
    x=232*cos(a)
    y=-211+290*sin(a)
    if x> -60 and y> -49:rock(x+u(-10,10),y+u(-16,16),u(14,35),u(23,47),-3)
for m,(v,f) in batch.items():
    mesh=bpy.data.meshes.new(m.name)
    mesh.from_pydata(v,[],f)
    mesh.materials.append(m)
    mesh.update()
    attach(m.name,mesh)

scene.render.engine='CYCLES'
scene.cycles.samples=5 if draft else 14
scene.cycles.max_bounces=1
scene.cycles.use_denoising=False
scene.cycles.use_adaptive_sampling=True
scene.cycles.sample_clamp_indirect=1.4
scene.render.resolution_x=960 if draft else 2016
scene.render.resolution_y=648 if draft else 1361
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
scene.world=bpy.data.worlds.new('Morning')
scene.world.color=(.371,.442,.625)
scene.world.use_nodes=True
nodes=scene.world.node_tree.nodes
link=scene.world.node_tree.links.new
bg=nodes['Background']
bg.inputs[0].default_value=(.371,.442,.625,1.)
# Gradient sky for the pedestrian camera
geo=nodes.new("ShaderNodeTexCoord")
sep=nodes.new("ShaderNodeSeparateXYZ")
link(geo.outputs["Generated"],sep.inputs[0])
ramp=nodes.new('ShaderNodeValToRGB')
ramp.color_ramp.elements[0].color=(.947,.782,.536,1)
ramp.color_ramp.elements[1].position=.19
ramp.color_ramp.elements[1].color=(.083,.327,.659,1)
link(sep.outputs[2],ramp.inputs[0])
mix=nodes.new('ShaderNodeMixRGB')
mix.inputs[1].default_value=(.371,.442,.625,1.)
link(nodes.new('ShaderNodeLightPath').outputs[0],mix.inputs[0])
link(ramp.outputs[0],mix.inputs[2])
link(mix.outputs[0],bg.inputs[0])
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.33
bpy.ops.object.light_add(type='SUN',location=(-26,-13,19))
sun=bpy.context.object
sun.rotation_euler=(-sun.location).to_track_quat('-Z','Y').to_euler()
sun.data.energy=6.32
sun.data.color=(1,.786,.509)
sun.data.angle=.094
bpy.ops.object.camera_add(location=(106,-741,308))
cam=bpy.context.object
cam.data.clip_end=1600
cam.data.type='ORTHO'
cam.data.ortho_scale=342
cam.rotation_euler=(Vector((0,-223,4))-cam.location).to_track_quat('-Z','Y').to_euler()
scene.camera=cam
def render(stem):
    scene.render.filepath=str(base/('grove/'+stem+'-study.png' if draft else stem+'.png'))
    bpy.ops.render.render(write_still=True)
if '--market' not in sys.argv:render('Ravenshollow')
if '--overview' not in sys.argv:
    if not draft:scene.cycles.samples=15
    cam.location=(-18,-275,14)
    cam.data.type='PERSP'
    cam.data.lens=30
    cam.rotation_euler=(Vector((1,-238,4))-cam.location).to_track_quat('-Z','Y').to_euler()
    render('Ravenshollow-Market')
