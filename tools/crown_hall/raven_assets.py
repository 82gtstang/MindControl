"""Stream audited Blender GLBs to the existing RH01 bake in local floor space.
Set RAVENHOLLOW_ASSETS to the package root, or put it in RavenhollowAssets.
Do not use studio-only structural geometry as a second static collision body.
"""
from pathlib import Path
import bpy, hashlib, json, os, struct, tempfile
import numpy as np
import court_finishes, central_plan, prop_refine, object_index

def digest(data):
    return hashlib.sha256(data).hexdigest()

def require(test, reason):
    if not test:raise ValueError(reason)

def load():
    folder=Path(__file__).resolve().parent/'RavenhollowAssets'
    if 'RAVENHOLLOW_ASSETS' not in os.environ and not folder.exists():return None
    return Catalog(Path(os.environ.get('RAVENHOLLOW_ASSETS',folder)))

def extent(v):
    lo=np.min(v,0);hi=np.max(v,0)
    return np.array([(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,lo[2]]),hi-lo

def treatment(name,mat):
    key=name[6:].strip(' |')
    if key in court_finishes.GLAZE:return court_finishes.treatment(key)
    if max(mat.get('emissiveFactor',[0]))>0:return 122
    v=court_finishes.treatment(key)
    if v:return v
    for words,kind in [('gold brass gild rivet burnished','brass'),('iron steel tin pewter','iron'),
                       ('timber oak wood','oak'),('linen','linen')]:
        if any(s in key.lower() for s in words.split()):return court_finishes.treatment(kind)
    return 0

def bitmap(blob):
    # Blender converts sRGB to scene-linear on access. Use the actual UV map,
    # multiply by the glTF factor in linear space, then encode for RH01.
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'base.png'
        p.write_bytes(blob)
        im=bpy.data.images.load(str(p),check_existing=False)
        try:
            w,h=im.size
            require(w*h>0,'unreadable map')
            pix=np.empty(w*h*4,'f')
            im.pixels.foreach_get(pix)
            return pix.reshape(h,w,4)[::-1,:,:3].copy()
        finally:bpy.data.images.remove(im)

def sample(image,uv,factor):
    h,w,_=image.shape
    xy=uv*[w,h]-.5
    a=np.floor(xy).astype(int)
    x,y=a.T
    u,v=(xy-a).T[:,:,None]
    s=image[y%h,x%w]*(1-u)+image[y%h,(x+1)%w]*u
    t=image[(y+1)%h,x%w]*(1-u)+image[(y+1)%h,(x+1)%w]*u
    rgb=np.clip((s*(1-v)+t*v)*factor,0,1)
    return np.rint(255*np.where(rgb<.0031308,rgb*12.92,1.055*rgb**(1/2.4)-.055)).astype('u1')

def fixed(code,p):
    # Whitelist fixed trim in the local frames in working_parts.py. Check
    # every corner, to exclude a long triangle that would cross the opening.
    x,y,z=p.T
    if code=='02-01':return (abs(x)>2.09)&(abs(x)<2.61)&(y>-12.4)&(y<-12.11)&(z>.15)&(z<.66)
    if code=='02-19':return (abs(abs(x+5.65)-1.023)<.056)&(z>.78)
    if code=='06-02':return (y>-3.61)&((abs(x+1)>1.825)|(z>2.64))
    if code=='06-03':return (abs(abs(y-4.60)-1.022)<.056)&(z>.8)
    if code=='08-11':return ((abs(abs(y+3)-.764)<.024)&(z>.042)&(z<.06))|((abs(abs(y+3)-2.04)<.305)&(z>1.74))
    if code=='08-19':return (abs(abs(y+10.15)-.87)<.044)&(z>.05)&(z<4.4)
    if code=='13-11':return (abs(y+21)<1.27)&(z>.031)&(z<.072)
    if code=='13-17':return (abs(abs(y+55)-4.06)<.09)&(z>.198)
    raise ValueError('Unexpected host '+code)

def xyz(a):
    return a[:,[0,2,1]]*[1,-1,1]

ATLAS=4096
PAINT=160 # Neutral vertex shade under a textured prop, before baked light.

def read(raw,code,textured=False):
    # Strict static profile emitted by the Blender GLB exporter. Support the
    # coffer hinge hierarchy, rejecting unhandled transforms rather than guessing.
    magic,ver,size,n,kind=struct.unpack_from('<4sIII4s',raw)
    require((magic,ver,size,kind)==(b'glTF',2,len(raw),b'JSON'),code)
    doc=json.loads(raw[20:20+n])
    data=memoryview(raw)[28+n:]
    def buf(i):
        v=doc['bufferViews'][i]
        require('byteStride' not in v and v['buffer']==0,code)
        a=v.get('byteOffset',0)
        return data[a:a+v['byteLength']]
    def acc(i):
        a=doc['accessors'][i]
        return np.frombuffer(buf(a['bufferView']),dtype={5126:'<f4',5121:'u1',5123:'<u2',5125:'<u4'}[a['componentType']],
                  offset=a.get('byteOffset',0)).reshape(a['count'],-1)
    images={};parts=[]
    def visit(i,off):
        node=doc['nodes'][i]
        require(not {'matrix','rotation','scale','skin'}.intersection(node),code+' unsupported node')
        off=off+node.get('translation',[0,0,0])
        for child in node.get('children',[]):visit(child,off)
        if 'mesh' not in node:return
        for q in doc['meshes'][node['mesh']]['primitives']:
            require(q.get('mode',4)==4,code)
            a=q['attributes'];uv=acc(a['TEXCOORD_0'])
            co=xyz(acc(a['POSITION'])+off);norm=xyz(acc(a['NORMAL']))
            tri=acc(q['indices']).reshape(-1,3)
            mat=doc['materials'][q['material']]
            b=mat['pbrMetallicRoughness']
            im=doc['textures'][b['baseColorTexture']['index']]['source']
            if textured:
                # The picture lives in the floor atlas. Keep the map coordinates.
                require(uv.min()>=0 and uv.max()<=1 and len(uv)==len(co),code+' atlas coordinates')
                color=uv.astype('f8')
            else:
                if im not in images:images[im]=bitmap(buf(doc['images'][im]['bufferView']))
                color=sample(images[im],uv,b.get('baseColorFactor',[1]*4)[:3])
            parts.append((co,norm,tri,color,treatment(mat['name'],mat)))
    for i in doc['scenes'][doc.get('scene',0)]['nodes']:visit(i,np.zeros(3))
    return parts

class Catalog:
    def __init__(self,root):
        self.root=root
        props=json.loads((root/'Ravenhollow.json').read_text(encoding='utf8'))['props']
        items=json.loads((root/'verification.json').read_text(encoding='utf8'))['items']
        self.layout={p['code']:p for p in props}
        self.audit={p['id']:p for p in items}
        require(central_plan.AREA_FACTOR==15 and len(items)==len(props)==len(self.audit)==368 and
                self.layout.keys()==self.audit.keys()==object_index.titles.keys(),'Inventory mismatch')
        self.bays={}
    def place(self,level,n,x,y):
        self.bays.setdefault(f'{level:02}-{n:02}',[]).append([x,y,.015])
    def prepare(self,level,groups):
        self.level=level
        self.rows={}
        for code,p in self.layout.items():
            if p['level']!=level:continue
            require(p['title']==object_index.titles[code] and code.startswith(f'{level:02}-'),code+' title')
            name=object_index.title(level,int(code[-2:]))
            origin,size=extent(groups[name][0])
            if code=='05-03':origin[2]=.016
            if code=='13-01':
                require(self.audit[code]['sha256']=='63e8fdb9d72ab2019b0f5627cf5c48d6fb112e5c810ce322eb27afc2bdb15475','Check newer piano before merging R4')
                require(np.allclose(p['origin'],[259.6,96.785,0],atol=.00001,rtol=0) and np.allclose(p['design'],[2.048157,2.53,2.38974],atol=.00001,rtol=0),'R4 placement')
                origin=np.array(p['origin'])
            elif p['host']:origin=np.array(p['origin'])
            else:require(np.allclose(origin,p.get('original_origin',p['origin']),atol=.0001,rtol=0) and
                         np.allclose(size,p['design'],atol=.0001,rtol=0),code+' layout changed')
            paired={'12-04': ('4133f7e9c560382937a7b43353b8c55d2379fd5ac0bafb58eac0ff17d6fe7f10', [5.25, 9.34, 6.101556515695522], [[-5.25, 9.34, 6.101556515695522]]), '12-09': ('eb59ee2cc58d87220343896a5a18f5363b1827f83e611730b9a5b2f28a061a90', [3.89717960357666, 6.25, 0.021], [[-3.89, 6.25, 0.021], [-2.53, 7.14, 0.68], [2.53, 7.14, 0.68]]), '12-24': ('5f149bbf340d9f81dc827ba60cca74553aeffd32bd42f0cbeca360c9e52e1dfd', [3.04, 10.0845, 2.105], []), '12-25': ('f701714bcc505fa0395ad98d46512989ada2a178d0cad94b1a4e0ec65a82d842', [13.0, 14.2955, 0.645], []), '15-03': ('6cca0c58d06fd48ee0a4143ea10e0eb8f95fd8c43742ceca406df0dc98fefcbf', [10.450000762939453, 14.106177925765515, 3.7011399269104004], [])}
            paired['01-06']=('8a3045fba0fd7a36be04688e12dfd558778dccb0b82b42bbbb02f118d102bd52', [-2.740000009536743, -2.5684690475463867, 0.99], [])
            paired['10-18']=('7069c79dc321a9472f99b52f5a5a432a59c3504761a4613a9319d2f205be164e', [-7.081999897003174, 2.4630000133514405, 0.8870000052452087], [])
            paired['06-17']=('ef257f5c3435e8a3abf7d65227bea4f002d5329694791ef3d0c96775f38e07a5', [6.0226861763000485, -1.5361124515533446, 0.7816219804496766], [])
            paired['16-22']=('352b12036ba87b6d0afd11cb54530a63f0d621df0b3a57b99a30d88b685cee83', [7.595, -11.591, 0.94], [])
            paired['07-02']=('3958dab6e9814ade2f0fc7f7700144e481db139146b702a7699b51c77f748dc3', [-7.567982940673828, 9.517341636657715, 0.003], [])
            paired['07-13']=('1d34bc60bb464cc3a981348a7505cb6abafd81f734f583ddc766b428627c249c', [-7.248000144958496, 8.16100025177002, 0.003], [])
            paired['13-03']=('1187bf18b2846837e5f5ecba965b567a6776719b918ce1d15feff3bba3c45277', [-249, 5, 0.0019], [])
            paired['10-20']=('3de2361616439dd15e35d2ee8a543b4ee453b9241d6f85713aebe06aaaf091be', [2.148, 4.168, 0.003], [])
            paired['14-10']=('93d90f0ef885a26cc3992c0719c9d94294a8c5e2f2852d9a16b4ba22da3a96f3', [11.359999656677246, -4.260000228881836, 0.036], [])
            paired['14-11']=('bdc39575ec7bc3737353af3be756fd5d6055d6a07560a9a63d2f0bee7ff4030e', [11.359999656677246, -4.260000228881836, 1.1220482], [])
            paired['14-12']=('ef8ff07bf36f15b0005c8bd4e3818d1c5c410b7a8127fbd296448e75234e459b', [13.550999641418457, -4.394999980926514, 0.036], [])
            paired['01-15']=('6c2c39125531ce004a4d41ea5b6fa6512d3ce51336b165825cb288f716c67380', [-0.6495255827903748, 6.489999771118164, 0.65493596], [])
            paired['14-08']=('ece6d2cc0facf512fd9c34aa101e30f7427c0b9ef08b34219720b05ab2fdbede', [-15.950416564941406, 11.494012832641602, 0.003], [])
            paired['09-04']=('97f01e7e23513cf0f6ce334fbf2409fabaaf52cdc59580b4353df802d83f006d', [-2.178, -3.396, 0.003], [])
            paired['01-09']=('3707cf1f20bc8eb22e25d3f782ed14db5c1f489da7a5bfabbb096d1f9f812363', [-6.050000190734863, -5.61400032043457, 0.003], [])
            paired['12-01']=('c2156e398b916532cde59e962e875caf84b659cd316dc1537aebf4c602bcea73', [0, 8.336395263671875, 0.707], [])
            paired['10-01']=('12b5c1fb0c643d4204f29b8214f4f279b92d3b93b7f41fc7dde31fb9759ee75f', [-4.743, 6.995357265651226, 0.861], [])
            paired['10-02']=('85675ac960323656070192f2a44852a4f6a2b1741c9133b580130e9c179c8b6d', [-7.105, 6.990031098902225, 0.861], [])
            paired['10-03']=('286736227410fd9784cff01fccafef08aaa46907026814e452c5c5fb86c3b951', [-2.3810000000000002, 6.990912219464779, 0.861], [])
            paired['12-08']=('d8a4d642ac466faab0ec28d8d6154822d8e4275bc6798dfa2640e8e78bc7b471', [2.2709999084472656, 11.84672737121582, 0.003], [])
            paired['12-18']=('f2e27fc7833c1b242192bd3aaa362fa6e01254f3173107af2f8ea7de74878e98', [15.130000114440918, 7.539999961853027, 0.036], [])
            paired['12-24']=('26879657e8e2fafae3c0b80e664f867a9b6c9af16e619da748bddbc99cf1f415', [3.04, 10.0845, 2.105], [])
            paired['12-25']=('652df84617a72cbce6f928b6825a3d99e25834976388ab4197c6062be51eb5b0', [13, 14.308, 0.645], [])
            paired['07-24']=('99aac2ad4e23ab8b14e6ea55f5b591467bbc5fe64c79e78741a7f58985136428', [9.374421119689941, -6.27150055, 0.88485], [])
            paired['07-16']=('e93029e3bd2a8bbdbbf5b9d0fe57227aab40839180eaa20b1af825f3d7773b76', [-11.826000213623047, -6.422999858856201, 0.003], [])
            paired['10-13']=('83de2943f4f5b3f1556b558e5b1d730da9b88e34403e2366a6fd3337bfb2532e', [-6.29, 4.28055755, 0.67772812], [])
            paired['10-14']=('56334e8da78a66efbd6f10dc587943b89645da0740b7e49db196f00459b18dc5', [4.821, 4.598, 1.1895], [])
            if code in paired:
                # A repainted model keeps the space and origin of the model whose placement was checked.
                placed=self.audit[code].get('placement_sha256',self.audit[code]['sha256'])
                require((placed,p['origin'],p['architecture'])==paired[code],code+' unverified court geometry')
                origin=np.array(p['origin'])
            elif 'original_origin' in p:
                require(code in {'14-10','14-11','14-12','11-15','11-17','12-01'} and np.allclose(np.array(p['original_origin'][:2])+[0,.257 if code in {'11-15','11-17'} else 0],p['origin'][:2]),code+' unexpected anchor')
                origin=np.array(p['origin'])
            bays=self.bays.pop(code,[])
            if code=='12-18':
                require(len(bays)==4 and np.allclose(bays,p['studio_bays'],atol=.0001,rtol=0),code+' studio bay changed')
                require(np.allclose(p['bays'],[[x+dx,y+dy,h] for (x,y,z),(dx,dy,h) in zip(bays,[(0,0,.026),(0,0,.026),(0,0,.026),(0,0,.008)])],atol=.0001,rtol=0),code+' bay contact height')
                bays=p['bays']

            if code=='12-08':
                require(len(bays)==4 and np.allclose(bays,p['studio_bays'],atol=.0001,rtol=0),code+' studio bay changed')
                require(np.allclose(p['bays'],[[x,y,h] for (x,y,z),h in zip(bays,[.026,.026,.008,.026])],atol=.0001,rtol=0),code+' bay contact height')
                bays=p['bays']

            if code=='01-09':
                require(len(bays)==4 and np.allclose(bays,p['studio_bays'],atol=.0001,rtol=0),code+' studio bay changed')
                require(np.allclose(p['bays'],[[x,y,.008] for x,y,z in bays],atol=.0001,rtol=0),code+' bay contact height')
                bays=p['bays']

            if code=='14-08':
                require(len(bays)==5 and np.allclose(bays,p['studio_bays'],atol=.0001,rtol=0),code+' studio bay changed')
                require(np.allclose(p['bays'],[[x,y,.008] for x,y,z in bays],atol=.0001,rtol=0),code+' bay contact height')
                bays=p['bays']

            if code=='14-12':
                require(len(bays)==5 and np.allclose(bays,p['studio_bays'],atol=.0001,rtol=0),code+' studio bay changed')
                require(np.allclose(p['bays'],[[x,y,.008] for x,y,z in bays],atol=.0001,rtol=0),code+' bay contact height')
                bays=p['bays']

            require(len(bays)==len(p['bays']) and np.allclose(bays,p['bays'],atol=.0001,rtol=0),code+' bays')
            self.rows[code]=(name,origin,bays)
        require(not self.bays,'Unmatched bay')
    def align_collision(self,boxes):
        metadata=json.loads((self.root/'Ravenhollow.json').read_text(encoding='utf8'))
        for rec in metadata.get('review_collision',[]):
            code=rec['code']
            if self.layout[code]['level']!=self.level:continue
            def native(coords):
                x,y,z,w,d,h=coords
                return np.array([-y,-x,z,d,w,h])*100
            matches=[j for j,b in enumerate(boxes) if np.max(np.abs(native(rec['old'])-b[:6]))<.01]
            require(len(matches)==1 and boxes[matches[0]][6]==0,code+' changed collider')
            boxes[matches[0]]=tuple(native(rec['new']))+(0,)
    def emit(self,groups,vertices,indices):
        top=self.level==16
        report=[]
        self.skins=[]
        for code,(name,origin,bays) in self.rows.items():
            row=self.audit[code];p=self.layout[code]
            require(not row['errors'] and row['uvs'] and row['base_color_maps'] and row['reference_sha256'],code+' audit')
            raw=(self.root/'Models'/row['file']).read_bytes()
            require(digest(raw)==row['sha256'],code+' modified since audit')
            cell=p.get('atlas')
            parts=read(raw,code,bool(cell))
            shift=np.array(p.get('review_shift',[0,0,0]),dtype='f8')
            foot,size=extent(np.concatenate([s[0] for s in parts]))
            require(np.allclose(size,p['size'],atol=.001,rtol=0) and
                    np.allclose(size,np.array(row['catalog_m'])[[0,2,1]],atol=.001,rtol=0),code+' size')
            instances=[]
            for mount in [origin.tolist()]+bays+p.get('architecture',[]):
                start=len(indices)//3
                for co,norm,tri,rgb,finish in parts:
                    v=co-foot+mount+shift
                    if p['host']:tri=tri[fixed(code,v)[tri].all(axis=1)]
                    if not len(tri):continue
                    q=v[tri];cross=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0])
                    planes=np.argmax(np.abs(cross[:,[1,0,2]]),axis=1)
                    valid=np.linalg.norm(cross,axis=1)>2e-10
                    sign=-1 if top else 1
                    pos=v[:,[1,0,2]]*[sign*100,sign*100,100]
                    n=norm[:,[1,0,2]]*[sign,sign,1]
                    if cell:
                        # The last field carries atlas coordinates in place of a projection plane.
                        uv=(rgb*cell[2]+cell[:2])/ATLAS
                        data=[(*a,*b,PAINT,PAINT,PAINT,finish,tuple(c)) for a,b,c in zip(pos.tolist(),n.tolist(),uv.tolist())]
                        for face in tri[valid].tolist():
                            for k in face:indices.append(vertices.setdefault(data[k],len(vertices)))
                        continue
                    data=[(*a,*b,*c,finish) for a,b,c in zip(pos.tolist(),n.tolist(),rgb.tolist())]
                    for face,plane in zip(tri[valid].tolist(),planes[valid].tolist()):
                        for k in face:indices.append(vertices.setdefault(data[k]+(plane,),len(vertices)))
                count=len(indices)//3-start
                if cell:self.skins.append((start,count))
                require(count>0 and (not p['host'] or count<row['triangles']),code+' static surface selection')
                instances.append(dict(origin=mount,first_triangle=start,triangles=count))
            report.append(dict(code=code,sha256=row['sha256'],host=p['host'],size=size.tolist(),instances=instances[:1+len(bays)],architecture=instances[1+len(bays):]))
            del groups[name]
        groups.pop('Great rooms | Furnished bays',None)
        self.report=report
    def split(self,target,vertices):
        """Move textured props out of the vertex-colour mesh after light is baked.
        RT01 holds position, normal, atlas UV, light and finish code."""
        if not self.skins:return
        raw=target.read_bytes()
        magic,n,t,b=struct.unpack_from('<4sIII',raw)
        require(magic==b'RH01' and n==len(vertices) and len(raw)==16+28*n+12*t+28*b,target.name+' layout')
        rec=np.frombuffer(raw,'u1',28*n,16).reshape(n,28)
        tri=np.frombuffer(raw,'<u4',3*t,16+28*n).reshape(-1,3)
        skin=np.zeros(t,bool)
        for a,k in self.skins:skin[a:a+k]=True
        ids,face=np.unique(tri[skin],return_inverse=True)
        keys=list(vertices)
        uv=np.array([keys[i][10] for i in ids.tolist()],dtype='<f4')
        require(uv.shape==(len(ids),2) and uv.min()>=0 and uv.max()<=1,target.name+' atlas range')
        out=np.concatenate([rec[ids,:24],uv.view('u1').reshape(-1,8),rec[ids,24:]],axis=1)
        name='Props16.bin' if target.name=='Hall.bin' else target.name.replace('Floor','Props')
        target.with_name(name).write_bytes(struct.pack('<4sIII',b'RT01',len(ids),int(skin.sum()),0)+
                                          out.tobytes()+face.reshape(-1).astype('<u4').tobytes())
        rest,face=np.unique(tri[~skin],return_inverse=True)
        target.write_bytes(struct.pack('<4sIII',b'RH01',len(rest),int((~skin).sum()),b)+rec[rest].tobytes()+
                           face.reshape(-1).astype('<u4').tobytes()+raw[16+28*n+12*t:])
        before=np.concatenate([[0],np.cumsum(skin)])
        for item in self.report:
            for inst in item['instances']+item['architecture']:
                a=inst['first_triangle'];painted=bool(skin[a])
                inst['first_triangle']=int(before[a] if painted else a-before[a])
                if painted:inst['file']=name
        print(name,len(self.skins),'textured placements',len(ids),'vertices',int(skin.sum()),'triangles;',
              target.name,len(rest),'vertices remain',flush=True)
    def receipt(self,target):
        b=target.read_bytes()
        target.with_suffix('.assets.json').write_text(json.dumps(dict(level=self.level,bin_sha256=digest(b),
                    items=self.report),indent=1),encoding='utf8')
