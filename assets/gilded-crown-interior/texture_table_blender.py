"""Finish the existing Hunyuan poker-table geometry with embedded Blender PBR textures."""
import bpy, numpy as np, json, hashlib, struct, shutil, time, sys
from mathutils import Vector, Matrix
from pathlib import Path

root=Path(r'D:\3D\MindControl-Hunyuan-Pub\2026-12-26\split-textured-pilot')
gallery=Path(r'D:\3D\MindControl-Exterior\GildedCrownInterior-2026-12-26\burgundy-poker-table')
blends=Path(r'D:\3D\MindControl-Blender\GildedCrownInterior-2026-12-26\burgundy-poker-table')
candidates=[p for p in root.glob('*/geometry.glb') if p.is_file()]
if len(candidates)!=1:raise RuntimeError('Expected exactly one saved poker-table Hunyuan geometry')
source=candidates[0]
def sha(p):
    with p.open('rb') as f:
        h=hashlib.sha256()
        for b in iter(lambda:f.read(1048576),b''):h.update(b)
    return h.hexdigest()
def verify(p, textured=False):
    with p.open('rb') as f:
        h=f.read(20);assert h[:4]==b'glTF' and struct.unpack_from('<I',h,8)[0]==p.stat().st_size
        n,k=struct.unpack_from('<II',h,12);assert k==0x4e4f534a
        d=json.loads(f.read(n))
    assert d.get('meshes')
    if textured:
        mats=d.get('materials',[])
        assert len(mats)>=2
        for m in mats:
            tex=m.get('pbrMetallicRoughness',{}).get('baseColorTexture')
            assert tex is not None,'Color texture missing'
            im=d['images'][d['textures'][tex['index']]['source']]
            assert 'bufferView' in im and d['bufferViews'][im['bufferView']]['byteLength']>0
        assert all('TEXCOORD_0' in p['attributes'] for m in d['meshes'] for p in m['primitives'])
    return sha(p)
verify(source)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)]
if not meshes:raise RuntimeError('No Hunyuan table geometry')
world=np.concatenate([np.array([tuple(o.matrix_world@v.co) for v in o.data.vertices],dtype=np.float32) for o in meshes])
lo,hi=world.min(axis=0),world.max(axis=0);span=hi-lo
assert span[2]>0 and span[0]>0 and span[1]>0
# Fit the table top's horizontal principal axes so the decorated oval follows the actual mesh.
upper=world[world[:,2]>lo[2]+.76*span[2],:2]
if len(upper)<20:raise RuntimeError('Could not identify table top')
_,basis=np.linalg.eigh(np.cov(upper.T));basis=basis[:,::-1]
p=upper@basis;mn,mx=np.percentile(p,[.1,99.9],axis=0)
center=(mn+mx)/2;half=(mx-mn)/2
if min(half)<.00001:raise RuntimeError('Invalid tabletop footprint')
print('HUNYUAN TABLE BOUNDS',span.tolist(),'top axes',half.tolist(),flush=True)
size=1024
rng=np.random.default_rng(926)
y,x=np.mgrid[0:size,0:size].astype(np.float32)/(size-1)
def value_noise(n):
    grid=rng.random((n,n),dtype=np.float32)-.5
    xx=x*n;yy=y*n
    ix=xx.astype(int)%n;iy=yy.astype(int)%n
    tx=xx-np.floor(xx);ty=yy-np.floor(yy)
    tx=tx*tx*(3-2*tx);ty=ty*ty*(3-2*ty)
    return (grid[iy,ix]*(1-tx)+grid[iy,(ix+1)%n]*tx)*(1-ty)+(grid[(iy+1)%n,ix]*(1-tx)+grid[(iy+1)%n,(ix+1)%n]*tx)*ty
def rgb(base,shade):
    return np.clip(np.asarray(base,dtype=np.float32)[None,None,:]*shade[:,:,None],0,1)
def image(name,data,noncolor=False):
    a=np.empty((size,size,4),dtype=np.float32);a[:,:,:3]=np.clip(data,0,1);a[:,:,3]=1
    im=bpy.data.images.new(name,width=size,height=size,alpha=True,float_buffer=False)
    im.colorspace_settings.name='Non-Color' if noncolor else 'sRGB'
    im.pixels.foreach_set(a.ravel());im.update();im.pack()
    return im
def normal_image(name,height,strength):
    dx=(np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))*strength
    dy=(np.roll(height,-1,axis=0)-np.roll(height,1,axis=0))*strength
    l=np.sqrt(1+dx*dx+dy*dy)
    return image(name,np.stack((.5-.5*dx/l,.5-.5*dy/l,.5+.5/l),axis=-1),True)
low=value_noise(7);mid=value_noise(43);fine=value_noise(190);micro=rng.random((size,size),dtype=np.float32)-.5
grain=np.sin(2*np.pi*(y*42+low*3+mid*.12))*.10+np.sin(2*np.pi*(y*118+low*5))*.04
wood_h=grain+mid*.08+fine*.035
wood=rgb([.30,.135,.055],1+grain*1.4+low*.56+mid*.26+fine*.09)
wood_image=image('Weathered carved oak - albedo',wood)
wood_n=normal_image('Carved oak fine grain normal',wood_h,3.0)
u=(x-.5)*2;v=(y-.5)*2;r=np.sqrt(u*u+v*v);angle=np.arctan2(v,u)
# Deep burgundy woven felt, decorated with a gold oval filigree band and wood perimeter.
cloth_h=mid*.08+fine*.07+micro*.035
felt=rgb([.36,.055,.075],1+low*.40+mid*.22+fine*.20+micro*.10)
ringwood=rgb([.37,.18,.075],1+np.sin(r*113+low*4)*.14+mid*.3+fine*.09)
mix=np.clip((r-.86)/.025,0,1)[:,:,None]
top=felt*(1-mix)+ringwood*mix
thin=(np.abs(r-.735)<.0045)|(np.abs(r-.772)<.0045)
ornament=(np.abs(r-(.753+.009*np.sin(angle*58)))<.0045)|(np.abs(r-(.753-.009*np.sin(angle*58)))<.003)
rim=(np.abs(r-.906)<.004)|(np.abs(r-.973)<.003)
gold=(thin|ornament|rim)&(r<1.04)
top[gold]=rgb([.73,.46,.12],1+mid*.18+fine*.12)[gold]
top_image=image('Burgundy woven felt and antique gold inlay - albedo',top)
top_n=normal_image('Felt weave and inlay normal',cloth_h*(1-mix[:,:,0])+wood_h*mix[:,:,0],2.4)
def material(name,im,norm,roughness):
    m=bpy.data.materials.new(name);m.use_nodes=True
    nodes=m.node_tree.nodes;links=m.node_tree.links
    bs=next(n for n in nodes if n.type=='BSDF_PRINCIPLED');bs.inputs['Roughness'].default_value=roughness
    a=nodes.new('ShaderNodeTexImage');a.image=im;a.extension='REPEAT'
    links.new(a.outputs['Color'],bs.inputs['Base Color'])
    t=nodes.new('ShaderNodeTexImage');t.image=norm;t.extension='REPEAT'
    n=nodes.new('ShaderNodeNormalMap');n.inputs['Strength'].default_value=.65
    links.new(t.outputs['Color'],n.inputs['Color']);links.new(n.outputs['Normal'],bs.inputs['Normal'])
    return m
woodmat=material('Gilded Crown | aged oak',wood_image,wood_n,.58)
topmat=material('Gilded Crown | embroidered burgundy felt',top_image,top_n,.83)
count_top=count_wood=0
for o in meshes:
    m=o.data
    w=np.array([tuple(o.matrix_world@v.co) for v in m.vertices],dtype=np.float32)
    m.materials.clear();m.materials.append(woodmat);m.materials.append(topmat)
    uv=m.uv_layers.active or m.uv_layers.new(name='MC embedded texture UV')
    normal_matrix=o.matrix_world.to_3x3().inverted_safe().transposed()
    for poly in m.polygons:
        n=normal_matrix@poly.normal;n.normalize()
        ids=list(poly.vertices);coords=w[ids];c=coords.mean(axis=0)
        radial=np.linalg.norm((c[:2]@basis-center)/half)
        # Horizontal top, including its modeled lip; exclude upright apron and all legs.
        is_top=c[2]>lo[2]+.82*span[2] and n.z>.52 and radial<1.1
        poly.material_index=1 if is_top else 0
        if is_top:count_top+=1
        else:count_wood+=1
        for li in poly.loop_indices:
            v=w[m.loops[li].vertex_index]
            if is_top:
                q=(v[:2]@basis-center)/half
                uv.data[li].uv=(float(.5+.5*q[0]),float(.5+.5*q[1]))
            else:
                # Project side grain along the dominant face axis; repeat across carved timber.
                a=np.argmax(np.abs(n))
                axes=((1,2),(0,2),(0,1))[int(a)]
                p=(v-lo)/max(float(span.max()),.001)
                uv.data[li].uv=(float(p[axes[0]]*2.5),float(p[axes[1]]*3.5))
    m.update()
if count_top<50 or count_wood<50:raise RuntimeError('Material segmentation did not find usable felt and wood')
print('TEXTURE MATERIAL SEGMENTATION',count_top,'felt/top polygons;',count_wood,'wood polygons',flush=True)
center3=Vector(((lo[0]+hi[0])/2,(lo[1]+hi[1])/2,lo[2]))
xf=Matrix.Scale(.8/float(span[2]),4)@Matrix.Translation(-center3)
for ob in bpy.context.scene.objects:
    if ob.parent is None:ob.matrix_world=xf@ob.matrix_world
scene=bpy.context.scene
scene['Source']='Hunyuan3D generated geometry; Blender authored embedded wood/felt/gold albedo and normal maps'
scene['Source geometry SHA256']=sha(source)
scene['Review only']=True
bpy.ops.file.pack_all()
gallery.mkdir(parents=True,exist_ok=True);blends.mkdir(parents=True,exist_ok=True)
stem='burgundy-poker-table-hunyuan-blender-textured-'+str(time.time_ns())
blend=blends/(stem+'.blend')
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(blend))
staging=root/(stem+'-staging.glb')
bpy.ops.export_scene.gltf(filepath=str(staging),export_format='GLB',export_image_format='AUTO',export_apply=False)
digest=verify(staging,True)
target=gallery/(stem+'.glb')
part=target.with_suffix('.part');shutil.copyfile(staging,part)
assert verify(part,True)==digest
part.replace(target);staging.unlink()
row={'name':'burgundy-poker-table','status':'ready','glb_sha256':digest,'source_sha256':sha(source),'output':str(target),'blend':str(blend),'pipeline':'Hunyuan3D shape; Blender textured finish (not Hunyuan paint)','top_polygons':count_top,'wood_polygons':count_wood}
target.with_suffix('.json').write_text(json.dumps(row,indent=2),encoding='utf8')
(root/'blender-textured-summary.json').write_text(json.dumps(row,indent=2),encoding='utf8')
print('FINISHED TEXTURED GLB PUBLISHED',digest,flush=True)
