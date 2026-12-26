"""Non-destructive stone surface refinement of existing MindControl GLBs."""
import bpy, numpy as np, hashlib, json, re, struct, sys, time, traceback, gc
from pathlib import Path

root, out, report = map(Path, sys.argv[sys.argv.index('--')+1:])
out.mkdir(parents=True,exist_ok=True)
report.parent.mkdir(parents=True,exist_ok=True)
def digest(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(1048576),b''): h.update(b)
    return h.hexdigest()
def category(p):
    n=p.stem.lower().replace('_','-').removesuffix('-blender')
    pure=bool(re.search(r'(^stone|cobblestone|^rear-wall$|^side-wall$|^wall-(above-entrance|left|right)$|dungeon-(arch|pillar|rune-altar)|^cave-|sorcerer-wall-module|^mortar-pestle$)',n))
    mixed=bool(re.fullmatch(r'entrance|arched-window-(left|right)|window|sorcerer-crystal-pedestal|tavern-fireplace|sorcerer-alchemy-bench|sorcerer-merchant-counter|armory-armor-display',n))
    return ('pure' if pure else 'mixed' if mixed else None)
def smooth(a,lo,hi):
    x=np.clip((a-lo)/(hi-lo),0,1); return x*x*(3-2*x)
def noise(w,h,scale,rng):
    # Periodic, interpolated value noise, different scales in the stone grain.
    g=rng.random((scale,scale),dtype=np.float32)-.5
    x=np.arange(w,dtype=np.float32)*scale/w; y=np.arange(h,dtype=np.float32)*scale/h
    ix=x.astype(np.int32); iy=y.astype(np.int32)
    tx=x-ix; ty=y-iy; tx=tx*tx*(3-2*tx); ty=ty*ty*(3-2*ty)
    a=g[iy[:,None],ix[None,:]]; b=g[iy[:,None],(ix+1)[None,:]%scale]
    c=g[(iy+1)[:,None]%scale,ix[None,:]]; d=g[(iy+1)[:,None]%scale,(ix+1)[None,:]%scale]
    return ((a*(1-tx)+b*tx)*(1-ty[:,None])+(c*(1-tx)+d*tx)*ty[:,None]).astype(np.float32)
def detail(w,h,key):
    rng=np.random.default_rng(int(hashlib.sha256(key.encode()).hexdigest()[:8],16))
    coarse=noise(w,h,7,rng); middle=noise(w,h,26,rng); fine=noise(w,h,100,rng); grit=noise(w,h,250,rng)
    pits=np.maximum(0,-grit-.19)*1.6
    height=(.28*middle+.48*fine+.25*grit-pits*.22).astype(np.float32)
    shade=(1+.27*coarse+.21*middle+.13*fine+.11*grit-.2*pits).astype(np.float32)
    warm=(.055*coarse+.045*middle).astype(np.float32)
    return height,shade,warm
def rgba_image(name,rgba,noncolor=False):
    h,w=rgba.shape[:2]
    im=bpy.data.images.new(name,width=w,height=h,alpha=True,float_buffer=False)
    im.colorspace_settings.name='Non-Color' if noncolor else 'sRGB'
    im.pixels.foreach_set(np.ascontiguousarray(rgba,dtype=np.float32).ravel())
    im.update(); im.pack()
    return im
def image_data(im):
    w,h=im.size
    if w<2 or h<2: return None
    # Keep original UV layout and size, capped to 2048 for mobile.
    if max(w,h)>2048: im=im.copy(); im.scale(max(2,round(w*2048/max(w,h))),max(2,round(h*2048/max(w,h)))); w,h=im.size
    a=np.empty(w*h*4,dtype=np.float32); im.pixels.foreach_get(a)
    return a.reshape(h,w,4)
def find_tex(socket,seen=None):
    if not socket.is_linked:return None
    seen=set() if seen is None else seen
    for l in socket.links:
        n=l.from_node
        if n.name in seen:continue
        seen.add(n.name)
        if n.type=='TEX_IMAGE' and n.image:return n
        for s in n.inputs:
            if s.is_linked:
                t=find_tex(s,seen)
                if t:return t
    return None
def box_uv(o):
    m=o.data
    if m.uv_layers and len(m.uv_layers.active.data):
        uv=np.empty(len(m.loops)*2,dtype=np.float32);m.uv_layers.active.data.foreach_get('uv',uv)
        if np.ptp(uv[::2])>1e-5 and np.ptp(uv[1::2])>1e-5:return
    uv=m.uv_layers.active or m.uv_layers.new(name='StoneUV')
    verts=np.empty(len(m.vertices)*3,dtype=np.float32);m.vertices.foreach_get('co',verts);verts=verts.reshape(-1,3)
    vindex=np.empty(len(m.loops),dtype=np.int32);m.loops.foreach_get('vertex_index',vindex)
    normals=np.empty(len(m.polygons)*3,dtype=np.float32);m.polygons.foreach_get('normal',normals)
    totals=np.empty(len(m.polygons),dtype=np.int32);m.polygons.foreach_get('loop_total',totals)
    axis=np.repeat(np.argmax(np.abs(normals.reshape(-1,3)),axis=1),totals)
    points=(verts[vindex]-verts.min(axis=0))/max(float(np.ptp(verts,axis=0).max()),0.001)
    coords=np.empty((len(points),2),dtype=np.float32)
    for ax,axes in enumerate([(1,2),(0,2),(0,1)]):
        mask=axis==ax;coords[mask]=points[mask][:,axes]
    uv.data.foreach_set('uv',coords.ravel());m.update()
def stone_material(mat,kind,key):
    mat.use_nodes=True
    nodes=mat.node_tree.nodes; links=mat.node_tree.links
    bs=next((n for n in nodes if n.type=='BSDF_PRINCIPLED'),None)
    if bs is None:return None
    def val(n):return bs.inputs.get(n)
    if val('Metallic').default_value>.4 or val('Transmission Weight').default_value>.12:return None
    if val('Alpha').default_value<.95:return None
    lname=mat.name.lower()
    if re.search(r'glass|metal|gold|silver|steel|wood|oak|cloth|leather|crystal|flame|emission',lname) and not re.search(r'stone|rock|masonry',lname):return None
    name_is_stone=bool(re.search(r'stone|brick|masonry|rock|granite|cobble',lname))
    base=val('Base Color'); tex=find_tex(base)
    if tex:
        source=image_data(tex.image)
        if source is None:return None
        rgb=source[:,:,:3]
        mn=np.min(rgb,axis=2);mx=np.max(rgb,axis=2)
        neutral=1-smooth(mx-mn,.085,.22)
        mask=smooth(mn,.43,.70)*neutral*(source[:,:,3]>.8)
        coverage=float((mask>.4).mean())
        if coverage<.015:return None
        # In mixed models, do not repurpose a completely white unidentified material.
        if kind=='mixed' and not name_is_stone and coverage>.88 and float(np.std(rgb))<.045:return None
    else:
        if kind=='mixed' and not name_is_stone:return None
        c=np.array(base.default_value,dtype=np.float32)
        if c[:3].min()<.42 or np.ptp(c[:3])>.24:return None
        source=np.broadcast_to(c,(1024,1024,4)).copy();rgb=source[:,:,:3]
        mask=np.ones(source.shape[:2],dtype=np.float32);coverage=1.
    h,w=mask.shape
    height,shade,warm=detail(w,h,key+mat.name)
    # sRGB earthy gray/brown palette. Preserve baked shadows and all non-neutral paint.
    cave='cave' in key or 'dungeon' in key
    palette=np.array([.43,.42,.39] if cave else [.53,.49,.43],dtype=np.float32)
    lum=rgb.mean(axis=2)
    tint=palette[None,None,:]*shade[:,:,None]*(.72+.28*lum[:,:,None])
    tint[:,:,0]+=warm;tint[:,:,2]-=warm*.65
    out_rgba=source.copy()
    blend=mask[:,:,None]
    out_rgba[:,:,:3]=np.clip(rgb*(1-blend)+tint*blend,0,1)
    color=rgba_image('MC Weathered Stone Albedo',out_rgba)
    if tex:
        tex.image=color
    else:
        tex=nodes.new('ShaderNodeTexImage');tex.image=color;tex.label='Weathered stone albedo'
        links.new(tex.outputs['Color'],base)
    if not val('Normal').is_linked:
        # Tangent-space normal detail, flat where original colors were preserved.
        height=height*mask
        dx=(np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))*.72
        dy=(np.roll(height,-1,axis=0)-np.roll(height,1,axis=0))*.72
        norm=np.sqrt(dx*dx+dy*dy+1)
        nr=np.empty_like(out_rgba);nr[:,:,0]=.5-.5*dx/norm;nr[:,:,1]=.5-.5*dy/norm;nr[:,:,2]=.5+.5/norm;nr[:,:,3]=1
        nt=nodes.new('ShaderNodeTexImage');nt.image=rgba_image('MC Weathered Stone Normal',nr,True);nt.label='Stone pits and grain'
        if tex.inputs['Vector'].is_linked: links.new(tex.inputs['Vector'].links[0].from_socket,nt.inputs['Vector'])
        nm=nodes.new('ShaderNodeNormalMap');nm.inputs['Strength'].default_value=.7
        links.new(nt.outputs['Color'],nm.inputs['Color']);links.new(nm.outputs['Normal'],val('Normal'))
    if not val('Roughness').is_linked:val('Roughness').default_value=.86
    if not val('Metallic').is_linked:val('Metallic').default_value=0
    return coverage
def validate(p):
    with p.open('rb') as f:
        hdr=f.read(20)
        assert hdr[:4]==b'glTF' and struct.unpack_from('<I',hdr,8)[0]==p.stat().st_size
        n,typ=struct.unpack_from('<II',hdr,12);assert typ==0x4e4f534a
        j=json.loads(f.read(n))
    assert j.get('meshes') and any(x.get('pbrMetallicRoughness',{}).get('baseColorTexture') for x in j.get('materials',[]))
    assert all('bufferView' in x or x.get('uri','').startswith('data:') for x in j.get('images',[]))
    assert all('uri' not in x or x['uri'].startswith('data:') for x in j.get('buffers',[]))
    return len(j.get('images',[])),sum('normalTexture' in x for x in j.get('materials',[]))
def run():
    files=[p for p in root.rglob('*.glb') if out not in p.parents and 'downloads' not in [x.lower() for x in p.parts] and category(p)]
    # One latest Blender revision per Hunyuan source; named legacy stone variants are retained.
    files.sort(key=lambda p:(0 if 'BlenderExports-' in str(p) else 1,str(p)))
    source_keys=set(); hashes=set(); results=[]
    for p in files:
        rel=p.relative_to(root); kind=category(p); row={'source':str(rel),'category':kind}
        key=re.sub(r'\\','/',str(rel)).replace('-blender.glb','.glb')
        key=re.sub(r'^BlenderExports-[^/]+/','',key)
        if key in source_keys:continue
        try:
            source_hash=digest(p)
            if source_hash in hashes:continue
            hashes.add(source_hash)
            bpy.ops.wm.read_factory_settings(use_empty=True)
            bpy.ops.import_scene.gltf(filepath=str(p))
            meshes=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)]
            if not meshes:raise RuntimeError('No mesh')
            for obj in meshes:
                if not obj.data.materials:
                    obj.data.materials.append(bpy.data.materials.new('Stone surface' if kind=='pure' else 'Unidentified surface'))
                box_uv(obj)
            used=set(m for o in meshes for m in o.data.materials if m)
            changed=[]
            for mat in used:
                fraction=stone_material(mat,kind,p.stem.lower())
                if fraction is not None:changed.append({'material':mat.name,'pale_mask_fraction':round(fraction,4)})
            if not changed:
                row.update(status='already-colored-or-no-safe-stone-mask')
                print('STONE SKIPPED',str(rel),flush=True)
            else:
                target=out/rel.parts[0]/(p.stem.replace('-blender','')+'-stone-textured-'+source_hash[:8]+'.glb')
                target.parent.mkdir(parents=True,exist_ok=True)
                if target.exists():target=target.with_name(target.stem+'-'+str(time.time_ns())+'.glb')
                stage=target.with_suffix('.partial')
                # Blender expects a .glb extension. Stage outside watched root until validated.
                tmp=report.parent/(source_hash[:20]+'-stone-staging.glb')
                bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_apply=False)
                images,normals=validate(tmp)
                import shutil
                shutil.copyfile(tmp,stage);validate(stage);stage.replace(target);tmp.unlink()
                row.update(status='textured',output=str(target.relative_to(root)),materials=changed,images=images,normal_materials=normals)
                target.with_suffix('.json').write_text(json.dumps(row,indent=2),encoding='utf8')
                print('STONE TEXTURED',str(target.relative_to(root)),'embedded images',images,'normal materials',normals,flush=True)
            source_keys.add(key)
        except Exception as e:
            row.update(status='failed',error=str(e));print('STONE FAILED',str(rel),repr(e),flush=True)
        results.append(row)
        report.write_text(json.dumps(results,indent=2),encoding='utf8')
        gc.collect()
    count=sum(r['status']=='textured' for r in results); failures=sum(r['status']=='failed' for r in results)
    print('STONE SUMMARY candidates='+str(len(results))+' textured='+str(count)+' failures='+str(failures),flush=True)
    if not count or failures: raise RuntimeError('Review texture report: '+str(count)+' textured, '+str(failures)+' failures')
if __name__=='__main__':run()
