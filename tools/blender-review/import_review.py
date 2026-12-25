"""Import validated Hunyuan models into separate, self-contained Blender files."""
import bpy, hashlib, json, os, sys, time
from pathlib import Path

def sha(p):
    with p.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest() if hasattr(hashlib, 'file_digest') else hashlib.sha256(f.read()).hexdigest()

args=sys.argv[sys.argv.index('--')+1:]
root, dest, report=map(Path,args)
if not root.is_dir():
    raise RuntimeError('Source batch directory not found: '+str(root))
dest.mkdir(parents=True,exist_ok=True)
report.parent.mkdir(parents=True,exist_ok=True)
results=[]
for glb in sorted(root.rglob('*.glb')):
    row={'source':str(glb)}
    try:
        record=glb.with_name('generation.json')
        meta=json.loads(record.read_text(encoding='utf8'))
        digest=sha(glb)
        if meta.get('sha256')!=digest:
            raise ValueError('Hunyuan GLB checksum mismatch')
        rel=glb.relative_to(root)
        output=dest/rel.with_suffix('.blend')
        output.parent.mkdir(parents=True,exist_ok=True)
        receipt=output.with_suffix('.json')
        if output.exists():
            if receipt.exists():
                previous=json.loads(receipt.read_text(encoding='utf8'))
                if previous.get('source_sha256')==digest and previous.get('blend_sha256')==sha(output):
                    row.update(status='already-imported',blend=str(output))
                    results.append(row)
                    continue
            output=output.with_name(output.stem+'-'+str(time.time_ns())+'.blend')
            receipt=output.with_suffix('.json')
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.gltf(filepath=str(glb))
        meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
        if not meshes or not sum(len(o.data.polygons) for o in meshes):
            raise ValueError('Blender imported no mesh polygons')
        # Pack imported textures, leaving geometry and material assignments unchanged.
        bpy.ops.file.pack_all()
        for im in bpy.data.images:
            if im.source=='FILE' and not im.packed_file:
                raise ValueError('Unpacked texture '+im.name)
        bpy.context.scene['Hunyuan source SHA256']=digest
        bpy.context.scene['Hunyuan original GLB']=str(glb)
        bpy.context.preferences.filepaths.save_version=0
        temp=output.with_name(output.stem+'.partial.blend')
        bpy.ops.wm.save_as_mainfile(filepath=str(temp))
        if not temp.is_file() or temp.stat().st_size<1024:
            raise ValueError('Blender output missing')
        temp.replace(output)
        receipt.write_text(json.dumps({'source_sha256':digest,'blend_sha256':sha(output),'source':str(glb)},indent=2),encoding='utf8')
        row.update(status='imported',blend=str(output),meshes=len(meshes),faces=sum(len(o.data.polygons) for o in meshes))
        print('BLENDER READY',output,flush=True)
    except Exception as e:
        row.update(status='failed',error=str(e))
        print('IMPORT FAILED',glb,e,flush=True)
    results.append(row)
report.write_text(json.dumps(results,indent=2),encoding='utf8')
if not results or any(x['status']=='failed' for x in results):
    raise RuntimeError('No GLBs imported or one or more imports failed; see report')
