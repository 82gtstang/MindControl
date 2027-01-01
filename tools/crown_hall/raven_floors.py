"""Build the fifteen castle interiors as separate RH01 streams and editable Blender scenes.
blender -b -t 2 --python-exit-code 1 -P tools/crown_hall/crown_hall.py -- OUT --floors --check [--studio]
Local Blender X points east (Unreal +Y), Y up the avenue (+X), Z above the landing.
Stage-only sections show the game-supplied drawbridge, stairs and masonry in Blender.
"""
names=['Prison Cellar','West Entrance','Refectory and Pantry','War Room and Records',
       'Private Chambers','Library and Hidden Passage','Lower Keep','Town Battlements',
       'Watch Hall','High Gallery','Inner Lookout','Throne Hall','Palace Wings',
       'Royal Arcade','Crown Gallery']
elevations=(-3.6,0,3.6,7.2,10.8,14.4,18,31.2,53.2,70.8,88.4,126,218.4,372.4,495.6)
floors=range(1,16)
if '--only' in args:floors=[int(k) for k in args[args.index('--only')+1].split(',')]
import runpy
probe=runpy.run_path(str(base.parents[1]/'tests'/'ravenshollow'/'check_crown_hall.py')) if '--check' in args else {}
default_palette=palette.copy()
def module(filename):
    path=base/(filename+'.py')
    exec(compile(path.read_text(encoding='utf-8'),str(path),'exec'),globals().copy())
def camera(label,pos,aim,diameter):
    data=bpy.data.cameras.new(label)
    data.type='ORTHO'
    data.ortho_scale=diameter
    data.clip_end=2000
    obj=bpy.data.objects.new(label,data)
    sc.collection.objects.link(obj)
    obj.location=pos
    obj.rotation_euler=(Vector(aim)-obj.location).to_track_quat('-Z','Y').to_euler()
    return obj
def setup():
    sc.world=bpy.data.worlds.new('Slate backdrop')
    sc.world.use_nodes=True
    bg=sc.world.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.54,.64,.8,1)
    bg.inputs[1].default_value=.49
    sc.render.film_transparent=True
    sc.render.engine='CYCLES'
    sc.cycles.samples=24
    sc.cycles.max_bounces=3
    sc.cycles.use_denoising=False
    sc.render.resolution_x=1440
    sc.render.resolution_y=1060
    sc.render.resolution_percentage=100
    sc.unit_settings.system='METRIC'
    sc['Castle base height (m)']=elevations[level-1]
    sc['Coordinates']='Metres from the centre of this landing. Positive X is east.'
    sc.view_settings.view_transform='AgX'
    sc.view_settings.look='AgX - Medium High Contrast'
    for tag,energy,loc,tint in [('Window sun',3.1,(-5,-4,9),(1,.82,.58)),('Skylight',1.04,(4,5,6),(.65,.77,1.))]:
        lightdata=bpy.data.lights.new(tag,'SUN')
        lightdata.energy=energy
        lightdata.color=tint
        lightdata.angle=.10
        obj=bpy.data.objects.new(tag,lightdata)
        sc.collection.objects.link(obj)
        obj.location=loc
        obj.rotation_euler=(-Vector(loc)).to_track_quat('-Z','Y').to_euler()
    finish.studio_lights(sc,level,lamps)
    size=[21,24,21,21,21,21,46,60,36,32,28,52,73,54,52][level-1]
    from central_plan import plan
    spec=plan(level)
    sc['Original centre (m)']=tuple(2*t for t in spec.core)
    sc['New centre (m)']=tuple(2*t for t in spec.outer)
    size=max(size,2.58*max(spec.outer))
    aim=1 if level<=11 else 3
    sc.camera=camera(label+' | Plan',(0,-size,size*1.32),(0,0,aim),size)
    if level==12:
        for nickname,place,target,lens in [
                ('The canopied throne',(0,-5.65,3.1),(0,8.6,5.57),28),
                ('Audience',(3.,-9.75,2.31),(-.74,7.91,4.02),29),
                ('Goldwork',(-2.26,2.90,2.15),(.09,8.47,2.57),38)]:
            c=camera(nickname,place,target,1.)
            c.data.type='PERSP'
            c.data.lens=lens
    if level==2:
        camera('02 | Drawbridge',(0,-42,38),(0,-6,1),36)
    if level==13:
        camera('13 | Four crossing overview',(0,-260,640),(0,25,2),724)
        for side in (-1,1):
            x,y=249*side,(-21 if side<0 else 77)
            camera('13 | '+('West gardens' if side<0 else 'East salon'),(x,y-145,260),(x,y,4),168)
    if level>=13:
        camera('Elevation | stair flights',(60,-108,72),(0,0,59),224)
    # Use the first run in the cutaway. The full staircase can be
    # viewed by enabling its collection or in the assembled castle.
    for layer in sc.view_layers[0].layer_collection.children:
        if layer.name.endswith('Ascent'):
            layer.exclude=True
    for obj in sc.objects:
        if obj.type=='LIGHT' or obj.type=='CAMERA':obj.hide_set(True,view_layer=sc.view_layers[0])
def export():
    vertices={}
    indices=[]
    if catalog:catalog.emit(groups,vertices,indices)
    stats={}
    for name,(vs,fs,ms) in groups.items():
        if not vs:continue
        stage=name.startswith('Existing |')
        if stage and not studio:continue
        mesh=bpy.data.meshes.new(label[:2]+' '+name)
        mesh.from_pydata(vs,[],fs)
        mesh.update()
        smooth=prop_refine.normals(name,mesh)
        mesh.calc_loop_triangles()
        lut={m:srgb(m)+(finish.treatment(m),) for m in dict.fromkeys(ms)}
        if not stage:
            for tri in mesh.loop_triangles:
                if tri.area<1e-9:continue
                nx,ny,nz=tri.normal
                if nx*nx+ny*ny+nz*nz<.99:continue
                col=lut[ms[tri.polygon_index]]
                uvplane=prop_refine.projection(nx,ny,nz)
                for loop,k in zip(tri.loops,tri.vertices):
                    if smooth is not None:
                        i=3*loop
                        nx,ny,nz=smooth[i],smooth[i+1],smooth[i+2]
                        if nx*nx+ny*ny+nz*nz<.99:nx,ny,nz=tri.normal
                    x,y,z=vs[k]
                    key=(y*100,x*100,z*100,ny,nx,nz,*col,uvplane)
                    indices.append(vertices.setdefault(key,len(vertices)))
            stats[name]=len(fs)
        if not studio:
            bpy.data.meshes.remove(mesh)
            continue
        slots={m:i for i,m in enumerate(lut)}
        for m in slots:mesh.materials.append(mat(m))
        mesh.polygons.foreach_set('material_index',[slots[m] for m in ms])
        obj=bpy.data.objects.new(label[:2]+' '+name,mesh)
        section=name.split(' | ')[0].split(' / ')[0]
        if section=='Ascent' and ('flight 01' in name or 'flight 02' in name or 'landing 01' in name):
            section='First stair flights'
        if section not in collections:
            col=bpy.data.collections.new(label[:2]+'  '+section)
            sc.collection.children.link(col)
            collections[section]=col
        collections[section].objects.link(obj)
        if section not in ('Paving','Ascent','Existing'):
            bevel=obj.modifiers.new('Worn arrises','BEVEL')
            bevel.width=.0075 if level>6 else .004
            bevel.segments=2
            bevel.limit_method='ANGLE'
            bevel.harden_normals=True
            bevel.show_viewport=False
        center=sum((Vector(pt) for pt in obj.bound_box),Vector())*.125
        from mathutils import Matrix
        mesh.transform(Matrix.Translation(-center))
        obj.location=center
        obj['Use']='Existing game structure' if stage else 'Blender interior'
    target=out/f'Floor{level:02}.bin'
    with target.open('wb') as f:
        f.write(struct.pack('<4sIII',b'RH01',len(vertices),len(indices)//3,len(colliders)))
        finish.write_vertices(f,prop_refine.stream(vertices),indices,lamps)
        f.write(struct.pack('<%dI'%len(indices),*indices))
        # Base Crown Hall maps both axes negative. Reverse both centre coordinates
        # only. Floor tools supply pitch in the final UE convention.
        for x,y,z,w,d,h,p in colliders:
            f.write(struct.pack('<7f',-x,-y,z,w,d,h,p))
    if catalog:catalog.split(target,vertices)
    count=struct.unpack_from('<4sIII',target.read_bytes())[1]
    if catalog and target.name=='Floor13.bin' and count>1000000:
        # Only coalesce identical packed records. Retain triangle order, attributes and collider bytes.
        import numpy as np
        raw=target.read_bytes()
        magic,n,t,b=struct.unpack_from('<4sIII',raw)
        assert magic==b'RH01' and len(raw)==16+28*n+12*t+28*b and n==count
        packed=np.frombuffer(raw,'V28',count=n,offset=16)
        first=np.unique(packed,return_index=True,return_inverse=True)
        ordinal=np.argsort(first[1])
        values=first[0][ordinal]
        lookup=np.argsort(ordinal)[first[2].reshape(-1)]
        old_index=np.frombuffer(raw,'<u4',count=t*3,offset=16+n*28)
        mapped=lookup[old_index].astype('<u4')
        # Keep separate indices inside a triangle even if corners round to identical records.
        triples=mapped.reshape(-1,3)
        tied=np.any(triples==np.roll(triples,1,axis=1),axis=1)
        if tied.any():
            separate=np.unique(old_index.reshape(-1,3)[tied])
            lookup[separate]=len(values)+np.arange(len(separate))
            values=np.concatenate([values,packed[separate]])
            mapped=lookup[old_index].astype('<u4')
        triples=mapped.reshape(-1,3)
        assert not np.any(triples==np.roll(triples,1,axis=1))
        assert len(values)<=1000000
        assert values[mapped].tobytes()==packed[old_index].tobytes()
        target.write_bytes(struct.pack('<4sIII',magic,len(values),t,b)+values.tobytes()+mapped.tobytes()+raw[16+n*28+12*t:])
        print('Identical RH01 records coalesced',n,'to',len(values),flush=True)
    if catalog and target.name=='Floor12.bin' and count>1000000:
        # Only coalesce identical packed records. Retain triangle order, attributes and collider bytes.
        import numpy as np
        raw=target.read_bytes()
        magic,n,t,b=struct.unpack_from('<4sIII',raw)
        assert magic==b'RH01' and len(raw)==16+28*n+12*t+28*b and n==count
        packed=np.frombuffer(raw,'V28',count=n,offset=16)
        first=np.unique(packed,return_index=True,return_inverse=True)
        ordinal=np.argsort(first[1])
        values=first[0][ordinal]
        lookup=np.argsort(ordinal)[first[2].reshape(-1)]
        old_index=np.frombuffer(raw,'<u4',count=t*3,offset=16+n*28)
        mapped=lookup[old_index].astype('<u4')
        # Keep separate indices inside a triangle even if corners round to identical records.
        triples=mapped.reshape(-1,3)
        tied=np.any(triples==np.roll(triples,1,axis=1),axis=1)
        if tied.any():
            separate=np.unique(old_index.reshape(-1,3)[tied])
            lookup[separate]=len(values)+np.arange(len(separate))
            values=np.concatenate([values,packed[separate]])
            mapped=lookup[old_index].astype('<u4')
        triples=mapped.reshape(-1,3)
        assert not np.any(triples==np.roll(triples,1,axis=1))
        assert len(values)<=1000000
        assert values[mapped].tobytes()==packed[old_index].tobytes()
        target.write_bytes(struct.pack('<4sIII',magic,len(values),t,b)+values.tobytes()+mapped.tobytes()+raw[16+n*28+12*t:])
        print('Identical RH01 records coalesced',n,'to',len(values),flush=True)
    if catalog:catalog.receipt(target)
    print(label,len(stats),'groups',len(indices)//3,'triangles',len(colliders),'boxes',flush=True)
    if '--check' in args:
        boxes=probe['read_hall'](target)
        runpy.run_path(str(base.parents[1]/'tests'/'ravenshollow'/'check_floors.py'))['check'](level,boxes,stats,probe)
    if studio:setup()
    if '--inventory' in args:
        import json
        (out/(target.stem+'.json')).write_text(json.dumps(stats,indent=2),encoding='utf8')
for level in floors:
    label=f'{level:02}  {names[level-1]}'
    groups.clear()
    colliders.clear()
    collections={}
    palette.clear()
    palette.update(default_palette)
    materials.clear()
    random.seed(7390+level)
    if studio:
        sc=scene if level==floors[0] else bpy.data.scenes.new(label)
        sc.name=label
        bpy.context.window.scene=sc
    module('floor_masonry')
    module('gate_and_wings' if level in (1,2,13) else 'keep_interiors' if level<=6 else 'middle_halls' if level<=11 else 'palace_rooms')
    if level>=13:module('crown_stairs')
    if level==12:module('high_carving')
    object_index.split(globals(),level)
    if catalog:catalog.prepare(level,groups);catalog.align_collision(colliders)
    prop_refine.refine(groups,palette,level)
    finish.dress(groups,palette,level)
    lamps=finish.sources(groups,level)
    export()
if studio:
    bpy.context.window.scene=next((ss for ss in bpy.data.scenes if ss.name.startswith('12 ')),bpy.data.scenes[0])
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_perspective='CAMERA'
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
            space.shading.light='STUDIO'
            space.shading.show_cavity=True
            space.clip_end=2400
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Ravenhollow-15-Floors.blend'),compress=True)
