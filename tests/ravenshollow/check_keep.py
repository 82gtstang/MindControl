"""Capsule clearance of floors 3–6. Room points use Blender east/north cm."""
from collections import deque
from pathlib import Path

import runpy

physics = runpy.run_path(str(Path(__file__).with_name('check_crown_hall.py')))
Box = physics['Box']
radius = physics['RADIUS']

# Stair bottom and top followed by the unit climb vector. Horizontal
# footprints include the stone cheeks and guardrails of RavenKeep::Flights.
flights = [
    ((-565, -470), (-565, 330), (0, 1)),
    ((-420, 600), (280, 600), (1, 0)),
    ((565, 430), (565, -430), (0, -1)),
    ((-565, -310), (-565, 240), (0, 1)),
    ((-435, 460), (500, 460), (1, 0)),
]

rooms = {
    3: {'dining aisle': (-130, 5), 'service passage': (10, 380),
        'fireside': (-106, -553), 'kitchen': (272, 11), 'bakery': (541, 109),
        'dry stores': (323, -503), 'cheese pantry': (561, -514)},
    4: {'map table': (-16, -347), 'western records': (-479, -281),
        'printing press': (-494, 161), 'dispatch': (341, 173),
        'cartography': (312, -305), 'north map': (-80, 284)},
    5: {'court west': (-168, -13), 'court east': (168, -13),
        'crimson suite': (-296, -345), 'gold suite': (296, -345),
        'music room': (-225, 423), 'harp': (-483, 370), 'bath': (339, 466)},
    6: {'western stacks': (-284, -30), 'folio desk': (0, 196),
        'reading table': (0, -183), 'globe': (100, -212),
        'scriptorium': (487, 40), 'moving shelf': (-100, -306),
        'open secret room': (-100, -507)},
}


def check_keep(level, boxes):
    if level not in rooms:
        return
    incoming = flights[level - 3]
    outgoing = flights[level - 2]
    obstacles = list(boxes)
    for i, (bottom, top, direction) in enumerate((incoming, outgoing)):
        # Model the opening as a void the player must go around. Leave the
        # true top of the arriving flight and foot of the departing flight open.
        x, y = bottom
        u, v = top
        obstacles.append(Box(-i-1, (y+v)/2, (x+u)/2, 130,
                             abs(v-y)/2 or 111, abs(u-x)/2 or 111, 130, 0))
    def free(x, y):
        # The swept radius is applied by Box.contact in Unreal X,Y order.
        if abs(x) > 680-radius or abs(y) > 727-radius:
            return False
        for b in obstacles:
            hit = b.contact(y, x)
            if hit is not None and hit[1] <= 0 < hit[2]:
                return False
        return True

    targets = rooms[level].copy()
    for label, (base, end, (dx, dy)), sign in (
            ('arrival', incoming, 1), ('ascent', outgoing, -1)):
        x,y = end if sign > 0 else base
        for r in range(45, 121, 3):
            east, north = x + sign*dx*r, y + sign*dy*r
            if not free(east, north):
                raise ValueError(f'Floor {level} obstructed {label} landing at {east},{north}')
        targets[label] = (east, north)

    # A flood test catches closed doorways, including a barrier separating
    # two targets which are individually unobstructed. Check the route through
    # the hidden doorway with the shelf in its open state.
    step = 10
    todo = {k:(step*round(x/step), step*round(y/step)) for k,(x,y) in targets.items()}
    start = todo.pop('arrival')
    if not free(*start):
        raise ValueError(f'Floor {level} obstructed arrival at {start}')
    frontier = deque([start])
    seen = {start}
    while frontier and todo:
        x,y = frontier.popleft()
        for key, pos in list(todo.items()):
            if pos == (x,y):
                del todo[key]
        for p in ((x+step,y),(x-step,y),(x,y+step),(x,y-step)):
            if p in seen:
                continue
            seen.add(p)
            if free(*p):
                frontier.append(p)
    if todo:
        raise ValueError(f'Floor {level} capsule cannot reach {todo}')
    print(f'Keep {level}: both stair landings and {len(rooms[level])} interior points reachable')
