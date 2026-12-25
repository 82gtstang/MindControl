"""Sequential Hunyuan3D textured generation; publish only validated GLBs."""
import os, json, struct, hashlib, shutil, time, traceback
from pathlib import Path
from gradio_client import Client, handle_file

HERE = Path(__file__).resolve().parent
OUT = Path(r'D:\3D\MindControl-Exterior\ReviewProps-2026-12-25')
EXPORT = HERE / 'export'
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
    manifest=json.loads((HERE/'manifest.json').read_text(encoding='utf8'))
    manifest = [a for a in manifest if a['category'] == os.environ['REVIEW_GROUP']]
    client, params, endpoint = connect()
    print('HUNYUAN CONNECTED',endpoint,flush=True)
    failures=[]
    for asset in manifest:
        name=asset['id']
        ref=HERE/'refs'/(name+'.jpg')
        key=sha(ref)
        target=OUT/name/key
        target.mkdir(parents=True, exist_ok=True)
        dst=target/(name+'.glb')
        meta=target/'generation.json'
        print('START',name,flush=True)
        try:
            valid=False
            if dst.exists() and meta.exists():
                try: valid=verify(dst)==json.loads(meta.read_text())['sha256']
                except Exception: pass
            if not valid:
                # Never overwrite a previous mesh, including invalid prior output.
                if dst.exists() or meta.exists():
                    target=target/('retry-'+str(time.time_ns()))
                    target.mkdir()
                    dst=target/(name+'.glb');meta=target/'generation.json'
                p,digest=generate(ref,client,params,endpoint)
                tmp=dst.with_suffix('.part')
                shutil.copyfile(p,tmp)
                if verify(tmp)!=digest: raise RuntimeError('Copy verification failed')
                tmp.replace(dst)
                meta.write_text(json.dumps(dict(asset=asset,reference=key,sha256=digest,endpoint=endpoint,run=os.getenv('GITHUB_RUN_ID')),indent=2),encoding='utf8')
            dest=EXPORT/name
            dest.mkdir(exist_ok=True)
            shutil.copyfile(dst,dest/dst.name)
            shutil.copyfile(meta,dest/meta.name)
            shutil.copyfile(ref,dest/'reference.jpg')
            print('READY FOR REVIEW',dst,flush=True)
        except Exception as e:
            failures.append(dict(asset=name,error=str(e)))
            traceback.print_exc()
    (EXPORT/'summary.json').write_text(json.dumps({'total':len(manifest),'failed':failures},indent=2),encoding='utf8')
    if failures: raise SystemExit(1)
if __name__=='__main__': main()
