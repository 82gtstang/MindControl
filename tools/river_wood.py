"""A single continuous river oak, including fluted roots and branch collars.

Generate an implicit union at authoring time. Only the simplified surface
and baked texture maps ship to the phone. Dimensions are in metres.
"""
from math import tau
from random import Random

import bpy
import numpy as np


def smooth_path(values, steps=4):
    """Catmull-Rom in (x,y,z,radius), including the end points."""
    P=np.asarray(values,np.float32)
    control=np.concatenate([P[:1],P,P[-1:]])
    result=[]
    for a,b,c,d in zip(control,control[1:],control[2:],control[3:]):
        for t in np.arange(steps,dtype=np.float32)/steps:
            result.append(b+.5*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a))))
    return result+[P[-1]]


class Wood:
    def __init__(self):
        self.lo=np.array([-3.55,-3.55,-.64],np.float32)
        self.step=.025
        self.field=np.full((285,285,306),.6,dtype=np.float32)
        self.xyz=[self.lo[k]+np.arange(n,dtype=np.float32)*self.step for k,n in enumerate(self.field.shape)]

    def grow(self,points,radii,collar):
        """Signed distance to each curved, tapered limb, blended into older wood."""
        pts=smooth_path([(*p,r) for p,r in zip(points,radii)])
        pts=np.asarray(pts)
        pad=(pts[:,3]+collar+2*self.step)[:,None]
        low=np.maximum(0,np.floor(((pts[:,:3]-pad).min(0)-self.lo)/self.step).astype(int))
        high=np.minimum(self.field.shape,np.ceil(((pts[:,:3]+pad).max(0)-self.lo)/self.step).astype(int))
        box=tuple(slice(a,b) for a,b in zip(low,high))
        old=self.field[box]
        dist=np.full_like(old,.6)
        for a,b in zip(pts,pts[1:]):
            margin=max(a[3],b[3])+collar+self.step*2
            first=np.maximum(low,np.floor((np.minimum(a,b)[:3]-self.lo-margin)/self.step).astype(int))
            last=np.minimum(high,np.ceil((np.maximum(a,b)[:3]-self.lo+margin)/self.step).astype(int))
            block=tuple(slice(l-o,h-o) for l,h,o in zip(first,last,low))
            x,y,z=np.ix_(*(self.xyz[k][first[k]:last[k]]-a[k] for k in range(3)))
            dx,dy,dz,dr=b-a
            t=np.clip((x*dx+y*dy+z*dz)/(dx*dx+dy*dy+dz*dz),0,1)
            d=np.sqrt((x-dx*t)**2+(y-dy*t)**2+(z-dz*t)**2)-a[3]-t*dr
            np.minimum(dist[block],d,out=dist[block])
        overlap=np.maximum(0.,collar-np.abs(old-dist))
        old[:]=np.minimum(old,dist)-overlap*overlap/(4*collar)

    def build_trunk(self,core,radial):
        self.grow(core,[.535,.382,.307,.276,.188,.112,.044],.08)
        rng=Random(247)
        for j in range(8):
            a=tau*j/8+rng.uniform(-.12,.12)
            length=rng.uniform(.79,1.22)
            turn=rng.uniform(-.3,.3)
            path=[radial(a,.17,rng.uniform(.64,.96)),radial(a+.05,.315,.39),
                  radial(a+turn*.52,.52,.111),radial(a+turn,.78*length,.018),
                  radial(a+turn*.78,length,-.109)]
            self.grow(path,[.143,.16,.126,.087,.049],.152)
            if j%2==0:
                self.grow([path[2],radial(a-.21,.65,.013),radial(a-.36,length*.9,-.079)],
                          [.088,.071,.036],.085)

    def shell(self):
        # Surface nets. Place one vertex per boundary cell and connect the
        # four neighbours of every crossing. Smooth below before simplifying.
        d=self.field
        # A level underside sits just inside the earth.
        d[:]=np.maximum(d,-.011-self.xyz[2][None,None,:])
        inside=d<0.
        cells=np.zeros(np.array(d.shape)-1,dtype=np.uint8)
        for a in np.ndindex(2,2,2):
            cells+=inside[tuple(slice(i,i+n) for i,n in zip(a,cells.shape))]
        ijk=np.column_stack(np.nonzero((cells>0)&(cells<8))).astype(np.int32)
        idx=np.empty(cells.shape,np.int32)
        idx[tuple(ijk.T)]=np.arange(len(ijk))
        coords=np.zeros(ijk.shape,np.float32)
        count=np.zeros((len(ijk),1),np.float32)
        faces=[]
        axes=np.eye(3,dtype=np.int32)
        for axis in range(3):
            u,v,w=axes[axis],axes[(axis+1)%3],axes[(axis+2)%3]
            for offset in (0,v,w,v+w):
                p=ijk+offset
                a=d[tuple(p.T)]
                b=d[tuple((p+u).T)]
                use=(a<0)!=(b<0)
                t=a[use]/(a[use]-b[use])
                coords[use]+=p[use]+t[:,None]*u
                count[use]+=1
                if np.isscalar(offset):
                    s=p[use]
                    f=np.column_stack([idx[tuple((s-o).T)] for o in (0,v,v+w,w)])
                    f[a[use]>=0]=f[a[use]>=0,::-1]
                    faces.extend(f.tolist())
        verts=self.lo+self.step*coords/count
        mesh=bpy.data.meshes.new('Oak collars')
        mesh.from_pydata(verts.tolist(),[],faces)
        mesh.update()
        ob=bpy.data.objects.new('Oak trunk',mesh)
        bpy.context.collection.objects.link(ob)
        bpy.ops.object.select_all(action='DESELECT')
        ob.select_set(True)
        bpy.context.view_layer.objects.active=ob
        def modifier(kind,**props):
            mod=ob.modifiers.new(kind,kind)
            for name,val in props.items():
                setattr(mod,name,val)
            bpy.ops.object.modifier_apply(modifier=mod.name)
        modifier('SMOOTH',factor=.60,iterations=4)
        # Resolve pinches where two crossing cell edges coincide at a fork.
        ob.data.remesh_voxel_size=.02
        bpy.ops.object.voxel_remesh()
        mesh=ob.data
        modifier("SMOOTH",factor=.55,iterations=3)
        modifier('DECIMATE',ratio=min(1.,9600./(2*len(mesh.polygons))),use_collapse_triangulate=True)
        modifier('SMOOTH',factor=.27,iterations=2)
        mesh=ob.data
        # An ordered, padded UV chart for the bark bake above the leaf tiles.
        mesh.uv_layers.new()
        bpy.ops.object.mode_set(mode='EDIT')
        bpy.ops.mesh.select_all(action='SELECT')
        bpy.ops.uv.smart_project(angle_limit=1.2,island_margin=.003,area_weight=.28)
        bpy.ops.object.mode_set(mode='OBJECT')
        uv=np.empty((len(mesh.loops),2),np.float32)
        mesh.uv_layers.active.data.foreach_get('uv',uv.ravel())
        pos=np.empty((len(mesh.vertices),3),np.float32)
        mesh.vertices.foreach_get('co',pos.ravel())
        ids=np.empty(len(mesh.loops),np.int32)
        mesh.loops.foreach_get('vertex_index',ids)
        assert len(mesh.loops)==len(mesh.polygons)*3
        bpy.data.objects.remove(ob,do_unlink=True)
        bpy.data.meshes.remove(mesh)
        return pos,ids.reshape(-1,3),uv.reshape(-1,3,2)


def rasterize(pos,faces,uv,size):
    """Map bark texels back to their location on the welded surface."""
    bottom=size//4
    h=size-bottom
    uv=uv.copy()
    uv[:,:,0]=(5+uv[:,:,0]*(size-10))/size
    uv[:,:,1]=(bottom+5+uv[:,:,1]*(h-10))/size
    pixels=uv*size-[.5,bottom+.5]
    mapped=np.full((h,size,3),np.nan,np.float32)
    for tri,indices in zip(pixels,faces):
        start=tri.min(0).astype(int)
        stop=np.ceil(tri.max(0)).astype(int)
        x,y=np.ogrid[start[0]:stop[0]+1,start[1]:stop[1]+1]
        a,b,c=tri
        u,v=b-a,c-a
        det=u[0]*v[1]-u[1]*v[0]
        if abs(det)<1e-10:
            continue
        i=((x-a[0])*v[1]-(y-a[1])*v[0])/det
        j=((y-a[1])*u[0]-(x-a[0])*u[1])/det
        hit=(i>=0)&(j>=0)&(i+j<=1)
        ix,iy=np.nonzero(hit)
        p,q,r=pos[indices]
        mapped[iy+start[1],ix+start[0]]=p+(q-p)*i[hit,None]+(r-p)*j[hit,None]
    return uv,mapped


def bark(p):
    """Continuous world-space fissures, cork scales, lichen and moss."""
    X,Y,Z=p.T
    rng=np.random.default_rng(8405)
    seed=rng.uniform(-1,1,(96,96,96)).astype(np.float32)
    def noise(x,y,z):
        x=x%96
        y=y%96
        z=z%96
        i,j,k=x.astype('i')%96,y.astype('i')%96,z.astype('i')%96
        a,b,c=(x-i).astype('f'),(y-j).astype('f'),(z-k).astype('f')
        a,b,c=a*a*(3.-2*a),b*b*(3.-2*b),c*c*(3.-2*c)
        def row(t):
            lo=seed[i,j,t]*(1.-a)+seed[(i+1)%96,j,t]*a
            hi=seed[i,(j+1)%96,t]*(1.-a)+seed[(i+1)%96,(j+1)%96,t]*a
            return lo+(hi-lo)*b
        return row(k)*(1.-c)+row((k+1)%96)*c
    sat=lambda a:np.clip(a,0.,1.)
    # Gradually turn longitudinal fissures out along the spreading buttresses.
    skirt=sat(1.-Z*1.74)
    dist=np.hypot(X,Y)
    t=1.-.57*skirt*sat((dist-.21)*2.2)
    x=X*t+.026*noise(5*X,5*Y,2.1*Z)+.008*noise(18*X,18*Y,7*Z)
    y=Y*t+.034*noise(4*X+10,5*Y,1.9*Z)+.008*noise(23*X,17*Y,7*Z)
    z=Z+.008*noise(8*X,8*Y,9*Z)
    course=noise(16*x,16*y,3.85*z)
    chips=noise(40*x,40*y,9*z)
    scales=noise(85*x,85*y,20*z)
    fiber=noise(115*x,115*y,39*z)
    dust=noise(310*X,310*Y,338*Z)
    cut=sat(1.-abs(course+.12*chips+.072*scales)*4.6)
    check=sat(1.-abs(chips+.18*scales+.09*fiber)*7.)
    profile=.72+.19*course+.24*chips+.19*scales+.17*fiber+.142*dust-.63*cut-.33*check
    color=np.maximum(.13,profile[:,None])*np.array([.191,.127,.079],np.float32)
    wet=noise(4.3*X,4.3*Y,6.5*Z)
    mottling=noise(14*X,14*Y,16*Z)
    lichen=sat((wet*.42+mottling*.59+.44*scales+.28*dust-.35)*3.3)
    color+=lichen[:,None]*np.array([.135,.154,.114],np.float32)
    moss=sat((.245-Z+wet*.245+.121*mottling+.073*dust)*5.)
    turf=(1.+.34*mottling+.34*scales+.68*dust)*(.58+.42*sat(5*Z))
    color=color*(1.-moss[:,None])+moss[:,None]*turf[:,None]*np.array([.070,.092,.019],np.float32)
    return color,profile+.26*lichen+.35*moss


def grow_oak(oak,wood,material,base):
    pos,faces,uv=wood.shell()
    # Count undirected edges and connected components on wood alone, before
    # adding UV seams and the transparent foliage to the shared draw call.
    edges=np.sort(np.vstack([faces[:,[0,1]],faces[:,[1,2]],faces[:,[2,0]]]),axis=1)
    unique,uses=np.unique(edges,axis=0,return_counts=True)
    assert uses.min()==uses.max()==2, 'Bark has a boundary or a non-manifold junction'
    neighbours=[[] for _ in pos]
    for i,j in unique:
        neighbours[i].append(j)
        neighbours[j].append(i)
    found={0}
    queue=[0]
    while queue:
        for v in neighbours[queue.pop()]:
            if v not in found:
                found.add(v)
                queue.append(v)
    assert len(found)==len(pos) and -.015<=pos[:,2].min()<=0
    print('CONTINUOUS_OAK',len(faces),'wood triangles in one closed surface',flush=True)
    size=2048
    uv,mapped=rasterize(pos,faces,uv,size)
    bottom=size//4
    bark_tex=np.full((size-bottom,size,4),(.102,.071,.046,1.),np.float32)
    relief=np.zeros((size-bottom,size),np.float32)
    good=np.isfinite(mapped[:,:,0])
    bark_tex[good,:3],relief[good]=bark(mapped[good])
    # Extend colours past the UV boundaries for bilinear sampling and mipmaps.
    for _ in range(7):
        for shift,axis in ((1,0),(-1,0),(1,1),(-1,1)):
            rim=~good&np.roll(good,shift,axis)
            bark_tex[rim]=np.roll(bark_tex,shift,axis)[rim]
            relief[rim]=np.roll(relief,shift,axis)[rim]
            good|=rim
    gy,gx=np.gradient(relief)
    n=np.stack((-gx*1.2,-gy*1.2,np.ones_like(gx)),axis=-1)
    n/=np.linalg.norm(n,axis=-1,keepdims=True)
    atlas=np.empty((size,size,4),np.float32)
    atlas[bottom:]=bark_tex
    atlas[:bottom]=base[:bottom].repeat(2,axis=1)
    oak.uv=[(u,v*.5) for u,v in oak.uv]
    # The PNG byte buffer stores sRGB. Leave coverage and normals linear.
    rgb=atlas[:,:,:3]
    rgb[:]=np.where(rgb>.0031308,1.055*np.maximum(0.,rgb)**(1./2.4)-.055,12.92*rgb)
    nt=material.node_tree
    def image(label,pixels,normal=False):
        tex=bpy.data.images.new(label,size,size,alpha=not normal)
        if normal:
            tex.colorspace_settings.name='Non-Color'
        tex.pixels.foreach_set(np.clip(pixels,0,1).ravel())
        tex.pack()
        return tex
    albedo=next(x for x in nt.nodes if x.type=='TEX_IMAGE')
    albedo.image=image('RiverOak_Albedo',atlas)
    atlas[:,:,:3]=(.5,.5,1.)
    atlas[:,:,3]=1.
    atlas[bottom:,:,:3]=n*.5+.5
    normal=nt.nodes.new('ShaderNodeTexImage')
    normal.image=image('RiverOak_Normal',atlas,True)
    normal.location=(-650,-310)
    bump=nt.nodes.new('ShaderNodeNormalMap')
    bump.location=(-390,-310)
    nt.links.new(normal.outputs['Color'],bump.inputs['Color'])
    nt.links.new(bump.outputs['Normal'],nt.nodes['Principled BSDF'].inputs['Normal'])
    start=len(oak.points)
    oak.points.extend(map(tuple,pos))
    oak.polys.extend(map(tuple,faces+start))
    oak.uv.extend(map(tuple,uv.reshape(-1,2)))
    oak.export(material)
