"""Check both mirrored 30 Hz performances and their reversible kit handoff."""
import math
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from bake_crown_duet import (CM, CONTACT, DURATION, FPS, LEFT, PROP_DURATION,
                             RIGHT, add, cross, curve, dot, mul, pose, sub)


def rotate(quaternion, v):
    axis = quaternion[:3]
    temp = mul(cross(axis, v), 2.)
    return add(v, add(mul(temp, quaternion[3]), cross(axis, temp)))


def check_grip(frame, east, pickup, t):
    """Forward kinematics from the authored rig, independent of the IK solver."""
    def turn(bone, value):
        return rotate(frame[bone, "rotation"], value)

    def world(point):
        x, y, z = add(frame[2, "translation"], turn(2, point))
        return mul((-x, y, -z), CM)

    grip = frame[23, "translation"]
    knob = world(grip)
    toe = world(add(grip, turn(23, (0., 0., .616))))
    assert toe[2] > 0., (t, toe)
    if pickup:
        # Barrel centre is 55 cm in front of the actor, slot 9 cm off centre.
        if t <= .7:
            assert math.dist(knob, (0., 46., 112.)) < .001
        if toe[2] < 68.:
            radius = math.hypot(toe[0], toe[1]-55.)
            assert radius < 16. or radius > 25., (t, toe)
        if t == PROP_DURATION:
            assert toe[2] > 30. and math.hypot(*toe[:2]) < 28.
        if t < CONTACT:
            return
    j, s = (16,-1) if east else (8,1)
    palm = turn(j+2, (.029*s,.003,.032))
    wrist = turn(j+1, add((.071*s,.012,.170), palm))
    elbow = turn(j, add((.057*s,.008,.142), wrist))
    shoulder = turn(4, add((.094*s,.006,-.075), elbow))
    spine = turn(3, add((0.,-.007,-.104), shoulder))
    fingers = world(add((0.,0.,-.102), spine))
    assert math.dist(knob, fingers) < .001, (t, knob, fingers)


def check_clip(pickup):
    previous = None
    opposite = {n: n+8 for n in range(8,14)}
    opposite.update({v:k for k,v in opposite.items()})
    duration = PROP_DURATION if pickup else DURATION
    for index in range(duration * FPS + 1):
        t = index / FPS
        west, east = pose(t, False, pickup), pose(t, True, pickup)
        assert set(west) == set(east)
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
                assert value == other == (64.,)*3
        for blonde, frame in enumerate((west,east)):
            check_grip(frame, blonde, pickup, t)
        previous = west


if __name__ == "__main__":
    for east in (False,True):
        assert pose(PROP_DURATION,east,True) == pose(0.,east) == pose(DURATION,east)
    check_clip(True)
    check_clip(False)
    assert curve(RIGHT,9.)[2] > 650
    assert -pose(10.8,False)[2,"translation"][2] < .37
    print("Checked two reversible prop transfers and mirrored 16 s routines at 30 Hz")
