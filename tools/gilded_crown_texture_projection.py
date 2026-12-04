import io
import json
import struct
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy.interpolate import RBFInterpolator
from scipy.ndimage import gaussian_filter, map_coordinates, distance_transform_edt

class Mesh:
    def __init__(self,path):
        content=Path(path).read_bytes()
        json_size=struct.unpack_from('<I',content,12)[0]
        self.doc=json.loads(content[20:20+json_size])
        self.binary=content[28+json_size:]
        prim=self.doc['meshes'][0]['primitives'][0]
        self.f=self.accessor(prim['indices']).reshape(-1,3)
        self.v=self.accessor(prim['attributes']['POSITION'])
        self.n=self.accessor(prim['attributes']['NORMAL'])
        self.uv=self.accessor(prim['attributes']['TEXCOORD_0'])
        mat=self.doc['materials'][prim['material']]
        slot=mat['pbrMetallicRoughness']['baseColorTexture']['index']
        im=self.doc['textures'][slot]['source']
        self.image_view=self.doc['images'][im]['bufferView']
        self.original=np.asarray(Image.open(io.BytesIO(self.view(self.image_view))).convert('RGB'))
        self.texture=self.original.copy()
        self.touched=None

    def view(self,i):
        v=self.doc['bufferViews'][i]
        start=v.get('byteOffset',0)
        return self.binary[start:start+v['byteLength']]

    def accessor(self,i):
        a=self.doc['accessors'][i]
        assert 'byteStride' not in self.doc['bufferViews'][a['bufferView']]
        n={'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']]
        d={5126:'<f4',5125:'<u4',5123:'<u2'}[a['componentType']]
        return np.frombuffer(self.view(a['bufferView']),d,count=a['count']*n,offset=a.get('byteOffset',0)).reshape(-1,n)

    def upsample(self,size):
        if self.texture.shape[0]!=size:
            self.texture=np.asarray(Image.fromarray(self.texture).resize((size,size),Image.Resampling.LANCZOS)).copy()

    def save(self,path):
        p=Path(path); p.parent.mkdir(parents=True,exist_ok=True)
        img=io.BytesIO()
        Image.fromarray(self.texture).save(img,format='PNG',compress_level=6)
        parts=[]
        offset=0
        for i,v in enumerate(self.doc['bufferViews']):
            payload=img.getvalue() if i==self.image_view else self.view(i)
            parts.append(payload+b'\0'*(-len(payload)%4))
            offset+=len(parts[-1])
        offset=0
        for i,v in enumerate(self.doc['bufferViews']):
            v['byteOffset']=offset
            if i==self.image_view: v['byteLength']=len(img.getbuffer())
            offset+=len(parts[i])
        binary=b''.join(parts)
        self.doc['buffers'][0]['byteLength']=len(binary)
        header=json.dumps(self.doc,separators=(',',':')).encode()
        header+=b' '*(-len(header)%4)
        output=struct.pack('<4sIIII',b'glTF',2,28+len(header)+len(binary),len(header),0x4e4f534a)+header
        output+=struct.pack('<II',len(binary),0x004e4942)+binary
        partial=p.with_suffix('.tmp')
        partial.write_bytes(output)
        partial.replace(p)

def fragments(t,w,h):
    low=np.maximum(np.ceil(t.min(axis=0)).astype(int),0)
    high=np.minimum(np.floor(t.max(axis=0)).astype(int),[w-1,h-1])
    if np.any(high<low): return
    a,b,c=t
    den=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
    if abs(den)<1e-8: return
    y,x=np.mgrid[low[1]:high[1]+1,low[0]:high[0]+1]
    p=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/den
    q=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/den
    keep=(p>=-1e-5)&(q>=-1e-5)&(p+q<=1+1e-5)
    return y[keep],x[keep],np.stack((p[keep],q[keep],1-p[keep]-q[keep]),axis=1)

class View:
    def __init__(self, mesh, w, h, up, toward, scale, center, top):
        self.mesh,self.w,self.h=mesh,w,h
        self.n=np.asarray(toward,dtype=float)
        self.n/=np.linalg.norm(self.n)
        up=np.array(up,dtype=float)
        side=np.cross(up,self.n)
        side/=np.linalg.norm(side)
        up=np.cross(self.n,side)
        self.pp=np.column_stack((w/2+(mesh.v@side-center)*scale,(top-mesh.v@up)*scale,mesh.v@self.n))
        self.depth=np.full((h,w),-1.e6)
        self.map=np.zeros((h,w,2),dtype=np.float32)
        for tri in mesh.f:
            t=self.pp[tri]
            if t[:,1].min()>h or t[:,1].max()<0: continue
            hit=fragments(t[:,:2],w,h)
            if hit is None: continue
            y,x,b=hit
            z=b@t[:,2]
            near=z>self.depth[y,x]
            y,x=y[near],x[near]
            self.depth[y,x]=z[near]
            self.map[y,x]=b[near]@mesh.uv[tri]

    def image(self):
        texture=self.mesh.texture
        valid=self.depth>-1.e5
        result=np.full((self.h,self.w,3),179,dtype=np.uint8)
        coordinates=[self.map[...,1][valid]*(len(texture)-1),self.map[...,0][valid]*(texture.shape[1]-1)]
        result[valid]=np.stack([map_coordinates(texture[...,i],coordinates,order=1) for i in range(3)],axis=-1)
        return Image.fromarray(result)

    def paint(self,img,points,alpha,normal_floor=0,distance=.0035):
        points=np.asarray(points)
        warp=RBFInterpolator(points[:,:2]/max(self.h,self.w),points[:,2:],smoothing=.00012,kernel='thin_plate_spline')
        xx,yy=np.meshgrid(np.arange(self.w),np.arange(self.h))
        mp=warp(np.stack([xx.ravel(),yy.ravel()],axis=-1)/max(self.h,self.w)).reshape(self.h,self.w,2)
        if callable(alpha):
            alpha,mp=alpha(mp)
        w,h=self.mesh.texture.shape[1::-1]
        uv_pixels=self.mesh.uv*np.array([w-1,h-1])
        normals=self.mesh.n@self.n
        ymin,ymax=np.nonzero(alpha)[0][[0,-1]]
        if self.mesh.touched is None: self.mesh.touched=np.zeros((h,w),dtype=bool)
        for tri in self.mesh.f:
            t=self.pp[tri]
            if t[:,1].min()>ymax or t[:,1].max()<ymin or normals[tri].max()<-.25: continue
            hit=fragments(uv_pixels[tri],w,h)
            if hit is None: continue
            y,x,b=hit
            spot=b@t
            sy,sx=spot[:,1],spot[:,0]
            keep=(sy>=0)&(sy<self.h-1)&(sx>=0)&(sx<self.w-1)
            y,x,b,spot,sy,sx=(a[keep] for a in (y,x,b,spot,sy,sx))
            if not len(y): continue
            depth=self.depth[np.round(sy).astype(int),np.round(sx).astype(int)]
            facing=np.maximum(normal_floor,np.clip(((b@normals[tri])-.015)/.38,0,1))
            mix=map_coordinates(alpha,[sy,sx],order=1)*facing*(np.abs(spot[:,2]-depth)<distance)
            keep=mix>.018
            if not np.any(keep): continue
            y,x,sy,sx,mix=(a[keep] for a in (y,x,sy,sx,mix))
            refxy=np.stack([map_coordinates(mp[...,i],[sy,sx],order=1) for i in range(2)])
            rgb=np.stack([map_coordinates(img[...,i],[refxy[1],refxy[0]],mode='nearest',order=1) for i in range(3)],axis=-1)
            texture=self.mesh.texture
            texture[y,x]=np.round(texture[y,x]*(1-mix[:,None])+rgb*mix[:,None]).astype(np.uint8)
            self.mesh.touched[y,x]=True

def padding(mesh):
    size=mesh.texture.shape[0]
    occupy=Image.new('1',(size,size))
    brush=ImageDraw.Draw(occupy)
    uv=mesh.uv*(size-1)
    for tri in mesh.f: brush.polygon([tuple(p) for p in uv[tri]],fill=1)
    dis,near=distance_transform_edt(~mesh.touched,return_indices=True)
    selected=(dis>0)&(dis<=4)&(~np.asarray(occupy))
    mesh.texture[selected]=mesh.texture[near[0][selected],near[1][selected]]

def mask(w,h,points,blur):
    image=Image.new('L',(w,h))
    ImageDraw.Draw(image).polygon(points,fill=255)
    return gaussian_filter(np.asarray(image,dtype=np.float32)/255,blur)

def sample(img,mp):
    return np.stack([map_coordinates(img[...,i],[mp[...,1],mp[...,0]],mode='nearest',order=1) for i in range(3)],axis=-1)
