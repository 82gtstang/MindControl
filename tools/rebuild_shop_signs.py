"""CPU-only reproduction of the approved native 512 sign refinement and shop variants."""
import argparse, copy, hashlib, io, json, pathlib, struct, zipfile
import numpy as np
import cv2
import trimesh
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt
from numba import njit
from matplotlib import get_data_path
from trimesh.visual.material import PBRMaterial
from trimesh.visual.texture import TextureVisuals

NAMES={"Sign_Pub":"The Gilded Crown Pub","Sign_Inn":"The Stag Inn","Sign_GeneralStore":"General Store","Sign_Guild":"Guild Hall","Sign_Armory":"Armory","Sign_Blacksmith":"Blacksmith","Sign_Sorcerer":"Sorcerer"}
FONT=str(pathlib.Path(get_data_path())/"fonts"/"ttf"/"DejaVuSerif-Bold.ttf")
NATIVE_SHA="fcce7ba192fbd4b52639889f7732d264b8b137ec5c268b1eaa358507291d6c49"
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

@njit
def raster(p, depth, faces, values, w, h):
    zbuf=np.full((h,w),-1e10)
    out=np.full((h,w,values.shape[1]),-1.,np.float32)
    fmap=np.full((h,w),-1,np.int32)
    for i in range(len(faces)):
        a,b,c=faces[i]; x0,y0=p[a]; x1,y1=p[b]; x2,y2=p[c]
        den=(y1-y2)*(x0-x2)+(x2-x1)*(y0-y2)
        if abs(den)<1e-10: continue
        for y in range(max(0,int(np.floor(min(y0,y1,y2)))),min(h-1,int(np.ceil(max(y0,y1,y2))))+1):
            for x in range(max(0,int(np.floor(min(x0,x1,x2)))),min(w-1,int(np.ceil(max(x0,x1,x2))))+1):
                l0=((y1-y2)*(x-x2)+(x2-x1)*(y-y2))/den
                l1=((y2-y0)*(x-x2)+(x0-x2)*(y-y2))/den
                l2=1-l0-l1
                if min(l0,l1,l2)<-1e-6: continue
                z=l0*depth[a]+l1*depth[b]+l2*depth[c]
                if z>zbuf[y,x]:
                    zbuf[y,x]=z; fmap[y,x]=i
                    for k in range(values.shape[1]):
                        out[y,x,k]=l0*values[a,k]+l1*values[b,k]+l2*values[c,k]
    return out,fmap

def read_glb(raw):
    n,t=struct.unpack_from("<II",raw,12); d=json.loads(raw[20:20+n])
    bn,bt=struct.unpack_from("<II",raw,20+n)
    return d,raw[28+n:28+n+bn]

def write_glb(d,b):
    j=json.dumps(d,separators=(",",":")).encode(); j+=b" "*(-len(j)%4); b+=b"\0"*(-len(b)%4)
    return struct.pack("<4sII",b"glTF",2,12+8+len(j)+8+len(b))+struct.pack("<II",len(j),0x4e4f534a)+j+struct.pack("<II",len(b),0x004e4942)+b

def swap_image(d,b,im):
    v=d["bufferViews"][d["images"][0]["bufferView"]]; start=v.get("byteOffset",0)
    aligned=(start+v["byteLength"]+3)//4*4
    f=io.BytesIO(); im.save(f,format="PNG"); png=f.getvalue(); pad=png+b"\0"*(-len(png)%4)
    delta=len(pad)-(aligned-start); v["byteLength"]=len(png)
    for vv in d["bufferViews"]:
        if vv.get("byteOffset",0)>=aligned: vv["byteOffset"]+=delta
    b=b[:start]+pad+b[aligned:]; d["buffers"][0]["byteLength"]=len(b)
    return d,b

def view(m,side,w=1200,h=840):
    v=m.vertices; p=np.column_stack([w/2+side*v[:,0]*550,h/2-v[:,1]*550])
    uv,f=raster(p,side*v[:,2],m.faces,m.visual.uv,w,h)
    tex=np.array(m.visual.material.baseColorTexture.convert("RGB")); hh,ww=tex.shape[:2]
    im=cv2.remap(tex,(uv[:,:,0]*(ww-1)).astype("float32"),((1-uv[:,:,1])*(hh-1)).astype("float32"),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
    im[f<0]=[39,43,49]
    return p,im

def letter(im,center,text="The Gilded Crown Pub"):
    h,w=im.shape[:2]; S=3; size=61
    while True:
        font=ImageFont.truetype(FONT,size*S); b=font.getbbox(text)
        if b[2]-b[0]<=740*S: break
        size-=1
    x=int(center*S-(b[2]+b[0])/2); y=int(520*S-(b[3]+b[1])/2)
    a=Image.new("L",(w*S,h*S)); ImageDraw.Draw(a).text((x,y),text,font=font,fill=255)
    a=np.asarray(a.resize((w,h),Image.Resampling.LANCZOS)); af=a.astype(np.float32)/255
    shadow=cv2.GaussianBlur(np.roll(np.roll(a,2,axis=0),2,axis=1),(9,9),1.7).astype(float)/255*.9
    out=im.astype(float)*(1-shadow[:,:,None])+np.array([8,3,1])*shadow[:,:,None]
    outline=cv2.dilate(a,np.ones((3,3),np.uint8)).astype(float)/255
    out=out*(1-outline[:,:,None])+np.array([94,50,11])*outline[:,:,None]
    t=np.clip((np.arange(h)[:,None]-490)/65,0,1)
    col=np.array([255,230,151])[None,None,:]*(1-t[:,:,None])+np.array([198,132,39])[None,None,:]*t[:,:,None]
    out=out*(1-af[:,:,None])+col*af[:,:,None]
    hi=np.maximum(a.astype(float)-np.roll(a,1,axis=0).astype(float),0)/255*.65
    out=out*(1-hi[:,:,None])+np.array([255,245,190])*hi[:,:,None]
    return np.clip(out,0,255).astype(np.uint8),a

def fix_letters(native, work):
    raw=native.read_bytes(); scene=trimesh.load(native,force="scene",process=False)
    m=next(iter(scene.geometry.values()))
    pfront,front=view(m,1); pback,back=view(m,-1)
    h,w=front.shape[:2]
    mask=np.zeros((h,w),np.uint8); roi=front[477:563,344:1070].astype(float)
    sel=(roi[:,:,0]>75)&(roi[:,:,0]>roi[:,:,2]*1.5)&(roi[:,:,1]>roi[:,:,2]*1.3)
    mask[477:563,344:1070]=sel.astype(np.uint8)*255
    mask=cv2.dilate(mask,np.ones((9,9),np.uint8)); clean=cv2.inpaint(front,mask,5,cv2.INPAINT_TELEA)
    rng=np.random.default_rng(21)
    rows=(np.median(front[475:573,304:339],axis=1)+np.median(front[475:573,1072:1103],axis=1)).astype(np.float32)/2
    x=np.linspace(0,1,751)[None,:]
    noise=cv2.resize(rng.normal(0,1,(98,60)).astype(np.float32),(751,98),interpolation=cv2.INTER_CUBIC)
    noise=cv2.GaussianBlur(noise,(19,3),0)
    wood=np.clip(rows[:,None,:]*(.87+.12*np.sin(x*8))[:,:,None]+noise[:,:,None]*np.array([6,3,1]),0,255).astype(np.uint8)
    fill=clean.copy(); fill[475:573,332:1083]=wood
    alpha=np.zeros((h,w),np.float32); alpha[478:570,338:1077]=1; alpha=cv2.GaussianBlur(alpha,(13,13),2.5)
    clean=np.round(clean*(1-alpha[:,:,None])+fill*alpha[:,:,None]).astype(np.uint8)
    flip=clean[:,::-1].copy(); bmask=np.zeros((h,w),np.uint8)
    bmask[344:471,339:627]=255; bmask[573:634,181:788]=255
    ba=cv2.GaussianBlur(bmask,(21,21),5).astype(np.float32)/255
    backclean=(back*(1-ba[:,:,None])+flip*ba[:,:,None]).astype(np.uint8)
    fnew,fa=letter(clean,704); bnew,backa=letter(backclean,496)
    tex=np.array(m.visual.material.baseColorTexture.convert("RGB")); H,W=tex.shape[:2]
    if (H,W)!=(2048,2048): raise RuntimeError("Unexpected native UV atlas resolution")
    atlasp=np.column_stack([m.visual.uv[:,0]*(W-1),(1-m.visual.uv[:,1])*(H-1)])
    out=tex.copy()
    for side,art,region,p in [(1,fnew,(325,469,1090,574),pfront),(-1,bnew,(112,330,888,648),pback)]:
        sel=m.face_normals[:,2]*side>.25; centers=p[m.faces].mean(axis=1); x0,y0,x1,y1=region
        sel&=(centers[:,0]>x0-10)&(centers[:,0]<x1+10)&(centers[:,1]>y0-10)&(centers[:,1]<y1+10)
        uvp,fmap=raster(atlasp,side*m.vertices[:,2],m.faces[sel],p,W,H)
        xx=uvp[:,:,0].astype(np.float32); yy=uvp[:,:,1].astype(np.float32)
        if side==1:
            blend=np.zeros((h,w),np.uint8); blend[469:574,325:1090]=255; blend=cv2.GaussianBlur(blend,(9,9),2)
        else:
            dil=cv2.dilate(backa,np.ones((15,15),np.uint8))
            blend=np.maximum(cv2.GaussianBlur(bmask,(21,21),5),dil); blend=np.maximum(blend,cv2.GaussianBlur(dil,(7,7),2))
        a=cv2.remap(blend,xx,yy,cv2.INTER_LINEAR,borderMode=cv2.BORDER_CONSTANT).astype(np.float32)/255; a[fmap<0]=0
        paint=cv2.remap(art,xx,yy,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
        out=np.round(out*(1-a[:,:,None])+paint*a[:,:,None]).astype(np.uint8)
    d,b=read_glb(raw); d,b=swap_image(d,b,Image.fromarray(out))
    path=work/"lettered.glb"; path.write_bytes(write_glb(d,b))
    return path

def refine(path,reference,work):
    s=trimesh.load(path,force="scene",process=False); m=next(iter(s.geometry.values()))
    v=np.asarray(m.vertices); uv=np.asarray(m.visual.uv); tex=np.array(m.visual.material.baseColorTexture.convert("RGB")); H,W=tex.shape[:2]
    p=np.column_stack((uv[:,0]*(W-1),(1-uv[:,1])*(H-1)))
    pos,mask=raster(p,np.zeros(len(v)),m.faces,np.column_stack((v,m.vertex_normals)),W,H)
    x=pos[:,:,0]*550+600; y=420-pos[:,:,1]*550; z=pos[:,:,2]; valid=mask>=0
    rgb=tex.astype(np.float32); r,g,b=rgb.transpose(2,0,1); lum=.299*r+.587*g+.114*b
    sat=(rgb.max(2)-rgb.min(2))/np.maximum(rgb.max(2),1)
    gold=(r>g*1.08)&(g>b*1.25)&(lum>65)&(sat>.25); white=(lum>115)&(sat<.27)
    rng=np.random.default_rng(32); noise=rng.normal(0,1,(H,W)).astype(np.float32)
    detail=np.clip(noise*2+cv2.GaussianBlur(noise,(0,0),2)*30,-12,12)
    sl=39+np.clip((lum-100)*.14,-16,26)+detail
    steel=np.stack((sl*1.08,sl*1.04,sl),2); gl=np.clip(.72*lum+43+detail,55,218)
    gold_rgb=np.stack((gl*1.22,gl*.83,gl*.36),2)
    post=(x<157)&(x>89)&(y<790)&(y>43)
    ring=post&(((y<119)|(y>719))|((y>125)&(y<145))|((y>155)&(y<189))|((y>450)&(y<488))|((y>652)&(y<679))|((y>698)&(y<718)))
    plate=(x<97)&(y>113)&(y<728); plate_edge=plate&((x<78)|(x>87))
    bolts=plate&(((x-77)**2+(y-218)**2<25**2)|((x-77)**2+(y-550)**2<25**2))
    bracket=(x>145)&(x<519)&(y>125)&(y<320)&~post
    chains=(((x>438)&(x<494))|((x>972)&(x<1037)))&(y>240)&(y<430)
    center=(x>635)&(x<805)&(y>168)&(y<316); end=(x>999)&(x<1151)&(y>181)&(y<249)
    new=rgb.copy()
    def apply(sel,arr):
        sel=sel&valid; new[sel]=arr[sel]
    apply((post|plate|bracket|end)&~gold,steel)
    apply((ring|plate_edge|bolts)&~gold,gold_rgb); apply(end&(x>1080)&~gold,gold_rgb)
    apply(chains&~gold,gold_rgb); apply(center&white,gold_rgb)
    sign=(x>250)&(y>300)&(y<710)&~chains&~center
    wood=sign&~gold&~white&(r>g*1.1)&(lum<100)
    apply(wood,np.stack((np.clip(r*1.15+5,0,255),np.clip(g*1.12+2,0,255),np.clip(b*1.06+1,0,255)),2))
    apply(sign&white,gold_rgb)
    ref=np.array(Image.open(reference).convert("RGB").resize((1248,1248),Image.Resampling.LANCZOS))
    M=cv2.getPerspectiveTransform(np.float32([[153,312],[279,312],[257,429],[211,484]]),np.float32([[161,429],[307,429],[285,568],[235,630]]))
    den=M[2,0]*x+M[2,1]*y+M[2,2]; den=np.where(abs(den)<1e-6,1e-6,den)
    rx=(M[0,0]*x+M[0,1]*y+M[0,2])/den; ry=(M[1,0]*x+M[1,1]*y+M[1,2])/den
    rm=cv2.remap(ref,rx.astype(np.float32),ry.astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE).astype(np.float32)
    canvas=np.zeros((840,1200),np.uint8)
    cv2.fillPoly(canvas,[np.array([[153,312],[278,312],[273,369],[258,429],[211,486],[174,446],[151,389]],np.int32)],1)
    shield=cv2.remap(canvas,x.astype(np.float32),y.astype(np.float32),cv2.INTER_NEAREST)>0
    rr,gg,bb=rm.transpose(2,0,1); good=(rr>gg*1.15)&(rr>bb*1.12)
    apply(shield&good,rm*.91); apply(shield&~good&~gold,np.stack((42+lum*.22,12+lum*.045,12+lum*.055),2))
    apply((x>150)&(x<202)&(y>430)&(y<656)&~shield&~gold,steel)
    fx=95+(x-97)*(78/58); fy=102+(y-50)*(86/70)
    fm=cv2.remap(ref,fx.astype(np.float32),fy.astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE).astype(np.float32)
    fr,fg,fb=fm.transpose(2,0,1); apply(post&(y<120)&(fr>fg*1.12)&(fg>fb*1.18),fm)
    for jx,jy,rad in [(632,412,9),(685,420,12),(728,415,12),(776,409,9)]:
        jewel=((x-jx)**2+(y-jy)**2<rad**2)&~gold&(lum<95)&(z>0)
        apply(jewel,np.stack((np.clip(35+lum*1.35,0,255),lum*.23,lum*.28),2))
    new=np.clip(new,0,255).astype(np.uint8)
    D,inds=distance_transform_edt(~valid,return_indices=True); pad=(D<=4)&~valid; iy,ix=inds
    new[pad]=new[iy[pad],ix[pad]]
    m.visual.material.baseColorTexture=Image.fromarray(new)
    c=m.triangles_center; cx=c[:,0]*550+600; cy=420-c[:,1]*550
    old=(((cx>515)&(cx<640))|((cx>800)&(cx<995)))&(cy>171)&(cy<260)
    m.update_faces(~old); m.remove_unreferenced_vertices()
    v2=m.vertices.copy(); px=v2[:,0]*550+600; py=420-v2[:,1]*550
    wx=np.clip((px-632)/13,0,1)*np.clip((806-px)/13,0,1); wy=np.clip((py-164)/17,0,1)*np.clip((297-py)/31,0,1)
    nz=m.vertex_normals[:,2]; shift=np.where(np.abs(nz)>.1,np.sign(nz),np.sign(v2[:,2]))
    v2[:,2]+=wx*wy*shift*.040*np.clip(np.abs(nz)*2.5,0,1); m.vertices=v2
    N=512; yy,xx=np.mgrid[0:N,0:N]; raw=np.random.default_rng(7).normal(0,1,(N,N)).astype(np.float32)
    hammered=cv2.GaussianBlur(raw,(0,0),2)*19+cv2.GaussianBlur(raw,(0,0),8)*48+raw*1.7
    l=62+hammered+2*np.sin(xx*.12); irontex=np.uint8(np.clip(np.stack((l*1.04,l,l*.96),2),0,255))
    l2=161+hammered*1.2; goldtex=np.uint8(np.clip(np.stack((l2*1.22,l2*.81,l2*.32),2),0,255))
    iron=PBRMaterial(name="Forged dark iron",baseColorTexture=Image.fromarray(irontex),metallicFactor=.62,roughnessFactor=.51)
    bronze=PBRMaterial(name="Antique gilded brass",baseColorTexture=Image.fromarray(goldtex),metallicFactor=.74,roughnessFactor=.37)
    def lathe(name,profile,material,sections=64):
        verts=[]; uvs=[]; faces=[]
        for j,(xp,rp) in enumerate(profile):
            for i in range(sections+1):
                a=i*2*np.pi/sections
                verts.append([(xp-600)/550,(420-215+rp*np.cos(a))/550,rp*np.sin(a)/550]); uvs.append([i/sections,j/max(1,len(profile)-1)])
        for j in range(len(profile)-1):
            for i in range(sections):
                a=j*(sections+1)+i; b=a+sections+1; faces.extend([[a,a+1,b],[a+1,b+1,b]])
        g=trimesh.Trimesh(vertices=np.array(verts),faces=np.array(faces),process=False,visual=TextureVisuals(uv=np.array(uvs),material=material))
        if np.mean(np.einsum("ij,ij->i",g.face_normals,g.triangles_center-np.column_stack((g.triangles_center[:,0],np.full(len(g.faces),(420-215)/550),np.zeros(len(g.faces))))))<0: g.invert()
        s.add_geometry(g,geom_name=name,node_name=name)
    lathe("Solid horizontal iron support",[(496,0),(496,19),(502,21),(1086,21),(1091,18),(1091,0)],iron)
    for xp,width in [(505,23),(1015,24),(1071,13)]:
        a=xp-width/2; b=xp+width/2
        lathe("Turned gold collar "+str(xp),[(a-1,20),(a,24),(a+3,27),(a+6,26),(b-6,26),(b-3,27),(b,24),(b+1,20)],bronze)
    out=work/"refined.glb"; s.export(out)
    return out

def variants(source,work,output):
    d,b=read_glb(source.read_bytes()); v=d["bufferViews"][d["images"][0]["bufferView"]]
    start=v.get("byteOffset",0); orig=Image.open(io.BytesIO(b[start:start+v["byteLength"]])).convert("RGB")
    a=np.array(orig.rotate(180)); s=2048/1248
    quads=[[(365,237),(1165,187),(1171,262),(371,310)],[(335,688),(1121,600),(1131,673),(345,761)]]
    W,H=1400,128; rect=np.float32([[0,0],[W-1,0],[W-1,H-1],[0,H-1]])
    clean=a.copy(); transforms=[]
    for q in quads:
        M=cv2.getPerspectiveTransform(np.float32(q)*s,rect); inv=np.linalg.inv(M)
        patch=cv2.warpPerspective(a,M,(W,H)); r,g,bl=patch.transpose(2,0,1).astype(int)
        mask=((r>105)&(g>70)&(r>g*.95)&(g>bl*1.2)).astype("uint8")*255
        mask=cv2.dilate(mask,np.ones((9,9),np.uint8)); mask[:4]=0; mask[-4:]=0
        rep=cv2.inpaint(patch,mask,7,cv2.INPAINT_TELEA); warped=cv2.warpPerspective(rep,inv,(2048,2048))
        wm=cv2.warpPerspective(mask,inv,(2048,2048))[:,:,None]/255.; clean=np.uint8(clean*(1-wm)+warped*wm); transforms.append(inv)
    tmp=output.with_suffix(".pending.zip")
    with zipfile.ZipFile(tmp,"w",zipfile.ZIP_DEFLATED,compresslevel=5) as archive:
        for key,name in NAMES.items():
            if key=="Sign_Pub": im=orig
            else:
                result=clean.copy()
                for inv in transforms:
                    overlay=Image.new("RGBA",(W,H)); draw=ImageDraw.Draw(overlay); font=ImageFont.truetype(FONT,99)
                    box=draw.textbbox((0,0),name,font=font); width=box[2]-box[0]; height=box[3]-box[1]
                    x=(W-width)/2-box[0]; y=(H-height)/2-box[1]
                    draw.text((x+3,y+4),name,font=font,fill=(35,14,3,255),stroke_width=2)
                    draw.text((x,y),name,font=font,fill=(240,192,104,255),stroke_width=1,stroke_fill=(174,117,49,255))
                    warp=cv2.warpPerspective(np.array(overlay),inv,(2048,2048)); alpha=warp[:,:,3:]/255.
                    result=np.uint8(result*(1-alpha)+warp[:,:,:3]*alpha)
                im=Image.fromarray(result).rotate(180)
            dd,bb=swap_image(copy.deepcopy(d),b,im)
            # Bake the mounting pivot into POSITION accessors; keep original geometry and all material slots.
            primitives=[p for mesh in dd["meshes"] for p in mesh["primitives"]]
            accessors=sorted(set(p["attributes"]["POSITION"] for p in primitives))
            mins=[dd["accessors"][i]["min"][0] for i in accessors]; shift=-min(mins)
            buf=bytearray(bb)
            for i in accessors:
                ac=dd["accessors"][i]; bv=dd["bufferViews"][ac["bufferView"]]
                if ac["type"]!="VEC3" or ac["componentType"]!=5126: raise RuntimeError("Unexpected POSITION layout")
                off=bv.get("byteOffset",0)+ac.get("byteOffset",0); stride=bv.get("byteStride",12)
                ar=np.ndarray((ac["count"],3),dtype="<f4",buffer=buf,offset=off,strides=(stride,4))
                ar[:,0]+=shift
                ac["min"]=ar.min(axis=0).astype(float).tolist(); ac["max"]=ar.max(axis=0).astype(float).tolist()
            dd["meshes"]=[{"name":key,"primitives":primitives}]; dd["nodes"]=[{"name":key,"mesh":0}]
            dd["scenes"]=[{"nodes":[0]}]; dd["scene"]=0
            data=write_glb(dd,bytes(buf)); p=work/(key+".glb"); p.write_bytes(data)
            mesh=trimesh.load(p,force="scene",process=False)
            if abs(mesh.bounds[0,0])>.0001 or mesh.extents[0]<1.8 or len(mesh.geometry)<3: raise RuntimeError("Invalid sign "+key)
            archive.writestr(key+".glb",data)
            print("SIGN_REBUILT",key,len(data),flush=True)
    with zipfile.ZipFile(tmp) as z:
        if sorted(z.namelist())!=sorted(k+".glb" for k in NAMES) or z.testzip(): raise RuntimeError("Bad sign pack")
    tmp.replace(output)

def main():
    p=argparse.ArgumentParser(); p.add_argument("native",type=pathlib.Path); p.add_argument("reference",type=pathlib.Path)
    p.add_argument("work",type=pathlib.Path); p.add_argument("output",type=pathlib.Path); a=p.parse_args()
    if sha(a.native)!=NATIVE_SHA: raise RuntimeError("Native source does not match the uploaded 512 GLB")
    a.work.mkdir(parents=True,exist_ok=True)
    print("NATIVE_SOURCE_VERIFIED",NATIVE_SHA,"REFERENCE",sha(a.reference),flush=True)
    # The verified runner reference is a cropped, non-square image.
    # The refinement stage normalizes it to its 1248x1248 projection canvas.
    if sha(a.reference)!="94c280fe48e53e9d651f4e1f870e33c63de91f00739240040ea96a2c9d379348":
        raise RuntimeError("Unexpected runner sign reference content")
    with Image.open(a.reference) as ref:
        if min(ref.size)<64: raise RuntimeError("Sign reference too small")
        print("REFERENCE_DIMENSIONS",ref.size,"normalizing to projection canvas",flush=True)
    variants(refine(fix_letters(a.native,a.work),a.reference,a.work),a.work,a.output)
    print("SHOP_SIGN_PACK_READY",a.output,sha(a.output),flush=True)
if __name__=="__main__": main()
