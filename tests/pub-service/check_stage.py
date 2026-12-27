"""Run blender -b Gilded_Crown_Props.blend --python-exit-code 1 --python tests/pub-service/check_stage.py."""
import sys
from pathlib import Path
import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from check_crown_theatre import check_theatre

scene = bpy.context.scene
graph = bpy.context.evaluated_depsgraph_get()


def cast(point, direction, distance):
    result = scene.ray_cast(graph, Vector(point), Vector(direction), distance=distance)
    return result[1] if result[0] else None


check_theatre(cast)
