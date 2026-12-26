"""Refine one Hunyuan bottle; retain original UVs and color texture."""
import bpy, sys, json, struct, os, hashlib, math
from pathlib import Path
from mathutils import Vector, Matrix
source, blend, target, design, height = sys.argv[sys.argv.index('--')+1:]
source,blend,target=map(Path,(source,blend,target));height=float(height)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)>0]
if not meshes:raise RuntimeError('No bottle mesh')
points=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
lo=Vector(tuple(min(v[i] for v in points) for i in range(3)))
hi=Vector(tuple(max(v[i] for v in points) for i in range(3)))
if hi.z-lo.z<1e-5:raise ValueError('Flat model')
# Preserve source geometry, standardize size and ground origin for Unreal.
center=Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z))
scale=height/(hi.z-lo.z)
transform=Matrix.Scale(scale,4)@Matrix.Translation(-center)
for ob in list(bpy.context.scene.objects):
    if ob.parent is None:ob.matrix_world=transform@ob.matrix_world
bpy.context.view_layer.update()
materials=set(m for ob in meshes for m in ob.data.materials if m)
def style(mat,cap=False):
    if not mat.use_nodes:return
    bs=next((n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
    if not bs:return
    sockets=bs.inputs
    name=mat.name.lower()
    def value(name,n):
        sock=sockets.get(name)
        if sock is not None:
            # Preserve albedo and normal texture, replace roughness/metallic for controlled game appearance.
            for link in list(sock.links):mat.node_tree.links.remove(link)
            sock.default_value=n
    if cap and design=='turquoise-frost':
        value('Roughness',.36);value('Metallic',.72);value('Coat Weight',.12)
    elif cap or any(x in name for x in ('cork','wood','stopper','leather')):
        value('Roughness',.68);value('Metallic',0.0);value('Coat Weight',.05)
    elif any(x in name for x in ('brass','bronze','gold','silver','metal')):
        value('Roughness',.35);value('Metallic',.7);value('Coat Weight',.15)
    else:
        value('Roughness',.25);value('Metallic',0.0);value('Coat Weight',.32);value('Coat Roughness',.16);value('IOR',1.45)
        # Hunyuan meshes are usually solid. No fake see-through transmission on solid geometry.
for m in materials:style(m)
# On a single textured mesh, use a copy of the source material for the stopper.
# Keep its original color map and UVs; identify the top using source geometry, not color.
if len(materials)==1:
    base=next(iter(materials));cap=base.copy();cap.name=design+' Stopper finish';style(cap,True)
    used=0
    for ob in meshes:
        cutoff=height*.88
        candidates=[p for p in ob.data.polygons if (ob.matrix_world@p.center).z>cutoff]
        if candidates and len(candidates)<len(ob.data.polygons)*.35:
            ob.data.materials.append(cap); idx=len(ob.data.materials)-1
            for p in candidates:p.material_index=idx
            used+=len(candidates)
    if not used:bpy.data.materials.remove(cap)
for ob in meshes:
    ob.name=design+' · '+ob.name
    ob.data.validate(clean_customdata=False)
bpy.context.scene['Source']='Hunyuan3D image-to-3D, Blender material refinement'
bpy.context.scene['Design']=design
bpy.context.scene['Bottle height metres']=height
bpy.ops.file.pack_all()
blend.parent.mkdir(parents=True,exist_ok=True);target.parent.mkdir(parents=True,exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
tmpblend=blend.with_name(blend.stem+'.partial.blend')
bpy.ops.wm.save_as_mainfile(filepath=str(tmpblend))
tmpblend.replace(blend)
tmp=target.with_name(target.stem+'.partial.glb')
bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_apply=False)
with tmp.open('rb') as f:
    hdr=f.read(20);assert hdr[:4]==b'glTF' and struct.unpack_from('<I',hdr,8)[0]==tmp.stat().st_size
    size,kind=struct.unpack_from('<II',hdr,12);assert kind==0x4e4f534a
    doc=json.loads(f.read(size))
assert any('TEXCOORD_0' in p['attributes'] for m in doc.get('meshes',[]) for p in m['primitives'])
assert any(m.get('pbrMetallicRoughness',{}).get('baseColorTexture') for m in doc.get('materials',[]))
assert all('bufferView' in im or im.get('uri','').startswith('data:') for im in doc.get('images',[]))
assert any(len(m.get('primitives',[])) for m in doc.get('meshes',[]))
tmp.replace(target)
print('BLENDER POTION READY',design,'geometry',sum(len(o.data.polygons) for o in meshes),'embedded images',len(doc.get('images',[])),flush=True)
