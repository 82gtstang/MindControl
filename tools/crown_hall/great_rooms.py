"""Extend each furnished core into its own columned cross hall.
Game and studio use one set of positions and real walkable slabs.
"""
from central_plan import plan,areas
from math import ceil, tau
L=level
layout=plan(L)
X,Y=layout.outer
ix,iy=layout.slab
rng=random.Random(74107+L)
sides=(-1,1)
thickness=.23 if L<7 else .36
high=3.32 if L<7 else 6.42 if L<=11 else 9.37
accent=('oak','navy','wine','garnet','velvet','green','iron','navy','blue','garnet','green','wine','lapis','green','lapis','blue')[L-1]
# A tile field rests on the stone. It never crosses an existing stair or the gate.
floorstyle=('block_' if L in (1,2,7,8,11) else 'board_' if L in (3,5,6,9) else 'silkstone_')
pale='cabaa0' if L>=12 else 'ac9983'
dark='51413c' if L<7 else '49474a'
colors=['5a5958','8d8374','835235','736256','81543a','64412c','797471','aba08e',
        '77533e','927460','857e74','b6a089','c9b498','c1ad93','394565','c1b599']
finishkey=floorstyle+str(L)+'_'
for k in range(7):
    col=tuple(bytes.fromhex(colors[L-1]))
    palette[finishkey+str(k)]=''.join('%02x'%int(v*(.84+.042*k)) for v in col)
group('Paving | Expanded floor and foundations')
# At the high levels the existing stone palace already carries the room.
for a,b,c,d in areas(L):
    x=(a+b)/2;y=(c+d)/2;w=b-a;h=d-c
    if L<=11:
        solid('shade',x,y,-thickness*.5,w,h,thickness)
    else:
        box('joint',x,y,-.041,w,h,.083)
    planks=floorstyle=='board_'
    spacing=max(X,Y)/27
    nx=ceil(w/(spacing*(1.98 if planks else 1.)))
    ny=ceil(h/(spacing*(.34 if planks else 1.)))
    sx=w/nx;sy=h/ny
    for j in range(ny):
        for i in range(nx+1):
            l=a+(i-.5*(j%2 if L!=15 else 0))*sx
            lo=max(a,l)+.008;hi=min(b,l+sx)-.008
            if hi<=lo:continue
            v=c+j*sy+.008;t=v+sy-.016
            face(finishkey+str(rng.randrange(7)),[(lo,v,.008),(hi,v,.008),(hi,t,.008),(lo,t,.008)])
    if w>4.8 and h>4.8:
        for s in sides:
            for offset,width,m in [(.395,.204,accent),(.245,.045,'brass'),(.55,.024,'gold')]:
                box(m,x,y+s*(h*.5-offset),.015,w-.434,width,.01)
                box(m,x+s*(w*.5-offset),y,.015,width,h-.434,.01)

# Windows in a deep reveal, with engaged shafts, diamond glass and radial fanlights.
def panel(x,y,side,axis,span):
    def p(u,f,z):
        return (x-side*f,y+u,z) if axis==0 else (x+u,y-side*f,z)
    def bar(m,u,f,z,w,d,h):
        box(m,*p(u,f,z),*((d,w,h) if axis==0 else (w,d,h)))
    cap=min(high-.47,5.96)
    bottom=.86
    r=min(1.21,.239*span,.295*(cap-bottom))
    spring=cap-r
    m='frostpane' if L in (6,11,15) else 'sunpane' if L>=12 else 'sky'
    bar('ashlarDark',0,.17,(bottom+spring)/2,2*r+.225,.092,spring-bottom+.26)
    if L!=1:
        bar(m,0,.236,(bottom+spring)/2,2*r,.038,spring-bottom)
        for k in range(12):
            t=k*pi/12
            a,b=p(r*cos(t),.27,spring+r*sin(t)),p(r*cos(t+pi/12),.27,spring+r*sin(t+pi/12))
            face(m,[p(0,.27,spring),a,b])
            face(m,[p(0,.27,spring),b,a])
            if k%3==0:rod('iron',p(0,.29,spring),p(r*cos(t),.29,spring+r*sin(t)),.021,5)
        for k in (-2,-1,0,1,2):
            bar('brass' if k else 'iron',k*r/3,.281,(bottom+spring)*.5,.038,.045,spring-bottom)
        for i in range(1,5):bar('iron',0,.28,bottom+(spring-bottom)*i/4,2*r,.051,.026)
    else:
        for k in range(-2,3):bar('iron',r*k/2.5,.28,(bottom+spring)/2,.054,.085,spring-bottom)
    for s in sides:
        bar('trim',s*(r+.068),.253,(bottom+spring)/2,.138,.217,spring-bottom)
    for j in range(13):
        def v(a,h):return p(h*cos(a),.344,spring+h*sin(a))
        a=(j+.026)*pi/13;b=(j+.974)*pi/13
        R=r+(.261 if j==6 else .159)
        poly('trim' if j%2 else 'stone',[v(a,r),v(b,r),v(b,R),v(a,R)],[(0,1,2,3),(3,2,1,0)])
    bar('trim',0,.26,bottom-.046,2*r+.45,.461,.139)
    bar('shade',0,.249,bottom-.131,2*r+.211,.29,.049)

def wall(a,b,q,axis,guard=False):
    if b-a<.18:return
    s=1 if q>0 else -1
    w=b-a;h=1.17 if guard else high
    def rect(m,o,z,t,H,blocking=False):
        u=(a+b)/2
        args=(q-s*o,u,z,t,w,H) if axis==0 else (u,q-s*o,z,w,t,H)
        (solid if blocking else box)(m,*args)
    rect('ashlarDark' if L==1 else 'ashlar',0,h/2,.327,h,True)
    for offset,z,t,H,m in ((.013,.155,.45,.31,'shade'),(.014,.34,.462,.069,'trim'),
            (0,h-.26,.53,.15,'stone'),(0,h-.137,.556,.093,'trim'),(0,h-.06,.58,.052,'brass')):
        rect(m,offset,z,t,H)
    if guard:
        for j in range(int(w/3)):
            k=a+1.15+3*j
            box('stone',*( (q,k,h+.34,.378,1.17,.68) if axis==0 else (k,q,h+.34,1.17,.378,.68)))
        return
    n=int(w/(4.85 if L<=6 else 8.0))
    if not n:return
    for j in range(n):
        u=a+(j+.5)*w/n
        if axis==0 and 3<=L<=6 and abs(u)<5.1:continue
        panel(q if axis==0 else u,u if axis==0 else q,s,axis,w/n)

def pillar(x,y,h,r):
    block(x,y,h*.5,1.95*r,1.95*r,h)
    for a,b,m,ra,rb in [
      (0,.086,'shade',1.32,1.32),(.086,.115,'trim',1.32,1.08),
      (.115,.132,'brass',1.11,1.11),(.132,.156,'trim',1.09,.915),
      (.156,.805,'stone',.923,.814),(.805,.826,'gold',.856,.856),
      (.826,.926,'trim',.862,1.37),(.926,1,'shade',1.395,1.395)]:
        cyl(m,x,y,(a+b)*h/2,ra*r,(b-a)*h,12,rb*r)

def arch(x,y,width,h,axis=0):
    # Masonry springs are laid on a shallow ellipse. The extrados carries a keystone.
    rise=min(h-2.43,width*.42)
    for j in range(15):
        a=(j+.012)*pi/15;b=(j+.988)*pi/15
        def pt(t,i,z):
            u=(width*.5-.035)*cos(t)
            v=h-rise-.095+rise*sin(t)-i*(.27 if j==7 else .181)
            return (x+z,y+u,v) if axis==0 else (x+u,y+z,v)
        vs=[pt(t,k,z) for z in (-.176,.176) for k,t in ((0,a),(0,b),(1,b),(1,a))]
        poly('trim' if j%2 else 'stone',vs,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
    if axis==0:box('dark',x,y,h-.044,.414,width,.089)
    else:box('dark',x,y,h-.044,width,.414,.089)

def lamp(x,y,z):
    cyl('brass',x,y,z-.26,.19,.184,10,.121)
    cyl('amber',x,y,z,.147,.37,10)
    cyl('iron',x,y,z+.256,.21,.148,10,.055)
    for s in sides:
        for t in sides:rod('iron',(x+s*.108,y+t*.108,z-.205),(x+s*.108,y+t*.108,z+.204),.015,5)

group('Great rooms | Chancel walls')
for s in sides:
    # A low wall in the exposed tiers. The hall never fences off the four longitudinal
    # routes, side flights or connections to the two long bridges.
    if L in (8,):
        mid=-3 if s<0 else 11.
        wall(-Y,mid-3.,s*X,0,True);wall(mid+3.,Y,s*X,0,True)
    elif L==11 and s>0:
        wall(-Y,-2.3,X,0,True);wall(2.3,Y,X,0,True)
    elif L<=11:wall(-Y,Y,s*X,0,L in (7,10,11))
    else:
        # Frame broad cross routes with open ends rather than a transverse rail.
        margin=4. if L==13 else min(Y*.30,11.)
        wall(Y-margin,Y,s*X,0,True);wall(-Y,-Y+margin,s*X,0,True)
    if L<=6 and s<0:
        wall(-X,-4.15,-Y,1);wall(4.15,X,-Y,1)
        for t in sides:wall(-Y,-iy,4.15*t,0)
    elif L<=11:wall(-X,X,s*Y,1,L in (7,8,10,11))
    else:
        for t in sides:wall(min(t*X,t*X*.61),max(t*X,t*X*.61),s*Y,1,True)

group('Great rooms | Processional arcades')
if L<=6:
    # Lower east and west curtain walls open to true side halls. The library
    # still encloses the entire secret chamber behind its travelling shelves.
    for s in sides:
        if L==6:solid('ashlarDark',6.9*s,-5.483,1.65,.29,3.584,3.3)
        for k in range(4):
            if L==6 and not k:continue
            arch(6.956*s,(k-1.5)*3.58,3.58,3.32)
        for k in (-2,-1,0,1,2):
            if L==6 and k==-2:continue
            pillar(7.056*s,3.58*k,3.32,.174)
    # Protect the approach slot on the upper storeys and the sealed library.
    if L!=2:solid('ashlar',0,-7.44,1.65,8.43,.34,3.3)
    if L==1:
        for t in (-1,1):
            solid('stone',-8.8,3.70+1.67*t,.59,4.03,.26,1.18)
        solid('stone',-10.88,3.7,.59,.22,3.29,1.18)

# Reuse the room's carved furniture at human scale in its own bays. No
# decorative copy becomes a new interactive chest, shelf or drawbridge.
sets={1:(8,9,13),2:(5,6,8,9),3:(1,10,11,12,9),4:(8,9,10,6),5:(9,4,11,6),
      6:(4,10,6),7:(3,6,8,9,11),8:(5,6,7),9:(7,8,11),10:(5,4),11:(6,16),
      12:(6,8,16,18),13:(5,6,7,8,12),14:(8,12,13,2),15:(9,10,14),16:(7,10,17)}
def place(n,x,y):
    src=next((g for name,g in groups.items() if name.startswith(f'Items | {L:02}-{n:02} ')),None)
    if not src:return
    vs,fs,ms=src
    if not vs or len(fs)>4300:return
    low=[min(p[k] for p in vs) for k in range(3)]
    hi=[max(p[k] for p in vs) for k in range(3)]
    w,d,h=[b-a for a,b in zip(low,hi)]
    if max(w,d)>5.81 or min(w,d)<.23 or h<.38 or h>high-.141 or low[2]>.41:return
    dx=x-(low[0]+hi[0])*.5;dy=y-(low[1]+hi[1])*.5
    poly_multi=[(a+dx,b+dy,c-low[2]+.015) for a,b,c in vs]
    dst=groups['Great rooms | Furnished bays']
    offset=len(dst[0]);dst[0].extend(poly_multi)
    dst[1].extend(tuple(j+offset for j in f) for f in fs);dst[2].extend(ms)
    block(x,y,h*.5,w,d,h)

for s in sides:
    # Leave links clear at the gallery centre line. Keep the stairs and
    # opening in the crown slab untouched, including its rotated local axes.
    line=X*.79
    if L in (8,):line=26.4
    if L==11:line=18.25
    if L in (12,13):line=62.
    n=3 if L<7 else (4 if L==7 else 2)
    if L>=12:n=5
    bay=(Y-3.3)/n
    for t in sides:
        if L==8 and s==1 and t==1:continue
        for j in range(n):
            y=t*((j+.5)*bay+1.85)
            if abs(y)<3.5 or (L==8 and abs(y+3)<4.2):continue
            if L in (12,13) and (abs(y-4.06)<4.7 or (abs(y)<10. and s<0)):continue
            arch(s*line,y,bay,high)
            for k in (-1,1):
                p=y+k*bay*.5
                if k==-1 and t>0 and j>0 or k==1 and t<0 and j>0:continue
                if L==8 and abs(p+3)<3:continue
                pillar(s*line,p,high,.248 if L<7 else .416)
                lamp(s*line-s*.38,p,2.16)
            if L in (12,13) and j<1:continue
            options=sets[L]
            place(options[(j+(s>0)+2*(t>0))%len(options)],s*(line+(X-line)*.49),y)
            # Carved oak benches underneath the vaults.
            u=s*(line-min((line-ix)*.43,4.2))
            if L==11 and s==1 and abs(y)<5:continue
            if L==8 and abs(y+3)<6:continue
            width=min(2.92,bay*.48)
            solid('oak',u,y,.468,.608,width,.104)
            for k in sides:
                box('dark',u,y+k*(width*.5-.22),.205,.447,.142,.417)
                box('brass',u,y+k*(width*.5-.22),.11,.46,.154,.06)
            box(accent,u,y,.546,.584,width-.056,.066)
            block(u,y,.25,.61,width,.50)
    # Outer perimeter colonnade supports at measured intervals.
    if L>=12:
        for t in sides:
            for k in range(3):
                x=s*(.36+.133*k)*X
                if (L in (14,15,16) and 20<abs(x)<30) or (L==12 and x>77):continue
                pillar(x,t*(Y-5.),high,.52)
                lamp(x,t*(Y-5.)-.544,2.56)
print('Expanded centre',L,'original',layout.core,'new',tuple(round(2*v,2) for v in (X,Y)),flush=True)
