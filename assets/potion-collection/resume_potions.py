"""Sequential Hunyuan3D textured generation; publish only validated GLBs."""
import os, json, struct, hashlib, shutil, time, traceback, subprocess, sys, base64
from pathlib import Path
from gradio_client import Client, handle_file

HERE = Path(__file__).resolve().parent
OUT = Path(r'D:\3D\MindControl-Hunyuan-Potions\2026-12-25')
EXPORT = Path(r'D:\3D\MindControl-Exterior\PotionCollection-2026-12-25')
OUT.mkdir(parents=True, exist_ok=True)
EXPORT.mkdir(exist_ok=True)
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def verify(p):
    data = p.read_bytes()
    if len(data) < 20 or data[:4] != b'glTF' or struct.unpack_from('<I', data, 8)[0] != len(data):
        raise ValueError('Invalid GLB')
    size, kind = struct.unpack_from('<II', data, 12)
    if kind != 0x4e4f534a: raise ValueError('Missing GLB JSON')
    doc = json.loads(data[20:20+size])
    for mesh in doc.get('meshes', []):
        for prim in mesh.get('primitives', []):
            if 'TEXCOORD_0' not in prim.get('attributes', {}) or 'material' not in prim: continue
            color = doc['materials'][prim['material']].get('pbrMetallicRoughness', {}).get('baseColorTexture')
            if color:
                im = doc['images'][doc['textures'][color['index']]['source']]
                if 'bufferView' in im and doc['bufferViews'][im['bufferView']]['byteLength'] > 0:
                    return sha(p)
    raise ValueError('GLB missing UV or embedded base color texture')
def paths(x):
    if isinstance(x,(tuple,list)):
        for item in x: yield from paths(item)
    elif isinstance(x,dict):
        yield from paths(list(x.values()))
    elif isinstance(x,str) and x.lower().endswith('.glb'):
        yield Path(x)
def connect():
    # Connect only to the existing service; no launcher, memory check or readiness wait.
    for port in (8081,8080):
        try:
            client=Client(f'http://127.0.0.1:{port}/',verbose=False)
            api=client.view_api(return_format='dict',print_info=False)['named_endpoints']
            endpoint=next((k for k in ('/generation_all','/generate_all','/gen_textured_shape','/generate_textured_shape','/generation_all_1') if k in api),None)
            if endpoint:return client,api[endpoint]['parameters'],endpoint
            print('No textured endpoint on port',port,flush=True)
        except Exception as e:
            print('Hunyuan connection failed on port',port,type(e).__name__,flush=True)
    raise ConnectionError('No textured Hunyuan endpoint accepted a connection')
class GenerationTimeout(RuntimeError):pass
def generate_worker(ref, raw, meta, asset_name, key):
    try:
        client,params,endpoint=connect()
    except ConnectionError as e:
        print(str(e),flush=True);raise SystemExit(76)
    print('HUNYUAN CONNECTED',endpoint,flush=True)
    args=[]
    for p in params:
        name=p['parameter_name']
        if name in ('image','image_prompt','input_image','image_input','image_front'): val=handle_file(str(ref))
        elif name in ('remove_background','check_box_rembg','rembg'): val=False
        elif name in ('octree_resolution','octree_res'): val=256
        elif name=='steps':val=20
        elif name=='num_chunks':val=4000
        elif name=='randomize_seed':val=False
        elif name=='seed':val=1234
        elif p.get('parameter_has_default'): val=p['parameter_default']
        elif 'image' in name or 'prompt' in name: val=None
        else: raise ValueError('Unknown endpoint parameter: '+name)
        args.append(val)
    print('SUBMITTING HUNYUAN RETRY',ref.name,'20 steps, 256 octree, 4000 chunks, background removal off',flush=True)
    job=client.submit(*args,api_name=endpoint)
    start=time.monotonic()
    while not job.done():
        elapsed=time.monotonic()-start
        try:
            status=job.status()
            print('HUNYUAN HEARTBEAT',asset_name,'elapsed_s',int(elapsed),'status',str(status.code),'rank',status.rank,'queue',status.queue_size,flush=True)
        except Exception as e:print('HUNYUAN HEARTBEAT',asset_name,int(elapsed),'status unavailable',type(e).__name__,flush=True)
        if elapsed>=720:
            try: job.cancel()
            except Exception:pass
            print('HUNYUAN TIMEOUT — stopping batch rather than filling queue',flush=True)
            os._exit(75)
        time.sleep(15)
    result=job.result()
    for p in paths(result):
        try:
            checksum=verify(p)
            tmp=raw.with_suffix('.part');shutil.copyfile(p,tmp)
            if verify(tmp)!=checksum:raise RuntimeError('Raw copy verification failed')
            tmp.replace(raw)
            meta.write_text(json.dumps({'name':asset_name,'reference':key,'sha256':checksum,'endpoint':endpoint,'steps':20,'background_removal':False},indent=2))
            print('HUNYUAN RAW READY',asset_name,flush=True);return
        except Exception as e:print('Rejected result',str(e),flush=True)
    raise RuntimeError('No validated textured GLB returned')
def reuse_existing(asset, review_dir):
    """Choose textured, non-denied gallery assets by deliberate filename aliases.
    Read the archived original; never create a duplicate or change review feedback."""
    aliases=[asset['id']]
    archive=review_dir/'Versions'
    feedback=review_dir/'feedback.json'
    notes=json.loads(feedback.read_text(encoding='utf-8-sig')) if feedback.is_file() else {}
    if not archive.is_dir():raise RuntimeError('Cannot audit existing gallery; refusing to duplicate assets')
    import re
    def norm(x):return re.sub(r'[^a-z0-9]', '', x.lower())
    wanted={norm(x) for x in aliases}
    candidates=[]
    for item in archive.glob('*.txt'):
        source=item.read_text(encoding='utf8').strip()
        path=Path(source)
        stem=norm(path.stem)
        if not (stem in wanted or any(stem==a+'blender' or stem==a+'hunyuan' or stem==a+'textured' or stem==a+'refined' or (stem.startswith(a+'blender') and stem[len(a+'blender'):].isdigit()) for a in wanted) or (norm(path.parent.name) in wanted and any(stem.startswith(a) for a in wanted))):continue
        state=notes.get(item.stem,{}).get('state','Pending')
        if state=='Denied' or notes.get(item.stem,{}).get('fixStatus')=='Requested':continue
        glb=item.with_suffix('.glb')
        if not glb.is_file():continue
        candidates.append((state=='Approved','blender' in stem,glb.stat().st_mtime_ns,glb,source,state))
    for _,__,___,glb,source,state in sorted(candidates,reverse=True):
        try:
            if verify(glb)!=glb.stem:continue
        except Exception: continue
        print('REUSING EXISTING POTION',asset['id'],source,state,flush=True)
        return {'name':asset['id'],'status':'reused','output':str(glb),'glb_sha256':glb.stem,'existing_gallery_name':source,'review_state':state}
    print('NO VALID NON-DENIED EXISTING MATCH',asset['id'],flush=True)
    return None
def main():
    assert os.environ.get('COMPUTERNAME','').upper()=='MSI', 'Expected MSI runner'
    blender=Path(sys.argv[1])
    review_dir=Path(sys.argv[2])
    if not (review_dir/'Versions').is_dir():raise RuntimeError('Gallery archive unavailable; refusing duplicates')
    manifest=json.loads((HERE/'manifest.json').read_text(encoding='utf8'))
    source_refs=json.loads((HERE/'refs_rgba.json').read_text(encoding='utf8'))
    refs=HERE/'refs';refs.mkdir(exist_ok=True)
    results=[];remaining=[]
    for asset in manifest:
        existing=reuse_existing(asset,review_dir)
        if existing:results.append(existing)
        else:remaining.append(asset)
    (OUT/'retry-summary.json').write_text(json.dumps(results,indent=2),encoding='utf8')
    print('POTION REUSE AUDIT:',len(results),'existing;',len(remaining),'to generate',flush=True)
    # Try other bottle shapes first, rather than repeating an old timeout on emerald.
    remaining.sort(key=lambda a:a['id']=='emerald-antidote')
    for asset in remaining:
        name=asset['id']
        ref=refs/(name+'-retry.png')
        # Materialize an actual RGBA image, not palette mode; preserve the original reference.
        from PIL import Image
        import io
        image=Image.open(io.BytesIO(base64.b64decode(source_refs[name],validate=True))).convert('RGBA')
        assert image.getchannel('A').getextrema()==(0,255), 'Transparent reference required'
        image.save(ref)
        key=sha(ref);target=OUT/name/key;target.mkdir(parents=True,exist_ok=True)
        raw=target/(name+'-hunyuan.glb');meta=target/'generation.json'
        row={'name':name}
        print('START POTION',name,flush=True)
        try:
            valid=False
            if raw.exists() and meta.exists():
                try:valid=verify(raw)==json.loads(meta.read_text())['sha256']
                except Exception:pass
            if not valid:
                for old in target.glob('retry-*/generation.json'):
                    try:
                        candidate=old.parent/(name+'-hunyuan.glb');info=json.loads(old.read_text())
                        if info.get('reference')==key and verify(candidate)==info['sha256']:
                            raw=candidate;meta=old;valid=True
                            print('REUSING VALID HUNYUAN RAW',name,flush=True);break
                    except Exception:continue
            if not valid:
                if raw.exists() or meta.exists():
                    target=target/('retry-'+str(time.time_ns()));target.mkdir()
                    raw=target/(name+'-hunyuan.glb');meta=target/'generation.json'
                # Give every submission an independent watchdog process. If the server stalls,
                # do not submit further requests or wait for the Gradio executor at shutdown.
                cmd=[sys.executable,'-s','-u',str(Path(__file__).resolve()),'--worker',str(ref),str(raw),str(meta),name,key]
                try:child=subprocess.run(cmd,timeout=780)
                except subprocess.TimeoutExpired:raise GenerationTimeout('Hunyuan worker exceeded 13 minutes')
                if child.returncode==76:raise GenerationTimeout('Existing Hunyuan API unavailable; stopping without polling or restarting')
                if child.returncode==75:raise GenerationTimeout('Hunyuan request exceeded 12 minutes; no further requests queued')
                if child.returncode:raise RuntimeError('Hunyuan worker failed: '+str(child.returncode))
                if not raw.is_file() or verify(raw)!=json.loads(meta.read_text())['sha256']:raise RuntimeError('Worker did not publish validated raw GLB')
            output=EXPORT/name/(name+'-blender.glb')
            blend=Path(r'D:\3D\MindControl-Blender\PotionCollection-2026-12-25')/name/(name+'.blend')
            if output.exists() or blend.exists():
                revision=str(time.time_ns())
                output=output.with_name(output.stem+'-'+revision+'.glb')
                blend=blend.with_name(blend.stem+'-'+revision+'.blend')
            # Stage outside gallery so no partial exports can be imported.
            staging=target/(output.stem+'-staging.glb')
            if staging.exists(): staging=target/(output.stem+'-'+str(time.time_ns())+'-staging.glb')
            subprocess.run([str(blender),'-b','-t','2','--python-exit-code','1','--python',str(HERE/'refine.py'),'--',str(raw),str(blend),str(staging),name,str(asset['height_m'])],check=True,timeout=300)
            result_checksum=verify(staging)
            output.parent.mkdir(parents=True,exist_ok=True)
            part=output.with_suffix('.part');shutil.copyfile(staging,part)
            if verify(part)!=result_checksum:raise RuntimeError('Blender output copy mismatch')
            part.replace(output);staging.unlink()
            row.update(status='ready',source_sha256=verify(raw),glb_sha256=result_checksum,output=str(output),blend=str(blend))
            output.with_suffix('.json').write_text(json.dumps(row,indent=2),encoding='utf8')
            print('POTION READY FOR REVIEW',name,flush=True)
        except GenerationTimeout as e:
            row.update(status='timeout',error=str(e));results.append(row)
            (OUT/'retry-summary.json').write_text(json.dumps(results,indent=2),encoding='utf8')
            print('STOPPING RETRY BATCH:',str(e),flush=True);raise SystemExit(75)
        except Exception as e:
            row.update(status='failed',error=str(e));traceback.print_exc()
        results.append(row)
        (OUT/'retry-summary.json').write_text(json.dumps(results,indent=2),encoding='utf8')
    print('POTION SUMMARY',sum(x['status'] in ('ready','reused') for x in results),'of',len(manifest),'ready',flush=True)
    if any(x['status']=='failed' for x in results):raise SystemExit(1)
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--worker':
        ref,raw,meta,name,key=sys.argv[2:]
        generate_worker(Path(ref),Path(raw),Path(meta),name,key)
    else:main()
