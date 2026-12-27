"""Rig the standing Hunyuan bartender for the Crown counter in Blender.

The performance is keyed in centimetres relative to the bartender's station.
Blender +X is forward, -Y is the pouring hand. Heights refer to the pub floor.
The last second of the action is a separately sampled lateral step cycle.
"""
import math

import bpy
from mathutils import Matrix, Vector

from bake_crown_duet import curve, ease


# Landmarks on the 190 cm native mesh after centering the soles at the origin.
WAIST = Vector((-3, 0, 91))
NECK = Vector((-2, 0, 157))
SIDES = (("r", -1), ("l", 1))
STEP_START = 5.50
LENGTH = 6.50


def arm(s):
    return (Vector((-4, 21*s, 149)), Vector((-1, 31*s, 119)),
            Vector((8, 39*s, 99)), Vector((10, 41*s, 91)))


def leg(s):
    return (Vector((-4, 11*s, 92)), Vector((-3, 14*s, 50)),
            Vector((-10, 18*s, 9)), Vector((9, 18*s, 5)))


def rig_bartender(mesh):
    unit = mesh.dimensions.z / 190.
    skeleton = bpy.data.armatures.new("BartenderSkeleton")
    rig = bpy.data.objects.new("BartenderRig", skeleton)
    bpy.context.collection.objects.link(rig)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")

    def bone(name, a, b, parent):
        joint = skeleton.edit_bones.new(name)
        joint.head, joint.tail = unit*a, unit*b
        joint.parent = parent
        return joint

    base = bone("root", Vector(), Vector((0, 0, 30)), None)
    hips = bone("pelvis", WAIST, WAIST+Vector((0, 0, 10)), base)
    chest = bone("chest", WAIST, NECK, hips)
    bone("head", NECK, Vector((0, 0, 190)), chest)
    for side, s in SIDES:
        shoulder, elbow, wrist, palm = arm(s)
        upper = bone("upperarm_"+side, shoulder, elbow, chest)
        fore = bone("forearm_"+side, elbow, wrist, upper)
        hand = bone("hand_"+side, wrist, palm, fore)
        bone("fingers_"+side, palm, palm+Vector((0, 0, -9)), hand)
        hip, knee, ankle, toe = leg(s)
        thigh = bone("thigh_"+side, hip, knee, hips)
        calf = bone("calf_"+side, knee, ankle, thigh)
        bone("foot_"+side, ankle, toe, calf)
    bpy.ops.object.mode_set(mode="OBJECT")
    mesh.modifiers.new("Crown tap service", "ARMATURE").object = rig
    mesh.parent = rig
    groups = {b.name: mesh.vertex_groups.new(name=b.name) for b in skeleton.bones}
    for v in mesh.data.vertices:
        _, y, z = v.co / unit
        side = "r" if y < 0 else "l"
        y = abs(y)
        # The rolled cuffs separate from the apron at z=118. The shoulder
        # seam must blend gradually while both forearms can move freely.
        border = curve(((75,30),(100,29),(116,22),(122,21),(142,19),(163,22)), z)[0]
        width = 2.+6.*ease((z-116)/21.)
        sleeve = ease((y-border+width)/(2*width)) * ease((z-74)/6) * ease((163-z)/17)
        if sleeve:
            fore = ease((126-z)/14.)
            hand = ease((103-z)/8.)
            fingers = ease((92-z)/4.) * ease((y-36)/3.)
            weights = {"upperarm_"+side: sleeve*(1-fore), "forearm_"+side: sleeve*(fore-hand),
                       "hand_"+side: sleeve*hand*(1-fingers), "fingers_"+side: sleeve*fingers,
                       "chest": (1-sleeve)*ease((z-87)/28)}
            weights["pelvis"] = max(0., 1.-sum(weights.values()))
        elif z < 91.:
            # Keep the apron continuous between the two moving thighs.
            stride = ease((91-z)/42) * (1-ease((z-52)/10)*.64)
            knee = ease((57-z)/14)
            boot = ease((15-z)/11)
            weights = {"pelvis": 1-stride, "thigh_"+side: stride*(1-knee),
                       "calf_"+side: stride*(knee-boot), "foot_"+side: stride*boot}
        else:
            chest_w = ease((z-87)/28)
            face = ease((z-149)/16)
            weights = {"pelvis": 1-chest_w, "chest": chest_w-face, "head": face}
        for name, w in weights.items():
            if w > 0:
                groups[name].add([v.index], w, "REPLACE")
    bake(rig, unit)


def pivot(point, rotation):
    return Matrix.Translation(point) @ rotation @ Matrix.Translation(-point)


def rotate(axis, degrees):
    return Matrix.Rotation(math.radians(degrees), 4, axis)


def solve(a, b, c, start, end, pole):
    """Two rigid links. Position the middle joint on a stable bend plane."""
    length, radius = (b-a).length, (c-b).length
    axis = (end-start).normalized()
    d = max(abs(length-radius)+.001, min((end-start).length, length+radius-.001))
    along = .5*(d+(length**2-radius**2)/d)
    outward = (pole-axis*pole.dot(axis)).normalized()
    mid = start + axis*along + outward*math.sqrt(max(0., length**2-along**2))
    finish = start + axis*d
    upper = (b-a).rotation_difference(mid-start).to_matrix().to_4x4()
    # Rotate the forearm with the upper arm before bending the elbow.
    # This avoids the 180-degree wrist twist when a hand turns upward.
    lower = (upper.to_3x3()@(c-b)).rotation_difference(finish-mid).to_matrix().to_4x4() @ upper
    return (Matrix.Translation(start) @ upper @ Matrix.Translation(-a),
            Matrix.Translation(mid) @ lower @ Matrix.Translation(-b), finish)


# Time, lean, chest turn, chin dip, gaze. The lean precedes the long reach.
BODY = ((0,1,0,0,0),(.7,6,-5,16,-11),(1.2,5,-4,10,-3),
        (2.5,5,-6,19,-12),(3.3,6,-4,10,-3),(3.9,9,5,8,-5),
        (4.60,19,39,-9,-34),(4.83,19,37,-9,-33),(5.5,1,0,0,0))

# Palm targets and finger closure. The left hand approaches the pump
# above its brass finial. The right stays on the tankard until release.
LEFT = ((0,19,33,111,0),(.37,31,32,135,0),(.56,24,21,148,0),(.75,25,0,154,0),
        (.95,41,-3,155,1),(1.25,34,-3,153,1),(3.,34,-3,153,1),
        (3.30,41,-3,155,1),(3.53,25,0,154,0),(3.70,24,21,148,0),(3.96,31,34,130,0),
        (4.26,31,37,106,0),(4.93,31,37,106,0),(5.50,19,33,111,0))
RIGHT = ((0,19,-33,111,0),(.35,31,-34,110,0),(.70,40,-27,106,1),
         (3.45,40,-27,106,1),(4.65,69,-7,105,1),(4.78,69,-7,105,0),
         (5.03,56,-21,112,0),(5.50,19,-33,111,0))


def pose(t):
    phase = math.tau * max(0., t-STEP_START)
    sway = math.sin(phase)
    reach = ease((t-3.6)/.86)*ease((5.5-t)/.65)
    shift = Vector((-.2*reach, -8*reach-1.2*sway, -6*reach-1.85*sway*sway))
    lean, turn, nod, gaze = curve(BODY, t)
    hips = Matrix.Translation(shift)
    chest = hips @ pivot(WAIST, rotate("Z", turn+3*sway) @ rotate("Y", lean))
    head = chest @ pivot(NECK, rotate("Z", gaze-2*sway) @ rotate("Y", nod))
    out = {"root": Matrix.Identity(4), "pelvis": hips, "chest": chest, "head": head}
    for side, s in SIDES:
        hip, knee, ankle, _ = leg(s)
        delta = Vector((0., s*12.*sway, 4.*max(0., s*math.cos(phase))**2*abs(sway)))
        thigh, calf, foot = solve(hip, knee, ankle, hips@hip, ankle+delta, Vector((1, s*.3, 0)))
        out["thigh_"+side] = thigh
        out["calf_"+side] = calf
        out["foot_"+side] = Matrix.Translation(foot-ankle)

        shoulder, elbow, wrist, palm = arm(s)
        x, y, z, grip = curve(LEFT if s>0 else RIGHT, t)
        if s < 0 and 3.45 < t < 4.65:
            u = (t-3.45)/1.20
            z += 28.*u*(1.-u)
        lift = ease((z-120)/32)
        direction = rotate("Z", s*(13+18*grip) if s<0 else -30*lift)
        hand = direction @ rotate("Y", -51-17*grip-26*lift)
        target = Vector((x-3*s*sway, y, z)) - hand.to_3x3()@(palm-wrist)
        upper, lower, end = solve(shoulder, elbow, wrist, chest@shoulder, target,
                                  Vector((-.65, -.8, -.8)) if s<0 else Vector((-.52, .83, -1.98)))
        if grip > .99 and (target-end).length > .25:
            raise RuntimeError(f"Bartender {side} grip misses the tap or mug at {t:.3f} s")
        out["upperarm_"+side] = upper
        out["forearm_"+side] = lower
        out["hand_"+side] = Matrix.Translation(end) @ hand @ Matrix.Translation(-wrist)
        out["fingers_"+side] = out["hand_"+side] @ pivot(palm, rotate("X", -s*(12+48*grip)))
    return out


def bake(rig, unit):
    scene = bpy.context.scene
    scene.render.fps = 60
    scene.frame_start = 0
    scene.frame_end = round(LENGTH*scene.render.fps)
    rig.animation_data_create()
    rig.animation_data.action = bpy.data.actions.new("Bartender_PubLoop")
    last = {}
    for frame in range(scene.frame_end+1):
        transforms = pose(frame/scene.render.fps)
        for joint in rig.pose.bones:
            # Change the world-space deformation to Blender's rest-bone axes.
            if joint.parent is None:
                continue
            delta = transforms[joint.parent.name].inverted() @ transforms[joint.name]
            delta.translation *= unit
            bind = joint.bone.matrix_local
            local = bind.inverted() @ delta @ bind
            rotation = local.to_quaternion()
            if joint.name in last and last[joint.name].dot(rotation) < 0.:
                rotation.negate()
            last[joint.name] = rotation
            joint.rotation_mode = "QUATERNION"
            joint.rotation_quaternion = rotation
            joint.keyframe_insert(data_path="rotation_quaternion", frame=frame)
            if joint.name == "pelvis":
                joint.location = local.translation
                joint.keyframe_insert(data_path="location", frame=frame)
    # Check evaluated hand positions on the actual baked rig. These four
    # contacts must stay aligned with GildedCrownTaproom.h as the rig evolves.
    for t, side, target in ((.95, "l", (41,-3,155)), (1.25, "l", (34,-3,153)),
                            (3.45, "r", (40,-27,106)), (4.65, "r", (69,-7,105))):
        scene.frame_set(round(t*scene.render.fps))
        palm = rig.pose.bones["hand_"+side].tail / unit
        if (palm-Vector(target)).length > .25:
            raise RuntimeError(f"Incorrect baked bartender contact on {side} at {t:.2f} s")
    scene.frame_set(0)
    print("CROWN_TAP_SERVICE verified tap pull, pour, set-down and lateral step, 6.5 s", flush=True)
