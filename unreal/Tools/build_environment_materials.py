"""Create the mobile environment materials before the Android cook.

The CC0 Poly Haven sources are sparse_grass, stone_wall, dirt and
cobblestone_floor_001. Keep the downloads out of the shipped game.
"""
import hashlib
import base64
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.request import urlopen

import unreal


DESTINATION = "/Game/Environment/MindControl"
CDN = "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k"
MATERIALS = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def texture(directory, asset, channel, checksum):
    url = f"{CDN}/{asset}/{asset}_{channel}_1k.jpg"
    with urlopen(url, timeout=45) as response:
        data = response.read()
    if hashlib.sha256(data).hexdigest() != checksum:
        raise RuntimeError(f"Unexpected texture checksum for {asset}/{channel}")
    name = f"T_{asset}_{'N' if channel == 'nor_dx' else 'BaseColor'}"
    source = Path(directory) / f"{name}.jpg"
    source.write_bytes(data)
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = DESTINATION
    task.factory = unreal.TextureFactory()
    task.automated = True
    task.replace_existing = True
    task.save = False
    TOOLS.import_asset_tasks([task])
    imported = ASSETS.load_asset(f"{DESTINATION}/{name}")
    if not isinstance(imported, unreal.Texture2D):
        raise RuntimeError(f"Texture import failed: {name}")
    if channel == "nor_dx":
        imported.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        imported.set_editor_property("srgb", False)
    return imported


def material(name):
    path = f"{DESTINATION}/{name}"
    result = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        name, DESTINATION, unreal.Material, unreal.MaterialFactoryNew()
    )
    if not result:
        raise RuntimeError(f"Material creation failed: {path}")
    MATERIALS.delete_all_material_expressions(result)
    roughness = node(result, unreal.MaterialExpressionConstant)
    roughness.set_editor_property("r", 0.9)
    output(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    return result


def node(material_asset, kind):
    return MATERIALS.create_material_expression(material_asset, kind)


def connect(source, outlet, target, inlet):
    if not MATERIALS.connect_material_expressions(source, outlet, target, inlet):
        raise RuntimeError(f"Could not connect material input {inlet}")


def output(source, outlet, target):
    if not MATERIALS.connect_material_property(source, outlet, target):
        raise RuntimeError(f"Could not connect material property {target}")


def grass_material(color, normal):
    asset = material("M_Grass")
    position = node(asset, unreal.MaterialExpressionWorldPosition)
    # Use the same named custom-input API as the existing terrain materials.
    # ComponentMask's unnamed pin cannot be addressed as "Input" in UE 5.7.
    uv = node(asset, unreal.MaterialExpressionCustom)
    uv.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    source = unreal.CustomInput()
    source.set_editor_property("input_name", "P")
    uv.set_editor_property("inputs", [source])
    uv.set_editor_property("code", "return P.xy / 250.0;")
    connect(position, "", uv, "P")
    for image, sampler, property_name in (
        (color, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, unreal.MaterialProperty.MP_BASE_COLOR),
        (normal, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, unreal.MaterialProperty.MP_NORMAL),
    ):
        sample = node(asset, unreal.MaterialExpressionTextureSample)
        sample.set_editor_property("texture", image)
        sample.set_editor_property("sampler_type", sampler)
        connect(uv, "", sample, "")
        output(sample, "RGB", property_name)
    MATERIALS.set_material_usage(asset, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MATERIALS.recompile_material(asset)


def projected_material(color, name, size, tint=(1.,1.,1.)):
    asset = material(name)
    position = node(asset, unreal.MaterialExpressionWorldPosition)
    normal = node(asset, unreal.MaterialExpressionPixelNormalWS)
    photo = node(asset, unreal.MaterialExpressionTextureObject)
    photo.set_editor_property("texture", color)
    projection = node(asset, unreal.MaterialExpressionCustom)
    projection.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom_inputs = []
    for name in ("P", "N", "Stone"):
        custom_input = unreal.CustomInput()
        custom_input.set_editor_property("input_name", name)
        custom_inputs.append(custom_input)
    projection.set_editor_property("inputs", custom_inputs)
    projection.set_editor_property("code", """
float3 coordinates = P / TILING;
float3 weights = pow(abs(N), 4.0);
weights /= max(dot(weights, float3(1, 1, 1)), 0.001);
return float3(TINT) * (Texture2DSample(Stone, StoneSampler, coordinates.yz).rgb * weights.x
     + Texture2DSample(Stone, StoneSampler, coordinates.xz).rgb * weights.y
     + Texture2DSample(Stone, StoneSampler, coordinates.xy).rgb * weights.z);
""".replace("TILING", str(float(size))).replace("TINT", ", ".join(map(str,tint))))
    for expression, input_name in ((position, "P"), (normal, "N"), (photo, "Stone")):
        connect(expression, "", projection, input_name)
    output(projection, "", unreal.MaterialProperty.MP_BASE_COLOR)
    MATERIALS.set_material_usage(asset, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MATERIALS.recompile_material(asset)


def crown_hall_material(stone, surfaces):
    # Match tools/crown_hall/court_finishes.py. New finishes share one
    # mobile section. The existing wagon still uses the legacy surface codes.
    folder = DESTINATION + "/Medieval"
    name = "M_CrownHall"
    path = folder + "/" + name
    ASSETS.make_directory(folder)
    asset = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew())
    if not asset:
        raise RuntimeError("Could not create the Crown Hall material")
    MATERIALS.delete_all_material_expressions(asset)
    asset.set_editor_property("two_sided", True)
    tint = node(asset, unreal.MaterialExpressionVertexColor)
    coord = node(asset, unreal.MaterialExpressionTextureCoordinate)
    clock = node(asset, unreal.MaterialExpressionTime)

    def surface(prop, code, scalar=False, **ports):
        expr = node(asset, unreal.MaterialExpressionCustom)
        kind = unreal.CustomMaterialOutputType
        result_type = kind.CMOT_FLOAT1 if scalar else kind.CMOT_FLOAT3
        expr.set_editor_property("output_type", kind.CMOT_FLOAT4 if prop is None else result_type)
        pins = []
        for key in ports:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        expr.set_editor_property("inputs", pins)
        expr.set_editor_property("code", code)
        for key, (src, channel) in ports.items():
            connect(src, channel, expr, key)
        if prop is not None:
            output(expr, "", prop)
        return expr

    def source(tile, sampler=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS):
        obj = node(asset, unreal.MaterialExpressionTextureObject)
        obj.set_editor_property("texture", tile)
        obj.set_editor_property("sampler_type", sampler)
        return obj, ""

    wood, cloth, rock, trim, forged, embroidered = surfaces
    # Use one shared calculation for tangent relief, albedo and roughness.
    # Mip-dependent samples stay outside the finish branches for mobile GPUs.
    finish = surface(None, """
float k = floor(Kind * 255.0 + .5);
bool metal = k == 188. || k == 200.;
// All repeat counts are integral in a 12 m span. Adjacent undercroft
// sections can use small local UVs without introducing a seam.
float2 span = Coord / 12.;
float4 oak = Texture2DSample(Timber, TimberSampler, span*float2(9.,22.));
float4 weave = Texture2DSample(Fabric, FabricSampler, span*73.);
float4 rock = Texture2DSample(Limestone, LimestoneSampler, span*10.);
float4 decor = Texture2DSample(Ornament, OrnamentSampler, span*7.);
float4 ironwork = Texture2DSample(Forge, ForgeSampler, span*31.);
float4 stitch = Texture2DSample(Brocade, BrocadeSampler, span*29.);
// The project's CC0 stone_wall photograph has 1024 texels per side.
// Sample neighbours two texels away to follow the photographed joints.
float2 wall = span * float2(5., -5.);
float3 lum = float3(.27, .64, .09);
float l = dot(Texture2DSample(Ashlar, AshlarSampler, wall).rgb, lum);
float u = dot(Texture2DSample(Ashlar, AshlarSampler, wall + float2(.001953125, 0.)).rgb, lum);
float v = dot(Texture2DSample(Ashlar, AshlarSampler, wall - float2(0., .001953125)).rgb, lum);
float2 n = (rock.rg*2.-1.)*.13;
float tone = .905+.19*rock.b;
float rough = .674+.24*(rock.a-.75);
if(k == 8. || k == 9. || k == 24. || k == 25.) {
    n = (rock.rg*2.-1.)*.96;
    tone = (.202 + 1.57*rock.b)*(.81+.35*decor.b);
    rough = rock.a;
    if(k == 24. || k == 25.) {
        n = n*.67 + clamp(float2(l-u, l-v)*2.46, -.59, .59);
        tone = (.136 + 1.57*l/(.167+l)) * (.69+.57*rock.b);
        rough += .116*(.28-l);
    }
} else if(k == 56.) {
    n = (oak.rg*2.-1.)*float2(.51,.87);
    tone = (.181 + 1.56*oak.b)*(.85+.28*decor.b);
    rough = oak.a;
} else if(k == 72. || k == 86.) {
    // The coarser raised motif crosses the underlying warp and weft.
    // Low relief on pale cloth also keeps lettering legible on paper.
    float depth = k == 86. ? 1. : .16;
    n = (weave.rg*2.-1.)*.74 + (stitch.rg*2.-1.)*(depth*.74);
    tone = (.41+1.19*weave.b)*(.78+.38*decor.b) * (1.+depth*.37*stitch.b);
    rough = lerp(weave.a, stitch.a, depth*.88);
} else if(k == 142.) {
    n = (decor.rg*2.-1.)*.184;
    tone = .218 + 1.51*decor.b;
    rough = .14+.47*decor.a;
} else if(metal) {
    n = (ironwork.rg*2.-1.)*(k == 188. ? .46 : .91);
    tone = k == 188. ? .618+.76*ironwork.b : .277+1.41*ironwork.b;
    rough = ironwork.a + (k == 188. ? -.074 : .085);
} else if(k == 42. || k == 104. || k == 122. || k == 255.) {
    n = (decor.rg*2.-1.)*.11;
    tone = 1.;
    rough = .169+.08*decor.a;
}
return float4(n, tone, clamp(rough,.14,.96));
""", Kind=(tint, "A"), Coord=(coord, ""), Timber=source(wood), Fabric=source(cloth),
                     Limestone=source(rock), Ornament=source(trim), Forge=source(forged),
                     Brocade=source(embroidered),
                     Ashlar=source(stone, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR))
    surface(unreal.MaterialProperty.MP_BASE_COLOR, """
float k = floor(Kind * 255. + .5);
float3 dyed = Paint.rgb * Detail.z;
if(k == 86.) {
    // Worked gilt thread on a dyed field. Keep the highlights in shadow
    // when the baked contact light or the original colour is dark.
    float braid = 1.-smoothstep(.54,.79,Detail.w);
    float value = max(Paint.r,max(Paint.g,Paint.b));
    dyed = lerp(dyed, float3(.64,.382,.117) * (.12+.83*sqrt(value)), braid*.74);
} else if(k == 188. || k == 200.) {
    // Oxides collect in pits and recede over burnished spots.
    float film = smoothstep(.456,.741,Detail.w);
    float3 oxide = k == 188. ? float3(.17,.31,.21) : float3(.169,.056,.021);
    dyed = lerp(dyed, oxide * (.47+Detail.z*.38), film*.79);
} else if(k == 9. || k == 25.) {
    float mineral = smoothstep(1.13,1.63,Detail.z);
    dyed *= lerp(float3(.93,.973,1.),float3(1.102,1.049,.947),mineral);
}
return saturate(dyed);
""", Paint=(tint, ""), Kind=(tint, "A"), Detail=(finish, ""))
    surface(unreal.MaterialProperty.MP_NORMAL, """
float2 xy = Detail.xy;
return normalize(float3(xy, sqrt(max(.05,1.-dot(xy,xy)))));
""", Detail=(finish, ""))
    surface(unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
float k = floor(Kind * 255.0 + 0.5);
float fire = 2.85 + .42 * sin(Tick * 10.) + .18 * sin(Tick * 19.);
float light = k == 255. ? fire : k == 122. ? 1.42 : k == 104. ? .72 : k == 42. ? .28 : .018;
// The cave generator bakes local bounce into its stone vertex colours.
if(k == 9. || k == 25.) light += .13*Detail.z;
return Paint.rgb * light;
""", Paint=(tint, ""), Kind=(tint, "A"), Tick=(clock, ""), Detail=(finish, ""))
    surface(unreal.MaterialProperty.MP_METALLIC, """
float k = floor(Kind * 255.0 + 0.5);
float clean = 1.-smoothstep(.452,.736,Detail.w);
if(k == 86.) return .19*(1.-smoothstep(.54,.79,Detail.w));
return (k == 188. ? .78 : k == 200. ? .79 : 0.) * (.12+.88*clean);
""", scalar=True, Kind=(tint, "A"), Detail=(finish, ""))
    surface(unreal.MaterialProperty.MP_ROUGHNESS,
            "return Detail.w;", scalar=True, Detail=(finish, ""))
    MATERIALS.recompile_material(asset)
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Could not save Crown Hall material")


def raven_props_material():
    """Reviewed castle props: one painted atlas per floor, baked light in vertex colour."""
    folder = DESTINATION + "/Medieval"
    art = Path(__file__).resolve().parents[1] / "Art" / "RavenProps"
    sheets = sorted(art.glob("T_RavenProps[0-9][0-9].jpg"))
    if not sheets:
        raise RuntimeError("Missing Ravenhollow prop atlases")
    ASSETS.make_directory(folder)
    atlas = None
    for sheet in sheets:
        task = unreal.AssetImportTask()
        task.filename = str(sheet)
        task.destination_path = folder
        task.factory = unreal.TextureFactory()
        task.automated = True
        task.replace_existing = True
        task.save = False
        TOOLS.import_asset_tasks([task])
        atlas = ASSETS.load_asset(f"{folder}/{sheet.stem}")
        if not isinstance(atlas, unreal.Texture2D):
            raise RuntimeError(f"Prop atlas import failed: {sheet.name}")
        atlas.set_editor_property("never_stream", True)
        if not ASSETS.save_loaded_asset(atlas, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {sheet.name}")
    path = folder + "/M_RavenProps"
    asset = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(
        "M_RavenProps", folder, unreal.Material, unreal.MaterialFactoryNew())
    if not asset:
        raise RuntimeError("Could not create the Ravenhollow prop material")
    MATERIALS.delete_all_material_expressions(asset)
    asset.set_editor_property("two_sided", True)
    light = node(asset, unreal.MaterialExpressionVertexColor)
    picture = node(asset, unreal.MaterialExpressionTextureObjectParameter)
    picture.set_editor_property("parameter_name", unreal.Name("Atlas"))
    picture.set_editor_property("texture", atlas)
    picture.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    tile = node(asset, unreal.MaterialExpressionTextureCoordinate)
    tile.set_editor_property("coordinate_index", 0)
    detail = node(asset, unreal.MaterialExpressionTextureCoordinate)
    detail.set_editor_property("coordinate_index", 1)

    def custom(code, dtype, prop=None, **ports):
        expr = node(asset, unreal.MaterialExpressionCustom)
        expr.set_editor_property("output_type", dtype)
        pins = []
        for key in ports:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        expr.set_editor_property("inputs", pins)
        expr.set_editor_property("code", code)
        for key, (src, channel) in ports.items():
            connect(src, channel, expr, key)
        if prop is not None:
            output(expr, "", prop)
        return expr

    kind = unreal.CustomMaterialOutputType
    # Read the interpolators directly: node inputs are half precision on phones.
    paint = custom("""
float2 at = float2(Parameters.TexCoords[0].xy) + float2(Parameters.TexCoords[1].xy);
return Texture2DSample(Atlas, AtlasSampler, at).rgb + 0. * (Tile.x + Detail.x);
""", kind.CMOT_FLOAT3, Atlas=(picture, ""), Tile=(tile, ""), Detail=(detail, ""))
    # 160/255 in sRGB is neutral light in the bake.
    custom("return saturate(Paint * Light.rgb * 2.95);", kind.CMOT_FLOAT3,
           unreal.MaterialProperty.MP_BASE_COLOR, Paint=(paint, ""), Light=(light, ""))
    custom("""
float k = floor(Kind * 255. + .5);
return Paint * (k == 255. ? 2.6 : k == 122. ? 1.35 : k == 104. ? .6 : k == 42. ? .28 : .025);
""", kind.CMOT_FLOAT3, unreal.MaterialProperty.MP_EMISSIVE_COLOR, Paint=(paint, ""), Kind=(light, "A"))
    custom("""
float k = floor(Kind * 255. + .5);
return k == 188. ? .38 : k == 200. ? .32 : 0.;
""", kind.CMOT_FLOAT1, unreal.MaterialProperty.MP_METALLIC, Kind=(light, "A"))
    custom("""
float k = floor(Kind * 255. + .5);
return k == 188. ? .40 : k == 200. ? .47 : k == 142. ? .36 : (k == 42. || k == 104. || k == 122. || k == 255.) ? .28 :
       k == 56. ? .66 : (k == 72. || k == 86.) ? .9 : .74;
""", kind.CMOT_FLOAT1, unreal.MaterialProperty.MP_ROUGHNESS, Kind=(light, "A"))
    MATERIALS.recompile_material(asset)
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Could not save the Ravenhollow prop material")
    print("RAVEN_PROPS_IMPORT_SUCCESS", len(sheets))


def gate_material(iron):
    # The grille switches collision and visibility independently of the walls.
    # Its stretched instanced bars have no vertex finish code or metrical UVs.
    # Project onto their true faces at 39 cm per repeat, including the lock.
    asset = material("M_RavenGateIron")
    relief = node(asset, unreal.MaterialExpressionTextureObject)
    relief.set_editor_property("texture", iron)
    relief.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    pos = node(asset, unreal.MaterialExpressionWorldPosition)
    normal = node(asset, unreal.MaterialExpressionPixelNormalWS)
    kind = unreal.CustomMaterialOutputType

    def custom(dtype, code, **ports):
        expr = node(asset, unreal.MaterialExpressionCustom)
        expr.set_editor_property("output_type", dtype)
        pins = []
        for key in ports:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        expr.set_editor_property("inputs", pins)
        expr.set_editor_property("code", code)
        for key, source in ports.items():
            connect(source, "", expr, key)
        return expr

    data = custom(kind.CMOT_FLOAT4, """
float3 w = abs(N);
w = w*w*w*w;
w /= max(.001, w.x+w.y+w.z);
float3 p = P / 39.;
return Texture2DSample(Forge, ForgeSampler, p.yz)*w.x
     + Texture2DSample(Forge, ForgeSampler, p.xz)*w.y
     + Texture2DSample(Forge, ForgeSampler, p.xy)*w.z;
""", P=pos, N=normal, Forge=relief)
    tint = custom(kind.CMOT_FLOAT3, """
float film = smoothstep(.35,.668,Surface.a);
float3 iron = lerp(float3(.089,.092,.099),float3(.162,.059,.023),film);
return iron*(.231+1.39*Surface.b+.095*(Surface.g-Surface.r));
""", Surface=data)
    roughness = custom(kind.CMOT_FLOAT1, "return clamp(.08+Surface.a,.25,.93);", Surface=data)
    metallic = custom(kind.CMOT_FLOAT1, "return .79-.71*smoothstep(.35,.668,Surface.a);", Surface=data)
    output(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    output(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    output(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    MATERIALS.set_material_usage(asset, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MATERIALS.recompile_material(asset)
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Could not save the Ravenhollow gate material")


def fleet_material():
    # One lit draw per ship. Local UVs stay with the sailing ship as it turns.
    # Vertex RGB carries stain and livery. Alpha selects wood, cloth, fittings
    # or lanterns. Stretch the existing grain masks along each run of planking.
    asset = material("M_FleetLivery")
    asset.set_editor_property("two_sided", True)
    tint = node(asset, unreal.MaterialExpressionVertexColor)
    uv = node(asset, unreal.MaterialExpressionTextureCoordinate)
    grit = node(asset, unreal.MaterialExpressionTextureSample)
    grit.set_editor_property("texture", ASSETS.load_asset(f"{DESTINATION}/T_FordGrit"))
    grit.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    connect(uv, "", grit, "")

    def paint(prop, code, **ports):
        expr = node(asset, unreal.MaterialExpressionCustom)
        expr.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        pins = []
        for key in ports:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        expr.set_editor_property("inputs", pins)
        expr.set_editor_property("code", code)
        for key, (source, outlet) in ports.items():
            connect(source, outlet, expr, key)
        output(expr, "", prop)

    paint(unreal.MaterialProperty.MP_BASE_COLOR, """
float planks = Coord.y * 5.0;
float seam = abs(frac(planks + .5) - .5);
float antialias = clamp(fwidth(planks), .002, .25);
float groove = 1. - smoothstep(.024 - antialias, .024 + antialias, seam);
float timber = (.79 + .42 * Grain.r + .32 * (Grain.b - .5)) * (1. - .54 * groove);
float canvas = .84 + .24 * Grain.r + .08 * Grain.b;
return Paint.rgb * (Kind < .16 ? timber : (Kind < .5 ? canvas : 1.));
""", Paint=(tint, ""), Kind=(tint, "A"), Coord=(uv, ""), Grain=(grit, "RGB"))
    paint(unreal.MaterialProperty.MP_EMISSIVE_COLOR,
          "return Paint.rgb * (2.1 * step(.9, Kind));", Paint=(tint, ""), Kind=(tint, "A"))
    MATERIALS.recompile_material(asset)


with TemporaryDirectory() as directory:
    grass = texture(directory, "sparse_grass", "diff", "ae94f2b34597b9108eefd88217f55eccaec6d6b382e858a478ee92df90e66617")
    grass_normal = texture(directory, "sparse_grass", "nor_dx", "52bf18e78e2b24c9d0900012ba4c70ee1805fa2ddd32dfc87a7bcc127324af33")
    stone = texture(directory, "stone_wall", "diff", "390969aead48d9a10ac731a5e0af8761cc4ed89faa02ba775b913930b4398d87")
    grass_material(grass, grass_normal)
    cobble = texture(directory, "cobblestone_floor_001", "diff", "893d3e7b4506c5935cbc6aca5b914d637bd4464484bcaa5d69e2ee205bb9ae9c")
    dirt = texture(directory, "dirt", "diff", "6ce6ca7e28ed046f7f93fa60dcb29f8cf42cd5a539adc5676675acccfa34efd3")
    projected_material(stone, "M_CastleStone", 275)
    projected_material(stone, "M_RavenAshlar", 236, (.84,.81,.83))
    projected_material(cobble, "M_Cobblestone", 210)
    projected_material(dirt, "M_Dirt", 320)
    import runpy
    canal = runpy.run_path(str(Path(__file__).with_name("canal_surface.py")))
    canal["build"](unreal, DESTINATION, directory, node, connect, output)
    ford = runpy.run_path(str(Path(__file__).with_name("ford_ground.py")))
    ford["build"](unreal, DESTINATION, directory, node, connect, output,
                  grass, grass_normal, dirt, cobble)
    frontier = runpy.run_path(str(Path(__file__).with_name("frontier_ground.py")))
    frontier["build"](unreal, DESTINATION, node, connect, output, grass, grass_normal, dirt)
    fleet_material()
    finishes = runpy.run_path(str(Path(__file__).with_name("raven_finishes.py")))
    castle_surfaces = finishes["build"](unreal, directory, DESTINATION)
    crown_hall_material(stone, castle_surfaces)
    raven_props_material()
    gate_material(castle_surfaces[4])
    satchel_task = unreal.AssetImportTask()
    satchel_task.filename = str(Path(__file__).resolve().parents[1] / "Art" / "T_Satchel.png")
    satchel_task.destination_path = DESTINATION
    satchel_task.factory = unreal.TextureFactory()
    satchel_task.automated = True
    satchel_task.replace_existing = True
    satchel_task.save = False
    TOOLS.import_asset_tasks([satchel_task])
    satchel = ASSETS.load_asset(f"{DESTINATION}/T_Satchel")
    if not isinstance(satchel, unreal.Texture2D):
        raise RuntimeError("Could not import the satchel art")
    satchel.set_editor_property("never_stream", True)
    # Import the approved original fantasy-control sheet and split thumbstick art.
    ui_source = Path(__file__).resolve().parents[1] / "Art" / "FantasyControls"
    ui_checksums = {
        "T_ActionKnob": "115da0f0416094513b420415c43d389f2f084180799b9bd8663a68cfaca8ac8b",
        "T_ActionRing": "deaa4747c4f7b1b1c88e89b41195547eeff18db51d8a6ab2e994a1c06582cfe5",
        "T_FantasyControls": "5c5f88bfb50b53940b0c907914ec23d1d6f8bf74872afbc277fc7b48d639b02e",
        "T_MovementKnob": "86b36fb697ae52b876736090d024df8f7ba7d070c1b72efdf432697cb31404ee",
        "T_MovementRing": "56fedcaebafa8b2db2de480013e1c7a87694014b7db8a641c18cb59f991f1b4c"
    }
    ui_checksums["T_PokerReference"] = "19e8366f7fe0c30230192dcb3195dc774ab3e404ac5a52a7c6f99f9d70476c5c"
    # A single, fully baked 8 by 8 atlas keeps the 3-second cue off the mobile video decoder.
    ui_checksums["T_Captain01"] = "1453f8176a3d14d880dc7afbfaf64591809300e142752d7ae4837f5d0e731179"
    for ui_name, checksum in ui_checksums.items():
        if ui_name == "T_Captain01":
            payload = (ui_source / "T_Captain01.jpg").read_bytes()
        elif ui_name == "T_PokerReference":
            payload = (ui_source / "T_PokerReference.png").read_bytes()
        else:
            chunks = sorted(ui_source.glob(ui_name + ".*.b64"))
            if not chunks:
                raise RuntimeError("Missing approved UI source: " + ui_name)
            payload = base64.b64decode("".join(chunk.read_text(encoding="ascii").strip() for chunk in chunks), validate=True)
        if hashlib.sha256(payload).hexdigest() != checksum:
            raise RuntimeError("Approved UI texture checksum mismatch: " + ui_name)
        ui_file = Path(directory) / (ui_name + (".jpg" if ui_name == "T_Captain01" else ".png"))
        ui_file.write_bytes(payload)
        ui_task = unreal.AssetImportTask()
        ui_task.filename = str(ui_file)
        ui_task.destination_path = DESTINATION
        ui_task.factory = unreal.TextureFactory()
        ui_task.automated = True
        ui_task.replace_existing = True
        ui_task.save = False
        TOOLS.import_asset_tasks([ui_task])
        imported_ui = ASSETS.load_asset(f"{DESTINATION}/{ui_name}")
        if not isinstance(imported_ui, unreal.Texture2D):
            raise RuntimeError("Could not import fantasy UI texture: " + ui_name)
        imported_ui.set_editor_property("never_stream", True)
        if ui_name == "T_Captain01":
            # No filtering across adjacent poses at lower screen resolutions.
            enum = getattr(unreal, "TextureMipGenSettings", None)
            no_mips = next((getattr(enum, item) for item in dir(enum)
                            if item.replace("_", "").upper() == "TMGSNOMIPMAPS"), None)
            if no_mips is not None:
                imported_ui.set_editor_property("mip_gen_settings", no_mips)
        # UE Python enum spelling differs across engine releases. Prefer the
        # UI compression mode when exposed; default texture compression preserves
        # the alpha channel and is a valid fallback for mobile.
        ui_compression = next((getattr(unreal.TextureCompressionSettings, name)
                               for name in dir(unreal.TextureCompressionSettings)
                               if name.replace("_", "").upper() == "TCUSERINTERFACE2D"), None)
        if ui_compression is not None:
            imported_ui.set_editor_property("compression_settings", ui_compression)
        else:
            unreal.log_warning("UI-specific compression unavailable; using imported texture default")
    print("FANTASY_CONTROLS_IMPORT_SUCCESS", len(ui_checksums))
    if not ASSETS.save_directory(DESTINATION, only_if_is_dirty=False, recursive=True):
        raise RuntimeError("Could not save the environment materials")


# Mobile Sky Atmosphere requires an opaque, unlit IsSky surface.
sky_dir = "/Game/Environment/MindControl"
sky_path = sky_dir + "/M_MobileAtmosphereSky"
sky = unreal.EditorAssetLibrary.load_asset(sky_path) if unreal.EditorAssetLibrary.does_asset_exist(sky_path) else TOOLS.create_asset("M_MobileAtmosphereSky", sky_dir, unreal.Material, unreal.MaterialFactoryNew())
if not sky:
    raise RuntimeError("Unable to create mobile sky material")
sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
sky.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
sky.set_editor_property("is_sky", True)
sky.set_editor_property("two_sided", True)
mel = unreal.MaterialEditingLibrary
mel.delete_all_material_expressions(sky)
luminance = mel.create_material_expression(sky, unreal.MaterialExpressionSkyAtmosphereViewLuminance, -300, 0)
# North over the castle the last light is apricot. Blend to the ordinary
# atmosphere on the roads outside the square without a hard sky transition.
evening = node(sky, unreal.MaterialExpressionScalarParameter)
evening.set_editor_property("parameter_name",unreal.Name("MarketEvening"))
evening.set_editor_property("default_value",0.)
night = node(sky, unreal.MaterialExpressionScalarParameter)
night.set_editor_property("parameter_name", unreal.Name("CanalNight"))
night.set_editor_property("default_value", 0.)
ray = node(sky, unreal.MaterialExpressionCameraVectorWS)
horizon = node(sky, unreal.MaterialExpressionCustom)
horizon.set_editor_property("output_type",unreal.CustomMaterialOutputType.CMOT_FLOAT3)
sky_ports = []
for label in ("Daylight","ToEye","Evening","Night"):
    port=unreal.CustomInput()
    port.set_editor_property("input_name",label)
    sky_ports.append(port)
horizon.set_editor_property("inputs",sky_ports)
horizon.set_editor_property("code","""
float3 dir = -ToEye.xyz;
float h = saturate(dir.z);
float glow = saturate(dot(dir, float3(0.951, -0.29, 0.102)));
float3 band = lerp(float3(0.90,0.46,0.248),float3(0.47,0.34,0.584),smoothstep(0.025,0.235,h));
float3 dusk = lerp(band,float3(0.082,0.098,0.287),smoothstep(0.17,0.62,h));
dusk += float3(1.23,0.47,0.12) * pow(glow,18.);
// Keep the warm market dusk until nightfall. Align the disc with the canal highlights.
float facing = saturate(dot(dir, normalize(float3(.87,-.29,.395))));
float3 moonSky = lerp(float3(.078,.132,.218),float3(.006,.014,.053),smoothstep(0.,.64,h));
moonSky += float3(.54,.71,1.)*(.26*pow(facing,95.) + 3.7*smoothstep(.9992,.99955,facing));
return lerp(lerp(Daylight.rgb,dusk,saturate(Evening)),moonSky,Night);
""")
for expr,port in ((luminance,"Daylight"),(ray,"ToEye"),(evening,"Evening"),(night,"Night")):
    connect(expr,"",horizon,port)
output(horizon,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(sky)
unreal.EditorAssetLibrary.save_loaded_asset(sky, only_if_is_dirty=False)
print("MOBILE_SKY_MATERIAL_SUCCESS", sky_path)


# Generate and import original game audio before Android cooking.
import runpy
import sys
import tempfile
from pathlib import Path
audio_script = Path(__file__).resolve().parents[2] / "tools" / "generate_fantasy_audio.py"
audio_root = Path(__file__).resolve().parents[1] / "Saved" / "GeneratedAudio"
audio_root.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix="mindcontrol_audio_", dir=str(audio_root)) as audio_dir:
    old_argv = sys.argv[:]
    try:
        sys.argv = [str(audio_script), audio_dir]
        runpy.run_path(str(audio_script), run_name="__main__")
    finally:
        sys.argv = old_argv
    required_audio = {"FantasyExploration", "FantasyBattle", "Footstep", "ChimneyMagic", "Punch", "SwordSwing", "SwordImpact", "Splash", "SwimStroke"}
    missing_audio = required_audio - {wav.stem for wav in Path(audio_dir).glob("*.wav") if wav.stat().st_size > 44}
    if missing_audio:
        raise RuntimeError("Missing generated WAV files: " + ", ".join(sorted(missing_audio)))
    audio_tasks = []
    for wav in sorted(Path(audio_dir).glob("*.wav")):
        audio_task = unreal.AssetImportTask()
        audio_task.set_editor_property("filename", str(wav))
        audio_task.set_editor_property("destination_path", "/Game/Environment/MindControl/Audio")
        audio_task.set_editor_property("automated", True)
        audio_task.set_editor_property("replace_existing", True)
        audio_task.set_editor_property("save", True)
        audio_tasks.append(audio_task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(audio_tasks)
    for audio_task in audio_tasks:
        if not audio_task.imported_object_paths:
            raise RuntimeError("Audio import failed: " + audio_task.filename)
    print("MINDCONTROL_AUDIO_IMPORT_SUCCESS", len(audio_tasks))


# Dedicated mobile-compatible materials for the visible, hand-held sword.
for sword_name, rgb, metallic, roughness in (
    ("M_HeroSwordSteel", (.56,.61,.66), .85, .27),
    ("M_HeroSwordBrass", (.48,.27,.075), .72, .34),
    ("M_HeroSwordGrip", (.065,.028,.015), 0., .8),
):
    path = DESTINATION + "/" + sword_name
    sword = ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else TOOLS.create_asset(sword_name, DESTINATION, unreal.Material, unreal.MaterialFactoryNew())
    MATERIALS.delete_all_material_expressions(sword)
    color = node(sword, unreal.MaterialExpressionConstant3Vector)
    color.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    output(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for number, prop in ((metallic, unreal.MaterialProperty.MP_METALLIC), (roughness, unreal.MaterialProperty.MP_ROUGHNESS)):
        expr = node(sword, unreal.MaterialExpressionConstant)
        expr.set_editor_property("r", number)
        output(expr, "", prop)
    MATERIALS.recompile_material(sword)
    ASSETS.save_loaded_asset(sword, only_if_is_dirty=False)


# Import the shell with the other unattended JPEG textures, before the
# separate town pass enables Interchange for skeletal meshes.
firepot_script = Path(__file__).resolve().parents[2] / "tools" / "firepot_body.py"
runpy.run_path(str(firepot_script))["build"](DESTINATION + "/Medieval")
unreal.log("RAVEN_FIREPOT_SHELL_SAVED")
