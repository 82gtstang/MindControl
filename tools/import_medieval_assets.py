import unreal
import os
root=os.environ.get("MEDIEVAL_ASSET_DIR")
if not root or not os.path.isdir(root):
    raise RuntimeError("MEDIEVAL_ASSET_DIR must point to generated GLB assets")
dest="/Game/Environment/MindControl/Medieval"
names=["H5_Cottage","H5_Cottage_OneStory","H5_Cottage_TwoStory","A2_ArmorStand","A2_Shelves","A2_Armory","A2_Shield","Blacksmith_Sword","Blacksmith_Anvil","Sorcerer_Potion","Blacksmith_Shop","Sorcerer_Shop"]+["Herb_"+n for n in ("Lavender","Chamomile","Bloodleaf","Mint","Silverleaf","BlueSage","Firebloom","Moonflower","LemonBalm","Yarrow")]
names += ["Stag_Inn","Market_Fountain","Market_Stall_Red","Market_Stall_Green","General_Store","Guild_Hall","Town_Temple"]
import hashlib
import json
import re
import struct
import tempfile

# Use self-contained project materials, rather than Interchange plugin master
# materials which can resolve to the default grid in Android ES3.1 cooks.
MEL=unreal.MaterialEditingLibrary
ASSET_TOOLS=unreal.AssetToolsHelpers.get_asset_tools()
ASSETS=unreal.EditorAssetLibrary
MATERIAL_DEST=dest+"/MobileMaterials"
material_cache={}
texture_cache={}

def read_glb(path):
    with open(path,"rb") as f:
        magic,version,total=struct.unpack("<4sII",f.read(12))
        if magic!=b"glTF" or version!=2:
            raise RuntimeError("Invalid GLB: "+path)
        length,kind=struct.unpack("<II",f.read(8))
        doc=json.loads(f.read(length))
        length,kind=struct.unpack("<II",f.read(8))
        binary=f.read(length)
    return doc,binary

def texture_for(doc,binary,idx,normal):
    image=doc["images"][doc["textures"][idx]["source"]]
    view=doc["bufferViews"][image["bufferView"]]
    start=view.get("byteOffset",0)
    data=binary[start:start+view["byteLength"]]
    key=hashlib.sha256(data).hexdigest()[:20]+("_N" if normal else "_C")
    if key in texture_cache:
        return texture_cache[key]
    name="T_"+key
    path=MATERIAL_DEST+"/"+name
    asset=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None
    if not asset:
        with tempfile.TemporaryDirectory() as work:
            filename=os.path.join(work,name+(".jpg" if image.get("mimeType")=="image/jpeg" else ".png"))
            with open(filename,"wb") as f: f.write(data)
            task=unreal.AssetImportTask()
            task.filename=filename; task.destination_path=MATERIAL_DEST
            task.automated=True; task.replace_existing=True; task.save=False
            task.factory=unreal.TextureFactory()
            ASSET_TOOLS.import_asset_tasks([task])
        asset=ASSETS.load_asset(path)
    if not isinstance(asset,unreal.Texture2D):
        raise RuntimeError("Missing extracted medieval texture "+name)
    if normal:
        asset.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_NORMALMAP)
        asset.set_editor_property("srgb",False)
        # glTF uses OpenGL tangent-space normal maps.
        asset.set_editor_property("flip_green_channel",True)
    else:
        asset.set_editor_property("srgb",True)
    ASSETS.save_loaded_asset(asset)
    texture_cache[key]=asset
    return asset

def material_for(doc,binary,index):
    spec=doc["materials"][index]
    pbr=spec.get("pbrMetallicRoughness",{})
    base=pbr.get("baseColorTexture")
    norm=spec.get("normalTexture")
    color_texture=texture_for(doc,binary,base["index"],False) if base else None
    normal_texture=texture_for(doc,binary,norm["index"],True) if norm else None
    factor=pbr.get("baseColorFactor",[1,1,1,1])
    key=hashlib.sha256(repr((spec.get("name"),factor,pbr.get("roughnessFactor"),pbr.get("metallicFactor"),spec.get("emissiveFactor"),str(color_texture.get_name()) if color_texture else "",str(normal_texture.get_name()) if normal_texture else "")).encode()).hexdigest()[:20]
    if key in material_cache:
        return material_cache[key]
    aliases={"Weathered oak":"Oak","Lime plaster":"Plaster","Limestone":"Limestone","Terracotta 0":"Terracotta0","Terracotta 1":"Terracotta1","Terracotta 2":"Terracotta2"}
    name="M_Raven_"+aliases.get(spec.get("name"),key)
    path=MATERIAL_DEST+"/"+name
    mat=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else ASSET_TOOLS.create_asset(name,MATERIAL_DEST,unreal.Material,unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Could not create mobile material "+name)
    MEL.delete_all_material_expressions(mat)
    def node(cls):
        return MEL.create_material_expression(mat,cls)
    def output(n,pin,prop):
        if not MEL.connect_material_property(n,pin,prop):
            raise RuntimeError("Could not connect "+str(prop)+" on "+name)
    def scalar(value,prop):
        n=node(unreal.MaterialExpressionConstant);n.set_editor_property("r",float(value));output(n,"",prop)
    def sample(tex,sampler,prop):
        n=node(unreal.MaterialExpressionTextureSample)
        n.set_editor_property("texture",tex);n.set_editor_property("sampler_type",sampler)
        output(n,"RGB",prop)
    if color_texture:
        sample(color_texture,unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        n=node(unreal.MaterialExpressionConstant3Vector)
        n.set_editor_property("constant",unreal.LinearColor(*factor))
        output(n,"",unreal.MaterialProperty.MP_BASE_COLOR)
    if normal_texture:
        sample(normal_texture,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,unreal.MaterialProperty.MP_NORMAL)
    scalar(pbr.get("roughnessFactor",.8),unreal.MaterialProperty.MP_ROUGHNESS)
    scalar(pbr.get("metallicFactor",0),unreal.MaterialProperty.MP_METALLIC)
    emission=spec.get("emissiveFactor",[0,0,0])
    if max(emission)>0:
        n=node(unreal.MaterialExpressionConstant3Vector)
        n.set_editor_property("constant",unreal.LinearColor(*emission,1))
        output(n,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MEL.recompile_material(mat)
    ASSETS.save_loaded_asset(mat)
    material_cache[key]=mat
    return mat

def normalized(name):
    return re.sub(r"[^a-z0-9]","",str(name).lower())

def assign_materials(asset,slots,doc,binary):
    primitives=[p["material"] for mesh in doc["meshes"] for p in mesh["primitives"] if "material" in p]
    order=list(dict.fromkeys(primitives))
    lookup={normalized(doc["materials"][i].get("name","")):i for i in order}
    if len(slots)!=len(order):
        raise RuntimeError("Material/primitive count mismatch for "+asset.get_name())
    used=set()
    for k,slot in enumerate(slots):
        original=slot.get_editor_property("material_interface")
        candidates=[normalized(slot.get_editor_property("material_slot_name")), normalized(slot.get_editor_property("imported_material_slot_name"))]
        if original: candidates.append(normalized(original.get_name()))
        index=next((lookup[n] for n in candidates if n in lookup and lookup[n] not in used),None)
        if index is None:
            index=next((i for n,i in lookup.items() if n and i not in used and any(n in c for c in candidates)),None)
        if index is None:
            index=next(i for i in order if i not in used)
            unreal.log_warning("MEDIEVAL_SLOT_ORDER_FALLBACK "+asset.get_name()+" "+str(k))
        used.add(index)
        mat=material_for(doc,binary,index)
        asset.set_material(k,mat)
        unreal.log("MEDIEVAL_MOBILE_MATERIAL "+asset.get_name()+" "+str(k)+" "+doc["materials"][index].get("name","")+" "+mat.get_path_name())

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
        doc,binary=read_glb(source)
        assign_materials(asset,slots,doc,binary)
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
