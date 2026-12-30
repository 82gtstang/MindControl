"""Footprints of the furnished centre, in Blender metres.

Exclude the surrounding curtain walks, towers, outlying wings and their spans.
Keep the existing stairs and switches at their original world coordinates.
"""
from math import sqrt
from typing import NamedTuple

class Plan(NamedTuple):
    core:tuple
    slab:tuple
    outer:tuple
    # Unsupported leave-outs include the drawbridge, low gaol and risers.
    voids:tuple

# Half-width, half-depth of the old room block. Middle tiers taper from
# workshops to sentry offices, watch rooms, portrait court and rookery.
CORE=[(6.8,7.27)]*6+[(13.463,10.394),(9.172,6.6),(8.32,6.36),
      (8.014,7.244),(6.14,5.32),(29.,20.),(34.,22.),
      (18.29,14.46),(18.29,14.46),(13.,14.)]
SLAB=[(6.8,7.27)]*6+[(20.5,21.2),(20.5,21.2),(14.5,15.4),(12.3,12.9),
      (10.1,10.5),(29.,20.),(34.,22.),(29.,20.),(29.,20.),(13.,14.)]
AREA_FACTOR=15.
def plan(i):
    a,b=CORE[i-1]
    x,y=SLAB[i-1]
    u,v=a*sqrt(AREA_FACTOR),b*sqrt(AREA_FACTOR)
    holes=[]
    if i<=6:
        # The approach is an open forecourt all the way to the hinge.
        # Restore the lost area at the north end of the two wings.
        half=4.15
        u=(a*b*AREA_FACTOR+half*(v-y)*.5)/v
        holes.append((-half,half,-v,-y))
        if i==1:holes.append((-10.8,-6.8,2.20,5.20))
    if i==11:holes.append((14.2,110.,-2.3,2.3))
    if i==12:holes.append((81.4,101.2,-2.03,2.03))
    if i in (14,15,16):
        for s in [-1,1]:holes.append((s*25.4-1.6,s*25.4+1.6,*((-32.5,-2.5) if i==16 else (2.5,32.5))))
    return Plan((a,b),(x,y),(u,v),tuple(holes))

def areas(i):
    # Subtract every inside rectangle before tiling, including host stair wells.
    spec=plan(i)
    X,Y=spec.outer
    x,y=spec.slab
    parts=[(-X,X,-Y,Y)]
    for left,right,bottom,top in ((-x,x,-y,y),*spec.voids):
        stage=[]
        for a,b,c,d in parts:
            l,r,u,v=max(a,left),min(b,right),max(c,bottom),min(d,top)
            if l>=r or u>=v:
                stage.append((a,b,c,d))
                continue
            stage.extend(p for p in ((a,l,c,d),(r,b,c,d),(l,r,c,u),(l,r,v,d))
                         if min(p[1]-p[0],p[3]-p[2])>.0001)
        parts=stage
    return parts
