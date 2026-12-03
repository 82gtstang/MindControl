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
    meshes = [
        asset for path in assets.list_assets(target, recursive=True)
        if isinstance(asset := assets.load_asset(path), unreal.StaticMesh)
    ]
    if len(meshes) != 1:
        raise RuntimeError(f"Expected one prepared mesh for {name}, found {len(meshes)}")
    mesh = meshes[0]
    nanite = mesh.get_editor_property("nanite_settings")
    nanite.set_editor_property("enabled", False)
    mesh.set_editor_property("nanite_settings", nanite)
    doc, binary = read_glb(str(source))
    assign_materials(mesh, mesh.get_editor_property("static_materials"), doc, binary, destination + "/MobileMaterials")
    canonical = f"{target}/{name}"
    if mesh.get_path_name().split(".")[0] != canonical:
        if not assets.rename_asset(mesh.get_path_name(), canonical):
            raise RuntimeError(f"Cannot normalize mesh path: {name}")
        mesh = assets.load_asset(canonical)
    if not assets.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Cannot save {canonical}")
    unreal.log(f"GILDED_CROWN_IMPORTED {name}")

unreal.log(f"GILDED_CROWN_IMPORT_COMPLETE {len(names)}")
