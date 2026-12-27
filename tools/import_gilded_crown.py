"""Import the prepared Gilded Crown assets into the mobile project."""
import hashlib
import os
from pathlib import Path
import sys

import unreal

sys.path.insert(0, os.path.dirname(__file__))
from crown_hearth import import_hearth
from crown_ale import prepare_tankard
from bake_crown_duet import add_duet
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
        if name == "Bartender" and abs(sequences[0].get_editor_property("sequence_length") - 6.5) > .045:
            raise RuntimeError("Bartender must have the complete pour, set-down and side-step cycle")
        save_at(sequences[0], f"{target}/{name}_PubLoop")
        if not assets.save_directory(target, only_if_is_dirty=False, recursive=True):
            raise RuntimeError(f"Cannot save {name} skeleton and animation")
        unreal.log(f"GILDED_CROWN_ANIMATED {name}")
    unreal.log(f"GILDED_CROWN_IMPORTED {name}")

# Import the native textured Hunyuan3D exterior GLBs, not the procedural
# placeholders. The MSI render workflow retains these exact named outputs.
exterior_names = ("StoneWall", "BarrelsAndCrate", "Planters", "Window", "Lantern", "Banner", "Tankard")
exterior_root = Path(os.environ.get("MINDCONTROL_HD_EXTERIOR_ROOT", r"D:\3D\MindControl-Exterior"))
for name in exterior_names:
    override = os.environ.get("MINDCONTROL_HD_" + name.upper() + "_GLB")
    candidates = [Path(override)] if override else [
        p for p in exterior_root.glob("HD-Props-Dec07-*/exterior/" + name + "/" + name + ".glb")
        if p.is_file()
    ]
    if not candidates:
        raise RuntimeError(f"Missing native HD exterior GLB {name} in {exterior_root}; do not package placeholder facade")
    source = max(candidates, key=lambda p: p.stat().st_mtime)
    doc, binary = read_glb(str(source))
    if not any("baseColorTexture" in m.get("pbrMetallicRoughness", {}) for m in doc.get("materials", [])):
        raise RuntimeError(f"HD exterior model has no base color texture: {source}")
    target = f"{destination}/{name}"
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    prepared = source
    if name == "Tankard":
        prepared = root / "Tankard.glb"
        count = prepare_tankard(doc, binary, prepared)
        unreal.log(f"CROWN_ALE_SURFACE {count}")
    data = unreal.InterchangeManager.create_source_data(str(prepared))
    if not manager.import_asset(target, data, params):
        raise RuntimeError(f"HD exterior import failed: {source}")
    imported = [assets.load_asset(path) for path in assets.list_assets(target, recursive=True)]
    meshes = [asset for asset in imported if isinstance(asset, unreal.StaticMesh)]
    if len(meshes) != 1:
        raise RuntimeError(f"Expected one native static mesh for {name}; found {len(meshes)}")
    mesh = meshes[0]
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    assign_materials(mesh, mesh.get_editor_property("static_materials"), doc, binary, target + "/MobileMaterials")
    save_at(mesh, f"{target}/{name}")
    if not assets.save_directory(target, only_if_is_dirty=False, recursive=True):
        raise RuntimeError(f"Cannot save HD exterior {name}")
    unreal.log(f"GILDED_CROWN_HD_IMPORTED {name} {hashlib.sha256(source.read_bytes()).hexdigest()} {source}")

barmaids = (
    ("BarmaidDark", "MINDCONTROL_BARMAID_DARK_GLB", r"D:\3D\Barmaid_Walk_Clean_Serve_BackTextureFix.glb",
     "bf3ebd83c9925f366aeb13b3ed28ef2abc577a7175dd1f4f4a0ddfa4494da990"),
    ("BarmaidBlonde", "MINDCONTROL_BARMAID_BLONDE_GLB", r"D:\3D\Barmaid_Blonde_FingerCurl.glb",
     "1069e924f7f8b862e0c69aee24047ef693dfb0bd1373bb473fc0d47c8bbdc2e6"),
)
for name, env, default_path, expected_sha in barmaids:
    source = Path(os.environ.get(env, default_path))
    if not source.is_file():
        raise RuntimeError(f"Missing approved barmaid GLB {name}: {source}; refusing incomplete APK")
    if hashlib.sha256(source.read_bytes()).hexdigest() != expected_sha:
        raise RuntimeError(f"Unexpected approved GLB hash for {name}: {source}")
    # Keep the verified source intact. Interchange uses the original filename
    # and the complete set of tracks in this run's private prepared copy.
    prepared = root / name / source.name
    prepared.parent.mkdir(exist_ok=True, parents=True)
    kit = "KitBlonde" if name == "BarmaidBlonde" else "KitDark"
    storage = root / (kit + ".glb")
    add_duet(source, prepared, name == "BarmaidBlonde", storage)
    # The barrel version is extracted from the very same shaft, fittings
    # and silk as the skinned kit, at its full-size pickup pose.
    kit_target = f"{destination}/{kit}"
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    if not manager.import_asset(kit_target, unreal.InterchangeManager.create_source_data(str(storage)), params):
        raise RuntimeError(f"Cannot import show props for {name}")
    stored = [assets.load_asset(path) for path in assets.list_assets(kit_target, recursive=True)]
    stored_mesh, = [obj for obj in stored if isinstance(obj, unreal.StaticMesh)]
    doc, binary = read_glb(str(storage))
    assign_materials(stored_mesh, stored_mesh.get_editor_property("static_materials"), doc, binary,
                     kit_target + "/MobileMaterials")
    save_at(stored_mesh, f"{kit_target}/{kit}")
    if not assets.save_directory(kit_target, only_if_is_dirty=False, recursive=True):
        raise RuntimeError(f"Cannot save {kit}")
    unreal.log(f"CROWN_KIT_IMPORTED {kit}")
    source = prepared
    target = f"{destination}/{name}"
    params = unreal.ImportAssetParameters()
    params.is_automated = True
    data = unreal.InterchangeManager.create_source_data(str(source))
    if not manager.import_asset(target, data, params):
        raise RuntimeError(f"Barmaid Interchange import failed: {source}")
    imported = [assets.load_asset(path) for path in assets.list_assets(target, recursive=True)]
    meshes = [asset for asset in imported if isinstance(asset, unreal.SkeletalMesh)]
    if len(meshes) != 1:
        raise RuntimeError(f"Expected exactly one skeletal mesh for {name}")
    mesh = meshes[0]
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    doc, binary = read_glb(str(source))
    assign_materials(mesh, mesh.get_editor_property("materials"), doc, binary, target + "/MobileMaterials")
    save_at(mesh, f"{target}/{name}")
    sequences = [asset for asset in imported if isinstance(asset, unreal.AnimSequence)]
    clips = ("Walk_Fast_Loop", "Bend_Clean_Wipe", "Serve_Drinks", "Crown_Duet", "Crown_Props")
    for clip in clips:
        key = clip.replace("_", "").lower()
        matches = [seq for seq in sequences if key in seq.get_name().replace("_", "").lower()]
        if len(matches) != 1:
            raise RuntimeError(f"Expected one {clip} sequence for {name}; found {[s.get_name() for s in sequences]}")
        if matches[0].get_editor_property("skeleton") != mesh.get_editor_property("skeleton"):
            raise RuntimeError(f"Mismatched skeleton on {name}/{clip}")
        if clip in ("Crown_Duet", "Crown_Props"):
            # The actor remains at its brass mark. Keep the recorded pelvis
            # translation and rotation in the skeleton for steps and turns.
            matches[0].set_editor_property("enable_root_motion", False)
            matches[0].set_editor_property("force_root_lock", False)
            duration = matches[0].get_editor_property("sequence_length")
            expected_duration = 16. if clip == "Crown_Duet" else 2.
            if abs(duration - expected_duration) > .045:
                raise RuntimeError(f"Unexpected duration of {name}/{clip}, got {duration}")
        save_at(matches[0], f"{target}/{clip}")
    if not assets.save_directory(target, only_if_is_dirty=False, recursive=True):
        raise RuntimeError(f"Cannot save {name} skeleton and clips")
    unreal.log(f"GILDED_CROWN_BARMAID_IMPORTED {name} {len(clips)}")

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

import_hearth(destination)
unreal.log(f"GILDED_CROWN_IMPORT_COMPLETE {len(names)}")
