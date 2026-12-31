"""Ravenhollow public court, trading arcades and observatory. Units in metres."""
import math, random
from math import cos, sin, pi, tau, hypot, radians, degrees
from mathutils import Vector

rng = random.Random(713+level)
title = {12:'Throne Hall',14:'Royal Arcade',15:'Crown Gallery'}[level]
def item(label):
    group(title+' | '+label)

def beam(m,a,b,w,d=None):
    v=Vector(b)-Vector(a)
    box(m,*((Vector(a)+Vector(b))*.5),v.length,w,d or w,
        degrees(math.atan2(v.y,v.x)),-degrees(math.atan2(v.z,hypot(v.x,v.y))))

def line(m,p,q,w,z):
    dx,dy=q[0]-p[0],q[1]-p[1]
    length=hypot(dx,dy)
    u,v=-dy*w/(2*length),dx*w/(2*length)
    face(m,[(x+t*u,y+t*v,z) for (x,y),t in ((p,-1),(q,-1),(q,1),(p,1))])

def tile(m,x,y,z,w,d):
    face(m,[(x+a*w/2,y+b*d/2,z) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]])

def star(x,y,z,r,m='gold',n=8):
    for j in range(n):
        a=tau*j/n
        face(m,[(x+d*cos(a+t),y+d*sin(a+t),z) for t,d in
                [(-pi/n,r*.235),(0,r*(1 if j%2==0 else .65)),(pi/n,r*.235),(0,0)]])

def rug(x,y,w,d,m,z=.028):
    for i,(k,t) in enumerate(((0,'dark'),(.05,'gold'),(.09,m),(.205,'brass'),(.238,m))):
        tile(t,x,y,z+i*.002,w-2*k,d-2*k)
    for s in (-1,1):
        for j in range(int(d*2)):
            star(x+s*(w*.5-.145),y-d*.5+.27+j*.49,z+.012,.072,'gold',4)

def post(x,y,h,r=.32,collide=True):
    cyl('stone',x,y,h*.5,r,h,9,r*.87)
    for z,d,t,m in [(.09,.18,1.41,'shade'),(.285,.21,1.19,'trim'),(.48,.09,1.1,'brass'),
                    (h-.53,.09,1.06,'gold'),(h-.32,.32,1.29,'trim'),(h-.09,.18,1.5,'stone')]:
        cyl(m,x,y,z,t*r,d,8)
    if h>3.30:
        # Raised ribs and layered capitals on tall posts.
        for j in range(4):
            a=pi/4+j*pi/2
            cyl('trim',x+r*.895*cos(a),y+r*.895*sin(a),h*.5,r*.171,h-1.02,5,r*.139)
        cyl('brass',x,y,h-.18,1.362*r,.06,8)
    if collide:block(x,y,h*.5,2.35*r,2.35*r,h)

def arch(x,y,z,r,h,side=False,w=.22,m='trim',rounded=False):
    # Mortared voussoirs with a narrow gilded inner reveal.
    def pos(u,v,t):
        return (x+t,y+u,z+v) if side else (x+u,y+t,z+v)
    for sign in (-1,1):
        def at(i,q,t):
            a=i*pi/16
            f=cos(a) if rounded else 2*cos(a*2/3)-1
            rise=sin(a) if rounded else 2*sin(a*2/3)/math.sqrt(3)
            return pos(sign*(r+q)*f,(h+q)*rise,t)
        for j in range(8):
            loop=[at(i,q,t) for t in (-w,w) for i,q in ((j,0),(j+1,0),(j+1,w),(j,w))]
            poly(m if j%2 else 'stone',loop,[(0,1,2,3),(4,7,6,5),(0,4,5,1),(2,6,7,3)])
            beam('brass',at(j,0,-w-.006),at(j+1,0,-w-.006),.045)
    box('trim',x,y,z+h+.045,.27,.37,.34)

# Enamels. Colour names also select the luminous glass shader in the mobile build.
palette.update(rubyglass='ed2518', fireglass='ff6a17', sunpane='ffce5f',
               moonpane='2650e7', frostpane='8dbbff', daypane='ffe6be',
               velvet='800b1d', brocade='a61422', lead='352329', shadow='410915',
               citron='e9a627', saffron='d69d4d', berry='a4494a', topaz='996938',
               verdant='527e35', tea='809738')

def cord(m,pts,width):
    # Continuous narrow facing on a vertical surface. Band widths are in metres.
    for a,b in zip(pts,pts[1:]):
        dx,dz=b[0]-a[0],b[2]-a[2]
        s=width/(2*hypot(dx,dz))
        face(m,[(p[0]-k*s*dz,p[1],p[2]+k*s*dx) for p,k in ((a,-1),(b,-1),(b,1),(a,1))])

def rose():
    # Twelve lancets around the gold sun. A smaller hoop of quatrefoils
    # occupies the space between petal tips and the outer reveal.
    x,y,z=0,9.90,7.91
    def P(u,v,d=0):return (x+u,y-d,z+v)
    def ray(a,r,s=0,d=0):return P(r*cos(a)-s*sin(a),r*sin(a)+s*cos(a),d)
    def ring(a,r,rad,m,d,n=12):
        face(m,[ray(a,r+rad*cos(i*tau/n),rad*sin(i*tau/n),d) for i in range(n)])
    ring(0,0,3.13,'lead',0,72)
    for j in range(12):
        a=tau*j/12
        for s in (-1,1):
            def petal(m,pts,d):
                p=[ray(a,r,s*v,d) for r,v in pts]
                face(m,p if s>0 else p[::-1])
            petal('sunpane',[(.30,.015),(1.5,.016),(.95,.121),(.67,.11)],.018)
            petal('fireglass',[(.65,.147),(.94,.161),(1.61,.028),(2.17,.025),(1.76,.31),(1.23,.278)],.021)
            petal('rubyglass',[(1.44,.333),(1.78,.349),(2.26,.018),(2.48,.019),(2.35,.255),(2.03,.469)],.024)
            petal('fireglass',[(2.57,.022),(2.93,.024),(2.86,.39),(2.62,.323),(2.39,.286)],.025)
            petal('rubyglass',[(2.42,.323),(2.56,.36),(2.39,.528),(2.12,.521)],.027)
            rod('brass',ray(a,.30,s*.063,.057),ray(a,2.11,s*.565,.057),.026,5)
        b=a+pi/12
        ring(b,2.65,.342,'lead',.039)
        for i in range(4):
            t=tau*i/4
            face('fireglass' if i%2 else 'rubyglass',
                 [ray(b,2.65+.146*cos(t)+.144*cos(t+k*pi/4),
                       .146*sin(t)+.144*sin(t+k*pi/4),.049) for k in range(-3,4)])
        ring(b,2.65,.075,'sunpane',.064,8)
        ring(b,2.119,.055,'sunpane',.064,8)
        ring(b,1.63,.098,'fireglass',.036,8)
        ring(b,1.12,.053,'sunpane',.035,8)
    for r,w,d,m in [(3.11,.19,.01,'trim'),(3.24,.07,.056,'shade'),(3,.095,.10,'brass'),(2.96,.036,.15,'gold'),(.325,.084,.127,'brass')]:
        hoop(x,y-d,z,r,w,w,m,pi/2,n=48 if r>1 else 16)
    ball('sunpane',x,y-.11,z,.285,.116,.285,16,6)

def pane(x,y,z,w,h,side=False,azure=False):
    # Double lancets with quatrefoil tracery and small leaded panes. Face
    # the recessed glass into the chamber on both the east and west walls.
    s=1 if x<0 else -1
    def P(u,v,d=0):return (x+s*d,y+s*u,z+v) if side else (x+u,y-d,z+v)
    def rim(a,b,t,m='brass'):
        dx,dz=b[0]-a[0],b[1]-a[1]
        k=t/(2*hypot(dx,dz))
        face(m,[P(q[0]-k*dz*j,q[1]+k*dx*j,.037) for q,j in ((a,-1),(b,-1),(b,1),(a,1))])
    shoulder=h-w*.60
    edge=[(-w/2,0),(w/2,0),(w/2,shoulder),(.42*w,h-.32*w),(.25*w,h-.13*w),
          (0,h),(-.25*w,h-.13*w),(-.42*w,h-.32*w),(-w/2,shoulder)]
    face('lead',[P(u,v) for u,v in edge])
    for a,b in zip(edge,edge[1:]+edge[:1]):beam('trim',P(*a),P(*b),.15)
    beam('trim',P(0,0),P(0,h-.51*w),.108)
    for t in (-1,1):
        u0=t*.239*w
        def U(u,v,d=.017):return P(u0+u*w,v,d)
        top=shoulder-.13*w
        whole=[(-.191,0),(.191,0),(.191,top),(.146,top+.15*w),(0,top+.30*w),(-.146,top+.15*w),(-.191,top)]
        face('moonpane' if azure else 'daypane',[U(a,b) for a,b in whole])
        for a,b in zip(whole[2:],whole[3:]):rim((u0+a[0]*w,a[1]),(u0+b[0]*w,b[1]),.047)
        n=max(2,round(top/(.24*w)))
        stride=top/n
        for i in range(n):
            v=(i+.5)*stride
            for j in (-1,1):
                face(('frostpane' if i%3==1 else 'blue') if azure else ('linen' if i%2 else 'white'),
                     [U(.096*j+a,v+b*stride,.029) for a,b in [(-.086,0),(0,-.46),(.086,0),(0,.46)]])
            if i%4==1:rim((u0-.192*w,v),(u0+.192*w,v),.023,'lead')
    for i in range(4):
        a=i*pi/2
        face(('moonpane' if i%2 else 'frostpane') if azure else 'daypane',
             [P((.084*cos(a)+.081*cos(a+k*pi/4))*w,
                h+(-.336+.084*sin(a)+.081*sin(a+k*pi/4))*w,.026) for k in range(-3,4)])
    beam('trim',P(-w*.60,0),P(w*.60,0),.27)

def silk(x,y,top,low,w,swag,shade='velvet'):
    # Half canopy. Use a scalloped fold surface, then the swept side panel.
    side=1 if w>0 else -1
    nx,ny=(30,20) if level==12 else (18,12)
    def A(i,j):
        f=i/nx
        return (x+w*f,y-.086*sin(i*pi/3)-.18*sin(pi*j),
                top-.23*f-swag*(.63+.42*j)*sin(f*pi)-.69*j)
    for i in range(nx):
        for j in range(3):
            vs=[A(i+p,(j+q)/3) for p,q in ((0,0),(0,1),(1,1),(1,0))]
            face(shade if j%2==0 else 'brocade',vs if side>0 else vs[::-1])
        if i%2==0 and (i or side==1):
            u,v,b=A(i,1)
            cyl('gold',u,v-.04,b-.068,.022,.157,5,.013)
    for j in (0,1):
        cord('gold',[(u,v-.029,b) for u,v,b in (A(i,j) for i in range(nx+1))],.054)
    def B(i,j):
        a=i/ny
        v=(1.02,1.035,1.015,1.0,1.012,1.078)[j]
        b=(.66,.578,.391,.21,.248,.417)[j]
        f=(1,.855,.622,.347,.261,0)[j]
        return (x+w*(v-b*(1-a)),y+.12-.088*sin(i*1.57)-.21*f*f*(1-a),
                low+(top-low-.23)*f+.084*sin(i*1.47) * (j==5))
    for j in range(5):
        for i in range(ny):
            pts=[B(i+p,j+q) for p,q in ((0,0),(0,1),(1,1),(1,0))]
            face((shade,'brocade',shade,'shadow')[i%4],pts if side>0 else pts[::-1])
    for i in (0,1,ny):
        cord('gold' if i!=1 else 'brass',[(u,v-.031,b) for u,v,b in (B(i,j) for j in range(6))],.05)
    cord('gold',[(u,v-.036,b) for u,v,b in (B(i,5) for i in range(ny+1))],.055)
    u,v,b=B(0,3)
    rod('gold',(u,v-.125,b),B(20,3),.064,6)
    cyl('gold',u,v-.125,b-.18,.018,.36,5)
    ball('gold',u,v-.125,b-.316,.069,.072,.084,6,3)
    cyl('brass',u,v-.125,b-.467,.104,.245,7,.043)

def banner(x,y,z,w,h,m='navy',s=1):
    pts=[(x+a*w,y,z+b*h) for a,b in [(-.5,0),(-.5,-.78),(0,-1),(.5,-.78),(.5,0)]]
    face(m,pts)
    for a,b in zip(pts,pts[1:]+pts[:1]):beam('gold',a,b,.047)
    rod('brass',(x-.61*w,y,z),(x+.61*w,y,z),.057)
    # The raven's tail, breast and beak are cut from a single appliqué.
    silhouette=[(x+s*a*w,y-.03,z-h*.424+b*w) for a,b in
         [(-.37,-.39),(-.21,-.085),(-.128,.15),(.08,.27),(.145,.37),(.255,.38),(.36,.27),(.26,.265),(.23,.04),(.085,-.15),(.075,-.224),(.156,-.255),(-.02,-.257),(-.04,-.15)]]
    face('black' if m=='red' else 'gold',silhouette[::-1] if s==1 else silhouette)

def lamp(x,y,z,chain=0):
    if chain:rod('iron',(x,y,z+.32),(x,y,z+chain),.021,5)
    for side in (-1,1):cyl('brass',x,y,z+side*.281,.189,.143,6,.074 if side>0 else .19)
    cyl('flame',x,y,z,.147,.48,6)
    for a in range(3):
        rod('dark',(x+.154*cos(a*tau/3),y+.154*sin(a*tau/3),z-.22),
            (x+.154*cos(a*tau/3),y+.154*sin(a*tau/3),z+.22),.015,4)
    light(title+' lantern',(x,y-.20,z),92,.27)

def table(x,y,w,d,h=.87):
    block(x,y,h/2,w,d,h)
    for s in (-1,1):
        for t in (-1,1):box('oak',x+s*(w/2-.12),y+t*(d/2-.105),h/2,.123,.123,h-.055)
    box('dark',x,y,h-.132,w-.12,d-.115,.17)
    box('brass',x,y,h-.083,w+.015,d+.015,.035)
    box('oak',x,y,h-.036,w,d,.072)

def bookcase(x,y,w=2.7):
    block(x,y,1.52,w,.57,3.04)
    box('dark',x,y+.205,1.52,w,.132,3.04)
    for s in (-1,1):box('oak',x+s*w/2,y,1.48,.127,.57,2.96)
    for j in range(6):
        z=.22+j*.55
        box('oak',x,y,z,w+.22,.58,.076)
        if j==5:break
        for i in range(int((w-.18)/.176)):
            h=rng.uniform(.26,.462)
            box(rng.choice(['oak','wood','wine','navy','green','shade']),x-w*.5+.18+i*.176,y-.061,z+.043+h/2,.163,.349,h)
        box('brass',x,y-.30,z,w+.12,.024,.025)
    box('dark',x,y,3.098,w+.27,.64,.118)
    box('gold',x,y,3.021,w+.248,.615,.019)
    for t in (-1,1):
        box('brass',x+t*w/2,y-.295,1.48,.031,.035,2.951)
        trefoil(x+t*w/2,y-.187,3.14,.126)

def shell():
    # Leave a broad opening in each side wall for the outer stairs.
    for s in (-1,1):
        item('Outer curtain '+str(s))
        for t in (-1,1):
            h=6.34 if t==1 else 3.72
            solid('stone',s*18.59,t*8.49,h/2,.48,12.34,h)
            box('trim',s*18.59,t*8.49,h,.66,12.37,.23)
            for i in range(1,round(h/.63)):
                box('shade',s*18.341,t*8.49,i*.63,.024,12.34,.017)
            post(s*18.49,t*2.47,4.48,.34)
            for y in (4.9,8.74,12.58):
                pane(18.29*s,y*t,.69,2.05,4.84 if t==1 else 2.66,True,level==15)
        arch(18.49*s,0,4.48,2.47,2.68,True,.34)
        lamp(18.49*s,0,4.27,2.95)
        solid('stone',s*10.32,-14.49,1.3,16.48,.48,2.6)
        box('trim',s*10.32,-14.49,2.67,16.50,.57,.168)
        for dx in (4,7,10,13,16):
            pane(dx*s,-14.74,.33,1.49,2.10)
            post((dx+1.37)*s,-14.49,2.81,.256,False)
        post(s*2.17,-14.49,3.43,.289)
        banner(3.10*s,-14.81,2.88,1.01,2.37,'navy',s)
    arch(0,-14.49,3.43,2.17,1.63,w=.35)

def trefoil(x,y,z,r,d=0):
    # Decorative finial on a raised metal or dark wood pin.
    cyl('brass',x,y,z+.33*r,.71*r,.66*r,6,.46*r)
    cyl('gold',x,y,z+1.08*r,.49*r,.92*r,6,r)
    cyl('gold',x,y,z+2.25*r,r,1.42*r,6,.032*r)
    if d:ball('rubyglass',x,y-r*.83,z+1.54*r,.36*r,.31*r,.49*r,6,3)

def throne():
    # Stitched, buttoned velvet, lancet back and chased arms.
    box('brocade',0,8.658,2.34,1.44,.067,2.22)
    for n in range(6):
        for j in range(5):
            x=(j-2+.46*(n%2))*.254
            z=1.51+.34*n
            if j==4 and n%2:continue
            face('velvet',[(x,8.614,z-.165),(x+.122,8.614,z),(x,8.614,z+.165),(x-.122,8.614,z)])
            ball('gold',x,8.608,z,.024,.028,.029,5,3)
    for n in range(7):
        x=(n-3)*.212
        top=4.258-abs(x)*1.12
        cyl('brass',x,8.72,(3.317+top)*.5,.066,top-3.317,6)
        trefoil(x,8.716,top,.087 if n!=3 else .143,n==3)
    for i in (-1,1):
        for r in (.708,.57):
            points=[(i*r,8.575,1.301),(i*r,8.575,2.83),
                    (i*r*.88,8.575,3.21),(i*r*.51,8.575,3.51),(0,8.575,3.79)]
            for a,b in zip(points,points[1:]):rod('gold' if r>.6 else 'brass',a,b,.039,7)
        for y,z in [(7.84,1.69),(8.89,3.74)]:
            x=.83*i
            for v,r in [(.832,.19),(1.03,.145),(z-.133,.145),(z,.18)]:
                cyl('brass',x,y,v,r,.084,8)
            ball('gold',x,y,z+.117,.124,.124,.147,8)
            ball('rubyglass',x,y-.162,z,.058,.027,.058,6,3)
        for y in (8.07,8.24,8.41,8.58):
            cyl('dark',.8*i,y,1.571,.079,.372,6)
            cyl('gold',.8*i,y,1.61,.092,.065,6)
        box('brocade',.8*i,8.311,1.742,.22,.753,.138)
        for y in (7.93,8.69):cyl('gold',.81*i,y,1.768,.142,.06,7)
        # Gold braid along each step and riser of the carpet.
        for k in range(4):
            v=5.43+.31*k
            box('brass',2.44*i,v-.004,.131+k*.17,1.76-.22*k,.036,.051)
            box('velvet',.719*i,v-.006,.079+k*.17,1.438,.021,.16)
            for x in (1.237,1.347):
                box('gold',x*i,v+.149,.184+k*.17,.029,.31,.006)
                box('gold',x*i,v-.021,.087+k*.17,.029,.018,.174)
    banner(0,8.499,3.28,.757,1.27,'red')

def carpet():
    for i in (-1,1):
        for j in range(39):
            x,y=i*1.332,-13.94+j*.49
            for s in (-1,1):
                line('gold',(x,y-.245),(x+s*.116,y),.022,.044)
                line('gold',(x+s*.116,y),(x,y+.245),.022,.044)
            star(x,y,.046,.081,'gold',4)
            star(i*1.138,y+.235,.043,.088,'brass',4)
            # Low-contrast damask in the centre of the runner.
            if abs(y)>1.56:
                for k in range(3):
                    star((k+.5)*.335*i,y+.245*(k%2),.039,.164,'velvet',4)
        tile('gold',1.212*i,-4.43,.042,.022,19.29)
        tile('brass',1.074*i,-4.43,.041,.028,19.29)

def choir(s,u):
    # The high pointed backs face inward. All relief stays inside the stall.
    x=s*6.825
    box('dark',x,u,1.586,.081,.824,1.14)
    for t in (-1,1):
        a=(x-.042*s,u+.404*t,1.786)
        b=(x-.042*s,u+.322*t,2.093)
        c=(x-.042*s,u,2.438)
        beam('wood',(a[0],a[1],.849),a,.046)
        beam('brass',a,b,.053)
        beam('brass',b,c,.053)
        cyl('brass',6.92*s,u+.502*t,2.96,.082,.218,5,.001)
        beam('oak',(6.807*s,u+.495*t,2.154),(6.807*s,u,2.904),.127)
        beam('brass',(5.72*s,u+.48*t,.753),(6.78*s,u+.48*t,.882),.072)
    cyl('brass',5.54*s,u,1.258,.113,.098,6,.055)
    cyl('linen',5.54*s,u,1.407,.046,.226,6)
    cyl('flame',5.54*s,u,1.588,.046,.14,5,.003)
    box('dark',5.40*s,u,.596,.032,.964,.842)
    for t in (-1,1):box('wood',5.38*s,u+.39*t,.596,.024,.045,.797)

def scribes(x,y):
    # Inked lines, wax seal, gilt codex, brass pen stand and folded map.
    for k in range(7):
        tile('dark',x-.016,y-.117+k*.036,.878,.316+(k%4)*.072,.0063)
    cyl('red',x+.214,y+.121,.885,.041,.015,8)
    box('green',x-.731,y+.056,.921,.398,.547,.103)
    box('linen',x-.725,y+.043,.928,.392,.54,.074)
    box('brass',x-.731,y+.056,.978,.225,.049,.006)
    for k in (-1,1):
        face('linen',[(x+.663,y-.01,1.044),(x+.8+.059*k,y-.01,1.239),
                      (x+.882,y-.01,1.375),(x+.753+.063*k,y-.01,1.16)])
    cyl('brass',x+.61,y,1.012,.086,.036,8)
    box('dark',x,y-.711,.639,.7,.609,.09)
    box('wine',x,y-.711,.71,.663,.584,.098)

def court():
    item('Black and ivory pavement')
    for i in range(-6,7):
        for j in range(-10,8):
            for a in (0,.5):
                x,y=1.23*(i+a),1.23*(j+a)
                if abs(x)>7.41:continue
                face('coal' if a else 'marble',[(x+dx,y+dy,.021) for dx,dy in ((-.608,0),(0,-.608),(.608,0),(0,.608))])
    rug(0,-3.23,3.38,22.1,'brocade')
    carpet()
    item('Privy council chamber')
    solid('stone',0,14.64,3.83,37.61,.54,7.66)
    box('trim',0,14.64,7.72,37.65,.71,.19)
    for x in (-16,-13,-10,0,10,13,16):pane(x,14.35,.78,2.33,5.95)
    for x in (-4.44,4.44):bookcase(x,13.99,3.85)
    cyl('oak',0,12.47,.849,1.64,.16,16)
    cyl('dark',0,12.47,.40,.45,.80,8)
    block(0,12.47,.46,3.12,3.12,.92)
    for k in range(8):
        a=tau*k/8
        tile('linen',1.14*cos(a),12.47+1.14*sin(a),.936,.36,.26)
    item('Sanctuary and clerestory')
    solid('shade',0,10.43,5.87,12.26,.52,11.74)
    for s in (-1,1):
        post(s*5.99,10.04,10.15,.52)
        post(s*4.47,10.02,7.38,.44)
        pane(s*3.91,10.121,2.24,1.20,5.61)
        if s==1:banner(s*5.25,9.42,9.15,1.63,5.76,'red',s)
        for x in (8.53,17.61):
            post(s*x,9.99,7.12,.389)
        for z in (1.26,2.11,3.76,5.22):box('trim',s*5.27,10.122,z,.99,.13,.087)
    arch(0,10.01,7.38,4.47,4.51,w=.36)
    item('Standard wall pivots')
    for side in (-1,1):
        for offset in (-.646,.646):
            bx=5.25*side+offset
            rod('brass',(bx,9.34,9.15),(bx,10.23,9.15),.032,10)
            rod('gold',(bx,9.392,9.15),(bx,9.462,9.15),.058,12)
    item('Sunburst rose in ruby and amber glass')
    rose()
    item('Raised court and canopy')
    for k in range(4):
        box('marble',0,7.63+.155*k,.085+.17*k,7.1-.29*k,4.4-.31*k,.17)
        box('red',0,5.586+.31*k,.174+.17*k,2.88,.31,.01)
    slope=math.atan2(.68,1.24)
    block(0,6.05+.05*sin(slope),.34-.05*cos(slope),5.95,hypot(1.24,.68),.10,degrees(slope))
    block(0,8.25,.34,5.95,3.16,.68)
    box('wine',0,8.19,.696,2.86,3.05,.022)
    for s in (-1,1):
        post(2.43*s,8.88,5.33,.13)
        silk(0,8.56,5.79,.74,s*2.51,.71)
        for x,y,h in [(2.53*s,7.14,2.39),(3.89*s,6.25,3.46)]:candles(x,y,h)
    item('Crimson throne')
    block(0,8.39,1.84,1.72,1.36,2.37)
    for z,w,d,h,m in [(.886,1.72,1.22,.38,'dark'),(1.096,1.87,1.34,.12,'gold'),(1.23,1.61,1.19,.21,'red')]:
        box(m,0,8.39,z,w,d,h)
    box('oak',0,8.94,2.21,1.87,.31,2.91)
    box('wine',0,8.735,2.32,1.56,.12,2.26)
    for s in (-1,1):
        box('brass',.79*s,8.39,1.52,.22,1.29,.29)
        for y,h in ((7.84,1.87),(8.89,3.81)):
            cyl('gold',s*.83,y,(.67+h)*.5,.132,h-.67,8)
            cyl('gold',s*.83,y,h+.27,.17,.56,7,.009)
        beam('gold',(s*.83,8.68,3.29),(0,8.68,4.31),.142)
    throne()
    for s in (-1,1):
        item('Side arcade '+str(s))
        for y in (-13,-7.3,-2.56,2.56,7.30):
            post(s*8.34,y,4.77,.336)
            lamp(s*7.84,y,3.31,1.49)
        for a,b in [(-13,-7.3),(-7.3,-2.56),(-2.56,2.56),(2.56,7.3)]:
            arch(8.34*s,(a+b)/2,4.77,(b-a)/2,2.34,True,.263)
        for y in (-11.43,-7.62,-3.81,3.81):
            item('Carved choir stalls %s %s'%(s,y))
            for i in (-1,0,1):
                u=y+i*1.17
                choir(s,u)
                box('dark',6.45*s,u,.35,1.21,1.112,.70)
                box('oak',6.93*s,u,1.15,.173,1.146,2.29)
                box('wine',6.37*s,u,.746,.90,1.03,.095)
                for t in (-1,1):
                    cyl('oak',6.92*s,u+.502*t,1.44,.073,2.88,5,.023)
                    beam('brass',(6.798*s,u+.51*t,2.19),(6.798*s,u,2.82),.071)
                box('oak',5.56*s,u,.592,.31,1.143,1.19)
                box('brass',5.56*s,u,1.18,.31,1.143,.059)
            block(6.215*s,y,1.17,1.7,3.49,2.34)
        for y in (-7.86,6.34):
            item('Court carpet %s %s'%(s,y))
            rug(s*13.33,y,7.01,10.73 if y<0 else 7.85,'wine')
        for j,y in enumerate((-11.33,-9.27,-7.21,-5.15,-3.09,3.42,5.48,7.54)):
            for x in (11.63,15.13):
                item(('Scribe desk' if s<0 else 'Petitioner pew')+' %s %s'%(x,j))
                if s<0:
                    table(-x,y,2.32,.886)
                    scribes(-x,y)
                    tile('linen',-x,y,.875,.60,.365)
                    cyl('iron',-x+.61,y,.949,.079,.145,6)
                    rod('linen',(-x+.61,y,.95),(-x+.78,y+.03,1.32),.019,4)
                    box('oak',-x,y-.71,.329,.63,.55,.58)
                else:
                    box('oak',x,y,.435,2.79,.61,.16)
                    box('dark',x,y-.26,.668,2.8,.11,.76)
                    for t in (-1,1):
                        box('wood',x+1.28*t,y,.447,.149,.711,.894)
                        cyl('brass',x+1.28*t,y-.234,.993,.092,.21,5,.002)
                    box('brass',x,y-.267,1.047,2.832,.128,.064)
                    box('wine',x,y+.043,.542,2.334,.465,.063)
                    block(x,y,.494,2.8,.64,.987)
        for x in (11.4,15.17):
            item('Wing shelves '+str(x*s))
            bookcase(x*s,13.921)

def candles(x,y,h):
    if level==12 and (x<0 or h<3):
        block(x,y,h/2,.44,.44,h)
        light(title+' candelabra',(x,y,(.68 if h<3 else .021)+1.801),110)
        return
    cyl('brass',x,y,.5*h,.085,h,7)
    cyl('brass',x,y,.123,.364,.236,8,.11)
    block(x,y,h/2,.44,.44,h)
    for z,r,m in [(.051,.39,'dark'),(.187,.279,'gold'),(.384,.164,'brass'),(h*.53,.118,'gold'),(h-.427,.132,'brass'),(h-.31,.175,'gold')]:
        cyl(m,x,y,z,r,.076,8)
    for i in (-2,-1,0,1,2):
        u=x+.21*i
        if i:
            rod('brass',(x,y,h-.361),(u,y,h-.57),.03,5)
            rod('gold',(u,y,h-.57),(u,y,h-.18*abs(i)),.025,6)
        cyl('gold',u,y,h-.18*abs(i)-.033,.057,.089,7,.113)
        cyl('brass',u,y,h-.18*abs(i)+.011,.145,.028,7)
        rod('gold',(x,y,h-.34),(u,y,h-.18*abs(i)),.039,5)
        cyl('linen',u,y,h+.13-.18*abs(i),.048,.29,6)
        cyl('flame',u,y,h+.37-.18*abs(i),.051,.19,5,.006)
    light(title+' candelabra',(x,y,1.822 if level==12 else h+.43),110)

def citrus(x,y):
    item('Citron tree %s %s'%(x,y))
    cyl('clay',x,y,.45,.366,.90,10,.56)
    cyl('brass',x,y,.83,.59,.109,10)
    cyl('oak',x,y,1.29,.103,1.19,7)
    block(x,y,1.14,1.06,1.06,2.28)
    for k in range(9):
        t=tau*k/9
        u,v=x+.45*cos(t),y+.45*sin(t)
        ball('leaf' if k%2 else 'green',u,v,2+.22*sin(3*t),.54,.54,.56,6,3)
        ball('citron',x+.958*cos(t),y+.958*sin(t),2+.19*sin(3*t),.124,.124,.15,5,3)
    ball('green',x,y,2.44,.68,.68,.61,7,3)
    # Serrated leaf sprays break up the silhouette of the foliage.
    for i in range(32):
        a=i*2.39996
        k=(i%4)*.28
        r=.934-.29*k
        z=1.79+k+.11*sin(i*2)
        q=Vector((x+r*cos(a),y+r*sin(a),z))
        d=Vector((.32*cos(a),.32*sin(a),.22*cos(i*1.3)))
        t=Vector((-.136*sin(a),.136*cos(a),.08))
        vs=[tuple(p) for p in [q-d*.51,q+d*.21-t,q+d,q+d*.21+t,q+d*.38+Vector((0,0,.087))]]
        poly(('verdant','tea','green')[i%3],vs,[(0,1,4),(1,2,4),(2,3,4),(3,0,4)])

def showcase(x,y,kind):
    # Small repoussé panels. Every shop has a different counter and
    # curtain colour, with a medallion hanging below the vaulted fascia.
    cover={'Silks':'brocade','Jewels':'velvet','Perfumer':'navy','Goldsmith':'dark'}[kind]
    for k in range(-1,2):
        u=x+k*1.202
        box(cover,u,y+.744,.681,1.17,.041,.654)
        for s in (-1,1):
            box('brass',u+.562*s,y+.711,.679,.028,.036,.587)
            box('brass',u,y+.711,.68+.269*s,1.128,.036,.024)
        pts=[(u+.452*cos(t*pi/4),y+.687,.681+.217*sin(t*pi/4)) for t in range(9)]
        cord('gold',pts,.022)
        for j in range(6):
            a=j*pi/3
            face('gold',[(u+.403*cos(a)*p-.088*sin(a)*v,y+.678,.681+.169*sin(a)*p+.057*cos(a)*v)
                         for p,v in ((.11,0),(.53,-1),(.94,0),(.53,1))])
    rod('gold',(x,y-.152,5.17),(x,y-.152,5.922),.064,7)
    ball('brass',x,y-.172,5.663,.261,.064,.274,8,3)
    ball(cover,x,y-.208,5.663,.211,.074,.211,8,3)
    for j in range(8):
        a=j*pi/4
        face('gold',[(x+.174*cos(a)*p-.034*sin(a)*v,y-.292,5.661+.174*sin(a)*p+.034*cos(a)*v)
                     for p,v in ((.07,0),(.31,-1),(1,0),(.31,1))])
    for k in range(3):
        box('brass',x,y+3.552,.87+k*.825,4.96,.027,.031)
    for k in range(4):
        box('dark',x-2.45+k*4.9/3,y+4.176,1.909,.112,.198,3.717)

def merchandise(a,b,z,m,i,kind):
    if kind=='Goldsmith':
        # Turned chalices with a gilt foot, stem, broad cup and dark interior.
        for dh,r,rt,height,c in ((.041,.195,.071,.082,'gold'),(.197,.042,.056,.242,'brass'),
                                 (.388,.088,.186,.159,'gold'),(.538,.186,.20,.147,'brass'),
                                 (.613,.213,.213,.026,'gold'),(.626,.181,.181,.006,'dark')):
            cyl(c,a,b,z+dh,r,height,8,rt)
    if kind=='Perfumer':
        # Cut-glass decanters with a brass label and a matching crystal stopper.
        r=.167+.018*(i%3)
        cyl('brass',a,b,z+.035,r,.07,8)
        cyl(m,a,b,z+.214,r,.296,8,r*1.31)
        cyl(m,a,b,z+.438,r*1.314,.152,8,.064)
        cyl('gold',a,b,z+.556,.083,.092,7)
        cyl(m,a,b,z+.668,.099,.132,6,.038)
        face('gold',[(a+u,b-.257,z+.256+v) for u,v in ((-.103,0),(0,-.112),(.103,0),(0,.112))])
    if kind=='Silks':
        # A gold woven selvedge and embroidered band at each folded edge.
        for n in range(4):
            for t in (-1,1):
                u=a+.212*t
                c=z+.081+n*.149
                face('gold',[(u+du,b-.337,c+dz) for du,dz in ((-.023,-.056),(.023,-.056),(.023,.056),(-.023,.056))])
            for j in range(3):
                face('brass',[(a+.123*(j-1)+du,b-.34,z+.078+n*.149+dz) for du,dz in ((-.042,0),(0,-.036),(.042,0),(0,.036))])
    if kind=='Jewels':
        cyl('gold',a,b,z+.023,.263,.046,8)
        cyl('brass',a,b,z+.614,.298,.033,8)
        for t in (-1,1):
            rod('gold',(a,b-.291,z+.224),(a+.214*t,b-.266,z+.587),.016,5)
            ball('glass',a+.17*t,b-.287,z+.486,.022,.024,.032,5,3)

def stall(x,y,kind):
    item(kind+' stall '+str(x))
    width=2.74
    # A barrel-vaulted shop with a deep lapis and brass fascia.
    for i in range(16):
        def p(j,z,d):return (x+width*cos(j*pi/16),y+d,3.32+z*sin(j*pi/16))
        for m,z1,z2,v in [('blue',1.96,2.69,-.035),('gold',2.69,2.75,-.035),('gold',1.91,1.96,-.036)]:
            face(m,[p(j,z,v) for j,z in ((i,z2),(i+1,z2),(i+1,z1),(i,z1))])
        for k in range(6):
            a,b=(k+.012)*4.39/6,(k+.988)*4.39/6
            face(('stone','tile','stone','shade','tile')[(k+3*i)%5],
                 [p(j,2.76,v) for j,v in ((i,a),(i+1,a),(i+1,b),(i,b))])
        # Smooth underside and dressed roof seams.
        face('shade',[p(j,2.74,v) for j,v in ((i,0),(i,4.39),(i+1,4.39),(i+1,0))])
        for t in (-1,1):
            cord('gold',[p(i+k*.25,2.33+t*.267*sin(pi*k/4),-.079) for k in range(5)],.039)
        if 2<=i<=13:
            face('gold',[p(i+.5+.179*cos(k*pi/3),2.325+.126*sin(k*pi/3),-.093) for k in range(6)][::-1])
    for s in (-1,1):
        solid('dark',x+s*2.68,y+2.24,1.74,.131,4.29,3.48)
        silk(x,y+.53,5.11,.094,s*2.40,.512)
    solid('oak',x,y+4.41,2.56,5.48,.22,5.12)
    post(x-2.74,y,3.51,.287)
    lamp(x,y+.11,3.72,2.36)
    rug(x,y+2.31,4.82,3.87,'wine')
    table(x,y+1.33,3.79,1.12,1.03)
    showcase(x,y,kind)
    for j in range(3):box('wood',x,y+3.89,.87+j*.825,4.95,.668,.11)
    for j in range(4):
        for i in range(5):
            a=x+(i-2)*(.656 if j==0 else .94)
            b=y+(1.29 if j==0 else 3.81)
            z=1.035 if not j else .925+(j-1)*.825
            m=rng.choice(['red','green','blue','saffron','#5e358c','berry','wine'])
            if not j:
                merchandise(a,b,z,m,i,kind)
                if kind in ('Goldsmith','Perfumer'):continue
            if kind=='Silks':
                for k in range(4):
                    box(m if k%2 else 'tile',a,b,z+.074+k*.149,.592,.559,.146,3*k)
                    box('brass',a,b-.288,z+.074+k*.149,.093,.031,.146)
            elif kind=='Jewels' and not j:
                cyl('wine',a,b,z+.323,.212,.64,8,.29)
                for k in range(5):
                    ball('gold',a+.088*(k-2),b-.258,z+.238+abs(k-2)*.136,.046,.045,.052,5,3)
                ball(m,a,b-.27,z+.155,.081,.075,.118,6,3)
            else:
                r=rng.uniform(.13,.224)
                ball('brass' if kind=='Goldsmith' else m,a,b,z+.218,r,r,.235,6,3)
                cyl('gold',a,b,z+.52,.066,.23,6,.087)
                cyl('wood',a,b,z+.646,.049,.078,5)

def arcade():
    item('Processional lane')
    # Two sweeping bands of tiled quatrefoils outline the merchant street.
    for k in (-1,1):
        xy=[(i*.46,1.49*sin(.105*i)+k*2.87) for i in range(-36,37)]
        for i,(a,b) in enumerate(zip(xy,xy[1:])):
            for w,c,z in [(1.12,'brass',.023),(.994,'#196276',.025)]:
                line(c,a,b,w,z)
            if i%2==0:
                star(*a,.029,.348,'gold',4)
                for s in (-1,1):
                    line('gold',a,(b[0],b[1]+.29*s),.026,.032)
            else:
                for s in (-1,1):
                    line('gold',(a[0],a[1]+.29*s),b,.026,.032)
    for j,(x,y,kinds) in enumerate([(-8.91,5.57,['Silks','Perfumer','Jewels','Goldsmith']),
                        (-14.73,-11.69,['Perfumer','Goldsmith']), (5.49,-11.69,['Jewels','Silks'])]):
        for i,kind in enumerate(kinds):stall(x+i*5.48,y,kind)
        post(x+(len(kinds)-.5)*5.48,y,3.51,.29)
        banner(x-2.74,y-.53,3.36,1.13,2.22)
    item('Courtyard wall')
    solid('stone',0,14.571,.701,37.55,.54,1.402)
    for i in range(-6,7):
        post(i*2.82,14.572,4.64,.21)
        if i!=6:arch(i*2.82+1.41,14.57,4.64,1.41,1.39,w=.15)
    for s in (-1,1):
        for y in (-7.28,3.16):citrus(s*16.48,y)
    for x,y in [(-15.96,11.54),(-11.08,11.61),(-15.53,5.63),(14.52,9.44),(14.93,-12.67),(3.06,4.73),(-3.23,-11.07)]:
        citrus(x,y)
    item('Citrus court fountain')
    x,y=-13.48,8.71
    block(x,y,1.04,2.54,2.54,2.08)
    for z,r in ((.31,1.54),(1.385,.87),(2.215,.41)):
        cyl('trim',x,y,z,r*.79,.43,12,r)
        cyl('glass',x,y,z+.225,r*.924,.024,12)
        cyl('stone',x,y,z+.54,.158,.86,7)
        if z>.36:
            for i in range(7):
                t=i*tau/7
                rod('glass',(x+r*cos(t),y+r*sin(t),z+.22),(x+r*1.12*cos(t),y+r*1.12*sin(t),z-.67),.036,4)
    for i in range(27):
        u=-17.71+i*.52
        ball('green',u,14.25,5.81,.551,.62,.45,6,3)
        for j in range(i%4+1):
            cyl('#9d66b6' if j%2 else '#e8b2ff',u+.09*j,13.78,5.62-.33*j,.22,.52,6,.064)
    item('Garden tea table')
    rug(11.36,-4.26,5.47,4.24,'#236776')
    cyl('trim',11.36,-4.26,.873,1.18,.21,12)
    cyl('shade',11.36,-4.26,.451,.391,.893,8)
    block(11.36,-4.26,.49,2.34,2.34,.98)
    for s in (-1,1):
        solid('trim',11.36+2.09*s,-4.26,.36,.74,2.63,.72)
        box('saffron',11.36+2.09*s,-4.26,.769,.69,2.48,.129)
    for i in range(7):ball('citron',11.36+.29*cos(i),-4.26+.29*sin(i),1.12,.154,.154,.161,6,3)

def hoop(x,y,z,r,w,t,m,tilt=0,angle=0,n=64):
    # Rectangular section in an arbitrary orbital plane.
    centre=Vector((x,y,z))
    u=Vector((cos(angle),sin(angle),0))
    v=Vector((-sin(angle)*cos(tilt),cos(angle)*cos(tilt),sin(tilt)))
    axis=u.cross(v)
    vertices=[]
    faces=[]
    for i in range(n):
        rad=u*cos(i*tau/n)+v*sin(i*tau/n)
        for dr,dt in ((-1,-1),(1,-1),(1,1),(-1,1)):
            vertices.append(tuple(centre+rad*(r+dr*w/2)+axis*(dt*t/2)))
        for j in range(4):
            k=(j+1)%4
            faces.append((i*4+j,i*4+k,((i+1)%n)*4+k,((i+1)%n)*4+j))
    poly(m,vertices,faces)

def atlas():
    # Inlaid polar scale with enamel cabochons, cartouches and north points.
    for i in range(24):
        a=i*tau/24
        def P(r,t,z=.036):
            return (r*cos(a)-t*sin(a),r*sin(a)+t*cos(a),z)
        face('brass',[P(r,s) for r,s in [(7.45,0),(8.27,-.219),(8.81,0),(8.27,.219)]])
        face('navy',[P(r,s,.038) for r,s in [(7.61,0),(8.27,-.156),(8.74,0),(8.27,.156)]])
        star(*P(8.27,0,.04),.138,'gold',4)
        for j in range(3):
            p=P(9.77+.11*j,0,.034)
            star(*p,.075-.014*j,'gold',4)
    prng=random.Random(7109)
    for i in range(200):
        a=prng.uniform(0,tau)
        r=prng.uniform(2,9.15)
        q=prng.uniform(.021,.084)
        x,y=r*cos(a),r*sin(a)
        face('frostpane' if i%5==0 else 'gold',[(x+u*q,y+v*q,.042)
             for u,v in ((-1,0),(0,-1),(1,0),(0,1))])

def ecliptic():
    # Graduated ecliptic. Place the engravings on its outward, curved face.
    a,t=.04,-.68
    u=Vector((cos(a),sin(a),0))
    v=Vector((-sin(a)*cos(t),cos(a)*cos(t),sin(t)))
    axis=u.cross(v)
    def P(i,dr,b):
        p=(u*cos(i*tau/144)+v*sin(i*tau/144))*(4.503+dr)
        return tuple(Vector((0,0,8.21))+p+axis*b)
    for i in range(144):
        h=.106 if i%6==0 else .052
        w=.176 if i%6==0 else .077
        face('gold',[P(i+q,0,b) for q,b in ((-w,-h),(w,-h),(w,h),(-w,h))])
        if i%12==0:
            x,y,z=P(i,.017,0)
            ball('frostpane',x,y,z,.073,.073,.073,6,3)
    for k in range(32):
        t=tau*k/32
        r=1.197
        a=.48*sin(t*3)
        x,y,z=r*cos(t)*cos(a),r*sin(t)*cos(a),8.21+r*sin(a)
        ball('gold',x,y,z,.047,.047,.047,5,3)
    for z in (4.13,6.74,9.78,12.76):
        cyl('gold',0,0,z,.129,.117,10)
        ball('brass',0,0,z+.14,.158,.158,.173,8,4)

def spandrel(x,y,h):
    # Bell-shaped pinnacles and inset stone tracery on each gothic arch.
    for s in (-1,1):
        for j in range(7):
            a,b=.18*j,.18*(j+1)
            def P(t):
                return (x+s*(1.86-1.86*math.sin(t)),y-.201,h+.086+1.574*(1-math.cos(t)))
            rod('brass',P(a),P(b),.043,5)
        trefoil(x+s*1.86,y,h+.149,.147)
    for k in range(4):
        a=k*pi/2
        face('moonpane',[(x+.18*cos(a)+.169*cos(a+t*pi/4),y-.218,
                          h+1.786+.18*sin(a)+.169*sin(a+t*pi/4)) for t in range(-3,4)])
    hoop(x,y-.218,h+1.786,.381,.058,.062,'gold',pi/2,n=16)

def chart():
    item('Lapis tesserae')
    for c in ('142952','1b2d57','142849','1b3255'):palette['silkstone_'+c]=c
    for i in range(-15,15):
        for j in range(-12,12):
            x=(i+.5)*1.224
            y=(j+.5)*1.203
            tile(rng.choice(('silkstone_142952','silkstone_1b2d57','silkstone_142849','silkstone_1b3255')),x,y,.021,1.219,1.198)
    item('Celestial floor atlas')
    # Leave the central lift disc legible through the star chart.
    # Flush gold leaf. Only the upward-facing inlay is visible.
    for r in (1.85,2.32,3.23,4.18,5.55,7.23,7.39,9.49,9.62):
        for k in range(88):
            face('gold',[(v*cos(j*tau/88),v*sin(j*tau/88),.029)
                         for j,v in ((k,r+.021),(k+1,r+.021),(k+1,r-.021),(k,r-.021))])
    for i in range(32):
        t=i*tau/32
        def polar(r,a):return (r*cos(a),r*sin(a))
        line('brass',polar(1.84,t),polar(9.6,t),.019,.027)
        if i%4==0:
            face('gold',[(*polar(r,t+d),.031) for r,d in [(1.85,-.116),(6.33 if i%8==0 else 3.91,0),(1.85,.116)]])
        for k in range(7):
            a=t+k*tau/224
            line('gold',polar(9.56,a),polar(9.34 if k else 9.19,a),.049,.03)
    for i in range(13):
        a=i*tau/13
        points=[polar(rng.uniform(5.59,9.3),a+.062*j) for j in range(7)]
        for p,q in zip(points,points[1:]):line('gold',p,q,.031,.032)
        for p in points:star(*p,.034,rng.uniform(.092,.244),'gold',4)
    atlas()
    item('Suspended armillary')
    ecliptic()
    for i,(r,t,a) in enumerate([(4.77,.26,.41),(4.41,-.68,.04),(3.96,1.44,.58),(3.71,1.61,2.21),(3.15,.08,1.92),(2.34,.84,.24),(1.72,1.56,1.09)]):
        hoop(0,0,8.21,r,.157 if i==1 else .082,.29 if i==1 else .098,'brass' if i in (1,3) else 'gold',t,a)
        k=.67+i*.92
        v=r*sin(k)*cos(t)
        u=r*cos(k)
        ball('gold',u*cos(a)-v*sin(a),u*sin(a)+v*cos(a),8.21+r*sin(k)*sin(t),.237,.237,.237,8,4)
    ball('navy',0,0,8.21,1.18,1.18,1.18,24,12)
    for i in range(5):hoop(0,0,8.21,1.201,.037,.042,'gold',pi/2,i*pi/5,n=36)
    for i in range(-2,3):hoop(0,0,8.21+i*.383,math.sqrt(1.204**2-(.383*i)**2),.04,.04,'brass',n=36)
    rod('gold',(0,0,4.13),(0,0,13.81),.059)
    for s in (-1,1):
        for t in (-1,1):
            if t>0:post(s*7.33,t*7.33,8.44,.41)
            else:post(s*7.33,t*7.33,8.44,.25,False)
            rod('brass',(s*3.23,t*3.23,8.21),(s*3.73,t*3.73,11.082),.031)
            beam('stone',(s*7.33,t*7.33,8.44),(0,0,13.82),.221)
            beam('gold',(s*7.33,t*7.33,8.28),(0,0,13.66),.087)
    item('Astronomers balcony')
    for x in (-5.68,-1.92,1.92,5.68):post(x,14.4,8.76,.356)
    for x in (-3.80,0,3.80):
        arch(x,14.4,8.76,1.9,2.45)
        spandrel(x,14.4,8.76)
    solid('stone',0,14.46,.566,11.26,.30,1.13)
    for s in (-1,1):
        item('Moonlit cathedral windows '+str(s))
        solid('shade',12.06*s,14.46,5.56,12.45,.53,11.12)
        for x in (7.31,10.45,13.59,16.73):
            pane(x*s,14.16,1.19,2.84,9.46,False,True)
            post((x+1.55)*s,14.08,10.67,.298)
            for v in (3.45,6.33,8.41):
                ball('glass',x*s,14.00,v,.187,.064,.187,7,3)
            table(x*s,12.89,2.11,.86)
            ball('brass',x*s,12.89,1.35,.44,.44,.44,9,5)
            hoop(x*s,12.89,1.35,.539,.076,.043,'gold',pi/2,0,n=22)
        banner(s*16.88,12.26,7.91,1.64,4.16)
        candles(s*5.64,13.09,2.6)
        x=s*12.91
        item('Vaulted side chamber '+str(s))
        solid('shade',x,-6.78,2.12,10.92,.41,4.24)
        for y in (-7.08,-13.64):post(7.61*s,y,4.2,.39)
        arch(7.61*s,-10.36,4.20,3.28,2.51,True,.292)
        banner(s*7.48,-7.61,4.33,1.61,3.35)
        lamp(7.73*s,-10.33,4.65,2.13)
        rug(x,-10.48,7.66,6.11,'navy')
        for j in (-1,0,1):bookcase(x+j*3.31,-7.32,3.18)
        if s<0:
            for i,(u,v,r) in enumerate([(-12.33,-10.56,1.06),(-16.72,-8.98,.69),(-16.72,-12.23,.71)]):
                item('Crown jewels '+str(i))
                block(u,v,1.33,2*r,2*r,2.66)
                for z,h,m,t in [(.13,.26,'brass',1.21),(.67,.85,'dark',1.11),(1.12,.09,'gold',1.16),(1.22,.16,'wine',1.09),(2.83,.14,'gold',1.12)]:
                    cyl(m,u,v,z,r*t,h,8)
                for j in range(8):
                    a=j*pi/4
                    cyl('brass',u+r*cos(a),v+r*sin(a),2.04,.041,1.46,5)
                    beam('gold',(u+r*cos(a),v+r*sin(a),2.88),(u,v,3.38),.054)
                    ball('red' if j%2 else 'glass',u+r*.52*cos(a),v+r*.52*sin(a),1.69,.11,.116,.131,6,3)
                    cyl('gold',u+r*.41*cos(a),v+r*.41*sin(a),1.97,.125,.515,7,.021)
                hoop(u,v,1.51,r*.46,.124,.337,'gold',n=16)
                light('Jewel case',(u,v,2.43),51,.19)
        else:
            item('Cartography desk and parchment')
            table(x,-10.17,3.44,1.82,1.09)
            tile('linen',x,-10.17,1.102,2.12,1.37)
            for u in (-.5,.5):
                hoop(x+u,-10.17,1.119,.418,.048,.011,'blue',n=24)
                star(x+u,-10.17,1.137,.319,'brass')
            for i in range(5):
                rod('linen',(14.17,-10.33+i*.166,1.21),(14.17,-10.15+i*.166,1.21),.093)
            candles(15.64,-10.08,1.66)
            for i in range(3):cyl('oak',11.11+i*1.55,-11.88,.37,.34,.74,7)

if level in (12,14,15):
    shell()
    {12:court,14:arcade,15:chart}[level]()

    # A flush compass set into the carpet, above the existing collision pad.
    item('Gold compass and lift inlay')
    for color,r,h in [('brass',1.44,.048),('navy',1.367,.051),('gold',1.276,.054),('navy',1.243,.057)]:
        face(color,[(r*cos(pi/8+j*pi/4),r*sin(pi/8+j*pi/4),h) for j in range(8)])
    star(0,0,.061,1.13)

# Each side of the public court opens to a raised sentry walk. At ground
# level keep the broad transverse aisle open to the outdoor wall stairs.
if level==12:
    for s in (-1,1):
        item('Outer sentry stairs '+str(s))
        x=21*s
        a=atan2(4,10)
        block(x,-7.25+.06*sin(a),2-.06*cos(a),2.68,hypot(10,4),.12,degrees(a))
        for j in range(24):
            z=(j+1)/6
            box('stone',x,-12.25+(j+.5)*10/24,z/2,2.68,10/24+.002,z)
            box('trim',x,-12.25+j*10/24,z-.033,2.68,.121,.066)
        for t in (-1,1):
            u=x+1.295*t
            block(u,-7.25,2.55,.133,hypot(10,4),1.12*cos(a),degrees(a))
            beam('gold',(u,-12.25,1.12),(u,-2.25,5.12),.132)
            for j in range(25):
                cyl('trim',u,-12.25+j*10/24,.55+j/6,.069,1.1,6)
        solid('stone',x,5.375,3.79,2.70,15.25,.42)
        for t in (-1,1):
            u=x+1.284*t
            solid('trim',u,5.375,4.54,.126,15.25,1.08)
            box('gold',u,5.375,5.11,.14,15.25,.084)
        solid('trim',x,12.94,4.54,2.7,.12,1.08)
        for y in (3.62,8.1,12.52):
            post(x,y,3.61,.36)
            banner(x,y-.4,3.52,1.18,2.4,'wine')
