import argparse
import base64
import io
import json
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, gaussian_filter, map_coordinates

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

# Cover the visible rear-hair fringe without repainting the already aligned eyes and skin.
# The inset defines the part of the head that should be protected.
HAIR_EDGES = {
    'Borin': (
        [(48,87),(54,55),(79,22),(106,8),(150,6),(175,25),(187,60),(188,89),(180,120),(172,132),(159,109),(164,76),(157,62),(88,64),(82,97),(84,124),(66,133),(55,114)],
        [(57,66,84,85),(177,66,178,91),(83,26,102,59),(159,23,163,57)],
        [(87,64),(100,48),(135,42),(157,47),(178,62),(189,91),(182,121),(164,133),(162,86),(145,83),(112,83),(105,112),(91,111),(79,87)],
    ),
    'Elira': (
        [(54,92),(59,53),(85,21),(117,7),(144,12),(168,35),(182,60),(181,98),(171,120),(179,148),(199,177),(207,214),(171,215),(160,186),(158,158),(147,131),(153,101),(157,70),(147,58),(96,63),(83,88),(83,114),(70,127)],
        [(65,67,87,90),(173,65,172,88),(89,19,110,53),(152,25,157,55),(178,168,173,166),(193,199,183,201)],
        [(100,54),(125,42),(152,48),(170,62),(180,96),(174,119),(170,144),(186,169),(194,213),(170,214),(155,175),(151,142),(156,93),(146,75),(113,75),(103,95),(100,131),(87,121),(82,101),(82,76)],
    ),
    'Kellan': (
        [(46,86),(47,59),(65,31),(96,10),(140,7),(167,24),(185,49),(190,83),(177,114),(158,139),(151,123),(163,100),(159,72),(145,55),(99,50),(77,66),(79,91),(89,117),(76,138),(60,115)],
        [(51,75,69,91),(180,74,170,92),(83,21,91,56),(152,22,150,56)],
        [(82,50),(102,36),(130,35),(161,49),(176,66),(177,98),(164,133),(147,140),(154,113),(151,70),(133,58),(100,60),(88,74),(92,115),(96,140),(76,122),(65,94),(67,69)],
    ),
    'Raven': (
        [(42,66),(64,34),(83,15),(121,7),(151,15),(169,40),(182,64),(188,101),(177,130),(177,154),(191,174),(182,202),(153,203),(144,179),(153,149),(153,121),(156,93),(152,67),(139,48),(95,49),(84,70),(83,112),(91,144),(90,171),(83,195),(58,194),(54,173),(65,143),(64,113),(50,100)],
        [(50,73,62,90),(177,73,150,86),(76,23,77,61),(149,23,142,58),(64,147,63,165),(177,151,153,163)],
        [(66,75),(82,53),(105,43),(134,48),(154,66),(165,92),(161,110),(161,137),(171,166),(171,204),(145,208),(138,178),(142,148),(142,108),(137,86),(116,73),(97,82),(89,105),(92,136),(93,158),(84,194),(56,202),(54,174),(66,142),(62,118),(58,96)],
    ),
    'Thorn': (
        [(46,96),(45,73),(58,40),(82,14),(119,7),(157,13),(185,38),(203,66),(199,105),(185,132),(161,144),(151,124),(164,96),(159,73),(145,53),(111,51),(82,65),(77,91),(82,121),(73,138),(55,127)],
        [(51,72,51,83),(191,73,152,84),(83,21,74,49),(163,21,134,48)],
        [(57,61),(74,42),(100,36),(129,43),(148,62),(159,82),(151,113),(137,129),(124,123),(139,97),(127,74),(103,65),(82,75),(76,101),(86,123),(70,126),(53,106),(48,84)],
    ),
}

def refine_hair_edge(view,picture,name):
    if name not in HAIR_EDGES:
        return
    target,extra,source=HAIR_EDGES[name]
    alpha=mask(view.w,view.h,target,5.)
    scale=picture.shape[1]/440
    donor=np.asarray(source,dtype=float)
    donor[:,0]+=100
    donor*=scale
    donor_mask=mask(picture.shape[1],picture.shape[0],list(map(tuple,donor)),1.3)
    def hair_color(mapped):
        hair=map_coordinates(donor_mask,[mapped[...,1],mapped[...,0]],order=1,mode='constant')>.65
        hair=hair & (mask_subject(picture,mapped)>.65)
        distance,nearest=distance_transform_edt(~hair,return_indices=True)
        edge=(~hair)&(distance<=16)
        mapped[edge]=mapped[nearest[0][edge],nearest[1][edge]]
        weight=alpha*gaussian_filter((hair|edge).astype(float),1.5)*.87
        return weight,mapped
    view.paint(picture,ref_points(HEADS[name]+extra,picture.shape[1],100),
               hair_color,normal_floor=.9,distance=.0034)

BODICES = {
    'Elira': (
        [(102,137),(132,136),(170,129),(195,145),(207,174),(206,218),
         (200,243),(188,250),(103,250),(93,220),(92,181)],
        [[106,140,103,150],[189,140,196,150],[126,163,124,169],
         [176,165,174,170],[149,159,149,157],[150,174,148,179],
         [150,196,150,200],[111,203,112,205],[190,203,189,206],
         [110,234,110,230],[187,236,191,229],[149,244,152,237]],
    ),
    'Raven': (
        [(101,140),(128,134),(164,134),(186,139),(198,170),
         (203,203),(205,237),(197,250),(106,250),(96,220),(98,176)],
        [[112,139,108,145],[184,140,177,145],[141,154,129,155],
         [164,155,163,155],[148,168,143,169],[150,185,147,184],
         [111,188,110,191],[191,189,188,191],[150,208,149,211],
         [109,233,110,229],[191,233,187,228],[151,247,149,237]],
    ),
}

def refine_bodice(view,picture,name):
    if name not in BODICES:
        return
    shape,points=BODICES[name]
    alpha=mask(view.w,view.h,shape,9)
    def fabric(mapped):
        return alpha*mask_subject(picture,mapped)*.92,mapped
    view.paint(picture,ref_points(points,picture.shape[1],0),fabric,
               normal_floor=.53,distance=.0039)

def paint_rear(mesh, view, entry, name):
    """Project a separately supplied, aligned rear reference; never mirror a face."""
    picture=np.asarray(Image.open(io.BytesIO(base64.b64decode(entry['image']))).convert('RGB'))
    points=np.asarray(entry['landmarks'],dtype=float)
    if points.ndim!=2 or points.shape[1]!=4 or len(points)<8 or not np.isfinite(points).all():
        raise ValueError(f'{name}: rear reference requires at least eight x,y,source_x,source_y landmarks')
    if np.any(points<0) or np.any(points[:,:2]>=[view.w,view.h]) or np.any(points[:,2:]>=picture.shape[1::-1]):
        raise ValueError(f'{name}: rear landmarks outside image bounds')
    if np.linalg.matrix_rank(points[:,:2]-points[:,:2].mean(axis=0))<2:
        raise ValueError(f'{name}: rear landmarks must span both axes')
    def visible(mapped):
        return mask_subject(picture,mapped)*.90,mapped
    view.paint(picture,points,visible,normal_floor=0.,distance=.0039)


def paint_character(path,name,picture,result_dir=None,rear_reference=None):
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

    # Blend the torso and shoulder area from its own body landmarks, without touching the face.
    shoulder_mask=mask(300,530,[(91,116),(118,116),(126,138),(174,138),
        (185,116),(211,116),(226,163),(222,209),(202,239),
        (98,239),(78,207),(76,164)],10)
    def shoulders(mp):
        return shoulder_mask*mask_subject(picture,mp)*.68,mp
    body.paint(picture,ref_points(BODIES[name],width,0),shoulders,normal_floor=0.,distance=.0039)

    head_mask=mask(240,220,[(43,5),(205,5),(211,124),(198,191),(139,208),(101,208),(63,188),(42,122)],12)
    def skin_and_hair(mp): return head_mask*mask_subject(picture,mp)*.97,mp
    head.paint(picture,ref_points(HEADS[name],width,100),skin_and_hair,normal_floor=.62,distance=.0043)
    refine_hair_edge(head,picture,name)
    refine_bodice(body,picture,name)
    rear=None
    if rear_reference is not None or result_dir:
        rear=View(mesh,300,530,[0,0,1],[-1,0,0],490,-center,upper+.028)
    if rear_reference is not None:
        paint_rear(mesh,rear,rear_reference,name)
    else:
        print(f'{name}: no aligned rear reference; original rear texture retained',flush=True)
    padding(mesh)
    changed=int(np.count_nonzero(mesh.touched))
    if changed<4000:
        raise RuntimeError(f'{name}: projection failed to cover the surface ({changed} texels)')
    if result_dir:
        before.save(result_dir/f'{name}_before.png')
        head.image().save(result_dir/f'{name}_after.png')
        body.image().save(result_dir/f'{name}_body.png')
        # Use higher-resolution orthographic renders, not enlarged screenshots.
        for label,toward,side_center in [('front',[1,0,0],center),('rear',[-1,0,0],-center)]:
            preview=View(mesh,600,1060,[0,0,1],toward,980,side_center,upper+.028).image()
            preview.save(result_dir/f'{name}_{label}_full.png')
            preview.crop((0,0,600,420)).save(result_dir/f'{name}_{label}_head_shoulders.png')
            preview.crop((0,220,600,650)).save(result_dir/f'{name}_{label}_upper.png')
            preview.crop((0,560,600,1060)).save(result_dir/f'{name}_{label}_lower.png')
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
        paint_character(sources[0],name,picture,args.previews,references.get(name+'_back'))

if __name__=='__main__': main()
