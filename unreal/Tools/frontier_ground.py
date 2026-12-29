"""Mobile ground for the roads and open country beyond Ravenshollow.

UV0 is XY in metres, offset by multiples of 128 m for precision. Vertex
RGBA stores trail, shoreline, woodland and rock/snow weights. The Ford
imports provide both the pebble masks and corresponding tangent normals.
"""

# Preserve the compacted road centre across the 4 m grid. Perturb the
# margins at two scales without painting trails on unmarked ground.
# All three material outputs share the same ground and wetness masks.
COVER = """
float variation = Field.b-.5 + .45*(Grain.b-.5);
float trail = smoothstep(.17,.75,Land.r*(1.+.33*variation));
float shore = smoothstep(.07,.88,Land.g + .24*variation);
float stone = smoothstep(.14,.83,min(Slope/.46,1.) + .36*variation)*(1.-trail);
float edge = 2.6*trail*(1.-trail);
float gravel = max(max(shore,stone),edge);
float bare = max(max(trail,shore),max(stone,.42*smoothstep(.20,.50,variation)));
return float4(bare,gravel,shore,saturate(.5+variation));
"""

COLOR = """
float3 luma = float3(.30,.59,.11);
float grassValue = dot(Grass,luma);
float soilValue = dot(Soil,luma);
float3 meadow = lerp(float3(.054,.091,.022),float3(.174,.174,.057),Cover.w);
float3 moss = lerp(float3(.025,.050,.019),float3(.084,.116,.028),Cover.w);
float3 turf = lerp(meadow,moss,Land.b);
turf *= .34 + 1.32*grassValue/(grassValue+.13);
turf = lerp(turf,Grass*float3(.66,.81,.49),.22);
float3 loam = lerp(float3(.240,.157,.089),float3(.137,.083,.041),Land.b);
float3 rock = lerp(float3(.209,.169,.130),float3(.144,.162,.182),Grain.b);
float3 earth = lerp(loam,rock,.70*Cover.y);
earth *= (.41+1.12*soilValue/(soilValue+.12))*(.80+.40*Cover.w);
float pebbles = Grain.g*(.34+.66*Cover.y);
earth = lerp(earth,rock,pebbles)*(.20+1.60*Grain.r);
float snow = smoothstep(.47,.95,Slope+.19*(Cover.w-.5))*(1.-.94*Land.r);
float3 ice = lerp(float3(.39,.51,.61),float3(.91,.96,.98),.75*Cover.w+.25*Grain.g);
return lerp(lerp(turf,earth,Cover.x)*(1.-.36*Cover.z),ice,snow);
"""

NORMAL = """
float2 xy = lerp(TurfNormal.xy*.86,(Relief.rg*2.-1.)*(.59+.41*Cover.y),Cover.x);
return normalize(float3(xy,sqrt(max(.02,1.-dot(xy,xy)))));
"""

ROUGHNESS = "return lerp(.92-.10*Cover.x,.46,Cover.z);"


def build(ue, folder, node, connect, output, grass, grass_normal, dirt):
    assets = ue.EditorAssetLibrary
    editor = ue.MaterialEditingLibrary
    tools = ue.AssetToolsHelpers.get_asset_tools()
    path = f"{folder}/M_FrontierGround"
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        "M_FrontierGround", folder, ue.Material, ue.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create " + path)
    editor.delete_all_material_expressions(mat)
    types = ue.CustomMaterialOutputType
    prop = ue.MaterialProperty
    samplers = ue.MaterialSamplerType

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
            pin = "RGB" if isinstance(value, ue.MaterialExpressionTextureSample) else ""
            connect(value, "A" if name == "Slope" else pin, expr, name)
        return expr

    def sample(texture, sampler, uv):
        if not isinstance(texture, ue.Texture2D):
            raise RuntimeError("Missing frontier texture for " + path)
        expr = node(mat, ue.MaterialExpressionTextureSample)
        expr.set_editor_property("texture", texture)
        expr.set_editor_property("sampler_type", sampler)
        connect(uv, "", expr, "")
        return expr

    # Six samples from five shared textures. Each basis maps a 128 m
    # tile offset to whole repeats, even the rotated 25.6 m patch pattern.
    uv = node(mat, ue.MaterialExpressionTextureCoordinate)
    land = node(mat, ue.MaterialExpressionVertexColor)
    turf_uv = custom(types.CMOT_FLOAT2, "return UV*.5;", UV=uv)
    soil_uv = custom(types.CMOT_FLOAT2, "return UV*.25;", UV=uv)
    grit_uv = custom(types.CMOT_FLOAT2, "return UV*(50./128.);", UV=uv)
    field_uv = custom(types.CMOT_FLOAT2, "return (3.*UV+float2(4.,-4.)*UV.yx)/128.;", UV=uv)
    grit = assets.load_asset(f"{folder}/T_FordGrit")
    relief = assets.load_asset(f"{folder}/T_FordRelief")
    grain = sample(grit, samplers.SAMPLERTYPE_MASKS, grit_uv)
    field = sample(grit, samplers.SAMPLERTYPE_MASKS, field_uv)
    cover = custom(types.CMOT_FLOAT4, COVER, Land=land, Slope=land, Grain=grain, Field=field)
    color = custom(types.CMOT_FLOAT3, COLOR, Land=land, Cover=cover, Grain=grain, Slope=land,
                   Grass=sample(grass, samplers.SAMPLERTYPE_COLOR, turf_uv),
                   Soil=sample(dirt, samplers.SAMPLERTYPE_COLOR, soil_uv))
    normal = custom(types.CMOT_FLOAT3, NORMAL, Cover=cover,
                    TurfNormal=sample(grass_normal, samplers.SAMPLERTYPE_NORMAL, turf_uv),
                    Relief=sample(relief, samplers.SAMPLERTYPE_MASKS, grit_uv))
    roughness = custom(types.CMOT_FLOAT1, ROUGHNESS, Cover=cover)
    output(color, "", prop.MP_BASE_COLOR)
    output(normal, "", prop.MP_NORMAL)
    output(roughness, "", prop.MP_ROUGHNESS)
    editor.recompile_material(mat)
    print("FRONTIER_GROUND_MATERIAL_SUCCESS", path)
