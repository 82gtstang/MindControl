"""Cook the Red Magpie rig, all nine motion tracks and the tree rustle."""
from pathlib import Path

import unreal
from gltf_mobile_materials import assign_materials, read_glb
from import_town_walkers import canonical


def import_red_maggie():
    source = Path(__file__).resolve().parents[1] / "assets" / "RedMaggie"
    folder = "/Game/Characters/Enemies/RedMaggie"
    assets = unreal.EditorAssetLibrary
    file = str(source / "RedMaggie.glb")
    doc, binary = read_glb(file)
    timings = {"Idle": 1.8, "Run": .64, "Attack": .78, "Perch": 2.2,
               "Drop": .8, "Ambush": .88, "DodgeL": .52, "DodgeR": .52, "Climb": 1.4}
    if [a["name"] for a in doc["animations"]] != list(timings):
        raise RuntimeError("Red Maggie source animation set does not match the encounter clock")
    if not (source / "Branches.wav").is_file():
        raise RuntimeError("Missing branch rustle")
    # Regenerate only this dedicated directory. This removes any stale animation
    # redirectors when a second import runs in the same workspace.
    if assets.does_directory_exist(folder) and not assets.delete_directory(folder):
        raise RuntimeError("Cannot refresh " + folder)
    manager = unreal.InterchangeManager.get_interchange_manager_scripted()
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    if not manager.import_asset(folder, unreal.InterchangeManager.create_source_data(file), params):
        raise RuntimeError("Failed to import Red Maggie")
    items = [assets.load_asset(p) for p in assets.list_assets(folder, recursive=True)]
    mesh, = [asset for asset in items if isinstance(asset, unreal.SkeletalMesh)]
    tracks = [asset for asset in items if isinstance(asset, unreal.AnimSequence)]
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    assign_materials(mesh, mesh.get_editor_property("materials"), doc, binary, folder + "/MobileMaterials")
    # The sweeping cloak is a thin panel with both inside and outside visible.
    material = mesh.get_editor_property("materials")[0].get_editor_property("material_interface")
    material.set_editor_property("two_sided", True)
    unreal.MaterialEditingLibrary.recompile_material(material)
    assets.save_loaded_asset(material)
    canonical(mesh, folder + "/RedMaggie")
    for name, duration in timings.items():
        matches = [a for a in tracks if name.lower() in a.get_name().replace("_", "").lower()]
        if len(matches) != 1:
            raise RuntimeError(f"Red Maggie needs one {name} sequence, found {len(matches)}")
        clip = matches[0]
        if clip.get_editor_property("skeleton") != mesh.get_editor_property("skeleton"):
            raise RuntimeError(f"Red Maggie has a mismatched skeleton for {name}")
        if abs(clip.get_editor_property("sequence_length") - duration) > .045:
            raise RuntimeError(f"Wrong duration for Red Maggie motion {name}")
        # Character translation is handled by the encounter. Keep the rig's
        # small body shifts for foot placement and the low crouch on the limb.
        clip.set_editor_property("enable_root_motion", False)
        clip.set_editor_property("force_root_lock", False)
        canonical(clip, folder + "/" + name)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source / "Branches.wav"))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if not isinstance(assets.load_asset(folder + "/Branches"), unreal.SoundWave):
        raise RuntimeError("Failed to import branch rustle")
    if not assets.save_directory(folder, only_if_is_dirty=False, recursive=True):
        raise RuntimeError("Failed to save Red Maggie skeleton and clips")
    unreal.log("RED_MAGGIE_COMPLETE 9")
