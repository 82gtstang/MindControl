"""Build the six single-draw Ford tree meshes for Android with Blender.
blender -b -t 3 --python-exit-code 1 -P tools/ford_trees.py -- OUTPUT_DIR
Requires only Blender, its bundled numpy, and the other tree scripts here.
Each tree has one masked material and a pair of embedded 1024px textures.
"""
import sys
from pathlib import Path
from math import sin, cos, tau
import bpy
import bmesh
import numpy as np
from mathutils import Vector as V

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from ford_profiles import profile
from river_wood import rasterize, bark, smooth_path

# Voxel size, bark surface triangle budget and reserved horizontal clearance.
LIMITS={
    'Willow': (.034, 6680,7.15),
    'Oak':    (.046, 7420,5.98),
    'Birch':  (.021, 7520,4.44),
    'Spruce': (.027, 6150,4.05),
    'Apple':  (.025, 7580,4.55),
    'Maple':  (.029, 6870,4.65),
}


def timber(paths,kind):
    voxel,budget,_=LIMITS[kind]
    points=[];faces=[]
    rng=np.random.default_rng(711)
    # Closed, tapered boughs. Transport each successive ring's local frame
    # through elbows to avoid abrupt twists, then weld every fork and root.
    for path,radii in paths:
        if (path[0]-path[-1]).length<.014:continue
        data=smooth_path([(*p,r) for p,r in zip(path,radii)],3 if radii[0]>.085 else 1)
        rings=[V(p[:3]) for p in data]
        sides=max(8,min(39,round(58*radii[0])))
        phase=rng.uniform(0.,tau)
        for j,p in enumerate(rings):
            axis=(rings[min(len(rings)-1,j+1)]-rings[max(0,j-1)]).normalized()
            if not j or abs(axis.dot(side))>.98:side=axis.orthogonal().normalized()
            n=axis.cross(side).normalized();side=n.cross(axis)
            rad=max(voxel*1.21,float(data[j][3]))
            a0=len(points)
            for k in range(sides):
                a=k*tau/sides
                w=1.+.073*sin(5*a+phase+.41*p.z)+.051*cos(7*a-phase)+.035*sin(11*a+p.z) if rad>.09 else 1.
                points.append(tuple(p+(side*cos(a)+n*sin(a))*(rad*w)))
                if j:
                    k2=(k+1)%sides
                    faces.append((a0-sides+k,a0-sides+k2,a0+k2,a0+k))
            if not j:faces.append(tuple(range(a0+sides-1,a0-1,-1)))
        faces.append(tuple(range(a0,a0+sides)))
    mesh=bpy.data.meshes.new('Ford bark')
    mesh.from_pydata(points,[],faces);mesh.update()
    ob=bpy.data.objects.new('Boughs',mesh)
    bpy.context.collection.objects.link(ob)
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    mesh.remesh_voxel_size=voxel
    mesh.use_remesh_preserve_volume=True
    bpy.ops.object.voxel_remesh()
    def apply(kind,**properties):
        mod=ob.modifiers.new(kind,kind)
        for name,value in properties.items():setattr(mod,name,value)
        bpy.ops.object.modifier_apply(modifier=mod.name)
    apply('SMOOTH',factor=.67,iterations=5)
    apply('DECIMATE',ratio=min(1.,budget/(2.*len(ob.data.polygons))),use_collapse_triangulate=True)
    apply('SMOOTH',factor=.17,iterations=2)
    mesh=ob.data
    # Remove tiny internal voids after welding. Birch contains three stems.
    bm=bmesh.new();bm.from_mesh(mesh)
    seen=set();islands=[]
    for v in bm.verts:
        if v in seen:continue
        seen.add(v);island=[v]
        for p in island:
            for edge in p.link_edges:
                w=edge.other_vert(p)
                if w not in seen:
                    seen.add(w);island.append(w)
        islands.append(island)
    keep=[group for group in islands if len(group)>150]
    assert 1<=len(keep)<=(3 if kind=='Birch' else 1),[len(s) for s in islands]
    remove=[v for group in islands if len(group)<=150 for v in group]
    if remove:bmesh.ops.delete(bm,geom=remove,context='VERTS')
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    assert not any(not edge.is_manifold for edge in bm.edges),kind+' open bark'
    bm.to_mesh(mesh);bm.free();mesh.update()
    mesh.uv_layers.new()
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.22,island_margin=.004,area_weight=.35)
    bpy.ops.object.mode_set(mode='OBJECT')
    uv=np.empty((len(mesh.loops),2),np.float32)
    mesh.uv_layers.active.data.foreach_get('uv',uv.ravel())
    pos=np.empty((len(mesh.vertices),3),np.float32)
    mesh.vertices.foreach_get('co',pos.ravel())
    ids=np.empty(len(mesh.loops),np.int32)
    mesh.loops.foreach_get('vertex_index',ids)
    assert len(ids)==3*len(mesh.polygons)
    bpy.data.objects.remove(ob,do_unlink=True)
    bpy.data.meshes.remove(mesh)
    print('FORD_WOOD',kind,len(keep),'closed components',len(ids)//3,'triangles',flush=True)
    return pos,ids.reshape(-1,3),uv.reshape(-1,3,2)


def coat(kind,positions):
    color,height=bark(positions)
    x,y,z=positions.T
    if kind=='Birch':
        # Silver bark with short, broken horizontal lenticels and older dark
        # plating at the swollen base of each stem.
        grain=np.sin(33*x-21*y+18*z)*np.cos(25*y+16*z)
        layer=np.sin(z*37+1.24*np.cos(4.*x+6.*y)+.37*grain)
        fleck=np.maximum(0.,np.cos(14*x-12*y+18*z)*np.sin(3*y-4*x+8*z))
        lenticels=np.clip((layer-.46)*6.,0.,1.)*np.clip((fleck-.063)*4.1,0.,1.)
        scar=np.clip((-height+.11+grain*.22)*2.,0.,1.)
        age=np.clip((1.21-z)*.86+.46*grain,0.,1.)
        white=np.clip(.743+.134*height+.094*grain-.56*lenticels-.73*scar,.042,.875)
        color=color*age[:,None]+white[:,None]*np.array((1.,.966,.849))*(1.-age[:,None])
        height=height*.54-.229*lenticels
    elif kind=='Spruce':
        color*=np.array((.755,.72,.698))
    elif kind in ('Oak','Willow'):
        ridge=np.cos(x*9+z*5)*np.sin(y*13-z*6)
        moss=np.clip(.611-z*.85+.41*ridge,0.,1.)
        color=color*(1.-moss[:,None])+moss[:,None]*np.array((.104,.154,.023))*(.64+.47*height[:,None])
    elif kind=='Maple':
        color*=np.array((.81,.77,.731))
    elif kind=='Apple':
        color*=np.array((1.147,1.09,1.02))
    return color,height


def sheet(kind,pos,faces,chart):
    from ford_canopy import spray
    size=1024;h=size//4
    uv,mapped=rasterize(pos,faces,chart,size)
    rgba=np.ones((size,size,4),np.float32)
    normal=np.ones_like(rgba)
    for k in range(4):
        rgba[:h,k*h:(k+1)*h],normal[:h,k*h:(k+1)*h]=spray(kind,k)
    rgb=rgba[h:,:,:3];rgb[:]=(.128,.076,.043)
    relief=np.zeros((size-h,size),np.float32)
    good=np.isfinite(mapped[:,:,0])
    rgb[good],relief[good]=coat(kind,mapped[good])
    for _ in range(5):
        for shift,axis in ((1,0),(-1,0),(1,1),(-1,1)):
            margin=~good & np.roll(good,shift,axis)
            rgb[margin]=np.roll(rgb,shift,axis)[margin]
            relief[margin]=np.roll(relief,shift,axis)[margin]
            good|=margin
    dy,dx=np.gradient(relief)
    n=np.stack((-dx*1.1,-dy*1.1,np.ones_like(dx)),axis=2)
    n/=np.linalg.norm(n,axis=2,keepdims=True)
    normal[h:,:,:3]=n*.5+.5
    # Blender-generated byte images take encoded colour and linear alpha.
    rgb=rgba[:,:,:3]
    rgb[:]=np.where(rgb>.0031308,1.055*np.maximum(rgb,0.)**(1./2.4)-.055,rgb*12.92)
    return uv,rgba,normal


def material(kind,base,normal):
    mat=bpy.data.materials.new('RavenRiver_Leaves')
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    link=mat.node_tree.links.new
    bsdf=nodes.get('Principled BSDF')
    bsdf.inputs['Roughness'].default_value=.845
    def texture(data,name,is_normal):
        N=data.shape[0]
        im=bpy.data.images.new('Ford'+kind+'_'+name,N,N,alpha=not is_normal)
        if is_normal:im.colorspace_settings.name='Non-Color'
        im.pixels.foreach_set(np.clip(data,0.,1.).ravel())
        im.update();im.pack()
        node=nodes.new('ShaderNodeTexImage')
        node.image=im
        return node
    albedo=texture(base,'Albedo',False)
    link(albedo.outputs['Color'],bsdf.inputs['Base Color'])
    alpha=nodes.new('ShaderNodeMath')
    alpha.operation='GREATER_THAN'
    alpha.inputs[1].default_value=.375
    link(albedo.outputs['Alpha'],alpha.inputs[0])
    link(alpha.outputs[0],bsdf.inputs['Alpha'])
    n=texture(normal,'Normal',True)
    bump=nodes.new('ShaderNodeNormalMap')
    link(n.outputs['Color'],bump.inputs['Color'])
    link(bump.outputs['Normal'],bsdf.inputs['Normal'])
    return mat


def export(out,kind,wood,terminals):
    from ford_canopy import foliage
    name='Grove_Ford'+kind
    pos,faces,chart=wood
    uv,base,normal=sheet(kind,pos,faces,chart)
    material_asset=material(kind,base,normal)
    leaves,leaf_faces,leaf_uv=foliage(kind,terminals)
    xyz=np.vstack((pos,leaves))
    tri=np.vstack((faces,leaf_faces+len(pos)))
    tex=np.vstack((uv,leaf_uv))
    span=float(np.hypot(xyz[:,0],xyz[:,1]).max())
    print('FORD_TREE',name,len(tri),'triangles, height %.3f m, radius %.3f m'%(xyz[:,2].max(),span),flush=True)
    assert span<=LIMITS[kind][2] and 5.5<xyz[:,2].max()<9.4
    assert 8000<=len(tri)<=14000
    assert np.isfinite(xyz).all() and np.isfinite(tex).all() and tex.min()>=0 and tex.max()<=1
    a,b,c=xyz[tri].transpose(1,0,2)
    area=np.linalg.norm(np.cross(b-a,c-a),axis=1)
    assert (area>1.e-11).all(),name+' degenerate triangle'
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(xyz.tolist(),[],tri.tolist())
    mesh.update()
    uvs=mesh.uv_layers.new(name='UVMap')
    uvs.data.foreach_set('uv',tex.astype(np.float32).ravel())
    mesh.polygons.foreach_set('use_smooth',np.ones(len(tri),bool))
    mesh.materials.append(material_asset)
    ob=bpy.data.objects.new(name,mesh)
    bpy.context.collection.objects.link(ob)
    bpy.context.view_layer.objects.active=ob
    ob.select_set(True)
    bpy.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),export_format='GLB',
                              use_selection=True,export_animations=False)


def main():
    args=sys.argv[sys.argv.index('--')+1:]
    out=Path(args[0]).resolve()
    out.mkdir(parents=True,exist_ok=True)
    for kind in (args[1:] or LIMITS):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        paths,terminals=profile(kind)
        export(out,kind,timber(paths,kind),terminals)


if __name__=='__main__':
    main()
