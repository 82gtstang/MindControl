"""Check both mirrored 30 Hz performances, including the kick and hand-off."""
import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from bake_crown_duet import DURATION, FPS, LEFT, RIGHT, ZERO, curve, dot, pose


def check():
    previous = None
    opposite = {n: n+8 for n in range(8,14)}
    opposite.update({v:k for k,v in opposite.items()})
    for index in range(DURATION * FPS + 1):
        t = index / FPS
        west, east = pose(t, False), pose(t, True)
        assert set(west) == set(east)
        # Each planted boot has its sole at the stage height.
        left, right = curve(LEFT,t), curve(RIGHT,t)
        assert abs(min(left[2],right[2]) - 87.) < .001
        assert -west[2,"translation"][2] > .35
        for (node, prop), value in west.items():
            other = east[opposite.get(node, node),prop]
            if prop == "rotation":
                assert abs(dot(value,value)-1.) < 1.e-6
                x,y,z,w = value
                assert abs(abs(dot((x,-y,-z,w),other))-1.) < 1.e-6
                if previous:
                    # A knee crossing the IK pole used to flip 125 degrees in one frame.
                    assert abs(dot(previous[node,prop],value)) > math.cos(math.radians(10.)), (t,node)
            elif prop == "translation":
                x,y,z = value
                assert (-x,y,z) == other
            else:
                assert value == other and 1. <= value[0] <= 64.
        if index in (0, DURATION * FPS):
            assert west[23,"translation"] == ZERO
            assert west[23,"scale"] == (1.,)*3
        if 1. <= t <= 15.:
            assert west[23,"scale"] == (64.,)*3
        previous = west
    assert curve(RIGHT,9.)[2] > 650
    assert -pose(10.8,False)[2,"translation"][2] < .37
    print("Checked two mirrored 16 s Crown routines at 30 Hz")


if __name__ == "__main__":
    check()
