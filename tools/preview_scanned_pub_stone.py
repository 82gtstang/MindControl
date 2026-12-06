"""Actual reusable masonry wall tests using scanned PBR surfaces; no APK."""
import bpy,sys,json,math,urllib.request,hashlib
from pathlib import Path
from mathutils import Vector
import numpy as np
out=Path(sys.argv[sys.argv.index("--")+1]);out.mkdir(parents=True,exist_ok=True)
cache=out/"textures";cache.mkdir(exist_ok=True)
assets=["stone_block_wall","medieval_wall_02"]
def download(asset):
    req=urllib.request.Request("https://api.polyhaven.com/files/"+asset,headers={"User-Agent":"MindControlAssetPreview/1.0"})
    with urllib.request.urlopen(req,timeout=60) as response: info=json.load(response)
    if not isinstance(info,dict):raise RuntimeError("Unexpected file API response")
    print("Available API map keys for",asset,sorted(info),flush=True)
    aliases={"diff":("diffuse","diff","albedo","basecolor","base_color"),"nor_gl":("nor_gl","normal_gl","normal_opengl"),"rough":("rough","roughness"),"disp":("displacement","disp","height")}
    normalized={k.casefold():v for k,v in info.items()}
    paths={}
    for kind in ("diff","nor_gl","rough","disp"):
        variants=next((normalized[k] for k in aliases[kind] if k in normalized),None)
        if not isinstance(variants,dict):raise RuntimeError(f"Missing {kind} map for {asset}; API keys: {sorted(info)}")
        # Keep the 2k target but tolerate alternate file formats/resolutions.
        entry=None
        for resolution in ("2k","1k","4k"):
            level=variants.get(resolution,{})
            formats=("png","exr","jpg") if kind=="disp" else ("jpg","png","exr")
            entry=next((level[f] for f in formats if isinstance(level.get(f),dict) and "url" in level[f]),None)
            if entry:break
        if not entry:raise RuntimeError(f"No supported {kind} map for {asset}; resolutions: {sorted(variants)}")
        print("Selected",asset,kind,resolution,entry["url"],flush=True)
        url=entry["url"];dest=cache/(asset+"_"+kind+Path(url.split("?")[0]).suffix)
        if not dest.exists():
            with urllib.request.urlopen(urllib.request.Request(url,headers={"User-Agent":"MindControlAssetPreview/1.0"}),timeout=120) as res:data=res.read()
            if len(data)<1000:raise RuntimeError("Invalid texture download")
            if entry.get("md5") and hashlib.md5(data).hexdigest()!=entry["md5"]:raise RuntimeError("Texture checksum mismatch")
            dest.write_bytes(data)
        paths[kind]=dest
    return paths
def aim(o,where):o.rotation_euler=(Vector(where)-o.location).to_track_quat("-Z","Y").to_euler()
def build(asset,paths):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.engine="CYCLES";scene.cycles.device="CPU";scene.cycles.samples=32;scene.cycles.use_denoising=True
    scene.render.resolution_x=1300;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format="PNG"
    images={k:bpy.data.images.load(str(p),check_existing=True) for k,p in paths.items()}
    for k,img in images.items():
        img.colorspace_settings.name="sRGB" if k=="diff" else "Non-Color"
        img.pack()
    m=bpy.data.materials.new(asset+" scanned PBR");m.use_nodes=True
    n=m.node_tree.nodes;l=m.node_tree.links;p=n.get("Principled BSDF")
    uv=n.new("ShaderNodeTexCoord")
    for k in ("diff","nor_gl","rough"):
        tex=n.new("ShaderNodeTexImage");tex.image=images[k];tex.label=k;l.new(uv.outputs["UV"],tex.inputs["Vector"])
        if k=="diff":l.new(tex.outputs["Color"],p.inputs["Base Color"])
        elif k=="rough":l.new(tex.outputs["Color"],p.inputs["Roughness"])
        else:
            normal=n.new("ShaderNodeNormalMap");normal.inputs["Strength"].default_value=1.;l.new(tex.outputs["Color"],normal.inputs["Color"]);l.new(normal.outputs["Normal"],p.inputs["Normal"])
    # Use the matching scanned height map to form genuine shallow stone relief
    # instead of layering a second unrelated procedural brick pattern.
    height=images["disp"];w,h=height.size
    pix=np.empty(w*h*4,dtype=np.float32);height.pixels.foreach_get(pix);heights=pix.reshape(h,w,4)[:,:,0]
    # One full texture tile in a 2.8 x 2.1 m independently reusable wall module.
    nx,ny=200,150;W,H=2.8,2.1
    vertices=[];uvs=[];faces=[]
    for j in range(ny+1):
        v=j/ny
        for i in range(nx+1):
            u=i/nx;value=float(heights[min(h-1,round(v*(h-1))),min(w-1,round(u*(w-1)))])
            vertices.append(((u-.5)*W,-.075*(value-.5),v*H));uvs.append((u,v))
    for j in range(ny):
        for i in range(nx):
            a=j*(nx+1)+i;faces.append((a,a+1,a+nx+2,a+nx+1))
    mesh=bpy.data.meshes.new("Scanned stone relief module");mesh.from_pydata(vertices,[],faces);mesh.update()
    layer=mesh.uv_layers.new(name="UVMap")
    for face in mesh.polygons:
        face.use_smooth=True
        for index in face.loop_indices:layer.data[index].uv=uvs[mesh.loops[index].vertex_index]
    obj=bpy.data.objects.new("Reusable masonry wall 2.8m x 2.1m",mesh);scene.collection.objects.link(obj);obj.data.materials.append(m)
    back=bpy.data.materials.new("Wall core");back.diffuse_color=(.095,.08,.067,1);obj.data.materials.append(back)
    solid=obj.modifiers.new("Structural wall thickness","SOLIDIFY");solid.thickness=.28;solid.offset=-1;solid.material_offset=1;solid.material_offset_rim=1
    obj.select_set(True);bpy.context.view_layer.objects.active=obj;obj.asset_mark()
    dest=out/asset;dest.mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest/"StoneWall.blend"))
    bpy.ops.export_scene.gltf(filepath=str(dest/"StoneWall.glb"),export_format="GLB",use_selection=True,export_apply=True,export_lights=False,export_cameras=False)
    scene.world=bpy.data.worlds.new("Neutral daylight");scene.world.use_nodes=True
    bg=scene.world.node_tree.nodes["Background"];bg.inputs[0].default_value=(.57,.62,.72,1);bg.inputs[1].default_value=.4
    for name,loc,power,color,size in [("Raking warm key",(-2.8,-2.8,3.5),420,(1,.86,.72),2.0),("Soft fill",(3,-4,3),170,(.78,.86,1),4.0)]:
        d=bpy.data.lights.new(name,"AREA");d.energy=power;d.color=color;d.size=size;o=bpy.data.objects.new(name,d);scene.collection.objects.link(o);o.location=loc;aim(o,(0,0,1.05))
    d=bpy.data.cameras.new("Camera");camera=bpy.data.objects.new("Camera",d);scene.collection.objects.link(camera);scene.camera=camera;d.type="ORTHO"
    for name,loc,target,scale in [("front",(0,-5,1.45),(0,0,1.05),3.15),("angle",(3,-5,2.9),(0,0,1.05),3.5),("detail",(-.4,-3,1.6),(-.4,0,1.3),1.1)]:
        camera.location=loc;aim(camera,target);d.ortho_scale=scale;scene.render.filepath=str(dest/(name+".png"));bpy.ops.render.render(write_still=True)
    (dest/"source.json").write_text(json.dumps({"source":"https://polyhaven.com/a/"+asset,"license":"CC0","maps":list(paths),"dimensions_m":[W,.28,H],"geometry_vertices":len(vertices),"geometry_faces":len(faces),"notes":"Photo-derived PBR maps plus mesh relief from displacement. No APK. Powered by Poly Haven."},indent=2))
    print("WALL PREVIEW COMPLETE",asset,flush=True)
failures=[]
for asset in assets:
    try:
        print("DOWNLOAD SCANNED MATERIAL",asset,flush=True)
        build(asset,download(asset))
    except Exception as exc:
        import traceback
        traceback.print_exc()
        failures.append({"asset":asset,"error":str(exc)})
(out/"batch-report.json").write_text(json.dumps({"assets":assets,"failures":failures},indent=2))
if failures:raise RuntimeError(str(failures))
