"""Import the fifty rigged residents through UE Interchange in the medieval cook."""
from pathlib import Path
import unreal
from gltf_mobile_materials import read_glb, assign_materials

assets = unreal.EditorAssetLibrary
root = "/Game/Characters/Town/Walkers"


def canonical(asset, target):
    if asset.get_path_name().split(".")[0] != target:
        if not assets.rename_asset(asset.get_path_name(), target):
            raise RuntimeError("Cannot move walker asset to " + target)
    if not assets.save_asset(target, only_if_is_dirty=False):
        raise RuntimeError("Cannot save " + target)


def import_walkers():
    source = Path(__file__).resolve().parents[1] / "assets" / "walkers"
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
        # Keep the same Android shader path as the market. The single base
        # texture is bound directly, with one mobile material per character.
        slots = mesh.get_editor_property("materials")
        if len(slots) != 1:
            raise RuntimeError("Expected a single skin atlas for " + name)
        dest = folder + "/MobileMaterials"
        assign_materials(mesh, slots, doc, binary, dest)
        surface = mesh.get_editor_property("materials")[0].get_editor_property("material_interface")
        if not surface or not surface.get_path_name().startswith(dest + "/M_Raven_"):
            raise RuntimeError("Missing mobile material for " + name)
        assets.save_directory(folder, only_if_is_dirty=False, recursive=True)
        canonical(mesh, folder + "/" + name)
        canonical(clip, folder + "/Walk")
        unreal.log("RAVEN_WALKER_IMPORTED " + name)
    assets.save_directory(root, only_if_is_dirty=True, recursive=True)
    unreal.log("RAVEN_WALKERS_COMPLETE 50")
