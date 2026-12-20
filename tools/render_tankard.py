"""Generate once per reference on the MSI's local Hunyuan3D server."""
from pathlib import Path
import hashlib, json, os, struct, shutil
from gradio_client import Client, handle_file

ref=Path(__file__).resolve().parents[1]/'assets/pub3d/Tankard.jpg'
key=hashlib.sha256(ref.read_bytes()).hexdigest()
out=Path(r'D:\3D\MindControl-Exterior\Tankard')/key
out.mkdir(parents=True,exist_ok=True)
dst=out/'Tankard.glb'
record=out/'generation.json'

def digest(file):
    data=file.read_bytes()
    if data[:4]!=b'glTF' or len(data)!=struct.unpack_from('<I',data,8)[0]:
        return None
    doc=json.loads(data[20:20+struct.unpack_from('<I',data,12)[0]])
    for mesh in doc.get('meshes',[]):
        for part in mesh['primitives']:
            if 'TEXCOORD_0' not in part['attributes'] or 'material' not in part:
                continue
            color=doc['materials'][part['material']].get('pbrMetallicRoughness',{}).get('baseColorTexture')
            if color:
                img=doc['images'][doc['textures'][color['index']]['source']]
                if 'bufferView' in img and doc['bufferViews'][img['bufferView']]['byteLength']>0:
                    return hashlib.sha256(data).hexdigest()

if dst.exists() and record.exists():
    meta=json.loads(record.read_text())
    if meta.get('reference')==key and meta.get('sha256') and digest(dst)==meta['sha256']:
        print('Verified cached Hunyuan tankard',dst)
        raise SystemExit(0)
client=Client('http://127.0.0.1:8081/',verbose=False)
api=client.view_api(return_format='dict',print_info=False)['named_endpoints']
print('Available endpoints:',list(api),flush=True)
name=next((k for k in ['/generation_all','/generate_all','/gen_textured_shape','/generate_textured_shape','/generation_all_1'] if k in api),None)
if not name:
    raise RuntimeError('No recognized textured endpoint')
args=[]
for p in api[name]['parameters']:
    param_name=p['parameter_name']
    print(param_name,p.get('parameter_default'),flush=True)
    if param_name in ('image','image_prompt','input_image','image_input','image_front'): val=handle_file(str(ref))
    elif param_name in ('remove_background','check_box_rembg','rembg'): val=True
    elif param_name in ('octree_resolution','octree_res'): val=256
    elif p.get('parameter_has_default'): val=p['parameter_default']
    elif 'image' in param_name or 'prompt' in param_name: val=None
    else: raise ValueError(param_name)
    args.append(val)
print('Submitting',name,flush=True)
result=client.predict(*args,api_name=name)
def paths(x):
    if isinstance(x,(tuple,list)):
        for item in x: yield from paths(item)
    elif isinstance(x,dict): yield from paths(list(x.values()))
    elif isinstance(x,str) and x.lower().endswith('.glb'): yield Path(x)
for file in paths(result):
    sha=digest(file)
    if sha:
        shutil.copyfile(file,dst)
        record.write_text(json.dumps(dict(reference=key,sha256=sha,endpoint=name,run=os.getenv('GITHUB_RUN_ID'))))
        print('Verified Hunyuan tankard',dst,sha)
        break
else:
    raise RuntimeError('Hunyuan3D returned no textured GLB with UVs and embedded base color')
