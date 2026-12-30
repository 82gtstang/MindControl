"""Generate Ravenhollow's six wrapping material masks for the Android cook.
Uses only the standard library supplied with Unreal's Python interpreter.

Each RGBA tile stores a tangent normal XY, linear tone and roughness. Derive
the relief from the same surface as the tone so that highlights follow the
grain. Rerun with plain Python to check the six tiles without the editor.
"""
import math
import random
import struct
from pathlib import Path


SIZE = 512


def noise(rng, nx, ny=None):
    """Smooth periodic field evaluated at texel centres."""
    ny = ny or nx
    table = [[rng.uniform(-1., 1.) for _ in range(nx)] for _ in range(ny)]

    def axis(n):
        for index in range(SIZE):
            t = (index + .5) * n / SIZE
            k = int(t)
            d = t - k
            yield k, (k+1) % n, d*d*(3.-2.*d)

    horizontal = list(axis(nx))
    for y, yy, s in axis(ny):
        row = [a+(b-a)*s for a, b in zip(table[y], table[yy])]
        for x, xx, t in horizontal:
            yield row[x]+(row[xx]-row[x])*t


def stamp(field, x, y, radius, amount):
    # Round profile with a centred crest, wrapped at the tile boundary.
    extent = math.ceil(radius)
    for j in range(math.floor(y)-extent, math.floor(y)+extent+1):
        q = ((j+.5-y)/radius)**2
        if q>=1.:
            continue
        row = (j%SIZE)*SIZE
        for k in range(math.floor(x)-extent, math.floor(x)+extent+1):
            t = q+((k+.5-x)/radius)**2
            if t<1.:
                n = row + k%SIZE
                field[n] = max(field[n], amount*(1.-t))


def scars(rng, count, max_length, grain):
    # Chisel nicks, dragged scratches or longitudinal splits. Both ends
    # taper, with a small drift in direction over the stroke.
    marks = [0.]* (SIZE*SIZE)
    for _ in range(count):
        x, y = rng.random()*SIZE, rng.random()*SIZE
        angle = rng.uniform(-grain, grain)
        depth = rng.uniform(.31, 1.)
        width = rng.uniform(.87, 2.27)
        length = int(4.+max_length*rng.random()**2)
        for i in range(length):
            f = math.sin(math.pi*(i+.5)/length)
            stamp(marks,x,y,.57+width*f,depth*(.32+.68*f))
            angle += rng.uniform(-.19,.19)*min(1.,grain)
            x += math.cos(angle)
            y += math.sin(angle)
    return marks


def forge(rng):
    # Broad planishing blows, rims, individual corrosion pits and the
    # much finer file marks that catch light along worked iron and bronze.
    blows = [0.]*(SIZE*SIZE)
    pits = [0.]*(SIZE*SIZE)
    marks = scars(rng, 196, 72, math.pi)
    for _ in range(345):
        stamp(blows,rng.random()*SIZE,rng.random()*SIZE,rng.uniform(8.,36.),rng.uniform(.26,1.))
    for _ in range(225):
        x,y = rng.random()*SIZE,rng.random()*SIZE
        for _ in range(rng.randrange(3,16)):
            stamp(pits,x+rng.gauss(0.,6.),y+rng.gauss(0.,6.),rng.uniform(1.,4.7),rng.uniform(.35,1.))
    fields = (noise(rng,5),noise(rng,33),noise(rng,113),noise(rng,9,223))
    for i,(a,b,c,d) in enumerate(zip(*fields)):
        scar,pit,hammer = marks[i],pits[i],blows[i]
        bloom = min(1.,max(0., (a+.42*b+.19*c-.39)*2.76))
        scale = min(1.,.69*bloom+.93*pit)
        shine = .32*scar+.25*hammer
        noise_grain = rng.uniform(-1.,1.)
        yield (-1.96*hammer-.84*scar-1.43*pit+.391*b+.271*c+.081*d+.097*noise_grain,
               .55+.13*a+.118*b+.081*c+.054*d-.367*scale-.191*scar-.109*hammer+.06*noise_grain,
               .344+.081*b+.072*c+.068*d+.428*scale+.092*scar-.145*shine)


def brocade(rng):
    # Couch paired threads around interlaced lozenges, lobed leaves and
    # central quatrefoils. The gold thread is laid over the plain weave.
    yarn = [0.]*(SIZE*SIZE)
    def stitch(path, thickness=2.85, strength=1.):
        # Sample arc length rather than the curve parameter so the
        # small transverse tie-downs keep equal spacing around tight bends.
        distance=0.
        u,v=path(0.)
        for i in range(1,1025):
            x,y=path(i/1024.)
            distance+=math.hypot(x-u,y-v)
            raised=.84+.16*math.cos(distance*math.tau/7.)
            stamp(yarn,x,y,thickness,raised*strength)
            u,v=x,y

    def medallion(cx,cy,r,offset):
        def petal(t,scale):
            a=math.tau*t
            radius=scale*r*(.713+.259*math.cos(4.*a+offset))
            return cx+radius*math.sin(a),cy+radius*math.cos(a)
        stitch(lambda t:petal(t,1.),4.)
        stitch(lambda t:petal(t,.88),2.12,.91)
        stitch(lambda t:petal(t,.385),3.12)
        stamp(yarn,cx,cy,9.,1.)
        for j in range(4):
            a=j*math.pi/2.-offset*.25
            x,y=math.sin(a),math.cos(a)
            def leaf(t):
                b=t*math.tau
                pitch=r*(.58+.194*math.cos(b))
                side=.092*r*math.sin(b)
                return cx+x*pitch+y*side,cy+y*pitch-x*side
            stitch(leaf,2.54,.94)
    medallion(256.,256.,151.,0.)
    medallion(0.,0.,124.,math.pi)
    for sign in (-1,1):
        for radius in (0.,13.):
            def cross(t):
                x=SIZE*t
                return x,sign*(x-256.)+radius+8.*math.sin(8.*math.pi*t)
            stitch(cross,3.12)
    for x,y in ((256.,6.5),(0.,262.5)):
        def bezel(t):
            return x+24.*math.cos(t*math.tau),y+24.*math.sin(t*math.tau)
        stitch(bezel,3.4)
        stamp(yarn,x,y,8.3,1.)
    for thread,fuzz in zip(yarn,noise(rng,162)):
        yield 1.31*thread+.045*fuzz,thread*(1.+.082*fuzz),.829-.388*thread+.039*fuzz


def oak(rng):
    # Long grain, hard latewood, open pores, rays and knots. Bend pre-existing
    # growth lines around each knot instead of stamping circles over the grain.
    marks = scars(rng, 81, 124, .081)
    knots = [(rng.random(), rng.random(), rng.uniform(.021, .047)) for _ in range(7)]
    fields = (noise(rng, 4, 6), noise(rng, 8, 22), noise(rng, 18, 155), noise(rng, 67, 224))
    for i, (a, b, c, d) in enumerate(zip(*fields)):
        y, x = divmod(i, SIZE)
        u, v = (x+.5)/SIZE, (y+.5)/SIZE
        grain = 32.*v + 1.84*a + .255*b + .052*c + .021*d
        knot = ring = heart = 0.
        for cx, cy, r in knots:
            dv = ((v-cy+.5) % 1. - .5)/r
            if abs(dv) > 5.:
                continue
            du = ((u-cx+.5) % 1. - .5)/(r*1.71)
            q = du*du + dv*dv
            if q < 36.:
                grain -= 1.31*dv*math.exp(-q*.159)
                radius = math.sqrt(q)
                knot += math.exp(-q*1.57)
                # Annual rings turn around the knot, interrupted by a
                # tapered heart check and joined by the straight fibres.
                ring += math.exp(-q*.74)*(.5+.5*math.cos(22.*radius+1.22*c))**2
                heart += math.exp(-q*.82)*max(0.,1.-abs(dv+.29*du+.033*d)*14.)
        late = (.5+.5*math.sin(math.tau*grain))**5
        fleck = max(0., -d*.64-c*.52-.31)
        ray = max(0., .57*d+.37*c-.35)
        cut = marks[i]
        ridge = .227*c+.086*d-.32*late-.36*fleck-.47*ring-.72*heart-.68*cut
        yield (ridge+.28*b-.6*knot,
               .61+.091*a+.084*b+.114*c+.072*d-.238*late-.317*knot-.353*fleck+.247*ray-.378*ring-.32*heart-.30*cut,
               .439+.115*b+.092*c+.135*late+.15*fleck+.157*cut+.16*ring)


def weave(rng):
    # Alternating over/under threads with unequal warp and weft.
    fields = (noise(rng, 9), noise(rng, 131, 11), noise(rng, 11, 123))
    for i, (pile, warp, weft) in enumerate(zip(*fields)):
        y, x = divmod(i, SIZE)
        u = (x+.5)*74./SIZE + .36 + .063*pile + .039*warp
        v = (y+.5)*66./SIZE + .40 + .054*pile + .048*weft
        even = math.sin(u*math.pi)*math.sin(v*math.pi)
        a, b = abs(math.sin(u*math.pi)), abs(math.sin(v*math.pi))
        blend = .5+.5*math.tanh(4.8*even)
        thread = b+(a-b)*blend
        fibre = weft+(warp-weft)*blend
        lint = rng.uniform(-1.,1.)
        h = (.58*thread+.21*abs(even))*(1.+.189*fibre)+.077*lint
        yield h, .30+.368*h+.069*pile+.062*fibre+.044*lint, .784+.14*(1.-thread)+.05*warp


def stone(rng):
    # Fractures follow folded strata. Pitted faces, exposed inclusions and
    # rust-coloured weathering are carried by each rock's vertex tint.
    fields = (noise(rng, n) for n in (4, 11, 29, 67, 157))
    marks = scars(rng, 151, 38, math.pi)
    for i,(a, b, c, d, e) in enumerate(zip(*fields)):
        cut = marks[i]
        grain = rng.uniform(-1.,1.)
        cleft = abs(a+.406*b+.16*c+.051*d+.018*e)
        split = max(0.,1.-cleft*23.)
        pores = max(0.,.76*e+.50*d+.33*grain-.59)
        vein = max(0.,1.-abs(a-.21+.19*b+.064*c+.023*d)*29.)
        h = 3.36*a + 1.52*b + .69*c + .393*d + .206*e + .106*grain
        yield (h-1.18*split-1.73*pores-1.34*cut,
               .513+.087*a+.105*b+.128*c+.102*d+.071*e+.055*grain-.339*split-.65*pores+.171*vein-.223*cut,
               .766-.111*a+.063*d+.046*e+.094*split+.182*pores)


def ornament(rng):
    # Polished calcite bands over an irregularly tooled substrate.
    fields = (noise(rng, n) for n in (4, 9, 23, 58, 177))
    for a, b, c, d, e in zip(*fields):
        strata = a+.54*b+.218*c+.072*d+.031*e
        vein = max(0.,1.-abs(strata)*18.)
        fine = max(0.,1.-abs(strata-.137-.086*c)*49.)
        rind = max(0.,1.-abs(strata+.124)*7.)
        hair = rng.uniform(-1.,1.)
        yield (.49*c+.391*d+.115*e+.061*hair-.19*vein,
               .533+.094*b+.077*c+.038*d+.024*hair-.282*vein-.212*fine+.163*rind,
               .322+.115*b+.073*c+.084*e+.049*hair+.079*vein)


def pack(generator, seed):
    # Height is in texels. Wrap both derivatives to produce no border rim.
    n = SIZE*SIZE
    data = bytearray(struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, SIZE, SIZE, 32, 40))
    data.extend(bytes(n*4))
    heights = []
    def quant(x):
        return max(0, min(255, round(255.*x)))
    for i, (h, b, a) in enumerate(generator(random.Random(seed))):
        heights.append(h)
        data[18+4*i] = quant(b)
        data[21+4*i] = quant(a)
    if len(heights) != n:
        raise ValueError("Incomplete material tile")
    for i in range(n):
        x = i % SIZE
        dx = heights[i-1 if x else i+SIZE-1] - heights[i+1 if x<SIZE-1 else i+1-SIZE]
        dy = heights[i-SIZE] - heights[(i+SIZE)%n]
        scale = .5 / math.sqrt(4.+dx*dx+dy*dy)
        # TGA stores blue, green, red, alpha.
        data[20+4*i] = quant(.5+dx*scale)
        data[19+4*i] = quant(.5+dy*scale)
    return data


TILES = (("T_RavenOak", oak), ("T_RavenWeave", weave),
         ("T_RavenStone", stone), ("T_RavenOrnament", ornament),
         ("T_RavenForge", forge), ("T_RavenBrocade", brocade))


def build(ue, directory, destination):
    assets = ue.EditorAssetLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    result = []
    for index, (name, generator) in enumerate(TILES):
        path = Path(directory)/(name+".tga")
        path.write_bytes(pack(generator, 7841+index))
        task = ue.AssetImportTask()
        task.filename = str(path)
        task.destination_path = destination
        task.factory = ue.TextureFactory()
        task.automated = task.replace_existing = True
        task.save = False
        tools.import_asset_tasks([task])
        tile = assets.load_asset(f"{destination}/{name}")
        if not isinstance(tile, ue.Texture2D):
            raise RuntimeError("Castle texture import failed for " + name)
        tile.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        tile.set_editor_property("srgb", False)
        result.append(tile)
    return result


def check():
    for idx, (name, generator) in enumerate(TILES):
        raw = pack(generator, 7841+idx)
        assert len(raw)==18+SIZE*SIZE*4
        assert struct.unpack_from("<HHBB", raw, 12)==(SIZE, SIZE, 32, 40)
        for channel in range(4):
            values = raw[18+channel::4]
            assert max(values)-min(values)>31, (name, channel)
            if channel in (1, 2):
                assert abs(sum(values)/len(values)-127.5)<2.
            for stride, starts in ((1, range(0,len(values),SIZE)),(SIZE,range(SIZE))):
                edge = sum(abs(values[i]-values[i+(SIZE-1)*stride]) for i in starts)
                interior = sum(abs(values[i]-values[i-stride]) for i in range(len(values))
                               if (i//stride)%SIZE)
                assert edge*(SIZE-1)<interior*2., (name, channel, stride)
        assert all((a-127.5)**2 + (b-127.5)**2 < 128.5**2
                   for a,b in zip(raw[19::4],raw[20::4]))
        print(name, "normal, tone, roughness and wrapping passed")


if __name__ == "__main__":
    check()
