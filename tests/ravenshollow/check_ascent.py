"""Trace both upper stair towers through serialized RH01 Box instances.

Unreal X runs along the stair, Y selects a tower and lane. All distances are
centimetres. The base slab and receiving slab are supplied by RavenCitadel.
"""
from math import ceil, dist, hypot, cos, sin, pi


def check_ascent(level, boxes):
    """Require 84 cm wide, 190 cm tall capsule clearance, including turns."""
    flights, top = {13: (12, 15400), 14: (10, 12320), 15: (10, 12320)}[level]
    step = top / flights
    # The foot of a radius-42 sphere tangent to an inclined plane is
    # slightly above the height of the same plane directly under its axis.
    extra = 42 * (hypot(1, step / 3000) - 1)
    eps = 0.025  # serialized float32 roundoff in cm
    count = 0
    columns = [(3100*cos(i*pi/6+pi/12), 3100*sin(i*pi/6+pi/12))
               for i in range(12)] if level == 15 else []

    def trace(start, end):
        nonlocal count
        # Limit work to boxes near this flight, including the one over it.
        ix, iy, iz = [sorted(pair) for pair in zip(start, end)]
        local = []
        for box in boxes:
            dz = box.h*box.c + box.a*abs(box.s)
            if (box.x+box.extent+42 >= ix[0] and box.x-box.extent-42 <= ix[1] and
                    box.y+box.b+42 >= iy[0] and box.y-box.b-42 <= iy[1] and
                    box.z+dz >= iz[0]-eps and box.z-dz <= iz[1]+200):
                local.append(box)
        samples = max(1, ceil(dist(start, end) / 4))
        prev = None
        for j in range(samples+1):
            x, y, z = (a+(b-a)*j/samples for a,b in zip(start,end))
            where = f'Floor {level} ascent ({x:.1f}, {y:.1f}, {z:.1f})'
            count += 1
            # The upper landing ends at X=250. The middle of the cutout
            # has no floor, so each rising flight must supply its own.
            floor = z == 0 or (z == top and x < 250)
            feet = z
            ceiling = float('inf')
            for box in local:
                hit = box.contact(x,y)
                if not hit:
                    continue
                support, low, high = hit
                if support is not None and abs(support-z) < eps:
                    floor = True
                if high <= z + eps:
                    continue
                if low > z:
                    ceiling = min(ceiling,low)
                    continue
                tolerance = extra if box.s or iz[0] != iz[1] else 0
                if high > z + tolerance + eps:
                    raise ValueError(f'{where} blocked by box {box.index}')
                feet = max(feet, high)
            if not floor:
                raise ValueError(f'{where} has no ramp or landing support')
            if feet + 2 >= ceiling or (prev is not None and abs(feet-prev) > 5):
                raise ValueError(f'{where} has insufficient clearance or a ledge')
            # The final approach passes near the original rooftop pillars.
            if feet+192 >= top and any(hypot(x-u, y-v) < 155.5+42 for u,v in columns):
                raise ValueError(f'{where} intersects a Crown Hall column')
            prev = feet

    for hand in (-1,1):
        # Allow the hero to approach either lane from the open cross aisle.
        for across in (-110,0,110):
            trace((across,hand*1990,0), (across,hand*2590,0))
        for offset in (-65,0,65):
            first = hand*2220 + offset
            trace((0,first,0),(250,first,0))
            for i in range(flights):
                start, end = (250,3250) if i%2 == 0 else (3250,250)
                lane = hand*(2220 if i%2 == 0 else 2540)+offset
                z0,z1 = top*i/flights,top*(i+1)/flights
                trace((start,lane,z0),(end,lane,z1))
                if i+1 == flights:
                    trace((end,lane,top),(0,lane,top))
                else:
                    other = hand*(2540 if i%2 == 0 else 2220)+offset
                    turn = end + (160 if i%2 == 0 else -160)
                    trace((end,lane,z1),(turn,lane,z1))
                    trace((turn,lane,z1),(turn,other,z1))
                    trace((turn,other,z1),(end,other,z1))
        # Require guard collision around the three closed sides of the hole.
        for x,y in [(x,hand*y) for x in range(300,3250,100) for y in (2375,2705)] + [(3255,hand*2540)]:
            if not any(abs(b.x-x) <= b.a + eps and abs(b.y-y) <= b.b + eps
                       and not b.s and b.z-b.h <= top+eps and b.z+b.h >= top+115-eps
                       for b in boxes):
                raise ValueError(f'Floor {level} missing upper guard near {x}, {y}')
    print(f'Floor {level}: {flights*2} flights and {count} capsule samples passed')
