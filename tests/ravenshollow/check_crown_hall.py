"""Check the shipped RH01 geometry and walking routes in Unreal centimetres."""
import math
from pathlib import Path
import struct
import sys

RADIUS = 42.0
HEIGHT = 190.0
EPS = 0.02  # float32 rounding, in centimetres


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read_props(path):
    """Check the textured props that belong to a floor and return their finish codes."""
    name = 'Props16.bin' if path.name == 'Hall.bin' else path.name.replace('Floor', 'Props')
    props = path.with_name(name)
    if not props.is_file():
        return set()
    raw = props.read_bytes()
    magic, nv, nt, nb = struct.unpack_from('<4sIII', raw)
    require(magic == b'RT01' and 3 <= nv <= 1000000 and 1 <= nt <= 2000000 and nb == 0,
            f'Invalid RT01 header in {name}')
    require(len(raw) == 16 + 36*nv + 12*nt, f'Wrong RT01 length in {name}')
    for i, v in enumerate(struct.iter_unpack('<8f4B', raw[16:16 + 36*nv])):
        if not all(abs(a) <= 100000 for a in v[:3]) or not all(0 <= a <= 1 for a in v[6:8]):
            raise ValueError(f'Bad textured vertex {i} in {name}')
        if not abs(sum(a*a for a in v[3:6]) - 1) <= 0.01:
            raise ValueError(f'Bad normal at vertex {i} in {name}')
    if max(struct.unpack_from(f'<{3*nt}I', raw, 16 + 36*nv)) >= nv:
        raise ValueError(f'Bad indices in {name}')
    finishes = set(raw[16 + 35:16 + 36*nv:36])
    require(finishes <= {0, 8, 24, 42, 56, 72, 86, 104, 122, 142, 188, 200, 255}, f'Unknown finish in {name}')
    print(f'RT01: {name} {nv} vertices, {nt} triangles')
    return finishes


def read_hall(path):
    with path.open('rb') as f:
        magic, nv, nt, nb = struct.unpack('<4sIII', f.read(16))
        require(magic == b'RH01' and 3 <= nv <= 1000000 and
                1 <= nt <= 2000000 and 1 <= nb <= 4096, 'Invalid RH01 header')
        require(path.stat().st_size == 16 + 28*nv + 12*nt + 28*nb, 'Wrong RH01 length')
        vertices = f.read(28*nv)
        if path.name == 'Hall.bin' or path.stem.startswith('Floor'):
            # The mobile shader reads the fourth color byte as a finish index.
            finishes = set(vertices[27::28])
            require(finishes <= {0, 8, 24, 42, 56, 72, 86, 104, 122, 142, 188, 200, 255},
                    f'Unknown finish in {path.name}')
            # Reviewed props moved to the matching textured file, with their finish codes.
            finishes |= read_props(path)
            require({8, 56, 86, 142, 188} <= finishes,
                    f'Missing castle surface finishes in {path.name}')
        for i, v in enumerate(struct.iter_unpack('<6f4B', vertices)):
            if not all(abs(a) <= 100000 for a in v[:3]):
                raise ValueError(f'Bad coordinates at vertex {i}')
            if not abs(sum(a*a for a in v[3:6]) - 1) <= 0.01:
                raise ValueError(f'Bad normal at vertex {i}')
        for i, (a, b, c) in enumerate(struct.iter_unpack('<3I', f.read(12*nt))):
            if max(a, b, c) >= nv or a == b or b == c or c == a:
                raise ValueError(f'Bad indices at triangle {i}')
        boxes = []
        for i, record in enumerate(struct.iter_unpack('<7f', f.read(28*nb))):
            x, y, z, dx, dy, dz, pitch = record
            require(all(abs(a) <= 100000 for a in (x, y, z)) and
                    all(0 < a <= 100000 for a in (dx, dy, dz)) and abs(pitch) < 45,
                    f'Invalid collision box {i}')
            boxes.append(Box(i, x, y, z, dx/2, dy/2, dz/2, math.radians(pitch)))
    print(f'RH01: {nv} vertices, {nt} triangles, {nb} collision boxes')
    return boxes


class Box:
    def __init__(self, index, x, y, z, a, b, h, pitch):
        self.index, self.x, self.y, self.z = index, x, y, z
        self.a, self.b, self.h = a, b, h
        self.c, self.s = c, s = math.cos(pitch), math.sin(pitch)
        self.extent = a*c + h*abs(s)
        # FRotator(pitch,0,0) rotates the long X axis toward +Z.
        self.corners = [(u*c - w*s, u*s + w*c)
                        for u in (-a, a) for w in (-h, h)]

    def contact(self, x, y):
        """Top face under the centre, and forbidden capsule foot heights.

        Slice the box expanded by the capsule radius at the sample's Y.
        For a ramp this is a rounded rectangle in XZ. Intersect a vertical
        line with its corner circles and its four offset straight edges.
        """
        u, d = x - self.x, max(0, abs(y - self.y) - self.b)
        if d >= RADIUS or abs(u) >= self.extent + RADIUS:
            return None
        r = math.sqrt(RADIUS**2 - d*d)
        if abs(u) >= self.extent + r:
            return None
        floor = None
        if d == 0 and abs(u + self.h*self.s) <= self.a*self.c + EPS:
            floor = self.z + (self.h + u*self.s)/self.c
        if not self.s:
            cap = math.sqrt(max(0, r*r - max(0, abs(u)-self.a)**2))
            low, high = -self.h - cap, self.h + cap
        else:
            edges = []
            for px, pz in self.corners:
                sq = r*r - (u-px)**2
                if sq >= 0:
                    arc = math.sqrt(sq)
                    edges.extend((pz-arc, pz+arc))
            for sign in (-1, 1):
                w = sign*(self.h+r)
                t = (u + w*self.s)/self.c
                if abs(t) <= self.a:
                    edges.append(t*self.s + w*self.c)
                t = sign*(self.a+r)
                w = (t*self.c - u)/self.s
                if abs(w) <= self.h:
                    edges.append(t*self.s + w*self.c)
            low, high = min(edges), max(edges)
        return floor, self.z + low - (HEIGHT-RADIUS), self.z + high - RADIUS


def walk(boxes, name, points, grade=0.4):
    # Z=0 is the original Crown lookout slab. All raised floors and ramps
    # must be supported by the exported collision, not just the artwork.
    count = 0
    previous = None
    for start, end in zip(points, points[1:]):
        steps = math.ceil(math.dist(start, end)/3)
        for i in range(steps+1):
            x, y, z = [a+(b-a)*i/steps for a, b in zip(start, end)]
            where = f'{name} at ({x:.1f}, {y:.1f}, {z:.1f}) cm'
            # Crown lookout has twelve existing 311 cm diameter columns.
            # Even the outer corner of each route must clear their ring.
            require(math.hypot(x, y) + RADIUS < 3100 - 155.5, f'{where} near crown columns')
            supported = z == 0
            feet = z
            ceiling = math.inf
            for box in boxes:
                hit = box.contact(x, y)
                if not hit:
                    continue
                surface, low, high = hit
                if surface is not None and abs(surface-z) < EPS:
                    supported = True
                if high <= z + EPS:
                    continue
                if low > z:
                    ceiling = min(ceiling, low)
                    continue
                # Contact starts just before the toe of each ramp.
                grade_here = grade if box.s or start[2] != end[2] else 0
                limit = z + RADIUS*(math.hypot(1, grade_here)-1)
                require(high <= limit + EPS, f'{where} blocked by box {box.index}')
                feet = max(feet, high)
            require(supported, f'{where} has no supporting surface')
            require(feet + 2 < ceiling, f'{where} lacks headroom')
            if previous is not None:
                require(abs(feet-previous) <= 5, f'{where} has an abrupt ledge')
            previous = feet
            count += 1
    return count


def check_routes(boxes):
    lift = (0, 0, 0)
    entry = (1650, 0, 0)
    count = walk(boxes, 'entrance to lift', [entry, lift])
    count += walk(boxes, 'lift to throne dais', [lift, (-950, 0, 0),
                  (-1040, 0, 45), (-1050, 0, 45)], grade=0.5)
    for side in (-1, 1):
        def route(name, points):
            return walk(boxes, f'{name} (side {side})',
                        [(x, side*y, z) for x, y, z in points])

        count += route('front room', [(1020, 0, 0), (1020, 600, 0)])
        count += route('lower gallery arch', [(-860, 0, 0), (-860, 820, 0)])
        count += route('gallery study', [(-870, 1065, 460), (-985, 1065, 460)])
        # Walk from the centre aisle, ascend the indoor staircase, cross
        # the gallery bridge and descend the exterior staircase to the gate.
        count += route('gallery circuit', [
            (615, 0, 0), (615, 1065, 0), (476, 1065, 0),
            (-674, 1065, 460), (-870, 1065, 460), (-870, 1721, 460),
            (-700, 1721, 460), (450, 1721, 0), (1650, 1721, 0), entry])
    print(f'Passed {count} capsule samples, radius {RADIUS:g} cm, height {HEIGHT:g} cm')


if __name__ == '__main__':
    check_routes(read_hall(Path(sys.argv[1])))
