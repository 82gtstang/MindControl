"""Validate the market GLBs in a shared export directory before Unreal imports them.

blender -b --python-exit-code 1 -P tests/market/validate.py -- market-assets
"""
from pathlib import Path
import json
import math
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_stalls

STALLS = ('Apothecary', 'Bakery', 'Produce', 'Textiles')
PROPS = ('Sapphire', 'Loaf')
SQUARE = ('RoyalFountain', 'Cascade', 'Cobbles', 'Flowers', 'Pennant')
PEOPLE = ('Apothecary', 'Weaver', 'Guard', 'Wayfarer', 'Magus', 'Ranger')


class Model:
    def __init__(self, path):
        self.name = path.stem
        raw = path.read_bytes()
        magic, version, size, length, kind = struct.unpack_from('<4sIII4s', raw)
        assert (magic, version, size, kind) == (b'glTF', 2, len(raw), b'JSON'), path
        self.doc = json.loads(raw[20:20+length])
        count, kind = struct.unpack_from('<I4s', raw, 20+length)
        self.buffer = memoryview(raw)[28+length:]
        assert kind == b'BIN\0' and count == len(self.buffer), path
        assert len(self.doc['meshes']) == 1, path

    def view(self, i):
        v = self.doc['bufferViews'][i]
        offset = v.get('byteOffset', 0)
        end = offset + v['byteLength']
        assert v['buffer'] == 0 and 0 <= offset < end <= len(self.buffer), self.name
        return self.buffer[offset:end]

    def read(self, i):
        a = self.doc['accessors'][i]
        fmt = struct.Struct('<' + {'SCALAR':'1','VEC2':'2','VEC3':'3','VEC4':'4','MAT4':'16'}[a['type']]
                            + {5121:'B',5123:'H',5125:'I',5126:'f'}[a['componentType']])
        view = self.view(a['bufferView'])
        offset = a.get('byteOffset', 0)
        stride = self.doc['bufferViews'][a['bufferView']].get('byteStride', fmt.size)
        assert a['count'] and stride >= fmt.size, (self.name,i)
        values = [fmt.unpack_from(view, offset+j*stride) for j in range(a['count'])]
        if a.get('normalized'):
            scale = {5121:255,5123:65535}[a['componentType']]
            return [tuple(x/scale for x in row) for row in values]
        return values

    def texture(self, ref):
        index = self.doc['textures'][ref['index']]['source']
        image = self.doc['images'][index]
        data = self.view(image['bufferView'])
        assert len(data)>256 and (data[:8] == b'\x89PNG\r\n\x1a\n' or data[:2] == b'\xff\xd8'), self.name

    def verify(self, actor):
        d = self.doc
        assert len(d.get('skins', [])) == int(actor), self.name
        node, = [v for v in d['nodes'] if v.get('mesh') == 0]
        if actor:
            assert node['skin'] == 0
            self.rig()
        primitives = d['meshes'][0]['primitives']
        assert primitives
        if actor and self.name not in ('Fair_Apothecary','Fair_Weaver'):
            role=self.name[5:]
            assert len(primitives)==2 and {d['materials'][part['material']]['name'] for part in primitives}=={'Brocade_'+role,'Visage_'+role}
            assert sum(d['accessors'][part['indices']]['count'] for part in primitives)<52000*3
        for part in primitives:
            attr = part['attributes']
            pos = self.read(attr['POSITION'])
            uv = self.read(attr['TEXCOORD_0'])
            assert len(uv) == len(pos) and 'NORMAL' in attr
            assert all(math.isfinite(v) for channel in (pos,uv) for row in channel for v in row)
            # Stonework uses repeating coordinates outside the unit square.
            assert all(max(axis) > min(axis) for axis in zip(*uv)), (self.name,'empty UV map')
            indices = self.read(part['indices'])
            assert part.get('mode',4) == 4 and len(indices)%3 == 0 and max(indices)[0] < len(pos)
            mat = d['materials'][part['material']]
            pbr = mat['pbrMetallicRoughness']
            if self.name == 'Market_Cascade':
                # Water deliberately uses a tinted, transmissive surface without a bitmap.
                assert mat['name'] == 'Mkt_SilverSpray' and len(pbr['baseColorFactor']) == 4
            else:
                self.texture(pbr['baseColorTexture'])
            if 'normalTexture' in mat:
                self.texture(mat['normalTexture'])
            if actor:
                self.skin(attr, pos, mat)
        print('MARKET_OK', self.name, flush=True)

    def skin(self, attr, pos, mat):
        count = len(self.doc['skins'][0]['joints'])
        joints, weights = self.read(attr['JOINTS_0']), self.read(attr['WEIGHTS_0'])
        assert len(pos) == len(joints) == len(weights)
        for js, ws in zip(joints, weights):
            assert max(js)<count and min(ws)>=0 and abs(sum(ws)-1)<.001, (self.name,'invalid weights')
        # Tailored costumes have their own coloured atlases. The two dyed
        # outfits must retain separate fabric and hair weights in glTF UV1.
        if self.name not in ('Fair_Apothecary','Fair_Weaver'):
            uv=self.read(attr['TEXCOORD_0'])
            if mat['name'].startswith('Visage_'):
                second=self.read(attr['TEXCOORD_1'])
                assert len(uv)==len(second)
                # The lid chart may move the sampled V ordinate only in two
                # small patches above the cheekbones. Keep hair and neck still.
                moved=[p for p,a,b in zip(pos,uv,second) if math.dist(a,b)>.00001]
                assert 6<len(moved)<len(pos)*.04, (self.name,len(moved))
                assert min(x for x,h,z in moved)<-.013 and max(x for x,h,z in moved)>.013
                assert all(1.04<h<1.085 and z>.025 for x,h,z in moved)
                assert all(0<=u<=1 and 0<=v<=1 for u,v in second)
            else:
                assert mat['name'].startswith('Brocade_')
                assert any(.25<v<.5 for u,v in uv) and any(v<.25 for u,v in uv)
            assert all(0<=u<=1 and 0<=v<=1 for u,v in uv)
            return
        assert mat['name'] == 'Market_Dye' and 'normalTexture' in mat
        dye = self.read(attr['TEXCOORD_1'])
        assert len(dye) == len(pos)
        cloth = hair = 0
        for (_,height,_), (u,v) in zip(pos,dye):
            assert 0 <= u <= 1 and 0 <= v <= 1 and u*v == 0
            if u > .5:
                assert .45 <= height <= .85, (self.name,'garment dye')
                cloth += 1
            if v > .5:
                assert height >= .965, (self.name,'hair dye')
                hair += 1
        assert min(hair,cloth)>len(pos)*.025 and hair+cloth<len(pos)*.85

    def check_arms(self, skin):
        # Recover the actual skinned bind frame, including the importer's
        # quarter-turn above the pelvis. Bare hands and gloves have different
        # finger axes. A rebake that changes either needs a new correction.
        joints = [self.doc['nodes'][i]['name'] for i in skin['joints']]
        bind = {}
        for name, m in zip(joints, self.read(skin['inverseBindMatrices'])):
            # Invert the column-major rigid transform at the joint origin.
            bind[name] = tuple(-sum(m[4*i+j]*m[12+j] for j in range(3)) for i in range(3))
        head, feet = bind['Head'], bind['Foot_L']
        assert head[1]-feet[1] > .9, (self.name, 'expected upright GLB')
        part = self.doc['meshes'][0]['primitives'][0]['attributes']
        vertices = self.read(part['POSITION'])
        ids, weights = self.read(part['JOINTS_0']), self.read(part['WEIGHTS_0'])
        for side, sign in (('_L', 1), ('_R', -1)):
            shoulder, elbow, wrist = (bind[k+side] for k in ('UpperArm', 'Forearm', 'Hand'))
            assert shoulder[1] > elbow[1] > wrist[1] and sign*(wrist[0]-shoulder[0]) > .1
            assert .33 < math.dist(shoulder, elbow)+math.dist(elbow, wrist) < .35
            assert bind['Toe'+side][2] > bind['Foot'+side][2]+.05
            hand = joints.index('Hand'+side)
            fingers = [point for point, js, ws in zip(vertices, ids, weights)
                       if hand in js and ws[js.index(hand)] > .95]
            tip = min(v[1] for v in fingers)
            tips = [v for v in fingers if v[1] < tip+.02]
            dx, dy = (sum(v[k] for v in tips)/len(tips)-wrist[k] for k in (0, 1))
            slope = .54 if self.name in ('Fair_Apothecary','Fair_Weaver') else .04
            assert dy < -.05 and abs(math.atan2(sign*dx, -dy)-slope) < .20, (self.name, side, dx, dy)

    def rig(self):
        d = self.doc
        skin = d['skins'][0]
        joints = set(skin['joints'])
        assert len(joints)==len(skin['joints'])==d['accessors'][skin['inverseBindMatrices']]['count']
        bones = {d['nodes'][i]['name'] for i in joints}
        hands = {'Hand_L','Hand_R'}
        assert hands | {'Pelvis','Spine','Chest','Head','Forearm_L','Forearm_R'} <= bones
        self.check_arms(skin)
        clips = {a['name']:a for a in d['animations']}
        for name, expected in [('Walk_Fast_Loop',28/30), ('Serve_Drinks',102/30)]:
            anim = clips[name]
            active = set()
            start, end = math.inf, -math.inf
            for channel in anim['channels']:
                target = channel['target']
                assert target['node'] in joints
                sampler = anim['samplers'][channel['sampler']]
                times = [v for v, in self.read(sampler['input'])]
                q = self.read(sampler['output'])
                span = 3 if sampler.get('interpolation') == 'CUBICSPLINE' else 1
                assert len(times)*span==len(q) and all(a<b for a,b in zip(times,times[1:]))
                assert all(math.isfinite(value) for row in q for value in row)
                start, end = min(start,times[0]), max(end,times[-1])
                if name == 'Walk_Fast_Loop':
                    assert q[:span] == q[-span:], (self.name, target, 'walk seam')
                if target['path'] != 'rotation':
                    continue
                q = q[span//2::span]  # Only values are quaternions, not the tangents.
                assert all(abs(math.hypot(*row)-1.)<.002 for row in q)
                if len(times)>2 and any(math.dist(q[0],row)>.0001 for row in q):
                    active.add(d['nodes'][target['node']]['name'])
            # Constant and optimized channels may have a shorter range than the clip.
            assert abs(end-start-expected)<.04, (self.name,name,'clip duration',start,end)
            assert hands<=active, (self.name,name,'missing hand motion')
            if name=='Walk_Fast_Loop':
                assert {'Thigh_L','Thigh_R','Shin_L','Shin_R'}<=active


def main(root):
    atlas = {}
    for role in STALLS+PROPS:
        check_stalls.inspect(root/('Market_'+role+'.glb'),role in STALLS,atlas)
    assert len(atlas)==2
    for label in SQUARE:
        Model(root/('Market_'+label+'.glb')).verify(False)
    for label in PEOPLE:
        Model(root/('Fair_'+label+'.glb')).verify(True)
    print('MARKET_VALIDATION_COMPLETE',len(STALLS+PROPS+SQUARE+PEOPLE),flush=True)


if __name__ == '__main__':
    main(Path(sys.argv[sys.argv.index('--')+1]).resolve())
