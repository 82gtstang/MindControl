import unreal
import os
root=os.environ.get("MEDIEVAL_ASSET_DIR")
if not root or not os.path.isdir(root):
    raise RuntimeError("MEDIEVAL_ASSET_DIR must point to generated GLB assets")
dest="/Game/Environment/MindControl/Medieval"
names=["H5_Cottage","H5_Cottage_OneStory","H5_Cottage_TwoStory","A2_ArmorStand","A2_Shelves","A2_Armory","A2_Shield","Blacksmith_Sword","Blacksmith_Anvil","Sorcerer_Potion","Blacksmith_Shop","Sorcerer_Shop"]+["Herb_"+n for n in ("Lavender","Chamomile","Bloodleaf","Mint","Silverleaf","BlueSage","Firebloom","Moonflower","LemonBalm","Yarrow")]
names += ["Stag_Inn","Market_Fountain","Market_Stall_Red","Market_Stall_Green","General_Store","Guild_Hall","Town_Temple"]
for name in names:
    source=os.path.join(root,name+".glb")
    if not os.path.isfile(source):
        raise RuntimeError("Missing "+source)
    manager=unreal.InterchangeManager.get_interchange_manager_scripted()
    data=unreal.InterchangeManager.create_source_data(source)
    params=unreal.ImportAssetParameters()
    params.is_automated=True
    target=dest+"/"+name
    if not manager.import_asset(target,data,params):
        raise RuntimeError("Interchange import failed: "+name)
    meshes=[]
    for asset_path in unreal.EditorAssetLibrary.list_assets(target,recursive=True):
        asset=unreal.EditorAssetLibrary.load_asset(asset_path)
        if isinstance(asset,unreal.StaticMesh):
            meshes.append(asset)
    if not meshes:
        raise RuntimeError("No static meshes imported: "+name)
    if len(meshes)!=1:
        raise RuntimeError("Expected one combined static mesh for "+name+", got "+str(len(meshes)))
    for asset in meshes:
        # Android ES3.1 uses conventional static meshes, not Nanite.
        nanite=asset.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled",False)
        asset.set_editor_property("nanite_settings",nanite)
        slots=asset.get_editor_property("static_materials")
        if not slots:
            raise RuntimeError("No material slots on "+name)
        for slot in slots:
            material=slot.get_editor_property("material_interface")
            if material is None:
                raise RuntimeError("Unassigned material slot on "+name)
            unreal.log("MEDIEVAL_MATERIAL "+name+" "+material.get_path_name())
            parent=material
            while isinstance(parent,unreal.MaterialInstance):
                parent=parent.get_editor_property("parent")
            if isinstance(parent,unreal.Material):
                unreal.MaterialEditingLibrary.set_material_usage(parent,unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
                if parent.get_path_name().startswith("/Game/"):
                    unreal.EditorAssetLibrary.save_loaded_asset(parent)
        if name in ("H5_Cottage","H5_Cottage_OneStory","H5_Cottage_TwoStory","A2_Armory","Blacksmith_Shop","Sorcerer_Shop","Stag_Inn","Market_Fountain","Market_Stall_Red","Market_Stall_Green","General_Store","Guild_Hall","Town_Temple"):
            body=asset.get_editor_property("body_setup")
            if body is None:
                raise RuntimeError("Missing collision body for "+name)
            body.set_editor_property("collision_trace_flag",unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            unreal.log("MEDIEVAL_COLLISION "+name)
        unreal.EditorAssetLibrary.save_loaded_asset(asset)
    unreal.EditorAssetLibrary.save_directory(target,only_if_is_dirty=False,recursive=True)
    mesh=meshes[0]
    canonical=target+"/"+name
    if mesh.get_path_name().split(".")[0]!=canonical:
        if not unreal.EditorAssetLibrary.rename_asset(mesh.get_path_name(),canonical):
            raise RuntimeError("Cannot normalize mesh path: "+name)
        mesh=unreal.EditorAssetLibrary.load_asset(canonical)
    unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    unreal.log("MEDIEVAL_IMPORTED "+name)
unreal.log("MEDIEVAL_IMPORT_COMPLETE "+str(len(names)))
