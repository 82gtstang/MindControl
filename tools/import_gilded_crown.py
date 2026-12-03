"""Import the prepared Gilded Crown assets into the mobile project."""
import os
from pathlib import Path
import sys

import unreal

sys.path.insert(0, os.path.dirname(__file__))
from gltf_mobile_materials import assign_materials, read_glb


root = Path(os.environ["GILDED_CROWN_PREPARED_DIR"])
destination = "/Game/Environment/GildedCrown/Runtime"
assets = unreal.EditorAssetLibrary
manager = unreal.InterchangeManager.get_interchange_manager_scripted()
names = ("Gilded_Crown_Props", "Bartender", "Borin", "Elira", "Kellan", "Raven", "Thorn")

if assets.does_directory_exist(destination) and not assets.delete_directory(destination):
    raise RuntimeError(f"Cannot replace previously generated pub assets in {destination}")


def save_at(asset, path):
    if asset.get_path_name().split(".")[0] != path:
        if not assets.rename_asset(asset.get_path_name(), path):
            raise RuntimeError(f"Cannot rename asset to {path}")
        asset = assets.load_asset(path)
    if not assets.save_loaded_asset(asset, only_if_is_dirty=False):
        raise RuntimeError(f"Cannot save {path}")


for name in names:
    source = root / (name + ".glb")
    if not source.is_file():
        raise RuntimeError(f"Missing prepared pub mesh: {source}")
    target = f"{destination}/{name}"
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    data = unreal.InterchangeManager.create_source_data(str(source))
    if not manager.import_asset(target, data, params):
        raise RuntimeError(f"Interchange import failed: {source}")
    imported = [assets.load_asset(path) for path in assets.list_assets(target, recursive=True)]
    skeletal = name != "Gilded_Crown_Props"
    mesh_type = unreal.SkeletalMesh if skeletal else unreal.StaticMesh
    meshes = [asset for asset in imported if isinstance(asset, mesh_type)]
    if len(meshes) != 1:
        raise RuntimeError(f"Expected one prepared mesh for {name}, found {len(meshes)}")
    mesh = meshes[0]
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    doc, binary = read_glb(str(source))
    slots = mesh.get_editor_property("materials" if skeletal else "static_materials")
    assign_materials(mesh, slots, doc, binary, destination + "/MobileMaterials")
    save_at(mesh, f"{target}/{name}")
    if skeletal:
        sequences = [asset for asset in imported if isinstance(asset, unreal.AnimSequence)]
        if len(sequences) != 1 or sequences[0].get_editor_property("sequence_length") < 5.9:
            raise RuntimeError(f"Missing complete six-second loop for {name}")
        save_at(sequences[0], f"{target}/{name}_PubLoop")
        if not assets.save_directory(target, only_if_is_dirty=False, recursive=True):
            raise RuntimeError(f"Cannot save {name} skeleton and animation")
        unreal.log(f"GILDED_CROWN_ANIMATED {name}")
    unreal.log(f"GILDED_CROWN_IMPORTED {name}")

voice_source = Path(__file__).resolve().parents[1] / "assets" / "gilded-crown" / "voices"
voice_target = destination + "/Dialogue"
voice_names = ["Bartender_Greeting", "Bartender_Offer"] + [
    f"{actor}_{cue}" for actor in names[2:] for cue in ("Greeting", "Accept", "Decline")
]
voice_tasks = []
for name in voice_names:
    recording = voice_source / (name + ".wav")
    if not recording.is_file():
        raise RuntimeError(f"Missing licensed voice recording: {recording}")
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(recording))
    task.set_editor_property("destination_path", voice_target)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    voice_tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(voice_tasks)
for name in voice_names:
    if not isinstance(assets.load_asset(f"{voice_target}/{name}"), unreal.SoundWave):
        raise RuntimeError(f"Voice recording did not import: {name}")
unreal.log(f"GILDED_CROWN_VOICES {len(voice_names)}")

unreal.log(f"GILDED_CROWN_IMPORT_COMPLETE {len(names)}")
