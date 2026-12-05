"""Extract actual facade geometry into reusable, isolated Blender assets and previews."""
import bpy, sys, json, math, re
from pathlib import Path
from mathutils import Vector, Matrix
src, out, batch = sys.argv[sys.argv.index("--")+1:]
src=Path(src);out=Path(out)
out.mkdir(parents=True,exist_ok=True)
if not src.is_file():raise FileNotFoundError(src)
# (asset name, object name prefixes, optional world-space bounds center filter)
groups={
"architecture":[
("Wall_Left",["Left structural wall","Individual weathered stone"],"x<-1.3"),
("Wall_Right",["Right structural wall","Individual weathered stone"],"x>1.3"),
("Wall_Above_Entrance",["Door lintel structural wall","Individual weathered stone"],"abs(x)<=1.3"),
("Side_Wall",["Side wall"],"x<0"),
("Rear_Wall",["Rear interior wall"],""),
("Roof_Overhang",["Roof overhang"],""),
("Oak_Eave",["Dark oak eave"],""),
("Stone_Threshold",["Entrance threshold"],""),
("Cobblestone_Paving",["Weathered cobblestone"],""),
],
"doors_windows":[
("Entrance_Stone_Surround",["Door stone jamb"],""),
("Entrance_Oak_Frame",["Oak door jamb","Oak lintel"],""),
("Oak_Door_Left",["Solid oak door plank","Door cross brace","Hand forged hinge","Brass door handle"],"parent_left"),
("Oak_Door_Right",["Solid oak door plank","Door cross brace","Hand forged hinge","Brass door handle"],"parent_right"),
("Arched_Window_Left",["Amber arched glass","Oak arched window frame","Window jamb stone","Arch keystone","Deep stone window sill","Diamond iron glazing bar","Central window mullion","Window cross rail"],"x<0"),
("Arched_Window_Right",["Amber arched glass","Oak arched window frame","Window jamb stone","Arch keystone","Deep stone window sill","Diamond iron glazing bar","Central window mullion","Window cross rail"],"x>0"),
],
"signs_metal":[
("Gilded_Crown_Two_Sided_Sign",["Carved oak signboard","Gilt sculpted border","Raised pub lettering","Readable raised letters","Royal crown relief","Red crown jewel","Gold filigree"],""),
("Signboard_Blank",["Carved oak signboard","Gilt sculpted border"],""),
("Crown_Relief",["Royal crown relief","Red crown jewel"],"y<-.6"),
("Forged_Sign_Bracket",["Wall bracket upright","Extended horizontal sign arm","Bracket diagonal support","Scrolled bracket"],""),
("Hanging_Chain",["Hanging brass chain link"],"x<0"),
("Wall_Lantern",["Lantern wall mounting arm","Lantern curled hanger","Lantern cage rib","Lantern frame base","Lantern frame top","Glowing glass enclosure","Warm flame core","Hand forged lantern roof","Lantern lower finial"],"x<0"),
("Guild_Banner",["Burgundy guild banner","Gold banner edge","Banner hanging rail","Banner finial","Banner embroidered crown"],"x<0"),
],
"props":[
("Oak_Crate",["Crate plank","Crate horizontal brace","Crate vertical brace","Crate diagonal brace"],""),
("Oak_Barrel_Small",["Barrel oak stave","Iron barrel hoop","Barrel oak lid"],"x<2.95"),
("Oak_Barrel_Large",["Barrel oak stave","Iron barrel hoop","Barrel oak lid"],"x>=2.95"),
("Stone_Block",["Individual weathered stone"],"single"),
("Cobblestone_Block",["Weathered cobblestone"],"single"),
],
"plants":[
("Window_Flower_Box",["Oak flower box","Planter rim","Planter leaves","Five petal blossoms"],"x<0 and z<1.5"),
("Hanging_Flower_Basket",["Oak flower box","Planter rim","Planter leaves","Five petal blossoms","Hanging flower chain"],"x<0 and z>1.5"),
("Ivy_Left",["Twisting ivy stem","Lush individual ivy leaves"],"x<-4.2"),
("Ivy_Right",["Twisting ivy stem","Lush individual ivy leaves"],"x>0"),
("Ivy_Middle",["Twisting ivy stem","Lush individual ivy leaves"],"-4.2<x<0"),
("Ivy_Eave",["Ivy spilling along eave"],""),
],
}
def bounds(objects):
    pts=[o.matrix_world@Vector(c) for o in objects for c in o.bound_box]
    return Vector(tuple(min(p[i] for p in pts) for i in range(3))),Vector(tuple(max(p[i] for p in pts) for i in range(3)))
def choose(prefixes,rule):
    found=[]
    for o in bpy.context.scene.objects:
        if o.type not in {"MESH","CURVE","FONT","SURFACE"} or not any(o.name.startswith(p) for p in prefixes):continue
        lo,hi=bounds([o]);x,y,z=(lo+hi)*.5
        if rule=="parent_left" and not (o.parent and o.parent.name.startswith("Door hinge -1")):continue
        if rule=="parent_right" and not (o.parent and o.parent.name.startswith("Door hinge 1")):continue
        if rule not in ("","single","parent_left","parent_right") and not eval(rule,{"__builtins__":{}},{"x":x,"y":y,"z":z,"abs":abs}):continue
        found.append(o)
    if rule=="single":return sorted(found,key=lambda o:o.name)[:1]
    return found
def aim(o,target):o.rotation_euler=(target-o.location).to_track_quat("-Z","Y").to_euler()
def render_asset(name,prefixes,rule):
    bpy.ops.wm.open_mainfile(filepath=str(src))
    scene=bpy.context.scene
    bpy.context.view_layer.update()
    picked=choose(prefixes,rule)
    if not picked:raise RuntimeError("No source geometry for "+name)
    print("EXTRACTING",name,len(picked),flush=True)
    folder=out/name;folder.mkdir(parents=True,exist_ok=True)
    # Copy exact evaluated placement, including door hinge parent transforms.
    collection=bpy.data.collections.new(name);scene.collection.children.link(collection)
    copies=[]
    for o in picked:
        c=o.copy();c.data=o.data.copy();collection.objects.link(c);c.parent=None;c.matrix_world=o.matrix_world.copy();copies.append(c)
    if rule.startswith("parent_"):
        inverse=picked[0].parent.matrix_world.inverted()
        for c in copies:c.matrix_world=inverse@c.matrix_world
    bpy.context.view_layer.update()
    lo,hi=bounds(copies);span=hi-lo
    if max(span)<1e-6:raise RuntimeError("Degenerate asset "+name)
    pivot=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
    if rule.startswith("parent_"):pivot=Vector((0,0,0))
    for c in copies:c.matrix_world=Matrix.Translation(-pivot)@c.matrix_world
    for o in list(scene.objects):
        if o not in copies:bpy.data.objects.remove(o,do_unlink=True)
    for co in list(bpy.data.collections):
        if co!=collection and not co.objects and not co.children:bpy.data.collections.remove(co)
    bpy.context.view_layer.update()
    lo,hi=bounds(copies);center=(lo+hi)*.5;span=hi-lo;size=max(span)
    # Native asset source preserves original mesh/curve geometry and all procedural materials.
    collection.asset_mark()
    collection.asset_data.description="Reusable "+name.replace("_"," ")+" extracted from the rebuilt Gilded Crown facade. Original procedural Blender materials retained."
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(folder/(name+".blend")))
    # Optional interchange geometry. Procedural shaders do NOT automatically bake to GLB.
    # Keep the .blend as the definitive material source.
    bpy.ops.object.select_all(action="DESELECT")
    for o in copies:o.select_set(True)
    bpy.context.view_layer.objects.active=copies[0]
    bpy.ops.object.convert(target="MESH")
    meshes=list(bpy.context.selected_objects)
    if not meshes:raise RuntimeError("No converted mesh for "+name)
    bpy.ops.export_scene.gltf(filepath=str(folder/(name+".glb")),export_format="GLB",use_selection=True,export_apply=True,export_cameras=False,export_lights=False)
    report={"asset":name,"source_file":str(src),"source_objects":[o.name for o in meshes],"dimensions_m":list(span),"pivot":"hinge" if rule.startswith("parent_") else "bottom center","vertices":sum(len(o.data.vertices) for o in meshes if o.type=="MESH"),"faces":sum(len(o.data.polygons) for o in meshes if o.type=="MESH"),"materials":"Native .blend preserves procedural textures; GLB is geometry interchange, procedural textures not baked.","renders":"Actual isolated source geometry"}
    (folder/"asset.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    # Neutral studio renders of the extracted model; no other building pieces visible.
    scene.render.engine="CYCLES";scene.cycles.device="CPU";scene.cycles.samples=32;scene.cycles.use_denoising=True
    scene.render.resolution_x=1024;scene.render.resolution_y=1024;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format="PNG";scene.render.film_transparent=False
    scene.world=bpy.data.worlds.new("Asset studio");scene.world.use_nodes=True
    bg=scene.world.node_tree.nodes["Background"];bg.inputs[0].default_value=(.45,.49,.55,1);bg.inputs[1].default_value=.24
    for label,offset,power in [("Key",(-3,-4,5),420),("Fill",(4,-3,2),175),("Rim",(2,4,4),400),("Rear fill",(-4,3,2),160)]:
        d=bpy.data.lights.new(label,"AREA");d.energy=power*size**2;d.size=size*3
        o=bpy.data.objects.new(label,d);scene.collection.objects.link(o);o.location=center+Vector(offset)*size;aim(o,center)
    d=bpy.data.cameras.new("Asset preview");cam=bpy.data.objects.new("Asset preview",d);scene.collection.objects.link(cam);scene.camera=cam;d.type="ORTHO";d.ortho_scale=size*1.6
    for label,direction in [("front",(0,-1,.10)),("angle",(.85,-1,.55)),("back",(0,1,.14))]:
        cam.location=center+Vector(direction).normalized()*size*4;aim(cam,center)
        scene.render.filepath=str(folder/(label+".png"));bpy.ops.render.render(write_still=True)
    print("ASSET COMPLETE",name,flush=True)
errors=[]
for name,prefixes,rule in groups[batch]:
    try:render_asset(name,prefixes,rule)
    except Exception as e:
        import traceback;traceback.print_exc()
        errors.append({"asset":name,"error":str(e)})
(out/(batch+"-report.json")).write_text(json.dumps({"batch":batch,"expected":[g[0] for g in groups[batch]],"errors":errors},indent=2),encoding="utf-8")
if errors:raise RuntimeError(str(errors))
