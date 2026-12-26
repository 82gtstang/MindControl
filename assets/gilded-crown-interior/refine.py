"""Import a Hunyuan textured asset, preserve embedded material detail, export Blender and GLB."""
import bpy,sys,json,struct,math
from pathlib import Path
from mathutils import Vector,Matrix
source,blend,target,name,size,axis=sys.argv[sys.argv.index('--')+1:]
source,blend,target=map(Path,(source,blend,target));size=float(size)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)]
if not meshes:raise RuntimeError('No Hunyuan geometry')
points=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
lo=Vector(tuple(min(v[i] for v in points) for i in range(3)));hi=Vector(tuple(max(v[i] for v in points) for i in range(3)))
span=hi-lo;factor=size/(span.z if axis=='z' else max(span))
center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
xform=Matrix.Scale(factor,4)@Matrix.Translation(-center)
for ob in bpy.context.scene.objects:
    if ob.parent is None:ob.matrix_world=xform@ob.matrix_world
for o in meshes:
    o.name=name+' / '+o.name
    o.data.validate(clean_customdata=False)
bpy.context.scene['Hunyuan source GLB']=str(source)
bpy.context.scene['Asset name']=name
bpy.context.scene['Review only']=True
bpy.context.scene['Scale target metres']=size
bpy.ops.file.pack_all()
blend.parent.mkdir(parents=True,exist_ok=True);target.parent.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
temp=blend.with_name(blend.stem+'.partial.blend');bpy.ops.wm.save_as_mainfile(filepath=str(temp));temp.replace(blend)
temp=target.with_name(target.stem+'.partial.glb')
bpy.ops.export_scene.gltf(filepath=str(temp),export_format='GLB',export_image_format='AUTO',export_apply=False)
with temp.open('rb') as f:
    hdr=f.read(20);assert hdr[:4]==b'glTF' and struct.unpack_from('<I',hdr,8)[0]==temp.stat().st_size
    n,k=struct.unpack_from('<II',hdr,12);assert k==0x4e4f534a
    j=json.loads(f.read(n))
assert any('TEXCOORD_0' in p.get('attributes',{}) for m in j.get('meshes',[]) for p in m.get('primitives',[]))
assert any(m.get('pbrMetallicRoughness',{}).get('baseColorTexture') for m in j.get('materials',[]))
assert all('bufferView' in x or x.get('uri','').startswith('data:') for x in j.get('images',[]))
temp.replace(target)
print('PUB BLENDER READY',name,'faces',sum(len(o.data.polygons) for o in meshes),'embedded textures',len(j.get('images',[])),flush=True)
