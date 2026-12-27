"""Bake the pub layout and reconstructed NPCs into mobile mesh inputs."""
from pathlib import Path
from statistics import median
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree


def verify_hall(mesh):
    """Measure actual exported geometry at gameplay coordinates before axis conversion."""
    tree = BVHTree.FromPolygons([v.co for v in mesh.vertices],
                                [tuple(p.vertices) for p in mesh.polygons])
    def floor(x, y, target):
        hit = tree.ray_cast((x/100, y/100, (target+22)/100), (0,0,-1), .35)[0]
        if hit is None or abs(hit.z*100-target) > 1.:
            raise RuntimeError(f"Unexpected hall surface at {x}, {y}: expected {target} cm, got {hit}")

    floor(0, 100, 68.36)
    floor(-400, -245, 83)
    floor(298, -245, 81)
    # Exercise the exported mesh at both performance lanes. Eight treads
    # lead to the ninth rise at the front lip of the six-foot deck.
    deck = 182.88
    for y in (665, 760, 865):  # Avoid the 3 mm joint at 765.
        for i in range(9):
            floor(10 - 25 * (i + .5), y, deck * (i + 1) / 9)
        floor(-326, y, deck)
        floor(-395, y, deck)
    for seat in range(-4, 5):
        c, s = math.cos(.106 * seat), math.sin(.106 * seat)
        x, y = -326 + 662 * c, 765 + 662 * s
        floor(x, y, 46.5)
        eye = Vector(((x + 68*c + 23*s)/100, (y + 68*s - 23*c)/100, 1.45))
        for lane in (6.65, 8.65):
            for z in (2.20, 2.75, 3.55):
                line = Vector((-3.26, lane, z)) - eye
                if tree.ray_cast(eye, line.normalized(), line.length)[0] is not None:
                    raise RuntimeError(f"Stage sightline obstructed from chair {seat+5}")
    print("CROWN_STAGE_VERIFIED 182.88 cm, 9 seats, 54 clear sightlines", flush=True)
    for i in range(20):
        floor(512,600+i*30,16.3*(i+1))
    floor(512,1300,326)
    floor(0,1340,326)
    floor(-530,800,326)
    for x in (-70,0,70):
        for z in (55,126,189):
            if tree.ray_cast((x/100,-4.85,z/100),(0,1,0),1.55)[0] is not None:
                raise RuntimeError("Interior mesh obstructs the entrance")
    for x in (-535,-510):
        for z in (405,498):
            if tree.ray_cast((x/100,-3.25,z/100),(0,1,0),16)[0] is not None:
                raise RuntimeError(f"Gallery aisle blocked at {x}, {z}")
    for y in (1320,1350):
        for z in (405,498):
            if tree.ray_cast((-5.1,y/100,z/100),(1,0,0),10.25)[0] is not None:
                raise RuntimeError(f"Return behind chimney blocked at {y}, {z}")


def smoothstep(low, high, value):
    fraction = min(1.0, max(0.0, (value - low) / (high - low)))
    return fraction * fraction * (3.0 - 2.0 * fraction)


def rig_character(mesh, name):
    """Skin the original posed reconstruction and bake a seamless pub motion."""
    height = mesh.dimensions.z
    half_width = max(abs(vertex.co.y) for vertex in mesh.data.vertices)
    bartender = name == "Bartender"
    armature = bpy.data.armatures.new(name + "Skeleton")
    rig = bpy.data.objects.new(name + "Rig", armature)
    bpy.context.collection.objects.link(rig)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")

    def bone(label, head, tail, parent=None):
        joint = armature.edit_bones.new(label)
        joint.head = head
        joint.tail = tail
        joint.parent = parent
        return joint

    root = bone("pelvis", (0, 0, 0), (0, 0, .32 * height))
    chest = bone("chest", (0, 0, .47 * height), (0, 0, .72 * height), root)
    bone("head", (0, 0, .76 * height), (0, 0, height), chest)
    for label, side in (("hand_l", 1), ("hand_r", -1)):
        bone(label, (0, side * .64 * half_width, .55 * height),
             (.12 * height, side * .64 * half_width, .55 * height), chest)
    bpy.ops.object.mode_set(mode="OBJECT")

    modifier = mesh.modifiers.new("Gilded Crown rig", "ARMATURE")
    modifier.object = rig
    mesh.parent = rig
    groups = {joint.name: mesh.vertex_groups.new(name=joint.name) for joint in armature.bones}
    for vertex in mesh.data.vertices:
        _, y, z = vertex.co
        z /= height
        side = y / half_width
        torso = smoothstep(.32, .62, z)
        head = smoothstep(.69, .85, z)
        hand = .72 * smoothstep(.43, .82, abs(side)) * smoothstep(.30, .52, z) * (1 - smoothstep(.61, .76, z))
        weights = {"pelvis": (1 - torso) * (1 - hand),
                   "chest": torso * (1 - head) * (1 - hand),
                   "head": torso * head * (1 - hand),
                   "hand_l" if side >= 0 else "hand_r": hand}
        for label, weight in weights.items():
            if weight > 0:
                groups[label].add([vertex.index], weight, "REPLACE")

    duration = 6.0
    frames = round(duration * 60)
    scene = bpy.context.scene
    scene.render.fps = 60
    scene.frame_end = frames + 1
    rig.animation_data_create()
    rig.animation_data.action = bpy.data.actions.new(name + "_PubLoop")
    offset = ("Bartender", "Borin", "Elira", "Kellan", "Raven", "Thorn").index(name) * .86
    for i in range(frames + 1):
        phase = (2 * math.pi * (i % frames)) / frames + offset
        reaction = max(0., math.sin(phase)) ** 6
        breath = math.sin(2 * phase)
        tracks = {
            "chest": (.016 * breath, .027 * math.sin(phase), .033 * reaction),
            "head": (-.054 * reaction, .10 * math.sin(phase), -.026 * breath),
            "hand_l": (.028 * breath, .018 * reaction, .080 * reaction),
            "hand_r": (-.023 * breath, -.035 * reaction, -.064 * reaction),
        }
        if bartender:
            tracks["hand_l"] = (.07 * math.sin(3 * phase), .02 * breath, .09 * reaction)
            tracks["hand_r"] = (-.06 * math.cos(3 * phase), -.04 * breath, -.08 * reaction)
        for label, rotation in tracks.items():
            joint = rig.pose.bones[label]
            joint.rotation_mode = "XYZ"
            joint.rotation_euler = rotation
            joint.keyframe_insert(data_path="rotation_euler", frame=i + 1)
    scene.frame_set(1)


root = Path(sys.argv[sys.argv.index("--") + 1])
output = Path(sys.argv[sys.argv.index("--") + 2])
output.mkdir(parents=True, exist_ok=True)

for name in ("Gilded_Crown_Props", "Bartender", "Borin", "Elira", "Kellan", "Raven", "Thorn"):
    source_dir = root / ("props" if name == "Gilded_Crown_Props" else "characters")
    sources = list(source_dir.rglob(name + ".glb"))
    if len(sources) != 1:
        raise RuntimeError(f"Expected one {name} GLB, found {len(sources)}")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(sources[0]))
    meshes = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
    if not meshes:
        raise RuntimeError(f"No geometry in {sources[0]}")

    bpy.ops.object.select_all(action="DESELECT")
    for mesh in meshes:
        world = mesh.matrix_world.copy()
        mesh.parent = None
        mesh.matrix_world = world
        mesh.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.object.join()
    mesh = bpy.context.object
    mesh.name = name
    mesh.data.name = name

    if name == "Gilded_Crown_Props":
        # Offset the symmetric floor axis so both imported axis signs can be
        # recovered from the bounds. Runtime recenters the floor at the pub.
        low_x, high_x = min(v.co.x for v in mesh.data.vertices), max(v.co.x for v in mesh.data.vertices)
        low_y, high_y = min(v.co.y for v in mesh.data.vertices), max(v.co.y for v in mesh.data.vertices)
        if any(abs(a-b)>.02 for a,b in zip((low_x,high_x,low_y,high_y),(-6.5,6.5,-4.8,14.4))):
            raise RuntimeError(f"Pub footprint exceeds collision bounds: {low_x}, {high_x}, {low_y}, {high_y}")
        verify_hall(mesh.data)
        if len(mesh.data.uv_layers)<2:
            raise RuntimeError("Great hall is missing its amber lighting channel")
        mesh.data.transform(Matrix.Translation(Vector((5.8, 1, 0))) @ Matrix.Rotation(math.pi / 2, 4, "Z"))
        print("CROWN_HALL_VERIFIED 1300x1920", flush=True)
        bpy.context.view_layer.update()
    else:
        if os.environ.get("GILDED_CROWN_NATIVE_TEXTURES") == "1":
            # Native glTF uses Y up; Blender's importer converts that to Z up.
            # Standard glTF +Z forward becomes Blender -Y; rig expects +X.
            mesh.data.transform(Matrix.Rotation(math.pi / 2, 4, "Z"))
            image_nodes = [node for mat in mesh.data.materials if mat and mat.use_nodes
                           for node in mat.node_tree.nodes if node.type == "TEX_IMAGE" and node.image]
            if not image_nodes:
                raise RuntimeError(f"{name}: native model has no image textures")
        else:
            # Legacy reconstruction outputs had Z-up data in the Y-up container.
            mesh.data.transform(Matrix.Rotation(-math.pi / 2, 4, "X"))
        vertices = [vertex.co for vertex in mesh.data.vertices]
        low = Vector(min(vertex[axis] for vertex in vertices) for axis in range(3))
        high = Vector(max(vertex[axis] for vertex in vertices) for axis in range(3))
        height = high.z - low.z
        width = high.y - low.y
        print(f'CHARACTER_BOUNDS {name}: height={height:.4f}, width={width:.4f}, depth={high.x-low.x:.4f}', flush=True)
        if height <= 0 or width <= 0:
            raise RuntimeError(f'{name}: invalid character dimensions')
        if name == "Bartender":
            center_x = (low.x + high.x) / 2
            center_y = (low.y + high.y) / 2
        else:
            if height <= 0 or not 0.25 < width / height < 0.75:
                raise RuntimeError(f"{name}: expected a full seated figure, got width {width:.3f}, height {height:.3f}")
            # Put the torso over the chair, with the knees extending forward.
            torso = [point for point in vertices if low.z + .59 * height < point.z < low.z + .74 * height]
            if not torso:
                raise RuntimeError(f"{name}: missing seated torso geometry")
            center_x = (min(point.x for point in torso) + max(point.x for point in torso)) / 2
            center_y = median(point.y for point in torso)
        mesh.data.transform(Matrix.Translation(Vector((-center_x, -center_y, -low.z))))
        bpy.context.view_layer.update()
        rig_character(mesh, name)

    bpy.ops.export_scene.gltf(filepath=str(output / (name + ".glb")), export_format="GLB", use_selection=True,
                             export_animation_mode="ACTIVE_ACTIONS", export_frame_step=1)
