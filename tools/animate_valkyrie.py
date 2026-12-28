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
CAST_CLIPS = ("Cast", "CastAura", "CastLeap", "WalkCast", "RunCast")
CLIPS = ("Idle", "Walk", "Run", "WalkDiagonal", "RunDiagonal", "Jump", "Attack", "Spin", "Swim", "WalkAttack", "RunAttack", "SwordAttack", "WalkSwordAttack", "RunSwordAttack", "SwordAttack2", "SwordAttack3", "WalkSwordAttack2", "WalkSwordAttack3", "RunSwordAttack2", "RunSwordAttack3", "SwordThrust", "WalkSwordThrust", "RunSwordThrust", "PokerSit", "Sleep") + CAST_CLIPS


def smooth(a, b, value):
    t = min(1.0, max(0.0, (value - a) / (b - a)))
    return t * t * (3.0 - 2.0 * t)


def refine_character_finish(body, target_path):
    """Round inner wrists and bake the chest, bracer and palm finishes in bind space."""
    from pathlib import Path
    import numpy as np
    mesh = body.data
    node, = [n for n in mesh.materials[0].node_tree.nodes if n.type == 'TEX_IMAGE']
    source = node.image
    width, height = source.size
    if not mesh.uv_layers.active or min(width, height) < 1024:
        raise RuntimeError("Missing Ocean Serenity color atlas or UVs")
    colors = np.empty(width * height * 4, np.float32)
    source.pixels.foreach_get(colors)
    pixels = colors.reshape(height, width, 4)
    positions = np.empty((len(mesh.vertices), 3), np.float32)
    mesh.vertices.foreach_get("co", positions.ravel())
    # Use the repaired limb weights, excluding the adjacent skirt and hips.
    limbs = {g.index for g in body.vertex_groups if g.name.startswith(("hand_", "forearm_", "upperarm_"))}
    arm = np.array([sum(g.weight for g in v.groups if g.group in limbs) > .95 for v in mesh.vertices])
    # Soften the flat contact scars without welding fingers to the palm.
    # Keep the outer gauntlet, grip points and joint pivots in place.
    def ramp(t):
        a = np.clip(t,0,1)
        return a*a*(3-2*a)
    def profile(z):
        heights = [.90,.96,1.0,1.04,1.09,1.15,1.21,1.24,1.30,1.34]
        cx = np.interp(z, heights, [.258,.254,.253,.252,.241,.226,.212,.203,.190,.184])
        cy = np.interp(z, heights, [-.019,-.017,-.010,0,.010,.023,.033,.041,.05,.056])
        return cx,cy
    x,y,z = positions.T
    cx,cy = profile(z)
    lateral = y+.0155*np.sign(x)-cy
    inner = ramp((cx-abs(x)+.004)/.022)*arm
    palm = inner*ramp((z-.922)/.025)*ramp((1.035-z)/.035)
    forearm = inner*ramp((z-1.012)/.025)*ramp((1.315-z)/.054)
    edges = np.empty((len(mesh.edges),2),np.int32)
    mesh.edges.foreach_get("vertices",edges.ravel())
    a,b = np.concatenate((edges,edges[:,::-1])).T
    original = positions.copy()
    # Relax tight inward folds locally, including the base of the fingers.
    # Each iteration uses only connected neighbours on the same finger.
    import bmesh
    check = bmesh.new()
    check.from_mesh(mesh)
    crease = np.zeros(len(positions))
    for e in check.edges:
        if e.is_manifold and all(arm[v.index] for v in e.verts) and e.calc_face_angle()>1.45:
            for v in e.verts:
                crease[v.index] = 1.
    check.free()
    scar = crease * arm * ramp((1.30-z)/.06) * ramp((cx-abs(x)+.019)/.025)
    for _ in range(4):
        avg = np.zeros_like(positions)
        np.add.at(avg,a,positions[b])
        avg /= np.maximum(1,np.bincount(a,minlength=len(avg)))[:,None]
        positions += (.29*palm+.17*forearm+.29*scar)[:,None]*(avg-positions)
    pad = np.exp(-((lateral-.007)/.032)**2)
    positions[:,0] -= np.sign(x)*(.0048*palm*pad+.0028*forearm*np.exp(-(lateral/.035)**2))
    delta = positions-original
    positions[:] = original+delta*np.minimum(1.,.005/np.maximum(1e-8,np.linalg.norm(delta,axis=1)))[:,None]
    mesh.vertices.foreach_set("co",positions.ravel())
    mesh.update()
    # Keep authored normals elsewhere, but drop stale split normals on
    # the reconstructed surfaces and let Blender use their new geometry.
    if mesh.has_custom_normals:
        custom = [n.vector[:] for n in mesh.corner_normals]
        for loop in mesh.loops:
            k = loop.vertex_index
            if arm[k] and z[k]<1.30 and cx[k]-abs(x[k])>-.02:
                custom[loop.index] = (0.,0.,0.)
        mesh.normals_split_custom_set(custom)
    check = bmesh.new()
    check.from_mesh(mesh)
    if any(not e.is_manifold or not e.is_contiguous for e in check.edges):
        raise RuntimeError("Open or reversed edge in Ocean Serenity")
    check.free()
    print("OCEAN_INNER_ARM_VERTICES",int(np.count_nonzero(palm+forearm)),flush=True)
    uv = np.empty((len(mesh.loops), 2), np.float32)
    mesh.uv_layers.active.data.foreach_get("uv", uv.ravel())
    uv *= (width, height)
    mesh.calc_loop_triangles()
    # Some single triangles were mapped to unrelated patches of the atlas.
    # Only weld an orphan if all three vertices agree on a different local
    # island and the matching UV edges are proportional to the surface.
    from collections import Counter, defaultdict
    groups = defaultdict(Counter)
    chest = []
    for tri in mesh.loop_triangles:
        ids = list(tri.vertices)
        x,y,z = positions[ids].mean(axis=0)
        if (abs(x)<.175 and y<-.015 and 1.17<z<1.63) or (z<1.34 and arm[ids].all()):
            chest.append(tri)
            for k,l in zip(ids,tri.loops):
                groups[k][tuple(uv[l])] += 1
    repairs = 0
    for tri in chest:
        ids, loops = list(tri.vertices), list(tri.loops)
        dominant = [groups[k].most_common(1)[0] for k in ids]
        if any(n<2 or groups[k][tuple(uv[l])]!=1 for k,l,(_,n) in zip(ids,loops,dominant)):
            continue
        patch = np.array([v for v,n in dominant])
        lengths = np.linalg.norm(patch-np.roll(patch,1,axis=0),axis=1)
        spans = np.linalg.norm(positions[ids]-np.roll(positions[ids],1,axis=0),axis=1)
        if np.all(lengths < 2400*spans+1) and np.all(lengths > 200*spans):
            uv[loops] = patch
            for l,point in zip(loops,patch):
                mesh.uv_layers.active.data[l].uv = (float(point[0]/width),float(point[1]/height))
            repairs += 1
    print("OCEAN_CHEST_AND_ARM_UV_REPAIRS", repairs,flush=True)
    samples = []
    tiny = []
    covered = np.zeros((height,width),bool)
    for tri in mesh.loop_triangles:
        coords = positions[list(tri.vertices)]
        x, y, z = coords.mean(axis=0)
        is_arm = z<1.34 and arm[list(tri.vertices)].all()
        active = is_arm or (abs(x)<=.17 and y<=-.025 and 1.18<z<1.62)
        a, b, c = uv[list(tri.loops)].astype(float)
        ab, ac = b-a, c-a
        det = ab[0]*ac[1]-ab[1]*ac[0]
        if is_arm and abs(det)<3.:
            tiny.append((list(tri.loops),x,y,z))
        if abs(det) < 1e-6:
            continue
        lo = np.maximum(0, np.floor(np.minimum(np.minimum(a,b),c)).astype(int))
        hi = np.minimum((width,height), np.ceil(np.maximum(np.maximum(a,b),c)).astype(int))
        j, i = np.mgrid[lo[1]:hi[1],lo[0]:hi[0]]
        dx, dy = i+.5-a[0], j+.5-a[1]
        u = (dx*ac[1]-dy*ac[0])/det
        v = (dy*ab[0]-dx*ab[1])/det
        keep = (u>=0) & (v>=0) & (u+v<=1)
        if is_arm and abs(det)>=3. and not keep.any():
            tiny.append((list(tri.loops),x,y,z))
        covered[j[keep],i[keep]] = True
        if active and keep.any():
            xyz = coords[0]+u[keep,None]*(coords[1]-coords[0])+v[keep,None]*(coords[2]-coords[0])
            samples.append(np.column_stack((i[keep],j[keep],xyz,np.full(len(xyz),is_arm))))
    i,j,x,y,z,limb = np.concatenate(samples).T
    i,j = i.astype(int),j.astype(int)
    rgb = pixels[j,i,:3].copy()
    def mix(color,mask):
        rgb[:] += (color-rgb)*mask[:,None]
    ax = abs(x)
    front = (1-limb)*ramp((.144-ax)/.021)*ramp((-y-.052)/.05)
    # Blend away narrow dark paint scratches above the neckline. Protect
    # the necklace, hair and the outer straps with a tapered chest mask.
    skin = ramp((.091-ax)/.014)*ramp((ax-.017)/.012)*ramp((z-1.522)/.012)*ramp((1.571-z)/.018)*front
    smooth_color = np.median([pixels[(j+dj)%height,(i+di)%width,:3]
                              for di,dj in ((0,0),(4,0),(-4,0),(0,4),(0,-4),(3,-3),(-3,3),(3,3),(-3,-3))],axis=0)
    mix(smooth_color,skin*ramp((smooth_color[:,0]-rgb[:,0])/.035))
    # Use the same three-dimensional coordinates on either side of UV cuts.
    edge = np.interp(ax,[0,.012,.025,.045,.065,.087,.105,.134],
                     [1.447,1.467,1.487,1.504,1.515,1.523,1.526,1.51])
    depth = edge-z
    leather = front*ramp((depth+.002)/.004)*ramp((z-1.213)/.055)
    grain = np.sin(2110*x+521*y)*np.sin(1850*z-451*y)
    shine = np.clip(rgb.mean(axis=1),.001,.16)
    tone = (.018+.55*shine+.002*grain)[:,None]*np.array([.82,.88,1.])
    mix(tone,leather*.78)
    # Warm metal binding with a recessed seam and small spaced stitches.
    gold = (.65+2.8*shine+.06*grain)[:,None]*np.array([.35,.225,.112])
    def line(d,w):
        return ramp((w+.001-abs(d))/.002)
    mix([.009,.006,.004],leather*line(depth-.009,.008))
    mix(gold,leather*line(depth-.006,.003))
    mix(gold,leather*line(depth-.014,.0013)*ramp(.6+np.sin(552*(ax+.45*depth+.24*z))))
    panel = leather*ramp((1.427-z)/.022)
    mix([.01,.007,.005],panel*line(ax,.019)*.82)
    mix(gold,panel*line(ax-.019,.0016)*.68)
    loop = abs((z-1.25)%.029-.0145)
    mix([.12,.072,.046],panel*line(loop-ax*.88,.0016)*ramp((.017-ax)/.003))
    mix(gold,panel*line(np.hypot(ax-.015,loop-.013),.003))
    # Continuous bracer lining, recessed leather seams and narrow cuff bands.
    # Boundaries follow the tilted axis of each wrist rather than horizontal UV rows.
    cx,cy = profile(z)
    across = y+.0155*np.sign(x)-cy
    inward = cx-ax
    lining = limb*ramp((inward+.016)/.032)
    level = z-.28*(ax-cx)+.20*across
    wrist = level-1.042
    elbow = 1.217-level
    hide = lining*ramp((wrist+.002)/.004)*ramp((elbow+.003)/.006)
    shine = .091+.011*grain+.018*np.cos(95*across)+.003*np.sin(450*level+52*across)
    mix(shine[:,None]*np.array([.93,.84,.79]),hide*.83)
    mix([.009,.006,.005],hide*line(abs(across)-.024,.002))
    cuff = np.minimum(wrist,elbow)
    mix([.145,.115,.089],hide*line(cuff-.009,.008))
    mix(gold,hide*line(cuff-.005,.002))
    mix([.105,.067,.037],hide*line(cuff-.016,.0016))
    # Preserve the nails and the crease between the palm and thumb.
    palm_color = np.median(rgb[(lining>.9)&(z>.945)&(z<.979)],axis=0)
    if not np.isfinite(palm_color).all():
        raise RuntimeError("No matching palm color samples")
    skin = lining*ramp(-wrist/.005)*ramp((z-.878)/.04)
    fold = np.exp(-((across+.016+.35*(z-.96))/.005)**2)*ramp((z-.93)/.02)
    tone = .99+.05*np.cos(90*across)-.13*fold+.018*grain
    mix(tone[:,None]*palm_color,skin*.72)
    mix(palm_color,lining*ramp(-elbow/.01)*ramp((1.325-z)/.06)*.64)
    # Remove isolated dark fragments copied from the skirt onto the fingers
    # and pale skin flecks left inside the wrist guards.
    fingers = (limb>0)&(z<1.025)&(inward>-.014)
    rgb[fingers & (rgb[:,0]<.32)] = palm_color*.78
    guard = (limb>0)&(wrist>.018)&(elbow>.018)&(inward>-.015)
    rgb[guard & (rgb[:,0]>.4)] = [.115,.094,.080]
    pixels[j,i,:3] = rgb
    # Extend colors only into unused texels so mobile filtering cannot
    # reveal the previous seams or overwrite other clothing islands.
    fringe = lining>.01
    sy,sx = j[fringe],i[fringe]
    for _ in range(3):
        ys,xs = [],[]
        for dy,dx in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
            y1,x1 = (sy+dy)%height,(sx+dx)%width
            valid = ~covered[y1,x1]
            y1,x1 = y1[valid],x1[valid]
            pixels[y1,x1,:3] = pixels[sy[valid],sx[valid],:3]
            covered[y1,x1] = True
            ys.append(y1)
            xs.append(x1)
        sy,sx = np.concatenate(ys),np.concatenate(xs)
    # Subpixel UV slivers cannot carry a stable color through mipmaps.
    # Give those triangles a padded swatch in the unused lower atlas margin.
    if not covered[:12,:32].any():
        pixels[:12,:16,:3] = palm_color*.90
        pixels[:12,16:32,:3] = [.108,.092,.082]
        for loops,tx,ty,tz in tiny:
            center,offset = profile(tz)
            depth = center-abs(tx)
            h = tz+.28*depth+.2*(ty+.0155*np.sign(tx)-offset)
            if depth<-.018 or h>1.20 or 1.021<h<1.059:
                continue
            col = 8 if h<1.021 else 24
            for loop,dx,dy in zip(loops,(-2,2,0),(-2,-2,2)):
                mesh.uv_layers.active.data[loop].uv = ((col+dx)/width,(6+dy)/height)
    if np.count_nonzero(leather>.5)<1000:
        raise RuntimeError("Unexpected Ocean Serenity chest UV coverage")
    # A distinct packed file keeps the original FBX and its texture unchanged.
    image = source.copy()
    image.name = "OceanSerenity_Armor"
    image.filepath_raw = str(Path(target_path).resolve().with_name("OceanSerenity_Armor.png"))
    image.file_format = 'PNG'
    image.pixels.foreach_set(colors)
    image.update()
    image.save()
    image.pack()
    node.image = image
    print("OCEAN_BODICE_BAKED", width,height,int((leather>.5).sum()),flush=True)


def repair_arm_binding(body, rig):
    """Keep the approved FBX surface intact and fix the skinning at arm contacts.

    Hand weights also occur on the skirt, and some inner arm faces are bound
    entirely to the torso. The bind pose already has two separate arms below
    the armpits. Identify them by connectivity, never by the erroneous weights.
    """
    from collections import defaultdict
    verts = body.data.vertices
    groups = {g.name: g.index for g in body.vertex_groups}
    limbs = {i for name, i in groups.items() if name.startswith(("upperarm_", "forearm_", "hand_"))}
    limit = 1.395  # metre-scale Ocean Serenity bind pose, below either armpit
    adjacent = defaultdict(list)
    for edge in body.data.edges:
        a, b = edge.vertices
        if max(verts[a].co.z, verts[b].co.z) < 1.62:
            adjacent[a].append(b)
            adjacent[b].append(a)

    arms = {}
    for side, sign in (("L", -1), ("R", 1)):
        wrist = rig.data.bones["hand_"+side].head_local
        seed = min((v for v in verts if sign*v.co.x > .22), key=lambda v: (v.co-wrist).length_squared)
        todo = [seed.index]
        found = set()
        while todo:
            j = todo.pop()
            if j not in found:
                found.add(j)
                todo.extend(k for k in adjacent[j] if verts[k].co.z < limit)
        if len(found) < 500 or any(sign*verts[j].co.x < .10 or verts[j].co.z < .80 for j in found):
            raise RuntimeError(f"Could not isolate the {side} arm below the armpit")
        arms.update(dict.fromkeys(found, side))
        print("ARM_SURFACE", side, len(found), "connected vertices", flush=True)

    def blend(a, b, u):
        return {i: (1-u)*a.get(i, 0) + u*b.get(i, 0) for i in a.keys() | b.keys()}

    def normalized(weights):
        total = sum(weights.values())
        return {i: w/total for i, w in weights.items() if w > 0}

    updated = {}
    for v in verts:
        x, y, z = v.co
        if not (.78 < z < 1.60):
            continue
        side = arms.get(v.index)
        old = {g.group: g.weight for g in v.groups}
        if not side and not limbs.intersection(old) and abs(x) < .068:
            continue
        suffix = side or ("L" if x < 0 else "R")
        upper = groups["upperarm_"+suffix]
        core = normalized({i: w for i, w in old.items() if i not in limbs})
        if side:
            # Preserve a rigid palm and let the wrist and elbow bend through
            # short smooth transition zones on both sides of each joint.
            elbow = rig.data.bones["forearm_"+side].head_local.z
            wrist = rig.data.bones["hand_"+side].head_local.z
            fore = smooth(wrist-.075, wrist+.075, z)
            up = smooth(elbow-.095, elbow+.095, z)
            weights = {groups["hand_"+side]: 1-fore, groups["forearm_"+side]: fore*(1-up), upper: up}
        else:
            weights = core
            if abs(x) > .068 and .785 < z < 1.18:
                # Rebind the contact area of the skirt. Former hand vertices
                # can have no remaining hip weight after removing arm weights.
                leg = 1-smooth(.875, 1.145, z)
                spine = smooth(.99, 1.20, z) * .79
                hip = {groups["thigh_"+suffix]: leg, groups["spine"]: spine*(1-leg),
                       groups["pelvis"]: (1-spine)*(1-leg)}
                influence = smooth(.068, .133, abs(x)) * smooth(.785, .86, z) * (1-smooth(1.12, 1.18, z))
                weights = blend(core, hip, influence) if core else hip

        if z > 1.35:
            # Ease the armpit into the chest and clavicle while leaving the
            # bodice and front braids free of the upper arm rotation.
            shoulder = smooth(.097, .173, abs(x)) * smooth(-.055, -.003, y)
            shoulder *= (1-smooth(.106, .145, y)) * (1-.60*smooth(1.465, 1.57, z))
            c = smooth(1.35, 1.54, z)
            base = {groups["chest"]: 1-c, groups["clavicle_"+suffix]: c}
            if not side and core and sum(old.get(i, 0) for i in limbs) < .5:
                base = core
            target = blend(base, {upper: 1.}, shoulder)
            weights = blend(weights, target, smooth(1.35, limit, z))
            weights = blend(weights, old, smooth(1.55, 1.60, z))

        weights = normalized({i: w for i, w in weights.items() if w > 1e-5})
        if not weights:
            raise RuntimeError(f"Unweighted vertex {v.index} at {tuple(v.co)}")
        updated[v.index] = weights

    # Smooth only the shoulder transition across neighbouring skin vertices.
    # The inverse edge lengths keep a long triangle from pulling a braid
    # or an armpit vertex across its neighbour.
    stencil = {}
    for j in updated:
        x, y, z = verts[j].co
        if 1.365 < z < 1.56 and .09 < abs(x) < .204 and -.072 < y < .135:
            nearby = {k: 1/max(.003, (verts[k].co-verts[j].co).length)
                      for k in adjacent[j] if k in updated}
            if nearby:
                stencil[j] = normalized(nearby)
    for _ in range(6):
        changes = {}
        for j, neighbours in stencil.items():
            mean = defaultdict(float)
            for k, influence in neighbours.items():
                for i, w in updated[k].items():
                    mean[i] += influence*w
            changes[j] = blend(updated[j], mean, .58)
        updated.update(changes)

    changed = 0
    for j, weights in updated.items():
        v = verts[j]
        old = {g.group: g.weight for g in v.groups}
        strongest = sorted(weights.items(), key=lambda pair: -pair[1])[:4]
        weights = normalized({i: w for i, w in strongest if w > 1e-5})
        if weights.keys() == old.keys() and all(abs(weights[i]-old[i]) < 1e-6 for i in old):
            continue
        for i in old.keys() - weights.keys():
            body.vertex_groups[i].remove([v.index])
        for i, w in weights.items():
            body.vertex_groups[i].add([v.index], w, "REPLACE")
        changed += 1
    print("ARM_BINDING_REPAIRED", changed, "vertices", flush=True)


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
STRIDE = {False: (1.14, .60), True: (3.48, .225)}


def orient(bone, rotation):
    """Apply an armature-axis delta in parent space, regardless of bone roll."""
    basis = bone.bone.matrix_local.to_quaternion()
    bone.rotation_quaternion = basis.inverted() @ rotation @ basis


def two_bone_leg(thigh, shin, foot, hip, target, pelvis_rotation, pitch, toe_out=0.):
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
    ankle = shin_rot.inverted() @ Quaternion(X, pitch)
    orient(foot, ankle @ Quaternion(Z, toe_out) if toe_out else ankle)


def foot_path(t, running):
    distance, stance = STRIDE[running]
    # Heel strike, flat mid-stance and push off the front of the boot.
    heel, toe = (-.12, .39) if running else (-.14, .36)
    if t <= stance:
        u = t / stance
        travel = distance * (t - .5 * stance)
        flat_start, flat_end = (.18, .68) if running else (.22, .62)
        pitch = heel * (1 - smooth(0, flat_start, u)) + toe * smooth(flat_end, 1, u)
        lift = 0.
    else:
        u = (t - stance) / (1 - stance)
        # Both end tangents match the planted foot's speed, including at wrap.
        travel = distance * (stance * (.5 - smooth(0, 1, u)) +
                             (1 - stance) * u * (u - 1) * (2*u - 1) / (1. + (6. if running else 1.) * u * (1 - u)))
        curl = .18 if running else .12
        pitch = toe + curl * smooth(0, .22, u)
        pitch += (heel - toe - curl) * smooth(.22, .91, u)
        lift = (.234 if running else .074) * math.sin(math.pi*u)**2
        lift *= 1. + (.12 if running else .16) * math.sin(math.tau*u)
    # Asymmetric contact: short reach ahead, longer drive behind.
    if running:
        travel += .052
        if t > stance:
            # Gather the trailing boot and clear the ground on the forward
            # reach, so the longer swing never pulls the pelvis down in flight.
            lift += .088 * smooth(0, .09, u) * (1 - smooth(.09, .43, u))
            lift += .079 * smooth(.62, .855, u) * (1 - smooth(.91, 1, u))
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
    bob = (-.069 - .032 * math.cos(2 * (wave - math.pi * STRIDE[True][1])) if running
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


# Each curve sweeps a continuous arc through the wrist instead of punching.
# Seconds, upper elevation/fan, forearm elevation/fan, wrist lift, palm roll.
# Elevation starts at the hanging arm, and fan angles open away from the chest.
_CAST_SHAPES = {
    "Cast": (
        (0.,  11, 88,  16, 53,   2,   0),
        (.11, 48, 76,  73, 36,  14,  30),
        (.21, 44, 15, 142,-53, -13,  57),
        (.25, 42,  4, 134,-36, -22,  71),
        (.36, 94,  2, 101, -3,  50,  76),
        (.43, 91,  6, 104,  6,  43,  65),
        (.57, 70, 29, 103, 11,  10,  36),
        (.72, 50, 64,  53, 55, -10,  18),
        (.90, 11, 88,  16, 53,   2,   0)),
    "Offhand": (
        (0.,  11, 88,  16, 53,  2,   0),
        (.11, 37, 52, 101, 18, 18,  30),
        (.21, 34, 13,  94,-31,  4,  53),
        (.27, 50, 26, 104,-31, 13,  43),
        (.36, 71, 86,  82, 47, 20,  17),
        (.48, 66, 97,  71, 62, 21,   8),
        (.67, 41, 87,  58, 33, -5, -22),
        (.90, 11, 88,  16, 53,  2,   0)),
    "CastAura": (
        (0.,  11, 88,  16, 53,   2,   0),
        (.12, 33, 40,  84,-12,  10,  48),
        (.20, 46,  8, 131,-16,  -6,  67),
        (.27, 66,  6, 145, -2,  22,  78),
        (.36, 98, 65, 124, 54,  24,  82),
        (.46,100, 86, 111, 82,  16,  66),
        (.61, 72, 92,  90, 75,  24,  37),
        (.75, 38, 68,  61, 32, -16,   7),
        (.90, 11, 88,  16, 53,   2,   0)),
    "CastLeap": (
        (0.,  11, 88,  16, 53,   2,   0),
        (.12, 39,101,  34, 54, -11,  11),
        (.21, 49, 57,  87,  3, -20,  39),
        (.29,105, 34, 149,  0,  -4,  49),
        (.36,144, 33, 167, 14,  13,  33),
        (.44,139, 43, 165, 26,  23,  11),
        (.55,110, 72, 114, 64,  34,  16),
        (.68, 56, 96,  61, 47,  10,  15),
        (.78, 39, 61,  57, 23,  -7,   7),
        (.90, 11, 88,  16, 53,   2,   0)),
}


def pose_curve(keys, seconds):
    """Cubic Hermite interpolation preserves velocity at the flourish keys."""
    i = next(i for i in range(1, len(keys)) if keys[i][0] >= seconds)
    a, b = keys[i-1], keys[i]
    prev, after = keys[max(0, i-2)], keys[min(i+1, len(keys)-1)]
    dt = b[0] - a[0]
    u = (seconds - a[0]) / dt
    def channel(k):
        m0 = (b[k] - prev[k]) * dt / (b[0] - prev[0]) if i > 1 else 0.
        m1 = (after[k] - a[k]) * dt / (after[0] - a[0]) if i+1 < len(keys) else 0.
        return (a[k] + (b[k]-a[k])*u*u*(3.-2.*u) +
                u*(1.-u)*((1.-u)*m0-u*m1))
    return (channel(k) for k in range(1, len(a)))


def arm_curve(keys, seconds):
    return map(math.radians, pose_curve(keys, seconds))


def arm_pose(bones, side, angles, weight):
    upper, fore, hand = (bones[part+"_"+side] for part in ("upperarm", "forearm", "hand"))
    sign = math.copysign(1., upper.bone.head_local.x)
    pitch, spread, rise, fan, lift, twist = angles
    # Orient both links in chest space, carrying the elbow's bend plane
    # through the overhead arc. Split the palm turn between elbow and wrist.
    swing = Quaternion(Z, sign*spread)
    wrist = Quaternion(Z, sign*fan)
    stem = (fore.bone.head_local-upper.bone.head_local).normalized()
    lower = (hand.bone.head_local-fore.bone.head_local).normalized()
    shoulder = swing @ Quaternion(X, -pitch) @ swing.inverted() @ stem.rotation_difference(-Z)
    direction = wrist @ Quaternion(X, -rise) @ -Z
    elbow = (shoulder @ lower).rotation_difference(direction) @ shoulder
    palm = Quaternion(wrist @ X, -lift) @ Quaternion(direction, sign*twist) @ elbow
    elbow = Quaternion(direction, sign*twist*.55) @ elbow
    clavicle = Quaternion(Y, -sign*.37*smooth(.83, 2.63, pitch))
    for bone, delta in ((bones["clavicle_"+side], clavicle), (upper, clavicle.inverted() @ shoulder),
                        (fore, shoulder.inverted() @ elbow), (hand, elbow.inverted() @ palm)):
        source = bone.rotation_quaternion.copy()
        orient(bone, delta)
        bone.rotation_quaternion = source.slerp(bone.rotation_quaternion, weight)


def cast_pose(rig, name, phase, walking):
    """Root stays on the capsule. The great spell lifts the body at the pelvis."""
    bones = rig.pose.bones
    t = .9 * phase
    weight = smooth(0., .10, t) * (1. - smooth(.71, .90, t))
    draw = smooth(0., .19, t) * (1. - smooth(.20, .34, t))
    fire = smooth(.22, .36, t) * (1. - smooth(.44, .68, t))
    if not walking:
        idle_pose(rig, 0.)
        if name == "CastLeap":
            # Ballistic centre of mass over .41 s. Ease from the takeoff
            # crouch into flight and catch both heels with flexed knees.
            lift = max(0., 4.905 * (t-.215) * (.625-t))
            crouch = smooth(.01, .135, t) * (1. - smooth(.135, .215, t))
            land = smooth(.625, .697, t) * (1. - smooth(.697, .885, t))
            settle = crouch*.118 + land*.109
            # Match the pelvis velocity to the outgoing and incoming parabola.
            v = 4.905 * (.625-.215)
            push = min(1., max(0., (t-.135)/.08))
            catch = min(1., max(0., (t-.625)/.072))
            dip = settle + v * (.08*push**2*(1.-push) + .072*catch*(1.-catch)**2)
            support_pose(rig, Vector((0., .59*settle, -.01-dip)), 0., 0.)
            pelvis = bones["pelvis"]
            pelvis.location += pelvis.bone.matrix_local.to_3x3().inverted() @ (Z*lift)
            tuck = smooth(.215, .367, t) * (1. - smooth(.435, .625, t))
            for side, sign in (("L", -1.), ("R", 1.)):
                for limb, angle in (("thigh", -.42+.31*sign), ("shin", .95-.22*sign), ("foot", -.19)):
                    part = bones[limb+"_"+side]
                    planted = part.rotation_quaternion.copy()
                    rotate(part, X, angle)
                    part.rotation_quaternion = planted.slerp(part.rotation_quaternion, tuck)
            lean = 2.2*dip - .078*fire
            rotate(bones["spine"], X, .025+lean)
            rotate(bones["chest"], X, -.036*fire)
            rotate(bones["head"], X, -.80*lean-.34*fire)
        elif name == "CastAura":
            support_pose(rig, Vector((0., .015*draw, -.01-.054*draw)), 0., 0.)
            rotate(bones["spine"], X, .022+.12*draw-.09*fire)
            rotate(bones["chest"], X, .049*draw-.069*fire)
            rotate(bones["head"], X, -.082*draw+.052*fire)
        else:
            support_pose(rig, Vector((.041*draw-.039*fire, .054*draw-.058*fire,
                                     -.01-.074*draw-.023*fire)), .084*draw-.081*fire, 0.)
            orient(bones["spine"], Quaternion(Z, .09*draw-.081*fire) @ Quaternion(X, .02+.083*fire))
            rotate(bones["chest"], Z, .19*draw-.22*fire)
            rotate(bones["head"], Z, -.30*draw+.31*fire)
    for side in ("L", "R"):
        shape = "Offhand" if name == "Cast" and side == "L" else name
        arm_pose(bones, side, arm_curve(_CAST_SHAPES[shape], t), weight)


# Skill clips in CryptSkills::Id order. Both arms use the same signed
# chest-space convention as the playable spells (degrees, mirrored by side).
# Upper-arm elevation/fan, forearm elevation/fan, wrist lift and palm roll.
_SKILL_ARMS = {
    "rest": (11, 88, 16, 53, 2, 0),
    "low": (22, 45, 62, 8, -4, 12),
    "brace": (30, 24, 105, -30, 0, 22),
    "guard": (44, 9, 151, -17, 0, 12),
    "chamber": (25, 115, 86, 10, 0, 20),
    "punch": (92, 7, 100, 12, 0, 22),
    "cut": (83, 5, 79, -19, -9, 32),
    "backhand": (76, 49, 94, 31, 6, 30),
    "cock": (80, 53, 146, 15, 6, 10),
    "chop": (122, 25, 156, -15, -8, 9),
    "haft": (106, 9, 142, -32, 8, 12),
    "hammer": (63, 6, 71, -10, -13, 14),
    "lowcut": (41, 0, 62, -22, -10, 26),
    "jab": (87, 14, 94, 13, 0, 18),
    "thrust": (85, 23, 90, 17, 1, 22),
    "highcut": (107, 17, 115, -12, 6, 30),
    "wheel": (89, 96, 97, 88, 0, 54),
    "fan": (72, 75, 79, 70, -8, 39),
    "counter": (47, 119, 49, 94, 0, 16),
    "parry": (57, 18, 132, -45, 14, 31),
    "bow": (90, 33, 91, 34, 0, 11),
    "bowup": (108, 35, 110, 36, 1, 11),
    "nock": (54, 20, 100, -46, 0, 5),
    "anchor": (79, 110, 111, -30, 1, 10),
    "loose": (87, 124, 112, -8, -8, 25),
    "quiver": (112, 76, 160, -33, 8, 11),
    "check": (38, 9, 96, -18, 9, 45),
    "cup": (44, 16, 112, -27, 22, 71),
    "heart": (26, 32, 123, -54, 6, 35),
    "fire": (91, 6, 104, 4, 44, 72),
    "cloud": (141, 38, 162, 23, 13, 44),
    "split": (101, 44, 116, 39, 26, 52),
    "beam": (102, 21, 107, 17, 35, 70),
    "ward": (68, 21, 114, -6, 43, 60),
    "shelter": (104, 14, 151, -31, 22, 47),
    "draw": (66, 55, 88, 12, 14, 57),
    "absorb": (37, 24, 127, -26, 9, 70),
    "wind": (97, 86, 116, 50, -50, -65),
    "slash": (86, 16, 82, 0, -50, -44),
    "cross": (72, -12, 74, -28, -56, 18),
    "block": (57, 18, 132, -45, -49, -16),
    "deflect": (62, 36, 114, 24, -52, -28),
    "point": (89, 9, 90, 9, -52, -28),
    "rise": (99, 21, 110, -7, -58, -44),
    "recoil": (91, 62, 115, 16, -49, -65),
    "spread": (94, 27, 97, 21, -3, 41),
    "sight": (88, 32, 92, 30, 0, 7),
    "sky": (124, 38, 132, 32, -4, 5),
    "drawstring": (71, 99, 115, -67, 1, 7),
    "release": (84, 117, 111, -47, -3, 19),
    "highdraw": (58, 108, 129, -52, 4, 13),
}

# Gather, release, follow-through and recovery (right / left hand).
# Last four columns drive torso turn and lean in degrees, then lateral
# weight shift and knee compression in cm. The root never turns or moves.
_SKILL_BEATS = {
    "Fists":     ("chamber guard", "punch guard", "guard punch", "guard guard", -16, 9, -4, 5),
    "Sword":     ("cock brace", "cut counter", "lowcut fan", "low brace", -28, 7, -5, 6),
    "Axe":       ("chop haft", "hammer lowcut", "lowcut low", "brace low", -8, 18, -3, 12),
    "Spear":     ("chamber nock", "jab thrust", "jab brace", "chamber low", -10, 6, -2, 5),
    "Thrust":    ("chamber brace", "thrust counter", "jab fan", "guard low", -23, 16, -8, 10),
    "Combo":     ("lowcut brace", "backhand guard", "cock brace", "cut fan", 24, 9, 6, 5),
    "Whirlwind": ("parry low", "wheel wheel", "fan wheel", "lowcut brace", -44, 3, -4, 7),
    "Sweep":     ("cock guard", "fan counter", "cut fan", "lowcut low", -35, 12, -7, 11),
    "Balance":   ("brace brace", "counter fan", "wheel fan", "fan low", 12, 2, 11, 8),
    "Technique": ("low guard", "parry brace", "guard backhand", "brace guard", 14, 5, 5, 4),
    "Critical":  ("lowcut guard", "highcut counter", "cock low", "guard low", -19, -3, -1, 3),
    "Execute":   ("chop fan", "lowcut counter", "hammer low", "low brace", -25, 23, -5, 15),
    "Bow":       ("nock low", "anchor bow", "loose bow", "low low", 31, 1, -3, 3),
    "Aim":       ("guard check", "anchor bow", "anchor bow", "loose bow", 37, 5, -5, 6),
    "Range":     ("nock bow", "anchor bowup", "loose bowup", "brace bow", 33, -7, -2, 4),
    "Draw":      ("quiver low", "loose bow", "nock check", "anchor bow", 29, 4, -4, 7),
    "Quiver":    ("quiver brace", "check low", "nock check", "quiver low", 9, 8, 3, 3),
    "Breath":    ("cup low", "anchor bow", "anchor bow", "brace low", 24, -3, 0, 1),
    "Fire":      ("cup brace", "fire fan", "beam draw", "low fan", -11, 9, -4, 6),
    "Storm":     ("draw draw", "cloud cloud", "split split", "fan fan", 0, -8, 0, 2),
    "Chain":     ("cup ward", "split split", "fire wheel", "fan fire", 5, 4, 3, 5),
    "Reach":     ("heart draw", "beam counter", "beam fan", "ward low", -21, 10, -6, 8),
    "Focus":     ("fan fan", "cup cup", "absorb absorb", "check check", 0, 6, 0, 3),
    "Haste":     ("draw cup", "cloud fire", "fire cloud", "cup draw", 12, 1, 4, 4),
    "Armor":     ("low low", "parry guard", "guard parry", "brace brace", 8, 10, 2, 10),
    "Dodge":     ("guard low", "guard counter", "brace fan", "guard brace", 25, 13, 16, 14),
    "FlameWard": ("absorb absorb", "ward ward", "draw draw", "cup cup", 0, 8, 0, 9),
    "StormWard": ("brace guard", "shelter ward", "cloud shelter", "fan guard", -9, -6, -4, 7),
    "Recovery":  ("low low", "heart cup", "absorb heart", "draw draw", -4, -2, 0, 2),
    "Siphon":    ("fan brace", "fire draw", "absorb cup", "heart low", -14, 13, -5, 8),
}

# The six weapon actions have their own timing. Frame, right hand, left hand,
# yaw and lean (degrees), sideways shift and knee compression (centimetres).
# The blade crosses the centre line or the string releases at frame 27.
_WEAPON_BEATS = {
    "Cleave": (
        (15, "wind", "brace", 31, 1, 5, 8),
        (27, "slash", "counter", -26, 9, -4, 10),
        (36, "cross", "fan", -48, 13, -9, 12),
        (54, "lowcut", "low", -15, 5, -2, 5)),
    "Riposte": (
        (11, "block", "guard", 9, -3, 3, 5),
        (18, "deflect", "brace", 19, -6, 4, 8),
        (27, "point", "counter", -26, 15, -5, 10),
        (34, "point", "counter", -28, 13, -6, 9),
        (51, "block", "low", 6, 2, 2, 4)),
    "Flurry": (
        (16, "recoil", "brace", 14, 2, 3, 5),
        (27, "slash", "low", -24, 7, -3, 7),
        (33, "cross", "brace", -32, 9, -4, 8),
        (39, "rise", "guard", -17, 4, 0, 5),
        (45, "recoil", "low", 7, 2, 2, 4),
        (51, "point", "fan", -25, 14, -5, 10),
        (59, "hammer", "fan", -19, 10, -3, 6),
        (70, "low", "low", -6, 3, -1, 3)),
    "SplitShot": (
        (12, "nock", "check", 14, 5, 1, 6),
        (23, "drawstring", "bow", 28, 4, -3, 7),
        (27, "drawstring", "spread", 32, 4, -4, 7),
        (35, "loose", "spread", 39, 2, -5, 6),
        (53, "chamber", "fan", 18, 2, -3, 4)),
    "PiercingShot": (
        (10, "nock", "low", 14, 9, -2, 7),
        (21, "drawstring", "sight", 41, 7, -5, 10),
        (27, "drawstring", "sight", 43, 7, -6, 10),
        (33, "release", "sight", 45, 4, -5, 8),
        (46, "loose", "sight", 42, 5, -4, 7),
        (63, "low", "check", 17, 3, -1, 3)),
    "ArrowRain": (
        (12, "nock", "bow", 16, 6, 0, 7),
        (22, "highdraw", "bowup", 32, -5, -2, 4),
        (27, "highdraw", "sky", 36, -12, -3, 2),
        (35, "release", "sky", 40, -14, -3, 2),
        (49, "loose", "bowup", 31, -8, -2, 4),
        (64, "low", "bow", 14, 2, 0, 3)),
}

# Pelvis turn, shoulder dip, spine curl, chin tuck, left/right hip, knee
# and ankle rotations in degrees. Blender local forward is -Y.
_MOBILITY = {
    "Slide": (
        (0,   0,  0,   1,   0,    0,   0,   0,    0,   0,   0),
        (9,   7,  3,  11,  -9,  -32,  40, -15,  -28,  47, -26),
        (17, -8,  7,   2,  11,  -68,  44,   0,  -83, 107, -15),
        (27,-25,  9,  -7,  29,  -60,  20,  10, -118, 152, -10),
        (45,-27, 11, -12,  34,  -57,  18,   8, -118, 153, -12),
        (58,-24,  8,   6,  25,  -61,  20,   9, -118, 152, -10),
        (67,-15,  5,  34,   8,  -87,  50,  10, -115, 143, -14),
        (75,  8,  3,  32, -19,  -98, 101, -11, -106, 130, -28),
        (84, 10,  1,  10, -13,  -38,  43, -15,  -39,  54, -25),
        (90,  0,  0,   1,   0,    0,   0,   0,    0,   0,   0),
    ),
    "Roll": (
        (0,    0,   0,  1,  0,    0,   0,   0,    0,   0,   0),
        (9,   12,   3, 13,-14,  -43,  46, -15,  -36,  54, -30),
        (17,  23,   8, 29,-15,  -93, 103, -32,  -84, 114, -47),
        (25,  43,  15, 44, 27, -117, 121, -31,  -95,  99, -23),
        (32,  74,  21, 66, 68, -116, 135, -16,  -92,  93,  -8),
        (42, 144,  14, 72, 74, -115, 138, -17, -110, 123, -11),
        (52, 228,   3, 58, 59, -109, 135, -18, -115, 124, -10),
        (61, 300,  -6, 43, 22,  -90, 120, -17,  -80, 137, -27),
        (69, 345,  -5, 49,  5,  -91, 114,  -8, -101, 139, -24),
        (77, 370,  -3, 33,-15,  -85,  92, -17,  -99, 114, -25),
        (84, 368,  -1, 13,-14,  -38,  44, -14,  -46,  60, -22),
        (90, 360,   0,  1,  0,    0,   0,   0,    0,   0,   0),
    ),
}

_MOBILITY_ARMS = {
    "Slide": (
        (0, *_SKILL_ARMS["rest"]),
        (10, 45, 35, 95, 10, 0, 14),
        (24, 47, 157, 21, 140, 0, 23),
        (46, 50, 153, 24, 138, 0, 20),
        (63, 44, 142, 27, 78, 0, 15),
        (75, 74, 18, 105, 8, 0, 10),
        (90, *_SKILL_ARMS["rest"]),
    ),
    "Roll": (
        (0, *_SKILL_ARMS["rest"]),
        (10, 46, 33, 83, 9, 0, 18),
        (23, 86, 14, 98, 8, -24, 8),
        (30, 83, 13, 129, -15, -9, 18),
        (39, 47, 29, 132, -28, 0, 13),
        (58, 35, 14, 103, -17, 0, 13),
        (70, 62, 15, 97, 2, 0, 10),
        (78, 72, 24, 95, 6, 0, 11),
        (90, *_SKILL_ARMS["rest"]),
    ),
}


def mobility_pose(rig, skill, phase):
    bones = rig.pose.bones
    t = phase * SKILL_FRAMES
    pitch, dip, bend, chin, *legs = arm_curve(_MOBILITY[skill], t)
    turn = Quaternion(X, pitch) @ Quaternion(Y, dip)
    # Quaternion(axis, angle) wraps past pi. Keep the full-turn keys continuous.
    if pitch > math.pi:
        turn.negate()
    orient(bones["pelvis"], turn)
    orient(bones["spine"], Quaternion(X, .51 * bend))
    orient(bones["chest"], Quaternion(X, .49 * bend))
    scoop = smooth(24, 34, t) * (1 - smooth(45, 57, t)) if skill == "Roll" else 0.
    orient(bones["neck"], Quaternion(Y, .54 * scoop) @ Quaternion(X, .55 * chin))
    orient(bones["head"], Quaternion(X, .45 * chin))
    for i, side in enumerate(("L", "R")):
        hip, knee, ankle = legs[3*i:3*i + 3]
        sign = 2*i - 1
        orient(bones["thigh_"+side], Quaternion(Y, -sign * .18 * abs(hip)) @ Quaternion(X, hip))
        rotate(bones["shin_"+side], X, knee)
        rotate(bones["foot_"+side], X, ankle)
        arm_pose(bones, side, arm_curve(_MOBILITY_ARMS[skill], t), 1.)


def reset_pose(rig):
    for bone in rig.pose.bones:
        bone.rotation_mode = "QUATERNION"
        bone.rotation_quaternion = (1, 0, 0, 0)
        bone.location = (0, 0, 0)
        bone.scale = (1, 1, 1)


def mobility_offsets(body, rig, skill):
    """Keep the posed mesh over the capsule as support transfers from boots to hands and back."""
    # Measure actual skin and boot contacts before creating any action curves.
    offsets = []
    for frame in range(SKILL_FRAMES + 1):
        reset_pose(rig)
        phase = frame / SKILL_FRAMES
        mobility_pose(rig, skill, phase)
        hair_pose(rig, "Attack", phase)
        bpy.context.view_layer.update()
        box = body.evaluated_get(bpy.context.evaluated_depsgraph_get()).bound_box
        center = (min(v[1] for v in box) + max(v[1] for v in box)) * .5
        offsets.append(Vector((0, -center, -min(v[2] for v in box))))

    # Ease support changes without letting the mesh dip through the floor.
    local = rig.pose.bones["pelvis"].bone.matrix_local.to_3x3().inverted()
    for frame, offset in enumerate(offsets):
        filtered = Vector()
        for i, weight in enumerate((1, 4, 6, 4, 1)):
            filtered += offsets[min(SKILL_FRAMES, max(0, frame+i-2))] * (weight / 16.)
        filtered.z = max(offset.z, filtered.z)
        if skill == "Roll":
            # Push off the hands and clear the crown before meeting the upper back.
            filtered.z += .06 * smooth(32, 37, frame) * (1 - smooth(40, 46, frame))
        yield local @ filtered * smooth(0, 4, min(frame, SKILL_FRAMES - frame))


_SKILL_ORDER = (*_SKILL_BEATS, *_WEAPON_BEATS, *_MOBILITY)
SKILL_CLIPS = tuple(f"Skill{i:02d}" for i in range(len(_SKILL_ORDER)))
SKILL_FRAMES = 3 * FPS // 2


def skill_stance(rig, turn, pitch, flank, sink, recoil=0.):
    support_pose(rig, Vector((flank, recoil - .36 * pitch, -.015 - sink)),
                 .27 * turn, -.23 * flank)
    bones = rig.pose.bones
    orient(bones["spine"], Quaternion(Z, .37 * turn) @ Quaternion(X, .60 * pitch + .02))
    orient(bones["chest"], Quaternion(Z, .36 * turn) @ Quaternion(X, .40 * pitch) @
           Quaternion(Y, .68 * flank))
    orient(bones["head"], Quaternion(Z, -.83 * turn) @ Quaternion(X, -.68 * pitch))


def skill_pose(rig, skill, phase):
    """Preview or execute each skill, ending at rest."""
    if skill in _MOBILITY:
        mobility_pose(rig, skill, phase)
        return
    t = phase * SKILL_FRAMES
    bones = rig.pose.bones
    if skill in _WEAPON_BEATS:
        rest = ("rest", "rest", 0, 0, 0, 0)
        beats = ((0, *rest), *_WEAPON_BEATS[skill], (SKILL_FRAMES, *rest))
        body = [(frame, *channels) for frame, _, _, *channels in beats]
        yaw, lean, shift, dip = pose_curve(body, t)
        skill_stance(rig, math.radians(yaw), math.radians(lean), .01 * shift, .01 * dip)
        for side, i in (("R", 1), ("L", 2)):
            keys = [(beat[0], *_SKILL_ARMS[beat[i]]) for beat in beats]
            arm_pose(bones, side, arm_curve(keys, t), 1.)
        return
    gather, impact, follow, recover, yaw, lean, shift, dip = _SKILL_BEATS[skill]
    load = smooth(0, 14, t) * (1 - smooth(14, 26, t))
    drive = smooth(14, 26, t) * (1 - smooth(30, 63, t))
    settle = smooth(36, 53, t) * (1 - smooth(53, 82, t))
    turn = math.radians(yaw) * (drive - .55 * load - .20 * settle)
    pitch = math.radians(lean) * drive + .05 * load
    flank = .01 * shift * (drive - .30 * load)
    sink = .01 * dip * drive + .045 * load + .018 * settle
    skill_stance(rig, turn, pitch, flank, sink, .032 * load)
    # A bow draw holds the anchor, then opens at release. The other schools
    # carry through the blow or spell and settle back onto both feet.
    for side, i in (("R", 0), ("L", 1)):
        poses = ("rest", *(key.split()[i] for key in (gather, impact, follow, recover)), "rest")
        keys = [(frame, *_SKILL_ARMS[pose]) for frame, pose in zip((0, 14, 26, 38, 55, 85), poses)]
        arm_pose(bones, side, arm_curve(keys, min(85, t)), 1.)


def check_skills(scene, rig, data):
    """Measure the baked poses, including the return seam and both boot anchors."""
    signatures = set()
    for name, skill in zip(SKILL_CLIPS, _SKILL_ORDER):
        action = data.nla_tracks["Ocean_" + name].strips[0].action
        data.action = action
        start, end = map(round, action.frame_range)
        if end - start != SKILL_FRAMES:
            raise RuntimeError("Wrong demonstration length: " + name)
        first = previous = None
        signature = []
        for frame in range(start, end + 1):
            scene.frame_set(frame)
            bones = rig.pose.bones
            sample = {b.name: b.matrix.copy() for b in bones}
            if first is None:
                first = sample
            moving = skill in _MOBILITY and start < frame < end
            for key in (("root",) if moving else ("root", "foot_L", "foot_R")):
                if (sample[key].translation - bones[key].bone.head_local).length > .002:
                    raise RuntimeError("Demonstration moved " + key + " in " + name)
            if previous:
                for key in sample:
                    dot = sample[key].to_quaternion().dot(previous[key].to_quaternion())
                    if abs(dot) < math.cos(math.radians(35) / 2):
                        raise RuntimeError(f"Joint snap in {name} {key} at {frame}")
            if frame - start == 42:
                hip = sample["pelvis"].translation
                boot = sample["foot_L"].translation
                if skill == "Slide" and (hip.z > .32 or boot.z > .16 or boot.y > hip.y - .65):
                    raise RuntimeError("Slide lost its low, extended boot")
                if skill == "Roll" and sample["head"].translation.z > hip.z - .30:
                    raise RuntimeError("Roll lost its inverted tuck")
            if frame - start in (14, 26, 27, 38, 39, 51, 55):
                for key in ("hand_R", "hand_L", "pelvis"):
                    signature.extend(round(v, 3) for v in sample[key].translation)
            previous = sample
        if any(abs(sample[k][i][j] - first[k][i][j]) > .0005
               for k in sample for i in range(4) for j in range(4)):
            raise RuntimeError("Skill has a non-looping seam: " + name)
        signatures.add(tuple(signature))
        data.action = None
    if len(signatures) != 38:
        raise RuntimeError("Expected 38 unique skill demonstrations")
    print("OCEAN_SKILL_CHECK", len(signatures), "unique demonstrations", flush=True)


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
    if name == "Sleep":
        # The pillow supports the hair. Counter the head turn in the lengths.
        orient(rig.pose.bones["hair_upper"], Quaternion(X, -.16) @ Quaternion(Z, -.28))
        rotate(rig.pose.bones["hair_lower"], X, .04)
        return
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


def sleep_pose(rig, phase):
    """Supine rest in the hero's own frame. The bed places the mesh, never the root."""
    bones = rig.pose.bones
    # A longer expiration, with the shoulders following the ribcage.
    wave = math.tau * phase
    rise = .5 - .5 * math.cos(wave + .195 * (1 - math.cos(wave)))
    bend = .024 + .022 * rise
    rotate(bones["spine"], X, bend)
    rotate(bones["chest"], X, -.96 * bend)
    # Ease the neck onto the pillow. Compensate the ribcage's lift so the
    # back of the head and trailing hair stay still as the player breathes.
    rotate(bones["neck"], X, .255 - 1.67 * (bend - .024))
    orient(bones["head"], Quaternion(Z, .425) @ Quaternion(Y, -.052) @
           Quaternion(X, -.08 + 1.63 * (bend - .024)))
    for side, sign in (("L", -1), ("R", 1)):
        # Soft elbows open onto the duvet, palms turned in slightly.
        spread = .17 if side == "L" else .075
        shoulder = Quaternion(Y, -sign * spread) @ Quaternion(X, .205 + .019 * rise)
        orient(bones["upperarm_" + side], shoulder)
        orient(bones["forearm_" + side], Quaternion(Y, sign * (spread + .085)) @
               Quaternion(X, -.174 - .019 * rise))
        orient(bones["hand_" + side], Quaternion(Z, sign * .19) @ Quaternion(X, .105))
        # Solve a higher left knee and a nearly straight right leg with
        # both heels resting on the same plane and toes falling apart.
        thigh, shin, foot = (bones[p + "_" + side] for p in ("thigh", "shin", "foot"))
        target = foot.bone.head_local + Vector((sign * .027, .054, .025 if side == "L" else .009))
        two_bone_leg(thigh, shin, foot, thigh.bone.head_local, target, Quaternion(), .17, sign * .25)


def make_clips(scene, rig, source, body):
    rig.animation_data_clear()
    offsets = {skill: list(mobility_offsets(body, rig, skill)) for skill in _MOBILITY}
    action_data = rig.animation_data_create()
    gait_lengths = {"Walk": 52, "WalkDiagonal": 54, "Run": 40, "RunDiagonal": 42, "WalkAttack": 52, "RunAttack": 40}
    custom_lengths = {"SwordThrust": 43, "WalkSwordThrust": 43, "RunSwordThrust": 43, "Spin": 67, "Swim": 90, "PokerSit": 180, "Sleep": 4 * FPS, "SwordAttack": 47, "WalkSwordAttack": 47, "RunSwordAttack": 47, **{prefix+"SwordAttack"+str(i): (44 if i==2 else 52) for prefix in ("","Walk","Run") for i in (2,3)}}
    custom_lengths.update({name: 54 for name in CAST_CLIPS})
    custom_lengths.update({name: SKILL_FRAMES for name in SKILL_CLIPS})
    skills = dict(zip(SKILL_CLIPS, _SKILL_ORDER))
    tracks = []
    for name in CLIPS + SKILL_CLIPS:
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
            reset_pose(rig)
            if walking:
                # Cover the same ground during the timed cast without speeding up the boots.
                stride = (phase * length / FPS * 4.7 / STRIDE[True][0]) % 1. if name == "RunCast" else phase
                gait(rig, stride, name.startswith("Run"), name.endswith("Diagonal"))
            if name in CAST_CLIPS:
                cast_pose(rig, "Cast" if walking else name, phase, walking)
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
            if name == "Sleep":
                sleep_pose(rig, phase)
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
            if name in skills:
                skill = skills[name]
                skill_pose(rig, skill, phase)
                if skill in offsets:
                    rig.pose.bones["pelvis"].location = offsets[skill][sample]
                hair_pose(rig, "Attack", phase)
            elif name in CAST_CLIPS:
                hair_pose(rig, "Jump" if name=="CastLeap" else "Attack", phase)
            else:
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


def check_casts(scene, rig, data):
    """Check the release poses and ground contact on the actual exported tracks."""
    bones = rig.pose.bones
    for name in CAST_CLIPS:
        data.action = data.nla_tracks["Ocean_"+name].strips[0].action
        start, end = map(round, data.action.frame_range)
        if end-start != 54:
            raise RuntimeError("Unexpected cast clip duration: "+name)
        swing = 0.
        previous = {}
        for frame in range(start, end+1):
            scene.frame_set(frame)
            if (bones["root"].head - bones["root"].bone.head_local).length > .0001:
                raise RuntimeError("Casting moved the collision root in "+name)
            for bone in bones:
                q = bone.matrix.to_quaternion()
                if bone.name in previous:
                    swing = max(swing, 2*math.acos(min(1., abs(q.dot(previous[bone.name])))))
                previous[bone.name] = q
            grounded = name in ("Cast", "CastAura") or (name == "CastLeap" and
                        (frame-start <= 12 or frame-start >= 38))
            if grounded:
                for boot in (bones["foot_L"], bones["foot_R"]):
                    if (boot.head-boot.bone.head_local).length > .003:
                        raise RuntimeError("Planted boot slides in "+name)
            if frame-start == round(.36*FPS):
                left, right = bones["hand_L"].head, bones["hand_R"].head
                if name == "CastLeap":
                    ready = min(left.z, right.z) > 2.1 and bones["pelvis"].head.z > 1.06
                elif name == "CastAura":
                    ready = right.x-left.x > 1. and min(left.z, right.z) > 1.6
                else:
                    ready = right.y < -.43
                if not ready:
                    raise RuntimeError("Check palm position at spell release in "+name)
        if swing > math.radians(40.):
            raise RuntimeError("Abrupt joint rotation in "+name)
        print("OCEAN_CAST_CHECK", name, "peak_deg", round(math.degrees(swing), 2), flush=True)
        data.action = None


def check_locomotion(scene, rig):
    """Verify the baked actions before exporting the in-place animation set."""
    data = rig.animation_data
    tracks = list(data.nla_tracks)
    mutes = [t.mute for t in tracks]
    try:
        for track in tracks:
            track.mute = True
        check_casts(scene, rig, data)
        check_skills(scene, rig, data)
        for clip in ("Idle", "Walk", "Run", "WalkDiagonal", "RunDiagonal", "Sleep"):
            data.action = data.nla_tracks["Ocean_" + clip].strips[0].action
            start, end = map(round, data.action.frame_range)
            first = previous = None
            slip = seam = max_step = 0.
            run_reach = peak_pitch = 0.
            chest_depth = []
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
                if clip == "Sleep":
                    # Chest moves freely while the pillow and duvet carry the
                    # head and heels. Component positions must not drift.
                    chest_depth.append(bones["chest"].head.y)
                    for anchor in ("foot_L", "foot_R", "head", "hand_L", "hand_R"):
                        slip = max(slip, (bones[anchor].head - first[anchor].translation).length)
                    continue
                if clip.startswith("Run"):
                    run_reach = max(run_reach, abs(bones["foot_L"].head.y - bones["foot_R"].head.y))
                for side, offset in (("L", 0.), ("R", .5)):
                    ankle = bones["foot_" + side]
                    target = ankle.bone.head_local.copy()
                    if clip != "Idle":
                        running = clip.startswith("Run")
                        t = ((frame - start) / (end - start) + offset) % 1
                        distance, stance = STRIDE[running]
                        # Measure the boot's pitch relative to its flat bind pose.
                        if running:
                            delta = ankle.matrix.to_quaternion() @ ankle.bone.matrix_local.to_quaternion().inverted()
                            pitch = abs(delta.to_euler().x)
                            peak_pitch = max(peak_pitch, pitch)
                            if .18 <= t / stance <= .68 and pitch > math.radians(1):
                                raise RuntimeError(clip + ": boot tips during flat stance")
                        # Check the foot-flat portion independently of the IK solver.
                        if not (.18 <= t / stance <= .68 if running else .22 <= t / stance <= .62):
                            continue
                        target.y += distance * (t - stance / 2) + (.052 if running else 0.)
                        target.x -= math.copysign(.052 if running else .038, target.x)
                    slip = max(slip, (ankle.head - target).length)
            for key, matrix in first.items():
                seam = max(seam, max(abs(matrix[i][j] - previous[key][i][j]) for i in range(4) for j in range(4)))
            if clip.startswith("Run"):
                print("OCEAN_RUN_CHECK", clip, "reach_cm", round(run_reach * 100, 1),
                      "peak_pitch_deg", round(math.degrees(peak_pitch), 1), flush=True)
                if run_reach < .78 or peak_pitch > math.radians(35):
                    raise RuntimeError(clip + ": short stride or excessive boot pitch")
            if chest_depth and not .004 <= max(chest_depth) - min(chest_depth) <= .012:
                raise RuntimeError("Sleep: check breathing amplitude")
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
    """Check the hand, inner forearm and hip contact area across every clip."""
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
        if .78 < mid.z < 1.55 and abs(mid.x) > .12 and length > .0005:
            edges.append((a, b, length, mid.z < 1.32))
    report = []
    contact_stretch = set()
    try:
        for track in tracks:
            track.mute = True
        for track in tracks:
            data.action = track.strips[0].action
            start,end = data.action.frame_range
            for i in range(13):
                scene.frame_set(round(start+(end-start)*i/12))
                bpy.context.view_layer.update()
                obj = body.evaluated_get(bpy.context.evaluated_depsgraph_get())
                mesh = obj.to_mesh()
                try:
                    for a, b, length, contact in edges:
                        posed = (mesh.vertices[a].co-mesh.vertices[b].co).length
                        if contact and posed > 2*length and posed-length > .02:
                            contact_stretch.add((a, b))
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
        {"flagged_samples":len(report), "contact_stretch_edges":len(contact_stretch), "worst_edges":report[:1000]},indent=2))
    print("ARM_DEFORMATION_AUDIT", len(report), "flagged samples including shoulders", flush=True)
    print("CONTACT_STRETCH_EDGES", len(contact_stretch), "over", len(tracks), "clips", flush=True)
    if contact_stretch:
        raise RuntimeError("Severe stretching below the elbows or at the hand/hip contact")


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
    missing_clips = sorted(({name for name in CLIPS if name not in CAST_CLIPS and "SwordAttack" not in name and "SwordThrust" not in name} - {"Swim", "Spin", "WalkAttack", "RunAttack", "PokerSit", "Sleep"}) - set(originals))
    if missing_clips:
        raise RuntimeError("Input FBX missing required source clips: " + ", ".join(missing_clips))
    repair_arm_binding(body, rig)
    refine_character_finish(body, target_path)
    add_hair_rig(body, rig)
    scene.render.fps = FPS
    make_clips(scene, rig, originals, body)
    check_locomotion(scene, rig)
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

