"""Generate the Gilded Crown's editable poker set and tavern furnishings."""
import math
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

# Framed reliefs use original in-world designs rather than a flat photo plane.
for index,x in enumerate((-2.12,2.12)):
    box("Portrait frame", (x,3.87,2.96), (.77,.12,.92), brass,.034)
    box("Portrait field", (x,3.795,2.96), (.66,.026,.81), (wine,blue)[index])
    for offset, width, height in ((-.18,.46,.25),(-.03,.26,.16),(.13,.20,.24)):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=28, ring_count=16, location=(x,3.774,2.96+offset))
        bpy.context.object.scale=(width/2,.022,height/2)
        finish("Cast portrait relief",brass)

box("Tavern floor", (0,1,-.08), (6,7,.16), stone)
box("Stone bar wall", (0,4.04,1.65), (6,.22,3.3), stone)
bpy.ops.wm.save_as_mainfile(filepath=str(out / "Gilded_Crown_Props.blend"))
bpy.ops.export_scene.gltf(filepath=str(out / "Gilded_Crown_Props.glb"), export_format="GLB",
                          export_apply=True, export_lights=True)
