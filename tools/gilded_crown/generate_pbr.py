"""Generate seamless procedural PBR texture source maps, using only Python stdlib.
These are synthetic materials, not photographic scans. Output PNGs are 512x512."""
import math, struct, zlib
from pathlib import Path
N=512
OUT=Path(__file__).resolve().parent/'generated'
OUT.mkdir(exist_ok=True)
def png(path, rows):
    def chunk(t,d):
        return struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)&0xffffffff)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',N,N,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+bytes(r) for r in rows),9))+chunk(b'IEND',b''))
def clamp(x):return max(0,min(255,round(x)))
def noise(x,y):
    return sum(math.sin(2*math.pi*(a*x+b*y)/N+p)*w for a,b,p,w in [(3,5,1,.32),(11,-7,2,.23),(23,19,3,.18),(47,-37,4,.14),(97,83,5,.08),(173,-191,6,.05)])
def height(m,x,y):
    n=noise(x,y)
    if m=='oak':
        return .5+.16*math.sin(2*math.pi*18*x/N+2*noise(x,y)+.4*math.sin(2*math.pi*y/N))+.1*n
    if m=='stone':
        return .5+.27*n
    if m=='felt':
        return .5+.06*math.sin(2*math.pi*128*x/N)*math.sin(2*math.pi*128*y/N)+.08*n
    return .5+.04*n
for m,base,rough,metal in [('oak',(105,61,32),175,0),('stone',(120,113,101),220,0),('felt',(110,13,23),240,0),('brass',(194,145,60),85,255),('iron',(67,65,62),130,255),('paper',(220,209,178),215,0)]:
    h=[[height(m,x,y) for x in range(N)] for y in range(N)]
    maps={k:[] for k in ('basecolor','normal','roughness','metallic')}
    for y in range(N):
        rows={k:[] for k in maps}
        for x in range(N):
            t=h[y][x]
            rows['basecolor'].extend(clamp(c*(.72+.56*t)) for c in base)
            dx=(h[y][(x+1)%N]-h[y][(x-1)%N])*3
            dy=(h[(y+1)%N][x]-h[(y-1)%N][x])*3
            l=math.sqrt(dx*dx+dy*dy+1)
            rows['normal'].extend(clamp(127.5*(1+c/l)) for c in (-dx,-dy,1))
            rows['roughness'].extend([clamp(rough+(t-.5)*35)]*3)
            rows['metallic'].extend([metal]*3)
        for k in maps:maps[k].append(rows[k])
    for k,rows in maps.items():png(OUT/f'{m}_{k}.png',rows)
