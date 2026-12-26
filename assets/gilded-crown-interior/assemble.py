"""Assemble a non-destructive editable layout preview from individually generated Hunyuan GLBs."""
import bpy,sys,json,math
from pathlib import Path
from mathutils import Vector,Matrix
root,layout,dst=map(Path,sys.argv[sys.argv.index('--')+1:])
spec=json.loads(layout.read_text(encoding='utf8'))
manifest={a['id']:a for a in json.loads((layout.parent/'manifest.json').read_text(encoding='utf8'))}
summary=Path(r'D:\3D\MindControl-Hunyuan-Pub\2026-12-26\retry-summary.json')
resolved={a['name']:a for a in json.loads(summary.read_text(encoding='utf8')) if a['status'] in ('ready','reused')} if summary.is_file() else {}
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene;groups={};missing=[]
for p in spec['placements']:
    name=p['asset']
    if name in groups:continue
    candidates=[Path(resolved[name]['output'])] if name in resolved else []
    candidates=[f for f in candidates if f.is_file()]
    if not candidates:
        if name not in missing:missing.append(name)
        continue
    best=max(candidates,key=lambda f:f.stat().st_mtime_ns)
    previous=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(best))
    objects=[o for o in bpy.data.objects if o not in previous]
    if resolved[name]['status']=='reused':
        verts=[o.matrix_world@Vector(c) for o in objects if o.type=='MESH' for c in o.bound_box]
        lo=Vector(tuple(min(v[i] for v in verts) for i in range(3)))
        hi=Vector(tuple(max(v[i] for v in verts) for i in range(3)))
        span=hi-lo; target=manifest[name]; factor=target['size_m']/(span.z if target['axis']=='z' else max(span))
        center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
        xf=Matrix.Scale(factor,4)@Matrix.Translation(-center)
        for o in objects:
            if o.parent not in objects:o.matrix_world=xf@o.matrix_world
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
if dst.exists():
    import time
    dst=dst.with_name(dst.stem+'-revision-'+str(time.time_ns())+'.blend')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(dst))
print('PUB ROOM LAYOUT READY',len(groups),'unique assets; missing',len(missing),flush=True)
