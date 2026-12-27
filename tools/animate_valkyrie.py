"""Rebake the approved Valkyrie FBX with 60 Hz clips and skinned hair.

Run Blender 4.3+ in background mode: --python this_file.py -- input.fbx output.fbx
The input is the textured Valkyrie from MindControl commit 850b4bf.
"""
import math
import sys

import bpy
from mathutils import Quaternion, Vector

FPS = 60
X = Vector((1, 0, 0))
Z = Vector((0, 0, 1))
CLIPS = ("Idle", "Walk", "Run", "WalkDiagonal", "RunDiagonal", "Jump", "Attack", "Spin", "Swim", "WalkAttack", "RunAttack", "SwordAttack", "WalkSwordAttack", "RunSwordAttack", "SwordAttack2", "SwordAttack3", "WalkSwordAttack2", "WalkSwordAttack3", "RunSwordAttack2", "RunSwordAttack3", "SwordThrust", "WalkSwordThrust", "RunSwordThrust", "PokerSit")


def smooth(a, b, value):
    t = min(1.0, max(0.0, (value - a) / (b - a)))
    return t * t * (3.0 - 2.0 * t)


def separate_hand_hip_geometry(body):
    """Separate the fused contact surfaces on the approved Valkyrie mesh."""
    import bmesh

    mesh = bmesh.new()
    mesh.from_mesh(body.data)
    deform = mesh.verts.layers.deform.active
    for side, sign in (("L", -1), ("R", 1)):
        arm_groups = tuple(body.vertex_groups[f"{part}_{side}"].index for part in ("forearm", "hand"))
        hip_groups = tuple(body.vertex_groups[name].index for name in ("pelvis", "spine", f"thigh_{side}"))
        contact = {v for v in mesh.verts if sign * v.co.x > .16 and .84 < v.co.z < 1.23}
        arm = {v for v in contact if sum(v[deform].get(i, 0) for i in arm_groups) > .5}
        hips = {v for v in contact if sum(v[deform].get(i, 0) for i in hip_groups) > .5}
        bridges = [f for f in mesh.faces if any(v in arm for v in f.verts) and any(v in hips for v in f.verts)]
        if not bridges:
            raise RuntimeError(f"Missing expected hand-to-hip contact on {side}")
        cut_edges = {edge for face in bridges for edge in face.edges}
        bmesh.ops.delete(mesh, geom=bridges, context="FACES_ONLY")
        boundary = [edge for edge in cut_edges if edge.is_boundary]
        bmesh.ops.delete(mesh, geom=[edge for edge in cut_edges if edge.is_wire], context="EDGES")
        # Fill each cut using only vertices from its own side of the contact.
        for region in (arm, hips):
            rim = [edge for edge in boundary if edge.is_valid and all(v in region for v in edge.verts)]
            caps = bmesh.ops.holes_fill(mesh, edges=rim, sides=0)["faces"]
            for face in caps:
                bmesh.ops.triangulate(mesh, faces=[face])
        print(f"Separated {len(bridges)} hand-to-hip faces on {side}")
    mesh.to_mesh(body.data)
    mesh.free()
    body.data.update()


def clean_arm_fragments(body):
    """Remove tiny disconnected islands in the hand and underarm regions only."""
    import bmesh
    mesh = bmesh.new()
    mesh.from_mesh(body.data)
    pending = set(mesh.verts)
    remove = []
    islands = 0
    while pending:
        seed = pending.pop()
        component = [seed]
        stack = [seed]
        while stack:
            v = stack.pop()
            for edge in v.link_edges:
                other = edge.other_vert(v)
                if other in pending:
                    pending.remove(other)
                    component.append(other)
                    stack.append(other)
        if len(component) > 300:
            continue
        xs = [v.co.x for v in component]
        ys = [v.co.y for v in component]
        zs = [v.co.z for v in component]
        span = max(max(xs)-min(xs), max(ys)-min(ys), max(zs)-min(zs))
        center = sum((v.co for v in component), Vector((0,0,0))) / len(component)
        # Exclude large armor, fingers, hair and the main connected skin.
        if span < .035 and abs(center.x) > .16 and .84 < center.z < 1.55:
            remove.extend(component)
            islands += 1
    if remove:
        bmesh.ops.delete(mesh, geom=remove, context="VERTS")
    mesh.to_mesh(body.data)
    mesh.free()
    body.data.update()
    print("ARM_FRAGMENT_CLEANUP", islands, "islands", len(remove), "vertices", flush=True)


def repair_cross_weighted_arm_regions(body, rig):
    """Correct arm/torso cross-influences away from the shoulder joint."""
    groups = {g.index: g.name for g in body.vertex_groups}
    changed = 0
    for side, sign in (("L", -1), ("R", 1)):
        names = {f"{part}_{side}" for part in ("upperarm", "forearm", "hand")}
        arm = {i for i, name in groups.items() if name in names or
               (name.endswith("_" + side) and any(k in name.lower() for k in ("finger", "thumb", "index", "middle", "ring", "pinky")))}
        torso = {i for i, name in groups.items() if name in ("pelvis", "spine", "chest", "thigh_" + side)}
        shoulder = rig.data.bones["upperarm_" + side].head_local
        elbow = rig.data.bones["forearm_" + side].head_local
        wrist = rig.data.bones["hand_" + side].head_local
        def distance(p, a, b):
            d = b-a
            t = max(0., min(1., (p-a).dot(d)/max(d.length_squared, 1e-9)))
            return (p-a-t*d).length
        for v in body.data.vertices:
            x,y,z = v.co
            if sign*x < .12 or not (.84 < z < shoulder.z-.09):
                continue
            weights = {g.group:g.weight for g in v.groups}
            aw = sum(weights.get(i,0) for i in arm)
            tw = sum(weights.get(i,0) for i in torso)
            if min(aw,tw) < .015:
                continue
            # Preserve ambiguous contact vertices and shoulder articulation.
            d = min(distance(v.co, shoulder, elbow), distance(v.co, elbow, wrist),
                    distance(v.co, wrist, rig.data.bones["hand_" + side].tail_local))
            if aw > .72 and d < .075:
                discard = torso
            elif tw > .72 and d > .095:
                discard = arm
            else:
                continue
            kept = {i:w for i,w in weights.items() if i not in discard}
            total = sum(kept.values())
            if total <= 0:
                continue
            for i in discard.intersection(weights):
                body.vertex_groups[i].remove([v.index])
            for i,w in kept.items():
                body.vertex_groups[i].add([v.index], w/total, "REPLACE")
            changed += 1
    print("ARM_CROSS_WEIGHT_REPAIR", changed, "vertices", flush=True)


def separate_arm_torso_bridges(body, rig):
    """Cut fused arm/torso contact faces below the anatomical shoulder."""
    import bmesh
    mesh = bmesh.new()
    mesh.from_mesh(body.data)
    deform = mesh.verts.layers.deform.active
    names = {g.index:g.name for g in body.vertex_groups}
    for side, sign in (("L",-1),("R",1)):
        arm = {i for i,n in names.items() if n in {p+"_"+side for p in ("upperarm","forearm","hand")}}
        torso = {i for i,n in names.items() if n in ("chest","spine","pelvis","thigh_"+side)}
        shoulder = rig.data.bones["upperarm_"+side].head_local.z
        def region(v):
            w=v[deform]
            a=sum(w.get(i,0) for i in arm)
            t=sum(w.get(i,0) for i in torso)
            return 1 if a>t and a>.45 else 2 if t>a and t>.45 else 0
        faces=[]
        for f in mesh.faces:
            center=f.calc_center_median()
            if sign*center.x < .12 or not (.84<center.z<shoulder-.10):
                continue
            if {1,2}.issubset({region(v) for v in f.verts}):
                faces.append(f)
        edges={e for f in faces for e in f.edges}
        bmesh.ops.delete(mesh,geom=faces,context="FACES_ONLY")
        boundary=[e for e in edges if e.is_valid and e.is_boundary]
        wire=[e for e in edges if e.is_valid and e.is_wire]
        if wire:
            bmesh.ops.delete(mesh,geom=wire,context="EDGES")
        for label in (1,2):
            rim=[e for e in boundary if e.is_valid and all(region(v)==label for v in e.verts)]
            if rim:
                caps=bmesh.ops.holes_fill(mesh,edges=rim,sides=0)["faces"]
                if caps:
                    bmesh.ops.triangulate(mesh,faces=caps)
        print("ARM_TORSO_BRIDGE_CUT",side,len(faces),flush=True)
    mesh.to_mesh(body.data)
    mesh.free()
    body.data.update()


def repair_stretched_boundary_weights(body, rig):
    """Repair isolated conflicting weights using the connected local surface."""
    from collections import defaultdict
    names = {g.index:g.name for g in body.vertex_groups}
    neighbors = defaultdict(set)
    for e in body.data.edges:
        a,b=e.vertices
        neighbors[a].add(b)
        neighbors[b].add(a)
    weights = [{g.group:g.weight for g in v.groups} for v in body.data.vertices]
    changes = {}
    for side in ("L","R"):
        sign = math.copysign(1,rig.data.bones["forearm_"+side].head_local.x)
        arm = {i for i,n in names.items() if n in {p+"_"+side for p in ("upperarm","forearm","hand")}}
        torso = {i for i,n in names.items() if n in ("spine","chest","pelvis","thigh_"+side)}
        def label(w):
            a=sum(w.get(i,0) for i in arm)
            t=sum(w.get(i,0) for i in torso)
            return 1 if a>.7 else 2 if t>.7 else 0
        for v in body.data.vertices:
            if sign*v.co.x<.12 or not .84<v.co.z<rig.data.bones["upperarm_"+side].head_local.z-.12:
                continue
            own=label(weights[v.index])
            if not own: continue
            local=[j for j in neighbors[v.index] if (body.data.vertices[j].co-v.co).length<.04]
            if len(local)<3: continue
            opposite=[j for j in local if label(weights[j])==3-own]
            if len(opposite)/len(local)<.8: continue
            merged=defaultdict(float)
            for j in opposite:
                for i,w in weights[j].items(): merged[i]+=w/len(opposite)
            changes[v.index]=merged
    for j,w in changes.items():
        for i in weights[j]: body.vertex_groups[i].remove([j])
        total=sum(w.values())
        for i,value in w.items(): body.vertex_groups[i].add([j],value/total,"REPLACE")
    print("LOCAL_BOUNDARY_WEIGHT_REPAIR",len(changes),flush=True)


def add_hair_rig(body, rig):
    if all(name in rig.data.bones and name in body.vertex_groups for name in ("hair_upper", "hair_lower")):
        return
    bpy.context.view_layer.objects.active = rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    parent = rig.data.edit_bones["head"]
    for name, head, tail in (
        ("hair_upper", (0, .089, 1.79), (0, .130, 1.54)),
        ("hair_lower", (0, .130, 1.54), (0, .116, 1.29)),
    ):
        bone = rig.data.edit_bones.new(name)
        bone.head, bone.tail, bone.parent = head, tail, parent
        parent = bone
    bpy.ops.object.mode_set(mode="OBJECT")

    upper = body.vertex_groups.new(name="hair_upper")
    lower = body.vertex_groups.new(name="hair_lower")
    changed = 0
    for vertex in body.data.vertices:
        x, y, z = vertex.co
        # Restrict moving weights to trailing hair, off the neck and back armor.
        back_edge = .107 - .032 * smooth(1.39, 1.59, z)
        amount = (
            smooth(back_edge, back_edge + .038, y)
            * smooth(1.245, 1.36, z)
            * (1 - smooth(1.70, 1.81, z))
            * (1 - smooth(.10, .155, abs(x)))
        )
        if amount < .004:
            continue
        for assignment in list(vertex.groups):
            body.vertex_groups[assignment.group].add(
                [vertex.index], assignment.weight * (1 - amount), "REPLACE"
            )
        tip = 1 - smooth(1.42, 1.58, z)
        upper.add([vertex.index], amount * (1 - tip), "REPLACE")
        lower.add([vertex.index], amount * tip, "REPLACE")
        changed += 1
    assert changed > 100, "No trailing hair region found"
    print("Hair-weighted vertices:", changed)


def rotate(bone, axis, radians):
    local = bone.bone.matrix_local.to_quaternion().inverted() @ axis
    bone.rotation_quaternion = Quaternion(local, radians)


Y = Vector((0, 1, 0))
# Metres travelled per complete stride, and fraction in ground contact.
# The game advances both gaits on a single distance-based phase.
STRIDE = {False: (1.14, .60), True: (2.52, .285)}


def orient(bone, rotation):
    """Apply an armature-axis delta in parent space, regardless of bone roll."""
    basis = bone.bone.matrix_local.to_quaternion()
    bone.rotation_quaternion = basis.inverted() @ rotation @ basis


def two_bone_leg(thigh, shin, foot, hip, target, pelvis_rotation, pitch):
    """Solve knee and ankle in armature space so pelvis motion cannot drag a boot."""
    upper = shin.bone.head_local - thigh.bone.head_local
    lower = foot.bone.head_local - shin.bone.head_local
    line = target - hip
    direction = line.normalized()
    distance = max(abs(upper.length - lower.length) + .0001,
                   min(line.length, upper.length + lower.length - .0001))
    along = (upper.length_squared - lower.length_squared + distance**2) / (2 * distance)
    pole = Vector((math.copysign(.04, hip.x), -1, 0))
    bend = (pole - direction * direction.dot(pole)).normalized()
    knee = direction * along + bend * math.sqrt(max(0., upper.length_squared - along**2))
    thigh_rot = upper.rotation_difference(knee)
    shin_rot = lower.rotation_difference(direction * distance - knee)
    orient(thigh, pelvis_rotation.inverted() @ thigh_rot)
    orient(shin, thigh_rot.inverted() @ shin_rot)
    orient(foot, shin_rot.inverted() @ Quaternion(X, pitch))


def foot_path(t, running):
    distance, stance = STRIDE[running]
    # Heel strike, flat mid-stance and push off the front of the boot.
    heel, toe = (-.05, .59) if running else (-.14, .36)
    if t <= stance:
        u = t / stance
        travel = distance * (t - .5 * stance)
        pitch = heel * (1 - smooth(0, .22, u)) + toe * smooth(.62, 1, u)
        lift = 0.
    else:
        u = (t - stance) / (1 - stance)
        # Both end tangents match the planted foot's speed, including at wrap.
        travel = distance * (stance * (.5 - smooth(0, 1, u)) +
                             (1 - stance) * u * (u - 1) * (2*u - 1) / (1. + (4.5 if running else 1.) * u * (1 - u)))
        pitch = toe + (.32 if running else .12) * smooth(0, .22, u)
        pitch += (heel - toe - (.32 if running else .12)) * smooth(.22, .91, u)
        lift = (.234 if running else .074) * math.sin(math.pi*u)**2
        lift *= 1. + (.12 if running else .16) * math.sin(math.tau*u)
    # Asymmetric contact: short reach ahead, longer drive behind.
    if running:
        travel += .052
        if t > stance:
            # Start the swing-foot recovery early enough to clear the floor
            # without forcing a second pelvis dip in the flight phase.
            lift += .032 * smooth(.67, .865, u) * (1 - smooth(.865, 1, u))
    # Rotate about the planted edge, with ankle height from the source boots.
    pivot = Vector((0, -.19 if pitch > 0 else .024, -.125))
    return Vector((0, travel, lift)) + pivot - Quaternion(X, pitch) @ pivot, pitch


def support_pose(rig, offset, twist, roll, step=None):
    bones = rig.pose.bones
    pelvis = bones["pelvis"]
    rotation = Quaternion(Z, twist) @ Quaternion(Y, roll)
    orient(pelvis, rotation)
    pivot = pelvis.bone.head_local
    legs = []
    for side, shift in (("L", 0.), ("R", .5)):
        thigh, shin, foot = (bones[f"{part}_{side}"] for part in ("thigh", "shin", "foot"))
        hip = pivot + rotation @ (thigh.bone.head_local - pivot)
        delta, pitch = foot_path((step[0] + shift) % 1, step[1]) if step else (Vector(), 0.)
        target = foot.bone.head_local + delta
        if step:
            # Narrow the wide rest stance to two distinct tracks under the hips.
            target.x -= math.copysign(.052 if step[1] else .038, target.x)
        # Ease the pelvis down when approaching full extension. The soft minimum
        # keeps the knee from popping as weight transfers to the other side.
        reach = ((shin.bone.head_local - thigh.bone.head_local).length +
                 (foot.bone.head_local - shin.bone.head_local).length - .002)
        horizontal = target - hip - offset
        ceiling = target.z - hip.z + math.sqrt(max(0., reach**2 - horizontal.x**2 - horizontal.y**2))
        gap = max(0., .014 - abs(ceiling - offset.z))
        offset.z = min(offset.z, ceiling) - gap**2 / .056
        legs.append((thigh, shin, foot, hip, target, pitch))
    pelvis.location = pelvis.bone.matrix_local.to_3x3().inverted() @ offset
    for thigh, shin, foot, hip, target, pitch in legs:
        two_bone_leg(thigh, shin, foot, hip + offset, target, rotation, pitch)


def idle_pose(rig, phase):
    """Quiet weight transfers and a glance, with the sword hand at rest."""
    wave = math.tau * phase
    sway = math.sin(wave) * .018
    breath = math.sin(2 * wave - .3)
    bones = rig.pose.bones
    support_pose(rig, Vector((sway, .003 * breath, -.010 - .002 * breath)),
                 .014 * math.sin(wave + .4), -.016 * math.sin(wave))
    orient(bones["spine"], Quaternion(X, .022 - .013 * breath) @ Quaternion(Y, .021 * math.sin(wave)))
    orient(bones["chest"], Quaternion(Z, -.028 * math.sin(wave + .4)) @ Quaternion(X, -.008 * breath))
    glance = smooth(.18, .32, phase) * (1 - smooth(.43, .62, phase))
    orient(bones["head"], Quaternion(Z, .11 * glance + .018 * math.sin(wave)) @
           Quaternion(X, -.016 + .014 * breath + .019 * glance))
    for side, sign in (("L", -1), ("R", 1)):
        orient(bones["upperarm_" + side], Quaternion(Y, -sign * (.057 + .009 * breath)) @
               Quaternion(X, .071 + sign * .025 * math.sin(wave - .35)))
        rotate(bones["forearm_" + side], X, -.17 + .023 * math.sin(2 * wave - .65))
        rotate(bones["hand_" + side], X, .052 + .018 * math.sin(2 * wave - .96))


def gait(rig, phase, running, diagonal):
    wave = math.tau * phase
    bones = rig.pose.bones
    support = math.cos(wave - math.pi * STRIDE[running][1])
    twist = (.093 if running else .075) * math.cos(wave)
    roll = (.027 if running else .038) * support
    bob = (-.055 - .037 * math.cos(2 * (wave - .80)) if running
           else -.034 - .021 * math.cos(2 * (wave - .25)))
    support_pose(rig, Vector((-(.021 if running else .031) * support, 0, bob)),
                 twist, roll, (phase, running))
    lean = (.19 if running else .055) + (.016 if running else .009) * math.sin(2*wave - .28)
    counter = (.119 if running else .081) * (1.12 if diagonal else 1.) * math.cos(wave - .16)
    orient(bones["spine"], Quaternion(X, lean) @ Quaternion(Y, -1.42 * roll) @ Quaternion(Z, -.53 * twist))
    orient(bones["chest"], Quaternion(Z, -.47 * twist - counter) @ Quaternion(X, -.15 * lean))
    orient(bones["head"], Quaternion(Z, .87 * counter) @ Quaternion(X, -.76 * lean) @ Quaternion(Y, .32 * roll))
    for side, sign in (("L", 1.), ("R", -1.)):
        pendulum = sign * math.cos(wave - .19)
        # Elbows fold on the forward swing, then open on the backswing.
        pitch = (.54 if running else .273) * pendulum + (.045 if running else .031)
        reach = (.064 if running else .042) + (.039 if running else .019) * pendulum
        orient(bones["upperarm_" + side], Quaternion(Y, sign * reach) @ Quaternion(X, pitch))
        bend = (-1.18 if running else -.235) + (.245 if running else .102) * sign * math.cos(wave - .43)
        rotate(bones["forearm_" + side], X, bend)
        rotate(bones["hand_" + side], X, .056 + (.068 if running else .043) * sign * math.cos(wave - .74))


def jump_pose(rig, phase):
    # Unreal supplies the ballistic arc. The last 12% plays only on contact.
    takeoff = 1 - smooth(0, .21, phase)
    tuck = smooth(.07, .41, phase) * (1 - smooth(.53, .89, phase))
    reach = smooth(.41, .76, phase) * (1 - smooth(.86, 1., phase))
    landing = smooth(.88, 1., phase)
    bones = rig.pose.bones
    support_pose(rig, Vector((0, .031 * landing, -.012 - .07 * landing)), 0., 0.)
    rotate(bones["spine"], X, .07 + .13 * takeoff + .082 * tuck + .246 * landing)
    rotate(bones["head"], X, -.05 - .074 * takeoff - .058 * tuck - .13 * landing)
    for side, sign in (("L", 1.), ("R", -1.)):
        if phase < .88:
            bend = .09 + (.68 + .27 * sign) * tuck + .14 * takeoff + .063 * reach
            for limb, pitch in (("thigh", -bend + (.34 - .31*sign)*tuck),
                                ("shin", .24 + .92*tuck + .19*takeoff),
                                ("foot", -.15 - .24*tuck + .17 * reach)):
                bone = bones[f"{limb}_{side}"]
                planted = bone.rotation_quaternion.copy()
                rotate(bone, X, pitch)
                bone.rotation_quaternion = bone.rotation_quaternion.slerp(planted, smooth(.71, .88, phase))
        orient(bones[f"upperarm_{side}"], Quaternion(Y, sign * (.085 + .30*tuck + .28*reach)) @
               Quaternion(X, .29*takeoff - (.47 - .36*sign)*tuck + .18*reach - .33*landing))
        rotate(bones[f"forearm_{side}"], X, -.22 - (.32 - .21*sign)*tuck - .21*landing)


def side_punch(rig, phase):
    """Alternate forward head-height strikes with a guarded recovery."""
    pulses = {}
    for side, start in (("L", .10), ("R", .48)):
        pulses[side] = smooth(start, start + .15, phase) * (1 - smooth(start + .27, start + .43, phase))
    twist = .19 * (pulses["L"] - pulses["R"])
    rotate(rig.pose.bones["chest"], Z, twist)
    rotate(rig.pose.bones["spine"], X, .09 * math.sin(math.pi * phase))
    bpy.context.view_layer.update()
    for side in ("L", "R"):
        extend = pulses[side]
        upper = rig.pose.bones[f"upperarm_{side}"]
        fore = rig.pose.bones[f"forearm_{side}"]
        # Aim in armature space, toward -Y and slightly upward from shoulder.
        direction = Vector((0, -1, .48)).normalized()
        rest = (fore.bone.head_local - upper.bone.head_local).normalized()
        parent_delta = upper.parent.matrix.to_quaternion() @ upper.parent.bone.matrix_local.to_quaternion().inverted()
        target = parent_delta.inverted() @ direction
        local = upper.bone.matrix_local.to_quaternion()
        strike = local.inverted() @ rest.rotation_difference(target) @ local
        guard = Quaternion(local.inverted() @ X, -.48 * (smooth(0, .10, phase) * (1 - smooth(.90, 1, phase))))
        upper.rotation_quaternion = guard.slerp(strike, extend)
        rotate(fore, X, -.95 * (1 - extend) * smooth(0, .10, phase) * (1 - smooth(.90, 1, phase)))

def sword_slash(rig, phase, variant=1):
    """Three distinct right-hand cuts: diagonal, reverse, overhead."""
    ready = smooth(0, .24, phase)
    sweep = smooth(.24, .62, phase)
    recover = smooth(.65, 1, phase)
    weight = ready * (1 - recover)
    chest = rig.pose.bones["chest"]
    twist = -1 if variant == 2 else 1
    rotate(chest, Z, twist * (.38 * (1 - sweep) - .48 * sweep) * weight if variant != 3 else .12 * weight)
    rotate(rig.pose.bones["spine"], X, (.10 if variant != 3 else -.16 + .42*sweep) * weight)
    bpy.context.view_layer.update()
    upper = rig.pose.bones["upperarm_R"]
    fore = rig.pose.bones["forearm_R"]
    side = math.copysign(1, upper.bone.head_local.x)
    # Keep the upper arm inside a comfortable forward arc; the elbow and wrist
    # finish the cut rather than pulling a fused shoulder through a near-180 turn.
    wind = Vector((side*.70, -.48, .35)).normalized()
    cut = Vector((-side*.38, -.90, -.35)).normalized()
    if variant == 2:
        wind = Vector((-side*.35, -.88, .10)).normalized()
        cut = Vector((side*.72, -.68, -.10)).normalized()
    elif variant == 3:
        wind = Vector((side*.32, -.58, .75)).normalized()
        cut = Vector((side*.12, -.86, -.48)).normalized()
    aim = wind.lerp(cut, sweep).normalized()
    rest = (fore.bone.head_local - upper.bone.head_local).normalized()
    parent_delta = upper.parent.matrix.to_quaternion() @ upper.parent.bone.matrix_local.to_quaternion().inverted()
    local = upper.bone.matrix_local.to_quaternion()
    target = local.inverted() @ rest.rotation_difference(parent_delta.inverted() @ aim) @ local
    upper.rotation_quaternion = upper.rotation_quaternion.slerp(target, weight)
    fore_local = fore.bone.matrix_local.to_quaternion().inverted()
    elbow = Quaternion(fore_local @ X, -(.72 * (1-sweep) + .34*sweep))
    fore.rotation_quaternion = fore.rotation_quaternion.slerp(elbow, weight)
    rotate(rig.pose.bones["forearm_L"], X, -.20 * weight)
    if "hand_R" in rig.pose.bones:
        rotate(rig.pose.bones["hand_R"], X, (.16 * (1-sweep) - .12*sweep) * weight * twist)


def sword_thrust(rig, phase):
    """Draw back, drive the sword forward, then visibly retract to guard."""
    ready = smooth(0, .17, phase)
    extension = smooth(.18, .43, phase) * (1 - smooth(.53, .80, phase))
    weight = ready * (1 - smooth(.83, 1, phase))
    upper = rig.pose.bones["upperarm_R"]
    fore = rig.pose.bones["forearm_R"]
    hand = rig.pose.bones["hand_R"]
    side = math.copysign(1, upper.bone.head_local.x)
    rotate(rig.pose.bones["chest"], Z, side * (.08 * weight - .20 * extension))
    bpy.context.view_layer.update()
    direction = Vector((side * (.25 - .13 * extension), -.32 - .68 * extension, -.92 + .86 * extension)).normalized()
    rest = (fore.bone.head_local - upper.bone.head_local).normalized()
    parent_delta = upper.parent.matrix.to_quaternion() @ upper.parent.bone.matrix_local.to_quaternion().inverted()
    local = upper.bone.matrix_local.to_quaternion()
    target = local.inverted() @ rest.rotation_difference(parent_delta.inverted() @ direction) @ local
    upper.rotation_quaternion = upper.rotation_quaternion.slerp(target, weight)
    elbow = Quaternion(fore.bone.matrix_local.to_quaternion().inverted() @ X, -1.42 + 1.30 * extension)
    fore.rotation_quaternion = fore.rotation_quaternion.slerp(elbow, weight)
    bpy.context.view_layer.update()
    rest_hand = hand.bone.matrix_local.to_quaternion()
    posed_hand = hand.matrix.to_quaternion()
    neutral_blade = Vector((side * .12, -.94, -.28)).normalized()
    local_blade = rest_hand.inverted() @ neutral_blade
    current_blade = posed_hand @ local_blade
    correction = current_blade.rotation_difference(Vector((0, -1, -.04)).normalized())
    local_correction = posed_hand.inverted() @ correction @ posed_hand
    hand.rotation_quaternion = hand.rotation_quaternion @ Quaternion().slerp(local_correction, weight * (.72 + .28 * extension))


def swim_pose(rig, phase):
    wave = math.tau * phase
    rotate(rig.pose.bones["pelvis"], X, math.radians(78))
    rotate(rig.pose.bones["spine"], X, .08 * math.sin(2 * wave))
    rotate(rig.pose.bones["chest"], Vector((0, 1, 0)), .23 * math.sin(wave))
    rotate(rig.pose.bones["head"], X, -.20)
    for side, offset in (("L", 0), ("R", math.pi)):
        t = wave + offset
        upper = rig.pose.bones[f"upperarm_{side}"]
        local = upper.bone.matrix_local.to_quaternion().inverted()
        upper.rotation_quaternion = Quaternion(local @ Vector((0, 1, 0)), math.copysign(.16 + .13 * math.sin(t), -upper.bone.head_local.x)) @ Quaternion(local @ X, -1.35 - 1.30 * math.cos(t))
        rotate(rig.pose.bones[f"forearm_{side}"], X, -.45 - .40 * math.sin(t))
        rotate(rig.pose.bones[f"thigh_{side}"], X, .22 * math.sin(2 * wave + offset))
        rotate(rig.pose.bones[f"shin_{side}"], X, .22 + .18 * math.cos(2 * wave + offset))
        rotate(rig.pose.bones[f"foot_{side}"], X, -.25)


def hair_pose(rig, name, phase):
    strength = {
        "Idle": .065, "Walk": .095, "Run": .165, "WalkDiagonal": .084,
        "RunDiagonal": .143, "Swim": .10, "Jump": .15, "Attack": .16, "Spin": .22, "PokerSit": .022,
    }[name]
    loop = name in ("Idle", "Swim", "PokerSit") or name.startswith(("Walk", "Run"))
    envelope = 1.0 if loop else math.sin(math.pi * phase)**2
    wave = math.tau * phase
    for index, bone_name in enumerate(("hair_upper", "hair_lower")):
        bone = rig.pose.bones[bone_name]
        local = bone.bone.matrix_local.to_quaternion().inverted()
        delay = .48 * (index + 1)
        pitch = strength * envelope * math.sin(2 * wave - delay) * (.54 + .46 * index)
        sway = strength * envelope * math.sin(wave - delay) * (.34 + .40 * index)
        if name == "Idle":
            # Gentle continuous breeze, with the tips following the roots.
            pitch = strength * (.25 + .35 * math.sin(wave - delay) + .12 * math.sin(2 * wave - delay)) * (.45 + .55 * index)
            sway = strength * (.40 + .55 * math.sin(wave - delay)) * (.45 + .55 * index)
        bone.rotation_quaternion = Quaternion(local @ X, pitch) @ Quaternion(local @ Vector((0, 1, 0)), sway)


def spin_pose(rig, phase):
    # Gameplay supplies the full yaw turn. The clip supplies the weight shift,
    # stepping feet, arm extension and recovery without adding a second turn.
    sweep = smooth(.12, .38, phase) * (1 - smooth(.70, .97, phase))
    dip = math.sin(math.pi * phase) ** 2
    step = math.sin(math.tau * phase)
    pelvis = rig.pose.bones["pelvis"]
    pelvis.location = pelvis.bone.matrix_local.to_3x3().inverted() @ Vector((.025 * step * dip, 0, -.055 * dip))
    rotate(rig.pose.bones["spine"], X, .12 * dip)
    rotate(rig.pose.bones["chest"], Z, -.27 * sweep)
    for side, sign in (("L", 1), ("R", -1)):
        lift = max(0, sign * step) * dip
        rotate(rig.pose.bones[f"thigh_{side}"], X, -.36 * lift - .10 * dip)
        rotate(rig.pose.bones[f"shin_{side}"], X, .63 * lift + .12 * dip)
        rotate(rig.pose.bones[f"foot_{side}"], X, -.24 * lift)
        arm = rig.pose.bones[f"upperarm_{side}"]
        outward = math.copysign(.76 * sweep, arm.bone.head_local.x)
        rotate(arm, Vector((0, 1, 0)), outward)
        rotate(rig.pose.bones[f"forearm_{side}"], X, -.38 * sweep)


def poker_sit_pose(rig, phase):
    """Seat the existing rig with the right hand raised to read the cards."""
    pelvis = rig.pose.bones["pelvis"]
    thigh = rig.data.bones["thigh_L"]
    seat_drop = (thigh.head_local - thigh.tail_local).length * .96
    pelvis.location = pelvis.bone.matrix_local.to_3x3().inverted() @ Vector((0, 0, -seat_drop))
    breath = math.sin(math.tau * phase)
    rotate(rig.pose.bones["spine"], X, -.10 + .015 * breath)
    rotate(rig.pose.bones["head"], X, .12 + .025 * breath)
    for side in ("L", "R"):
        rotate(rig.pose.bones[f"thigh_{side}"], X, -1.49)
        rotate(rig.pose.bones[f"shin_{side}"], X, 1.52)
        rotate(rig.pose.bones[f"foot_{side}"], X, -.03)
    rotate(rig.pose.bones["upperarm_L"], X, -.26)
    rotate(rig.pose.bones["forearm_L"], X, -.68)
    rotate(rig.pose.bones["upperarm_R"], X, -.39)
    rotate(rig.pose.bones["forearm_R"], X, -1.29 + .035 * breath)


def make_clips(scene, rig, source):
    rig.animation_data_clear()
    action_data = rig.animation_data_create()
    gait_lengths = {"Walk": 52, "WalkDiagonal": 54, "Run": 40, "RunDiagonal": 42, "WalkAttack": 52, "RunAttack": 40}
    custom_lengths = {"SwordThrust": 43, "WalkSwordThrust": 43, "RunSwordThrust": 43, "Spin": 67, "Swim": 90, "PokerSit": 180, "SwordAttack": 47, "WalkSwordAttack": 47, "RunSwordAttack": 47, **{prefix+"SwordAttack"+str(i): (44 if i==2 else 52) for prefix in ("","Walk","Run") for i in (2,3)}}
    tracks = []
    for name in CLIPS:
        original = source.get(name)
        walking = name.startswith(("Walk", "Run"))
        length = custom_lengths.get(name) or gait_lengths.get(name)
        if name == "Idle":
            length = 8 * FPS
        elif length is None:
            length = round(2 * (original.frame_range[1] - original.frame_range[0]))
        action_data.action = bpy.data.actions.new("Ocean_" + name)
        action = action_data.action
        for sample in range(length + 1):
            phase = sample / length
            for bone in rig.pose.bones:
                bone.rotation_mode = "QUATERNION"
                bone.rotation_quaternion = (1, 0, 0, 0)
                bone.location = (0, 0, 0)
                bone.scale = (1, 1, 1)
            if walking:
                gait(rig, phase, name.startswith("Run"), name.endswith("Diagonal"))
            if name == "Swim":
                swim_pose(rig, phase)
            if "SwordThrust" in name:
                sword_thrust(rig, phase)
            elif "SwordAttack" in name:
                sword_slash(rig, phase, int(name[-1]) if name[-1] in "23" else 1)
            elif name.endswith("Attack"):
                side_punch(rig, phase)
            if name == "Spin":
                spin_pose(rig, phase)
            if name == "PokerSit":
                poker_sit_pose(rig, phase)
            if name == "Jump":
                # The movement component supplies the jump arc.
                jump_pose(rig, phase)
                rig.pose.bones["root"].location = (0, 0, 0)
                chest = rig.pose.bones["chest"]
                bounce = .025 * math.sin(math.pi * phase)**2 * math.sin(2 * math.tau * phase)
                local = chest.bone.matrix_local.to_quaternion().inverted()
                chest.rotation_quaternion = chest.rotation_quaternion @ Quaternion(local @ X, bounce)
            if name == "Idle":
                idle_pose(rig, phase)
            hair_pose(rig, ("Run" if name.startswith("Run") else "Walk") if walking and ("SwordAttack" in name or "SwordThrust" in name) else "Attack" if ("SwordAttack" in name or "SwordThrust" in name) else name.removesuffix("Attack") if walking else name, phase)
            for bone in rig.pose.bones:
                bone.keyframe_insert("rotation_quaternion", frame=sample + 1, group=bone.name)
                if bone.name in ("root", "pelvis"):
                    bone.keyframe_insert("location", frame=sample + 1, group=bone.name)
        # Blender 5 removed the legacy Action.fcurves accessor.
        if not hasattr(action, "fcurves"):
            curves = action.layers[0].strips[0].channelbag(action_data.action_slot).fcurves
        else:
            curves = action.fcurves
        for curve in curves:
            for key in curve.keyframe_points:
                key.interpolation = "LINEAR"
        tracks.append((name, action))
        action_data.action = None
        print("Baked", name, length + 1, "samples")
    for name, action in tracks:
        track = action_data.nla_tracks.new()
        track.name = "Ocean_" + name
        track.strips.new(track.name, 1, action)


def check_locomotion(scene, rig):
    """Verify the baked actions before exporting the in-place animation set."""
    data = rig.animation_data
    tracks = list(data.nla_tracks)
    mutes = [t.mute for t in tracks]
    try:
        for track in tracks:
            track.mute = True
        for clip in ("Idle", "Walk", "Run", "WalkDiagonal", "RunDiagonal"):
            data.action = data.nla_tracks["Ocean_" + clip].strips[0].action
            start, end = map(round, data.action.frame_range)
            first = previous = None
            slip = seam = max_step = 0.
            for frame in range(start, end + 1):
                scene.frame_set(frame)
                bones = rig.pose.bones
                sample = {b.name: b.matrix.copy() for b in bones}
                if not first:
                    first = sample
                if previous:
                    for key, matrix in sample.items():
                        a, b = previous[key].to_quaternion(), matrix.to_quaternion()
                        max_step = max(max_step, 2 * math.acos(min(1., abs(a.dot(b)))))
                previous = sample
                if (bones["root"].head - bones["root"].bone.head_local).length > .0001:
                    raise RuntimeError(clip + ": unexpected root translation")
                for side, offset in (("L", 0.), ("R", .5)):
                    ankle = bones["foot_" + side]
                    target = ankle.bone.head_local.copy()
                    if clip != "Idle":
                        running = clip.startswith("Run")
                        t = ((frame - start) / (end - start) + offset) % 1
                        distance, stance = STRIDE[running]
                        # Check the foot-flat portion independently of the IK solver.
                        if not .22 <= t / stance <= .62:
                            continue
                        target.y += distance * (t - stance / 2) + (.052 if running else 0.)
                        target.x -= math.copysign(.052 if running else .038, target.x)
                    slip = max(slip, (ankle.head - target).length)
            for key, matrix in first.items():
                seam = max(seam, max(abs(matrix[i][j] - previous[key][i][j]) for i in range(4) for j in range(4)))
            print("OCEAN_MOTION_CHECK", clip, "contact_mm", round(1000 * slip, 3),
                  "seam", round(seam, 6), "max_step_deg", round(math.degrees(max_step), 2), flush=True)
            if slip > .002 or seam > .0005 or max_step > math.radians(35):
                raise RuntimeError("Inspect contact, loop seam or joint motion in " + clip)
            data.action = None
    finally:
        data.action = None
        for track, mute in zip(tracks, mutes):
            track.mute = mute
        scene.frame_set(1)


def audit_arm_deformation(scene, body, rig, target_path):
    """Measure actual skinned edge stretching over locomotion and every attack."""
    import json
    from pathlib import Path
    data = rig.animation_data
    tracks = list(data.nla_tracks)
    old_mutes = [t.mute for t in tracks]
    rest = [v.co.copy() for v in body.data.vertices]
    edges = []
    for edge in body.data.edges:
        a,b = edge.vertices
        mid = (rest[a]+rest[b])*.5
        length = (rest[a]-rest[b]).length
        if .84 < mid.z < 1.55 and abs(mid.x) > .12 and length > .0005:
            edges.append((a,b,length))
    report = []
    try:
        for track in tracks:
            track.mute = True
        for track in tracks:
            if not (track.name.startswith(("Ocean_Walk", "Ocean_Run")) or "Attack" in track.name or "SwordThrust" in track.name or track.name == "Ocean_Jump"):
                continue
            data.action = track.strips[0].action
            start,end = data.action.frame_range
            for i in range(13):
                scene.frame_set(round(start+(end-start)*i/12))
                bpy.context.view_layer.update()
                obj = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
                mesh = obj.to_mesh()
                try:
                    for a,b,length in edges:
                        posed = (mesh.vertices[a].co-mesh.vertices[b].co).length
                        if posed > .025 and posed/length > 3:
                            report.append({"clip":track.name,"frame":scene.frame_current,
                                "edge":[a,b],"rest_length":length,"posed_length":posed,
                                "ratio":posed/length,"rest_midpoint":list((rest[a]+rest[b])*.5),
                                "weights":[[(body.vertex_groups[g.group].name,g.weight)
                                    for g in body.data.vertices[j].groups] for j in (a,b)]})
                finally:
                    obj.to_mesh_clear()
    finally:
        data.action = None
        for track,mute in zip(tracks,old_mutes):
            track.mute = mute
    report.sort(key=lambda item:item["posed_length"],reverse=True)
    Path(target_path).with_name("ArmDeformationAudit.json").write_text(json.dumps(
        {"flagged_samples":len(report),"worst_edges":report[:1000]},indent=2))
    print("ARM_DEFORMATION_AUDIT",len(report),"flagged edge samples",flush=True)


def export_arm_review(scene, body, rig, target_path):
    """Export evaluated mesh snapshots for direct inspection, without changing geometry."""
    from pathlib import Path
    import json
    data = rig.animation_data
    tracks = list(data.nla_tracks)
    mutes = [t.mute for t in tracks]
    folder = Path(target_path).parent / "ArmReview"
    folder.mkdir(exist_ok=True)
    try:
        for t in tracks:
            t.mute = True
        for t in tracks:
            if not (t.name in ("Ocean_Idle", "Ocean_Jump", "Ocean_Attack") or t.name.startswith(("Ocean_Walk", "Ocean_Run", "Ocean_SwordAttack", "Ocean_SwordThrust"))):
                continue
            data.action = t.strips[0].action
            start, end = data.action.frame_range
            for index, phase in enumerate((0., .25, .5, .75)):
                scene.frame_set(round(start + (end-start)*phase))
                bpy.context.view_layer.update()
                obj = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
                mesh = obj.to_mesh()
                try:
                    with (folder / (t.name + "_" + str(index) + ".obj")).open("w") as out:
                        for v in mesh.vertices:
                            out.write("v %.7f %.7f %.7f\n" % tuple(v.co))
                        for f in mesh.polygons:
                            out.write("f " + " ".join(str(i+1) for i in f.vertices) + "\n")
                finally:
                    obj.to_mesh_clear()
    finally:
        data.action = None
        for t, mute in zip(tracks, mutes):
            t.mute = mute
    print("ARM_REVIEW_EXPORTED", str(folder), flush=True)


def repair_audited_bridge_edges(scene, body, rig, target_path):
    """Remove only faces spanning measured extreme arm/torso deformation edges."""
    import json
    import bmesh
    from pathlib import Path
    report = json.loads(Path(target_path).with_name("ArmDeformationAudit.json").read_text())
    candidates = set()
    for item in report["worst_edges"]:
        if item["posed_length"] < .12 or item["ratio"] < 6:
            continue
        def region(weights):
            a=sum(w for n,w in weights if n.startswith(("upperarm_","forearm_","hand_")))
            t=sum(w for n,w in weights if n in ("spine","chest","pelvis","thigh_L","thigh_R"))
            return 1 if a>.65 else 2 if t>.65 else 0
        # Never sever the anatomical shoulder; only cut measured bridges well
        # below it, where hand/forearm and torso are not meant to share faces.
        x, _, z = item["rest_midpoint"]
        side = "L" if abs(x-rig.data.bones["forearm_L"].head_local.x) < abs(x-rig.data.bones["forearm_R"].head_local.x) else "R"
        if z < rig.data.bones["upperarm_"+side].head_local.z - .14 and {region(w) for w in item["weights"]} == {1,2}:
            candidates.add(tuple(sorted(item["edge"])))
    mesh=bmesh.new()
    mesh.from_mesh(body.data)
    faces={f for e in mesh.edges if tuple(sorted(v.index for v in e.verts)) in candidates for f in e.link_faces}
    count=len(faces)
    if faces:
        affected_edges={e for f in faces for e in f.edges}
        bmesh.ops.delete(mesh,geom=list(faces),context="FACES_ONLY")
        wire=[e for e in affected_edges if e.is_valid and e.is_wire]
        if wire: bmesh.ops.delete(mesh,geom=wire,context="EDGES")
        mesh.to_mesh(body.data)
        body.data.update()
    mesh.free()
    print("AUDITED_BRIDGE_FACE_REMOVAL",len(candidates),count,flush=True)


def close_local_repair_openings(body, rig):
    """Cap small closed boundary loops without reconnecting arm and torso."""
    import bmesh
    mesh = bmesh.new()
    mesh.from_mesh(body.data)
    deform = mesh.verts.layers.deform.active
    names = {g.index:g.name for g in body.vertex_groups}
    pending = {e for e in mesh.edges if e.is_boundary}
    repaired = 0
    while pending:
        seed = pending.pop()
        component = {seed}
        stack = [seed]
        while stack:
            edge = stack.pop()
            for v in edge.verts:
                for other in v.link_edges:
                    if other in pending:
                        pending.remove(other)
                        component.add(other)
                        stack.append(other)
        verts = {v for e in component for v in e.verts}
        if not 3 <= len(verts) <= 100:
            continue
        if any(sum(e in component for e in v.link_edges) != 2 for v in verts):
            continue
        center = sum((v.co for v in verts), Vector((0,0,0))) / len(verts)
        if not (.84 < center.z < 1.55 and abs(center.x) > .12):
            continue
        if max((v.co-center).length for v in verts) > .065:
            continue
        def region(v):
            arm = sum(w for i,w in v[deform].items() if names.get(i,"").startswith(("upperarm_","forearm_","hand_")))
            torso = sum(w for i,w in v[deform].items() if names.get(i,"") in ("spine","chest","pelvis","thigh_L","thigh_R"))
            return 1 if arm > .65 else 2 if torso > .65 else 0
        labels = {region(v) for v in verts}
        if labels != {1} and labels != {2}:
            continue
        adjacent = [f for e in component for f in e.link_faces]
        material = adjacent[0].material_index if adjacent else 0
        faces = bmesh.ops.holes_fill(mesh, edges=list(component), sides=0)["faces"]
        for f in faces:
            f.material_index = material
            f.smooth = True
        if faces:
            bmesh.ops.triangulate(mesh, faces=faces)
            repaired += 1
    bmesh.ops.recalc_face_normals(mesh, faces=list(mesh.faces))
    mesh.to_mesh(body.data)
    mesh.free()
    body.data.update()
    print("LOCAL_REPAIR_OPENINGS_CLOSED", repaired, flush=True)


def main():
    source_path, target_path = sys.argv[sys.argv.index("--") + 1:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=source_path)
    scene = bpy.context.scene
    body, = [o for o in bpy.data.objects if o.type == "MESH"]
    rig, = [o for o in bpy.data.objects if o.type == "ARMATURE"]
    originals = {(a.name.split("|")[-1][6:] if a.name.split("|")[-1].startswith("Ocean_") else a.name.split("|")[-1]): a for a in bpy.data.actions}
    for action in originals.values():
        action.use_fake_user = True
    required = {"root", "pelvis", "spine", "chest", "head", "thigh_L", "thigh_R", "shin_L", "shin_R", "foot_L", "foot_R", "upperarm_L", "upperarm_R", "forearm_L", "forearm_R"}
    missing = sorted(required - set(rig.data.bones.keys()))
    if missing:
        raise RuntimeError("Incompatible Ocean Serenity skeleton; missing bones: " + ", ".join(missing))
    missing_clips = sorted(({name for name in CLIPS if "SwordAttack" not in name and "SwordThrust" not in name} - {"Swim", "Spin", "WalkAttack", "RunAttack", "PokerSit"}) - set(originals))
    if missing_clips:
        raise RuntimeError("Input FBX missing required source clips: " + ", ".join(missing_clips))
    separate_hand_hip_geometry(body)
    clean_arm_fragments(body)
    repair_cross_weighted_arm_regions(body, rig)
    repair_stretched_boundary_weights(body, rig)
    add_hair_rig(body, rig)
    scene.render.fps = FPS
    make_clips(scene, rig, originals)
    check_locomotion(scene, rig)
    audit_arm_deformation(scene, body, rig, target_path)
    repair_audited_bridge_edges(scene, body, rig, target_path)
    close_local_repair_openings(body, rig)
    audit_arm_deformation(scene, body, rig, target_path)
    export_arm_review(scene, body, rig, target_path)
    scene.frame_set(1)
    bpy.ops.object.select_all(action="DESELECT")
    body.select_set(True)
    rig.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.export_scene.fbx(
        filepath=target_path, use_selection=True, add_leaf_bones=False,
        bake_anim=True, bake_anim_use_nla_strips=True, bake_anim_use_all_actions=False,
        bake_anim_step=1, bake_anim_simplify_factor=0,
        path_mode="COPY", embed_textures=True,
    )


if __name__ == "__main__":
    main()
