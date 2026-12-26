"""Add editable candle objects to the requested Hunyuan/Blender window revision."""
import sys, json, math, time, hashlib, shutil
from pathlib import Path
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
sys.path.insert(0,str(Path(__file__).parent))
import color_revisions as c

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
def build(e):
    src=c.archive/(e['id']+'.glb')
    if not src.is_file() or c.sha(src)!=e['id']:raise RuntimeError('Original revision not found')
    bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(src));bpy.context.view_layer.update()
    window=[o for o in bpy.context.scene.objects if o.type=='MESH' and len(o.data.polygons)]
    if not window:raise RuntimeError('Window mesh missing')
    points=[];faces=[]
    for o in window:
        start=len(points);points.extend([o.matrix_world@v.co for v in o.data.vertices]);faces.extend([tuple(start+i for i in f.vertices) for f in o.data.polygons])
    lo=Vector(tuple(min(p[i] for p in points) for i in range(3)));hi=Vector(tuple(max(p[i] for p in points) for i in range(3)));span=hi-lo;center=(lo+hi)/2
    wide=0 if span.x>=span.y else 1;thin=1-wide;tree=BVHTree.FromPolygons(points,faces,all_triangles=False)
    if min(span[wide],span.z)<=0:raise RuntimeError('Invalid window bounds')
    # Search the lower window for a horizontal ledge on either face; prefer matching sill heights.
    best=None
    for sign in (-1,1):
        for frac in (.18,.25,.32,.39,.46,.49):
            spots=[]
            for dx in (-.22,0,.22):
                v=center.copy();v[wide]+=dx*span[wide];v[thin]+=sign*frac*span[thin]
                v.z=lo.z+.39*span.z
                hit,n,_,_=tree.ray_cast(v,Vector((0,0,-1)),span.z*.39)
                if hit is not None and n.z>.35 and lo.z+.045*span.z<hit.z<lo.z+.36*span.z:spots.append(hit.copy())
            if len(spots)!=3:continue
            zspread=max(p.z for p in spots)-min(p.z for p in spots)
            if zspread>.085*span.z:continue
            score=frac-.8*zspread/span.z+.08*(sum(p.z for p in spots)/3-lo.z)/span.z
            if best is None or score>best[0]:best=(score,spots)
    if best is None:
        # Use the most prominent lower front sill surface, rather than guessing a new wall.
        for sign in (-1,1):
            for frac in (.28,.38,.46):
                spots=[]
                for dx in (-.22,0,.22):
                    v=center.copy();v[wide]+=dx*span[wide];v[thin]+=sign*frac*span[thin];v.z=lo.z+.48*span.z
                    hit,n,_,_=tree.ray_cast(v,Vector((0,0,-1)),span.z*.48)
                    if hit is not None and n.z>.20:spots.append(hit.copy())
                if len(spots)==3 and max(p.z for p in spots)-min(p.z for p in spots)<.10*span.z:
                    score=frac
                    if best is None or score>best[0]:best=(score,spots)
    if best is None:raise RuntimeError('No safe candle placement on the window sill; needs visual inspection')
    wax=material('Warm ivory candle wax',(.78,.61,.36),.55);wick=material('Charred wick',(.018,.012,.008),.92);bronze=material('Aged bronze candle trays',(.22,.12,.045),.42,.82);fire=material('Golden flame', (1,.29,.028), .36,0,5);heart=material('Pale flame core',(1,.73,.20),.28,0,9)
    r=min(span[wide]*.031,span.z*.025,max(span[thin]*.11,span[wide]*.015))
    for i,(spot,height) in enumerate(zip(best[1],(.105,.147,.119))):
        h=height*span.z;z=spot.z;xy=(spot.x,spot.y);tray_h=r*.22
        cylinder(f'Candle {i+1} - bronze drip tray',(*xy,z+tray_h/2),r*1.52,tray_h,bronze)
        z+=tray_h
        cylinder(f'Candle {i+1} - ivory wax',(*xy,z+h/2),r,h,wax)
        for j,a in enumerate((.3,2.4,4.5)):
            dr=float(r*(.25 if j==1 else .17));length=h*(.25+.09*j)
            sphere(f'Candle {i+1} - wax drip {j+1}',(xy[0]+math.cos(a)*r*.94,xy[1]+math.sin(a)*r*.94,z+h-length*.48),(dr,dr,length*.52),wax)
        cylinder(f'Candle {i+1} - wick',(*xy,z+h+r*.20),r*.11,r*.40,wick,12)
        sphere(f'Candle {i+1} - flame',(*xy,z+h+r*.92),(r*.41,r*.41,r*.87),fire)
        sphere(f'Candle {i+1} - flame core',(*xy,z+h+r*.63),(r*.21,r*.21,r*.42),heart)
    label='arched-window-right-candles';key=e['id'];folder=c.outroot/(label+'-'+key[:8]);folder.mkdir(parents=True,exist_ok=True);name='FIXED-'+label+'-'+str(time.time_ns())
    desc='Retained the revised arched window and original embedded materials; added three separate ivory wax candles with melted drips, bronze trays, wicks and warm emissive flames positioned on the stone sill'
    for o in window:o['RevisionOf']=key
    bpy.context.scene['RevisionOf']=key;bpy.context.scene['RevisionDescription']=desc;bpy.ops.file.pack_all()
    bd=Path(r'D:\3D\MindControl-Blender\Fixed-Revisions\2026-12-26')/folder.name;bd.mkdir(parents=True,exist_ok=True);blend=bd/(name+'.blend')
    bpy.context.preferences.filepaths.save_version=0;bpy.ops.wm.save_as_mainfile(filepath=str(blend))
    tmp=c.staging/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(tmp),export_format='GLB',export_image_format='AUTO',export_extras=True)
    sha=c.verify(tmp);dst=folder/(name+'.glb');part=dst.with_suffix('.part');shutil.copyfile(tmp,part);assert c.verify(part)==sha;part.replace(dst);tmp.unlink()
    return dict(source_id=key,new_id=sha,status='ready',revision_status='Fixed',description=desc,output=str(dst),blend=str(blend),request_id=e['review'].get('fixRequestId',''))

rows=[]
for e in c.notes:
    if e.get('review',{}).get('fixStatus')!='Requested' or 'arched-window' not in e['name'].lower() or 'candle' not in e['review'].get('note','').lower():continue
    try:
        print('WINDOW CANDLE REVISION START',e['id'][:8],flush=True);row=build(e);rows.append(row);print('WINDOW CANDLE REVISION READY',row['new_id'][:8],flush=True)
    except Exception as ex:rows.append({'source_id':e['id'],'status':'failed','reason':str(ex)});print('WINDOW CANDLE REVISION FAILED',type(ex).__name__,str(ex),flush=True)
    c.report.write_text(json.dumps(rows,indent=2),encoding='utf8')
c.report.write_text(json.dumps(rows,indent=2),encoding='utf8')
if not any(r['status']=='ready' for r in rows):raise RuntimeError('No corrected window was exported')
