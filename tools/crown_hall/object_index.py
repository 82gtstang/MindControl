"""Separate authored primitives into individually editable items before triangulation.
The same data drives Blender and the cooked UE mesh. A placed prop can own parts
from several construction passes (carving, hardware, textiles, etc.).
"""
from collections import defaultdict
import json
from pathlib import Path

root = Path(__file__).resolve().parent
titles = json.loads((root / 'item_names.json').read_text(encoding='utf-8'))
spans = defaultdict(list)
def record(group, v, f, material):
    spans[id(group)].append((len(group[0]),len(v),len(group[1]),len(f),material))

def title(level,n):
    code = f'{level:02}-{n:02}'
    return 'Items | ' + code + ' ' + titles[code]

def append(dst, src, span):
    a,b,c,d,_=span
    # Copy entire primitives. Shared polygon edges never get cut or duplicated.
    delta=len(dst[0])-a
    dst[0].extend(src[0][a:a+b])
    dst[1].extend(tuple(j+delta for j in face) for face in src[1][c:c+d])
    dst[2].extend(src[2][c:c+d])

def split(api,level):
    groups=api['groups']
    owned=defaultdict(dict)
    bounds={}
    def item(n):
        name=title(level,n)
        api['group'](name)
        return groups[name]
    def take(n,source,lo=None,hi=None,*,where=None,stage=False):
        # A null recipient removes a superseded primitive from its source.
        dst=None if n is None else groups["Existing | "+title(level,n)] if stage else item(n)
        count=0
        for key,src in list(groups.items()):
            if source not in key or ('Items |' in key) or key.startswith('Existing |')!=stage or not src[0]:
                continue
            tagged=owned[key]
            for i,span in enumerate(spans[id(src)]):
                if i in tagged:continue
                if lo is not None or hi is not None or where:
                    marker=(key,i)
                    if marker not in bounds:
                        start,size=span[:2]
                        axes=list(zip(*src[0][start:start+size]))
                        lower=[min(axis) for axis in axes];upper=[max(axis) for axis in axes]
                        bounds[marker]=tuple((a+b)/2 for a,b in zip(lower,upper))+tuple(b-a for a,b in zip(lower,upper))
                    dims=bounds[marker]
                    if lo is not None and any(a<b for a,b in zip(dims,lo)):continue
                    if hi is not None and any(a>b for a,b in zip(dims,hi)):continue
                    if where and not where(*dims,span[4]):continue
                tagged[i]=n
                if dst is not None:append(dst,src,span)
                count+=1
        return count
    def host(n,source,lo=None,hi=None,*,where=None):
        if api['studio'] and not take(n,source,lo,hi,where=where,stage=True):
            raise ValueError(f'No matching host geometry {level} {source}')
    discard=set()
    env=dict(api,level=level,item=item,take=take,host=host,discard_rest=discard.add)
    start=1+((level-1)//4)*4
    path=root/f'objects_{start:02}_{start+3:02}.py'
    for src in (path,root/'working_parts.py'):
        exec(compile(src.read_text(encoding='utf-8'),str(src),'exec'),env.copy())
    for key,owners in owned.items():
        if not owners:continue
        src=groups[key]
        left=([],[],[])
        for i,span in enumerate(spans[id(src)]):
            if i not in owners:append(left,src,span)
        groups[key]=left
    for key in discard:
        for source in list(groups):
            if key in source and not source.startswith("Items |"):del groups[source]
    spans.clear()
    count=0
    for code in titles:
        if not code.startswith(f'{level:02}-'):continue
        name=title(level,int(code[-2:]))
        if name in groups and groups[name][1]:count+=1
        else:raise ValueError('Unassigned item '+name)
    exec(compile((root/'great_rooms.py').read_text(encoding='utf-8'),'great_rooms.py','exec'),dict(api,level=level))
    print('Catalog',level,count,'placed items',flush=True)
