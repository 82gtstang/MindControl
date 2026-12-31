"""Cook the original, photographed surface on the same pass as the other medieval materials."""
from pathlib import Path
import unreal


def build(destination):
    lib = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    # The environment commandlet runs without Slate or the Content Browser.
    # Use its explicit texture factory and persist the imported asset ourselves.
    if not lib.does_directory_exist(destination) and not lib.make_directory(destination):
        raise RuntimeError("Cannot create firepot material folder " + destination)
    task = unreal.AssetImportTask()
    task.factory = unreal.TextureFactory()
    task.save = False
    task.set_editor_property("filename", str(Path(__file__).with_name("T_RavenFirepot.jpg")))
    task.set_editor_property("destination_path", destination)
    for flag in ("automated", "replace_existing"):
        task.set_editor_property(flag, True)
    tools.import_asset_tasks([task])
    tex = lib.load_asset(destination + "/T_RavenFirepot")
    if not isinstance(tex, unreal.Texture2D):
        raise RuntimeError("Missing raven firepot art")
    tex.set_editor_property("srgb", True)
    if not lib.save_loaded_asset(tex, only_if_is_dirty=False):
        raise RuntimeError("Cannot save raven firepot texture")
    key = "M_RavenFirepot"
    path = destination + "/" + key
    mat = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(
        key, destination, unreal.Material, unreal.MaterialFactoryNew())
    editor = unreal.MaterialEditingLibrary
    editor.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided", True)
    paint = editor.create_material_expression(mat, unreal.MaterialExpressionTextureSample)
    paint.set_editor_property("texture", tex)
    if not editor.connect_material_property(paint, "RGB", unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("Missing firepot texture connection")
    for channel, factor in ((unreal.MaterialProperty.MP_METALLIC, .33),
                            (unreal.MaterialProperty.MP_ROUGHNESS, .46)):
        c = editor.create_material_expression(mat, unreal.MaterialExpressionConstant)
        c.set_editor_property("r", factor)
        if not editor.connect_material_property(c, "", channel):
            raise RuntimeError("Unable to connect iron finish")
    editor.recompile_material(mat)
    if not lib.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError("Could not save iron material")
