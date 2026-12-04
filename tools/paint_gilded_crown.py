import argparse
import base64
import io
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

from gilded_crown_texture_projection import Mesh, View, mask, padding, sample

# Target and reference pixel pairs for the six existing reconstructions.
# Each head view uses a 240x220 crop of a reference resized to 440 px wide.
HEADS={
'Bartender': [[119,15,119,5],[88,38,86,28],[152,35,151,26],[107,57,103,42],[135,58,135,42],[120,78,119,53],[123,88,120,66],[118,110,118,84],[93,83,94,68],[145,81,145,67],[111,129,111,108],[137,128,137,106]],
'Borin': [[120,14,132,46],[66,58,83,77],[181,58,180,79],[108,98,116,103],[151,99,150,104],[128,119,132,119],[129,139,133,132],[130,200,130,189],[84,131,104,130],[169,126,167,127],[91,166,105,167],[167,167,163,168]],
'Elira': [[119,14,129,46],[68,58,85,83],[165,54,175,81],[97,87,111,103],[138,87,146,103],[120,102,129,123],[117,123,131,136],[120,148,131,155],[80,105,97,118],[154,108,163,121],[165,149,167,164],[180,205,178,210],[107,170,115,180]],
'Kellan': [[126,14,118,40],[57,64,67,87],[175,61,173,88],[94,101,99,100],[139,100,138,100],[125,117,119,115],[118,140,118,133],[125,168,120,158],[75,124,82,121],[162,123,156,121],[101,177,105,173],[137,178,141,171]],
'Raven': [[119,14,110,47],[63,59,61,82],[164,55,155,80],[96,85,93,100],[139,86,130,101],[122,110,110,116],[118,128,110,132],[117,145,111,154],[74,110,78,117],[154,111,146,120],[86,176,76,177],[148,179,147,176],[116,194,113,183]],
'Thorn': [[128,14,103,39],[55,54,50,72],[190,54,151,77],[96,92,87,98],[144,95,124,98],[127,112,105,110],[123,132,107,126],[126,155,111,158],[75,120,72,114],[166,122,140,118],[103,171,86,163],[146,174,129,164]],
}
# Garment landmarks are spaced across the upper body, waist, knees and floor.
BODIES={
'Bartender':[[99,97,109,75],[205,97,192,76],[150,144,148,116],[99,190,106,168],[200,190,196,168],[149,207,148,195],[145,325,149,306],[93,328,91,303],[202,328,200,305],[113,416,105,393],[181,416,186,394],[103,470,100,440],[193,470,194,440],[42,246,42,230],[255,246,252,231]],
'Borin':[[84,105,85,111],[215,105,218,112],[150,158,155,161],[64,232,56,233],[239,232,250,234],[152,252,156,245],[87,296,98,286],[216,296,218,286],[83,343,105,337],[212,343,211,335],[86,420,102,407],[209,421,208,408],[91,493,95,476],[210,493,221,477],[150,355,155,340]],
'Elira':[[96,125,90,137],[210,124,212,136],[153,168,150,173],[49,240,68,238],[249,239,236,237],[151,261,152,244],[101,298,113,285],[192,299,200,284],[146,324,148,309],[130,370,136,360],[42,413,50,398],[255,414,260,400],[139,448,149,428],[103,487,118,474],[197,488,201,475]],
'Kellan':[[73,123,78,125],[222,123,222,125],[146,176,149,167],[62,247,62,242],[237,248,240,242],[150,266,150,239],[88,287,90,276],[212,290,211,276],[94,335,104,319],[207,337,199,321],[91,426,103,415],[211,426,203,415],[94,492,97,477],[202,492,200,477],[150,363,150,342]],
'Raven':[[88,115,83,124],[207,117,208,124],[151,154,143,150],[38,279,40,261],[258,280,258,265],[153,248,148,239],[107,294,105,277],[194,294,197,277],[153,321,149,309],[148,387,150,379],[75,415,70,393],[219,415,222,397],[108,489,106,478],[201,489,194,478],[148,495,150,470]],
'Thorn':[[69,140,72,131],[224,141,226,132],[157,171,151,155],[65,246,64,242],[236,246,239,242],[151,258,150,245],[94,294,92,282],[208,294,207,283],[91,345,98,328],[211,345,207,329],[93,424,104,407],[211,424,206,407],[94,487,101,478],[210,489,208,479],[150,360,151,338]],
}

def ref_points(points,w,offset):
    points=np.array(points,dtype=float)
    points[:,2]+=offset
    points[:,2:]*=w/(440 if offset else 300)
    return points

def mask_subject(picture,mp):
    rgb=sample(picture,mp).astype(float)
    height,width=picture.shape[:2]
    inside=(mp[...,0]>2)&(mp[...,0]<width-2)&(mp[...,1]>1)&(mp[...,1]<height-2)
    likely_background=(np.ptp(rgb,axis=2)<13)&(rgb.mean(axis=2)>139)
    return gaussian_filter((inside&~likely_background).astype(float),1.3)

def paint_character(path,name,picture,result_dir=None):
    mesh=Mesh(path)
    center=float(np.median(mesh.v[mesh.v[:,2]>mesh.v[:,2].max()-.18][:,1]))
    upper=float(mesh.v[:,2].max())
    head=View(mesh,240,220,[0,0,1],[1,0,0],825,center,upper+.014)
    body=View(mesh,300,530,[0,0,1],[1,0,0],490,center,upper+.028)
    before=head.image() if result_dir else None

    height,width=picture.shape[:2]
    mesh.upsample(2048)
    body_mask=mask(300,530,[(0,224),(299,224),(299,529),(0,529)],18)
    if name=='Bartender':
        apron=mask(300,530,[(112,114),(184,114),(202,238),(97,238)],13)
        body_mask=np.maximum(body_mask,apron)
    def garments(mp): return body_mask*mask_subject(picture,mp)*.89,mp
    body.paint(picture,ref_points(BODIES[name],width,0),garments,normal_floor=.38,distance=.0043)

    head_mask=mask(240,220,[(43,5),(205,5),(211,124),(198,191),(139,208),(101,208),(63,188),(42,122)],12)
    def skin_and_hair(mp): return head_mask*mask_subject(picture,mp)*.97,mp
    head.paint(picture,ref_points(HEADS[name],width,100),skin_and_hair,normal_floor=.62,distance=.0043)
    padding(mesh)
    changed=int(np.count_nonzero(mesh.touched))
    if changed<4000:
        raise RuntimeError(f'{name}: projection failed to cover the surface ({changed} texels)')
    if result_dir:
        before.save(result_dir/f'{name}_before.png')
        head.image().save(result_dir/f'{name}_after.png')
        body.image().save(result_dir/f'{name}_body.png')
    mesh.save(path)
    print(f'{name}: retouched {changed:,} texels',flush=True)

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('characters',type=Path)
    parser.add_argument('references',type=Path)
    parser.add_argument('--previews',type=Path)
    args=parser.parse_args()
    references=json.loads(args.references.read_text(encoding='utf-8'))
    if args.previews: args.previews.mkdir(parents=True,exist_ok=True)
    for name in HEADS:
        sources=list(args.characters.rglob(f'{name}.glb'))
        if len(sources)!=1:
            raise RuntimeError(f'{name}: expected one input GLB; got {len(sources)}')
        picture=np.asarray(Image.open(io.BytesIO(base64.b64decode(references[name]))).convert('RGB'))
        paint_character(sources[0],name,picture,args.previews)

if __name__=='__main__': main()
