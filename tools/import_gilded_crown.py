"""Import extracted Gilded Crown GLBs into Unreal Editor; run before cook."""
import os
from pathlib import Path
import unreal

root = Path(os.environ["GILDED_CROWN_ASSET_DIR"])
destination = "/Game/Environment/GildedCrown"
props = list(root.rglob("Gilded_Crown_Props.glb"))
characters = sorted(p for p in root.rglob("*.glb") if p.name != "Gilded_Crown_Props.glb")
if len(props) != 1 or len(characters) != 6:
    raise RuntimeError(f"Expected one prop scene and six characters; found {len(props)}, {len(characters)}")
tools = unreal.AssetToolsHelpers.get_asset_tools()
for source in props + characters:
    folder = destination + "/" + source.stem
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    meshes = []
    for path in paths:
        asset = unreal.load_asset(path)
        if isinstance(asset, unreal.StaticMesh):
            meshes.append(asset)
    if not meshes:
        raise RuntimeError(f"No static meshes imported from {source}")
    if not any(any(slot.material_interface for slot in mesh.get_editor_property("static_materials")) for mesh in meshes):
        raise RuntimeError(f"No material assignments imported from {source}")
    unreal.EditorAssetLibrary.save_directory(folder, only_if_is_dirty=False, recursive=True)
    unreal.log(f"GILDED_CROWN_IMPORTED {source.name}: {len(meshes)} meshes")
unreal.log("GILDED_CROWN_IMPORT_COMPLETE 7")
