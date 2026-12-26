import bpy, hashlib, json, shutil, struct, sys, time
from pathlib import Path

root, destination, artifact = map(Path,sys.argv[sys.argv.index('--')+1:])
artifact.mkdir(parents=True,exist_ok=True)
def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for chunk in iter(lambda:f.read(1048576),b''): h.update(chunk)
    return h.hexdigest()
def verify(p):
    raw=p.read_bytes()
    assert len(raw)>20 and raw[:4]==b'glTF' and struct.unpack_from('<I',raw,8)[0]==len(raw),'Invalid GLB header'
    n,typ=struct.unpack_from('<II',raw,12)
    assert typ==0x4e4f534a,'Missing JSON chunk'
    doc=json.loads(raw[20:20+n])
    assert any(m.get('primitives') for m in doc.get('meshes',[])),'No mesh primitives'
    assert all('uri' not in b or b['uri'].startswith('data:') for b in doc.get('buffers',[])),'External buffer'
    assert all('bufferView' in im or im.get('uri','').startswith('data:') for im in doc.get('images',[])),'External image'
    assert any(m.get('pbrMetallicRoughness',{}).get('baseColorTexture') is not None for m in doc.get('materials',[])),'Missing base color texture'
    assert any('TEXCOORD_0' in p.get('attributes',{}) for m in doc['meshes'] for p in m.get('primitives',[])),'Missing UVs'
    return sha(p)
results=[]
for batch in ['ReviewBatch-2026-12-25','ReviewProps-2026-12-25']:
    source=root/batch
    for blend in sorted(source.rglob('*.blend')):
        if '.partial' in blend.stem: continue
        row={'source':str(blend)}
        try:
            receipt=json.loads(blend.with_suffix('.json').read_text(encoding='utf8'))
            digest=sha(blend)
            # Read only known imports; preserve Blender files and original Hunyuan GLBs.
            if digest!=receipt['blend_sha256']: raise ValueError('Source .blend checksum changed; review version not verified')
            rel=blend.relative_to(source)
            dst=destination/batch/rel.parent/(blend.stem+'-blender.glb')
            dst.parent.mkdir(parents=True,exist_ok=True)
            record=dst.with_suffix('.json')
            valid=False
            if dst.exists() and record.exists():
                try:
                    previous=json.loads(record.read_text(encoding='utf8'))
                    valid=previous['blend_sha256']==digest and previous['glb_sha256']==verify(dst)
                except Exception: pass
            if not valid:
                if dst.exists() or record.exists():
                    dst=dst.with_name(dst.stem+'-'+str(time.time_ns())+'.glb')
                    record=dst.with_suffix('.json')
                bpy.ops.wm.open_mainfile(filepath=str(blend),load_ui=False,use_scripts=False)
                stage=artifact/'_stage'
                stage.mkdir(exist_ok=True)
                tmp=stage/(dst.stem+'-'+str(time.time_ns())+'.glb')
                # Export scene without reducing mesh detail or modifying materials.
                bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_apply=False)
                outsha=verify(tmp)
                copy=dst.with_suffix('.part')
                shutil.copyfile(tmp,copy)
                if verify(copy)!=outsha: raise ValueError('Copy checksum mismatch')
                copy.replace(dst)
                tmp.unlink()
                record.write_text(json.dumps({'blend_sha256':digest,'glb_sha256':outsha,'source':str(blend),'original_glb_sha256':receipt.get('source_sha256')},indent=2),encoding='utf8')
            local=artifact/batch/dst.relative_to(destination/batch)
            local.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(dst,local)
            shutil.copyfile(record,local.with_suffix('.json'))
            row.update(status='ready',glb=str(dst),sha256=verify(dst))
            print('BLENDER GLB READY',dst,flush=True)
        except Exception as e:
            row.update(status='failed',error=str(e))
            print('BLENDER GLB FAILED',blend,e,flush=True)
        results.append(row)
(artifact/'export-report.json').write_text(json.dumps(results,indent=2),encoding='utf8')
if not results or any(x['status']=='failed' for x in results):
    raise RuntimeError('Some exports failed; see export-report.json')
