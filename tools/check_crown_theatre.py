"""Shared Blender checks for the source hall and joined mobile mesh, in pub-local cm."""
from mathutils import Vector


def check_theatre(cast):
    def surface(x, y, z):
        hit = cast((x * .01, y * .01, (z + 20.) * .01), (0, 0, -1), .32)
        if hit is None or abs(100 * hit.z - z) > .1:
            raise RuntimeError(f"Expected {z} cm at {x}, {y}, got {hit}")

    deck = 182.88
    # Both approach lanes ascend toward +Y. The ninth rise is the deck.
    for x in (-355, -310, -265):
        for step in range(9):
            surface(x, 265 + 25 * (step + .5), deck * (step + 1) / 9)
    # Check the gap between the pillars and the curtains above the landing.
    for x in (-355, -265):
        for dx in (-27, 0, 27):
            for z in (10, 90, 164):
                if cast(((x+dx)*.01, 4.55, (deck+z)*.01), (0, 1, 0), 1.45) is not None:
                    raise RuntimeError(f"Side entrance blocked at {x+dx}, {z}")
    marks = ((-302, 665), (-326, 865))
    for x, y in marks:
        surface(x, y, deck)
    for seat in range(-4, 5):
        y = 765 + 61 * seat
        surface(-72, y, 46.5)
        # Test both sides of the actual leather backrest to catch angled or
        # reversed chairs. A forward ray must reach the stage across the seat.
        for dy in (-10, 10):
            surface(-84, y + dy, 46.5)
            origin = (-.72, (y + dy) * .01, .71)
            back = cast(origin, (1, 0, 0), .28)
            if back is None or abs(back.x + .59) > .002:
                raise RuntimeError(f"Backrest of chair {seat+5} must face the aisle")
            apron = cast(origin, (-1, 0, 0), 1.25)
            if apron is None or not -1.91 < apron.x < -1.83:
                raise RuntimeError(f"Chair {seat+5} does not face the stage")
        # Floor on both sides of the chairs, including the old front steps.
        for x in (-135, 5):
            if cast((x*.01, y*.01, 1.8), (0, 0, -1), 1.75) is not None:
                raise RuntimeError(f"Obstruction beside chair {seat+5} at {x}, {y}")
        # ACryptHero::CalcCamera keeps the outer seats clear of the curtains.
        eye = Vector((.18, (765 + 55 * seat) * .01, 1.94))
        for x, lane in marks:
            for lateral in (-35, 0, 35):
                for z in (1.84, 2.70, 3.55):
                    line = Vector((x * .01, (lane+lateral)*.01, z)) - eye
                    if cast(eye, line.normalized(), line.length) is not None:
                        raise RuntimeError(f"View blocked from chair {seat+5} to {x}, {lane+lateral}, {z}")
    print("CROWN_STAGE_VERIFIED 182.88 cm, 2 side lanes, 9 forward-facing seats, 162 clear sightlines", flush=True)
