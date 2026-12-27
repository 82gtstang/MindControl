"""Import the fifty rigged residents through UE Interchange in the medieval cook."""
from pathlib import Path
import unreal
from gltf_mobile_materials import read_glb, texture_for

assets = unreal.EditorAssetLibrary
graph = unreal.MaterialEditingLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
root = "/Game/Characters/Town/Walkers"
surfaces = root + "/Surfaces"


def shared_material(atlas):
    name = "M_RavenWalker"
    path = surfaces + "/" + name
    master = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        name, surfaces, unreal.Material, unreal.MaterialFactoryNew())
    if not master:
        raise RuntimeError("Cannot create walker shader")
    graph.delete_all_material_expressions(master)
    sample = graph.create_material_expression(master, unreal.MaterialExpressionTextureSampleParameter2D)
    sample.set_editor_property("parameter_name", unreal.Name("Costume"))
    sample.set_editor_property("texture", atlas)
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    if not graph.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("Cannot connect the walker atlas")
    for prop, value in [(unreal.MaterialProperty.MP_ROUGHNESS, .84),
                        (unreal.MaterialProperty.MP_SPECULAR, .24)]:
        scalar = graph.create_material_expression(master, unreal.MaterialExpressionConstant)
        scalar.set_editor_property("r", value)
        if not graph.connect_material_property(scalar, "", prop):
            raise RuntimeError("Cannot set fabric response")
    graph.set_material_usage(master, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    graph.recompile_material(master)
    assets.save_loaded_asset(master, only_if_is_dirty=False)
    return master


def canonical(asset, target):
    if asset.get_path_name().split(".")[0] != target:
        if not assets.rename_asset(asset.get_path_name(), target):
            raise RuntimeError("Cannot move walker asset to " + target)
    if not assets.save_asset(target, only_if_is_dirty=False):
        raise RuntimeError("Cannot save " + target)


def import_walkers():
    source = Path(__file__).resolve().parents[1] / "assets" / "walkers"
    master = None
    for index in range(1, 51):
        name = f"W{index:02d}"
        glb = str(source / (name + ".glb"))
        folder = root + "/" + name
        # This dedicated directory only holds one generated rig. Remove stale
        # redirectors on repeat builds before canonicalizing the clip again.
        if assets.does_directory_exist(folder) and not assets.delete_directory(folder):
            raise RuntimeError("Cannot refresh " + folder)
        manager = unreal.InterchangeManager.get_interchange_manager_scripted()
        params = unreal.ImportAssetParameters()
        params.is_automated = True
        data = unreal.InterchangeManager.create_source_data(glb)
        if not manager.import_asset(folder, data, params):
            raise RuntimeError("Cannot import " + glb)
        items = [assets.load_asset(p) for p in assets.list_assets(folder, recursive=True)]
        mesh, = [obj for obj in items if isinstance(obj, unreal.SkeletalMesh)]
        clip, = [obj for obj in items if isinstance(obj, unreal.AnimSequence)]
        if abs(clip.get_editor_property("sequence_length") - 1.1) > .045:
            raise RuntimeError("Broken cycle in " + name)
        if mesh.get_editor_property("skeleton") != clip.get_editor_property("skeleton"):
            raise RuntimeError("Wrong skeleton for " + name)
        nanite = mesh.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled", False)
        mesh.set_editor_property("nanite_settings", nanite)
        doc, binary = read_glb(glb)
        atlas = texture_for(doc, binary, 0, False, surfaces)
        if master is None:
            master = shared_material(atlas)
        inst_name = "MI_" + name
        instance = tools.create_asset(inst_name, folder, unreal.MaterialInstanceConstant,
                                      unreal.MaterialInstanceConstantFactoryNew())
        if not instance:
            raise RuntimeError("Missing walker surface " + name)
        graph.set_material_instance_parent(instance, master)
        if not graph.set_material_instance_texture_parameter_value(instance, unreal.Name("Costume"), atlas):
            raise RuntimeError("Cannot assign walker atlas " + name)
        graph.update_material_instance(instance)
        slots = mesh.get_editor_property("materials")
        if len(slots) != 1:
            raise RuntimeError("Expected a single skin atlas for " + name)
        slot = slots[0]
        slot.set_editor_property("material_interface", instance)
        slots[0] = slot
        mesh.set_editor_property("materials", slots)
        assets.save_directory(folder, only_if_is_dirty=False, recursive=True)
        canonical(mesh, folder + "/" + name)
        canonical(clip, folder + "/Walk")
        unreal.log("RAVEN_WALKER_IMPORTED " + name)
    assets.save_directory(root, only_if_is_dirty=True, recursive=True)
    unreal.log("RAVEN_WALKERS_COMPLETE 50")
