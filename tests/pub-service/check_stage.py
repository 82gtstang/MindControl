"""Run blender -b Gilded_Crown_Props.blend --python-exit-code 1 --python tests/pub-service/check_stage.py."""
import math

import bpy
from mathutils import Vector

scene = bpy.context.scene
graph = bpy.context.evaluated_depsgraph_get()


def probe(point, direction, distance):
    """Probe the actual beveled hall in pub-local centimetres."""
    return scene.ray_cast(graph, Vector(point) * .01, Vector(direction).normalized(),
                          distance=distance * .01)


for step in range(9):
    x = 10 - 25 * (step + .5)
    surface = probe((x, 760, 201), (0, 0, -1), 202)
    assert surface[0], step
    height = 100 * surface[1].z
    assert abs(height - 182.88 * (step + 1) / 9) < .01, (step, height)

for seat in range(-4, 5):
    a = .106 * seat
    c, s = math.cos(a), math.sin(a)
    x, y = -326 + 662 * c, 765 + 662 * s
    cushion = probe((x, y, 111), (0, 0, -1), 115)
    assert cushion[0] and abs(100 * cushion[1].z - 46.5) < .05, (seat, cushion)
    # Match the over-shoulder camera in ACryptHero::CalcCamera.
    camera = Vector((x + 68 * c + 23 * s, y + 68 * s - 23 * c, 145))
    for target_y in (665, 865):
        for z in (220, 275, 355):
            line = Vector((-326, target_y, z)) - camera
            blocked = probe(camera, line, line.length)
            assert not blocked[0], (seat, target_y, z, blocked)

print("Theatre checks passed for all nine risers and all nine audience positions.")
