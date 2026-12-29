"""Ravenshollow's six riverbank finishes. Run with plain Python to test the tiles.

UV0 = ((X + 30000) / 100, Y / 100) in metres. Vertex RGB = additional
track coverage, bank wetness and finish index (G1..G6 encoded as 0..1).
The same tangent frame (+X, +Y) is used by the photos and both baked tiles.
"""
import math
from pathlib import Path
import random
import struct


SIZE = 512


def _noise(randomizer, cells):
    """Periodic, smooth value noise at the texel centres."""
    grid = [[randomizer.uniform(-1., 1.) for _ in range(cells)] for _ in range(cells)]
    steps = []
    for i in range(SIZE):
        u = (i + .5) * cells / SIZE
        k = int(u)
        t = u - k
        steps.append((k, (k + 1) % cells, t * t * (3. - 2. * t)))
    result = []
    for a, b, v in steps:
        row = [x + v * (y - x) for x, y in zip(grid[a], grid[b])]
        result.extend(row[i] + w * (row[j] - row[i]) for i, j, w in steps)
    return result


def _gravel(rng, heights, luma, cover):
    # Scatter smooth ellipsoids in millimetre-scale sandy grit. Stamp across
    # both boundaries so each pebble keeps its contact shadow over the seam.
    for count, small, large in ((130, 4.1, 10.4), (470, 1.6, 4.1), (3150, .53, 1.63)):
        for _ in range(count):
            x, y = rng.randrange(SIZE), rng.randrange(SIZE)
            radius = rng.uniform(small, large)
            size = math.ceil(radius * 1.32)
            angle = rng.random() * math.tau
            co, si = math.cos(angle) / radius, math.sin(angle) / radius
            aspect = rng.uniform(1., 1.88)
            height = rng.uniform(.26, .59) * radius
            color = rng.uniform(.18, .84)
            for dy in range(-size, size + 1):
                base = ((y + dy) % SIZE) * SIZE
                for dx in range(-size, size + 1):
                    u, v = co * dx + si * dy, (co * dy - si * dx) * aspect
                    d = u * u + v * v
                    if d >= 1.66:
                        continue
                    i = base + (x + dx) % SIZE
                    if d >= 1.:
                        luma[i] *= .63 + .37 * (d - 1.) / .66
                        continue
                    crown = math.sqrt(1. - d)
                    if height * crown > heights[i]:
                        heights[i] = height * crown
                        luma[i] = color * (.49 + .51 * crown) + .066 * luma[i]
                        cover[i] = min(1., (1. - d) * radius + .19)


def _normal(z, i, x):
    # All heights are in texels, so symmetric differences give tangent slopes.
    dx = (z[i + (SIZE - 1 if x == 0 else -1)] -
          z[i + (1 - SIZE if x == SIZE - 1 else 1)]) * .5
    dy = (z[(i - SIZE) % len(z)] - z[(i + SIZE) % len(z)]) * .5
    scale = .5 / math.sqrt(1. + dx * dx + dy * dy)
    return .5 + dx * scale, .5 + dy * scale


def tiles():
    """2.56 m square. Grit RGBA = albedo, pebbles, patch noise, sett value.
    Relief RG and BA are two tangent-space normal XY pairs, soil and setts.
    Both TGAs are linear masks with an explicit 8-bit alpha channel.
    """
    rng = random.Random(820629)
    size = SIZE * SIZE
    clouds, islands, crumbs, flecks = (_noise(rng, k) for k in (5, 17, 61, 179))
    loam = [.0] * size
    cobble = [.0] * size
    stones = [.0] * size
    tone = [.0] * size
    patch = [.0] * size
    paving = [.0] * size
    setts = [[rng.uniform(.36, .88) for _ in range(12)] for _ in range(13)]
    courses = [(.42 * (j % 2) + rng.uniform(.12, .38)) for j in range(13)]
    average = sum(clouds) / size
    for i in range(size):
        y, x = divmod(i, SIZE)
        a, b, c, d = clouds[i] - average, islands[i], crumbs[i], flecks[i]
        grain = rng.uniform(-1., 1.)
        patch[i] = .5 + .31 * a + .23 * b + .105 * c + .043 * d
        tone[i] = .5 + .071 * a + .069 * b + .109 * c + .092 * d + .113 * grain
        loam[i] = .5 * b + .31 * c + .194 * d + .128 * grain

        # Roughly 21 x 20 cm staggered courses. Warp their edges, round
        # the bevels and vary the stone face separately from the joints.
        v = .411 + (y + .5) * 13. / SIZE + .094 * a + .043 * b + .019 * c + .009 * d
        row = math.floor(v)
        u = (x + .5) * 12. / SIZE + courses[row % 13] + .112 * b + .032 * c
        col = math.floor(u)
        face = setts[row % 13][col % 12]
        q = ((u - col - .5) * 2.09) ** 4 + ((v - row - .5) * 2.13) ** 4
        arch = math.sqrt(max(0., 1. - q))
        cobble[i] = arch * (3.4 + 1.62 * face) + .281 * c + .201 * d + .076 * grain
        paving[i] = .068 + (.27 * min(1., arch * 5.) + .73 * arch) * face
    _gravel(rng, loam, tone, stones)
    header = struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, SIZE, SIZE, 32, 40)
    grit = bytearray(header)
    relief = bytearray(header)

    def byte(value):
        return round(min(1., max(0., value)) * 255.)

    for i in range(size):
        sx, sy = _normal(loam, i, i % SIZE)
        cx, cy = _normal(cobble, i, i % SIZE)
        # Uncompressed TGA stores BGRA in that order.
        grit.extend((byte(patch[i]), byte(stones[i]), byte(tone[i]), byte(paving[i])))
        relief.extend((byte(cx), byte(sy), byte(sx), byte(cy)))
    return grit, relief


# Make the wheel tracks follow the bends even when the terrain triangulation
# is much wider than the path. Distances here and in the placement code are
# in metres relative to the town origin, not absolute centimetres.
TRACK = """
float y = UV.y;
float canalX = -25. + .28*y + .0009*y*y + 2.35*sin(y/15.5);
float side = UV.x < canalX ? -1. : 1.;
float bridgeDist = min(min(abs(y+52.),abs(y)), min(abs(y-50.),abs(y-86.)));
float pathX = canalX + side*(7.55 + .32*sin(.193*y+.5*side) + .14*sin(.47*y)
                       + 3.46*(1.-smoothstep(2.4,6.1,bridgeDist)));
float radius = length((UV-float2(-72.,-104.))/float2(38.,34.));
float canal = saturate(1.-abs(UV.x-pathX)/1.07) * smoothstep(-81.,-70.,y)
              * (1.-smoothstep(102.,110.,y)) * smoothstep(1.06,1.15,radius);
float quay = saturate(1.-abs(radius-1.126)*29.);
return float3(max(Bank.r,max(canal,quay)),Bank.g,5.*Bank.b);
"""

# The second read of the grit tile, turned and at a much larger scale,
# provides correlated clumps of bare turf and variations in grass colour.
# The vertex finish controls only tracks and shores, never an entire strip.
COVER = """
float2 broadUV = float2(.061*UV.x+.037*UV.y,.061*UV.y-.037*UV.x);
float3 field = Texture2DSample(Grit,GritSampler,broadUV).rgb;
float breakup = (field.b-.5) + .43*(field.r-.5);
float wear = Lane.x + .37*breakup;
float route = smoothstep(.05,.45,wear);
float wagon = saturate(1.-Lane.z);
float twin = 1.-smoothstep(.29,.50,abs(wear-.49));
route *= lerp(1.,.29+.71*twin,wagon);
float shore = smoothstep(.08,.96,Lane.y+.22*breakup);
float bare = max(.47*smoothstep(.16,.49,breakup),route);
return float3(max(bare,smoothstep(.06,.76,shore)),shore,saturate(.5+breakup));
"""

PAVERS = """
float paving = saturate(1.-abs(Lane.z-2.)) * smoothstep(.04,.46,Lane.x)
               * Cover.x * (1.-Cover.y);
"""

# G1 cart lane, G2 dark woodland loam, G3 worn setts, G4 pale limestone
# sand, G5 wet shingle and G6 heather track. The base hues are linear RGB.
COLOR = PAVERS + """
float woodland = saturate(1.-abs(Lane.z-1.));
float limestone = saturate(1.-abs(Lane.z-3.));
float shingle = saturate(1.-abs(Lane.z-4.));
float3 grass = Texture2DSample(Turf,TurfSampler,UV*.4).rgb;
float3 earth = Texture2DSample(Soil,SoilSampler,UV*.3125).rgb;
float3 rock = Texture2DSample(Stone,StoneSampler,UV*.47619).rgb;
float4 grain = Texture2DSample(Grit,GritSampler,UV/2.56);
float3 luma = float3(.30,.59,.11);
float greenValue = dot(grass,luma);
float3 greens = lerp(float3(.046,.081,.016),float3(.141,.156,.042),Cover.z);
greens *= .35 + 1.33*greenValue/(greenValue+.133);
greens = lerp(greens,grass*float3(.69,.89,.48),.29);
float3 track = lerp(float3(.205,.130,.072),float3(.091,.043,.020),woodland);
track = lerp(track,float3(.367,.267,.174),limestone);
track = lerp(track,float3(.339,.224,.132),shingle);
float3 silt = lerp(float3(.162,.117,.065),float3(.258,.183,.103),shingle);
float3 base = lerp(track,silt,Cover.y);
float soilValue = dot(earth,luma);
base *= (.41+1.11*soilValue/(soilValue+.124)) * (.23+1.54*grain.r);
base *= .82+.36*Cover.z;
float3 gravel = lerp(float3(.227,.192,.148),float3(.154,.175,.197),grain.b);
gravel *= (.19+1.75*grain.r)*(.89+.27*shingle-.21*woodland-.14*Cover.y);
base = lerp(base,gravel,grain.g);
float3 soilColor = lerp(greens,base,Cover.x);
float3 sett = lerp(float3(.337,.256,.166),float3(.276,.282,.285),grain.b);
sett *= (.09+1.05*grain.a) * (.68+1.07*dot(rock,luma)+.24*grain.r);
float3 seam = lerp(float3(.051,.039,.019),greens*.57,Cover.z);
sett = lerp(seam,sett,smoothstep(.07,.24,grain.a));
return lerp(soilColor,sett,paving);
"""

NORMAL = PAVERS + """
float4 surface = Texture2DSample(Relief,ReliefSampler,UV/2.56)*2.-1.;
float2 grit = lerp(TurfNormal.xy*.87,surface.rg,Cover.x);
float2 xy = lerp(grit,surface.ba,paving);
return normalize(float3(xy,sqrt(max(.025,1.-dot(xy,xy)))));
"""

ROUGHNESS = PAVERS + """
return lerp(.91-.082*Cover.x-.177*paving,.43,Cover.y);
"""


def build(ue, folder, directory, node, connect, output, grass, grass_normal, dirt, cobbles):
    assets = ue.EditorAssetLibrary
    editor = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    path = f"{folder}/M_FordGround"
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        "M_FordGround", folder, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + path)
    editor.delete_all_material_expressions(mat)
    types = ue.CustomMaterialOutputType
    prop = ue.MaterialProperty
    samplers = ue.MaterialSamplerType

    def source(texture, sampler):
        obj = node(mat, ue.MaterialExpressionTextureObject)
        obj.set_editor_property("texture", texture)
        obj.set_editor_property("sampler_type", sampler)
        return obj

    def mask(name, data):
        file = Path(directory) / (name + ".tga")
        file.write_bytes(data)
        task = ue.AssetImportTask()
        task.filename = str(file)
        task.destination_path = folder
        task.factory = ue.TextureFactory()
        task.automated = task.replace_existing = True
        task.save = False
        tools.import_asset_tasks([task])
        image = assets.load_asset(f"{folder}/{name}")
        if not isinstance(image, ue.Texture2D):
            raise RuntimeError("Missing ground texture " + name)
        image.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        image.set_editor_property("srgb", False)
        return source(image, samplers.SAMPLERTYPE_MASKS)

    def custom(kind, code, **inputs):
        expr = node(mat, ue.MaterialExpressionCustom)
        expr.set_editor_property("output_type", kind)
        ports = []
        for name in inputs:
            port = ue.CustomInput()
            port.set_editor_property("input_name", name)
            ports.append(port)
        expr.set_editor_property("inputs", ports)
        expr.set_editor_property("code", code)
        for name, value in inputs.items():
            connect(value, "RGB" if name == "TurfNormal" else "", expr, name)
        return expr

    grit_pixels, normal_pixels = tiles()
    grit = mask("T_FordGrit", grit_pixels)
    relief = mask("T_FordRelief", normal_pixels)
    uv = node(mat, ue.MaterialExpressionTextureCoordinate)
    bank = node(mat, ue.MaterialExpressionVertexColor)
    lane = custom(types.CMOT_FLOAT3, TRACK, UV=uv, Bank=bank)
    cover = custom(types.CMOT_FLOAT3, COVER, UV=uv, Lane=lane, Grit=grit)
    # Let Unreal decode the imported DirectX grass normal on each platform.
    turf_normal = node(mat, ue.MaterialExpressionTextureSample)
    turf_normal.set_editor_property("texture", grass_normal)
    turf_normal.set_editor_property("sampler_type", samplers.SAMPLERTYPE_NORMAL)
    grass_uv = custom(types.CMOT_FLOAT2, "return UV*.4;", UV=uv)
    connect(grass_uv, "", turf_normal, "")
    color = custom(types.CMOT_FLOAT3, COLOR, UV=uv, Lane=lane, Cover=cover, Grit=grit,
                   Turf=source(grass, samplers.SAMPLERTYPE_COLOR),
                   Soil=source(dirt, samplers.SAMPLERTYPE_COLOR),
                   Stone=source(cobbles, samplers.SAMPLERTYPE_COLOR))
    normal = custom(types.CMOT_FLOAT3, NORMAL, UV=uv, Lane=lane, Cover=cover,
                    Relief=relief, TurfNormal=turf_normal)
    roughness = custom(types.CMOT_FLOAT1, ROUGHNESS, Lane=lane, Cover=cover)
    output(color, "", prop.MP_BASE_COLOR)
    output(normal, "", prop.MP_NORMAL)
    output(roughness, "", prop.MP_ROUGHNESS)
    editor.recompile_material(mat)
    print("FORD_GROUND_MATERIAL_SUCCESS", path)


def check():
    """Exercise the commandlet's exact pixel generator on a machine without Unreal."""
    grit, relief = tiles()
    for data in (grit, relief):
        assert struct.unpack_from("<HHBB", data, 12) == (SIZE, SIZE, 32, 40)
        assert len(data) == 18 + SIZE * SIZE * 4
        for channel in range(4):
            values = data[18 + channel::4]
            assert min(values) < 40 and max(values) > 215
            # A wrap must be comparable to ordinary neighbouring texels.
            for stride, starts in ((1, range(0, len(values), SIZE)), (SIZE, range(SIZE))):
                seam = sum(abs(values[i] - values[i + (SIZE-1)*stride])
                           for i in starts)
                interior = sum(abs(values[i] - values[i-stride])
                               for i in range(len(values)) if (i // stride) % SIZE)
                assert seam * (SIZE - 1) < interior * 1.6
    for x, y in ((2, 1), (0, 3)):  # TGA offsets for R/G and B/A
        for k in (x, y):
            values = relief[18 + k::4]
            assert 126.5 < sum(values) / len(values) < 128.5
        assert all((a - 127.5)**2 + (b - 127.5)**2 < 128.5**2
                   for a, b in zip(relief[18+x::4], relief[18+y::4]))
    print("Ford ground passed both tile seams, texture range and two tangent normal checks")


if __name__ == "__main__":
    check()
