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
    client = Client('http://127.0.0.1:8081/', verbose=False)
    api = client.view_api(return_format='dict', print_info=False)['named_endpoints']
    endpoint = next((k for k in ['/generation_all','/generate_all','/gen_textured_shape','/generate_textured_shape','/generation_all_1'] if k in api), None)
    if not endpoint: raise RuntimeError('No textured generation endpoint; found '+str(list(api)))
    return client, api[endpoint]['parameters'], endpoint
def generate(ref, client, params, endpoint):
    args=[]
    for p in params:
        name=p['parameter_name']
        if name in ('image','image_prompt','input_image','image_input','image_front'): val=handle_file(str(ref))
        elif name in ('remove_background','check_box_rembg','rembg'): val=True
        elif name in ('octree_resolution','octree_res'): val=256
        elif p.get('parameter_has_default'): val=p['parameter_default']
        elif 'image' in name or 'prompt' in name: val=None
        else: raise ValueError('Unknown endpoint parameter: '+name)
        args.append(val)
    print('SUBMITTING HUNYUAN',ref.name,endpoint,flush=True)
    result=client.predict(*args,api_name=endpoint)
    for p in paths(result):
        try: return p, verify(p)
        except Exception as e: print('Rejected result',p,e,flush=True)
    raise RuntimeError('No validated textured GLB returned')
def main():
    assert os.environ.get('COMPUTERNAME','').upper()=='MSI', 'Expected MSI runner'
    blender=Path(sys.argv[1])
    manifest=json.loads((HERE/'manifest.json').read_text(encoding='utf8'))
    source_refs=json.loads((HERE/'refs.json').read_text(encoding='utf8'))
    refs=HERE/'refs';refs.mkdir(exist_ok=True)
    client,params,endpoint=connect()
    print('HUNYUAN CONNECTED',endpoint,flush=True)
    results=[]
    for asset in manifest:
        name=asset['id']
        ref=refs/(name+'.jpg');ref.write_bytes(base64.b64decode(source_refs[name],validate=True))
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
                if raw.exists() or meta.exists():
                    target=target/('retry-'+str(time.time_ns()));target.mkdir()
                    raw=target/(name+'-hunyuan.glb');meta=target/'generation.json'
                p,checksum=generate(ref,client,params,endpoint)
                tmp=raw.with_suffix('.part');shutil.copyfile(p,tmp)
                if verify(tmp)!=checksum:raise RuntimeError('Raw Hunyuan copy verification failed')
                tmp.replace(raw)
                meta.write_text(json.dumps({'name':name,'reference':key,'sha256':checksum,'endpoint':endpoint},indent=2))
            output=EXPORT/name/(name+'-blender.glb')
            blend=Path(r'D:\3D\MindControl-Blender\PotionCollection-2026-12-25')/name/(name+'.blend')
            if output.exists() or blend.exists():
                revision=str(time.time_ns())
                output=output.with_name(output.stem+'-'+revision+'.glb')
                blend=blend.with_name(blend.stem+'-'+revision+'.blend')
            # Stage outside gallery so no partial exports can be imported.
            staging=target/(output.stem+'-staging.glb')
            if staging.exists(): staging=target/(output.stem+'-'+str(time.time_ns())+'-staging.glb')
            subprocess.run([str(blender),'-b','-t','2','--python-exit-code','1','--python',str(HERE/'refine.py'),'--',str(raw),str(blend),str(staging),name,str(asset['height_m'])],check=True)
            result_checksum=verify(staging)
            output.parent.mkdir(parents=True,exist_ok=True)
            part=output.with_suffix('.part');shutil.copyfile(staging,part)
            if verify(part)!=result_checksum:raise RuntimeError('Blender output copy mismatch')
            part.replace(output);staging.unlink()
            row.update(status='ready',source_sha256=verify(raw),glb_sha256=result_checksum,output=str(output),blend=str(blend))
            output.with_suffix('.json').write_text(json.dumps(row,indent=2),encoding='utf8')
            print('POTION READY FOR REVIEW',name,flush=True)
        except Exception as e:
            row.update(status='failed',error=str(e));traceback.print_exc()
        results.append(row)
        (OUT/'summary.json').write_text(json.dumps(results,indent=2),encoding='utf8')
    print('POTION SUMMARY',sum(x['status']=='ready' for x in results),'of',len(manifest),'ready',flush=True)
    if any(x['status']=='failed' for x in results):raise SystemExit(1)
if __name__=='__main__':main()
