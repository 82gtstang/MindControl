import unreal
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from gltf_mobile_materials import assign_materials, read_glb, material_for, normalized

root=os.environ.get("MEDIEVAL_ASSET_DIR")
if not root or not os.path.isdir(root):
    raise RuntimeError("MEDIEVAL_ASSET_DIR must point to generated GLB assets")
dest="/Game/Environment/MindControl/Medieval"
names=["H5_Cottage","H5_Cottage_OneStory","H5_Cottage_TwoStory","A2_ArmorStand","A2_Shelves","A2_Armory","A2_Shield","Blacksmith_Sword","Blacksmith_Anvil","Sorcerer_Potion","Blacksmith_Shop","Sorcerer_Shop"]+["Herb_"+n for n in ("Lavender","Chamomile","Bloodleaf","Mint","Silverleaf","BlueSage","Firebloom","Moonflower","LemonBalm","Yarrow","BloodMoss","Garlic","Ginseng","Mandrake","Nightshade")]
names += ["Stag_Inn","Market_Fountain","Market_Stall_Red","Market_Stall_Green","Market_Stall_Ochre","General_Store","Guild_Hall","Town_Temple"]

names += ["Grove_Sedge","Grove_Meadow"]
market_props = ['Market_'+kind for kind in ['Apothecary', 'Bakery', 'Produce', 'Textiles', 'Sapphire', 'Loaf', 'Cobbles', 'RoyalFountain', 'Pennant', 'Cascade', 'Flowers']]
market_cast = ['Fair_'+kind for kind in ['Apothecary', 'Weaver', 'Guard', 'Wayfarer', 'Magus', 'Ranger']]
names += market_props + market_cast
ford_trees = ["Grove_Ford"+kind for kind in ("Willow","Oak","Birch","Spruce","Apple","Maple")]
ford_bank = ["Bank_"+kind for kind in ("Fern","Heather","MossRock","Limestone","Pebbles","Rush","Cobbles","Wall")]
ford_shrubs = ["Grove_Ford"+kind for kind in ("Hazel","Juniper","Rose")]
ford_wood = ["Grove_FordSnag","Grove_FordBough"]
landscape = ford_trees + ford_bank + ford_shrubs + ford_wood
names += landscape
# Three fracture-enabled town models need their LOD0 vertex and index buffers
# in the cooked APK. Leave CPU copies disabled for the rest of the landscape.
repair_buildings = {"H5_Cottage_OneStory", "Blacksmith_Shop", "General_Store"}
repair_cast = ["Fair_Carpenter", "Fair_Stonemason"]
crew_root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "RepairCrew")


def crew_surfaces(name, slots, doc):
    """Identify both UV0 surfaces before binding them to the imported skeleton."""
    role = name.removeprefix("Fair_")
    labels = {"Workwear_" + role, "Portrait_" + role}
    parts = [part for mesh in doc["meshes"] for part in mesh["primitives"]]
    if len(doc.get("skins", [])) != 1 or len(parts) != 2 or len(slots) != 2:
        raise RuntimeError("Expected a single rig with two surfaces for " + name)
    expected = {}
    for part in parts:
        attrs = part["attributes"]
        if not {"POSITION", "NORMAL", "TEXCOORD_0", "JOINTS_0", "WEIGHTS_0"}.issubset(attrs):
            raise RuntimeError("Missing skinned UV0 geometry on " + name)
        index = part["material"]
        spec = doc["materials"][index]
        label = spec["name"]
        if label not in labels or label in expected:
            raise RuntimeError("Incorrect worker surface on " + name + ": " + label)
        tex = spec["pbrMetallicRoughness"]["baseColorTexture"]
        image = doc["images"][doc["textures"][tex["index"]]["source"]]
        if tex.get("texCoord", 0) != 0 or "bufferView" not in image or image.get("mimeType") != "image/jpeg":
            raise RuntimeError("Missing embedded UV0 JPEG on " + label)
        expected[label] = index

    # Resolve *both* slot names before falling back to primitive order. This
    # handles versions of Interchange which leave one of the two names blank.
    matched = {}
    for k, slot in enumerate(slots):
        original = slot.get_editor_property("material_interface")
        keys = [normalized(slot.get_editor_property(prop))
                for prop in ("material_slot_name", "imported_material_slot_name")]
        if original:
            keys.append(normalized(original.get_name()))
        for key in keys:
            hits = [label for label in expected if normalized(label) in key]
            if len(hits) == 1 and hits[0] not in matched.values():
                matched[k] = hits[0]
                break
    for k, slot in enumerate(slots):
        if k not in matched:
            matched[k] = next(label for label in expected if label not in matched.values())
            unreal.log_warning(f"REPAIR_CREW_UNNAMED_SLOT {name} {k} {matched[k]}")
    # The ordinary mobile binder recognizes the explicit names and marks the
    # resulting UV0 materials for use with skeletal meshes. Neither label opts
    # into the fair's Blink or ClothDye shaders, which need a second UV chart.
    for k, slot in enumerate(slots):
        slot.set_editor_property("material_slot_name", unreal.Name(matched[k]))
        slots[k] = slot
    return [expected[matched[k]] for k in range(len(slots))]


for name in names + repair_cast:
    is_crew = name in repair_cast
    is_actor = name in market_cast or is_crew
    source = os.path.join(crew_root if is_crew else root, name + ".glb")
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
    sequences=[]
    for asset_path in unreal.EditorAssetLibrary.list_assets(target,recursive=True):
        asset=unreal.EditorAssetLibrary.load_asset(asset_path)
        if is_actor and isinstance(asset,unreal.AnimSequence):
            sequences.append(asset)
        if isinstance(asset,unreal.SkeletalMesh if is_actor else unreal.StaticMesh):
            meshes.append(asset)
    if not meshes:
        raise RuntimeError("No matching mesh imported: "+name)
    if len(meshes)!=1:
        raise RuntimeError("Expected one combined mesh for "+name+", got "+str(len(meshes)))
    for asset in meshes:
        # Android ES3.1 uses conventional static meshes, not Nanite.
        nanite=asset.get_editor_property("nanite_settings")
        nanite.set_editor_property("enabled",False)
        asset.set_editor_property("nanite_settings",nanite)
        slots=asset.get_editor_property("materials" if is_actor else "static_materials")
        if not slots:
            raise RuntimeError("No material slots on "+name)
        doc,binary=read_glb(source)
        if name in landscape:
            spec=doc["materials"][0]
            foliage=name in ford_trees or name in ford_shrubs or name in ("Bank_Fern","Bank_Heather","Bank_Rush")
            label="RavenRiver_Leaves" if foliage else "RavenRiver_Wood" if name in ford_wood else "RavenRiver_Stone"
            if foliage and spec.get("alphaMode")!="MASK":
                raise RuntimeError("Missing leaf cutout on "+name)
            if (len(slots)!=1 or spec["name"]!=label or "normalTexture" not in spec or
                    "baseColorTexture" not in spec["pbrMetallicRoughness"]):
                raise RuntimeError("Missing landscape material or surface relief on "+name)
            triangles=sum(doc["accessors"][p["indices"]]["count"]//3
                          for p in doc["meshes"][0]["primitives"])
            low,high=(10000,16000) if name in ford_trees else (2500,6000) if name in ford_shrubs else (1200,6000)
            if not low<=triangles<=high:
                raise RuntimeError("Unexpected Android landscape mesh density on "+name)
            unreal.log(f"FORD_MESH {name} {triangles} triangles")
        if name in ("Grove_Sedge","Grove_Meadow"):
            spec=doc["materials"][0]
            label="RavenRiver_Grass"
            if (spec["name"]!=label or len(slots)!=1 or
                    "baseColorTexture" not in spec["pbrMetallicRoughness"]):
                raise RuntimeError("Invalid canal foliage atlas on "+name)
            if name=="Grove_Meadow":
                prim=doc["meshes"][0]["primitives"][0]
                triangles=doc["accessors"][prim["indices"]]["count"]//3
                # Detect old mobile exports in the runner's persistent asset folder.
                if triangles<1800:
                    raise RuntimeError("Missing seven-bloom river meadow")
                unreal.log(f"RAVEN_BANK_MESH {name} {triangles} triangles")
        if name.startswith("Herb_"):
            spec=doc["materials"][0]
            if ("normalTexture" not in spec or "baseColorTexture" not in spec["pbrMetallicRoughness"]
                    or len(slots)!=1 or spec["name"]!="FieldBotany"):
                raise RuntimeError("Missing botany color or surface detail on "+name)
        surface_dest = dest + "/MobileMaterials"
        if is_crew:
            bindings = crew_surfaces(name, slots, doc)
        assign_materials(asset, slots, doc, binary, surface_dest)
        if is_crew:
            for slot, index in zip(asset.get_editor_property("materials"), bindings):
                material = slot.get_editor_property("material_interface")
                expected = material_for(doc, binary, index, surface_dest)
                if not material or material.get_path_name() != expected.get_path_name():
                    raise RuntimeError("Incorrect crew material binding on " + name)
                if doc["materials"][index].get("doubleSided"):
                    material.set_editor_property("two_sided", True)
                    unreal.MaterialEditingLibrary.recompile_material(material)
                    if not unreal.EditorAssetLibrary.save_loaded_asset(material, only_if_is_dirty=False):
                        raise RuntimeError("Could not save worker material on " + name)
        elif is_actor and name not in ("Fair_Apothecary","Fair_Weaver"):
            labels=[slot.get_editor_property("material_interface").get_name() for slot in asset.get_editor_property("materials")]
            if len(labels)!=2 or sum("Visage_" in label for label in labels)!=1:
                raise RuntimeError("Missing separate face and clothing materials on "+name)
        # Instanced landscape meshes need a cooked body too. Triangle collision
        # preserves the uneven outlines, shallow shingle beds and gaps between stones.
        if name in ("Bank_MossRock","Bank_Limestone","Bank_Pebbles","Bank_Wall","Bank_Cobbles",
                    "Market_Apothecary","Market_Bakery","Market_Produce","Market_Textiles","Market_RoyalFountain","Market_Cobbles","H5_Cottage","H5_Cottage_OneStory","H5_Cottage_TwoStory","A2_Armory","Blacksmith_Shop","Sorcerer_Shop","Stag_Inn","Market_Fountain","Market_Stall_Red","Market_Stall_Green","Market_Stall_Ochre","General_Store","Guild_Hall","Town_Temple"):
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
    if name in repair_buildings:
        mesh.set_editor_property("allow_cpu_access", True)
        if not mesh.get_editor_property("allow_cpu_access") or not unreal.EditorAssetLibrary.save_loaded_asset(
                mesh, only_if_is_dirty=False):
            raise RuntimeError("Cannot retain fracture geometry for " + name)
        unreal.log("REPAIR_CPU_ACCESS " + name)
    else:
        unreal.EditorAssetLibrary.save_loaded_asset(mesh)
    if is_actor:
        for clip in ("Walk_Fast_Loop","Serve_Drinks"):
            search=clip.replace("_","").lower()
            matches=[seq for seq in sequences if search in seq.get_name().replace("_","").lower()]
            if len(matches)!=1 or matches[0].get_editor_property("sequence_length") < .75:
                raise RuntimeError(name+" missing performance "+clip)
            seq=matches[0]
            if is_crew and seq.get_editor_property("skeleton") != mesh.get_editor_property("skeleton"):
                raise RuntimeError("Wrong worker rig for " + name + "/" + clip)
            dest_path=target+"/"+clip
            if seq.get_path_name().split(".")[0]!=dest_path and not unreal.EditorAssetLibrary.rename_asset(seq.get_path_name(),dest_path):
                raise RuntimeError("Cannot normalize animation "+dest_path)
            if not unreal.EditorAssetLibrary.save_asset(dest_path,only_if_is_dirty=False):
                raise RuntimeError("Cannot save "+dest_path)
        unreal.EditorAssetLibrary.save_directory(target,only_if_is_dirty=False,recursive=True)
    unreal.log(("REPAIR_WORKER_IMPORTED " if is_crew else "MEDIEVAL_IMPORTED ") + name)
unreal.log("REPAIR_CREW_COMPLETE " + str(len(repair_cast)))

import spell_light
spell_light.build(dest)
for key in ("M_SpellLight", "M_RavenCombustion", "M_RavenFirepot", "T_RavenFirepot"):
    if not unreal.EditorAssetLibrary.does_asset_exist(dest + "/" + key):
        raise RuntimeError("Missing cooked firepot resource: " + key)
unreal.log("RAVEN_FIREPOT_READY")
# The existing workflow checks the original generated batch separately.
unreal.log("MEDIEVAL_IMPORT_COMPLETE "+str(len(names)))


# The original approved GLBs are delivered separately to the MSI's D: drive.
# Import them only when the complete pack is available; never remove fallback signs on a missing pack.
import zipfile
import tempfile
pack=os.environ.get("MINDCONTROL_SHOP_SIGNS",r"D:\3D\MindControl_Shop_Signs.zip")
sign_names=("Sign_Pub","Sign_Inn","Sign_GeneralStore","Sign_Guild","Sign_Armory","Sign_Blacksmith","Sign_Sorcerer")
if os.path.isfile(pack):
    sign_dest="/Game/Environment/MindControl/ShopSigns"
    with tempfile.TemporaryDirectory() as temp:
        with zipfile.ZipFile(pack) as archive:
            for name in sign_names:
                filename=name+".glb"
                with open(os.path.join(temp,filename),"wb") as output:
                    output.write(archive.read(filename))
        for name in sign_names:
            source=os.path.join(temp,name+".glb")
            doc,binary=read_glb(source)
            target=sign_dest+"/"+name
            if unreal.EditorAssetLibrary.does_directory_exist(target):
                if not unreal.EditorAssetLibrary.delete_directory(target):
                    raise RuntimeError("Cannot replace previous shop sign "+name)
            manager=unreal.InterchangeManager.get_interchange_manager_scripted()
            params=unreal.ImportAssetParameters()
            params.is_automated=True
            if not manager.import_asset(target,unreal.InterchangeManager.create_source_data(source),params):
                raise RuntimeError("Shop sign import failed: "+name)
            meshes=[unreal.EditorAssetLibrary.load_asset(path) for path in unreal.EditorAssetLibrary.list_assets(target,recursive=True)]
            meshes=[asset for asset in meshes if isinstance(asset,unreal.StaticMesh)]
            if len(meshes)!=1:
                raise RuntimeError("Expected one combined hanging sign: "+name)
            mesh=meshes[0]
            nanite=mesh.get_editor_property("nanite_settings")
            nanite.set_editor_property("enabled",False)
            mesh.set_editor_property("nanite_settings",nanite)
            assign_materials(mesh,mesh.get_editor_property("static_materials"),doc,binary,sign_dest+"/MobileMaterials")
            canonical=target+"/"+name
            if mesh.get_path_name().split(".")[0]!=canonical:
                if not unreal.EditorAssetLibrary.rename_asset(mesh.get_path_name(),canonical):
                    raise RuntimeError("Cannot normalize shop sign: "+name)
                mesh=unreal.EditorAssetLibrary.load_asset(canonical)
            unreal.EditorAssetLibrary.save_loaded_asset(mesh,only_if_is_dirty=False)
            unreal.log("SHOP_SIGN_IMPORTED "+name)
    unreal.log("SHOP_SIGN_IMPORT_COMPLETE 7")
else:
    unreal.log_warning("SHOP_SIGN_PACK_MISSING "+pack+"; existing sign assets/fallback labels retained")

from import_town_walkers import import_walkers
import_walkers()

from import_red_maggie import import_red_maggie
import_red_maggie()
