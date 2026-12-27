"""Build separate market costumes on the approved animation rigs. Originals are never written."""
import os, sys, math, hashlib, struct, json
from pathlib import Path
import bpy
from mathutils import Vector,Matrix
import numpy as np
folder=Path(sys.argv[sys.argv.index('--')+1]).resolve()
folder.mkdir(exist_ok=True, parents=True)
sys.path.insert(0,str(Path(__file__).resolve().parent))
sources=(
 ("Apothecary","MINDCONTROL_BARMAID_BLONDE_GLB",r"D:\3D\Barmaid_Blonde_FingerCurl.glb","1069e924f7f8b862e0c69aee24047ef693dfb0bd1373bb473fc0d47c8bbdc2e6"),
 ("Weaver","MINDCONTROL_BARMAID_DARK_GLB",r"D:\3D\Barmaid_Walk_Clean_Serve_BackTextureFix.glb","bf3ebd83c9925f366aeb13b3ed28ef2abc577a7175dd1f4f4a0ddfa4494da990"))

def close_walk_loop(data,doc):
    # Blender samples the 0.94 s source at whole frames. Its last key falls
    # short of the loop boundary, leaving a small ankle jump on every stride.
    base=28+struct.unpack_from("<I",data,12)[0]
    walk,=[a for a in doc["animations"] if a["name"]=="Walk_Fast_Loop"]
    accessors=doc["accessors"]
    other_views={accessors[s["output"]]["bufferView"] for a in doc["animations"]
                 if a is not walk for s in a["samplers"]}
    for sampler in walk["samplers"]:
        acc=accessors[sampler["output"]]
        view=doc["bufferViews"][acc["bufferView"]]
        if (acc["bufferView"] in other_views or acc["componentType"]!=5126
                or sampler.get("interpolation","LINEAR") not in ("LINEAR","STEP")):
            raise ValueError("Unexpected walk animation layout")
        size={"VEC3":12,"VEC4":16}[acc["type"]]
        first=base+view.get("byteOffset",0)+acc.get("byteOffset",0)
        last=first+(acc["count"]-1)*view.get("byteStride",size)
        data[last:last+size]=data[first:first+size]

def write(rig,body,name):
    dest=folder/("Fair_"+name+".glb")
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    body.select_set(True)
    bpy.ops.export_scene.gltf(filepath=str(dest),export_format='GLB',use_selection=True,
        export_animation_mode='NLA_TRACKS', export_frame_step=1,export_all_influences=False)
    data=bytearray(dest.read_bytes())
    doc=json.loads(data[20:20+struct.unpack_from("<I",data,12)[0]])
    assert len(doc['skins'])==1 and len(doc['meshes'])==1 and doc['images']
    assert {'Walk_Fast_Loop','Serve_Drinks'}=={a['name'] for a in doc['animations']}
    assert all('JOINTS_0' in p['attributes'] and 'WEIGHTS_0' in p['attributes'] for p in doc['meshes'][0]['primitives'])
    close_walk_loop(data,doc)
    dest.write_bytes(data)
    print("MARKET_RIG",name,len(body.data.polygons),[a['name'] for a in doc['animations']],flush=True)

def cloth_mask(body):
    # A second UV channel describes the textile and hair regions in the rest pose.
    # The sampled base and normal maps keep all fine detail when the fabric is dyed.
    me=body.data
    uv=me.uv_layers.new(name='Dye')
    v=np.empty(len(me.vertices)*3,np.float32);me.vertices.foreach_get('co',v)
    x,h,front=v.reshape((-1,3)).T
    sat=lambda a:np.clip(a,0.,1.)
    gown=sat((h-.45)*22)*sat((.849-h)*34)*sat((.206-np.abs(x))*18)
    gown*=sat((.157-np.abs(x))*90)
    hair=sat((h-.965)*28)*np.maximum.reduce([sat((h-1.107)*82),sat((.004-front)*31),sat((np.abs(x)-.047)*96)*sat((h-1.008)*32)])
    idx=np.empty(len(me.loops),np.int32);me.loops.foreach_get('vertex_index',idx)
    uv.data.foreach_set('uv',np.stack((gown,1.-hair),axis=1)[idx].astype(np.float32).ravel())
    me.uv_layers.active_index=0;me.uv_layers[0].active_render=True
    body.data.materials[0].name='Market_Dye'
    for node in body.data.materials[0].node_tree.nodes:
        if node.type=='TEX_IMAGE' and node.image and node.image.size[0]>2048:
            node.image.scale(2048,2048)
            node.image.pack()

def build(entry):
    name,key,default,digest=entry
    source=Path(os.environ.get(key,default))
    if hashlib.sha256(source.read_bytes()).hexdigest()!=digest:
        raise ValueError("Unrecognized source rig "+name)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.render.fps=30
    bpy.ops.import_scene.gltf(filepath=str(source))
    rig,=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
    body=next(o for o in bpy.context.scene.objects if o.type=='MESH' and o.find_armature())
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=body
    body.select_set(True)
    anim=rig.animation_data
    anim.action=None
    for track in list(anim.nla_tracks):
        if track.name not in ('Walk_Fast_Loop','Serve_Drinks'):
            anim.nla_tracks.remove(track)
        else:track.mute=False
    for b in rig.pose.bones:b.matrix_basis.identity()
    bpy.context.view_layer.update()
    mod=body.modifiers.new('Market mobile silhouette','DECIMATE')
    mod.ratio=min(1,36000/len(body.data.polygons))
    bpy.ops.object.modifier_move_to_index(modifier=mod.name,index=0)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    body.name=body.data.name='Fair_'+name
    cloth_mask(body)
    write(rig,body,name)
    if name=='Apothecary':
        from market_costume import costume
        from market_heads import build_head
        for role in ('Guard','Wayfarer','Magus','Ranger'):
            outfit=costume(rig,body,role)
            build_head(outfit,role)
            write(rig,outfit,role)
            bpy.data.objects.remove(outfit,do_unlink=True)
for source in sources:
    build(source)
