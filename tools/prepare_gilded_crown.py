"""Bake the pub layout and reconstructed NPCs into mobile static-mesh inputs."""
from pathlib import Path
import math
import sys

import bpy
from mathutils import Matrix, Vector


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

    if name != "Gilded_Crown_Props":
        # The reconstruction outputs have Z-up vertex data in glTF's Y-up format.
        mesh.data.transform(Matrix.Rotation(-math.pi / 2, 4, "X"))
        vertices = [vertex.co for vertex in mesh.data.vertices]
        low = Vector(min(vertex[axis] for vertex in vertices) for axis in range(3))
        high = Vector(max(vertex[axis] for vertex in vertices) for axis in range(3))
        mesh.data.transform(Matrix.Translation(Vector((-(low.x + high.x) / 2, -(low.y + high.y) / 2, -low.z))))

    bpy.ops.export_scene.gltf(filepath=str(output / (name + ".glb")), export_format="GLB", use_selection=True)
