"""Materials shared by the keep, palace and Crown Hall. RGB is authored in sRGB.
The fourth byte is a surface index, not opacity. See crown_hall_material in
unreal/Tools/build_environment_materials.py. No changes to the wagon format.
"""
import math
from mathutils import Vector
from collections import defaultdict

# The light sandstone was reducing every room to nearly the same beige value.
# Save ivory for dressed reveals. Leave the joints and load-bearing walls cool.
HOUSE=dict(stone='908680',trim='d2bea1',shade='514c50',tile='b1a399',marble='eedcc4',
           coal='312f36',oak='60341f',dark='301d1c',wood='96522d',gold='efb752',
           brass='b77a34',blue='163e89',navy='0c224d',sky='8bb9fa',iron='33313a',
           steel='9ba5b4',linen='ffe5b9',red='981028',green='355737',leaf='719438',
           wine='590f24',amber='ffae44',flame='ffbf58',glass='ffdfaf',white='fff6e1',
           black='151821',clay='995132',bread='d5914f',ashlar='847d79',
           ashlarDark='534f52',joint='413b40',oxidized='59635a',lapis='142850',
           garnet='71122c',velvet='8f1733',damask='a2373d',onyx='2c3043',
           fireglass='ff701a',sunpane='ffd475',moonpane='2c5acb',frostpane='8ebeff',
           wallwash='f7dbb1',woodLine='57382a',enamel='255698')
GLAZE={'flame':6.0,'amber':2.5,'glass':1.48,'sky':.9,'rubyglass':1.77,'fireglass':1.66,
       'sunpane':1.86,'moonpane':1.65,'daypane':1.44,'frostpane':1.8,
       'stainedAmber':1.8,'stainedRuby':1.8,'stainedAzure':1.65,'stainedJade':1.65,
       'stainedPearl':1.65,'lunetteHoney':1.9,'lunetteIce':1.48,'lunetteRuby':1.75,
       'lunetteLapis':1.63,'wallwash':1.3}
def treatment(m):
    if m in GLAZE:
        return 255 if m=='flame' else 42 if m=='sky' else 104 if m in ('glass','amber') else 122
    if m in ('gold','brass','copper','bronze','gilt'):return 188
    if m in ('steel','iron','lead','zinc','silver','pewter','oxidized'):return 200
    if m in ('ashlar','ashlarDark'):return 24
    if m in ('oak','wood','dark','chestnut','woodLine','ebony','walnut','elm','teak','mahogany') or m.startswith('board_'):return 56
    if m in ('red','navy','blue','velvet','damask','wine','garnet','shadow','brocade'):return 86
    if m in ('linen','paper','rope','wool','canvas','ae814b','d3ac77','bd9768','satin'):return 72
    if m in ('tile','marble','coal','lapis','onyx','ivory','enamel') or m.startswith('silkstone_'):return 142
    if m in ('trim','stone','shade','basalt','joint') or m.startswith('block_'):return 8
    return 0

def dress(groups,palette,level):
    """Classify by use, including literal swatches used for individual pavers."""
    palette.update(HOUSE)
    if level==1:palette.update(stone='66646a',shade='343339',trim='998e80',glass='82c2d4')
    if level in (8,9,11,13,14):palette.update(stone='a69a8e',shade='625c59',trim='dcc9ab',ashlar='9a8f85')
    if level==15:palette.update(stone='777c94',shade='3f445a',trim='beb7b5',ashlar='777384',glass='7eb7ff')
    if level==16:palette.update(glass='8bceff',sky='3184da',stone='988d80',navy='0c255b',blue='144296')
    for name,(vs,fs,ms) in groups.items():
        if name.startswith('Paving |') or 'oak parquet' in name or name=='Keep | Diamond pavement' or 'masonry and lamps' in name:
            kind=('board_' if level in (5,6) else 'silkstone_' if level in (4,10,12,14,15,16) else 'block_')
            if 'masonry and lamps' in name:kind='block_'
            for i,m in enumerate(ms):
                if m in palette:continue
                key=kind+m.lstrip('#')
                palette[key]=m.lstrip('#')
                ms[i]=key
        # Only dress large vertical planes. Leave delicate trim and the
        # already modelled mortar courses on the rooftop untouched.
        if level==16 or name.startswith(('Existing','Ascent')):continue
        for i,(loop,m) in enumerate(zip(fs,ms)):
            if m not in ('stone','shade') or len(loop)!=4:continue
            a,b,c,d=(vs[k] for k in loop)
            if abs(a[2]-c[2])<1.85 or max(abs(a[0]-c[0]),abs(a[1]-c[1]))<1.35:continue
            ms[i]='ashlar' if m=='stone' else 'ashlarDark'

def sources(groups,level):
    """Collect local lights from the wick meshes in local metres. Cluster a
    candelabrum's flames so both exports see one glow and the same colour."""
    lamps=defaultdict(list)
    for name,(vs,fs,ms) in groups.items():
        if name.startswith('Existing |'):continue
        for f,m in zip(fs,ms):
            if m not in ('flame','amber'):continue
            if m=='amber' and any(s in name.lower() for s in ('rose window','clerestory','oriel','vitrail','sunburst')):continue
            pt=vs[f[0]]
            key=tuple(round(v*.9) for v in pt)
            lamps[key].append(pt)
    lights=[]
    for pts in lamps.values():
        x,y,z=[sum(q[k] for q in pts)/len(pts) for k in range(3)]
        energy=(40 if level<7 else 86) * min(2.,max(.76,len(pts)/27.))
        lights.append(((x,y,z+.11),energy,(1.,.434,.118)))
    if level==12:
        lights.extend([((0.,8.65,6.93),335,(1,.21,.043)),((0,6.25,3.73),125,(1,.565,.229))])
    if level==14:
        for x,y,n in [(-8.91,5.57,4),(-14.73,-11.69,2),(5.49,-11.69,2)]:
            for i in range(n):lights.append(((x+i*5.48,y+1.27,3.23),92,(1,.44,.147)))
    if level==1:lights.append(((5.75,-5.9,1.4),112,(.028,.62,1.)))
    if level==15:
        for i in (-1,1):lights.append(((i*8.5,9.65,5.),335,(.086,.32,1.)))
    return lights

def bake(vertices,indices,lamps,top):
    """Precompute contact shade and local lamp falloff once at build time.
    Ray casting into the triangle stream ignores invisible test colliders.
    This needs neither realtime light components nor extra texture UVs.
    """
    import numpy as np
    from mathutils.bvhtree import BVHTree
    rows=np.array(list(vertices),dtype=np.float32)
    xyz=rows[:,:3]*.01
    normal=rows[:,3:6]
    alpha=rows[:,9]
    dark=np.ones(len(rows),np.float32)
    faces=np.asarray(indices,dtype=np.int32).reshape(-1,3)
    tree=BVHTree.FromPolygons(xyz.tolist(),faces.tolist(),all_triangles=True)
    rays=[Vector(d).normalized() for d in ((.67,.37,.86),(-.42,.89,.53),(-.98,-.43,.65),(.36,-.73,.40))]
    # Soft contact at edges. Use a shallow offset to avoid self-hits on
    # stepped surfaces and avoid occluding an outward facing thin panel.
    for i,vert in enumerate(vertices):
        n=Vector(vert[3:6])
        p=Vector(vert[:3])*.01+n*.011
        blocked=0.
        for d in rays:
            v=(n*1.20+d).normalized()
            t=tree.ray_cast(p,v,.96)[3]
            if t is not None:blocked+=1.-t
        dark[i]=1.-.103*blocked
    light=dark[:,None]*np.array([.945,.948,.977],dtype=np.float32)
    # Work in 3 m cells for distant landings, avoiding a quadratic pass.
    cells=defaultdict(list)
    for p,e,tint in lamps:
        x,y,z=p
        q=(-y,-x,z) if top else (y,x,z)
        cells[tuple(math.floor(c/6) for c in q)].append((np.array(q,dtype=np.float32),e,tint))
    for key,bunch in cells.items():
        idx=np.nonzero(np.max(np.abs(xyz-(np.asarray(key,dtype=np.float32)+.5)*6),axis=1)<8.)[0]
        for q,e,tint in bunch:
            v=q-xyz[idx]
            dist=(v*v).sum(axis=1)
            side=(v*normal[idx]).sum(axis=1)/np.sqrt(.01+dist)
            glow=np.minimum(.49,e*.007/(.68+dist))*(.3+.7*np.maximum(side,0))*np.maximum(1.-dist/25.,0)
            light[idx]+=glow[:,None]*(np.array(tint,dtype=np.float32)*1.17-.16)
    lit=((alpha==42)|(alpha==104)|(alpha==122)|(alpha==255))
    light[lit]=1.
    rgb=np.clip(np.rint(rows[:,6:9]*light),0,255).astype('uint8')
    return rgb.tobytes()

def write_vertices(f,vertices,indices,lamps,top=False):
    import struct
    data=bytearray().join(struct.pack('<6f4B',*v) for v in vertices)
    rgb=bake(vertices,indices,lamps,top)
    for k in range(3):data[24+k::28]=rgb[k::3]
    f.write(data)

_tiles={}
def studio_tiles():
    # Generate exactly the channel-packed tiles used by the Unreal importer.
    # Bulk builds may reuse a directory of matching tiles across floor groups.
    import bpy, tempfile, os, hashlib, runpy
    from pathlib import Path
    if _tiles:return _tiles
    script=Path(__file__).resolve().parents[2]/'unreal'/'Tools'/'raven_finishes.py'
    src=runpy.run_path(str(script))
    digest=hashlib.sha256(script.read_bytes()).hexdigest()[:18]
    with tempfile.TemporaryDirectory() as temp:
        home=Path(os.environ.get('RAVEN_TILE_CACHE') or temp)/digest
        home.mkdir(exist_ok=True,parents=True)
        for i,(name,gen) in enumerate(src['TILES']):
            f=home/(name+'.tga')
            if not f.exists():
                tmp=home/(name+str(os.getpid())+'.tmp')
                tmp.write_bytes(src['pack'](gen,7841+i))
                tmp.replace(f)
            tile=bpy.data.images.load(str(f))
            tile.alpha_mode='CHANNEL_PACKED'
            tile.colorspace_settings.name='Non-Color'
            tile.pack()
            tile.filepath='//RavenMaterials/'+f.name
            _tiles[name[7:]]=tile
    return _tiles

def studio_finish(item,m,color):
    """Metre-scale wood grain, veins, hammered metal, pile and coursed walls.
    No external maps are needed when the user opens the project offline."""
    code=treatment(m)
    nodes=item.node_tree.nodes
    link=item.node_tree.links.new
    p=nodes.get('Principled BSDF')
    p.location=(170,300)
    nodes.get('Material Output').location=(494,300)
    p.inputs['Base Color'].default_value=color
    p.inputs['Metallic'].default_value={188:.70,200:.79}.get(code,0.)
    p.inputs['Roughness'].default_value={8:.68,24:.76,56:.43,72:.87,86:.65,142:.305,
                                         188:.245,200:.36,42:.23,104:.24,122:.18}.get(code,.64)
    if code in (86,72):p.inputs['Sheen Weight'].default_value=.25
    if m in GLAZE:
        p.inputs['Emission Color'].default_value=color
        p.inputs['Emission Strength'].default_value=GLAZE[m]
        item.cycles.emission_sampling='NONE'
        return
    # Even unclassified swatches get a fine physical surface.
    if code==0:code=8
    def node(t,x,y):
        o=nodes.new('ShaderNode'+t)
        o.location=(x,y)
        return o
    coord=node('TexCoord',-1550,145).outputs['Object']
    grain=node('TexNoise',-980,115)
    grain.inputs['Scale'].default_value={8:3.4,24:4.,56:2.75,72:156.,86:18.,142:1.84,188:34.,200:46.}.get(code,6.)
    grain.inputs['Detail'].default_value=4.
    grain.inputs['Roughness'].default_value=.637
    grain.inputs['Distortion'].default_value=.37 if code in (142,56) else .09
    if code in (56,142):
        scale=node('VectorMath',-1230,125)
        scale.operation='MULTIPLY'
        scale.inputs[1].default_value=(.6,13,15) if code==56 else (1.,1.53,1.38)
        link(coord,scale.inputs[0])
        link(scale.outputs[0],grain.inputs['Vector'])
    else:link(coord,grain.inputs['Vector'])
    ramp=node('ValToRGB',-734,260)
    link(grain.outputs['Fac'],ramp.inputs['Fac'])
    ramp.color_ramp.elements.remove(ramp.color_ramp.elements[1])
    points={56:[(.19,.45),(.397,1.05),(.43,.59),(.55,1.22),(.615,.78),(.71,1.36)],
            142:[(.22,.74),(.446,1.),(.48,.76),(.49,1.),(.61,1.06),(.625,.72),(.69,1.12)],
            188:[(.13,.58),(.48,.97),(.85,1.19)],86:[(.18,.47),(.50,.86),(.93,1.13)]
            }.get(code,[(.16,.49),(.48,.89),(.83,1.28)])
    for i,(pos,k) in enumerate(points):
        el=ramp.color_ramp.elements.new(pos) if i else ramp.color_ramp.elements[0]
        el.position=pos
        el.color=tuple(v*k for v in color[:3])+(1.,)
    height=grain.outputs['Fac']
    surface=ramp.outputs[0]
    if code==24:
        # Project vertical brick courses in local space, unwrapping either
        # wall orientation without a seam along a corner of the keep.
        swizzle=node('SeparateXYZ',-1300,680)
        link(coord,swizzle.inputs[0])
        run=node('Math',-1090,825)
        run.operation='ADD'
        for i in range(2):link(swizzle.outputs[i],run.inputs[i])
        uv=node('CombineXYZ',-873,800)
        link(run.outputs[0],uv.inputs[0])
        link(swizzle.outputs[2],uv.inputs[1])
        brick=node('TexBrick',-590,808)
        link(uv.outputs[0],brick.inputs[0])
        link(surface,brick.inputs['Color1'])
        brick.inputs['Color2'].default_value=tuple(v*.75 for v in color[:3])+(1.,)
        brick.inputs['Mortar'].default_value=tuple(v*.26 for v in color[:3])+(1.,)
        for k,v in [('Scale',1.),('Mortar Size',.013),('Mortar Smooth',.009),('Brick Width',1.04),('Row Height',.432)]:
            brick.inputs[k].default_value=v
        surface=brick.outputs['Color']
        height=surface
    def material_mask(key,freq):
        scale=node('VectorMath',-1950,-830)
        scale.operation='MULTIPLY'
        scale.inputs[1].default_value=freq
        link(coord,scale.inputs[0])
        tile=node('TexImage',-1700,-830)
        tile.image=studio_tiles()[key]
        tile.projection='BOX'
        tile.projection_blend=.095
        link(scale.outputs[0],tile.inputs[0])
        split=node('SeparateColor',-1310,-810)
        link(tile.outputs[0],split.inputs[0])
        return split.outputs[2],tile.outputs[1]
    def tint(mask,colors):
        ramp=node('ValToRGB',-925,-861)
        elements=ramp.color_ramp.elements
        elements.remove(elements[1])
        for i,(x,c) in enumerate(colors):
            token=elements.new(x) if i else elements[0]
            token.position=x;token.color=(*c,1.)
        link(mask,ramp.inputs['Fac'])
        return ramp.outputs[0]
    def mix(a,b,amount,mode='MIX'):
        blend=node('MixRGB',-413,465)
        blend.blend_type=mode
        if isinstance(amount,float):blend.inputs[0].default_value=amount
        else:link(amount,blend.inputs[0])
        link(a,blend.inputs[1])
        if isinstance(b,tuple):blend.inputs[2].default_value=b
        else:link(b,blend.inputs[2])
        return blend.outputs[0]
    shade=color[:3]
    def times(k):return tuple(k*v for v in shade)
    gloss_mask=None
    if code==56:
        mask,gloss_mask=material_mask('Oak',(.75,1.833,1.833))
        richer=tint(mask,[(.11,(.011,.003,.001)),(.38,times(.39)),(.51,times(.92)),(.70,times(1.64)),(.87,times(2.8))])
        surface=mix(surface,richer,.83)
        height=mask
    elif code in (188,200):
        mask,gloss_mask=material_mask('Forge',(3.1667,)*3)
        oxidation=(.035,.092,.075) if code==188 else (.118,.041,.015)
        surface=mix(surface,tint(mask,[(.08,oxidation),(.32,times(.26)),(.47,times(.69)),(.67,times(1.34)),(.83,times(2.34))]),.88)
        height=mask
    elif code in (86,72):
        thread,gloss_mask=material_mask('Weave',(6.0833,)*3)
        surface=mix(surface,tint(thread,[(.17,(.27,.21,.18)),(.75,(1.44,1.39,1.26))]),.75,'MULTIPLY')
        height=thread
        if code==86:
            motif,gloss_mask=material_mask('Brocade',(1.83333,)*3)
            surface=mix(surface,(.73,.397,.087,1.),motif)
            height=mix(thread,motif,.73,'ADD')
    elif code in (8,24,142):
        key='Ornament' if code==142 else 'Stone'
        mask,gloss_mask=material_mask(key,((.58333 if code==142 else .83333),)*3)
        wear=tint(mask,[(.10,(.10,.077,.061)),(.39,(.65,.6,.56)),(.51,(1.,.95,.9)),(.8,(1.54,1.55,1.49))])
        surface=mix(surface,wear,.82,'MULTIPLY')
        height=mix(height,mask,(.28 if code==24 else .78))
    link(surface,p.inputs['Base Color'])
    bump=node('Bump',-175,-108)
    bump.inputs['Strength'].default_value=.46 if code in (8,24) else .34
    bump.inputs['Distance'].default_value={8:.036,24:.12,56:.009,142:.005}.get(code,.002)
    link(height,bump.inputs['Height'])
    # Second-scale pores and scuffs modulate reflected highlights independently
    # of the visible planks, veining and masonry bonds.
    fine=node('TexNoise',-768,-528)
    link(coord,fine.inputs['Vector'])
    fine.inputs['Scale'].default_value={8:132.,24:148.,56:184.,72:396.,86:328.,142:84.,188:238.,200:106.}.get(code,120.)
    fine.inputs['Detail'].default_value=3.
    pore=node('Bump',-168,-405)
    pore.inputs['Strength'].default_value=.27 if code in (8,24,72,86) else .126
    pore.inputs['Distance'].default_value={24:.007,8:.0045,72:.0018,86:.0016,56:.0012}.get(code,.00076)
    link(fine.outputs['Fac'],pore.inputs['Height'])
    link(bump.outputs[0],pore.inputs['Normal'])
    link(pore.outputs[0],p.inputs['Normal'])
    gloss=node('MapRange',-430,-648)
    base_rough=p.inputs['Roughness'].default_value
    gloss.inputs['From Min'].default_value=.24
    gloss.inputs['From Max'].default_value=.76
    gloss.inputs['To Min'].default_value=max(.095,base_rough-.16)
    gloss.inputs['To Max'].default_value=min(.96,base_rough+.13)
    link(fine.outputs['Fac'],gloss.inputs['Value'])
    link(gloss.outputs['Result'],p.inputs['Roughness'])
    if gloss_mask is not None:
        link(mix(gloss.outputs['Result'],gloss_mask,.75),p.inputs['Roughness'])
    if code in (56,142):
        p.inputs['Coat Weight'].default_value=.17
        p.inputs['Coat Roughness'].default_value=.23
    if code==86:p.inputs['Sheen Weight'].default_value=.41

def studio_lights(sc,level,lamps):
    import bpy
    # Keep the court warm at floor level with cool fill from the clerestory.
    exterior=level in (2,8,9,11,13)
    world=sc.world.node_tree.nodes.get('Background')
    world.inputs[0].default_value=(.49,.61,.84,1.)
    world.inputs[1].default_value=.43 if exterior else (.075 if level==1 else .24)
    for obj in sc.objects:
        if obj.type=='LIGHT' and obj.data.type=='SUN':
            key='Window' in obj.name or 'morning' in obj.name
            obj.data.energy=(3.32 if exterior else {1:.19,12:1.46,15:.39,16:1.66}.get(level,1.67)) if key else (.43 if exterior else .32)
            obj.data.color=(1.,.773,.542) if key else (.53,.7,1.)
            if key:
                obj.rotation_euler=Vector((.85,.32,-1.)).to_track_quat('-Z','Y').to_euler()
                obj.data.angle=.07
    coll=bpy.data.collections.new('%02d  |  Pools of light'%level)
    sc.collection.children.link(coll)
    def add(pos,energy,tint,radius=.23,target=None):
        lamp=bpy.data.lights.new('Window' if target else 'Lantern','AREA' if target else 'POINT')
        lamp.energy=energy
        lamp.color=tint
        if target:lamp.shape='DISK';lamp.size=radius
        else:lamp.shadow_soft_size=radius
        ob=bpy.data.objects.new(lamp.name,lamp)
        coll.objects.link(ob)
        ob.location=pos
        if target:ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()
        ob.hide_set(True,view_layer=sc.view_layers[0])
    for pos,energy,tint in lamps:
        if pos[2]<18:add(pos,energy*(.80 if level==12 else 1.29),tint,.25 if energy<100 else .58)
    if level==12:
        add((-5.1,3.7,8.9),310,(1,.77,.49),4.4,(.1,8.5,2))
        add((5.35,7.1,7.),152,(.5,.64,1.),3.1,(0,8.6,3.8))
        add((0,2.1,4.9),182,(1.,.84,.63),4,(0,8.5,1.5))
    if level not in (1,16):
        size=4.55 if level<=6 else 9.8
        add((size*.3,1.,size*.96),size*size*6.7,(.84,.90,1.),size,(0,0,1.))
    sc.cycles.use_denoising=False
    sc.cycles.use_light_tree=True
    sc.cycles.caustics_reflective=False
    sc.cycles.caustics_refractive=False
    sc.cycles.sample_clamp_indirect=1.85
    sc.cycles.sample_clamp_direct=8.
    sc.view_settings.exposure=-.46 if level==12 else -.12
    sc.view_settings.look='AgX - Medium High Contrast'
    sc.view_settings.view_transform='AgX'
