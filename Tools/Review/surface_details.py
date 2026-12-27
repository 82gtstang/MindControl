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

def block(name,pos,size,m,bevel=.005):
    bpy.ops.mesh.primitive_cube_add(size=1,location=pos)
    o=bpy.context.object;o.name=name;o.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bevel:
        b=o.modifiers.new('Rounded edges','BEVEL');b.width=bevel;b.segments=3
        bpy.ops.object.modifier_apply(modifier=b.name)
    o.data.materials.append(m);return o

def shader(label,col,metal=0,rough=.6):
    m=paint(label,col,rough,metal);n=m.node_tree.nodes
    y,x=np.mgrid[0:512,0:512].astype('f');rng=np.random.default_rng(124)
    g=rng.normal(0,.035,x.shape)+.038*np.sin(x*.31+y*.078)+.027*np.cos(y*.55)
    if 'oak' in label:g+=.13*np.sin(x*.23+np.sin(y*.033)*1.5+np.cos(x*.035))
    if 'velvet' in label:g+=.05*np.cos(x*2.5)*np.sin(y*2.1)
    t=n.new('ShaderNodeTexImage');t.image=c.rgba_image(label,(1+g[:,:,None])*np.array(col))
    m.node_tree.links.new(t.outputs[0],n.get('Principled BSDF').inputs['Base Color'])
    return m
def zone(o,i):
    m=o.data;v=np.empty(len(m.vertices)*3,'f');m.vertices.foreach_get('co',v)
    v=v.reshape(-1,3);v=(v-v.min(0))/np.maximum(np.ptp(v,axis=0),.000001)
    n=len(m.polygons);p=np.empty(n*3,'f');m.polygons.foreach_get('center',p)
    lo,hi=bounds(o);p=(p.reshape(-1,3)-lo)/(hi-lo)
    x,y,z=p.T
    ix=np.empty(len(m.loops),'i');m.loops.foreach_get('vertex_index',ix)
    uv=m.uv_layers.active or m.uv_layers.new()
    count=np.empty(n,'i');m.polygons.foreach_get('loop_total',count)
    norms=np.empty(n*3,'f');m.polygons.foreach_get('normal',norms)
    a=np.repeat(np.argmax(abs(norms.reshape(-1,3)),axis=1),count)
    u=v[ix,np.where(a==0,1,0)];t=v[ix,np.where(a==2,1,2)]
    uv.data.foreach_set('uv',np.column_stack((u,t)).astype('f').ravel())
    ids=np.zeros(n,'i')
    if i==27:
        mats=[shader('Aged brass',(.36,.16,.046),.74,.33),c.mat('glow',key),shader('Burnished ribs',(.09,.048,.025),.69)]
        ids[(x>.29)&(z>.175)&(z<.515)]=1
        ids[(x<.29)|(z<.15)]=2
        ids[(abs(x-.64)<.015)&(z<.52)]=0
    elif i in [28,34]:
        mats=[shader('Seasoned oak',(.34,.125,.036)),shader('Iron hoops',(.085,.059,.044),.77,.32),shader('Pale oak trim',(.53,.29,.116))]
        for left,right,h in [(0,.29,.46),(.29,.62,.75),(.62,1,1)]:
            mask=(x>=left)&(x<=right)
            for t in [.1,.27,.73,.9]:ids[mask&(abs(z/h-t)<.028)]=1
            ids[mask&(z/h>.955)]=2
        ids[(x<.29)&((abs(x/.29-z/.46)<.09)|(abs(x/.29+z/.46-1)<.09))]=2
    elif i==36:
        mats=[shader('Fired clay',(.53,.133,.053)),shader('Deep foliage',(.047,.23,.033)),shader('New leaves',(.155,.41,.046)),shader('Ochre slip',(.92,.48,.11))]
        h=np.where(x<.46,.405,.545);ids[z>h]=1
        ids[(z>h)&(np.sin(x*28+y*15+z*14)>.18)]=2
        ids[(abs(z/h-.82)<.029)|(abs(z/h-.16)<.018)]=3
    elif i==37:
        mats=[shader('Crimson velvet',(.32,.009,.024)),shader('Gold embroidery',(.94,.49,.066),.44),shader('Dark oak',(.14,.05,.021))]
        ids[z>.904]=2;ids[(z>.91)&((x<.14)|(x>.86))]=1
        ids[(z<.9)&((abs(abs(x-.5)-.311)<.013)|(abs(z-.73*abs(x-.5)-.055)<.014)|(abs(z-.846)<.009))]=1
        r=np.hypot(x-.5,(z-.51)*1.4);angle=np.arctan2((z-.51)*1.4,x-.5)
        ids[(r<.128+.07*np.cos(8*angle))|(abs(r-.217)<.009)]=1
    else:
        mats=[c.mat('stone',key),shader('Carved oak',(.22,.074,.018)),shader('Blue glazing',(.054,.23,.34),.14,.18)]
        a=abs(x-.5);mask=(z>.23)&(z<.65+.16*np.sqrt(np.maximum(0,1-(a/.31)**2)))&(a<.31)&(y<.42)
        ids[mask]=1;ids[mask&(a>.027)&(a<.27)&(z>.276)&(z<.612+.15*np.sqrt(np.maximum(0,1-(a/.27)**2)))&(abs(z-.435)>.016)&(abs(z-.61)>.016)]=2
    m.materials.clear()
    for mat in mats:m.materials.append(mat)
    m.polygons.foreach_set('material_index',ids);m.update()
def material(name,color,rough=.65,metal=0,emission=0):
    m=bpy.data.materials.new(name);m.use_nodes=True;b=m.node_tree.nodes.get('Principled BSDF')
    b.inputs['Base Color'].default_value=(*color,1);b.inputs['Roughness'].default_value=rough;b.inputs['Metallic'].default_value=metal
    if emission:b.inputs['Emission Color'].default_value=(*color,1);b.inputs['Emission Strength'].default_value=emission
    return m
def cylinder(name,loc,r,h,mat,vertices=32):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices,radius=r,depth=h,location=loc)
    o=bpy.context.object;o.name=name;o.data.materials.append(mat)
    bevel=o.modifiers.new('Soft rim','BEVEL');bevel.width=min(r*.16,h*.17);bevel.segments=3
    bpy.ops.object.modifier_apply(modifier=bevel.name)
    for p in o.data.polygons:p.use_smooth=len(p.vertices)==4
    return o
def sphere(name,loc,scale,mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=20,ring_count=12,location=loc)
    o=bpy.context.object;o.name=name;o.scale=scale;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(mat)
    for p in o.data.polygons:p.use_smooth=True
    return o

def enrich(o):
    m=o.data
    old=c.get_texture(m.materials[0]) if m.materials else None
    if old is None:
        c.apply_materials([o],'wood' if i in (26,32) else 'stone',key);return
    lum=old.mean(2);blur=sum(np.roll(lum,t,a) for a in [0,1] for t in [-2,-1,1,2])/8
    rgb=old*1.08+(lum-blur)[:,:,None]*.54
    dx,dy=[(np.roll(lum,-1,a)-np.roll(lum,1,a))*.95 for a in (1,0)]
    d=np.sqrt(1+dx*dx+dy*dy);nm=np.stack((.5-.5*dx/d,.5-.5*dy/d,.5+.5/d),axis=-1)
    mat=paint('Relief finish',(.3,.3,.3),.68)
    n=mat.node_tree.nodes;l=mat.node_tree.links;b=n.get('Principled BSDF')
    col=n.new('ShaderNodeTexImage');col.image=c.rgba_image('Restored pigments',rgb)
    l.new(col.outputs[0],b.inputs['Base Color'])
    normal=n.new('ShaderNodeTexImage');normal.image=c.rgba_image('Fine relief',nm,True)
    nmnode=n.new('ShaderNodeNormalMap');l.new(normal.outputs[0],nmnode.inputs[1]);l.new(nmnode.outputs[0],b.inputs['Normal'])
    replace(o,mat)
def details(i):
    if i==22:
        c.apply_materials(meshes(),'flower',key)
        return 'Oak planter, distinct foliage and rose blooms with detailed surface maps'
    o=merged();lo,hi=bounds(o);w,d,h=hi-lo
    if i in [27,28,34,35,36,37]:
        zone(o,i)
        return {27:'Aged brass lantern with warm luminous panels and dark ribs',28:'Oak staves, iron hoops and crate bracing',34:'Oak staves, iron hoops and crate bracing',35:'Stone surround, inset oak frame and blue glazing',36:'Terracotta pots with ochre bands and two foliage tones',37:'Crimson woven banner, embroidered sunburst and gold trim'}[i]
    if i in [23,24,30]:
        c.apply_materials([o],'wood' if i==23 else 'stone',key)
        return 'Grained oak and relief' if i==23 else 'Variegated warm masonry, recessed joints and relief normals'
    enrich(o)
    if i==25:
        wax=material('Beeswax',(.96,.72,.39));bronze=material('Bronze',(.42,.18,.034),.32,.7)
        wick=material('Charcoal',(.02,.012,.009));fire=material('Amber flame',(1,.31,.035),.35,0,4)
        for j,t in enumerate([.29,.46,.69]):
            x=lo[0]+w*t;y=lo[1]+d*.125
            hit,p,_,_=o.ray_cast((x,y,lo[2]+.38*h),(0,0,-1))
            z=p.z if hit else lo[2]+h*.21
            r=.025*w;length=h*[.104,.153,.125][j]
            cylinder('Bronze saucer',(x,y,z+.007),r*1.45,.018,bronze)
            cylinder('Pillar candle',(x,y,z+length/2+.015),r,length,wax)
            top=z+length+.015
            for a in [.2,1.5,3,4.8,5.4]:
                f=r*(.42+.26*math.cos(a*4))
                sphere('Wax drip',(x+.95*r*math.cos(a),y+.95*r*math.sin(a),top-f),(r*.16,r*.16,f))
            cylinder('Wick',(x,y,top+.012),.003,.024,wick)
            sphere('Flame',(x,y,top+.041),(.012,.012,.032),fire)
        return 'Detailed window candles with bronze trays, wax drips, visible wicks and emissive flames'
    return 'Refined original color detail and added texture-derived normal relief'

rows=[]
for e in c.notes:
    key=e['id'];i=order.index(key[:12])
    if not int(os.environ['EDIT_MIN'])<=i<=int(os.environ['EDIT_MAX']):continue
    try:
        print('STARTING',i,flush=True);cache.clear();related=[]
        src=c.archive/(key+'.glb');assert c.sha(src)==key
        load(src);bpy.context.view_layer.update()
        desc=details(i)
        row=export(e,desc,'Fixed',related);rows.append(row)
        print('EXPORTED',i,row['new_id'][:10],flush=True)
    except Exception as exc:
        print('FAILED',i,str(exc),flush=True);traceback.print_exc()
    c.report.write_text(json.dumps(rows));gc.collect()
c.report.write_text(json.dumps(rows))
