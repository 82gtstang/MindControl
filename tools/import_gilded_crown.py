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

# Import the supplied rig directly, never route it through the generic
# six-second seated animation preparation or the character texture painter.
# The local runner file is deliberately optional until the user transfers it.
barmaid_source = Path(os.environ.get("MINDCONTROL_BARMAID_GLB", r"D:\3D\Barmaid_Rigid_Sword.glb"))
if barmaid_source.is_file():
    import hashlib
    expected_sha = "66f345e4233e8e34806ea431f5105e6a450bc3225eafb7c5b62e74722c357e8a"
    if hashlib.sha256(barmaid_source.read_bytes()).hexdigest() != expected_sha:
        raise RuntimeError("Barmaid GLB hash differs from the approved rigid-sword file")
    target = f"{destination}/Barmaid"
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    data = unreal.InterchangeManager.create_source_data(str(barmaid_source))
    if not manager.import_asset(target, data, params):
        raise RuntimeError(f"Barmaid Interchange import failed: {barmaid_source}")
    imported = [assets.load_asset(path) for path in assets.list_assets(target, recursive=True)]
    meshes = [asset for asset in imported if isinstance(asset, unreal.SkeletalMesh)]
    if len(meshes) != 1:
        raise RuntimeError("Expected exactly one original barmaid skeletal mesh")
    mesh = meshes[0]
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    doc, binary = read_glb(str(barmaid_source))
    assign_materials(mesh, mesh.get_editor_property("materials"), doc, binary, destination + "/MobileMaterials")
    save_at(mesh, f"{target}/Barmaid")
    sequences = [asset for asset in imported if isinstance(asset, unreal.AnimSequence)]
    for clip in ("Fast_Walk", "Serving_Walk", "Serve_Gesture"):
        key = clip.replace("_", "").lower()
        matches = [seq for seq in sequences if key in seq.get_name().replace("_", "").lower()]
        if len(matches) != 1:
            raise RuntimeError(f"Expected one {clip} sequence; found {[s.get_name() for s in sequences]}")
        save_at(matches[0], f"{target}/{clip}")
    if not assets.save_directory(target, only_if_is_dirty=False, recursive=True):
        raise RuntimeError("Cannot save original barmaid skeleton and clips")
    unreal.log("GILDED_CROWN_BARMAID_IMPORTED 3")
else:
    unreal.log_warning(f"GILDED_CROWN_BARMAID_PENDING: place the approved GLB at {barmaid_source}")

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
