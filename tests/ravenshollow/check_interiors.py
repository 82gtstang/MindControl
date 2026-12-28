"""Run in Blender with --python-exit-code 1 -P check_interiors.py -- <medieval output> [Stag_Inn].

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


def check_inn_routes(mesh):
    # Use the same solid furniture, rails and floor triangles as complex
    # collision in the game. Sample between all turns, including both ends
    # of the flight, where an isolated probe per tread misses a barrier.
    def path_to_room(lane, room):
        x, y = 0., -6.32
        yield x, y, .18
        for end_x, end_y, level in (
            (0., lane, .16), (.76, lane, .16), (6.60, lane, None),
            (7.55, lane, 3.4), (7.55, .32, 3.4),
            (room, .32, 3.4), (room, 2.33, 3.4),
        ):
            # Four samples per tread, offset from the vertical riser faces,
            # then one more on the top landing.
            count = 18*4 + 1 if level is None else math.ceil(math.hypot(end_x-x, end_y-y) / .08)
            for i in range(1, count + 1):
                z = level if level is not None else .16 + .18 * min(18, 1 + (i-1)//4)
                yield x + (end_x-x)*i/count, y + (end_y-y)*i/count, z
            x, y = end_x, end_y

    def traverse(points, direction):
        feet = points[0][2]
        for x, y, expected in points:
            # Follow actual support from the previous foot height. Match
            # CryptHero's 45 cm step search and 48 degree walkable surface.
            hit, normal, _, _ = mesh.ray_cast((x, y, feet+.45), (0, 0, -1), .90)
            if hit is None or normal.z < math.cos(math.radians(48)):
                raise ValueError(f"Stag_Inn {direction} missing walkable floor at {x:.2f}, {y:.2f}")
            # An 18 cm rise allows a few extra centimetres for runner trim.
            if abs(hit.z-expected) > .06 or abs(hit.z-feet) > .23:
                raise ValueError(f"Stag_Inn {direction} unexpected step at {x:.2f}, {y:.2f}"
                                 f" from {feet:.2f} to {hit.z:.2f}, expected {expected:.2f}")
            feet = hit.z
            # Overlapping spheres cover the player's torso and head with
            # clearance to either side. Leave room for the next riser.
            for h in (.70, .89, 1.08, 1.27, 1.46, 1.65):
                obstacle = mesh.find_nearest((x, y, feet+h), .43)[0]
                if obstacle is not None:
                    raise ValueError(f"Stag_Inn {direction} blocked at {x:.2f}, {y:.2f},"
                                     f" floor {feet:.2f} by {obstacle}")

    for room in range(5):
        center = -8.8 + 3.02 * (room + .5)
        for lane in (-2.70, -2., -1.30):
            route = list(path_to_room(lane, center))
            traverse(route, f"to room {room+1}")
            traverse(route[::-1], f"from room {room+1}")
    # Reception and five usable beds. A change to the furniture should
    # never strand the keeper, move the mattress, or obstruct the sleep camera.
    for x, y, z, label in [(-3.4, 5.14, .16, "keeper"), (-3.4, 2.96, .16, "guest")]:
        floor = mesh.ray_cast((x,y,z+.15),(0,0,-1),.25)[0]
        if floor is None or abs(floor.z-z)>.04 or mesh.ray_cast((x,y,z+.10),(0,0,1),1.84)[0]:
            raise ValueError("Stag Inn desk blocked for " + label)
    for i in range(5):
        side = 1 if i%2 else -1
        x = -7.29 + 3.02*i - side*.18
        hit = mesh.ray_cast((x+side*.22,3.75,4.50),(0,0,-1),.49)[0]
        if hit is None or abs(hit.z-4.12)>.035:
            raise ValueError(f"Stag Inn mattress {i+1} missing or moved")
        eye = (x+side*.62,2.24,5.47)
        for target in ((x,3.6,4.31),(x+side*.22,4.97,4.36)):
            ray = [a-b for a,b in zip(target,eye)]
            if mesh.ray_cast(eye,ray,math.dist(eye,target))[0] is not None:
                raise ValueError(f"Stag Inn sleep camera {i+1} is obstructed")
    print("Stag_Inn passed reception, five mattresses and five bedside views")
    print("Stag_Inn passed 30 walks, 3 lanes, 18 risers, both landings and 5 rooms")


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

    if name == "Stag_Inn":
        check_inn_routes(mesh)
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


args = sys.argv[sys.argv.index("--") + 1:]
if len(args) not in (1, 2) or (len(args) == 2 and args[1] not in {b[0] for b in BUILDINGS}):
    raise ValueError("Expected output directory and optionally one known building name")
root = Path(args[0]).resolve()
for building in BUILDINGS:
    if len(args) == 1 or building[0] == args[1]:
        verify(root, *building)
