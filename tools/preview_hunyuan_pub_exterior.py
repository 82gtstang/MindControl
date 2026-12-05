"""Render the generated GLBs on a dimensioned facade; no APK."""
import bpy, sys, json
from pathlib import Path
from mathutils import Vector, Matrix
root=Path(sys.argv[sys.argv.index("--")+1])
out=root/"preview";out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine="CYCLES";scene.cycles.samples=24;scene.cycles.use_denoising=True
scene.render.resolution_x=1400;scene.render.resolution_y=850;scene.render.resolution_percentage=100
scene.world=bpy.data.worlds.new("Daylight");scene.world.use_nodes=True
scene.world.node_tree.nodes["Background"].inputs[0].default_value=(.47,.56,.75,1)
scene.world.node_tree.nodes["Background"].inputs[1].default_value=.45
def mat(name,c):
    m=bpy.data.materials.new(name);m.diffuse_color=(*c,1);m.use_nodes=True
    p=m.node_tree.nodes.get("Principled BSDF");p.inputs["Base Color"].default_value=(*c,1)
    p.inputs["Roughness"].default_value=.83;return m
stone=mat("Support wall mortar",(.22,.20,.17));ground=mat("Ground",(.16,.20,.12));wood=mat("Door frame",(.065,.032,.015))
def box(name,loc,dims,m):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc)
    o=bpy.context.object;o.name=name;o.dimensions=dims
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(m)
    b=o.modifiers.new("Edges","BEVEL");b.width=.035;b.segments=2
# 13 m facade with clear 2.6 m doorway; structural mock backing only.
box("Left wall backing",(-3.9,.15,2.9),(5.2,.3,5.8),stone)
box("Right wall backing",(3.9,.15,2.9),(5.2,.3,5.8),stone)
box("Lintel backing",(0,.15,4.3),(2.6,.3,3),stone)
box("Ground",(0,0,-.1),(15,12,.2),ground)
box("Threshold",(0,-.5,.07),(2.6,1,.14),stone)
for x in (-1.32,1.32):box("Door jamb",(x,-.2,1.4),(.16,.25,2.8),wood)
box("Door header",(0,-.2,2.85),(2.8,.25,.18),wood)
placements={
"Sign":[((0,-.55,4.05),(3.8,.25,1.15))],
"Window":[((x,-.23,2.55),(1.75,.25,2.7)) for x in (-4.3,4.3)],
"Lantern":[((x,-.45,2.30),(.48,.4,.85)) for x in (-1.85,1.85)],
"Crate":[((-2.7,-.85,.42),(.82,.8,.84))],
"Barrel":[((2.8,-.85,.55),(.8,.8,1.1)),((3.65,-.8,.68),(.95,.95,1.36))],
"Flowers":[((x,-.48,1.04),(1.45,.55,.65)) for x in (-4.25,4.25)]+[((x,-.6,2.2),(.8,.65,.8)) for x in (-2.9,2.9)],
"Vines":[((x,-.22,4.45),(1.45,.2,2.5)) for x in (-5.6,5.6)]+[((x,-.24,5.15),(2.2,.2,1.25)) for x in (-4.2,4.2)],
"Banner":[((x,-.26,3.12),(.7,.12,1.6)) for x in (-2.65,2.65)],
"Stone":[((x,-.12,z),(1.05,.14,.57)) for z in [.35,.95,1.55,2.15,2.75,3.35,3.95,4.55,5.15,5.65] for x in [-6,-4.95,-3.9,-2.85,-1.8,0,1.8,2.85,3.9,4.95,6] if not(abs(x)<1.4 and z<3) and not(3.1<abs(x)<5.3 and 1.15<z<3.95)]}
report={}
for name,positions in placements.items():
    path=root/"exterior"/name/(name+".glb")
    if not path.is_file():report[name]={"status":"missing"};continue
    old=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=str(path))
    objects=[o for o in bpy.data.objects if o not in old];meshes=[o for o in objects if o.type=="MESH"]
    if not meshes:raise RuntimeError("No mesh: "+name)
    bpy.context.view_layer.update()
    bounds=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
    lo=Vector(tuple(min(p[i] for p in bounds) for i in range(3)));hi=Vector(tuple(max(p[i] for p in bounds) for i in range(3)))
    center=(hi+lo)/2;span=hi-lo
    if min(span)<1e-6:raise RuntimeError("Degenerate mesh: "+name)
    report[name]={"status":"generated","vertices":sum(len(o.data.vertices) for o in meshes),"faces":sum(len(o.data.polygons) for o in meshes),"instances":len(positions)}
    originals=[(o,o.matrix_world.copy()) for o in meshes]
    for i,(loc,dims) in enumerate(positions):
        transform=Matrix.Translation(Vector(loc))@Matrix.Diagonal((*[dims[j]/span[j] for j in range(3)],1))@Matrix.Translation(-center)
        for src,world in originals:
            o=src.copy();o.data=src.data;o.parent=None;bpy.context.collection.objects.link(o);o.name=f"{name}_{i:02d}";o.matrix_world=transform@world
    for o in objects:bpy.data.objects.remove(o,do_unlink=True)
if not any(v["status"]=="generated" for v in report.values()):raise RuntimeError("No Hunyuan meshes to render")
def aim(o,target):o.rotation_euler=(Vector(target)-o.location).to_track_quat("-Z","Y").to_euler()
def light(name,typ,pos,energy,color,size):
    d=bpy.data.lights.new(name,typ);d.energy=energy;d.color=color
    if typ=="AREA":d.size=size
    else:d.shadow_soft_size=size
    o=bpy.data.objects.new(name,d);scene.collection.objects.link(o);o.location=pos
    if typ=="AREA":aim(o,(0,0,2))
light("Key","AREA",(-5,-9,10),1800,(1,.85,.7),7)
light("Fill","AREA",(6,-6,5),850,(.7,.8,1),6)
if report["Lantern"]["status"]=="generated":
    for x in (-1.85,1.85):light("Lantern","POINT",(x,-.85,2.3),110,(1,.48,.13),.22)
d=bpy.data.cameras.new("Preview");cam=bpy.data.objects.new("Preview",d);scene.collection.objects.link(cam);scene.camera=cam;d.lens=42
cam.location=(0,-17,4);aim(cam,(0,0,2.8))
bpy.ops.file.pack_all();(out/"mesh-report.json").write_text(json.dumps(report,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(out/"Gilded_Crown_Exterior.blend"))
scene.render.filepath=str(out/"front.png");bpy.ops.render.render(write_still=True)
cam.location=(7,-16,4.8);aim(cam,(0,0,2.8))
scene.render.filepath=str(out/"three-quarter.png");bpy.ops.render.render(write_still=True)
