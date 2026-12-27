"""Build the inglenook's single mobile unlit material during the pub import."""


def _noise(name, at, rows):
    # Inline value noise. Wrapping BOTH rows of corners makes the time seam
    # continuous, including its first derivative. No dependent texture reads.
    return f"""
    float {name};
    {{
        float2 p = {at};
        float2 g = floor(p);
        float2 f = frac(p);
        f = f*f*(3.0-2.0*f);
        float4 ix = g.x + float4(0,1,0,1);
        float4 iy = frac((g.y + float4(0,0,1,1)) / {rows}.0) * {rows}.0;
        float4 a = frac(ix*.1031 + iy*.1199);
        a *= a + 33.33;
        a = frac(a * (a+a));
        float2 row = lerp(a.xz, a.yw, f.x);
        {name} = lerp(row.x, row.y, f.y);
    }}
    """


def shader():
    return """
    float layer = floor(HearthUV.x*.5);
    float x = HearthUV.x - 2.0*layer;
    float h = 1.0-HearthUV.y;
    float u = x + layer*2.13;
    float t = frac(HearthSeconds*.125);
    """ + _noise("draft", "float2(u*4.5, h*3.0 - 16.0*t)", 16) + """
    float warped = u + (draft-.5)*(.07+.32*h);
    """ + _noise("roll", "float2(warped*10.0, h*5.3 - 32.0*t)", 32) + """
    warped += (roll-.5)*(.04+.09*h);
    """ + _noise("curl", "float2(warped*23.0, h*9.0 - 64.0*t)", 64) + _noise(
        "wisp", "float2(warped*57.0, h*19.0 - 128.0*t)", 128) + """
    float edge = abs(2.0*x-1.0);
    float taper = (1.0-smoothstep(.76,1.0,edge))*smoothstep(0.0,.06,h);
    float heat = .50*roll + .29*curl + .13*wisp + .08*draft;
    float fuel = heat + .27 - h*(.89+.18*layer) - edge*edge*.13;
    float body = smoothstep(.27,.46,fuel);
    float core = smoothstep(.45,.85,fuel);
    float halo = smoothstep(-.13,.42,fuel);
    float3 fire = float3(.105,.013,.001)*halo + float3(1.12,.156,.009)*body
                + float3(1.40,1.05,.205)*core;
    // Individual flecks peel off the bed and cool as they ascend.
    float drift = (u+.034*draft)*12.0;
    float2 ash = float2(drift, h*3.8-16.0*t+frac(floor(drift)*.618));
    float seed = frac(floor(drift)*.1731 + frac(floor(ash.y)*.0625)*.719);
    seed = frac(seed*(seed+21.7));
    float2 delta = frac(ash)-.5;
    delta.x += .54*(frac(seed*7.7)-.5);
    delta.y *= 1.6;
    float spark = (1.0-smoothstep(.002,.046,length(delta)))*step(.76,seed);
    fire += float3(3.0,1.20,.12)*spark;
    return fire * taper * (1.0-smoothstep(.74,.99,h)) * (.88-.19*layer);
    """


def import_hearth(destination):
    import unreal
    editor = unreal.MaterialEditingLibrary
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_CrownHearth", destination, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError("Failed to create the Crown fire material")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    uv = editor.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
    time = editor.create_material_expression(material, unreal.MaterialExpressionTime)
    # Prefer the CPU-wrapped clock on mobile where the property is exposed.
    # The shader wraps independently on builds with a read-only time node.
    try:
        time.set_editor_property("period", 8.0)
        time.set_editor_property("override_period", True)
    except Exception as error:
        unreal.log_warning("Using shader-wrapped hearth clock: " + str(error))
    fire = editor.create_material_expression(material, unreal.MaterialExpressionCustom)
    fire.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    wires = [("HearthUV", uv), ("HearthSeconds", time)]
    ports = []
    for label, _ in wires:
        port = unreal.CustomInput()
        port.set_editor_property("input_name", label)
        ports.append(port)
    fire.set_editor_property("inputs", ports)
    fire.set_editor_property("code", shader())
    for label, src in wires:
        if not editor.connect_material_expressions(src, "", fire, label):
            raise RuntimeError("Cannot wire Crown fire " + label)
    if not editor.connect_material_property(fire, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Cannot connect Crown fire emissive")
    editor.recompile_material(material)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError("Cannot save Crown fire material")
    unreal.log("GILDED_CROWN_HEARTH " + material.get_path_name())
