"""Render a verified individual Hunyuan3D GLB with actual textures."""
import bpy,sys,json
from pathlib import Path
from mathutils import Vector
root=Path(sys.argv[sys.argv.index("--")+1]); name=sys.argv[sys.argv.index("--")+2]
source=root/"exterior"/name/(name+".glb")
if not source.is_file():raise RuntimeError("Missing actual GLB")
out=root/"individual"/name;out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine="CYCLES";scene.cycles.device="CPU";scene.cycles.samples=32;scene.cycles.use_denoising=True
scene.render.resolution_x=1200;scene.render.resolution_y=1200;scene.render.resolution_percentage=100
scene.world=bpy.data.worlds.new("Neutral studio");scene.world.use_nodes=True
scene.world.node_tree.nodes["Background"].inputs[0].default_value=(.55,.55,.55,1)
scene.world.node_tree.nodes["Background"].inputs[1].default_value=.5
bpy.ops.import_scene.gltf(filepath=str(source))
meshes=[o for o in scene.objects if o.type=="MESH"]
if not meshes:raise RuntimeError("No mesh")
bpy.context.view_layer.update()
bounds=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
lo=Vector(tuple(min(p[i] for p in bounds) for i in range(3)));hi=Vector(tuple(max(p[i] for p in bounds) for i in range(3)))
center=(hi+lo)/2;span=hi-lo;size=max(span)
if size<=1e-6:raise RuntimeError("Degenerate geometry")
def aim(o,target):o.rotation_euler=(target-o.location).to_track_quat("-Z","Y").to_euler()
for label,offset,power in [("Key",(-3,-4,5),1000),("Fill",(4,-3,2),650),("Rim",(1,4,5),850)]:
    d=bpy.data.lights.new(label,"AREA");d.energy=power*size**2;d.size=size*3
    o=bpy.data.objects.new(label,d);scene.collection.objects.link(o);o.location=center+Vector(offset)*size;aim(o,center)
d=bpy.data.cameras.new("Preview");cam=bpy.data.objects.new("Preview",d);scene.collection.objects.link(cam);scene.camera=cam
d.type="ORTHO";d.ortho_scale=size*1.6
report={"name":name,"source":str(source),"vertices":sum(len(o.data.vertices) for o in meshes),"faces":sum(len(o.data.polygons) for o in meshes),"dimensions":list(span)}
(out/"mesh-report.json").write_text(json.dumps(report,indent=2))
bpy.ops.file.pack_all()
cam.location=center+Vector((0,-1,.12)).normalized()*size*4;aim(cam,center)
bpy.ops.wm.save_as_mainfile(filepath=str(out/(name+".blend")))
for label,direction in [("front",(0,-1,0.12)),("three-quarter",(0.8,-1,.55)),("side",(1,0,.1)),("back",(0,1,.12))]:
    cam.location=center+Vector(direction).normalized()*size*4;aim(cam,center)
    scene.render.filepath=str(out/(label+".png"));bpy.ops.render.render(write_still=True)
