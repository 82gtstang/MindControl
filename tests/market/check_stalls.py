"""python tests/market/check_stalls.py <GLB directory>
Read exported buffers directly to test artist-to-runtime scale, mip-safe embedded
texture reuse, triangular surfaces, and the reserved vendor and handoff volumes.
"""
from hashlib import sha256
from pathlib import Path
import json
import math
import struct
import sys


def inspect(path, stall, atlas):
    raw=path.read_bytes()
    magic,version,total,jlen,jtag=struct.unpack_from('<4sIII4s',raw)
    assert (magic,version,total,jtag)==(b'glTF',2,len(raw),b'JSON')
    d=json.loads(raw[20:20+jlen])
    buf=memoryview(raw)[28+jlen:]
    assert len(d['nodes'])==len(d['meshes'])==1, path
    assert not {'translation','rotation','scale','matrix'}.intersection(d['nodes'][0]),path

    def view(i):
        item=d['bufferViews'][i]
        start=item.get('byteOffset',0)
        return buf[start:start+item['byteLength']]

    def unpack(i):
        item=d['accessors'][i]
        fmt='<'+{'VEC3':'3','VEC2':'2','SCALAR':''}[item['type']]+{5121:'B',5123:'H',5125:'I',5126:'f'}[item['componentType']]
        data=view(item['bufferView'])
        offset=item.get('byteOffset',0)
        stride=d['bufferViews'][item['bufferView']].get('byteStride',struct.calcsize(fmt))
        return [struct.unpack_from(fmt,data,offset+j*stride) for j in range(item['count'])]

    for image in d['images']:
        data=view(image['bufferView'])
        assert image['mimeType']=='image/png' and struct.unpack_from('>II',data,16)==(1024,1024),path
        digest=sha256(data).digest()
        assert atlas.setdefault(image['name'],digest)==digest, 'Inconsistent atlas across meshes'
    assert 1<=len(d['materials'])<=4,path
    if stall:
        assert any(m['name']=='RavenBazaar_Lantern' and max(m['emissiveFactor'])>.75 for m in d['materials'])
    vertices=[]
    count=0
    for prim in d['meshes'][0]['primitives']:
        assert prim.get('mode',4)==4
        pos=unpack(prim['attributes']['POSITION'])
        vertices.extend(pos)
        uv=unpack(prim['attributes']['TEXCOORD_0'])
        assert len(uv)==len(pos)
        assert all(0<u<1 and 0<v<1 for u,v in uv)
        ids=unpack(prim['indices'])
        count+=len(ids)//3
        for i in range(0,len(ids),3):
            a,b,c=[pos[k] for (k,) in ids[i:i+3]]
            u,v,w=(x-y for x,y in zip(b,a))
            r,s,t=(x-y for x,y in zip(c,a))
            area=(u*s-v*r)**2+(w*r-u*t)**2+(v*t-w*s)**2
            assert area>1.e-21,(path,'collapsed triangle',a,b,c)
            if stall:
                # GLB X points across the counter, Y points up, Z faces the buyer.
                x,y,z=zip(a,b,c)
                if min(x)>.45 or max(x)<-.45:
                    continue
                assert min(y)>2.04 or min(z)>.254 or max(z)<-.51, (path,'blocked vendor',a,b,c)
                assert min(y)>1.98 or max(y)<.945 or min(z)>1.39 or max(z)<-.49, (path,'blocked gesture',a,b,c)
    assert all(math.isfinite(v) for point in vertices for v in point)
    low=tuple(map(min,zip(*vertices)))
    high=tuple(map(max,zip(*vertices)))
    if stall:
        assert count<22000,(path,count)
        assert math.dist(low,(-1.76,0,-1.6))<.001 and math.dist(high,(1.76,3.30,1.34))<.001,(path,low,high)
    elif path.stem=='Market_Sapphire':
        assert abs(low[1]+.051)<.001 and abs(high[1]-.089)<.001
    else:
        assert math.dist(low,(-.12,-.045,-.06))<.001 and math.dist(high,(.12,.045,.06))<.001
    print(path.name,count,'triangles',len(d['materials']),'slots')


if __name__=='__main__':
    atlas={}
    for i,suffix in enumerate(('Apothecary','Bakery','Produce','Textiles','Sapphire','Loaf')):
        inspect(Path(sys.argv[1])/('Market_'+suffix+'.glb'),i<4,atlas)
    assert len(atlas)==2
