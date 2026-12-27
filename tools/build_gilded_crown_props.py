"""Generate the Gilded Crown's editable poker set and tavern furnishings."""
import math
import random
import numpy as np
import sys
from pathlib import Path

import bpy
from mathutils import Vector

out = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
out.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)


def material(name, color, roughness=.55, metallic=0, glow=0):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    shader.inputs["Emission Color"].default_value = (*color, 1)
    shader.inputs["Emission Strength"].default_value = glow
    return mat


def surface(mat, kind, dark, light):
    """Pack the color texture so both Blender and GLB carry the material."""
    n = 1024
    rng = np.random.default_rng(73 + len(kind))
    y, x = np.mgrid[0:n, 0:n] / n
    grain = rng.random((n,n))
    if kind == "oak":
        value = .52 + .19*np.sin(x*185+np.sin(y*18)*2+np.sin(y*43+x*21)) + .12*np.sin(x*60+y*2) + .17*(grain-.5)
    elif kind == "felt":
        value = .47 + .35*(grain-.5) + .14*np.sin(y*290)*np.cos(x*290)
    else:
        value = .48 + .20*np.sin(x*23+y*12)*np.cos(y*25-x*13) + .34*(grain-.5)
    rgb = np.asarray(dark) + np.clip(value,0,1)[...,None]*(np.asarray(light)-np.asarray(dark))
    rgba = np.concatenate((rgb,np.ones((n,n,1))),axis=2).astype(np.float32)
    image = bpy.data.images.new(kind.title()+" color",n,n,alpha=False)
    image.pixels.foreach_set(rgba.ravel())
    image.pack()
    nodes=mat.node_tree.nodes
    tex=nodes.new("ShaderNodeTexImage")
    tex.image=image
    mat.node_tree.links.new(tex.outputs["Color"],nodes.get("Principled BSDF").inputs["Base Color"])


oak = material("Dark polished oak", (.115, .042, .016), .31)
felt = material("Oxblood poker felt", (.026, .102, .055), .93)
brass = material("Aged brass", (.55, .31, .09), .28, .71)
wax = material("Ivory beeswax", (.88, .68, .38), .62)
fire = material("Amber flame", (1, .28, .028), .25, glow=8)
wick = material("Charcoal", (.022, .014, .013))
cream = material("Card paper", (.94, .89, .76))
wine = material("Oxblood", (.34, .025, .048))
blue = material("Midnight blue", (.023, .064, .20))
stone = material("Warm limestone", (.21, .16, .12), .95)


surface(oak,"oak",(.025,.007,.003),(.24,.082,.023))
surface(felt,"felt",(.075,.008,.013),(.27,.035,.045))
surface(stone,"stone",(.075,.056,.043),(.32,.25,.18))
rng = random.Random(412)


def finish(name, mat, bevel=0):
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(mat)
    if bevel:
        mod = obj.modifiers.new("Soft machined edges", "BEVEL")
        mod.width = bevel
        mod.segments = 3
        obj.modifiers.new("Face normals", "WEIGHTED_NORMAL")
    return obj


def box(name, position, dimensions, mat, bevel=.012):
    bpy.ops.mesh.primitive_cube_add(size=1, location=position)
    bpy.context.object.dimensions = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(name, mat, bevel)


def cylinder(name, position, radius, height, mat, stretch=1, bevel=.006):
    bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=radius, depth=height, location=position)
    bpy.context.object.scale.x = stretch
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(name, mat, bevel)


cylinder("Oval oak table rail", (0, 0, .79), .83, .105, oak, 1.63, .025)
cylinder("Brass table inlay", (0, 0, .844), .772, .009, brass, 1.63)
cylinder("Inset red playing surface", (0, 0, .850), .753, .009, felt, 1.63)
for x in (-.82, .82):
    for y in (-.39, .39):
        box("Table leg", (x, y, .39), (.11, .11, .78), oak)
for index in range(6):
    phase = math.tau * index / 6
    x, y = 1.48 * math.sin(phase), 1.18 * math.cos(phase)
    yaw = math.atan2(-x, y)
    seat = box("Chair seat", (x, y, .45), (.42, .43, .065), oak)
    seat.rotation_euler.z = yaw
    back = box("Chair back", (x + .20 * math.sin(phase), y + .20 * math.cos(phase), .78),
               (.43, .055, .53), oak)
    back.rotation_euler.z = yaw
    for dx in (-.15, .15):
        for dy in (-.15, .15):
            box("Chair leg", (x + dx, y + dy, .21), (.055, .055, .42), oak)

for seat in range(6):
    phase = math.tau * seat / 6
    for stack, color in enumerate((wine, blue, cream)):
        x = .99 * math.sin(phase) + .067 * (stack - 1)
        y = .61 * math.cos(phase)
        for chip in range(3 + (seat + stack) % 5):
            z = .86 + .008 * chip
            cylinder("Poker chip", (x, y, z), .026, .007, color, bevel=.001)
            for tick in range(6):
                angle = tick * math.tau / 6
                edge = box("Chip edge inset", (x+.024*math.cos(angle), y+.024*math.sin(angle),z),
                           (.004,.006,.007), brass, 0)
                edge.rotation_euler.z = angle

# Mesh card backs, with individual playable face identities supplied by the game.
for seat in range(6):
    angle = seat * math.tau / 6
    for side in (-1, 1):
        x, y = .86 * math.sin(angle) + side * .036, .50 * math.cos(angle)
        card = box("Face-down card", (x, y, .857), (.061, .089, .002), cream, .001)
        card.rotation_euler.z = angle
        back = box("Card back inlay", (x, y, .859), (.050, .077, .001), wine, .001)
        back.rotation_euler.z = angle
for i in range(5):
    x = (i - 2) * .087
    for y in (-.047, .047):
        box("Community slot border", (x, y, .856), (.069, .002, .001), brass, 0)
    for edge in (-1, 1):
        box("Community slot border", (x + edge * .0345, 0, .856), (.002,.095,.001), brass, 0)

box("Bar front", (0, 3.2, .55), (4.4, .72, 1.1), oak, .025)
box("Polished bar top", (0, 3.2, 1.14), (4.55, .85, .12), oak, .04)
box("Bar brass footrail", (0, 2.77, .18), (4.2, .049, .049), brass)
for x in (-1.45, 0, 1.45):
    box("Bar backboard", (x, 3.9, 1.77), (1.40,.15,1.45), oak)
    for z in (1.36, 1.78, 2.20):
        box("Bottle shelf", (x, 3.78, z), (1.4,.35,.048), oak)
        for i in range(5):
            bottle = (x + (i-2)*.19, 3.74, z+.14)
            cylinder("Bottle body", bottle, .044, .22, (blue,wine,felt)[i%3], bevel=.014)
            cylinder("Bottle neck", (bottle[0],bottle[1],z+.285), .018,.078, (blue,wine,felt)[i%3])
            cylinder("Bottle stopper", (bottle[0],bottle[1],z+.327), .02,.023, cream)

for x in (-2.25, 2.25):
    cylinder("Floor candlestick foot", (x,1.25,.055), .155,.11,brass)
    cylinder("Floor candlestick stem", (x,1.25,.61), .034,1.14,brass)
    cylinder("Floor candlestick dish", (x,1.25,1.20), .115,.08,brass)

for x,y,z in [(-1.1,.16,.87),(1.1,.16,.87),(-1.95,3.13,1.2),(1.95,3.13,1.2),(-2.25,1.25,1.24),(2.25,1.25,1.24)]:
    cylinder("Candlestick base", (x,y,z+.024), .072,.048,brass)
    cylinder("Beeswax candle", (x,y,z+.122), .027,.155,wax)
    cylinder("Wick", (x,y,z+.206), .003,.016,wick,bevel=0)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12, radius=.020, location=(x,y,z+.235))
    bpy.context.object.scale=(.46,.46,1.60)
    finish("Candle flame",fire)
    bpy.ops.object.light_add(type="POINT", location=(x,y,z+.24))
    bpy.context.object.name="Candle light"
    bpy.context.object.data.energy=10
    bpy.context.object.data.color=(1,.52,.24)
    bpy.context.object.data.shadow_soft_size=.095

# Reference-driven architecture, all dimensions in meters. Preserve poker and bar coordinates.
mortar=material("Dark lime mortar",(.045,.036,.028),.96)
iron=material("Hammered wrought iron",(.045,.033,.023),.43,.76)
gold=material("Worn gilded relief",(.65,.35,.075),.34,.73)
ember=material("Glowing embers",(1,.12,.012),.7,glow=2)
soot=material("Soot dark stone",(.038,.029,.023),.95)
glass=material("Blue rippled glass",(.045,.16,.40),.28,glow=.42)
ruby=material("Ruby stained glass",(.37,.022,.028),.28,glow=.16)
amber=material("Amber stained glass",(.55,.25,.025),.28,glow=.24)
green=material("Green stained glass",(.035,.21,.07),.30,glow=.17)
surface(iron,"hammered iron",(.018,.014,.011),(.14,.10,.065))
surface(wine,"red woven cloth",(.09,.008,.016),(.42,.037,.055))
surface(blue,"blue woven cloth",(.008,.024,.07),(.06,.13,.35))

def beam(name,a,b,w,d,mat=oak,bevel=.012):
    a,b=Vector(a),Vector(b)
    obj=box(name,(a+b)/2,(w,d,(b-a).length),mat,bevel)
    obj.rotation_euler=(b-a).to_track_quat("Z","Y").to_euler()
    return obj

def rod(name,a,b,r,mat):
    a,b=Vector(a),Vector(b)
    bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=r,depth=(b-a).length,location=(a+b)/2)
    obj=finish(name,mat)
    obj.rotation_euler=(b-a).to_track_quat("Z","Y").to_euler()
    return obj

def ring(name,p,major,minor,mat,rotation=(0,0,0),stretch=1):
    bpy.ops.mesh.primitive_torus_add(major_segments=24,minor_segments=8,location=p,
      major_radius=major,minor_radius=minor,rotation=rotation)
    obj=finish(name,mat)
    obj.scale.x=stretch
    return obj

def profile(name,p,levels,mat,segments=16):
    verts=[(p[0]+r*math.cos(math.tau*j/segments),p[1]+r*math.sin(math.tau*j/segments),p[2]+z)
      for z,r in levels for j in range(segments)]
    faces=[(i*segments+j,i*segments+(j+1)%segments,(i+1)*segments+(j+1)%segments,(i+1)*segments+j)
      for i in range(len(levels)-1) for j in range(segments)]
    faces.extend([tuple(reversed(range(segments))),tuple(range((len(levels)-1)*segments,len(levels)*segments))])
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
    obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj)
    mesh.materials.append(mat)
    uv=mesh.uv_layers.new()
    for poly in mesh.polygons:
        poly.use_smooth=len(poly.vertices)==4
        for li in poly.loop_indices:
            v=mesh.loops[li].vertex_index;uv.data[li].uv=(v%segments/segments,v//segments/max(1,len(levels)-1))
    return obj

def rock(name,p,d,mat=stone):
    obj=box(name,p,d,mat,.025)
    for v in obj.data.vertices:
        for k in range(3):v.co[k]+=rng.uniform(-.012,.012)
    obj.rotation_euler.y=rng.uniform(-.045,.045)
    return obj

def plate(name,p,dimensions,mat=iron):
    box(name,p,dimensions,mat,.008)
    for dx in (-dimensions[0]*.32,dimensions[0]*.32):
        for dz in (-dimensions[2]*.32,dimensions[2]*.32):
            rod("Rounded forged rivet",(p[0]+dx,p[1]-.035,p[2]+dz),(p[0]+dx,p[1]-.053,p[2]+dz),.014,gold)

def outline(name,pts,r,mat):
    for a,b in zip(pts,pts[1:]):rod(name,a,b,r,mat)

def panel(name,points,y,depth,mat):
    n=len(points)
    verts=[(x,y+dy,z) for dy in (-depth/2,depth/2) for x,z in points]
    faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
    obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj);mesh.materials.append(mat)
    uv=mesh.uv_layers.new()
    minx=min(x for x,z in points);maxx=max(x for x,z in points)
    minz=min(z for x,z in points);maxz=max(z for x,z in points)
    for poly in mesh.polygons:
        for li in poly.loop_indices:
            x,_,z=verts[mesh.loops[li].vertex_index]
            uv.data[li].uv=((x-minx)/max(.001,maxx-minx),(z-minz)/max(.001,maxz-minz))
    mod=obj.modifiers.new("Worn rounded edges","BEVEL");mod.width=.008;mod.segments=2
    return obj

# Planked floor, rear wall with real open window bays, and heavy carved timber frame.
# Full pub footprint, accounting for the runtime -90 degree rotation and .8 scale.
floor_oak=material("Warm satin hardwood",(.18,.075,.025),.38)
surface(floor_oak,"oak",(.045,.014,.005),(.34,.15,.055))
box("Full floor backing",(1.25,0,-.125),(12,16.25,.23),mortar,.002)
for row in range(65):
    y=-8.125+(row+.5)*.25
    x=-4.75
    while x<7.25-.0001:
        length=min(7.25-x,(1.0+(row%3)*.45) if x==-4.75 else rng.uniform(1.65,3.15))
        plank=box("Staggered oak floorboard",(x+length/2,y,-.046),(max(.002,length-.003),.247,.085),floor_oak,.002)
        shift=rng.random()
        for poly in plank.data.polygons:
            if abs(poly.normal.z)>.9:
                for li in poly.loop_indices:
                    q=plank.data.vertices[plank.data.loops[li].vertex_index].co
                    plank.data.uv_layers.active.data[li].uv=(q.y/.25+.5,q.x/2.4+shift)
        x+=length
rug=material("Woven garnet and gold carpet",(.21,.025,.028),.94)
n=1024
yy,xx=np.mgrid[0:n,0:n]/n
edge=np.minimum(np.minimum(xx,1-xx),np.minimum(yy,1-yy))
mask=((edge>.026)&(edge<.035))|((edge>.105)&(edge<.115))
mask|=(edge>.044)&(edge<.097)&(np.abs(np.sin(xx*math.tau*24)+np.sin(yy*math.tau*24))<.28)
mask|=(edge>.13)&(np.abs(np.abs((xx*5)%1-.5)+np.abs((yy*5)%1-.5)-.27)<.024)
base=np.zeros((n,n,3),np.float32);base[:]=(.19,.025,.028);base[mask]=(.57,.30,.07)
base*= .83+.28*np.random.default_rng(412).random((n,n,1))
image=bpy.data.images.new("Woven carpet atlas",n,n,alpha=False)
image.pixels.foreach_set(np.concatenate((base,np.ones((n,n,1),np.float32)),axis=2).ravel())
image.pack()
tex=rug.node_tree.nodes.new("ShaderNodeTexImage");tex.image=image
rug.node_tree.links.new(tex.outputs["Color"],rug.node_tree.nodes.get("Principled BSDF").inputs["Base Color"])
box("Poker woven carpet",(0,0,.001),(4.3,3.5,.004),rug,.001)
fixed_objects=set(bpy.context.scene.objects)
window_x=(-2.85,2.82)
for row in range(21):
    z=.15+row*.275
    for col in range(18):
        x=(col-8.5)*.445+(.12 if row%2 else 0)
        if any(abs(x-c)<.72 and (1.25<z<2.73 or 4.0<z<5.33) for c in window_x):continue
        rock("Individually weathered masonry",(x,4.14+rng.uniform(-.012,.012),z),(.435,.20,.264))
for x in (-3.95,-1.85,1.85,3.95):
    box("Massive timber post",(x,3.96,2.95),(.23,.32,5.9),oak,.025)
    for z in (.27,2.78,3.36,5.49):plate("Iron post strap",(x,3.77,z),(.26,.045,.16))
    for sign in (-1,1):
        if abs(x+sign*.65)<4:
            beam("Curved timber knee brace",(x,3.91,2.15),(x+sign*.69,3.91,2.87),.15,.19)
    for j in range(4):
        z=.7+j*.19
        for sign in (-1,1):
            outline("Raised foliate carving",[(x,3.785,z),(x+sign*.055,3.785,z+.08),(x+sign*.075,3.785,z+.16)],.012,oak)
for z in (2.93,3.30,5.65):
    box("Continuous moulded crossbeam",(0,3.94,z),(8,.31,.22),oak,.022)
# Balcony platform, carved newels and turned spindles; no geometry in the poker space below.
box("Gallery deck",(0,3.43,3.05),(8,1.25,.15),oak,.02)
for x in (-3.9,-1.95,0,1.95,3.9):
    box("Balcony newel",(x,2.79,3.61),(.18,.18,1.02),oak,.015)
    for z in (3.14,4.06,4.13):box("Layered newel cap",(x,2.79,z),(.23,.23,.075),oak)
    for z in (3.4,3.6,3.8):outline("Carved newel leaf",[(x-.05,2.69,z),(x,2.675,z+.08),(x+.05,2.69,z)],.012,oak)
for z in (3.19,4.03):
    for lo,hi in ((-4,-3.85),(-2.45,4)):
        box("Moulded gallery rail",((lo+hi)/2,2.79,z),(hi-lo,.17,.11),oak,.016)
for i in range(35):
    x=-3.78+i*.222
    if -3.85<x<-2.45 or min(abs(x-c) for c in (-3.9,-1.95,0,1.95,3.9))<.15:continue
    profile("Turned oak baluster",(x,2.79,3.25),[(0,.056),(.06,.055),(.09,.038),(.16,.035),(.23,.06),(.33,.072),(.43,.061),(.54,.036),(.62,.037),(.67,.055),(.73,.055)],oak)
for x in (-3.6,-1.8,1.8,3.6):
    beam("Gallery support brace",(x,3.92,2.25),(x,2.82,2.97),.18,.18)

# Walkable staircase and handrails, matched by the runtime collision coordinates.
for i in range(20):
    top=(i+1)*3.125/20
    y=-2.61+(i+.5)*.27
    box("Oak stair riser",(-3.15,y,top/2),(1.27,.27,top),oak,.003)
    box("Polished stair tread",(-3.15,y-.012,top-.026),(1.34,.294,.052),floor_oak,.009)
for side in (-1,1):
    x=-3.15+side*.68
    beam("Carved ascending handrail",(x,-2.61,1.04),(x,2.79,4.165),.12,.11,oak,.014)
    for i in range(0,20,2):
        y=-2.61+(i+.5)*.27;top=(i+1)*3.125/20
        profile("Turned stair baluster",(x,y,top),[(0,.055),(.08,.04),(.23,.046),(.46,.064),(.68,.04),(.94,.05)],oak)
    for y,z in ((-2.61,.08),(2.79,3.125)):
        box("Stair newel",(x,y,z+.51),(.15,.15,1.02),oak,.013)
        profile("Newel finial",(x,y,z+1.01),[(0,.085),(.05,.09),(.10,.05),(.15,.065),(.20,.015)],brass)
for x in (-3.95,3.95):
    for z in (3.19,4.03):box("Gallery return rail",(x,3.43,z),(.15,1.25,.11),oak,.014)
    for y in (3.0,3.28,3.56,3.84):
        profile("Gallery return baluster",(x,y,3.25),[(0,.05),(.12,.04),(.32,.065),(.52,.04),(.73,.05)],oak)
leather=material("Antique red leather",(.19,.025,.02),.54)
surface(leather,"worn leather",(.06,.008,.006),(.31,.065,.035))
for i in range(6):
    angle=math.tau*i/6;x,y=1.48*math.sin(angle),1.18*math.cos(angle)
    yaw=math.atan2(-x,y)
    pad=box("Leather seat cushion",(x,y,.49),(.40,.41,.07),leather,.035);pad.rotation_euler.z=yaw
    pad=box("Padded chair back",(x+.16*math.sin(angle),y+.16*math.cos(angle),.80),(.39,.07,.46),leather,.025);pad.rotation_euler.z=yaw
# The back bar runs from the hearth to the entry end of the wall.
# Leave a full standing aisle between the counter and the bottle shelves.
rear_shift = 3.65
for obj in list(fixed_objects):
    if obj.location.y>=2.75 and obj.name.startswith(("Bar ", "Polished bar","Bottle ","Candlestick","Beeswax","Wick","Candle")):
        obj.location.x=obj.location.x*1.28+4.10
        if obj.name.startswith(("Bar front","Polished bar","Bar backboard","Bottle shelf","Bar brass")):
            obj.scale.x*=1.28
        if obj.location.y < 3.5:
            obj.location.y-=.75
        obj.location.y+=rear_shift
for x in (1.35,6.85):
    box("Counter end return",(x,3.15,.55),(.15,1.48,1.1),oak,.016)
    box("Brass return trim",(x,3.15,1.11),(.16,1.48,.04),brass,.008)
for i in range(8):
    x=1.65+i*.70
    box("Raised oak panel",(x,2.08,.60),(.62,.06,.78),oak,.018)
    box("Brass panel accent",(x,2.04,.96),(.56,.02,.024),brass,.003)

# Separate hearth stones, hollow firebox, stone mantel, tapering chimney and open flue.
fx=-.05
for side in (-1,1):
    for level in range(6):
        rock("Rough hearth jamb",(fx+side*.65,3.62,.15+level*.235),(.33,.65,.224))
for i in range(13):
    a=math.pi*i/12
    obj=rock("Arch voussoir",(fx+.63*math.cos(a),3.61,1.31+.49*math.sin(a)),(.22,.63,.24))
    obj.rotation_euler.y=math.pi/2-a
for x in (-.65,-.22,.22,.65):rock("Hearth flagstone",(fx+x,3.35,.08),(.43,1.16,.15))
for row in range(6):
    for col in range(5):rock("Soot stained firebox lining",(fx+(col-2)*.19,3.99,.12+row*.21),(.18,.10,.20),soot)
for j in range(6):rock("Stone mantel block",(fx+(j-2.5)*.32,3.62,1.96),(.315,.80,.23))
for row in range(14):
    z=2.17+row*.245;w=max(.42,.82-row*.027)
    for side in (-1,1):
        for y in (3.57,3.87):rock("Chimney side stone",(fx+side*w,y,z),(.27,.29,.235))
    for col in range(4):
        x=fx+(col-1.5)*w*.53
        for y in (3.46,4.00):rock("Chimney face stone",(x,y,z),(w*.53-.008,.17,.235))
# No filled flame-shaped cylinders: keep hearth ready for separate animated fire FX.
for i in range(7):
    a=(i-3)*.14
    rod("Split hearth log",(fx+a-.16,3.36,.23+i%2*.09),(fx+a+.14,3.66,.25),.055,oak)
    rock("Ember bed",(fx+a,3.44,.155),(.115,.19,.025),ember)
for x in (-.48,-.24,0,.24,.48):
    rod("Wrought iron grate upright",(fx+x,3.12,.13),(fx+x,3.12,.49),.022,iron)
for z in (.22,.39):rod("Grate cross rail",(fx-.53,3.12,z),(fx+.53,3.12,z),.022,iron)
shield=[(fx-.29,2.91),(fx+.29,2.91),(fx+.25,2.58),(fx,2.37),(fx-.25,2.58)]
panel("Blue heraldic shield",shield,3.32,.06,blue)
outline("Shield gilded edging",[(x,3.277,z) for x,z in shield+[shield[0]]],.017,gold)
for sign in (-1,1):
    rod("Crossed sword blade",(fx-sign*.39,3.39,2.28),(fx+sign*.37,3.39,3.04),.023,iron)
    rod("Sword gilded crossguard",(fx+sign*.23,3.35,3.0),(fx+sign*.48,3.35,2.84),.022,gold)

# Stained glass: true diamond lead lattice and arched framing.
for cx in window_x:
    for bottom in (1.25,4.0):
        width=.59; spring=bottom+.91;top=spring+width
        pts=[(cx-width,bottom),(cx+width,bottom),(cx+width,spring)]
        pts += [(cx+width*math.cos(math.pi*i/24),spring+width*math.sin(math.pi*i/24)) for i in range(1,25)]
        panel("Arched glass infill",pts,4.03,.028,glass)
        outline("Thick oak arch",[(x,3.91,z) for x,z in pts+[pts[0]]],.055,oak)
        rod("Central oak mullion",(cx,3.91,bottom),(cx,3.91,top-.035),.035,oak)
        for side in (-1,1):
            for j in range(4):
                z=bottom+.12+j*.23;x=cx+side*.47
                diamond=[(x,z-.10),(x+.085,z),(x,z+.10),(x-.085,z)]
                panel("Coloured border glass",diamond,3.99,.016,(ruby,amber,green)[j%3])
                outline("Lead came",[(a,3.966,b) for a,b in diamond+[diamond[0]]],.010,iron)
        # Clip diagonal strokes to the rectangular central pane area.
        for sign in (-1,1):
            for j in range(-5,9):
                a=j*.19;lo=max(-.38,-a if sign==1 else a-.90);hi=min(.38,.90-a if sign==1 else a)
                if hi>lo:rod("Diamond lead lattice",(cx+lo,3.96,bottom+a+sign*lo),(cx+hi,3.96,bottom+a+sign*hi),.009,iron)
        box("Deep oak sill",(cx,3.91,bottom-.045),(1.38,.32,.12),oak,.015)
        for z in (bottom+.22,spring-.08):
            for side in (-1,1):plate("Window iron strap",(cx+side*.59,3.85,z),(.14,.03,.07))

# Cloth banners with modeled drape, gold edge cords, hanging loops and gold heraldic relief.
def fleur(x,y,z,scale):
    for sign in (-1,1):
        outline("Gilded fleur petal",[(x,y,z-.13*scale),(x+sign*.12*scale,y,z+.03*scale),
             (x+sign*.15*scale,y,z+.13*scale),(x+sign*.06*scale,y,z+.10*scale),(x,y,z-.01*scale)],.014*scale,gold)
    outline("Gilded fleur stem",[(x,y,z-.22*scale),(x,y,z+.19*scale)],.019*scale,gold)
    rod("Fleur band",(x-.08*scale,y,z-.04*scale),(x+.08*scale,y,z-.04*scale),.016*scale,gold)
for cx,mat in ((-1.48,wine),(1.48,blue)):
    ztop=3.15; y=2.64; verts=[]; faces=[]; n=24;m=28
    for j in range(m+1):
        t=j/m
        for i in range(n+1):
            u=i/n;x=cx+(u-.5)*.70
            z=ztop-t*(.91+.32*(1-abs(2*u-1)))
            verts.append((x,y+.035*math.cos(u*math.tau*3)*(.35+.65*t),z))
    for j in range(m):
        for i in range(n):
            k=j*(n+1)+i;faces.append((k,k+1,k+n+2,k+n+1))
    mesh=bpy.data.meshes.new("Woven banner");mesh.from_pydata(verts,[],faces);mesh.update()
    obj=bpy.data.objects.new("Draped heraldic cloth",mesh);bpy.context.collection.objects.link(obj);mesh.materials.append(mat)
    uv=mesh.uv_layers.new()
    for p in mesh.polygons:
        p.use_smooth=True
        for li in p.loop_indices:
            v=mesh.loops[li].vertex_index;uv.data[li].uv=(v%(n+1)/n,1-v//(n+1)/m)
    obj.modifiers.new("Cloth thickness","SOLIDIFY").thickness=.008
    for edge in ([verts[j*(n+1)] for j in range(m+1)],[verts[j*(n+1)+n] for j in range(m+1)],verts[-(n+1):]):
        outline("Gold stitched hem",[(x,y-.008,z) for x,y,z in edge],.011,gold)
    rod("Banner hanging pole",(cx-.46,y,ztop+.05),(cx+.46,y,ztop+.05),.028,oak)
    for i in range(4):ring("Banner suspension loop",(cx-.27+i*.18,y,ztop+.025),.04,.009,gold,(0,math.pi/2,0))
    fleur(cx,y-.055,ztop-.48,1.4)
    for dx in (-.2,.2):fleur(cx+dx,y-.055,ztop-.20,.42)

# Move the whole rear assembly together, including stairs and gallery.
for obj in list(bpy.context.scene.objects):
    if obj not in fixed_objects and not obj.name.startswith(("Leather seat cushion","Padded chair back")):
        obj.location.y+=rear_shift
bpy.context.view_layer.update()
assert abs(bpy.data.objects["Polished bar top"].location.y - 6.1)<.001
assert abs(bpy.data.objects["Gallery deck"].location.y - 7.08)<.001
assert abs(bpy.data.objects["Oak stair riser"].location.y - 1.175)<.001

# Double-faced sculpted tavern sign, gilded typography, crown, tankards and real chain links.
sx=2.65;sy=1.35;sz=3.03
shape=[(-.68,-.34),(-.74,-.24),(-.74,.20),(-.64,.30),(-.30,.30),(-.23,.43),
       (.23,.43),(.30,.30),(.64,.30),(.74,.20),(.74,-.24),(.68,-.34)]
panel("Carved pub sign board",[(sx+x,sz+z) for x,z in shape],sy,.09,oak)
def letters(body,center,size,side):
    bpy.ops.object.text_add(location=center,rotation=(math.pi/2,0,0 if side<0 else math.pi))
    obj=bpy.context.object;obj.name="Raised "+body
    obj.data.body=body;obj.data.align_x="CENTER";obj.data.align_y="CENTER"
    obj.data.size=size;obj.data.extrude=.006;obj.data.bevel_depth=.002
    font=Path("C:/Windows/Fonts/georgiab.ttf")
    if font.exists():obj.data.font=bpy.data.fonts.load(str(font))
    obj.data.materials.append(gold)
    bpy.ops.object.convert(target="MESH")
for side in (-1,1):
    y=sy+side*.051
    outline("Gilded carved sign perimeter",[(sx+x,y,sz+z) for x,z in shape+[shape[0]]],.012,gold)
    letters("The Gilded Crown",(sx,y,sz+.11),.134,side)
    letters("PUB",(sx,y,sz-.13),.255,side)
    letters("♛",(sx,y,sz+.31),.17,side)
    for sign in (-1,1):
        x=sx+sign*.53
        box("Tankard relief",(x,y,sz-.14),(.115,.027,.15),gold,.012)
        ring("Tankard handle",(x+sign*.07,y,sz-.13),.042,.009,gold,(math.pi/2,0,0))
        box("Foam relief",(x,y,sz-.061),(.13,.025,.035),wax,.01)
rod("Forged sign bracket",(sx-.84,sy,3.72),(sx+.84,sy,3.72),.032,iron)
for x in (sx-.53,sx+.53):
    for i in range(5):ring("Interlocked sign chain",(x,sy,3.68-i*.068),.045,.010,iron,(math.pi/2,0,i%2*math.pi/2),1.22)
beam("Sign bracket brace",(sx-.83,sy,3.38),(sx-.30,sy,3.70),.035,.035,iron)

# Wrought iron chandelier: ring, spokes, chains, candle cups, wax drips and wicks.
cx,cy,cz=0,.15,4.25
for i in range(48):
    a=math.tau*i/48;b=math.tau*(i+1)/48
    beam("Hammered chandelier ring",(cx+.88*math.cos(a),cy+.88*math.sin(a),cz),
         (cx+.88*math.cos(b),cy+.88*math.sin(b),cz),.055,.085,iron,.008)
for i in range(12):
    a=math.tau*i/12;x=cx+.88*math.cos(a);y=cy+.88*math.sin(a)
    if i%2==0:beam("Chandelier radial spoke",(cx,cy,cz),(x,y,cz),.045,.045,iron)
    profile("Forged candle cup",(x,y,cz+.035),[(0,.025),(.035,.055),(.045,.068),(.06,.065)],iron)
    h=.11+rng.random()*.065
    profile("Beeswax pillar",(x,y,cz+.095),[(0,.035),(h*.75,.035),(h,.031)],wax)
    for k in range(4):
        t=k*math.tau/4
        rod("Raised wax drip",(x+.034*math.cos(t),y+.034*math.sin(t),cz+.095+h*.35),(x+.033*math.cos(t),y+.033*math.sin(t),cz+.095+h*.92),.006,wax)
    rod("Black candle wick",(x,y,cz+.095+h),(x,y,cz+.11+h),.003,wick)
    if i%3==0:
        a0=Vector((x,y,cz+.05));a1=Vector((cx,cy,5.42))
        for j in range(14):
            p=a0.lerp(a1,j/13)
            ring("Interlocking suspension chain",p,.047,.010,iron,(math.pi/2,0,j%2*math.pi/2),1.15)
profile("Central chandelier hub",(cx,cy,cz-.12),[(0,.04),(.05,.09),(.10,.12),(.17,.10)],iron)
# The game's fire/candle effects should be spawned independently; avoid solid flame geometry here.
# Thin repeating brass diamonds on the felt, matching the reference's border.
for i in range(56):
    angle=math.tau*i/56
    x,y=1.19*math.cos(angle),.726*math.sin(angle)
    mark=box("Felt border inlay",(x,y,.857),(.033,.012,.002),brass,.001)
    mark.rotation_euler.z=math.atan2(.726*math.cos(angle),-1.19*math.sin(angle))+.52
# Runtime rotates the pub -90 degrees about Z for its building alignment.
# Counter-rotate only the poker furniture, preserving the architecture and
# aligning the oval, all six chairs, cards and chips to the runtime X axis.
poker_prefixes = ("Oval oak table rail", "Brass table inlay", "Inset red playing surface",
                  "Table leg", "Chair seat", "Chair back", "Chair leg",
                  "Poker chip", "Chip edge inset", "Face-down card", "Card back inlay",
                  "Community slot border", "Leather seat cushion", "Padded chair back",
                  "Felt border inlay", "Poker woven carpet")
from mathutils import Matrix
poker_rotation = Matrix.Rotation(math.pi / 2, 4, "Z")
for obj in list(bpy.context.scene.objects):
    on_table = (obj.name.startswith(("Candlestick base", "Beeswax candle", "Wick",
                                     "Candle flame", "Candle light"))
                and abs(abs(obj.location.x) - 1.1) < .01
                and abs(obj.location.y - .16) < .01)
    if obj.name.startswith(poker_prefixes) or on_table:
        obj.matrix_world = poker_rotation @ obj.matrix_world
bpy.context.view_layer.update()
rail = bpy.data.objects["Oval oak table rail"]
points = [rail.matrix_world @ Vector(corner) for corner in rail.bound_box]
span_x = max(p.x for p in points) - min(p.x for p in points)
span_y = max(p.y for p in points) - min(p.y for p in points)
assert span_y > span_x * 1.5, "Poker oval must be long along local Y before pub rotation"

bpy.ops.wm.save_as_mainfile(filepath=str(out / "Gilded_Crown_Props.blend"))
bpy.ops.export_scene.gltf(filepath=str(out / "Gilded_Crown_Props.glb"), export_format="GLB",
                          export_apply=True, export_lights=True)

