"""Stonebrook's loaded wagon. Blender metres, drawbar along -X.
Executed by crown_hall.py --wagon with the shared mesh and collision helpers.
The ground and studio lamps belong to the preview only.
"""
palette.update(rim="473f3a",tire="574e45",walnut="553423",chestnut="875134",plank="a56b3d",ash="ad7846",pine="be8955",fiber="efbd62",straw="ba812f",stalk="d2993b",hay="d6a241",golden="ffda7a",butter="fff1af",cord="a07343",knot="805834")
rng=random.Random(724)
def edge(m,a,b,width,height):
    delta=Vector(b)-Vector(a)
    mid=(Vector(b)+Vector(a))/2
    box(m,*mid,delta.length,width,height,degrees(atan2(delta.y,delta.x)),-degrees(atan2(delta.z,math.hypot(delta.x,delta.y))))
def ring(m,c,r,w,t,steps=32):
    vs=[];fs=[]
    for i in range(steps):
        a=2*pi*i/steps
        for rad,s in [(r-w,-1),(r,-1),(r,1),(r-w,1)]:
            vs.append((c[0]+rad*cos(a),c[1]+s*t/2,c[2]+rad*sin(a)))
        for j in range(4):
            k=(i+1)%steps
            fs.append((i*4+j,k*4+j,k*4+(j+1)%4,i*4+(j+1)%4))
    poly(m,vs,[q[::-1] for q in fs])
def rope(m,a,b,r=.014):
    rod(m,a,b,r,8)
    vec=(Vector(b)-Vector(a))
    if vec.length<.01:return
    n=vec.normalized()
    u=n.cross(Vector((0,1,0)) if abs(n.z)>.85 else Vector((0,0,1))).normalized()
    v=n.cross(u)
    count=round(vec.length*7)
    for i in range(count):
        c=Vector(a)+vec*((i+.5)/count)
        rod("cord",c+u*r*.85-n*r*.45,c+v*r*.95+n*r*.75,r*.28,4)
def trail(m,p,r=.012):
    for a,b in zip(p,p[1:]):rope(m,a,b,r)
def wheel(cx,y,r,side):
    c=(cx,y,r)
    # Approximate the tyre with five nested steps and a protruding hub.
    # The open space between the axle pairs stays clear.
    for length,height in ((1.97,.74),(1.78,1.16),(1.50,1.50),(1.16,1.78),(.74,1.97)):
        block(cx,y,r,r*length,.151,r*height)
    block(cx,y+side*.094,r,.252,.215,.252)
    for m,rad,w,t in [('plank',r-.013,.081,.125),('tire',r,.021,.14),('walnut',r-.09,.014,.122)]:
        ring(m,c,rad,w,t,40)
    for i in range(12):
        a=pi*i/6
        def pos(d,t=0):return (cx+d*cos(a),y+side*t,r+d*sin(a))
        edge('ash',pos(.09),pos(r-.09),.061,.059)
        rod("iron",pos(r-.052,.059),pos(r-.052,.078),.014,7,.011)
        if i%2==0:rod("rim",pos(.108,.116),pos(.108,.126),.013,6)
    for m,ra,t0,t1 in [('walnut',.133,-.168,.118),('tire',.143,.03,.09),('ash',.092,.113,.149),('rim',.081,.146,.193),('steel',.051,.186,.202)]:
        rod(m,pos(0,t0),pos(0,t1),ra,12)
for axle,cx,rad in [('Steering',-1.04,.462),('Rear',1.04,.609)]:
    group('Wagon | '+axle+' bolster')
    block(cx,0,rad,.148,2.02,.142)
    box('dark',cx,0,rad,.145,2.01,.138)
    box('walnut',cx,0,(rad+.726)*.5,.178,1.476,.729-rad)
    rod('iron',(cx,-1.149,rad),(cx,1.149,rad),.063,12)
    for side in (-1,1):
        group('Wheel | '+axle+(' left' if side==-1 else ' right'))
        wheel(cx,side*1.01,rad,side)
        box('rim',cx,side*.651,(rad+.705)/2,.19,.086,.85-rad)
group('Wagon | Drawbar')
block(-2.42,0,.309,math.hypot(2.84,.452),.158,.160,-degrees(atan2(.452,2.84)))
block(-3.929,0,.087,.174,.052,.174)
for i in range(4):
    t=(i+.5)/4
    for s in (-1,1):
        block(-1.052-1.048*t,(.54-.519*t)*s,.56-.256*t,.29,.202,.155)
for s in (-1,1):
    edge('oak',(-1.052,.54*s,.56),(-2.1,.021*s,.304),.102,.12)
    box('walnut',0,s*.598,.747,3.12,.136,.145)
edge('ash',(-1,0,.535),(-3.84,0,.083),.136,.139)
for x in (-1.81,-2.66,-3.30,-3.75):
    z=.535+(x+1)*.452/2.84
    box('tire',x,0,z,.093,.155,.161,pitch=-9.04)
    for s in (-1,1):rod('steel',(x,s*.077,z),(x,s*.084,z),.017,7)
ring('iron',(-3.931,0,.087),.086,.023,.035,18)
group('Wagon | Bed')
block(0,0,.759,3.211,1.45,.215)
for s in (-1,1):
    block(0,.82*s,1.211,3.255,.214,.753)
    block(1.60*s,0,1.211,.142,1.672,.753)
for j in range(11):
    box(rng.choice(['ash','plank','pine']),0,(j-5)*.132,.84,3.21,.130,.067)
for s in (-1,1):
    group('Wagon | '+('Left' if s<0 else 'Right')+' rails and fasteners')
    for i in range(4):
        z=.94+i*.191
        y=s*(.735+i*.047)
        box(['chestnut','ash','plank','pine'][i],0,y,z,3.27,.067,.134,roll=-s*14)
        box(['plank','pine','ash','plank'][i],s*1.59,0,z,.074,2*abs(y)-.045,.134)
        for j in range(3):
            a=rng.uniform(-1.5,1.16)
            dz=rng.uniform(-.049,.049)
            edge('chestnut',(a,y+s*(.036+dz*.245),z+dz),(a+rng.uniform(.12,.37),y+s*(.036+dz*.245),z+dz+.004),.002,.002)
    for x in (-1.53,-.94,-.28,.33,.94,1.53):
        box('oak',x,s*.87,1.21,.085,.091,.827,roll=-s*14)
        for z in (.91,1.485,1.587):
            y=.87+(z-1.21)*.249
            if z!=1.485:box('tire',x,s*y,z,.107,.111,.068,roll=-s*14)
            rod('rim',(x,s*(y+.049),z),(x,s*(y+.068),z),.024,8,.016)
    for t in (-1,1):
        box('oak',s*1.653,.575*t,1.20,.064,.09,.735)
        for z in (.93,1.506):
            rod('iron',(s*1.682,.575*t,z),(s*1.703,.575*t,z),.025,8)
# Each bale is a separate editable object. Straw follows the rounded corners.
def bale(name,x,y,z,w,d,h,twist=0,loose=False):
    group(name)
    ca,sa=cos(twist),sin(twist)
    # Separate slim slices follow the twist of the loose bale, so its
    # corners block correctly while the free space around it stays open.
    pieces=4 if loose else 1
    for part in range(pieces):
        u=w*((part+.5)/pieces-.5)
        block(x+ca*u,y+sa*u,z,w/pieces+.009,d,h)
    def P(u,v,t):return (x+u*ca-v*sa,y+u*sa+v*ca,z+t)
    r=.072
    half=Vector((w/2,d/2,h/2))
    def rounded(v,offset=.0):
        core=Vector([max(-a+r,min(a-r,k)) for k,a in zip(v,half)])
        n=(v-core).normalized()
        return P(*(core+n*(r+offset)))
    for i in range(3):
        j,k=(i+1)%3,(i+2)%3
        for s in (-1,1):
            # Undersides matter when a bale is lifted from the load.
            def uv(a,b):
                v=Vector((0,0,0));v[i]=s*half[i];v[j]=a*half[j];v[k]=b*half[k];return v
            coords=[-1,-.94,-.8,-.37,.37,.8,.94,1]
            for a,aa in zip(coords,coords[1:]):
                for b,bb in zip(coords,coords[1:]):
                    ps=[rounded(uv(u,v)) for u,v in [(a,b),(aa,b),(aa,bb),(a,bb)]]
                    face(rng.choice(['straw','hay','stalk','stalk','hay']),ps if s>0 else ps[::-1])
            for _ in range(90 if loose else 22):
                u,v=rng.uniform(-1,1),rng.uniform(-1,1)
                du,dv=rng.uniform(-.56,.56),rng.uniform(-.11,.11)
                if i==1 or i==0 and rng.random()>.5:du,dv=dv,du
                p=rounded(uv(u,v),.001)
                q=rounded(uv(max(-1,min(1,u+du)),max(-1,min(1,v+dv))),rng.uniform(.004,.037 if loose else .029))
                side=Vector(p)+Vector((.002,.001,.003))
                if i==2:side=Vector(p)+Vector((.001,.004,0))
                m=rng.choice(['fiber','golden','butter','straw','fiber','stalk','golden'])
                face(m,[p,q,tuple(side)])
    for _ in range(46 if loose else 6):
        v=Vector((rng.uniform(-w/2,w/2),rng.uniform(-d/2,d/2),rng.uniform(-h*.43,h*.5)))
        i=rng.choice((0,0,1,2));sg=rng.choice((-1,1)) if i!=2 else 1
        v[i]=sg*half[i]
        p=Vector(rounded(v,.001))
        q=p+Vector((rng.uniform(-.1,.1),rng.uniform(-.06,.06),rng.uniform(-.04,.078)))
        q[i]+=sg*.029
        q.z=max(q.z,z-.5*h+.001)
        rod(rng.choice(('golden','fiber','straw','stalk')),p,q,.0018,3,.00062)
    for dx in (-w*.29,w*.29):
        points=[]
        for ysign,zsign,a in [(1,1,0),(-1,1,pi/2),(-1,-1,pi),(1,-1,1.5*pi)]:
            for i in range(4):
                t=a+pi*i/6
                points.append(P(dx,ysign*(d/2-r)+(r+.006)*cos(t),zsign*(h/2-r)+(r+.006)*sin(t)))
        trail('knot',points+[points[0]],.009)
        ball('cord',*P(dx,-.06,h/2+.019),.022,.033,.018,7,3)
        rod('knot',P(dx,-.06,h/2+.023),P(dx+.086,-.12,h/2+.052),.006,6)
for row,cols in enumerate((3,3,2,1)):
    for i in range(cols):
        for j in range(2 if row!=3 else 1):
            xx=(i-(cols-1)/2)*1.01
            yy=(j-.5)*.642 if row!=3 else 0
            bale('Load | Tier %d bundle %d-%d'%(row+1,i+1,j+1),xx,yy,.873+.209+row*.423,1.,.64,.421,rng.uniform(-.024,.024))
bale('Loose bale | Stonebrook',-.642,-2.086,.267,1.144,.677,.524,-.137,True)
group('Wagon | Lashings')
for x in (-.859,.859):
    ps=[(x,.69,.84),(x,.983,1.54),(x,.668,2.06),(x,.61,2.143),(x,.06,2.156),(x,-.617,2.157),(x,-.684,2.04),(x,-.982,1.521),(x,-.766,.851)]
    trail('cord',ps,.024)
    for s in (-1,1):
        ball('knot',x,s*.985,1.535,.056,.047,.042)
# Top tie bears on the crest of the last bale.
trail('cord',[(-1.632,0,1.489),(-1.523,0,1.749),(-.465,0,2.577),(.446,0,2.577),(1.518,0,1.749),(1.629,0,1.489)],.022)
