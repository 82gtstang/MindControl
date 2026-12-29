"""Build Ravenshollow's moving canal and harbor. No scene capture, depth lookup or per-frame CPU mesh update."""
import math
from pathlib import Path
import random
import struct


def ripple_field(size=256):
    """Tileable slope field in RG, refracted light in B, riverbed gravel in A. Uncompressed top-origin TGA."""
    data = bytearray(struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, size, size, 32, 40))
    rng = random.Random(23)
    # Integral frequencies close both seams. Rotate the short crests away from the long ones.
    waves = [(3, 2, .30), (-1, 6, .26), (5, -4, .24), (9, 5, .19), (-6, 11, .17)]
    for _ in range(24):
        waves.append((rng.randint(-19, 19), rng.randint(4, 30), rng.uniform(.028, .087)))
    cache = []
    for a, b, strength in waves:
        phase = rng.random() * math.tau
        k = strength / math.hypot(a, b)
        row = [(math.cos(phase + math.tau * x / size) * k * a,
                math.cos(phase + math.tau * x / size) * k * b) for x in range(size)]
        cache.append((a, b, row))
    # Warp a periodic Voronoi cell boundary to suggest focused light on the bed.
    n = 9
    cells = [[(rng.uniform(.14, .86), rng.uniform(.14, .86)) for _ in range(n)] for _ in range(n)]
    def byte(t):
        return round(255 * max(0., min(1., t)))
    # A second, smaller set of gravel cells uses the same periodic indexing.
    grains = [[(rng.uniform(.16,.84),rng.uniform(.16,.84),rng.uniform(.37,1.))
               for _ in range(32)] for _ in range(32)]
    for y in range(size):
        for x in range(size):
            dx = dy = 0.
            for a, b, row in cache:
                u, v = row[(x*a + y*b) % size]
                dx += u
                dy += v
            u, v = x*n/size + .37 + .28*dx, y*n/size + .43 + .28*dy
            i, j = math.floor(u), math.floor(v)
            near = second = 9.
            for s in range(j-1, j+2):
                for r in range(i-1, i+2):
                    ox, oy = cells[s % n][r % n]
                    d = (r + ox - u)**2 + (s + oy - v)**2
                    if d < near:
                        near, second = d, near
                    elif d < second:
                        second = d
            ridge = 1. / (1. + 275. * (math.sqrt(second) - math.sqrt(near))**2)
            xx, yy = x*32/size+.18*dy, y*32/size+.16*dx
            i, j = math.floor(xx), math.floor(yy)
            gravel = .08
            for sy in range(j-1,j+2):
                for sx in range(i-1,i+2):
                    ox,oy,albedo = grains[sy%32][sx%32]
                    px,py = (xx-sx-ox)*1.73,(yy-sy-oy)*2.37
                    r = 1.-px*px-py*py
                    if r>0.:
                        gravel = max(gravel,albedo*(.20+.69*math.sqrt(r)+.31*px-.26*py))
            data.extend((byte(ridge),byte(.5+.46*dy),byte(.5+.57*dx),byte(gravel)))
    return data


# The two six-second water GLBs share one displacement. Reuse their wave
# coefficients on the curved 213 m reach instead of repeating rectangular
# tiles across the bends. Coordinates are metres. Amplitudes below are metres.
PERIOD = 6.
# The reference harbor peaked at twice the canal height. Scale its offshore
# swell fivefold without increasing the frequency or the capillary roughness.
OFFSHORE_GAIN = 2. * 5.
REACH = 213.
MAIN = ((.0205, 1.25, 2.15, 4), (.0116, -2.9, 1.3, 5), (.0052, 3.4, 3.7, 7))
WIND = (
    (0.00104371682, 13.58562138478, 5.59959584977, 4.52829083329),
    (0.00099172106, 2.04788285602, 11.98619443810, 1.78204530822),
    (0.00072852770, -7.02292007499, 8.72855745682, 6.15658470605),
    (0.00075289959, -4.31401059880, 12.80712814116, 0.21903771453),
    (0.00108027741, 11.82080433193, 2.81457746785, 3.05368219929),
    (0.00117595291, 9.44601328917, 7.20363099271, 6.21820312199),
    (0.00061978797, 11.80076160823, -3.07081327123, 0.11386801120),
    (0.00092549615, -2.34165099771, 13.54205947657, 3.16032208621),
    (0.00065323056, 0.65820392311, 11.95005682319, 5.93914653537),
    (0.00124090097, 9.90864783921, 4.41786815365, 3.47998764307),
    (0.00069632681, 8.86267569865, 10.64384908127, 1.75037746996),
    (0.00056272987, 5.23252466874, 13.73150616889, 5.49336200018),
)


def wind_field(width=128, height=2048):
    """RG and BA store the two quadrature gradients of band 11 over the whole reach."""
    pixels = bytearray(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,width,height,32,40))
    for j in range(height):
        y = (j+.5)*REACH/height-9.
        for i in range(width):
            x = ((i+.5)/width-.5)*12.4
            ux = uy = vx = vy = 0.
            for amplitude, kx, ky, phase in WIND:
                a = kx*x+ky*y+phase
                c, s = amplitude*math.cos(a), amplitude*math.sin(a)
                ux += kx*c
                uy += ky*c
                vx += kx*s
                vy += ky*s
            # TGA uses BGRA, biased and scaled to preserve small waves in UNORM.
            pixels.extend(round(255.*max(0.,min(1.,.5+5.*v))) for v in (vx,uy,ux,vy))
    return pixels


def vector(values):
    return 'float%d('%len(values) + ','.join(f'{v:.10f}' for v in values) + ')'


# Three long waves plus twelve small crests. Only the vertex shader evaluates
# the full sum. The pixel shader uses one sample of the precomputed gradients.
COORD = f"""
float2 p = float2((UV.x-.5)*12.4, UV.y*10.-9.);
float t = Clock*1.0471975512;
// R is the smoothly eased offshore weight. G is depth relative to the
// 3.1 m bed. Keep a common height and normal envelope and one clock.
float shoreFade = smoothstep(0.,.38,Bank.g);
float waveGain = lerp(1., {OFFSHORE_GAIN:.1f}, Bank.r)*shoreFade;
float3 wavePhase = p.x*{vector([v[1] for v in MAIN])}
    + p.y*{vector([v[2] for v in MAIN])} - t*float3(4.,5.,7.);
"""
DISPLACEMENT = COORD + "float h = dot(sin(wavePhase)," + vector([100.*v[0] for v in MAIN]) + ");\n"
for offset in range(0, len(WIND), 4):
    amp, kx, ky, angle = zip(*WIND[offset:offset+4])
    DISPLACEMENT += f"""h += dot(sin(p.x*{vector(kx)}+p.y*{vector(ky)}
    +{vector(angle)}-11.*t),{vector([a*100. for a in amp])});
"""
DISPLACEMENT += "return float3(0.,0.,h*waveGain);"

# The channel and harbor share one layer. No opacity crossfade at the inlet.
OPACITY = """
float glancing = 1.-saturate(abs(Eye.z));
return saturate(.34 + .54*Bank.g + .22*glancing*glancing + .11*Moon);
"""
LIGHT = COORD + """
float3 wave = cos(wavePhase);
float2 slope = float2(.025625,.044075)*wave.x + float2(-.03364,.01508)*wave.y
             + float2(.01768,.01924)*wave.z;
// The wind field was baked over the canal. Mirror its edges into the
// wider basin to avoid stretching a single texel over the open water.
float2 windUV = 1. - abs(2.*frac(.5*float2(UV.x,UV.y/21.3))-1.);
float4 windPair = (Texture2DSample(WindMap, WindMapSampler,
     clamp(windUV,float2(.004,.00025),float2(.996,.99975)))-.5)*.2;
float2 windSlope = windPair.rg*cos(11.*t) + windPair.ba*sin(11.*t);
// The smallest ripples and wind crests stay fine even on tall swells.
// Drive glints and texture lookup with the original surface roughness.
float rippleGain = (1.+Bank.r)*shoreFade;
float2 fineSlope = (slope+windSlope)*rippleGain;
slope = slope*waveGain + windSlope*rippleGain;
float2 q = p*.215;
float4 a = Texture2DSample(Ripples, RipplesSampler, q).rgba;
float4 b = Texture2DSample(Ripples, RipplesSampler,
             float2(q.x*.92+q.y*.52,q.y*.92-q.x*.52)*1.81 + .048*a.rg + fineSlope*.26);
// Keep short capillary highlights on the calm margin.
float2 detailSlope = (.60+.40*rippleGain)*((a.rg-.5)*float2(.129,.202)+(b.rg-.5)*float2(.046,.083));
slope += detailSlope;
fineSlope += detailSlope;
float3 normalWS = normalize(float3(-slope,1.));
float3 ray = reflect(-Eye.xyz,normalWS);
float fresnel = .04 + .96*pow(1.-saturate(abs(dot(Eye.xyz,normalWS))),5.);
float shoal = 1.-smoothstep(.02,.97,Bank.g);
float veil = saturate(.087+.86*shoal+.06*(a.g+b.r-1.));
float3 lagoon = lerp(float3(.0021,.0685,.0704),float3(.0232,.491,.386),veil);
float3 dark = lerp(float3(.0012,.006,.0232),float3(.0037,.122,.209),veil);
// Project a displaced gravel pattern into the shallows without scene capture.
float4 stones = Texture2DSample(Ripples, RipplesSampler, q+.077*fineSlope-.055*Eye.xy);
float focus = saturate(.64*stones.b+.56*b.b);
float3 floorTint = lerp(float3(.35,.45,.28),float3(.011,.067,.097),Moon);
float3 bed = lerp(lagoon,dark,Moon)
    + shoal*floorTint*(stones.a*.59+focus*focus*1.42);
float canopy = smoothstep(.03,.34,ray.z+.29*(b.g-.5));
float3 sky = lerp(float3(.40,.74,1.),float3(.038,.104,.255),Moon);
float3 horizon = lerp(float3(.055,.15,.036),float3(.004,.020,.046),Moon);
// Steep facets can reflect back into the water instead of the tree line.
float below = Bank.r*smoothstep(.01,.28,-ray.z);
horizon = lerp(horizon,bed*.48,below);
float3 color = lerp(bed,lerp(horizon,sky,canopy),saturate(.09+fresnel));
float3 sunDir = normalize(float3(-.55,.384,.743));
float3 moonDir = normalize(float3(.87,-.29,.395));
float sun = saturate(dot(ray,sunDir));
float moon = saturate(dot(ray,moonDir));
color += float3(1.,.90,.65)*(1.-Moon)*(.38*pow(sun,32.)+3.4*pow(sun,295.));
color += float3(.70,.86,1.)*Moon*(.35*pow(moon,29.)+3.9*pow(moon,310.));
// Reflections of warm lights near the crossings, broken up by the ripples.
float2 streak = saturate(1.-abs(ray.x-float2(-.36,.18))*float2(19.,23.));
float lamp = dot(streak,streak)*saturate(1.-abs(ray.z-.22)*5.5);
color += float3(1.,.36,.066)*Moon*lamp*lamp*(.06+.85*(1.-Bank.b));
color += float3(.015,.48,.82)*Moon*smoothstep(.087,.167,fineSlope.y+.32*fineSlope.x)*focus;
return color*lerp(.37,1.,Bank.b);
"""


def build(ue, folder, directory, node, connect, output):
    assets = ue.EditorAssetLibrary
    editor = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    def mask(name, data):
        field = Path(directory) / (name+".tga")
        field.write_bytes(data)
        task = ue.AssetImportTask()
        task.filename = str(field)
        task.destination_path = folder
        task.factory = ue.TextureFactory()
        task.automated = task.replace_existing = True
        task.save = False
        tools.import_asset_tasks([task])
        texture = assets.load_asset(f"{folder}/{name}")
        if not isinstance(texture, ue.Texture2D):
            raise RuntimeError(f"Missing canal texture {name}")
        texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("srgb", False)
        tex = node(mat, ue.MaterialExpressionTextureObject)
        tex.set_editor_property("texture", texture)
        tex.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
        return tex

    path = f"{folder}/M_RavenCanal"
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        "M_RavenCanal", folder, ue.Material, ue.MaterialFactoryNew())
    editor.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    night = node(mat, ue.MaterialExpressionScalarParameter)
    night.set_editor_property("parameter_name", ue.Name("CanalNight"))
    night.set_editor_property("default_value", 0.)
    pins = dict(UV=node(mat, ue.MaterialExpressionTextureCoordinate),
                Clock=node(mat, ue.MaterialExpressionTime),
                Bank=node(mat, ue.MaterialExpressionVertexColor),
                Eye=node(mat, ue.MaterialExpressionCameraVectorWS),
                Moon=night, Ripples=mask("T_RavenRippleField",ripple_field()),
                WindMap=mask("T_RavenWind",wind_field()))
    # Keep the shader clock bounded and loop both lighting states at exactly six seconds.
    pins["Clock"].set_editor_property("override_period", True)
    pins["Clock"].set_editor_property("period", PERIOD)
    types = ue.CustomMaterialOutputType
    prop = ue.MaterialProperty
    for target, kind, code, labels in (
        (prop.MP_WORLD_POSITION_OFFSET, types.CMOT_FLOAT3, DISPLACEMENT, ("UV","Clock","Bank")),
        (prop.MP_OPACITY, types.CMOT_FLOAT1, OPACITY, ("Eye","Bank","Moon")),
        (prop.MP_EMISSIVE_COLOR, types.CMOT_FLOAT3, LIGHT, tuple(pins))
    ):
        expr = node(mat, ue.MaterialExpressionCustom)
        expr.set_editor_property("output_type", kind)
        ports = []
        for label in labels:
            port = ue.CustomInput()
            port.set_editor_property("input_name", label)
            ports.append(port)
        expr.set_editor_property("inputs", ports)
        expr.set_editor_property("code", code)
        for label in labels:
            connect(pins[label], "", expr, label)
        output(expr, "", target)
    editor.recompile_material(mat)
    print("RAVEN_CANAL_MATERIAL_SUCCESS", path)
