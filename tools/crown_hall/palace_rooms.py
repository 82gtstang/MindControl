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

def pane(x,y,z,w,h,side=False,azure=False):
    # Twin leaded lights and a sapphire lancet above the centre mullion.
    def P(u,v,d=0):return (x+d,y+u,z+v) if side else (x+u,y+d,z+v)
    shoulder=h-w*.67
    edge=[(-w/2,0),(w/2,0),(w/2,shoulder),(.38*w,h-.28*w),(0,h),(-.38*w,h-.28*w),(-w/2,shoulder)]
    face('navy' if azure else 'glass',[P(u,v) for u,v in edge])
    for a,b in zip(edge,edge[1:]+edge[:1]):beam('trim',P(*a),P(*b),.145)
    beam('trim',P(0,0),P(0,h-.51*w),.105)
    for s in (-1,1):
        for t in (-1,1):beam('brass',P(s*.25*w,shoulder+.23*w),P((s+t)*.25*w,shoulder-.16*w),.061)
        for i in range(6):
            v=shoulder*(i+.5)/6
            face(('blue' if i%2 else 'sky') if azure else ('linen' if i%2 else 'white'),
                 [P(s*w*.25+u,v+k,-.022) for u,k in [(-.209*w,0),(0,-shoulder/12),(.209*w,0),(0,shoulder/12)]])
    beam('trim',P(-w*.60,0),P(w*.60,0),.27)

def banner(x,y,z,w,h,m='navy',s=1):
    pts=[(x+a*w,y,z+b*h) for a,b in [(-.5,0),(-.5,-.78),(0,-1),(.5,-.78),(.5,0)]]
    face(m,pts)
    for a,b in zip(pts,pts[1:]+pts[:1]):beam('gold',a,b,.047)
    rod('brass',(x-.61*w,y,z),(x+.61*w,y,z),.057)
    # The raven's tail, breast and beak are cut from a single appliqué.
    face('black' if m=='red' else 'gold',[(x+s*a*w,y-.03,z-h*.424+b*w) for a,b in
         [(-.37,-.39),(-.21,-.085),(-.128,.15),(.08,.27),(.145,.37),(.255,.38),(.36,.27),(.26,.265),(.23,.04),(.085,-.15),(.075,-.224),(.156,-.255),(-.02,-.257),(-.04,-.15)]])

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

def court():
    item('Black and ivory pavement')
    for i in range(-6,7):
        for j in range(-10,8):
            for a in (0,.5):
                x,y=1.23*(i+a),1.23*(j+a)
                if abs(x)>7.41:continue
                face('coal' if a else 'marble',[(x+dx,y+dy,.021) for dx,dy in ((-.608,0),(0,-.608),(.608,0),(0,.608))])
    rug(0,-3.23,3.38,22.1,'red')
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
        banner(s*5.25,9.42,9.15,1.63,5.76,'red',s)
        for x in (8.53,17.61):
            post(s*x,9.99,7.12,.389)
        for z in (1.26,2.11,3.76,5.22):box('trim',s*5.27,10.122,z,.99,.13,.087)
    arch(0,10.01,7.38,4.47,4.51,w=.36)
    item('Sunburst rose in ruby and amber glass')
    def P(r,t,y=9.891):return (r*cos(t),y,7.91+r*sin(t))
    for j in range(24):
        a=tau*j/24
        for k,m in enumerate(('amber','#fc732f','red','#db3815')):
            r0,r1=(.14,.88,1.73,2.46,3.06)[k:k+2]
            face(m,[P(r,a+t*tau/24) for r,t in [(r0,.06),(r1,.06),(r1,.94),(r0,.94)]])
        beam('dark',P(.17,a),P(3.10,a),.069)
        for rad,m,w in ((3.13,'trim',.19),(2.99,'brass',.068),(1.72,'dark',.042)):
            beam(m,P(rad,a),P(rad,a+tau/24),w)
        beam('dark',P(2.51,a),P(2.96,a+pi/24),.053)
        beam('dark',P(2.96,a+pi/24),P(2.51,a+tau/24),.053)
    ball('amber',0,9.91,7.91,.40,.16,.40,12,5)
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
        for k in range(11):
            x=s*(1.96+.061*k)
            beam('red' if k%2==0 else 'wine',(x,8.78+.06*sin(2*k),.76),(x*.91,8.81,5.11),.175)
        for i in range(12):
            a=i/12
            beam('red',(s*a*2.48,8.61,5.61-.72*sin(a*pi)),(s*(a+1/12)*2.48,8.61,5.61-.72*sin((a+1/12)*pi)),.36,.51)
            cyl('gold',s*a*2.48,8.53,5.27-.72*sin(a*pi),.037,.268,5)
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
    banner(0,8.63,3.35,.87,1.49,'red')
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
                    tile('linen',-x,y,.875,.60,.365)
                    cyl('iron',-x+.61,y,.949,.079,.145,6)
                    rod('linen',(-x+.61,y,.95),(-x+.78,y+.03,1.32),.019,4)
                    box('oak',-x,y-.71,.329,.63,.55,.58)
                else:
                    box('oak',x,y,.435,2.79,.61,.16)
                    box('dark',x,y-.26,.668,2.8,.11,.76)
                    for t in (-1,1):box('wood',x+1.28*t,y,.447,.149,.711,.894)
                    block(x,y,.494,2.8,.64,.987)
        for x in (11.4,15.17):
            item('Wing shelves '+str(x*s))
            bookcase(x*s,13.921)

def candles(x,y,h):
    cyl('brass',x,y,.5*h,.085,h,7)
    cyl('brass',x,y,.123,.364,.236,8,.11)
    block(x,y,h/2,.44,.44,h)
    for i in (-1,0,1):
        u=x+.27*i
        rod('gold',(x,y,h-.34),(u,y,h-.18*abs(i)),.039,5)
        cyl('linen',u,y,h+.13-.18*abs(i),.048,.29,6)
        cyl('flame',u,y,h+.37-.18*abs(i),.051,.19,5,.006)
    light(title+' candelabra',(x,y,h+.43),110)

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
        ball('amber',x+.958*cos(t),y+.958*sin(t),2+.19*sin(3*t),.124,.124,.15,5,3)
    ball('green',x,y,2.44,.68,.68,.61,7,3)

def stall(x,y,kind):
    item(kind+' stall '+str(x))
    width=2.74
    # A barrel-vaulted shop with a deep lapis and brass fascia.
    for i in range(16):
        def p(j,z,d):return (x+width*cos(j*pi/16),y+d,3.32+z*sin(j*pi/16))
        for m,z1,z2,v in [('blue',1.96,2.69,-.035),('gold',2.69,2.75,-.035),('gold',1.91,1.96,-.036)]:
            face(m,[p(j,z,v) for j,z in ((i,z1),(i+1,z1),(i+1,z2),(i,z2))])
        face('stone' if i%2 else 'tile',[p(j,2.76,v) for j,v in [(i,0),(i,4.39),(i+1,4.39),(i+1,0)]])
        beam('brass',p(i,2.34,-.086),p(i+.5,2.51,-.086),.049)
        beam('brass',p(i+.5,2.51,-.086),p(i+1,2.34,-.086),.049)
    for s in (-1,1):
        solid('dark',x+s*2.68,y+2.24,1.74,.131,4.29,3.48)
        for j in range(5):
            beam('wine' if j%2 else 'red',(x+s*(2.12+j*.093),y+.66,.18),(x+s*(.63+j*.34),y+.66,4.73),.143)
        beam('gold',(x+s*.21,y+.51,4.82),(x+s*2.18,y+.51,3.53),.142)
    solid('oak',x,y+4.41,2.56,5.48,.22,5.12)
    post(x-2.74,y,3.51,.287)
    lamp(x,y+.11,3.72,2.36)
    rug(x,y+2.31,4.82,3.87,'wine')
    table(x,y+1.33,3.79,1.12,1.03)
    box('wine',x,y+.769,.71,3.61,.029,.63)
    for i in (-1,0,1):
        box('gold',x+i*1.21,y+.74,.719,.28,.043,.28,0,45)
    for j in range(3):box('wood',x,y+3.89,.87+j*.825,4.95,.668,.11)
    for j in range(4):
        for i in range(5):
            a=x+(i-2)*(.656 if j==0 else .94)
            b=y+(1.29 if j==0 else 3.81)
            z=1.035 if not j else .925+(j-1)*.825
            m=rng.choice(['red','green','blue','amber','#5e358c','sky','wine'])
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
            if i%2==0:star(*a,.029,.348,'gold',4)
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
        box('amber',11.36+2.09*s,-4.26,.769,.69,2.48,.129)
    for i in range(7):ball('amber',11.36+.29*cos(i),-4.26+.29*sin(i),1.12,.154,.154,.161,6,3)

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

def chart():
    item('Lapis tesserae')
    for i in range(-15,15):
        for j in range(-12,12):
            x=(i+.5)*1.224
            y=(j+.5)*1.203
            tile(rng.choice(('#142952','#1b2d57','#142849','#1b3255')),x,y,.021,1.219,1.198)
    item('Celestial floor atlas')
    # Leave the central lift disc legible through the star chart.
    for r in (1.85,2.32,3.23,4.18,5.55,7.23,7.39,9.49,9.62):
        hoop(0,0,.029,r,.039,.005,'gold',n=88)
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
    item('Suspended armillary')
    for i,(r,t,a) in enumerate([(4.77,.26,.41),(4.41,-.68,.04),(3.96,1.44,.58),(3.71,1.61,2.21),(3.15,.08,1.92),(2.34,.84,.24),(1.72,1.56,1.09)]):
        hoop(0,0,8.21,r,.157 if i==1 else .082,.29 if i==1 else .098,'brass' if i in (1,3) else 'gold',t,a)
        k=.67+i*.92
        v=r*sin(k)*cos(t)
        u=r*cos(k)
        ball('gold',u*cos(a)-v*sin(a),u*sin(a)+v*cos(a),8.21+r*sin(k)*sin(t),.237,.237,.237,8,4)
    ball('navy',0,0,8.21,1.18,1.18,1.18,24,12)
    for i in range(5):hoop(0,0,8.21,1.201,.037,.042,'gold',pi/2,i*pi/5)
    for i in range(-2,3):hoop(0,0,8.21+i*.383,math.sqrt(1.204**2-(.383*i)**2),.04,.04,'brass')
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
    for x in (-3.80,0,3.80):arch(x,14.4,8.76,1.9,2.45)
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
