"""Check paths on the final, serialized Blender scenery in Unreal centimetres.
The independent citadel.cpp suite tests the host stonework and the same turns.
"""
from pathlib import Path
from math import ceil, hypot
import runpy
here=Path(__file__).resolve().parent


def check(level,boxes,stats,probe):
    if len(stats)<6 or not boxes:
        raise ValueError(f'Missing floor contents on {level}')
    if 3<=level<=6:
        return runpy.run_path(str(here/'check_keep.py'))['check_keep'](level,boxes)
    if 7<=level<=11:
        return runpy.run_path(str(here/'check_middle.py'))['check_middle'](level,boxes)
    if level>=13:
        runpy.run_path(str(here/'check_ascent.py'))['check_ascent'](level,boxes)
    count=0
    # Plan coordinates are (east, north). Only convert to UE (north, east) here.
    def route(name,*points):
        nonlocal count
        for (a,b),(c,d) in zip(points,points[1:]):
            steps=max(1,ceil(hypot(c-a,d-b)/5))
            nearby=[p for p in boxes if min(a,c)-42 <= p.y+p.b and max(a,c)+42>=p.y-p.b and
                    min(b,d)-42<=p.x+p.extent and max(b,d)+42>=p.x-p.extent]
            for j in range(steps+1):
                u=a+(c-a)*j/steps
                v=b+(d-b)*j/steps
                count+=1
                for p in nearby:
                    hit=p.contact(v,u)
                    if hit and hit[1]<-.02 and hit[2]>.02:
                        raise ValueError(f'Floor {level} {name} blocked at {(u,v)} by #{p.index}')
    center=(0,0)
    if level==1:
        route('secret stairs to gaol',(560,-500),(619,-500),(619,0),center,(575,0),(575,370),(470,370))
        route('cell doors',center,(0,395),(-557,395))
        route('key desk',center,(-260,0),(-260,-140))
    if level==2:
        route('drawbridge to lift',(0,-1240),center,(0,530))
        route('first stair',center,(0,-600),(-565,-600),(-565,-470))
        route('sealed trapdoor',center,(0,-500),(60,-500))
        route('toll office',center,(440,0))
    if level>=12:
        for s in (-1,1):
            route('outer staircase',center,(2600*s,0))
            route('front entry',center,(0,-1600))
    if level==12:
        route('court to rim',center,(2600,0),(2600,406),(12350,406),(12350,1100))
        probe['walk'](boxes,'throne dais',[(543,0,0),(667,0,68),(718,0,68)],grade=.56)
        for s in (-1,1):route('scribes',(955*s,0),(955*s,1220),(330*s,1220))
    if level==13:
        route('high stair landing',(12790,860),(11900,860),(11900,0),center)
        for s,y in [(-1,-2100),(1,7700)]:
            for delta in (0,-3850*s):
                end=17500 if delta else (53550 if s<0 else 42770)
                for offset in (-65,0,65):
                    route('palace crossing',center,(11900*s,0),(11900*s,y+delta+offset),(end*s,y+delta+offset))
            route('wing return',(17500*s,y-3850*s),(20000*s,y-3850*s),(20000*s,y+3400*s),(21000*s,y+3400*s))
    if level==14:
        for x in (-891,-343,205,753):route('market stalls',(x,0),(x,550))
        route('lemon garden',(-1330,0),(-1330,624))
    if level==15:
        route('star chart',center,(0,1320))
        for s in (-1,1):route('reliquary',(600*s,0),(600*s,-1000),(900*s,-1000))
    print(f'Floor {level}: {count} approach samples passed')


if __name__=='__main__':
    import sys
    import json
    probe=runpy.run_path(str(here/'check_crown_hall.py'))
    for p in sorted(Path(sys.argv[1]).glob('Floor??.bin')):
        check(int(p.stem[-2:]),probe['read_hall'](p),json.loads(p.with_suffix('.json').read_text(encoding='utf8')),probe)
