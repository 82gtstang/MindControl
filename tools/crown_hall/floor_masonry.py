"""Thresholds, paving and structural references for the stacked keep."""
rng=random.Random(1388+level)
bounds=[(6.8,7.27)]*6+[(20.5,21.2),(20.5,21.2),(14.5,15.4),(12.3,12.9),(10.1,10.5),(29,20),(34,22),(29,20),(29,20)]
X,Y=bounds[level-1]
holes={
 1:[(-6.8,4.70,2.20,5.20)],2:[(.60,5.60,-6.70,-3.30)],
 3:[(-6.60,-4.70,-4.70,3.30)],4:[(-4.20,2.80,5.05,6.95)],
 5:[(4.70,6.60,-4.30,4.30)],6:[(-6.60,-4.70,-3.10,2.40)],
 7:[(-5.,5.,3.65,5.55)],8:[(1.45,12.45,17.27,19.43)],
 9:[(1.45,10.35,-11.23,-9.07)],10:[(1.45,8.8,6.57,8.73)],
 11:[(1.45,6.65,-6.33,-4.17)],
 14:[(-27,-23.8,2.5,32.5),(23.8,27,2.5,32.5)],15:[(-27,-23.8,2.5,32.5),(23.8,27,2.5,32.5)]}.get(level,[])
def cut(a,b,c,d):
    parts=[(a,b,c,d)]
    for x0,x1,y0,y1 in holes:
        new=[]
        for l,r,f,t in parts:
            u,v,s,h=max(l,x0),min(r,x1),max(f,y0),min(t,y1)
            if u>=v or s>=h:new.append((l,r,f,t));continue
            new.extend((a,b,c,d) for a,b,c,d in [(l,u,f,t),(v,r,f,t),(u,v,f,s),(u,v,h,t)] if min(b-a,d-c)>.0001)
        parts=new
    return parts
group('Existing | Load bearing stone')
if studio:
    for a,b,c,d in cut(-X,X,-Y,Y):
        box('shade',(a+b)/2,(c+d)/2,-.115,b-a,d-c,.23)
# Original masonry, animated slab and shelf remain authoritative for collision.
group('Paving | Hand laid floor')
# A distinct quarry or parquet pattern for each landing. The dark joint
# substrate remains below every tile and follows the original walkable slab.
cols={
    1:('34353e','454654','4c4953','393b47'),
    2:('948474','a8937e','998979','8b7e74'),
    3:('9c563e','a96247','944732','8e4931'),
    4:('292937','353440','433442','302c3d'),
    5:('76412d','8d5333','663d2d','7c432a'),
    6:('68412a','71442b','794d37','804732'),
    7:('696467','83756f','716965','847a75'),
    8:('bfa991','b8a394','c8b39c','d4b99d'),
    9:('968779','a59383','887e7a','ae9b83'),
    11:('796e65','867975','8c7f77','928779'),
    12:('9e8c80','958279','b09a85','9a897c'),
    13:('d1bfa2','c9b498','cfbea5','bfae99'),
    14:('dabe97','c7ad89','d0b391','cbb29b'),
    15:('142449','1c3155','192c51','203862')}.get(level)
nx,ny=(20,22) if level<7 else (34,38)
if level in (5,6):nx,ny=12,44
if level>=12:nx,ny=44,38
if level==10:
    # Pink veined marble and deep plum stone, laid on the diagonal.
    # Crop partial lozenges along the slab edge and the actual stairwell.
    def clip_tile(points,axis,sign,edge):
        result=[]
        for a,b in zip(points[-1:]+points[:-1],points):
            va=(a[axis]-edge)*sign
            vb=(b[axis]-edge)*sign
            if va*vb<0:
                t=va/(va-vb)
                result.append(tuple(u+t*(v-u) for u,v in zip(a,b)))
            if vb>=0:result.append(b)
        return result
    tile_regions=cut(-X,X,-Y,Y)
    stones=(('e4c7b5','dfc2ab','ecd4c0'),('463a46','3e3540','50404b'))
    for i in range(-14,15):
        for j in range(-28,29):
            x,y=.97*(i+.5*(j%2)),.485*j
            for l,r,f,t in tile_regions:
                if x+.48<l or x-.48>r or y+.48<f or y-.48>t:continue
                points=[(x-.479,y),(x,y-.479),(x+.479,y),(x,y+.479)]
                for axis,sign,edge in ((0,1,l),(0,-1,r),(1,1,f),(1,-1,t)):
                    points=clip_tile(points,axis,sign,edge)
                if len(points)>=3:
                    face(stones[j%2][(i+2*j)%3],[(a,b,.003) for a,b in points])
else:
    for j in range(ny):
        off=(j%2)*.5 if level in (1,2,3,5,6,7,8,9,11,12,14) else 0
        for i in range(nx+int(bool(off))):
            a,b=max(-X,-X+2*X*(i-off)/nx),min(X,-X+2*X*(i+1-off)/nx)
            c,d=-Y+2*Y*j/ny,-Y+2*Y*(j+1)/ny
            m=rng.choice(cols)
            for l,r,f,t in cut(a+.006,b-.006,c+.006,d-.006):
                face(m,[(l,f,.003),(r,f,.003),(r,t,.003),(l,t,.003)])
def lantern(x,y,z):
    for dh,r in ((.19,.123),(-.19,.119)):cyl('brass',x,y,z+dh,r,.05,6)
    cyl('amber',x,y,z,.103,.35,6)
    cyl('brass',x,y,z+.29,.148,.16,6,.028)
    for s in (-1,1):
        for t in (-1,1):cyl('iron',x+s*.074,y+t*.074,z,.014,.4,5)
if level<=6:
    group('Existing | Coursed wall shell')
    if studio:
        for side in (-1,1):
            box('shade',side*6.99,0,3.12,.38,14.7,.36)
        box('shade',0,7.40,1.65,14.28,.32,3.30)
        for side in (-1,1):box('shade',side*4.34,-7.38,.40,5.64,.33,.8)
    for wall in (0,):
        group('Keep | '+['North','East','West'][wall]+' masonry and lamps')
        for row in range(8):
            h=.401
            for j in range(13):
                pos=(j-6)*1.12+.26*(-1)**row
                if wall and abs(abs(pos)-2.7)<1.20 and 2<=row<=6 and level>2:continue
                x,y=(wall*6.793,pos) if wall else (pos,7.24)
                box(rng.choice(['857b71','8e837a','7d746e','99897c','827671'] if level>1 else ['514f56','6a6665','565359']),x,y,.21+h*row,.085 if wall else 1.11,1.11 if wall else .085,h-.013)
        # Dressed baseboard and an upper carved stone string course.
        for z,d,h,tone in [(.116,.12,.215,'shade'),(.259,.119,.056,'trim'),(3.008,.125,.069,'shade'),
                           (3.087,.18,.085,'trim'),(3.17,.144,.033,'brass'),(3.245,.214,.095,'stone')]:
            box(tone,wall*6.775,0 if wall else 7.211,z,d if wall else 13.58,14.39 if wall else d,h)
        for u in (-6.17,-2.08,2.08,6.17):
            x,y=(wall*6.72,u) if wall else (u,7.13)
            for z,r,h in [(1.59,.135,3.18),(.12,.19,.23),(3.11,.19,.15),(3.25,.23,.11)]:
                cyl('stone' if level>1 else 'shade',x,y,z,r,h,8)
            for z,h,r,m in [(.257,.064,.176,'trim'),(.322,.035,.166,'brass'),(2.826,.054,.154,'brass'),
                              (2.922,.152,.155,'trim'),(3.026,.063,.177,'shade')]:
                cyl(m,x,y,z,r,h,8)
            if wall==0:lantern(x,y-.23,2.2)
    if level>=3:
        group('Keep | Recessed diamond windows')
        for s in (-1,1):
            for p in (-2.7,2.7):
                from central_plan import plan
                offset=plan(level).outer[0]-.19
                box('sky',offset*s,p,1.875,.04,1.46,1.21)
                for dy in (-.74,0,.74):box('trim',s*(offset-.046),p+dy,1.86,.095,.07,1.33)
                for dz in (-.62,.62):box('trim',s*(offset-.046),p,1.86+dz,.095,1.56,.09)
                for k in range(4):
                    for j in range(3):
                        x=s*(offset-.046);y=p-.531+k*.355;z=1.86+(j-1)*.38
                        for sy in (-1,1):
                            for sz in (-1,1):rod('brass',(x,y+sy*.177,z),(x,y,z+sz*.19),.009,4)
    if level==6:
        group('Library | Secret vault jambs')
        for x,w in [(-4.8,4.),(3.8,6.)]:solid('oak',x,-3.8,1.68,w,.40,3.36)
        solid('oak',-1,-3.8,3,3.6,.4,.8)
        for x in (-3.1,1.1):lantern(x,-3.46,1.88)
        for x in (-3.1,1.1):lantern(x,-4.17,1.88)
        group('Existing | Movable bookcase and treasure')
        if studio:
            box('dark',-1,-3.8,1.3,3.6,.42,2.6)
            for n in range(4):
                for j in range(8):box(rng.choice(['red','navy','leaf','brass']),-2.5+j*.4,-3.5,.35+n*.6,.25,.24,.4)
            box('gold',-1,-6,.36,.80,.95,.72)
if studio:
    if level in (1,2) or level>=7:
        group('Existing | Lift compass')
        for a in (0,45):
            box('gold',0,0,.009,2.59,2.59,.007,a)
        cyl('blue',0,0,.016,1.23,.006,8)
        for a in range(0,360,45):
            def tip(b,r):return (r*cos(radians(b)),r*sin(radians(b)),.024)
            face('gold',[tip(a,1),tip(a+45,.27),tip(a,0),tip(a-45,.27)])
    if level<=6:module('keep_stairs')
    elif level<=11:module('inner_structure')

