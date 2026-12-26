"""Assemble a non-destructive editable layout preview from individually generated Hunyuan GLBs."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector
root,layout,dst=map(Path,sys.argv[sys.argv.index('--')+1:])
spec=json.loads(layout.read_text(encoding='utf8'))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene;groups={};missing=[]
for p in spec['placements']:
    name=p['asset']
    if name in groups:continue
    candidates=list((root/name).glob('*.glb'))
    if not candidates:
        if name not in missing:missing.append(name)
        continue
    best=max(candidates,key=lambda f:f.stat().st_mtime_ns)
    previous=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(best))
    objects=[o for o in bpy.data.objects if o not in previous]
    group=bpy.data.collections.new(name+' source')
    for o in objects:
        for c in list(o.users_collection):c.objects.unlink(o)
        group.objects.link(o)
    groups[name]=group
for i,p in enumerate(spec['placements']):
    if p['asset'] not in groups:continue
    ob=bpy.data.objects.new(p['asset']+' placement '+str(i+1),None)
    scene.collection.objects.link(ob);ob.instance_type='COLLECTION';ob.instance_collection=groups[p['asset']]
    ob.location=p['location_m'];ob.rotation_euler.z=math.radians(p['yaw_degrees']);ob.scale=(p['scale'],)*3
scene['Review layout']=spec['notes'];scene['Missing assets']=json.dumps(missing)
bpy.ops.file.pack_all();dst.parent.mkdir(parents=True,exist_ok=True)
if dst.exists():dst=dst.with_name(dst.stem+'-revision.blend')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(dst))
print('PUB ROOM LAYOUT READY',len(groups),'unique assets; missing',len(missing),flush=True)
