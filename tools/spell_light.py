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
