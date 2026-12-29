"""Cook mobile water without scene captures, scene-depth reads or per-frame CPU mesh updates."""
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
return saturate(.19 + .54*Bank.g + .50*glancing*glancing + .12*Moon);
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
// A full texel-field repeat in six seconds. Keep the bed stationary
// while the surface drifts toward the southern mouth of the canal.
float drift = Clock/6.;
float4 a = Texture2DSample(Ripples, RipplesSampler, q+float2(0.,drift));
float4 b = Texture2DSample(Ripples, RipplesSampler,
             float2(q.x*.92+q.y*.52,q.y*.92-q.x*.52)*1.81 + .048*a.rg + fineSlope*.26 + float2(-drift,drift));
// Keep short capillary highlights on the calm margin.
float2 detailSlope = (.60+.40*rippleGain)*((a.rg-.5)*float2(.129,.202)+(b.rg-.5)*float2(.046,.083));
slope += detailSlope;
fineSlope += detailSlope;
float3 normalWS = normalize(float3(-slope,1.));
float3 ray = reflect(-Eye.xyz,normalWS);
float fresnel = .04 + .96*pow(1.-saturate(abs(dot(Eye.xyz,normalWS))),5.);
float shoal = 1.-smoothstep(.02,.97,Bank.g);
float veil = saturate(.087+.86*shoal+.06*(a.g+b.r-1.));
float3 lagoon = lerp(float3(.005,.079,.102),float3(.062,.289,.220),veil);
float3 dark = lerp(float3(.001,.010,.026),float3(.005,.059,.093),veil);
// Project a displaced gravel pattern into the shallows without scene capture.
float4 stones = Texture2DSample(Ripples, RipplesSampler, q+.077*fineSlope-.055*Eye.xy);
float focus = saturate(.64*stones.b+.56*b.b);
float3 floorTint = lerp(float3(.35,.45,.28),float3(.011,.067,.097),Moon);
float3 bed = lerp(lagoon,dark,Moon)
    + shoal*floorTint*(stones.a*.31+focus*focus*.77);
float canopy = smoothstep(.03,.34,ray.z+.29*(b.g-.5));
float3 sky = lerp(float3(.23,.50,.78),float3(.022,.060,.152),Moon);
float3 horizon = lerp(float3(.095,.187,.147),float3(.010,.026,.053),Moon);
// Steep facets can reflect back into the water instead of the tree line.
float below = Bank.r*smoothstep(.01,.28,-ray.z);
horizon = lerp(horizon,bed*.48,below);
float3 color = lerp(bed,lerp(horizon,sky,canopy),saturate(.09+fresnel));
float3 sunDir = normalize(float3(-.55,.384,.743));
float3 moonDir = normalize(float3(.87,-.29,.395));
float sun = saturate(dot(ray,sunDir));
float moon = saturate(dot(ray,moonDir));
color += float3(1.,.90,.65)*(1.-Moon)*(.27*pow(sun,32.)+2.4*pow(sun,295.));
color += float3(.70,.86,1.)*Moon*(.31*pow(moon,29.)+2.95*pow(moon,310.));
// Reflections of warm lights near the crossings, broken up by the ripples.
float2 streak = saturate(1.-abs(ray.x-float2(-.36,.18))*float2(19.,23.));
float lamp = dot(streak,streak)*saturate(1.-abs(ray.z-.22)*5.5);
color += float3(1.,.36,.066)*Moon*lamp*lamp*(.06+.85*(1.-Bank.b));
float waterline = 1.-smoothstep(.015,.13,abs(Bank.g-.13+.11*(b.g-.5)));
float lace = waterline*smoothstep(.56,.89,.68*b.b+.54*a.g);
color = lerp(color,lerp(float3(.56,.72,.67),float3(.067,.115,.17),Moon),lace*.57);
return color*lerp(.37,1.,Bank.b);
"""


# The sea mesh is sampled from the streamed terrain's 4 m lattice. Keep
# wavelengths at least five cells long. Frequencies are integer cycles per
# 256 m tile and per 18 s loop so that phase never depends on world origin.
SEA_PERIOD = 18.
SEA_TILE = 256.
# amplitude (cm), cycles X, cycles Y, temporal cycles
SWELLS = ((15., 5, 2, 3), (9., -3, 7, 4), (5., 8, -7, 5))
heights, east, north, cycles = zip(*SWELLS)
SEA_COORD = f"""
float tick = Clock / {SEA_PERIOD:.1f};
float3 phase = 6.2831853 * (UV.x*{vector(east)} + UV.y*{vector(north)}
                           - tick*{vector(cycles)});
float exposure = smoothstep(.18,.54,Bank.g)*(1.-Bank.r);
"""
SEA_DISPLACEMENT = SEA_COORD + f"""
return float3(0.,0.,dot(sin(phase),{vector(heights)})*exposure);
"""


def gradient(direction):
    return vector([h*math.tau*d/(100.*SEA_TILE) for h,d in zip(heights,direction)])


# Bank.r marks the separate distant horizon. The near sheet fades into
# exactly that colour before it can leave the terrain streaming radius.
SEA_OPACITY = """
if (Bank.r > .5) return smoothstep(15500.,22000.,ViewDepth);
float glance = 1.-saturate(abs(Eye.z));
float body = .32+.66*smoothstep(.13,.66,Bank.g);
return saturate(body+.48*glance*glance+.11*Moon);
"""
SEA_LIGHT = """
float3 haze = lerp(float3(.215,.385,.493),float3(.022,.056,.103),Moon);
if (Bank.r > .5) return haze;
""" + SEA_COORD + f"""
float3 waves = cos(phase);
float2 slope = float2(dot(waves,{gradient(east)}),dot(waves,{gradient(north)}))*exposure;
""" + """
// Two scales of moving capillary waves and a slower modulation of gusts.
// All three transformations wrap onto whole repeats at every tile edge.
float4 gust = Texture2DSample(Ripples,RipplesSampler,
    float2(3.*UV.x-2.*UV.y,2.*UV.x+3.*UV.y)-float2(tick,0.));
float4 a = Texture2DSample(Ripples,RipplesSampler,
    float2(16.*UV.x+9.*UV.y,16.*UV.y-9.*UV.x)-float2(tick,2.*tick)+.062*gust.rg);
float4 b = Texture2DSample(Ripples,RipplesSampler,
    float2(53.*UV.x-29.*UV.y,29.*UV.x+53.*UV.y)+float2(tick,-3.*tick)+.053*a.gr);
float nearby = 1.-smoothstep(3500.,20000.,ViewDepth);
float chop = (.07+.18*gust.g)*(.28+.72*exposure);
slope += chop*((a.rg-.5)+.56*nearby*(b.gr-.5));
float3 n = normalize(float3(-slope,1.));
float3 ray = reflect(-Eye.xyz,n);
float fresnel = .028+.972*pow(1.-saturate(abs(dot(n,Eye.xyz))),5.);
float shoal = 1.-smoothstep(.16,.67,Bank.g+.038*(gust.r-.5));
float3 green = float3(.036,.292,.237);
float3 blue = float3(.004,.048,.089);
float3 bed = lerp(blue,green,shoal);
bed += float3(.10,.18,.11)*shoal*(.48*a.a+b.b*b.b)*nearby;
bed *= lerp(float3(1.,1.,1.),float3(.10,.22,.39),Moon);
float3 sky = lerp(float3(.112,.322,.555),float3(.008,.018,.060),Moon);
float3 reflected = lerp(haze,sky,smoothstep(.03,.73,ray.z));
float3 water = lerp(bed,reflected,.09+.91*fresnel);
float sun = saturate(dot(ray,normalize(float3(-.55,.384,.743))));
float moon = saturate(dot(ray,normalize(float3(.87,-.29,.395))));
water += (1.-Moon)*float3(1.,.87,.60)*(.31*pow(sun,22.)+nearby*2.1*pow(sun,260.));
water += Moon*float3(.60,.80,1.)*(.24*pow(moon,36.)+nearby*2.6*pow(moon,320.));
// A broken, advancing line of foam over the first metre of depth. Bank.b
// encodes a finer range than Bank.g, allowing thin crests on steep banks.
float wash = Bank.b + .115*(a.r-.5)+.074*(gust.g-.5)+.045*waves.x;
float swash = 1.-smoothstep(.024,.18,abs(wash-.445));
float froth = swash*smoothstep(.27,.90,.36*b.b+.34*a.b+.55*b.r);
float3 foam = lerp(float3(.70,.85,.82),float3(.080,.143,.204),Moon);
water = lerp(water,foam,froth*.95*nearby);
return lerp(water,haze,smoothstep(21000.,51000.,ViewDepth));
"""

# 8 m UVs for the flowing river. Clock is a ratio of the same 18 s loop.
STREAM_LIGHT = """
float tick = Clock/18.;
float4 a = Texture2DSample(Ripples,RipplesSampler,UV-float2(0.,tick));
float4 b = Texture2DSample(Ripples,RipplesSampler,
    float2(2.*UV.x-UV.y,UV.x+2.*UV.y)+float2(tick,-3.*tick)+.046*a.rg);
float2 slope = .126*(a.rg-.5)+.069*(b.gr-.5);
float3 n = normalize(float3(-slope,1.));
float3 ray = reflect(-Eye.xyz,n);
float fresnel = .032+.968*pow(1.-saturate(abs(dot(n,Eye.xyz))),5.);
float shallow = 1.-smoothstep(.05,.92,Bank.g);
float3 body = lerp(float3(.011,.104,.108),float3(.106,.306,.204),shallow);
body += float3(.17,.21,.10)*shallow*(.3*a.a+.7*b.b*b.b);
float3 horizon = lerp(float3(.052,.112,.082),float3(.38,.58,.73),smoothstep(.02,.27,ray.z));
float3 water = lerp(body,horizon,.065+.935*fresnel);
water *= lerp(float3(1.,1.,1.),float3(.08,.20,.39),Moon);
float sun = saturate(dot(ray,normalize(float3(-.55,.384,.743))));
float moon = saturate(dot(ray,normalize(float3(.87,-.29,.395))));
water += float3(1.,.88,.62)*(1.-Moon)*1.6*pow(sun,248.);
water += float3(.50,.74,1.)*Moon*1.9*pow(moon,286.);
float froth = (.25*shallow+.61*Bank.r*(1.-Bank.b))*smoothstep(.54,.94,a.b*.7+b.r*.45);
return lerp(water,lerp(float3(.70,.82,.77),float3(.094,.15,.21),Moon),froth);
"""
STREAM_OPACITY = """
float glance = 1.-saturate(abs(Eye.z));
return saturate(.21+.48*Bank.g+.46*glance*glance+.12*Moon);
"""
FALL_LIGHT = """
// Stretch the texture across the flow, adding drifting veils of spray
// around narrower, faster ribbons of water.
float tick = Clock/18.;
float4 veil = Texture2DSample(Ripples,RipplesSampler,
    float2(2.*UV.x,.5*UV.y-6.*tick));
float4 jet = Texture2DSample(Ripples,RipplesSampler,
    float2(5.*UV.x,UV.y-16.*tick)+.055*veil.rg);
float comb = saturate(.63*veil.r+.53*jet.g-.08);
float bubbles = smoothstep(.27,.81,comb+.16*jet.b+.12*veil.b);
float3 water = lerp(float3(.032,.161,.179),float3(.70,.84,.85),bubbles);
return water*lerp(float3(1.,1.,1.),float3(.10,.21,.35),Moon);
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
        return texture

    # Build the masks once. Texture-object expressions are graph-local.
    ripple_texture = mask("T_RavenRippleField", ripple_field())
    wind_texture = mask("T_RavenWind", wind_field())

    def surface(name, light, opacity, opacity_inputs, displacement=None):
        path = f"{folder}/{name}"
        mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
            name, folder, ue.Material, ue.MaterialFactoryNew())
        if not mat:
            raise RuntimeError("Could not create " + path)
        editor.delete_all_material_expressions(mat)
        mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
        mat.set_editor_property("two_sided", True)
        if name in ("M_River", "M_Waterfall"):
            editor.set_material_usage(mat, ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)

        def image(texture):
            tex = node(mat, ue.MaterialExpressionTextureObject)
            tex.set_editor_property("texture", texture)
            tex.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
            return tex

        clock = node(mat, ue.MaterialExpressionTime)
        clock.set_editor_property("override_period", True)
        clock.set_editor_property("period", PERIOD if name == "M_RavenCanal" else SEA_PERIOD)
        night = node(mat, ue.MaterialExpressionScalarParameter)
        night.set_editor_property("parameter_name", ue.Name("CanalNight"))
        night.set_editor_property("default_value", 0.)
        pins = dict(UV=node(mat, ue.MaterialExpressionTextureCoordinate), Clock=clock,
                    Moon=night, Ripples=image(ripple_texture))
        if name != "M_Waterfall":
            pins.update(Bank=node(mat, ue.MaterialExpressionVertexColor),
                        Eye=node(mat, ue.MaterialExpressionCameraVectorWS))
        if name == "M_RavenCanal":
            pins["WindMap"] = image(wind_texture)
        if name == "M_OpenSea":
            pins["ViewDepth"] = node(mat, ue.MaterialExpressionPixelDepth)

        def custom(target, kind, code, labels):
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

        prop, types = ue.MaterialProperty, ue.CustomMaterialOutputType
        if displacement:
            custom(prop.MP_WORLD_POSITION_OFFSET, types.CMOT_FLOAT3, displacement, ("UV","Clock","Bank"))
        custom(prop.MP_OPACITY, types.CMOT_FLOAT1, opacity, opacity_inputs)
        custom(prop.MP_EMISSIVE_COLOR, types.CMOT_FLOAT3, light, tuple(pins))
        editor.recompile_material(mat)
        print("WATER_MATERIAL_SUCCESS", path)

    depth_inputs = ("Eye","Bank","Moon")
    surface("M_RavenCanal", LIGHT, OPACITY, depth_inputs, DISPLACEMENT)
    surface("M_OpenSea", SEA_LIGHT, SEA_OPACITY, depth_inputs+("ViewDepth",), SEA_DISPLACEMENT)
    surface("M_River", STREAM_LIGHT, STREAM_OPACITY, depth_inputs)
    surface("M_Waterfall", FALL_LIGHT, "return .72+.09*Moon;", ("Moon",))
    print("RAVEN_CANAL_MATERIAL_SUCCESS", folder)
