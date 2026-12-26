"""Apply targeted, embedded color/detail revisions to saved Hunyuan meshes; preserve originals."""
import bpy, numpy as np, sys, json, hashlib, struct, time, shutil, gc, re
from pathlib import Path
from mathutils import Vector

archive, watched, snapshot, report = map(Path,sys.argv[sys.argv.index('--')+1:])
outroot=watched/'Fixed-Revisions'/'2026-12-26'
staging=report.parent/'staging';staging.mkdir(parents=True,exist_ok=True)
notes=json.loads(snapshot.read_text(encoding='utf-8-sig'))
def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(1048576),b''):h.update(b)
    return h.hexdigest()
def verify(p):
    with p.open('rb') as f:
        h=f.read(20); assert h[:4]==b'glTF' and struct.unpack_from('<I',h,8)[0]==p.stat().st_size
        n,k=struct.unpack_from('<II',h,12);assert k==0x4e4f534a
        j=json.loads(f.read(n))
    assert j.get('meshes')
    assert any(m.get('pbrMetallicRoughness',{}).get('baseColorTexture') for m in j.get('materials',[]))
    assert all('bufferView' in im or im.get('uri','').startswith('data:') for im in j.get('images',[]))
    assert all('TEXCOORD_0' in p.get('attributes',{}) for m in j['meshes'] for p in m['primitives'])
    return sha(p)
def stem(name):
    return re.sub(r'[^a-z0-9]+','-',Path(name.split(' · ')[0].split(' Â· ')[0]).stem.lower()).strip('-')
def kind(name):
    s=stem(name)
    if re.search(r'arched-window|window-left|window-right|^window$',s):return 'window'
    if 'flower-box' in s:return 'flower'
    if 'lantern' in s:return 'lantern'
    if re.search(r'oak-door|oak-frame|oak-eave|oak-crate|oak-barrel|roof-overhang',s):return 'wood'
    if re.search(r'stone|wall-(left|right|above-entrance)|side-wall|rear-wall|^wall$',s):return 'stone'
    return None
def eligible(entry):
    note=str(entry.get('review',{}).get('note','')).lower()
    if not note.strip() or entry.get('review',{}).get('fixStatus') not in ('Requested',None):return False
    if re.search(r'separate|other side|each side|legs|broken|books|candles',note):return False
    return 'color' in note or 'texture' in note or 'detail' in note or 'look like wood' in note
def alias_inventory(entries):
    targets={}
    for e in entries:
        if kind(e['name']):continue
        p=archive/(e['id']+'.glb')
        if p.is_file():targets.setdefault(p.stat().st_size,set()).add(e['id'])
    aliases={}
    if not targets:return aliases
    for p in watched.rglob('*.glb'):
        try:
            if 'downloads' in [x.lower() for x in p.parts] or outroot in p.parents or not kind(str(p)):continue
            candidates=targets.get(p.stat().st_size)
            if not candidates:continue
            h=sha(p)
            if h in candidates:aliases[h]=str(p.relative_to(watched))
        except OSError:continue
    return aliases
def smooth(x,a,b):
    z=np.clip((x-a)/(b-a),0,1);return z*z*(3-2*z)
def noise(w,h,n,rng):
    g=rng.random((n,n),dtype=np.float32)-.5
    x=np.arange(w,dtype=np.float32)*n/w;y=np.arange(h,dtype=np.float32)*n/h
    ix=x.astype(int);iy=y.astype(int);tx=x-ix;ty=y-iy;tx=tx*tx*(3-2*tx);ty=ty*ty*(3-2*ty)
    return ((g[iy[:,None],ix[None,:]]*(1-tx)+g[iy[:,None],(ix+1)[None,:]%n]*tx)*(1-ty[:,None])+(g[(iy+1)[:,None]%n,ix[None,:]]*(1-tx)+g[(iy+1)[:,None]%n,(ix+1)[None,:]%n]*tx)*ty[:,None]).astype(np.float32)
def rgba_image(name,rgb,noncolor=False):
    h,w=rgb.shape[:2];a=np.ones((h,w,4),dtype=np.float32);a[:,:,:3]=np.clip(rgb,0,1)
    im=bpy.data.images.new(name,w,h,alpha=True,float_buffer=False)
    im.colorspace_settings.name='Non-Color' if noncolor else 'sRGB'
    im.pixels.foreach_set(a.ravel());im.update();im.pack();return im
def get_texture(mat):
    if not mat or not mat.use_nodes:return None
    bs=next((n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
    if not bs:return None
    if bs.inputs['Metallic'].default_value>.55 or bs.inputs['Transmission Weight'].default_value>.1:return None
    socket=bs.inputs['Base Color']
    if not socket.is_linked:return None
    node=socket.links[0].from_node
    if node.type!='TEX_IMAGE' or not node.image:return None
    im=node.image
    if min(im.size)<2:return None
    if max(im.size)>1024:
        im=im.copy();w,h=im.size;im.scale(max(2,round(w*1024/max(w,h))),max(2,round(h*1024/max(w,h))))
    w,h=im.size;data=np.empty(w*h*4,dtype=np.float32);im.pixels.foreach_get(data)
    return data.reshape(h,w,4)[:,:,:3].copy()
def maps(k,key,old=None):
    h,w=old.shape[:2] if old is not None else (768,768)
    rng=np.random.default_rng(int(hashlib.sha256((key+k).encode()).hexdigest()[:8],16))
    n1=noise(w,h,7,rng);n2=noise(w,h,29,rng);n3=noise(w,h,105,rng);fine=noise(w,h,240,rng)
    y,x=np.mgrid[0:h,0:w].astype(np.float32);x/=max(w-1,1);y/=max(h-1,1)
    base={'stone':[.48,.365,.255],'wood':[.31,.135,.052],'glass':[.12,.30,.40],'metal':[.18,.14,.095],'glow':[.92,.52,.12],'leaf':[.18,.33,.085],'flower':[.52,.13,.20]}[k]
    height=.25*n2+.40*n3+.17*fine
    shade=1+.47*n1+.28*n2+.20*n3+.08*fine
    if k=='wood':
        grain=.13*np.sin(2*np.pi*(x*37+n1*3))+.07*np.sin(2*np.pi*(x*108+n1*5))
        shade+=grain*1.7;height=grain*.6+n3*.1
    if k=='stone':
        shade=shade-.14*np.maximum(0,-n3-.15)
        if old is None:
            # Uneven joint outlines for neutral source surfaces, not a painted brick replacement of existing atlases.
            row=np.floor(y*5);gx=(x*6+(row%2)*.5)%1;gy=(y*5)%1
            mortar=(np.minimum(np.minimum(gx,1-gx),np.minimum(gy,1-gy))<.035+n3*.025)
            shade=np.where(mortar,shade*.57,shade);height-=mortar*.12
    if old is not None:
        lum=old.mean(axis=2)
        # Preserve original baked relief and saturated details, but give pale surfaces visibly richer earthy color.
        lumshade=.62+.48*np.clip(lum/np.maximum(.15,np.percentile(lum,75)),0,1.7)
        shade*=lumshade
        height+=.21*(lum-np.mean(lum))
    rgb=np.array(base,dtype=np.float32)[None,None,:]*shade[:,:,None]
    if old is not None:
        saturation=old.max(axis=2)-old.min(axis=2)
        keep=smooth(saturation,.12,.35)*.74
        if k=='wood':keep*=.38
        rgb=rgb*(1-keep[:,:,None])+np.clip(old*1.05,0,1)*keep[:,:,None]
    dx=(np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))*2.8
    dy=(np.roll(height,-1,axis=0)-np.roll(height,1,axis=0))*2.8
    l=np.sqrt(1+dx*dx+dy*dy)
    normal=np.stack((.5-.5*dx/l,.5-.5*dy/l,.5+.5/l),axis=-1)
    return rgba_image(k+' enhanced color',rgb),rgba_image(k+' surface normal',normal,True)
def mat(k,key,old=None):
    m=bpy.data.materials.new('Fixed '+k);m.use_nodes=True
    n=m.node_tree.nodes;l=m.node_tree.links;b=next(i for i in n if i.type=='BSDF_PRINCIPLED')
    b.inputs['Roughness'].default_value={'stone':.87,'wood':.63,'glass':.27,'metal':.38,'glow':.38,'leaf':.77,'flower':.8}[k]
    b.inputs['Metallic'].default_value=.65 if k=='metal' else 0
    a,norm=maps(k,key,old)
    t=n.new('ShaderNodeTexImage');t.image=a;l.new(t.outputs['Color'],b.inputs['Base Color'])
    nt=n.new('ShaderNodeTexImage');nt.image=norm;nn=n.new('ShaderNodeNormalMap');nn.inputs['Strength'].default_value=.65;l.new(nt.outputs['Color'],nn.inputs['Color']);l.new(nn.outputs['Normal'],b.inputs['Normal'])
    if k=='glow':
        b.inputs['Emission Color'].default_value=(.95,.32,.04,1);b.inputs['Emission Strength'].default_value=.4
    return m
def uv_ready(mesh):
    if not mesh.uv_layers or not mesh.uv_layers.active:return False
    data=np.empty(len(mesh.loops)*2,dtype=np.float32);mesh.uv_layers.active.data.foreach_get('uv',data)
    return np.ptp(data[::2])>1e-5 and np.ptp(data[1::2])>1e-5
def apply_materials(objects,k,key):
    pts=np.concatenate([np.array([tuple(o.matrix_world@v.co) for v in o.data.vertices],dtype=np.float32) for o in objects])
    lo=pts.min(axis=0);hi=pts.max(axis=0);span=np.maximum(hi-lo,.00001)
    wide=int(np.argmax(span[:2]));thin=1-wide
    mixed=k in ('window','lantern','flower');shared={}
    def get(k,old=None):
        if old is None and k in shared:return shared[k]
        m=mat(k,key,old)
        if old is None:shared[k]=m
        return m
    for o in objects:
        mesh=o.data;had_uv=uv_ready(mesh);oldm=list(mesh.materials)
        if not had_uv or mixed:
            uv=mesh.uv_layers.active or mesh.uv_layers.new(name='Fixed material UV')
            w=np.array([tuple(o.matrix_world@v.co) for v in mesh.vertices],dtype=np.float32)
            nm=o.matrix_world.to_3x3().inverted_safe().transposed()
            kinds={'window':['stone','glass'],'lantern':['metal','glow'],'flower':['wood','leaf','flower']}.get(k,[k])
            mesh.materials.clear()
            for mk in kinds:mesh.materials.append(get(mk))
            for f in mesh.polygons:
                n=nm@f.normal;n.normalize();c=(w[list(f.vertices)].mean(axis=0)-lo)/span
                a=np.argmax(np.abs(n))
                mi=0
                if k=='window':
                    h=abs(c[wide]-.5)*2;z=c[2];limit=.59 if z<.68 else .59*np.sqrt(max(0,1-((z-.68)/.25)**2))
                    if h<limit and .18<z<.90 and abs(n[thin])>.48:mi=1
                elif k=='lantern':
                    if .23<c[2]<.78 and abs(c[wide]-.5)<.36 and abs(c[thin]-.5)<.48:mi=1
                elif k=='flower':
                    if c[2]>.42:mi=1 if c[2]<.78 else 2
                f.material_index=mi
                axes=((1,2),(0,2),(0,1))[int(a)]
                for li in f.loop_indices:
                    v=w[mesh.loops[li].vertex_index];pos=(v-lo)/max(float(span.max()),.0001)
                    uv.data[li].uv=(float(pos[axes[0]]*2.2),float(pos[axes[1]]*2.2))
        else:
            if not oldm:mesh.materials.append(get(k))
            else:
                for i,old in enumerate(oldm):
                    original=get_texture(old)
                    mk=k
                    if old and re.search(r'iron|metal|steel|bronze',old.name,re.I):mk='metal'
                    mesh.materials[i]=get(mk,original)
        mesh.update()
def publish(e,p,k,name):
    key=e['id'];ref=e['review'].get('fixRequestId','legacy')
    label=re.sub(r'[^a-zA-Z0-9_-]','-',stem(name))[:70] or 'model'
    folder=outroot/(label+'-'+key[:8]);folder.mkdir(parents=True,exist_ok=True)
    filename='FIXED-'+label+'-'+key[:8]+'-'+str(time.time_ns())
    dst=folder/(filename+'.glb')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(p))
    objects=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)]
    if not objects:raise RuntimeError('No source geometry')
    apply_materials(objects,k,key)
    bpy.context.scene['RevisionOf']=key;bpy.context.scene['RevisionDescription']='Enhanced '+k+' color, material grain and normal detail'
    bpy.ops.file.pack_all()
    blend_dir=Path(r'D:\3D\MindControl-Blender\Fixed-Revisions\2026-12-26')/folder.name;blend_dir.mkdir(parents=True,exist_ok=True)
    blend=blend_dir/(filename+'.blend');bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    tmp=staging/(filename+'.glb')
    bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_apply=False)
    h=verify(tmp);part=dst.with_suffix('.part');shutil.copyfile(tmp,part);assert verify(part)==h;part.replace(dst);tmp.unlink()
    row={'source_id':key,'new_id':h,'status':'ready','revision_status':'Fixed','description':'Enhanced '+k+' color, embedded albedo and surface-normal texture','output':str(dst),'blend':str(blend),'request_id':ref}
    dst.with_suffix('.json').write_text(json.dumps(row,indent=2),encoding='utf8')
    return row
if __name__ == '__main__':
    eligible_entries=[e for e in notes if eligible(e)]
    aliases=alias_inventory(eligible_entries)
    rows=[]
    for e in eligible_entries:
        k=kind(e['name']) or kind(aliases.get(e['id'],''))
        if k and 'stone color' in e['review']['note'].lower() and k != 'window': k='stone'
        if k is None:
            rows.append({'source_id':e['id'],'status':'deferred','reason':'Unidentified asset; requires inspection before recoloring'})
            continue
        p=archive/(e['id']+'.glb')
        try:
            if not p.is_file() or sha(p)!=e['id']:raise RuntimeError('Source version missing or changed')
            print('REVISION START',e['id'][:8],k,flush=True)
            row=publish(e,p,k,aliases.get(e['id'],e['name']));rows.append(row)
            print('REVISION READY',e['id'][:8],row['new_id'][:8],k,flush=True)
        except Exception as err:
            rows.append({'source_id':e['id'],'status':'failed','reason':str(err)});print('REVISION FAILED',e['id'][:8],str(err),flush=True)
        report.write_text(json.dumps(rows,indent=2),encoding='utf8');gc.collect()
    report.write_text(json.dumps(rows,indent=2),encoding='utf8')
    print('COLOR REVISION SUMMARY',sum(r['status']=='ready' for r in rows),'ready;',sum(r['status']=='deferred' for r in rows),'need identity;',sum(r['status']=='failed' for r in rows),'failed',flush=True)
