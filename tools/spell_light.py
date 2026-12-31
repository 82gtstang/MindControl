"""The stroke material shared by all twelve hero spells."""
import unreal


def build(destination):
    path = destination + "/M_SpellLight"
    library = unreal.EditorAssetLibrary
    editor = unreal.MaterialEditingLibrary
    material = (library.load_asset(path) if library.does_asset_exist(path) else
                unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                    "M_SpellLight", destination, unreal.Material, unreal.MaterialFactoryNew()))
    if not material:
        raise RuntimeError("Could not create spell stroke material")
    editor.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    glow = editor.create_material_expression(material, unreal.MaterialExpressionCustom)
    glow.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    sources = [("StrokeUV", unreal.MaterialExpressionTextureCoordinate),
               ("Dye", unreal.MaterialExpressionVertexColor)]
    args = []
    for label, _ in sources:
        arg = unreal.CustomInput()
        arg.set_editor_property("input_name", unreal.Name(label))
        args.append(arg)
    glow.set_editor_property("inputs", args)
    glow.set_editor_property("code", """
        float d2 = saturate(dot(StrokeUV, StrokeUV));
        float halo = 0.65 * exp2(-6.0*d2) + 1.55 * exp2(-40.0*d2);
        return Dye.rgb * ((1.0-d2) * halo);
    """)
    for label, source in sources:
        if not editor.connect_material_expressions(editor.create_material_expression(material, source), "", glow, label):
            raise RuntimeError("Unable to connect spell input "+label)
    if not editor.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Unable to connect spell glow")
    editor.recompile_material(material)
    if not library.save_loaded_asset(material, only_if_is_dirty=False):
        raise RuntimeError("Unable to save spell material")
    unreal.log("SPELL_MATERIAL_COMPLETE "+material.get_path_name())
    build_combustion(destination)
    import firepot_body
    firepot_body.build(destination)


def build_combustion(destination):
    """One ES3.1 translucent shader for the tracked wick smoke, fire and soot."""
    name = "M_RavenCombustion"
    path = destination + "/" + name
    library = unreal.EditorAssetLibrary
    editor = unreal.MaterialEditingLibrary
    shader = (library.load_asset(path) if library.does_asset_exist(path) else
              unreal.AssetToolsHelpers.get_asset_tools().create_asset(
                  name, destination, unreal.Material, unreal.MaterialFactoryNew()))
    if not shader:
        raise RuntimeError("Could not create the mobile combustion material")
    editor.delete_all_material_expressions(shader)
    shader.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    shader.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    shader.set_editor_property("two_sided", True)

    def node(kind):
        return editor.create_material_expression(shader, kind)

    def custom(kind, code, **inputs):
        result = node(unreal.MaterialExpressionCustom)
        result.set_editor_property("output_type", kind)
        pins = []
        for key in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        result.set_editor_property("inputs", pins)
        result.set_editor_property("code", code)
        for key, (expression, outlet) in inputs.items():
            if not editor.connect_material_expressions(expression, outlet, result, key):
                raise RuntimeError("Combustion shader input unavailable: " + key)
        return result

    # Reuse the project's tiled mask texture. UV0 conforms to each surface,
    # UV1 carries the effect type and an independent, local simulation clock.
    grit = node(unreal.MaterialExpressionTextureObject)
    grit.set_editor_property("texture", library.load_asset("/Game/Environment/MindControl/T_FordGrit"))
    grit.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    phase = node(unreal.MaterialExpressionTextureCoordinate)
    phase.set_editor_property("coordinate_index", 1)
    dye = node(unreal.MaterialExpressionVertexColor)
    kind = unreal.CustomMaterialOutputType
    rgba = custom(kind.CMOT_FLOAT4, """
float moving = step(.5, Flow.x);
float fire = step(1.5, Flow.x);
float age = Flow.y * moving;
float2 drift = float2(.09, .47) * age;
float2 uv = lerp(Coord * .32, Coord * float2(1., .57), fire) - drift;
float2 warp = Texture2DSample(Grain, GrainSampler, uv).rg - .5;
float2 q = uv*3. + warp*.21 - drift*.82;
float2 fine = Texture2DSample(Grain, GrainSampler, q).rb;
float ragged = saturate(.51 + 1.6*warp.x + .75*warp.y + dot(fine-.5,float2(.83,.54)));
float rim = saturate(1. - dot(Coord,Coord));
float density = smoothstep(.0,.61,rim*.73 + .56*ragged - .27)*rim;
float4 haze = float4(Tint.rgb*(.52+.96*ragged), Weight*density);
float plume = saturate(1. - Coord.y);
float heat = saturate(.62*Tint.r + .79*ragged + .61*plume - .69);
float3 flame = lerp(float3(.14,.014,.002),float3(2.8,.24,.012),smoothstep(.07,.52,heat));
flame = lerp(flame,float3(5.1,2.64,.57),smoothstep(.51,.85,heat));
flame = lerp(flame,float3(6.2,5.4,3.4),smoothstep(.85,.99,heat));
float edge = smoothstep(.33,.77,ragged+.46*plume) * smoothstep(0.,.38,plume);
return lerp(haze,float4(flame,Weight*edge),fire);
""", Grain=(grit, ""), Coord=(node(unreal.MaterialExpressionTextureCoordinate), ""),
                  Flow=(phase, ""), Tint=(dye, ""), Weight=(dye, "A"))
    for suffix, fmt, prop in (("rgb", kind.CMOT_FLOAT3, unreal.MaterialProperty.MP_EMISSIVE_COLOR),
                              ("a", kind.CMOT_FLOAT1, unreal.MaterialProperty.MP_OPACITY)):
        output = custom(fmt, "return Pixel." + suffix + ";", Pixel=(rgba, ""))
        if not editor.connect_material_property(output, "", prop):
            raise RuntimeError("Could not connect combustion material output")
    editor.recompile_material(shader)
    if not library.save_loaded_asset(shader, only_if_is_dirty=False):
        raise RuntimeError("Could not save combustion material")
