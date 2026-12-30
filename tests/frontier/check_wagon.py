"""Probe the exported Stonebrook wagon in stable-local Unreal centimetres."""
import math
import struct


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check_wagon(boxes, binary):
    # Keep artwork and blockers inside the footprint cleared in stables.cpp.
    with binary.open('rb') as f:
        _, count, _, _ = struct.unpack('<4sIII', f.read(16))
        vertices = struct.iter_unpack('<3f16x', f.read(count*28))
        for x, y, z in vertices:
            require(-172 <= x <= 405 and -258 <= y <= 123 and -5 <= z <= 270,
                    'Wagon mesh outside the reserved yard')
    for box in boxes:
        require(-172 <= box.x-box.extent and box.x+box.extent <= 405 and
                -258 <= box.y-box.b and box.y+box.b <= 123,
                f'Blocker {box.index} outside the yard')

    def solid(x, y, z):
        for b in boxes:
            dx, dz = x-b.x, z-b.z
            if (abs(y-b.y) <= b.b and abs(dx*b.c+dz*b.s) <= b.a and
                    abs(-dx*b.s+dz*b.c) <= b.h):
                return True
        return False

    def blocked(x, y):
        for box in boxes:
            hit = box.contact(x, y)
            if hit and hit[1] < 0 < hit[2]:
                return True
        return False

    # Individual blockers matter for jumps, traces and approaches from above.
    loaded = set()
    for row, cols in enumerate((3, 3, 2, 1)):
        for i in range(cols):
            for y in ((-32.1, 32.1) if row < 3 else (0.,)):
                x, z = 101*(i-(cols-1)/2), 108.2 + 42.3*row
                matches = [b.index for b in boxes if abs(b.x-x) < 1 and
                           abs(b.y-y) < 1 and abs(b.z-z) < 1 and
                           49 <= b.a <= 52 and 31 <= b.b <= 33 and 20 <= b.h <= 22]
                require(len(matches) == 1, f'Missing or duplicate bale at {x, y, z}')
                loaded.add(matches[0])
    require(len(loaded) == 17, 'Incomplete hay load')
    for u in (-48, -16, 16, 48):
        for v in (-27, 27):
            x = 64.2 + u*math.cos(.137) - v*math.sin(.137)
            y = -208.6 + u*math.sin(.137) + v*math.cos(.137)
            require(solid(x, y, 6) and solid(x, y, 49) and not solid(x, y, 56),
                    'Loose bale shape does not match the mesh')
    for x, y in ((-25,-209), (153,-209), (64,-274), (64,-145)):
        require(blocked(x, y), 'Loose bale can be entered from the yard')
    for x, r in ((104,46.2), (-104,60.9)):
        require(all(solid(x, y, r) for y in (-75, 0, 75)), 'Missing axle')
        for side in (-1, 1):
            for angle in range(0, 360, 3):
                t = math.radians(angle)
                require(solid(x+.94*r*math.cos(t), side*101, r+.94*r*math.sin(t)),
                        'Gap in a wheel')
            require(solid(x, side*119, r) and blocked(x, side*153), 'Missing hub')
    for x in range(105, 384, 5):
        z = 53.5 - (x-100)*45.2/284
        require(solid(x, 0, z) and blocked(x, 0), 'Gap along the drawbar')
    for side in (-1, 1):
        for i in range(4):
            t = (i+.5)/4
            require(solid(105.2+104.8*t, side*(54-51.9*t), 56-25.6*t),
                    'Missing drawbar brace')
    require(solid(393, 0, 9) and blocked(420, 0), 'Missing hitch')
    for side in (-1, 1):
        require(solid(0, 82*side, 120) and solid(160*side, 0, 120), 'Missing rails')
    require(solid(0, 0, 76) and blocked(-195, 0), 'Missing wagon bed or rear')
    # Check a complete circuit and the open pockets flanking the drawbar.
    for x in range(-240, 481, 5):
        for y in (-315, 200):
            require(not blocked(x, y), 'No clear route along wagon')
    for y in range(-315, 201, 5):
        for x in (-240, 480):
            require(not blocked(x, y), 'No clear route past wagon')
    for x in range(230, 396, 5):
        for y in (-60, 60):
            require(not blocked(x, y), 'Invisible barrier beside the drawbar')
    print('Stonebrook: 17 loaded bales, loose bale, wheels, bed, drawbar and circulation passed.')
