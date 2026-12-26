"""Hunyuan shape and paint in isolated sequential processes, then publish textured Blender GLB."""
import base64, ctypes, hashlib, io, json, os, shutil, struct, subprocess, sys, time
from pathlib import Path

HERE=Path(__file__).resolve().parent
HOME=Path(r'D:\3D\Hunyuan3D2_WinPortable\Hunyuan3D-2')
ROOT=Path(r'D:\3D\MindControl-Hunyuan-Pub\2026-12-26\split-textured-pilot')
NAME='burgundy-poker-table'
MODEL='tencent/Hunyuan3D-2'
SUBFOLDER='hunyuan3d-dit-v2-0'
def digest(p):
    with p.open('rb') as f:
        h=hashlib.sha256()
        for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
    return h.hexdigest()
def validate(p,textured=False):
    with p.open('rb') as f:
        hdr=f.read(20)
        if len(hdr)!=20 or hdr[:4]!=b'glTF' or struct.unpack_from('<I',hdr,8)[0]!=p.stat().st_size:raise ValueError('Invalid GLB')
        count,kind=struct.unpack_from('<II',hdr,12)
        if kind!=0x4e4f534a:raise ValueError('Missing GLB JSON chunk')
        d=json.loads(f.read(count))
    for m in d.get('meshes',[]):
        for prim in m.get('primitives',[]):
            a=prim.get('attributes',{})
            if 'POSITION' not in a or d['accessors'][a['POSITION']]['count']<=0:continue
            if not textured:return digest(p)
            if 'TEXCOORD_0' not in a or 'material' not in prim:continue
            tex=d['materials'][prim['material']].get('pbrMetallicRoughness',{}).get('baseColorTexture')
            if tex:
                image=d['images'][d['textures'][tex['index']]['source']]
                if 'bufferView' in image and d['bufferViews'][image['bufferView']]['byteLength']>0:return digest(p)
    raise ValueError('Missing geometry or required embedded color texture')
def memory():
    class MS(ctypes.Structure):
        _fields_=[('length',ctypes.c_ulong),('load',ctypes.c_ulong)]+[(n,ctypes.c_ulonglong) for n in ('total_phys','avail_phys','total_page','avail_page','total_virtual','avail_virtual','avail_extended')]
    x=MS();x.length=ctypes.sizeof(x)
    if not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(x)):raise OSError('Memory query failed')
    return x.avail_phys/2**30,x.avail_page/2**30
def stage(label,cmd,timeout):
    ram,commit=memory()
    print('STAGE',label,'START; free RAM',round(ram,2),'GB; commit available',round(commit,2),'GB',flush=True)
    if ram<4 or commit<8:raise RuntimeError('Insufficient RAM before '+label)
    proc=subprocess.Popen(cmd,cwd=str(HOME))
    start=time.monotonic();low=0
    try:
        while proc.poll() is None:
            time.sleep(10);ram,commit=memory()
            elapsed=time.monotonic()-start
            print('STAGE',label,'HEARTBEAT',int(elapsed),'s; free RAM',round(ram,2),'GB; commit',round(commit,2),'GB',flush=True)
            low=low+1 if (ram<.35 or commit<1.5) else 0
            if low>=4 or elapsed>timeout:
                raise RuntimeError(label+' interrupted to protect MSI memory or timeout')
        if proc.returncode:raise RuntimeError(label+' failed with exit code '+str(proc.returncode))
    finally:
        if proc.poll() is None:
            proc.kill();proc.wait(timeout=30)
    print('STAGE',label,'COMPLETE; process exited and model memory released',flush=True)
def prepare():
    sys.path.insert(0,str(HOME))
    os.chdir(HOME)
    import torch
    from mmgp import offload
    torch.set_default_device('cpu')
    offload.default_verboseLevel=1
    return torch,offload
def shape(ref,out):
    torch,offload=prepare()
    from PIL import Image
    from hy3dgen.shapegen import Hunyuan3DDiTFlowMatchingPipeline,FaceReducer
    from hy3dgen.shapegen.pipelines import export_to_trimesh
    print('HUNYUAN SHAPE LOADING (no paint weights loaded)',flush=True)
    pipe=Hunyuan3DDiTFlowMatchingPipeline.from_pretrained(MODEL,subfolder=SUBFOLDER,use_safetensors=True,device='cuda')
    setattr(type(pipe),'_execution_device',property(lambda self:'cuda'))
    modules=offload.extract_models('i23d_worker',pipe)
    offload.profile(modules,profile_no=5,verboseLevel=1,budgets={'*':2200})
    image=Image.open(ref).convert('RGBA')
    print('HUNYUAN SHAPE GENERATION ACTUALLY STARTED',flush=True)
    result=pipe(image=image,num_inference_steps=16,guidance_scale=7.5,generator=torch.Generator().manual_seed(1234),octree_resolution=256,num_chunks=4000,output_type='mesh')
    mesh=FaceReducer()(export_to_trimesh(result)[0])
    tmp=out.with_suffix('.part.glb');mesh.export(str(tmp));validate(tmp);tmp.replace(out)
    print('HUNYUAN SHAPE VALIDATED (PRIVATE INTERMEDIATE ONLY)',flush=True)
def paint(ref,geometry,out):
    torch,offload=prepare()
    import trimesh
    from PIL import Image
    from hy3dgen.texgen import Hunyuan3DPaintPipeline
    print('HUNYUAN PAINT LOADING (no shape weights loaded)',flush=True)
    pipe=Hunyuan3DPaintPipeline.from_pretrained(MODEL)
    pipe.enable_model_cpu_offload()
    modules=offload.extract_models('texgen_worker',pipe)
    pipe.models['multiview_model'].pipeline.vae.use_slicing=True
    offload.profile(modules,profile_no=5,verboseLevel=1,budgets={'*':2200})
    mesh=trimesh.load(str(geometry),force='mesh',process=False)
    image=Image.open(ref).convert('RGBA')
    print('HUNYUAN TEXTURE GENERATION ACTUALLY STARTED',flush=True)
    textured=pipe(mesh,image)
    tmp=out.with_suffix('.part.glb');textured.export(str(tmp));validate(tmp,True);tmp.replace(out)
    print('HUNYUAN TEXTURED GLB VALIDATED',flush=True)
def main():
    from PIL import Image
    assert os.environ.get('COMPUTERNAME','').upper()=='MSI'
    refs={}
    for p in HERE.glob('refs_*_*.json'):refs.update(json.loads(p.read_text(encoding='utf8')))
    image=Image.open(io.BytesIO(base64.b64decode(refs[NAME],validate=True))).convert('RGBA')
    if image.getchannel('A').getextrema()!=(0,255):raise ValueError('Expected transparent reference')
    ROOT.mkdir(parents=True,exist_ok=True)
    work=ROOT/hashlib.sha256(base64.b64decode(refs[NAME],validate=True)).hexdigest()
    work.mkdir(exist_ok=True)
    ref=work/'reference.png';image.save(ref)
    geometry=work/'geometry.glb';textured=work/'hunyuan-textured.glb'
    def ready(p,is_texture):
        try:validate(p,is_texture);return True
        except Exception:return False
    me=str(Path(__file__).resolve())
    if not ready(textured,True):
        if not ready(geometry,False):
            if geometry.exists():raise RuntimeError('Existing intermediate invalid; preserve it for diagnosis')
            stage('shape',[sys.executable,'-s','-u',me,'shape',str(ref),str(geometry)],1800)
        if textured.exists():raise RuntimeError('Existing textured file invalid; preserve it for diagnosis')
        stage('Hunyuan texture',[sys.executable,'-s','-u',me,'paint',str(ref),str(geometry),str(textured)],1800)
    validate(textured,True)
    blender=Path(os.environ['MC_BLENDER'])
    timestamp=str(time.time_ns())
    stem=NAME+'-split-textured-'+timestamp
    output=Path(r'D:\3D\MindControl-Exterior\GildedCrownInterior-2026-12-26')/NAME/(stem+'.glb')
    blend=Path(r'D:\3D\MindControl-Blender\GildedCrownInterior-2026-12-26')/NAME/(stem+'.blend')
    tmp=work/(stem+'-staging.glb')
    stage('Blender',[str(blender),'-b','-t','2','--python-exit-code','1','--python',str(HERE/'refine.py'),'--',str(textured),str(blend),str(tmp),NAME,'0.8','z'],600)
    sha=validate(tmp,True)
    output.parent.mkdir(parents=True,exist_ok=True)
    part=output.with_suffix('.part');shutil.copyfile(tmp,part)
    if validate(part,True)!=sha:raise RuntimeError('Copy verification failed')
    part.replace(output);tmp.unlink()
    row={'name':NAME,'status':'ready','glb_sha256':sha,'source_sha256':digest(textured),'output':str(output),'blend':str(blend),'pipeline':'Hunyuan3D geometry and Hunyuan3D paint isolated; Blender verified'}
    output.with_suffix('.json').write_text(json.dumps(row,indent=2),encoding='utf8')
    (ROOT/'summary.json').write_text(json.dumps(row,indent=2),encoding='utf8')
    print('FULLY TEXTURED GLB PUBLISHED TO REVIEW',flush=True)
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='shape':shape(Path(sys.argv[2]),Path(sys.argv[3]))
    elif len(sys.argv)>1 and sys.argv[1]=='paint':paint(Path(sys.argv[2]),Path(sys.argv[3]),Path(sys.argv[4]))
    else:main()
