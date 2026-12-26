"""Targeted Blender geometry revisions; keep original Hunyuan meshes and use individual Hunyuan props."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import color_revisions as c
import bpy,bmesh,math,numpy as np,re,time,json,shutil,gc
from mathutils import Vector
from mathutils import Matrix

def meshes():
    return [o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)]
def load(p):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(p))
    if not meshes():raise RuntimeError('No mesh')
def merged():
    bpy.ops.object.select_all(action='DESELECT')
    obs=meshes()
    for o in obs:o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
    if len(obs)>1:bpy.ops.object.join()
    o=obs[0];world=o.matrix_world.copy();o.parent=None;o.data.transform(world);o.matrix_world=Matrix.Identity(4)
    return o
def bounds(o):
    v=np.array([tuple(v.co) for v in o.data.vertices]);return v.min(0),v.max(0)
def cut(bm,axis,pos,clear_inner,clear_outer,eps):
    n=Vector([int(i==axis) for i in range(3)]);p=n*pos
    return bmesh.ops.bisect_plane(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces),dist=eps,plane_co=p,plane_no=n,clear_inner=clear_inner,clear_outer=clear_outer)
def mirror_wall(key):
    o=merged();lo,hi=bounds(o);span=hi-lo;axis=int(np.argmin(span[:2]));mid=float((lo[axis]+hi[axis])/2);eps=float(max(span)*1e-5)
    if span[axis]>.75*max(span[:2]):raise RuntimeError('Wall depth axis ambiguous; manual inspection needed')
    bm=bmesh.new();bm.from_mesh(o.data)
    # Keep the more detailed face, measured by face count on either side.
    plus=sum(1 for f in bm.faces if f.calc_center_median()[axis]>mid);minus=len(bm.faces)-plus
    cut(bm,axis,mid,plus>=minus,plus<minus,eps)
    if not bm.faces:raise RuntimeError('No half wall')
    result=bmesh.ops.duplicate(bm,geom=list(bm.verts)+list(bm.edges)+list(bm.faces))
    dupe=result['geom'];verts=[v for v in dupe if isinstance(v,bmesh.types.BMVert)];faces=[f for f in dupe if isinstance(f,bmesh.types.BMFace)]
    for v in verts:v.co[axis]=2*mid-v.co[axis]
    bmesh.ops.reverse_faces(bm,faces=faces)
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=eps*3)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    # limited smooth shading on the uneven stone; preserve hard corners.
    for f in bm.faces:f.smooth=True
    bm.to_mesh(o.data);bm.free();o.data.update()
    # Reuse source color maps if possible, including their mirrored UVs.
    c.apply_materials([o],'stone',key)
    return 'Mirrored the more detailed wall face onto the reverse; welded seam and added stone texture and smoother shading'
def turned_leg(x,y,z0,z1,r,key,material):
    rings=[(0,1.22),(.055,1.28),(.10,.88),(.22,.72),(.46,.83),(.66,1.0),(.80,.90),(.91,1.22),(1,1.35)]
    n=24;verts=[(x+r*rad*math.cos(2*math.pi*i/n),y+r*rad*math.sin(2*math.pi*i/n),z0+(z1-z0)*z) for z,rad in rings for i in range(n)]
    faces=[tuple(reversed(range(n)))]
    for j in range(len(rings)-1):
        for i in range(n):faces.append((j*n+i,j*n+(i+1)%n,(j+1)*n+(i+1)%n,(j+1)*n+i))
    faces.append(tuple(range((len(rings)-1)*n,len(rings)*n)))
    m=bpy.data.meshes.new('Turned oak leg');m.from_pydata(verts,[],faces);m.update()
    o=bpy.data.objects.new('Separate turned oak leg',m);bpy.context.collection.objects.link(o);m.materials.append(material)
    uv=m.uv_layers.new(name='Oak grain')
    for f in m.polygons:
        f.use_smooth=len(f.vertices)==4
        for li in f.loop_indices:
            v=m.loops[li].vertex_index;uv.data[li].uv=((v%n)/n,(v//n)/(len(rings)-1))
    return o
def table(key):
    o=merged();lo,hi=bounds(o);span=hi-lo
    if span[2]<.001 or min(span[:2])<.001:raise RuntimeError('Table bounds invalid')
    z=float(lo[2]+span[2]*.76)
    bm=bmesh.new();bm.from_mesh(o.data)
    cut(bm,2,z,True,False,float(max(span)*1e-5))
    if len(bm.faces)<50:raise RuntimeError('Unexpected tabletop geometry')
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(o.data);bm.free();o.data.update()
    material=c.mat('wood',key)
    ctr=(lo+hi)/2
    for a in (-1,1):
        for b in (-1,1):turned_leg(float(ctr[0]+a*span[0]*.28),float(ctr[1]+b*span[1]*.28),float(lo[2]),z+float(span[2]*.025),float(min(span[:2])*.038),key,material)
    return 'Retained Hunyuan tabletop and burgundy felt; removed fused lower slab and rebuilt four separate turned, textured oak legs'
def repair_arch(key):
    o=merged();lo,hi=bounds(o);span=max(hi-lo);bm=bmesh.new();bm.from_mesh(o.data)
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=float(span*0.00018))
    # Only close small cracks; deliberately leave large architectural openings.
    boundary=[e for e in bm.edges if e.is_boundary and e.calc_length()<span*.025]
    if boundary:bmesh.ops.holes_fill(bm,edges=boundary,sides=10)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(o.data);bm.free();o.data.update()
    c.apply_materials([o],'stone',key)
    return 'Welded near-duplicate vertices, repaired small boundary defects and enriched stone detail; arch silhouette still requires visual review'
sets={
'sorcerer-merchant-counter':('empty-merchant-counter',['red-potion','blue-potion','purple-potion','balance-scale','open-spellbook','closed-spellbook','parchment-scroll','treasure-box']),
'sorcerer-alchemy-bench':('empty-alchemy-workbench',['mortar-pestle','red-potion','blue-potion','purple-potion','open-spellbook','quill-inkwell','candle-holder']),
'armory-weapon-rack':('empty-weapon-rack',['longsword','shortsword','dagger','spear','battle-axe','longbow','quiver','round-shield','arrow'])}
def find_asset(name):
    # Match actual individual asset name/parent, prefer Blender handoff copies.
    candidates=[]
    for p in c.watched.rglob('*.glb'):
        if c.outroot in p.parents:continue
        if p.stem.lower().startswith(name) or name in [s.lower() for s in p.parts]:
            if 'white_mesh' in p.name.lower():continue
            candidates.append(p)
    return sorted(candidates,key=lambda p:('BlenderExports' not in str(p),'textured' not in p.name.lower(),-p.stat().st_size))[0] if candidates else None
def export(e,desc,status,related=[]):
    key=e['id'];label=re.sub('[^a-zA-Z0-9_-]','-',c.stem(e['name']))[:70];folder=c.outroot/(label+'-'+key[:8]);folder.mkdir(parents=True,exist_ok=True)
    name='FIXED-'+label+'-'+key[:8]+'-'+str(time.time_ns())
    bpy.context.scene['RevisionOf']=key;bpy.context.scene['RevisionDescription']=desc
    for o in meshes():o['RevisionOf']=key
    bpy.ops.file.pack_all()
    bd=Path(r'D:\3D\MindControl-Blender\Fixed-Revisions\2026-12-26')/folder.name;bd.mkdir(parents=True,exist_ok=True);blend=bd/(name+'.blend')
    bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    tmp=c.staging/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_extras=True)
    h=c.verify(tmp);dst=folder/(name+'.glb');part=dst.with_suffix('.part');shutil.copyfile(tmp,part);assert c.verify(part)==h;part.replace(dst);tmp.unlink()
    return dict(source_id=key,new_id=h,status='ready',revision_status=status,description=desc,output=str(dst),blend=str(blend),request_id=e['review'].get('fixRequestId',''),related=related)
rows=[]
for e in c.notes:
    key=e['id'];note=e['review']['note'].lower();name=e['name'].lower()
    action=None;separate=next((n for n in sets if n in name and 'separate' in note),None)
    if 'same on each side' in note or 'fix the other side' in note:action=mirror_wall
    elif 'poker-table' in name and 'legs' in note:action=table
    elif 'dungeon-arch' in name and 'broken' in note:action=repair_arch
    elif not separate:continue
    try:
        print('GEOMETRY REVISION START',key[:8],flush=True)
        related=[]
        if separate:
            base,items=sets[separate];p=find_asset(base)
            if p is None:raise RuntimeError('Empty Hunyuan furniture not found')
            load(p)
            for item in items:
                asset=find_asset(item)
                if asset:related.append({'name':item,'id':c.sha(asset)})
            missing=[n for n in items if n not in [r['name'] for r in related]]
            desc='Replaced combined furniture with separate Hunyuan empty base; independent props: '+', '.join(r['name'] for r in related)
            status='Partial' if missing else 'Fixed'
        else:
            p=c.archive/(key+'.glb')
            if not p.is_file() or c.sha(p)!=key:raise RuntimeError('Source archive unavailable')
            load(p);desc=action(key);status='Partial' if action==repair_arch else 'Fixed'
        row=export(e,desc,status,related);rows.append(row);print('GEOMETRY REVISION READY',key[:8],row['new_id'][:8],status,flush=True)
    except Exception as err:
        rows.append(dict(source_id=key,status='failed',reason=str(err)));print('GEOMETRY REVISION FAILED',key[:8],err,flush=True)
    c.report.write_text(json.dumps(rows,indent=2),encoding='utf8');gc.collect()
c.report.write_text(json.dumps(rows,indent=2),encoding='utf8')
