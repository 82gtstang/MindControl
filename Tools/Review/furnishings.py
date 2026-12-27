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
    key=e['id'];label=re.sub('[^a-zA-Z0-9_-]','-',c.stem(e['name']))[:50]+'-v2';folder=c.outroot/(label+'-'+key[:8]);folder.mkdir(parents=True,exist_ok=True)
    name='FIXED-'+label+'-'+key[:8]+'-'+str(time.time_ns())
    bpy.context.scene['RevisionOf']=key;bpy.context.scene['RevisionDescription']=desc
    for o in meshes():o['RevisionOf']=key
    bpy.ops.file.pack_all()
    bd=Path(r'D:\3D\MindControl-Blender\Fixed-Revisions\2026-12-26')/folder.name;bd.mkdir(parents=True,exist_ok=True);blend=bd/(name+'.blend')
    bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    tmp=c.staging/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_extras=True)
    h=validate(tmp);dst=folder/(name+'.glb');part=dst.with_suffix('.part');shutil.copyfile(tmp,part);assert validate(part)==h;part.replace(dst);tmp.unlink()
    return dict(source_id=key,new_id=h,status='ready',revision_status=status,description=desc,output=str(dst),blend=str(blend),request_id=e['review'].get('fixRequestId',''),related=related)

import os,struct,traceback
order=list(json.loads(Path(__file__).with_name('targets.json').read_text()))
def validate(p):
    with open(p,'rb') as f:
        magic,ver,size,n,t=struct.unpack('<4sIIII',f.read(20))
        assert magic==b'glTF' and size==p.stat().st_size
        j=json.loads(f.read(n))
    assert j['meshes'] and all('bufferView' in a for a in j.get('images',[]))
    if i<9:assert any(m.get('alphaMode')=='BLEND' for m in j['materials'])
    if i<7:assert any('Liquid' in a.get('name','') for a in j['nodes'])
    return c.sha(p)
def paint(name,rgb,rough=.45,metal=0,opacity=1):
    m=bpy.data.materials.new(name);m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    for k,v in [('Base Color',(*rgb,1)),('Metallic',metal),('Roughness',rough),('Alpha',opacity)]:bs.inputs[k].default_value=v
    if opacity<1:m.surface_render_method='BLENDED';m.use_backface_culling=True
    return m
def replace(o,m):
    o.data.materials.clear();o.data.materials.append(m)
    for f in o.data.polygons:f.material_index=0
def bottle(i):
    o=merged();lo,hi=bounds(o);span=hi-lo;center=(lo+hi)/2
    fill=lo[2]+span[2]*[.56,.49,.57,.55,.55,.55,.58][i]
    liquid=o.copy();liquid.data=o.data.copy();bpy.context.collection.objects.link(liquid);liquid.name='Liquid - separate fill'
    bm=bmesh.new();bm.from_mesh(liquid.data)
    bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00002)
    cut(bm,2,float(fill),False,True,1e-6)
    edge=[e for e in bm.edges if e.is_boundary and all(abs(v.co.z-fill)<.0001 for v in e.verts)]
    assert edge
    caps=bmesh.ops.holes_fill(bm,edges=edge,sides=0)['faces']
    assert caps
    for f in caps:f.smooth=False
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    for v in bm.verts:
        for a in (0,1):v.co[a]=center[a]+(v.co[a]-center[a])*.935
        v.co.z+=.055*(fill-v.co.z)
    bm.to_mesh(liquid.data);bm.free()
    col=[(.31,.024,.76),(.01,.62,.66),(.94,.055,.24),(.49,.64,.98),(1,.56,.016),(.012,.57,.14),(.95,.19,.01)][i]
    replace(liquid,paint('Potion liquid',col,.18))
    glass=paint('Clear flint glass',(.74,.91,1),.085,0,.16)
    o.name='Glass and stopper';idx=len(o.data.materials);o.data.materials.append(glass)
    for f in o.data.polygons:
        if f.center.z<lo[2]+span[2]*.88:f.material_index=idx
    return 'Clear glass body, original stopper and a separate inset colored liquid mesh with a level top'
def window(i):
    glass=paint('Clear glazing',(.74,.92,1),.09,0,.075)
    glass.use_backface_culling=False
    count=0
    for o in meshes():
        name=(o.name+' '+o.data.name).lower()
        if 'arched glass' in name or 'pane' in name:
            replace(o,glass);count+=1
        elif i>=9:
            k='metal' if 'iron' in name else 'wood' if 'oak' in name or 'frame' in name else 'stone'
            assign(o,k)
    assert count,'Glass missing'
    return 'Transparent glazing on both sides, retaining iron lattice, frame and sill'+(' with new honey limestone, oak and bronze materials' if i>=9 else '')
cache={}
def assign(o,k):
    if k not in cache:cache[k]=c.mat(k,key)
    if not c.uv_ready(o.data):
        uv=o.data.uv_layers.active or o.data.uv_layers.new()
        for f in o.data.polygons:
            a,b=[x for x in range(3) if x!=int(np.argmax(np.abs(f.normal)))]
            for l in f.loop_indices:
                v=o.data.vertices[o.data.loops[l].vertex_index].co
                uv.data[l].uv=(v[a],v[b])
    replace(o,cache[k])
def revise(i):
    if i<7:return bottle(i)
    if i in [7,8,12,13,21]:return window(i)
    if i in (9,10,11):
        for o in meshes():assign(o,'stone')
        return 'Warm variegated limestone with inset joint relief and surface normals'
    raise ValueError(i)

def block(name,pos,size,m,bevel=.005):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos)
    o=bpy.context.object;o.name=name;o.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bevel:
        b=o.modifiers.new('Rounded edges','BEVEL');b.width=bevel;b.segments=3
        bpy.ops.object.modifier_apply(modifier=b.name)
    o.data.materials.append(m);return o
def parts(i):
    group=list(sets)[[16,18,20].index(i)]
    base,items=sets[group];load(find_asset(base));bpy.context.view_layer.update()
    o=merged();o.name=base;lo,hi=bounds(o);w,d,h=hi-lo
    for j,item in enumerate(items):
        path=find_asset(item);assert path,item
        before=set(meshes());bpy.ops.import_scene.gltf(filepath=str(path));bpy.context.view_layer.update()
        obs=list(set(meshes())-before)
        v=np.array([tuple(a.matrix_world@Vector(p)) for a in obs for p in a.bound_box])
        l=v.min(0);r=v.max(0);mid=(l+r)/2;mid[2]=l[2]
        if i==20:
            scale=min(w*.2/(r[0]-l[0]),h*.96/(r[2]-l[2]))
            pos=(lo[0]+w*((j%5)+.5)/5,lo[1]-d*(.45+1.15*(j//5)),lo[2])
        else:
            scale=min(w*.205/(r[0]-l[0]),d*.4/(r[1]-l[1]),h*.36/(r[2]-l[2]))
            x=lo[0]+w*((j%4)+.5)/4;y=lo[1]+d*(.27+.46*(j//4))
            hit,p,_,_=o.ray_cast((x,y,hi[2]+h),(0,0,-1))
            pos=(x,y,p.z if hit else hi[2])
        root=bpy.data.objects.new(item,None);bpy.context.collection.objects.link(root);root.location=pos
        for a in obs:
            world=a.matrix_world.copy();a.parent=root;a.matrix_local=Matrix.Scale(float(scale),4)@Matrix.Translation(Vector(-mid))@world
            a.name=item+' mesh'
        related.append(dict(name=item,id=c.sha(path)))
    return 'Empty Hunyuan fixture with individually selectable prop groups: '+', '.join(items)
def books():
    o=merged();lo,hi=bounds(o);w,d,h=hi-lo
    gold=paint('Gilt tooling',(.83,.46,.1),.32,.8)
    leather=[paint('Leather',rgb) for rgb in [(.19,.022,.012),(.012,.075,.08),(.11,.037,.018),(.055,.021,.095),(.05,.107,.036)]]
    for row,(z1,z2) in enumerate([(.08,.25),(.31,.46),(.53,.68),(.75,.92)]):
        for j in range(8):
            x=lo[0]+w*(.118+j*.062);z=lo[2]+z1*h;bh=(z2-z1)*h*(.8+.05*((row+j*3)%5));bw=.059*w
            hits=[o.ray_cast((x,lo[1]-d,z+bh*t),(0,1,0)) for t in [.1,.4,.7,.9]]
            y=min([p.y for hit,p,_,_ in hits if hit]+[hi[1]])-.012
            if y>lo[1]+.68*d:continue
            block('Bound spine',(x,y+.022,z+bh/2),(bw,.085,bh),leather[(j+row*3)%5],.011)
            for t in [.14,.81,.89]:block('Raised gold rib',(x,y-.022,z+t*bh),(bw*.87,.008,.006),gold,.002)
            block('Spine cartouche',(x,y-.022,z+.62*bh),(bw*.61,.007,bh*.16),gold,.002)
    return 'Added raised leather spines, gold ribs and title panels on four shelves'
def scenery(i):
    if i in (16,18,20):return parts(i)
    if i==17:return books()
    if i in (14,15):
        desc=mirror_wall(key)
        o=meshes()[0];lo,hi=bounds(o)
        if i==14:
            bm=bmesh.new();bm.from_mesh(o.data)
            rim=[v for v in bm.verts if any(min(v.co[a]-lo[a],hi[a]-v.co[a])<.035 for a in (0,2))]
            for _ in range(3):bmesh.ops.smooth_vert(bm,verts=rim,factor=.5,use_axis_x=True,use_axis_y=True,use_axis_z=True)
            bm.to_mesh(o.data);bm.free()
        return desc
    if i==19:
        desc=repair_arch(key)
        o=meshes()[0];bm=bmesh.new();bm.from_mesh(o.data)
        unseen=set(bm.verts);junk=[]
        while unseen:
            part=[unseen.pop()]
            for v in part:
                for edge in v.link_edges:
                    u=edge.other_vert(v)
                    if u in unseen:part.append(u);unseen.remove(u)
            if len(part)<75:junk.extend(part)
        bmesh.ops.delete(bm,geom=junk,context='VERTS');bm.to_mesh(o.data);bm.free()
        return desc+'; removed loose fragments'
    return revise(i)

rows=[]
for e in c.notes:
    key=e['id'];i=order.index(key[:12])
    if not int(os.environ['EDIT_MIN'])<=i<=int(os.environ['EDIT_MAX']):continue
    try:
        print('STARTING',i,flush=True);cache.clear();related=[]
        src=c.archive/(key+'.glb');assert c.sha(src)==key
        load(src);bpy.context.view_layer.update()
        desc=scenery(i)
        row=export(e,desc,'Fixed',related);rows.append(row)
        print('EXPORTED',i,row['new_id'][:10],flush=True)
    except Exception as exc:
        print('FAILED',i,str(exc),flush=True);traceback.print_exc()
    c.report.write_text(json.dumps(rows));gc.collect()
c.report.write_text(json.dumps(rows))
