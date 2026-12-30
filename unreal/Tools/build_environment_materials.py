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


def crown_hall_material():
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
    grain = node(asset, unreal.MaterialExpressionTextureSample)
    grain.set_editor_property("texture", ASSETS.load_asset(f"{DESTINATION}/T_FordGrit"))
    grain.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    connect(coord, "", grain, "")
    clock = node(asset, unreal.MaterialExpressionTime)

    def surface(prop, code, scalar=False, **ports):
        expr = node(asset, unreal.MaterialExpressionCustom)
        kind = unreal.CustomMaterialOutputType
        expr.set_editor_property("output_type", kind.CMOT_FLOAT1 if scalar else kind.CMOT_FLOAT3)
        pins = []
        for key in ports:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        expr.set_editor_property("inputs", pins)
        expr.set_editor_property("code", code)
        for key, (src, channel) in ports.items():
            connect(src, channel, expr, key)
        output(expr, "", prop)

    details = node(asset, unreal.MaterialExpressionTextureObject)
    details.set_editor_property("texture", ASSETS.load_asset(f"{DESTINATION}/T_FordGrit"))
    details.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    surface(unreal.MaterialProperty.MP_BASE_COLOR, """
// The alpha channel is constant across each triangle, even on the tiny trim.
float k = floor(Kind * 255.0 + 0.5);
float timber = 1.0 - step(1.0, abs(k - 56.0));
float wall = 1.0 - step(1.0, abs(k - 24.0));
float cloth = (k == 72.0 || k == 86.0) ? 1.0 : 0.0;
float stone = (k == 8.0 || k == 24.0) ? 1.0 : 0.0;
float2 at = Coord * (1.76 + cloth * 5.5);
at = lerp(at, Coord * float2(0.45, 5.2) + Grain.b * 0.026, timber);
// Mask A contains staggered courses. Stretch it to blocks of approx 1 x 0.43 m.
at = lerp(at, Coord * float2(0.175, 0.376), wall);
float4 texel = Texture2DSample(PackedStone, PackedStoneSampler, at);
float tone = .83 + .30 * Grain.r + .06 * Grain.b;
tone = lerp(tone, .58 + .54 * Grain.r + .26 * Grain.b + .14 * texel.r, stone);
tone *= lerp(1., .48 + .89 * texel.a, wall);
tone = lerp(tone, .47 + .53 * texel.r + .53 * texel.b, timber);
tone = lerp(tone, .56 + .47 * texel.r + .31 * Grain.b + .09 * Grain.r, cloth);
float vein = abs(Grain.b + texel.b * .205 - .61);
float marble = .84 + .31 * Grain.r - .215 * (1.0 - smoothstep(.002, .024, vein));
return Paint.rgb * (k == 142.0 ? marble : tone);
""", Paint=(tint, ""), Kind=(tint, "A"), Grain=(grain, "RGB"), Coord=(coord, ""),
            PackedStone=(details, ""))
    surface(unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
float k = floor(Kind * 255.0 + 0.5);
float fire = 2.85 + .42 * sin(Tick * 10.) + .18 * sin(Tick * 19.);
float light = k == 255. ? fire : k == 122. ? 1.42 : k == 104. ? .72 : k == 42. ? .28 : 0.;
return Paint.rgb * (light + .065);
""", Paint=(tint, ""), Kind=(tint, "A"), Tick=(clock, ""))
    surface(unreal.MaterialProperty.MP_METALLIC, """
float k = floor(Kind * 255.0 + 0.5);
return k == 188. ? .56 : k == 200. ? .72 : 0.;
""", scalar=True, Kind=(tint, "A"))
    surface(unreal.MaterialProperty.MP_ROUGHNESS, """
float k = floor(Kind * 255.0 + 0.5);
float r = k == 188. ? .31 : k == 200. ? .36 : k == 142. ? .32 :
          k == 56. ? .455 : (k == 72. || k == 86.) ? .835 :
          (k == 42. || k == 104. || k == 122.) ? .22 : .74;
return r + .095 * (Grain.r - .5);
""", scalar=True, Kind=(tint, "A"), Grain=(grain, "RGB"))
    MATERIALS.recompile_material(asset)
    if not ASSETS.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError("Could not save Crown Hall material")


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
    crown_hall_material()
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
