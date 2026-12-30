"""Generate Ravenhollow's four wrapping material masks for the Android cook.
Uses only the standard library supplied with Unreal's Python interpreter.

Each RGBA tile stores a tangent normal XY, linear tone and roughness. Derive
the relief from the same surface as the tone so that highlights follow the
grain. Rerun with plain Python to check the four tiles without the editor.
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


def oak(rng):
    # Long grain, hard latewood, open pores, rays and knots. Bend pre-existing
    # growth lines around each knot instead of stamping circles over the grain.
    knots = [(rng.random(), rng.random(), rng.uniform(.012, .028)) for _ in range(5)]
    fields = (noise(rng, 4, 6), noise(rng, 8, 22), noise(rng, 18, 155), noise(rng, 67, 224))
    for i, (a, b, c, d) in enumerate(zip(*fields)):
        y, x = divmod(i, SIZE)
        u, v = (x+.5)/SIZE, (y+.5)/SIZE
        grain = 32.*v + 1.84*a + .255*b + .052*c + .021*d
        knot = 0.
        for cx, cy, r in knots:
            dv = ((v-cy+.5) % 1. - .5)/r
            if abs(dv) > 5.:
                continue
            du = ((u-cx+.5) % 1. - .5)/(r*1.71)
            q = du*du + dv*dv
            if q < 36.:
                grain -= 1.31*dv*math.exp(-q*.159)
                knot += (.74+.26*math.cos(8.*q))*math.exp(-q*1.08)
        late = (.5+.5*math.sin(math.tau*grain))**5
        fleck = max(0., -d*.64-c*.52-.31)
        ray = max(0., .57*d+.37*c-.35)
        ridge = .19*c + .08*d - .26*late - .34*fleck
        yield (ridge+.28*b-.6*knot,
               .58+.087*a+.064*b+.082*c+.056*d-.198*late-.51*knot-.32*fleck+.22*ray,
               .435+.106*b+.08*c+.125*late+.15*fleck)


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
    for a, b, c, d, e in zip(*fields):
        grain = rng.uniform(-1.,1.)
        cleft = abs(a+.406*b+.16*c+.051*d+.018*e)
        split = max(0.,1.-cleft*23.)
        pores = max(0.,.76*e+.50*d+.33*grain-.59)
        vein = max(0.,1.-abs(a-.21+.19*b+.064*c+.023*d)*29.)
        h = 3.36*a + 1.52*b + .69*c + .393*d + .206*e + .106*grain
        yield (h-.798*split-1.37*pores,
               .513+.087*a+.105*b+.128*c+.102*d+.071*e+.055*grain-.29*split-.55*pores+.155*vein,
               .766-.111*a+.063*d+.046*e+.094*split+.182*pores)


def ornament(rng):
    # Polished calcite bands over an irregularly tooled substrate. The metal
    # finish uses the fine dimple relief with a much shorter physical period.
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
         ("T_RavenStone", stone), ("T_RavenOrnament", ornament))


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
