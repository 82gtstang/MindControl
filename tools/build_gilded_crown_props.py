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
    n = 256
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
felt = material("Deep emerald felt", (.026, .102, .055), .93)
brass = material("Aged brass", (.55, .31, .09), .28, .71)
wax = material("Ivory beeswax", (.88, .68, .38), .62)
fire = material("Amber flame", (1, .28, .028), .25, glow=8)
wick = material("Charcoal", (.022, .014, .013))
cream = material("Card paper", (.94, .89, .76))
wine = material("Oxblood", (.34, .025, .048))
blue = material("Midnight blue", (.023, .064, .20))
stone = material("Warm limestone", (.21, .16, .12), .95)


surface(oak,"oak",(.025,.007,.003),(.24,.082,.023))
surface(felt,"felt",(.014,.038,.023),(.055,.132,.075))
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
cylinder("Inset emerald playing surface", (0, 0, .850), .753, .009, felt, 1.63)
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

# Timber-framed rear wall and fireplace, modeled from the approved composition.
mortar = material("Dark mortar",(.045,.036,.028),.96)
iron = material("Blackened iron",(.033,.029,.025),.43,.58)
ember = material("Fire embers",(1,.16,.014),.38,glow=5)
glass = material("Night window glass",(.07,.17,.22),.21,glow=.7)
box("Tavern floor", (0,1,-.13), (8,8,.22), mortar)
for row in range(12):
    for col in range(12):
        x = (col-5.5)*.65 + (.15 if row%2 else 0)
        y = -3.2+row*.65
        box("Worn limestone floor flag", (x,y,-.045+rng.uniform(-.005,.005)), (.632,.631,.085),stone,.009)
box("Rear mortar backing", (0,4.23,1.95), (8,.18,3.9), mortar)
for row in range(13):
    for col in range(17):
        x=(col-8)*.46+(.23 if row%2 else 0)
        z=.15+row*.298
        box("Hand-laid stone wall", (x,4.106+rng.uniform(-.016,.018),z), (.443,.15,.279),stone,.022)
for x in (-3.9,-1.72,1.7,3.9):
    box("Heavy timber upright",(x,3.99,1.86),(.16,.26,3.72),oak,.024)
for z in (2.75,3.66):
    box("Crossbeam",(0,3.97,z),(8,.24,.19),oak,.026)
# Relocate the bar and shelves to the right, leaving room for the hearth.
for obj in bpy.context.scene.objects:
    if obj.location.y>=2.75 and obj.name.startswith(("Bar ", "Polished bar","Bottle ","Candlestick","Beeswax","Wick","Candle")):
        obj.location.x = obj.location.x*.49+2.53
        if obj.name.startswith(("Bar front","Polished bar","Bar backboard","Bottle shelf","Bar brass")):
            obj.scale.x *= .49
fire_x=-.05
for side in (-1,1):
    for level in range(6):
        box("Hearth jamb block",(fire_x+side*.59,3.77,.16+level*.22),(.30,.46,.20),stone,.029)
for i in range(13):
    angle=math.pi*i/12
    arch=box("Fireplace arch stone",(fire_x+.56*math.cos(angle),3.77,1.25+.53*math.sin(angle)),(.22,.45,.20),stone,.024)
    arch.rotation_euler.y=angle-math.pi/2
box("Hearth slab",(fire_x,3.56,.07),(1.69,.99,.14),stone,.035)
box("Shadowed firebox",(fire_x,4.015,.68),(.98,.04,1.19),iron)
box("Mantel shelf",(fire_x,3.63,1.94),(1.81,.65,.16),oak,.045)
for i in range(5):
    log=box("Hearth split log",(fire_x+(i-2)*.13,3.63,.18),(.37,.09,.09),oak,.014)
    log.rotation_euler.z=(-1)**i*.58
    flame = cylinder("Hearth flame",(fire_x+(i-2)*.14,3.60,.26),.07,.20+rng.random()*.19,ember,bevel=.019)
    flame.scale.y=.50
bpy.ops.object.light_add(type="POINT",location=(fire_x,3.43,.52))
bpy.context.object.data.energy=145
bpy.context.object.data.color=(1,.31,.07)
bpy.context.object.data.shadow_soft_size=.28
for x in (-2.98,):
    box("Blue leaded window",(x,3.993,2.19),(1.25,.05,1.36),glass,.012)
    for dx in (-.63,-.21,.21,.63):
        box("Window upright",(x+dx,3.955,2.19),(.05,.09,1.43),oak)
    for z in (1.49,1.96,2.42,2.89):
        box("Window crossbar",(x,3.95,z),(1.32,.09,.053),oak)
for x,z,color in ((-1.43,2.74,wine),(.94,2.95,blue)):
    box("Gilt picture frame",(x,3.91,z),(.62,.10,.76),brass,.035)
    box("Framed dyed heraldic panel",(x,3.85,z),(.53,.025,.66),color)
    for i in range(8):
        angle=math.tau*i/8
        mark=box("Raised gilded heraldic ornament",(x+.13*math.cos(angle),3.828,z+.15*math.sin(angle)),(.18,.02,.029),brass,.008)
        mark.rotation_euler.y=-angle
# Thin repeating brass diamonds on the felt, matching the reference's border.
for i in range(56):
    angle=math.tau*i/56
    x,y=1.19*math.cos(angle),.726*math.sin(angle)
    mark=box("Felt border inlay",(x,y,.857),(.033,.012,.002),brass,.001)
    mark.rotation_euler.z=math.atan2(.726*math.cos(angle),-1.19*math.sin(angle))+.52
bpy.ops.wm.save_as_mainfile(filepath=str(out / "Gilded_Crown_Props.blend"))
bpy.ops.export_scene.gltf(filepath=str(out / "Gilded_Crown_Props.glb"), export_format="GLB",
                          export_apply=True, export_lights=True)
