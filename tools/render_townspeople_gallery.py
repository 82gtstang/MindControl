"""Render actual validated town GLBs, not reference art. Run with Blender -b -P."""
import bpy
import sys
from pathlib import Path
from mathutils import Vector

root, out = map(Path, sys.argv[sys.argv.index("--")+1:])
out.mkdir(parents=True, exist_ok=True)
models = sorted(root.rglob("*.glb"))
if len(models) != 30 or len({p.stem for p in models}) != 30:
    raise RuntimeError("Expected 30 distinct GLBs")

def aim(obj, target):
    obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()

for path in models:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(path.resolve()))
    meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    if not meshes:
        raise RuntimeError(f"No mesh: {path}")
    corners = [o.matrix_world @ Vector(c) for o in meshes for c in o.bound_box]
    lo = Vector(tuple(min(c[i] for c in corners) for i in range(3)))
    hi = Vector(tuple(max(c[i] for c in corners) for i in range(3)))
    center = (lo + hi) / 2
    size = max(hi - lo)
    if size <= 0:
        raise RuntimeError(f"Invalid bounds: {path}")
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 16
    scene.cycles.use_denoising = True
    scene.world = bpy.data.worlds.new("Studio")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.22,.22,.22,1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = .7
    scene.render.resolution_x = 480
    scene.render.resolution_y = 640
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.film_transparent = False
    for offset, strength in [((2,-3,4), 900),((-3,-1,2), 500),((1,3,3),700)]:
        pos = center + Vector(offset)*size
        bpy.ops.object.light_add(type="AREA", location=pos)
        light = bpy.context.object
        light.data.energy = strength * size**2
        light.data.shape = "DISK"
        light.data.size = 2*size
        aim(light, center)
    bpy.ops.object.camera_add()
    cam = bpy.context.object
    scene.camera = cam
    cam.data.type = "ORTHO"
    cam.data.clip_end = size*100+10
    cam.data.clip_start = max(size*.001,.00001)
    # glTF is normally +Z forward, which imports as Blender -Y.
    # Opposing views are useful even when generator orientation differs.
    for label, direction, target, scale in [
        ("view_a", -1, center, size*1.55),
        ("view_b", 1, center, size*1.55),
        ("upper_detail", -1, Vector((center.x,center.y,lo.z+(hi.z-lo.z)*.86)), size*.44),
    ]:
        cam.location = target + Vector((0,direction*size*4,0))
        aim(cam,target)
        cam.data.ortho_scale = scale
        scene.render.filepath = str((out / f"{path.stem}_{label}.png").resolve())
        bpy.ops.render.render(write_still=True)
