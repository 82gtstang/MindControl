"""Build Ravenshollow's moving canal. No scene capture, depth lookup or per-frame CPU mesh update."""
import math
from pathlib import Path
import random
import struct


def ripple_field(size=256):
    """Tileable slope field in RG, refracted light ridges in B. Uncompressed top-origin TGA."""
    data = bytearray(struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, size, size, 24, 32))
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
            data.extend((byte(ridge), byte(.5 + .46*dy), byte(.5 + .57*dx)))
    return data


# UVs are continuous across the entire canal, in units of ten metres along the reach.
# Red fades the join to the old harbor, green is water depth, blue is bridge shade.
DISPLACEMENT = """
float2 p = float2((UV.x - .5)*12.4, UV.y*10.);
float h = 2.05*sin(dot(p,float2(1.25,2.15)) - Clock*4.18879)
        + 1.16*sin(dot(p,float2(-2.9,1.3)) - Clock*5.23599)
        +  .52*sin(dot(p,float2(3.4,3.7)) - Clock*7.33038);
return float3(0.,0.,h*Bank.r*smoothstep(0.,.38,Bank.g));
"""
OPACITY = """
float glancing = 1.-saturate(abs(Eye.z));
return Bank.r*saturate(.26 + .55*Bank.g + .24*glancing*glancing + .10*Moon);
"""
LIGHT = """
float2 p = float2((UV.x-.5)*12.4, UV.y*10.);
float2 q = p*.215;
float3 a = Texture2DSample(Ripples, RipplesSampler, q - Clock*(float2(1.,3.)/60.)).rgb;
float3 b = Texture2DSample(Ripples, RipplesSampler,
             float2(q.x*.92+q.y*.52,q.y*.92-q.x*.52)*1.81 + Clock*(float2(2.,-2.)/60.) + .048*a.rg).rgb;
float2 slope = (a.rg-.5)*.39 + (b.rg-.5)*.24;
float2 wave = cos(float2(dot(p,float2(1.25,2.15)), dot(p,float2(-2.9,1.3))) - Clock*float2(4.18879,5.23599));
slope += float2(.026,.044)*wave.x + float2(-.034,.015)*wave.y;
float3 normalWS = normalize(float3(-slope,1.));
float3 ray = reflect(-Eye.xyz,normalWS);
float fresnel = .05 + .95*pow(1.-saturate(abs(dot(Eye.xyz,normalWS))),4.);
float shoal = 1.-smoothstep(.06,.92,Bank.g);
float3 lagoon = lerp(float3(.009,.089,.103),float3(.044,.49,.378),shoal);
float3 dark = lerp(float3(.003,.014,.042),float3(.005,.125,.152),shoal);
float light = saturate(.65*a.b+.58*b.b);
float3 bed = lerp(lagoon,dark,Moon) + shoal*light*light*lerp(float3(.50,.61,.25),float3(.015,.18,.24),Moon);
// Rough canopy band reflected at grazing angles and a moving path of light broken by the waves.
float canopy = smoothstep(.04,.40,ray.z+.25*(b.g-.5));
float3 sky = lerp(float3(.40,.72,1.),float3(.045,.13,.30),Moon);
float3 horizon = lerp(float3(.055,.15,.036),float3(.004,.029,.044),Moon);
float3 color = lerp(bed,lerp(horizon,sky,canopy),saturate(.11+fresnel));
float3 sunDir = normalize(float3(-.55,.384,.743));
float3 moonDir = normalize(float3(.87,-.29,.395));
float spec = lerp(saturate(dot(ray,sunDir)),saturate(dot(ray,moonDir)),Moon);
float3 gleam = lerp(float3(1.,.90,.65),float3(.70,.86,1.),Moon);
color += gleam*(.24*pow(spec,18.) + 2.9*pow(spec,185.));
color += float3(.015,.48,.82)*Moon*smoothstep(.107,.20,slope.y+.32*slope.x)*light;
return color*lerp(.37,1.,Bank.b);
"""


def build(ue, folder, directory, node, connect, output):
    assets = ue.EditorAssetLibrary
    editor = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    field = Path(directory) / "T_RavenRippleField.tga"
    field.write_bytes(ripple_field())
    task = ue.AssetImportTask()
    task.filename = str(field)
    task.destination_path = folder
    task.factory = ue.TextureFactory()
    task.automated = task.replace_existing = True
    task.save = False
    tools.import_asset_tasks([task])
    texture = assets.load_asset(f"{folder}/T_RavenRippleField")
    if not isinstance(texture, ue.Texture2D):
        raise RuntimeError("Missing canal ripple texture")
    texture.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
    texture.set_editor_property("srgb", False)
    path = f"{folder}/M_RavenCanal"
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        "M_RavenCanal", folder, ue.Material, ue.MaterialFactoryNew())
    editor.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    field_node = node(mat, ue.MaterialExpressionTextureObject)
    field_node.set_editor_property("texture", texture)
    field_node.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    night = node(mat, ue.MaterialExpressionScalarParameter)
    night.set_editor_property("parameter_name", ue.Name("CanalNight"))
    night.set_editor_property("default_value", 0.)
    pins = dict(UV=node(mat, ue.MaterialExpressionTextureCoordinate),
                Clock=node(mat, ue.MaterialExpressionTime),
                Bank=node(mat, ue.MaterialExpressionVertexColor),
                Eye=node(mat, ue.MaterialExpressionCameraVectorWS),
                Moon=night, Ripples=field_node)
    # Whole texture repeats and full wave cycles in a minute, including on long sessions.
    pins["Clock"].set_editor_property("override_period", True)
    pins["Clock"].set_editor_property("period", 60.)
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
