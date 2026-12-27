"""Bake a mirrored stage duet into working copies of both approved 21-joint GLBs.

The score is in the dancer's right / forward / up frame, in source rig units.
Each step has independent take-off and landing keys. Solve the two legs against
the same moving pelvis, then record ordinary glTF TRS tracks at 30 frames/s.
This file runs in the editor's standard Python environment, without plugins.
"""
import json
import math
from pathlib import Path
import struct

DURATION, FPS = 16, 30
PROP_DURATION, CONTACT, CM = 2, .60, 144.
KNOT = .057  # pivot on the second brass ring, below the fingers
X, Y, Z = (1., 0., 0.), (0., 1., 0.), (0., 0., 1.)
IDENTITY = X, Y, Z
ZERO = (0., 0., 0.)


def add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x-y for x, y in zip(a, b))


def mul(a, k):
    return tuple(x*k for x in a)


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def unit(a):
    return mul(a, 1./math.sqrt(max(1.e-16, dot(a, a))))


def cross(a, b):
    x, y, z = a
    i, j, k = b
    return y*k-z*j, z*i-x*k, x*j-y*i


def transpose(a):
    return tuple(zip(*a))


def turn(a, p):
    return tuple(dot(row, p) for row in a)


def compose(a, b):
    cols = transpose(b)
    return tuple(tuple(dot(row, col) for col in cols) for row in a)


def euler(roll=0., pitch=0., yaw=0.):
    # Local lateral tilt, forward lean and heading (toward dancer's right).
    r, p, h = map(math.radians, (roll, pitch, yaw))
    a, b = math.cos(r), math.sin(r)
    c, d = math.cos(p), math.sin(p)
    e, f = math.cos(h), math.sin(h)
    return compose(((e,f,0),(-f,e,0),Z),
                   compose(((a,0,b),Y,(-b,0,a)), (X,(0,c,d),(0,-d,c))))


def aim(a, b):
    a, b = unit(a), unit(b)
    v = cross(a, b)
    n = 1.+dot(a,b)
    if n < 1.e-7:
        v = unit(cross(a, X if abs(a[0]) < .8 else Y))
        return tuple(tuple(2*v[i]*v[j]-int(i == j) for j in range(3)) for i in range(3))
    def col(p):
        q = cross(v, p)
        return add(add(p, q), mul(cross(v,q), 1./n))
    return transpose(tuple(col(axis) for axis in IDENTITY))


def quat(m):
    # Largest-component formula, stable at a half turn.
    t = m[0][0]+m[1][1]+m[2][2]
    if t > 0.:
        s = 2*math.sqrt(1.+t)
        return ((m[2][1]-m[1][2])/s, (m[0][2]-m[2][0])/s,
                (m[1][0]-m[0][1])/s, .25*s)
    i = max(range(3), key=lambda k: m[k][k])
    j, k = (i+1) % 3, (i+2) % 3
    s = 2*math.sqrt(1.+2*m[i][i]-t)
    q = [0.]*4
    q[i], q[j], q[k] = .25*s, (m[i][j]+m[j][i])/s, (m[i][k]+m[k][i])/s
    q[3] = (m[k][j]-m[j][k])/s
    return tuple(q)


def ease(t):
    t = max(0., min(1., t))
    return t*t*(3.-2.*t)


def mix(a, b, u):
    return add(mul(a, 1.-u), mul(b, u))


def curve(keys, t):
    # Monotone cubic interpolation. Hold at a reversal, pass through a stride.
    if t <= keys[0][0]:
        return keys[0][1:]
    for i, k in enumerate(keys[1:]):
        if t <= k[0]:
            a, b, c, d = keys[max(0,i-1)], keys[i], k, keys[min(i+2,len(keys)-1)]
            dt = c[0]-b[0]
            u = (t-b[0])/dt
            def slope(x, y, z, j):
                if (z[j]-y[j])*(y[j]-x[j]) <= 0:
                    return 0.
                return 2.*dt / ((y[0]-x[0])/(y[j]-x[j])+(z[0]-y[0])/(z[j]-y[j]))
            return tuple((1.-ease(u))*b[j]+ease(u)*c[j]
                         + u*(1-u)*((1-u)*slope(a,b,c,j)-u*slope(b,c,d,j))
                         for j in range(1,len(b)))
    return keys[-1][1:]


# Ankle positions, toe pitch and heading. Repeated footprints are holds.
# Swing-only peaks clear the deck between contacts. The support boot holds
# its toe during the swinging kick, then the other heel lifts into the dip.
LEFT = [
    (0,-79,-14,87,0,0),(1.34,-79,-14,87,0,0),(1.58,-74,-67,148,20,-14),
    (1.93,-42,67,87,0,-9),(2.69,-42,67,87,0,-9),(2.96,-62,8,175,26,0),
    (3.33,-15,193,87,0,-6),(4.02,-15,193,87,0,-6),(4.3,-61,116,152,16,0),
    (4.65,-100,286,87,0,16),(5.8,-100,286,87,0,16),(6.08,-126,232,142,16,24),
    (6.47,-98,125,87,0,33),(7.45,-98,125,87,0,33),(7.73,-95,115,127,13,45),
    (8.03,-67,166,87,0,54),(9.68,-67,166,87,0,54),(9.98,-99,40,163,29,24),
    (10.48,-109,-133,128,63,-5),(10.94,-109,-133,128,63,-5),
    (11.18,-133,63,157,26,-15),(11.43,-147,340,87,0,-17),
    (12.88,-147,340,87,0,-17),(13.09,-131,237,151,18,-7),
    (13.35,-43,94,87,0,5),(13.87,-43,94,87,0,5),(14.14,-105,42,137,14,-10),
    (14.48,-79,-14,87,0,0),(16,-79,-14,87,0,0)]
RIGHT = [
    (0,79,-14,87,0,0),(.66,79,-14,87,0,0),(.98,147,7,163,20,19),
    (1.31,141,44,87,0,17),(2.01,141,44,87,0,17),(2.31,74,-41,183,28,8),
    (2.62,8,146,87,0,4),(3.36,8,146,87,0,4),(3.63,50,119,185,24,4),
    (3.96,22,278,87,0,13),(4.7,22,278,87,0,13),(5.05,88,203,154,18,15),
    (5.38,125,246,87,0,21),(6.48,125,246,87,0,21),(6.81,89,167,164,23,27),
    (7.12,118,121,87,0,41),(8.05,118,121,87,0,41),(8.39,84,46,223,34,56),
    (8.61,233,171,458,7,60),(8.98,448,341,676,-55,60),
    (9.04,454,347,683,-58,60),(9.35,238,205,447,4,53),
    (9.63,148,342,87,0,20),(11.44,148,342,87,0,20),
    (11.67,155,113,163,26,19),(11.93,110,-132,128,63,9),
    (12.18,110,-132,128,63,9),(12.53,110,-38,176,25,9),
    (12.85,103,233,87,0,11),(13.37,103,233,87,0,11),
    (13.60,77,107,157,21,3),(13.83,74,1,87,0,0),
    (14.53,74,1,87,0,0),(14.77,126,80,125,12,9),(15.04,79,-14,87,0,0),(16,79,-14,87,0,0)]

# Pelvis travel and heading, ribcage inclination, upper-body counterturn, gaze.
BODY = [
    (0,0,-5,656,0,0,0,0,0),(.60,-28,-7,618,-10,-5,4,8,-4),
    (1.02,-50,1,643,-7,-4,-6,10,5),(1.64,87,30,636,14,6,3,-12,-3),
    (2.3,-32,66,642,-11,-6,4,16,-6),(2.98,24,116,641,10,5,1,-15,4),
    (3.63,-36,161,642,-9,-6,4,16,-4),(4.29,30,222,639,14,6,-3,-14,-6),
    (4.99,-67,251,641,5,-7,1,12,4),(5.5,13,239,594,16,5,10,-9,-4),
    (6.09,79,212,635,33,5,-8,-10,-14),(6.8,-60,150,634,24,-6,-5,-16,1),
    (7.4,43,111,597,38,6,6,-14,4),(7.86,91,123,626,53,5,3,-20,1),
    (8.24,-16,155,592,57,-3,5,-16,4),(8.68,-38,179,643,57,-4,-10,-23,-4),
    (8.98,-54,172,650,58,-5,-16,-26,4),(9.28,-41,169,621,52,-6,-6,-17,-2),
    (9.7,66,210,592,39,5,9,-14,6),(10.11,99,198,517,19,6,12,-5,-2),
    (10.60,12,118,359,7,-6,3,9,2),(10.94,-8,118,361,-5,-3,0,-9,-8),
    (11.43,0,190,493,0,0,13,4,2),(11.94,-15,111,358,-9,8,2,8,-6),
    (12.16,-35,115,364,-14,6,7,14,-3),(12.58,-87,208,563,-7,-3,22,9,3),
    (12.96,18,212,618,6,5,8,-10,6),(13.45,-27,122,637,-12,-6,-3,12,-5),
    (14.10,48,30,630,12,6,2,-15,-5),(14.62,-32,-2,644,-8,-4,0,16,6),
    (15.19,0,-33,586,0,0,32,0,18),(15.42,0,-29,594,0,0,26,0,12),
    (16,0,-5,656,0,0,0,0,0)]

# Reach from rest, take the grip, lift the ferrule straight out of the
# barrel before drawing the shaft toward the hip. Read backwards to stow.
# Key units here are centimetres for direct comparison with the mobile set.
GRAB = [
    (0,-36.14,2.45,85.39,0),
    (.30,-15.,28.,101.,38.),
    (CONTACT,0.,46.,112.,67.),(.70,0.,46.,112.,67.),
    (1.28,0.,46.,162.,108.),
    (1.6,-24.,20.,157.,99.),
    (PROP_DURATION,-23.,15.,120.,76.)]
REACH = [
    (0,0,-5,656,0,0,0,0,0),
    (.55,6,11,639,0,4,13,12,13),
    (.75,7,15,639,0,4,14,13,10),
    (1.28,8,13,649,0,5,8,13,-12),
    (1.63,2,0,649,0,1,1,-3,-6),
    (PROP_DURATION,0,-5,656,0,0,0,0,0)]

# Cane hand and free wrist expressed as offsets from each moving shoulder.
# The cane lifts, sweeps from one side to the other, points out to the
# audience, then supports the turning figure and the low alternating lunge.
ARMS = [
    (0,-128,20,-312,128,20,-312,0,0),
    (.60,-127,142,-209,124,-35,-272,-7,8),
    (1.06,-156,215,-121,213,39,-187,-25,18),
    (1.62,-112,233,-156,103,16,-291,-8,6),
    (2.26,-137,117,-213,120,162,-225,-22,1),
    (2.98,-102,234,-132,117,-76,-255,-10,16),
    (3.62,-116,128,-186,128,184,-174,-15,0),
    (4.28,-42,245,-115,102,-73,-248,2,17),
    (4.98,69,261,-147,152,18,-228,17,8),
    (5.46,147,225,-84,89,55,-256,51,30),
    (6.11,-91,241,78,174,-17,-208,-46,78),
    (6.53,-259,137,125,115,102,-239,-52,123),
    (6.95,-101,125,89,99,44,-269,-36,57),
    (7.41,-58,239,-96,105,-45,-248,-13,14),
    (7.99,-120,224,-213,104,-96,-260,-16,6),
    (8.42,-130,182,-241,206,-38,-102,-12,4),
    (8.96,-80,167,-268,152,12,265,-5,6),
    (9.26,-108,169,-251,236,13,116,-10,10),
    (9.88,-160,131,-204,132,-18,-238,-17,7),
    (10.55,-125,221,-8,204,57,-174,-13,9),
    (10.98,-182,202,25,93,-25,-263,-19,13),
    (11.39,78,251,-52,122,99,-202,21,18),
    (11.89,102,264,-20,184,121,-141,17,14),
    (12.34,21,229,-45,95,59,-227,2,10),
    (12.92,-153,219,-150,138,11,-209,-13,4),
    (13.51,-205,141,-111,269,51,15,-36,23),
    (14.13,-132,94,-212,127,165,-178,-21,-4),
    (14.67,-237,125,-37,269,52,36,-48,32),
    (15.24,-145,98,-122,-33,228,-83,-16,6),
    (15.67,-114,67,-235,110,80,-250,-9,4),
    (16,-128,20,-312,128,20,-312,0,0)]


def two_link(a, b, target, pole):
    # Solve against fixed bone lengths. Keep the supporting soles still.
    l, r = math.sqrt(dot(a,a)), math.sqrt(dot(b,b))
    d = max(abs(l-r)+1.e-7, min(math.sqrt(dot(target,target)), l+r-1.e-7))
    axis = unit(target)
    along = (d*d+l*l-r*r)/(2*d)
    bend = unit(sub(pole, mul(axis, dot(axis,pole))))
    knee = add(mul(axis, along), mul(bend, math.sqrt(max(0.,l*l-along*along))))
    end = mul(axis,d)
    return aim(a,knee), aim(b,sub(end,knee)), end


def pose(t, east, picking_up=False):
    # Use thousandths of a source unit in key tables. The mirrors share
    # timing and pressure changes but lift opposite hands and boots.
    tracks = {}
    mirror = -1. if east else 1.
    axes = (-mirror, 1., -1.)

    def vec(v):
        return tuple(a*b for a,b in zip(axes,v))

    def joint(index, matrix):
        # Reflect the rotation in both its domain and codomain.
        tracks[index,"rotation"] = quat(tuple(mul(vec(row),a) for a,row in zip(axes,matrix)))

    body = curve(REACH if picking_up else BODY,t)
    yaw, tilt, lean, twist, look = body[3:]
    step_time = 0. if picking_up else t
    ankle = [curve(LEFT,step_time),curve(RIGHT,step_time)]
    arms = curve(ARMS,step_time)
    grip = curve(GRAB,t if picking_up else PROP_DURATION)
    # Enter and leave the dance in the same carrying pose, without a
    # disappearing prop or any change of grip during the stage cue.
    carry = 1. if picking_up else 1.-ease(min(t,DURATION-t)/.62)
    facing = euler(yaw=yaw)
    pelvis = mul(body[:3], .001)
    legs = []
    for i, side in enumerate((-1,1)):
        foot = ankle[i]
        goal = mul(foot[:3],.001)
        offset = turn(facing,(side*.063,.001,-.037))
        # Lower the body as needed during double support, rather than
        # stretching a planted leg or pulling a heel through the boards.
        dx,dy,_ = sub(add(pelvis,offset),goal)
        max_z = goal[2]-offset[2]+math.sqrt(max(.001,.532**2-dx*dx-dy*dy))
        pelvis = pelvis[:2]+(min(pelvis[2],max_z),)
        legs.append((offset,goal))
    tracks[2,"translation"] = vec(pelvis)
    joint(2,facing)
    for i, side in enumerate((-1,1)):
        offset,goal = legs[i]
        j = 11 if side*mirror < 0 else 19
        pitch,heading = ankle[i][3:]
        toe = euler(pitch=pitch,yaw=heading)
        # Keep the bend above a horizontal high kick, away from the
        # singularity where the hip, knee pole and ankle line up.
        rise = ease((goal[2]-.23)/.36)
        knee_pole = turn(euler(yaw=heading),(.12*side,1.-.82*rise,rise))
        hip,knee,_ = two_link((side*.008,.013,-.276),(side*.008,-.023,-.256),
                              sub(goal,add(pelvis,offset)),knee_pole)
        joint(j,compose(transpose(facing),hip))
        joint(j+1,compose(transpose(hip),knee))
        joint(j+2,compose(transpose(knee),toe))

    spine = euler(.50*tilt,.51*lean,.48*twist)
    chest = euler(.50*tilt,.49*lean,.52*twist)
    joint(3,spine)
    joint(4,chest)
    # Keep eye contact with the front row even through the side kick.
    counter = -.71*(yaw+twist)
    joint(5,euler(-.22*tilt,-.25*lean,.4*counter))
    joint(6,euler(-.41*tilt,look-.33*lean,.6*counter))
    back = compose(facing,spine)
    rib = compose(back,chest)
    sternum = add(add(pelvis,(0,0,.102)),turn(back,(0,-.007,.104)))
    for i,side in enumerate((-1,1)):
        j = 8 if side*mirror < 0 else 16
        shoulder = add(sternum,turn(rib,(side*.094,.006,.075)))
        target = turn(facing,mul(arms[3*i:3*i+3],.001))
        elbow_pole = turn(facing,(.55*side,-.97,-.44))
        if i == 0:
            palm = compose(euler(pitch=-grip[3]),euler(-42*ease(t/.42) if picking_up else -42))
            hand = compose(facing,euler(-32,46,4))
            if carry:
                goal = mul(grip[:3],1./CM)
                reach = sub(sub(goal,shoulder),turn(palm,(-.029,.003,-.032)))
                target = mix(target,reach,carry)
                elbow_pole = mix(elbow_pole,(-.8,-.8,-.95),carry)
                if picking_up:
                    hand = palm
                else:
                    hand = compose(facing,compose(euler(pitch=-grip[3]*carry),
                                   euler(-32-10*carry,46*(1-carry),4*(1-carry))))
        upper,lower,reach = two_link((side*.057,.008,-.142),(side*.071,.012,-.170),
                                     target,elbow_pole)
        joint(j,compose(transpose(rib),upper))
        joint(j+1,compose(transpose(upper),lower))
        if i == 1:
            hand = compose(lower,euler(6,10*(1.-carry)*math.sin(3*t),-5))
        else:
            # The curled hand meets the brass knob, offset from the wrist.
            wrist = add(shoulder,reach)
            knob = add(wrist,turn(hand,(-.029,.003,-.032)))
        joint(j+2,compose(transpose(lower),hand))

    if picking_up:
        if t < CONTACT:
            # The runtime shows the matching barrel prop until grasp.
            knob = mul(GRAB[2][1:4],1./CM)
        elif dot(sub(knob,goal),sub(knob,goal)) > 1.e-10:
            raise ValueError(f"Barrel grip out of reach at {t:.3f}: {mul(sub(knob,goal),CM)}")
    length = .616
    swing, flick = map(math.radians, arms[6:])
    axis = (math.sin(swing)*math.cos(flick), math.sin(flick), -math.cos(swing)*math.cos(flick))
    # When the grip drops the cane tilts outward on its toe.
    if axis[2] < 0:
        dz = max(axis[2],-(knob[2]-.006)/length)
        flat = unit((axis[0], axis[1], 0.))
        if dot(flat,flat) < .5:
            flat = (-1.,0.,0.)
        axis = add(mul(flat,math.sqrt(max(0.,1.-dz*dz))),mul(Z,dz))
    down = (0.,0.,-1.)
    cane = aim(down,axis)
    joint(23,cane)
    # A separate silk joint keeps the knot on the brass collar. The tails
    # fall toward gravity, trailing the shaft during the sweeping flourish.
    silk = unit(add(mul(down,.86),mul(axis,.14)))
    joint(24,aim(down,turn(transpose(cane),silk)))
    tracks[23,"scale"] = (64.,)*3
    tracks[23,"translation"] = vec(turn(transpose(facing),sub(knob,pelvis)))
    return tracks


def add_duet(original_path, prepared_path, east, storage_path=None):
    """Append a matched prop pickup, dance and ribboned cane. Keep the original GLB untouched."""
    original, prepared = Path(original_path), Path(prepared_path)
    if original.resolve() == prepared.resolve():
        raise RuntimeError("A separate prepared GLB is required")
    with original.open('rb') as src:
        magic,version,_,size,chunk = struct.unpack('<4sIII4s',src.read(20))
        if (magic,version,chunk) != (b'glTF',2,b'JSON'):
            raise ValueError("Expected a binary glTF 2.0 character")
        doc = json.loads(src.read(size))
        size,chunk = struct.unpack('<I4s',src.read(8))
        if chunk != b'BIN\x00':
            raise ValueError("Missing GLB body")
        payload = bytearray(src.read(size))
    skin, = doc['skins']
    nodes = doc['nodes']
    if (skin['joints'] != list(range(2,23)) or len(nodes)!=23
            or nodes[2]['name']!='Pelvis' or nodes[21]['name']!='Foot_R'):
        raise ValueError("Unrecognized Crown dancer rig")

    def align():
        payload.extend(b'\x00'*(-len(payload)%4))

    def accessor(data, kind='VEC3', fmt='f', target=None, bounds=False):
        align()
        begin = len(payload)
        write = struct.Struct('<'+str(len(data[0]))+fmt).pack
        for row in data:
            payload.extend(write(*row))
        view = dict(buffer=0,byteOffset=begin,byteLength=len(payload)-begin)
        if target:
            view['target'] = target
        index = len(doc['bufferViews'])
        doc['bufferViews'].append(view)
        spec = dict(bufferView=index,type=kind,count=len(data),
                    componentType={'f':5126,'H':5123}[fmt])
        if bounds:
            spec.update(min=list(map(min,zip(*data))),max=list(map(max,zip(*data))))
        doc['accessors'].append(spec)
        return len(doc['accessors'])-1

    # Keep the original service clips unchanged. In their bind pose the kit
    # is fully collapsed inside the pelvis. Both show clips use full size.
    nodes[2]['children'].append(23)
    nodes.append(dict(name='Cane', translation=list(ZERO), children=[24]))
    nodes.append(dict(name='CaneSilk', translation=[0.,0.,KNOT/64.]))
    previous = doc['accessors'][skin['inverseBindMatrices']]
    start = doc['bufferViews'][previous['bufferView']].get('byteOffset',0)+previous.get('byteOffset',0)
    matrices = [struct.unpack_from('<16f',payload,start+i*64) for i in range(len(skin['joints']))]
    silk_bind = list(matrices[0])
    silk_bind[14] -= KNOT/64.
    skin['inverseBindMatrices'] = accessor(matrices+[matrices[0],silk_bind],'MAT4')
    skin['joints'].extend([23,24])
    skin['name'] = 'Crown_Duet_Rig'

    # Build once, then emit the same mesh for the stationary kit and the
    # skinned one. Positions below are thousandths of a rig unit at full size.
    parts = []
    def lathe(name, color, metal, rough, profiles):
        positions, normals, uvs, indices = [], [], [], []
        segments = 12
        for profile in profiles:
            for (h0,r0),(h1,r1) in zip(profile,profile[1:]):
                base = len(positions)
                for n in range(segments+1):
                    phi = 2*math.pi*n/segments
                    a,b = math.cos(phi),math.sin(phi)
                    normal = unit((a*(h1-h0),b*(h1-h0),r0-r1))
                    for h,r in ((h0,r0),(h1,r1)):
                        positions.append((a*r,b*r,h))
                        normals.append(normal)
                        uvs.append((n/segments,(h+25)/650.))
                    if n:
                        k = base+2*n
                        indices.extend([(k-2,),(k,),(k-1,),(k-1,),(k,),(k+1,)])
        parts.append((name,color,metal,rough,positions,normals,uvs,indices,21))

    lathe('Crown_Ebony',(.082,.029,.012),.06,.37,[[(7,10),(58,10),(535,6.4),(602,6)]])
    lathe('Crown_Brass',(.86,.46,.105),.68,.30,[
        [(-22,1),(-19,12),(-11,19),(0,21),(11,18),(17,13),(19,9)],
        [(22,10),(25,13),(31,13),(34,10)],[(50,10),(53,12),(59,12),(61,10)],
        [(535,6.4),(539,8),(545,8),(547,6)],[(593,6),(597,8),(611,7),(616,1)]])

    def silk():
        # Folded swallowtail ribbons. Form the reverse faces explicitly for
        # the single-sided mobile PBR shader, with a slight seam down the fold.
        positions, normals, uvs, indices = [], [], [], []
        for s in (-1,1):
            def edge(u,v):
                radius=6.8+36.*math.sin(v*1.47)+3.*math.sin(7.*v)
                half=4.+7.8*ease(v*5.)
                x=s*(radius+u*half)
                y=s*(8.+4.*math.sin(8.*v)+u*half*math.sin(4.*v+.6)+3.*(1.-abs(u)))
                h=54.+v*(142.+s*8.)-13.*(1.-abs(u))*ease((v-.88)/.12)
                return (x,y,h)
            for j in range(12):
                v0,v1=j/12.,(j+1)/12.
                for side in (-1,1):
                    for u0,u1 in ((-1.,0.),(0.,1.)):
                        corners=[(u0,v0),(u1,v0),(u1,v1),(u0,v1)]
                        if side < 0:
                            corners.reverse()
                        a,b,c,d=[edge(*uv) for uv in corners]
                        normal=unit(cross(sub(c,a),sub(d,b)))
                        k=len(positions)
                        positions.extend([add(q,mul(normal,.65)) for q in (a,b,c,d)])
                        normals.extend([normal]*4)
                        uvs.extend([((u+1.)*.5,v) for u,v in corners])
                        indices.extend([(k,),(k+1,),(k+2,),(k,),(k+2,),(k+3,)])
        color=(.022,.36,.49) if east else (.69,.019,.069)
        parts.append(('Crown_Silk',color,.05,.52,positions,normals,uvs,indices,22))
    silk()

    def emit_parts(skinned):
        for name,color,metal,rough,points,normals,uvs,indices,joint in parts:
            if skinned:
                vertices=[(x/64000.,-.005+y/64000.,-.656+h/64000.) for x,y,h in points]
            else:
                # Standalone GLB uses glTF metres in +Y-up space.
                vertices=[mul((x,-h,y),CM/100000.) for x,y,h in points]
                normals=[(x,-h,y) for x,y,h in normals]
            idx = len(doc['materials'])
            doc['materials'].append(dict(name=name,pbrMetallicRoughness=dict(
                baseColorFactor=list(color)+[1.], metallicFactor=metal, roughnessFactor=rough)))
            attrs = dict(POSITION=accessor(vertices,target=34962,bounds=True),
                         NORMAL=accessor(normals,target=34962),
                         TEXCOORD_0=accessor(uvs,'VEC2',target=34962))
            if skinned:
                attrs.update(JOINTS_0=accessor([(joint,0,0,0)]*len(points),'VEC4','H',34962),
                             WEIGHTS_0=accessor([(1.,0.,0.,0.)]*len(points),'VEC4','f',34962))
            doc['meshes'][0]['primitives'].append(dict(attributes=attrs,material=idx,
                indices=accessor(indices,'SCALAR','H',34963)))

    def write_glb(path):
        align()
        doc['buffers'][0]['byteLength']=len(payload)
        header = json.dumps(doc, separators=(',',':'),allow_nan=False).encode()
        header += b' '*(-len(header)%4)
        path.parent.mkdir(parents=True,exist_ok=True)
        with path.open('wb') as dst:
            dst.write(struct.pack('<4sIII4s',b'glTF',2,28+len(header)+len(payload),len(header),b'JSON'))
            dst.write(header)
            dst.write(struct.pack('<I4s',len(payload),b'BIN\x00'))
            dst.write(payload)

    emit_parts(True)
    for name,duration in [('Crown_Props',PROP_DURATION),('Crown_Duet',DURATION)]:
        animation = dict(name=name, samplers=[], channels=[])
        frames = [pose(i/FPS,east,name=='Crown_Props') for i in range(FPS*duration+1)]
        timeline = accessor([(i/FPS,) for i in range(len(frames))],'SCALAR',bounds=True)
        for channel in frames[0]:
            node, path = channel
            data = [frame[channel] for frame in frames]
            if path=='rotation':
                for i in range(1,len(data)):
                    if dot(data[i-1],data[i])<0.:
                        data[i]=mul(data[i],-1.)
            dest = accessor(data,'VEC4' if path=='rotation' else 'VEC3')
            animation['channels'].append(dict(sampler=len(animation['samplers']),target=dict(node=node,path=path)))
            animation['samplers'].append(dict(input=timeline,output=dest,interpolation='LINEAR'))
        doc['animations'].append(animation)
    write_glb(prepared)
    if storage_path is not None:
        kit = Path(storage_path)
        if kit.resolve() in (original.resolve(),prepared.resolve()):
            raise RuntimeError("The stored prop must have its own path")
        doc = dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0])],
                   nodes=[dict(mesh=0,name=kit.stem)],meshes=[dict(name=kit.stem,primitives=[])],
                   materials=[],accessors=[],bufferViews=[],buffers=[{}])
        payload = bytearray()
        emit_parts(False)
        write_glb(kit)


if __name__=='__main__':
    import sys
    add_duet(sys.argv[1],sys.argv[2],sys.argv[3]=='Blonde',sys.argv[4] if len(sys.argv)>4 else None)
