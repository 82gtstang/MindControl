"""Run in Blender with --python-exit-code 1 -P check_interiors.py -- <medieval output>.

Check the generated, joined meshes including the solid decor. These sample
rays catch most accidental blocked aisles and landings without loading Unreal.
"""
import math
from pathlib import Path
import sys

import bpy
from mathutils.bvhtree import BVHTree

BUILDINGS = [
    ("General_Store", 12, 9, 2, 3.4),
    ("Guild_Hall", 15, 11, 2, 3.6),
    ("Town_Temple", 12, 16, 1, 8),
    ("H5_Cottage", 10, 12, 3, 3.2),
    ("H5_Cottage_OneStory", 9, 11, 1, 3.2),
    ("H5_Cottage_TwoStory", 10, 11.5, 2, 3.2),
    ("A2_Armory", 13, 16, 3, 3.6),
    ("Blacksmith_Shop", 13, 16, 3, 3.6),
    ("Sorcerer_Shop", 13, 16, 3, 3.8),
    ("Stag_Inn", 18, 12, 2, 3.24),
]


def verify(folder, name, width, depth, floors, height):
    bpy.ops.wm.open_mainfile(filepath=str(folder / (name + ".blend")))
    obj = bpy.data.objects[name]
    mesh = BVHTree.FromObject(obj, bpy.context.evaluated_depsgraph_get())
    checks = 0

    def walk(x, y, z, label):
        nonlocal checks
        checks += 1
        point = (x, y, z + .22)
        if mesh.ray_cast(point, (0, 0, -1), .44)[0] is None:
            raise ValueError(f"{name} missing floor at {label} {point}")
        if mesh.ray_cast(point, (0, 0, 1), 1.72)[0] is not None:
            raise ValueError(f"{name} obstructed at {label} {point}")

    for dx in (-.38, 0, .38):
        for z in (.26, .5, 1.25, 1.7, 1.98):
            door = (dx, -depth / 2 - 1, z)
            if mesh.ray_cast(door, (0, 1, 0), depth / 2 + 1)[0] is not None:
                raise ValueError(f"{name} blocked entrance from {door}")
        for i in range(31):
            y = (depth / 2 + .5) * (i / 30 - 1)
            if y > -depth / 2 + .1:
                walk(dx, y, .16, "aisle")

        if name == "Stag_Inn":
            for room in range(5):
                center = -8.8 + 3.02 * (room + .5)
                for i in range(8):
                    walk(center + dx, .3 + i * .26, 3.4, "guest room")
            for i in range(22):
                walk(7.75 + dx, 4 - (i + .5) * 7.5 / 22, .16 + (i + 1) * 3.24 / 22, "inn stairs")
        else:
            run = depth * .62
            steps = math.ceil(height / .16)
            for floor in range(floors - 1):
                lane = width / 2 - (2.72 if floor == 0 else .97)
                for i in range(steps):
                    y = (1 - 2 * floor) * (-run * .5 + (i + .5) * run / steps)
                    z = .16 + (floor + (i + 1) / steps) * height
                    walk(lane + dx, y, z, "stair")
    print(f"{name} passed 15 entry rays and {checks} walk samples")


root = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
for building in BUILDINGS:
    verify(root, *building)
