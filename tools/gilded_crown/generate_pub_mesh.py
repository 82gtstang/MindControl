# Gilded Crown pub mesh source: generates UV-mapped OBJ geometry and material definitions.
# Run with Python 3. Outputs are source meshes, not Unreal cooked assets.
from pathlib import Path
import math
out=Path(__file__).resolve().parent/'generated'
out.mkdir(exist_ok=True)
v=[]; f=[]
def box(name,x,y,z,w,d,h,mat,angle=0):
    i=len(v)+1
    v.extend((x+(a*w/2)*math.cos(angle)-(b*d/2)*math.sin(angle),y+(a*w/2)*math.sin(angle)+(b*d/2)*math.cos(angle),z+c*h/2) for a,b,c in [(-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),(-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)])
    for q in [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]:
        f.append((name,mat,[i+k for k in q]))
def cylinder(name,x,y,z,rx,ry,h,mat,n=48):
    i=len(v)+1
    for dz in (-h/2,h/2):
        v.extend((x+rx*math.cos(2*math.pi*k/n),y+ry*math.sin(2*math.pi*k/n),z+dz) for k in range(n))
    for k in range(n):
        j=(k+1)%n
        f.append((name,mat,[i+k,i+j,i+n+j,i+n+k]))
    for k in range(1,n-1):
        f.append((name,mat,[i,i+k+1,i+k]))
        f.append((name,mat,[i+n,i+n+k,i+n+k+1]))
# dimensions in meters, Z up
cylinder('table_gold_rim',0,0,.79,1.35,.83,.09,'brass')
cylinder('table_felt',0,0,.845,1.29,.77,.025,'felt')
cylinder('table_pedestal',0,0,.39,.19,.19,.75,'oak')
cylinder('table_foot',0,0,.06,.55,.35,.12,'oak')
for k in range(6):
    a=2*math.pi*k/6
    x,y=1.85*math.cos(a),1.32*math.sin(a)
    box('chair_seat',x,y,.46,.48,.48,.09,'oak',a)
    for dx in (-.18,.18):
        for dy in (-.18,.18):box('chair_leg',x+dx*math.cos(a)-dy*math.sin(a),y+dx*math.sin(a)+dy*math.cos(a),.22,.07,.07,.44,'oak',a)
    # radial back posts and slats
    bx,by=x+.22*math.cos(a),y+.22*math.sin(a)
    for s in (-.18,.18):
        box('chair_back_post',bx-s*math.sin(a),by+s*math.cos(a),.78,.08,.08,.65,'oak')
    for j in range(5):
        s=(j-2)*.075
        box('chair_back_slat',bx-s*math.sin(a),by+s*math.cos(a),.83,.07,.07,.36,'oak')
for row in range(8):
    for col in range(7):
        if row<5 and 2<=col<=4:continue
        box('fireplace_stone', (col-3)*.32,3.8,.15+row*.27,.31,.5,.26,'stone')
box('mantel',0,3.65,1.52,2.5,.72,.16,'oak')
box('bar_counter',-3,0,1.05,.85,3.4,.12,'oak')
box('bar_base',-3,0,.5,.7,3.2,1,'oak')
for k in range(3):
    cylinder('barrel',-3.5,2+k*.85,.5,.35,.35,1,'oak')
    for z in (.16,.84):cylinder('barrel_hoop',-3.5,2+k*.85,z,.36,.36,.06,'iron')
for k in range(5):box('ceiling_beam',0,-3+k*1.5,3.2,8,.22,.28,'oak')
for k in range(5):box('community_card',-.24+k*.12,0,.87,.08,.115,.003,'paper')
for k in range(12):cylinder('coin',.45+(k%4)*.045,.3+(k//4)*.045,.875,.021,.021,.006,'brass',24)
# planar UV per face, with independent UV indices
with (out/'pub.obj').open('w') as o:
    o.write('mtllib pub.mtl\n')
    for p in v:o.write('v %.6f %.6f %.6f\n'%p)
    uv=1
    for name,mat,ids in f:
        o.write('g '+name+'\nusemtl '+mat+'\n')
        for u,t in [(0,0),(1,0),(1,1),(0,1)][:len(ids)]:o.write(f'vt {u} {t}\n')
        o.write('f '+' '.join(f'{idx}/{uv+j}' for j,idx in enumerate(ids))+'\n')
        uv+=len(ids)
materials={'oak':(.24,.12,.055,.65,0),'stone':(.45,.42,.38,.9,0),'brass':(.72,.49,.15,.28,1),'felt':(.35,.025,.04,.95,0),'iron':(.15,.15,.16,.45,1),'paper':(.85,.8,.65,.85,0)}
with (out/'pub.mtl').open('w') as o:
    for name,(r,g,b,rough,metal) in materials.items():
        o.write(f'newmtl {name}\nKd {r} {g} {b}\nPr {rough}\nPm {metal}\nmap_Kd {name}_basecolor.png\nmap_Bump {name}_normal.png\nmap_Pr {name}_roughness.png\nmap_Pm {name}_metallic.png\n\n')
