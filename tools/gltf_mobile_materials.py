import unreal
import os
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

def texture_for(doc,binary,idx,normal,material_dest):
    image=doc["images"][doc["textures"][idx]["source"]]
    view=doc["bufferViews"][image["bufferView"]]
    start=view.get("byteOffset",0)
    data=binary[start:start+view["byteLength"]]
    key=hashlib.sha256(data).hexdigest()[:20]+("_N" if normal else "_C")
    key = (material_dest, key)
    if key in texture_cache:
        return texture_cache[key]
    name="T_"+key[1]
    path=material_dest+"/"+name
    asset=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else None
    if not asset:
        with tempfile.TemporaryDirectory() as work:
            filename=os.path.join(work,name+(".jpg" if image.get("mimeType")=="image/jpeg" else ".png"))
            with open(filename,"wb") as f: f.write(data)
            task=unreal.AssetImportTask()
            task.filename=filename; task.destination_path=material_dest
            task.automated=True; task.replace_existing=True; task.save=False
            task.factory=unreal.TextureFactory()
            ASSET_TOOLS.import_asset_tasks([task])
        asset=ASSETS.load_asset(path)
    if not isinstance(asset,unreal.Texture2D):
        raise RuntimeError("Missing extracted glTF texture "+name)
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

def material_for(doc,binary,index,material_dest):
    spec=doc["materials"][index]
    pbr=spec.get("pbrMetallicRoughness",{})
    base=pbr.get("baseColorTexture")
    norm=spec.get("normalTexture")
    color_texture=texture_for(doc,binary,base["index"],False,material_dest) if base else None
    normal_texture=texture_for(doc,binary,norm["index"],True,material_dest) if norm else None
    factor=pbr.get("baseColorFactor",[1,1,1,1])
    key=hashlib.sha256(repr((spec.get("name"),factor,pbr.get("roughnessFactor"),pbr.get("metallicFactor"),spec.get("emissiveFactor"),str(color_texture.get_name()) if color_texture else "",str(normal_texture.get_name()) if normal_texture else "")).encode()).hexdigest()[:20]
    key = (material_dest, key)
    if key in material_cache:
        return material_cache[key]
    aliases={"Weathered oak":"Oak","Lime plaster":"Plaster","Limestone":"Limestone","Terracotta 0":"Terracotta0","Terracotta 1":"Terracotta1","Terracotta 2":"Terracotta2"}
    name="M_Raven_"+aliases.get(spec.get("name"),key[1])
    if spec.get("name","").startswith(("Visage_","Stag_")):
        name="M_Raven_"+spec["name"]
    path=material_dest+"/"+name
    mat=ASSETS.load_asset(path) if ASSETS.does_asset_exist(path) else ASSET_TOOLS.create_asset(name,material_dest,unreal.Material,unreal.MaterialFactoryNew())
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
    label=spec.get("name","")
    tankard=material_dest.endswith("/GildedCrown/Runtime/Tankard/MobileMaterials")
    dyed=label=="Market_Dye" or label.startswith("Brocade_")
    def sample(tex,sampler,prop):
        n=node(unreal.MaterialExpressionTextureSample)
        n.set_editor_property("texture",tex);n.set_editor_property("sampler_type",sampler)
        if not (dyed or tankard) or prop!=unreal.MaterialProperty.MP_BASE_COLOR:
            output(n,"RGB",prop)
        return n
    if color_texture:
        base_node=sample(color_texture,unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        n=node(unreal.MaterialExpressionConstant3Vector)
        n.set_editor_property("constant",unreal.LinearColor(*factor))
        output(n,"",unreal.MaterialProperty.MP_BASE_COLOR)
        base_node=n
    if label in ("RavenRiver_Leaves","RavenRiver_Grass"):
        mat.set_editor_property("two_sided",True)
        if label=="RavenRiver_Leaves":
            mat.set_editor_property("blend_mode",unreal.BlendMode.BLEND_MASKED)
            output(base_node,"A",unreal.MaterialProperty.MP_OPACITY_MASK)
    if tankard:
        from crown_ale import wire_level
        wire_level(unreal,MEL,node,output,base_node)
    if normal_texture:
        sample(normal_texture,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,unreal.MaterialProperty.MP_NORMAL)
    if not label.startswith("Brocade_"):
        scalar(pbr.get("roughnessFactor",.8),unreal.MaterialProperty.MP_ROUGHNESS)
        scalar(pbr.get("metallicFactor",0),unreal.MaterialProperty.MP_METALLIC)
    if label.startswith("Visage_"):
        # The second UV chart differs only at the eyelids. One texture fetch
        # is enough for every phase of a blink on the mobile renderer.
        open_uv=node(unreal.MaterialExpressionTextureCoordinate)
        closed_uv=node(unreal.MaterialExpressionTextureCoordinate)
        closed_uv.set_editor_property("coordinate_index",1)
        blink=node(unreal.MaterialExpressionScalarParameter)
        blink.set_editor_property("parameter_name",unreal.Name("Blink"))
        blink.set_editor_property("default_value",0.)
        mix=node(unreal.MaterialExpressionLinearInterpolate)
        for expr,port in [(open_uv,"A"),(closed_uv,"B"),(blink,"Alpha")]:
            if not MEL.connect_material_expressions(expr,"",mix,port):
                raise RuntimeError("Cannot wire eyelid aperture "+port)
        if not any(MEL.connect_material_expressions(mix,"",base_node,pin) for pin in ("UVs","Coordinates","")):
            raise RuntimeError("Cannot wire eyelid UVs")
        scalar(.26,unreal.MaterialProperty.MP_SPECULAR)
    emission=spec.get("emissiveFactor",[0,0,0])
    is_hall=label.startswith("Hall_") and "/GildedCrown/" in material_dest
    if label.startswith("RavenBazaar_"):
        strength=spec.get("extensions",{}).get("KHR_materials_emissive_strength",{}).get("emissiveStrength",1.)
        emission=[v*min(strength,5.) for v in emission]
    if label=="Mkt_BlueStandard" or label.startswith(("Visage_","Brocade_")):
        mat.set_editor_property("two_sided",True)
    if dyed:
        # The rest-pose fabric and hair masks follow the skin through every pose.
        coord=node(unreal.MaterialExpressionTextureCoordinate)
        coord.set_editor_property("coordinate_index",1 if label=="Market_Dye" else 0)
        dye=node(unreal.MaterialExpressionCustom)
        dye.set_editor_property("output_type",unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        inputs=[]
        wires=[("Original",base_node,"RGB"),("Regions",coord,"")]
        for param in ("ClothDye","HairDye"):
            color=node(unreal.MaterialExpressionVectorParameter)
            color.set_editor_property("parameter_name",unreal.Name(param))
            color.set_editor_property("default_value",unreal.LinearColor(1.,1.,1.,1.))
            wires.append((param,color,""))
        for label_in,_,_ in wires:
            port=unreal.CustomInput()
            port.set_editor_property("input_name",label_in)
            inputs.append(port)
        dye.set_editor_property("inputs",inputs)
        weights="saturate(Regions.xy)"
        # A Blender texture grid uses a bottom-left origin. UV0 is V-flipped at export.
        if label.startswith("Brocade_"):
            weights="float2(step(Regions.y,0.25),0.0)"
            # Row two contains mail, burnished steel, brass and dark iron.
            # Coordinates use the glTF top-left convention after export.
            for prop,code in [
                (unreal.MaterialProperty.MP_ROUGHNESS,"lerp(.64,.32,metalMask)"),
                (unreal.MaterialProperty.MP_METALLIC,"metalMask*.68")]:
                shine=node(unreal.MaterialExpressionCustom)
                shine.set_editor_property("output_type",unreal.CustomMaterialOutputType.CMOT_FLOAT1)
                uv=unreal.CustomInput()
                uv.set_editor_property("input_name","Chart")
                shine.set_editor_property("inputs",[uv])
                shine.set_editor_property("code","float metalMask = step(.25,Chart.y)*step(Chart.y,.5); return "+code+";")
                if not MEL.connect_material_expressions(coord,"",shine,"Chart"):
                    raise RuntimeError("Cannot wire costume atlas")
                output(shine,"",prop)
        dye.set_editor_property("code","float2 w="+weights+"; return Original.rgb * lerp(float3(1,1,1),ClothDye.rgb,w.x) * lerp(float3(1,1,1),HairDye.rgb,w.y);")
        for label_in,src,pin in wires:
            if not MEL.connect_material_expressions(src,pin,dye,label_in):
                raise RuntimeError("Market tint connection failed "+label_in)
        output(dye,"",unreal.MaterialProperty.MP_BASE_COLOR)
    if is_hall:
        # Thin textiles and leaded panes share their front and back surfaces.
        if label[5:] in ("Claret","Velvet","Sapphire","Gold","Twilight","Dusk","Honey"):
            mat.set_editor_property("two_sided",True)
        strength=spec.get("extensions",{}).get("KHR_materials_emissive_strength",{}).get("emissiveStrength",1.)
        emission=[v*min(strength,4.) for v in emission]
    if max(emission)>0:
        n=node(unreal.MaterialExpressionConstant3Vector)
        n.set_editor_property("constant",unreal.LinearColor(*emission,1))
        output(n,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    elif is_hall:
        # Warm indirect component independent of mobile per-object light limits.
        # UV1.R was sampled at mesh vertices from the candle and lantern positions.
        def connect(src,pin,dst,input_name):
            if not MEL.connect_material_expressions(src,pin,dst,input_name):
                raise RuntimeError("Hall candlelight connection failed: "+label)
        coord=node(unreal.MaterialExpressionTextureCoordinate)
        coord.set_editor_property("coordinate_index",1)
        light=node(unreal.MaterialExpressionComponentMask)
        for channel in ("r","g","b","a"):
            light.set_editor_property(channel,channel=="r")
        connect(coord,"",light,"")
        tint=node(unreal.MaterialExpressionConstant3Vector)
        tint.set_editor_property("constant",unreal.LinearColor(.87,.51,.26,1))
        pool=node(unreal.MaterialExpressionMultiply)
        connect(light,"",pool,"A")
        connect(tint,"",pool,"B")
        result=node(unreal.MaterialExpressionMultiply)
        connect(base_node,"RGB" if color_texture else "",result,"A")
        connect(pool,"",result,"B")
        output(result,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MEL.recompile_material(mat)
    ASSETS.save_loaded_asset(mat)
    material_cache[key]=mat
    return mat

def normalized(name):
    return re.sub(r"[^a-z0-9]","",str(name).lower())

def assign_materials(asset,slots,doc,binary,material_dest):
    primitives=[p["material"] for mesh in doc["meshes"] for p in mesh["primitives"] if "material" in p]
    order=list(dict.fromkeys(primitives))
    lookup={normalized(doc["materials"][i].get("name","")):i for i in order}
    if len(slots)!=len(order):
        raise RuntimeError("Material/primitive count mismatch for "+asset.get_name())
    used=set()
    skeletal=isinstance(asset,unreal.SkeletalMesh)
    for k,slot in enumerate(slots):
        original=slot.get_editor_property("material_interface")
        candidates=[normalized(slot.get_editor_property("material_slot_name")), normalized(slot.get_editor_property("imported_material_slot_name"))]
        if original: candidates.append(normalized(original.get_name()))
        index=next((lookup[n] for n in candidates if n in lookup and lookup[n] not in used),None)
        if index is None:
            index=next((i for n,i in lookup.items() if n and i not in used and any(n in c for c in candidates)),None)
        if index is None:
            index=next(i for i in order if i not in used)
            unreal.log_warning("GLTF_SLOT_ORDER_FALLBACK "+asset.get_name()+" "+str(k))
        used.add(index)
        mat=material_for(doc,binary,index,material_dest)
        if skeletal:
            MEL.set_material_usage(mat,unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
            MEL.recompile_material(mat)
            ASSETS.save_loaded_asset(mat)
            slot.set_editor_property("material_interface",mat)
            slots[k]=slot
        else:
            asset.set_material(k,mat)
        unreal.log("GLTF_MOBILE_MATERIAL "+asset.get_name()+" "+str(k)+" "+doc["materials"][index].get("name","")+" "+mat.get_path_name())
    if skeletal:
        asset.set_editor_property("materials",slots)
