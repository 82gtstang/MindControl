"""Stonework, gallery bridges, room partitions and heraldry."""
rng=random.Random(91)
def bar(m,a,b,w,d=None):
    v=Vector(b)-Vector(a)
    mid=(Vector(a)+Vector(b))/2
    box(m,*mid,v.length,w,d or w,degrees(atan2(v.y,v.x)),-degrees(atan2(v.z,math.hypot(v.x,v.y))))
def border(ps,m,r,closed=False):
    for a,b in zip(ps,ps[1:]+(ps[:1] if closed else [])):bar(m,a,b,r)
def arc(x,y,z,r,rise,m='trim',w=.12,side=False):
    for sign in (-1,1):
        p=[]
        for i in range(9):
            t=i*pi/24
            u=sign*r*(2*cos(t)-1)
            h=z+rise*sin(t)*2/sqrt(3)
            p.append((x,y+u,h) if side else (x+u,y,h))
        border(p,m,w)
def column(x,y,ground,height,r):
    cyl('stone',x,y,ground+height/2,r,height,12,r*.89)
    for a,w,h,m in [(0,1.62,.21,'shade'),(.2,1.45,.18,'trim'),(.41,1.18,.13,'trim'),(height-.5,1.15,.11,'trim'),(height-.31,1.34,.18,'stone'),(height-.10,1.58,.19,'trim')]:
        cyl(m,x,y,ground+a+h*.5,r*w,h,8)
def raven(x,y,z,k,f=1):
    def silhouette(coords):
        ps=[(x+f*k*a,y,z+k*b) for a,b in coords]
        face('gold',ps)
        face('gold',[(a,b+.002,c) for a,b,c in ps[::-1]])
    silhouette([(-.16,-.18),(-.10,.10),(-.19,.22),(-.23,.4),(-.14,.49),(.055,.46),(.3,.31),(.065,.32),(.06,.13),(.16,-.15),(.066,-.39),(.27,-.68),(0,-.60),(-.24,-.69),(-.065,-.35)])
    for s in (-1,1):
        silhouette([(s*.06,-.23),(s*.07,.13),(s*.34,.42),(s*.93,.7),(s*.84,.49),(s*.42,.23),(s*.86,.41),(s*.73,.21),(s*.42,.1),(s*.7,.16),(s*.58,.01),(s*.36,-.03),(s*.55,-.04),(s*.33,-.19)])
    ball('navy',x-.073*f*k,y-.01,z+.401*k,.024*k,.014,.024*k)
def banner(x,y,z,w,h,f):
    # Weighted cloth, pointed hem and gold piping.
    def shape(a,t,off=0):
        return (x+a*w*.5,y-.055*math.sin(3*pi*a)-off,z-h*t-(1-abs(a))*.28*w*t**5)
    rod('brass',(x-w*.61,y,z+.07),(x+w*.61,y,z+.07),.041,8)
    for a in (-1,1):ball('gold',x+w*.61*a,y,z+.07,.085,.085,.085)
    for i in range(16):
        a,b=i/8-1,(i+1)/8-1
        face('navy',[shape(a,1),shape(b,1),shape(b,0),shape(a,0)])
        for t in (.02,.956,1):
            bar('gold',shape(a,t,.023),shape(b,t,.023),.019*w)
        if i%3==0:box('blue',x+w*.5*(a+.062),y,z,w*.07,.11,.28)
    for s in (-1.,1.):
        for a in (.88,.99):bar('gold',shape(s*a,0,.032),shape(s*a,1,.032),w*.014)
        for t in (.09,.84):
            a=s*.65
            border([shape(a+du,t+dv,.072) for du,dv in [(0,-.054),(.18,0),(0,.054),(-.18,0)]],'gold',.019*w,True)
    raven(x,y-.09,z-.47*h,w*.39,f)
def sconce(x,y,z):
    cyl('iron',x,y,z-.21,.065,.51)
    cyl('brass',x,y,z,.076,.22,8,.17)
    cyl('flame',x,y,z+.27,.119,.44,7,.014)
    ball('linen',x,y,z+.17,.067,.067,.14)
    light('Amber sconce',(x,y-.11,z+.32),48)
def rearwindow(x,y,basez,w,h):
    top=basez+h-w*.79
    for dx in (-w*.5,0,w*.5):
        box('trim',x+dx,y-.04,(basez+top)*.5,.11,.14,top-basez)
    for j in (-1,1):
        xc=x+j*w*.25
        box('glass',xc,y,(basez+top)/2,w*.45,.06,top-basez)
        for i in range(6):
            z=basez+(top-basez)*(i+.5)/6
            face('sky' if i%3 else 'amber',[(xc+dx,y-.06,z+dh) for dx,dh in [(0,-.23),(.135*w,0),(0,.23),(-.135*w,0)]])
    face('sky',[(x-w*.5,y,top),(x+w*.5,y,top),(x,y,basez+h)])
    arc(x,y-.06,top,w*.5,h+basez-top)
    for s in (-1,1):arc(x+w*.25*s,y-.08,top,w*.25,w*.4,'gold',.045)
    box('trim',x,y-.04,basez,w+.23,.27,.16)
def railing(x1,y1,x2,y2,z):
    bar('trim',(x1,y1,z+.1),(x2,y2,z+.1),.19,.20)
    bar('trim',(x1,y1,z+1.04),(x2,y2,z+1.04),.22,.16)
    n=round(math.hypot(x1-x2,y1-y2)/.46)
    for i in range(n+1):
        x=x1+(x2-x1)*i/n
        y=y1+(y2-y1)*i/n
        cyl('stone',x,y,z+.52,.086,.93,6)
        if i in (0,n):
            box('trim',x,y,z+.63,.28,.28,1.26)
            cyl('gold',x,y,z+1.34,.125,.21,6,.016)
    block((x1+x2)/2,(y1+y2)/2,z+.55,abs(x1-x2)+.18,abs(y1-y2)+.18,1.1)
def stair(cx,y0,y1,w,h,n):
    run=(y1-y0)/n
    sl=math.hypot(y1-y0,h)
    for i in range(n):
        z=(i+1)*h/n
        y=y0+(i+.5)*run
        box('stone',cx,y,z/2,w,run+.001,z)
        box('trim',cx,y-.011,z-.026,w+.03,run+.025,.052)
        if i%5==0:box('shade',cx,y-run/2-.003,z-.117,w+.025,.02,.02)
    a=atan2(h,y1-y0)
    block(cx,(y0+y1)*.5+.06*sin(a),h/2-.06*cos(a),w,sl,.12,-degrees(a))
    block(cx,y1-.1,(h-.2)*.5,w,.18,h-.2)
    for side in (-1,1):
        x=cx+(w/2-.04)*side
        block(x,(y0+y1)/2,(h+1.08)/2,.15,y1-y0,h+1.08)
        bar('oak',(x,y0,1.01),(x,y1,h+1.01),.102,.14)
        bar('gold',(x,y0,1.09),(x,y1,h+1.09),.074,.044)
        bar('trim',(x,y0,.09),(x,y1,h+.09),.23,.18)
        for j in range(n//2+1):
            t=j*2/n
            y=y0+t*(y1-y0)
            bot=h*t
            if j in (0,n//2):
                box('oak',x,y,bot+.58,.22,.22,1.16)
                cyl('brass',x,y,bot+1.16,.19,.115,8)
                ball('gold',x,y,bot+1.29,.111,.111,.18)
            else:
                cyl('oak',x,y,bot+.57,.045,.92,6)
                cyl('brass',x,y,bot+.81,.072,.10,6)
group('Keep | Diamond pavement')
box('shade',0,0,-.105,26,28,.212)
for i in range(26):
    x=i-12.5
    for j in range(28):
        y=j-13.5
        z=.003
        face(rng.choice(['tile','tile','#d3c2ac','#e2d2bf','#cbbba9']),[(x+u,y+v,z) for u,v in [(-.490,-.490),(.490,-.490),(.490,.490),(-.490,.490)]])
        if i%2 and j%2:
            face('shade' if j%4==1 else 'coal',[(x-.5+u,y-.5+v,.005) for u,v in ((0,-.125),(.125,0),(0,.125),(-.125,0))])
# Lift star sits above the carpet. Collision floor is the existing keep slab.
group('Keep | Lift compass')
for m,z,r in [('gold',.037,1.032),('navy',.041,.993),('brass',.045,.896),('blue',.049,.863)]:
    cyl(m,0,0,z,r,.004,32)
for i in range(8):
    a=i*pi/4
    face('gold',[(r*cos(a+t),r*sin(a+t),.053) for r,t in [(.08,0),(.245,-.37),(.833,0),(.245,.37)]])
cyl('gold',0,0,.055,.18,.007,12)
group('Keep | High apse')
solid('stone',0,14.10,6.66,26.4,.6,13.32)
for n in range(21):
    box('shade',0,13.795,n*.626,26,.018,.023)
    for i in range(-6,7):
        box('shade',i*2.08+(n%2)*1.04,13.79,n*.626+.313,.023,.022,.61)
for z in [3.45,4.44,12.69,13.29]:
    box('trim',0,13.68,z,26.13,.53,.19)
for i in (-12.7,-7.04,-3.56,3.56,7.04,12.7):column(i,13.57,0,12.93,.269)
for s in (-1,1):
    banner(s*5.27,13.125,11.45,2.52,8.66,-s)
    rearwindow(9.6*s,13.42,5.64,2.59,5.27)
    sconce(3.32*s,13.04,2.49)
    sconce(7.21*s,12.98,6.81)
for i in range(-2,3):rearwindow(i*1.14,13.43,3.35,1.01,2.78)
group('Keep | Raven rose window')
for r,y,m in [(3.44,13.51,'trim'),(3.23,13.4,'shade'),(3.10,13.31,'gold'),(3.0,13.23,'navy'),(1.38,13.1,'gold'),(1.32,13.02,'blue')]:
    rod(m,(0,y+.11,8.65),(0,y,8.65),r,56)
for i in range(16):
    a=2*pi*i/16
    def radial(r,t,y):
        return (r*cos(a+t),y,8.65+r*sin(a+t))
    for k,m in enumerate(('sky','glass')):
        pts=[radial(2.15+(.805-.17*k)*cos(j*pi/6),(.169-k*.063)*sin(j*pi/6),13.16-k*.04) for j in range(12)]
        face(m,pts)
        if k==0:border(pts,'brass',.029,True)
    ball('amber',*radial(2.15,0,13.07),.102,.053,.102)
    bar('trim',radial(1.38,pi/16,13.1),radial(3.15,pi/16,13.1),.071)
raven(0,12.963,8.67,1.20)
group('Keep | Entrance arch')
for s in (-1,1):
    solid('stone',s*3.01,-14,2.31,2.52,.39,4.62)
    column(1.83*s,-14.21,0,3.4,.21)
    for i in range(7):
        box('oak',s*1.62,-13.89+i*.223,1.65,.15,.219,3.30)
    for h in (.31,1.49,2.93):
        box('brass',s*1.62,-13.24,h,.21,1.59,.1)
    block(s*1.62,-13.24,1.65,.21,1.59,3.3)
    banner(s*2.965,-14.33,4.31,1.12,2.62,-s)
    for i in range(3):box('trim',s*3.02,-14.08,4.6-i*.36,2.58,.52,.11)
    for z,m,r in ((.53,'stone',.42),(1.03,'brass',.475)):
        cyl(m,s*2.74,-14.92,z,r,1 if z<1 else .18,8)
    cyl('iron',s*2.74,-14.92,1.28,.217,.38,10,.425)
    for v in (-.19,0,.19):
        cyl('flame',s*2.74+v,-14.92,1.66,.156,.76-abs(v),7,.006)
    block(s*2.74,-14.92,.72,.89,.89,1.44)
    light('Gate flame',(s*2.74,-14.92,1.98),117)
arc(0,-14,3.19,1.83,1.85,'stone',.49)
arc(0,-14.28,3.19,1.81,1.85,'trim',.15)
arc(0,-14.32,3.19,1.69,1.64,'brass',.047)
for s in (-1,1):
    tag='West' if s<0 else 'East'
    group('Keep | '+tag+' rooms')
    solid('stone',8.62*s,-14,.83,8.75,.32,1.66)
    box('trim',8.62*s,-14,1.73,8.92,.48,.14)
    solid('stone',8.62*s,-7,1.69,8.75,.34,3.38)
    box('trim',8.62*s,-7,3.41,8.95,.43,.14)
    for ya,yb in [(-14,-11.35),(-9.05,-7)]:
        solid('stone',4.21*s,(ya+yb)/2,1.66,.34,yb-ya,3.32)
        box('trim',4.21*s,(ya+yb)/2,3.38,.5,yb-ya,.12)
    arc(4.21*s,-10.2,2.16,1.15,1.27,'trim',.31,True)
    for y in (-11.35,-9.05):column(4.21*s,y,0,2.28,.17)
    sconce(4.5*s,-8.22,2.23)
    for i in range(7):
        x=s*(4.75+i*1.24)
        for dx in (-.44,.44):
            box('trim',x+dx,-14.19,.69,.12,.14,1.2)
        arc(x,-14.19,1.13,.44,.38,'trim',.10)
    group('Keep | '+tag+' curtain wall')
    for ya,yb,h in [(-14,-7,3.91),(-7,-2,4.75),(-2,2.6,6.7),(2.6,7.18,8.82),(10.22,14,10.58)]:
        solid('stone',13.04*s,(ya+yb)/2,h/2,.48,yb-ya,h)
        box('trim',13.04*s,(ya+yb)/2,h,.64,yb-ya,.19)
        for i in range(1,int(h/.68)):
            box('shade',12.793*s,(ya+yb)/2,i*.68,.021,yb-ya,.017)
    for i,y in enumerate((-6.92,-2.01,2.65,7.08,10.34)):
        h=[4.89,6.8,8.91,10.04,10.46][i]
        column(12.71*s,y,0,h,.27)
        sconce(12.3*s,y,h-2.18)
    solid('stone',s*13.04,8.7,2.23,.48,3.04,4.46)
    arc(13.04*s,8.7,7.43,1.6,1.77,'trim',.46,True)
    group('Gallery | '+tag+' vaulted study')
    solid('stone',10.05*s,10.37,4.38,5.94,7.26,.44)
    for x in (7.34,9.09,12.40):
        column(x*s,6.99,0,4.14,.237)
        block(x*s,6.99,2.07,.48,.48,4.14)
    for y in (10.19,13.42):
        column(s*7.34,y,0,4.19,.27)
        block(7.34*s,y,2.10,.56,.56,4.2)
    for y in (8.59,11.81):
        arc(s*7.34,y,2.49,1.60,1.58,'trim',.32,True)
    arc(8.21*s,6.99,2.75,.88,1.29,'trim',.28)
    railing(7.23*s,6.91,7.23*s,13.70,4.60)
    railing(7.23*s,6.91,9.12*s,6.91,4.60)
    railing(12.18*s,6.91,12.78*s,6.91,4.60)
    for y in (7.18,10.21):
        sconce(s*7.015,y,2.32)
    group('Stairs | '+tag+' grand flight')
    stair(10.65*s,-4.76,6.74,3.11,4.60,28)
    # The bridges return to the outer roof promenades via their own flights.
    group('Gallery | '+tag+' sky bridge')
    solid('stone',15.83*s,8.7,4.29,5.94,3.4,.62)
    for y in (7.07,10.33):
        arc(15.83*s,y,1.35,2.65,2.53,'trim',.54)
    for x in (13.22,18.45):
        solid('stone',x*s,8.7,2.01,.65,3.19,4.02)
    railing(s*13,10.28,s*18.75,10.28,4.6)
    railing(s*18.73,10.28,s*18.73,7.01,4.6)
    railing(s*13,7.09,s*15.73,7.09,4.6)
    stair(17.21*s,-4.5,7.,2.98,4.6,28)
    rod('gold',(18.32*s,9.89,5.37),(18.32*s,9.89,8.4),.048)
    face('blue',[(18.32*s,9.89,8.4),(19.83*s,9.89,8.3),(19.41*s,9.89,7.89),(19.83*s,9.89,7.53),(18.32*s,9.89,7.57)])
for s in (-1,1):
    light('Throne brazier',(s*3.023,10,2.32),163)
    for y in (-2.63,2.23):light('Candlelight',(s*4.05,y,1.94),57,.22)
    light('Gallery lamps',(s*9.5,10.82,6.24),70)
light('Kitchen hearth',(11.35,-9.5,1.19),64,.43)
# The arcades frame the two flights and give the hall its narrow side aisles.
for sign in (-1,1):
    x=7.57*sign
    group('Keep | '+('Eastern' if sign>0 else 'Western')+' blind arcade')
    for i in range(4):
        y=-3.98+i*3.65
        column(x,y,0,3.12,.29)
        block(x,y,1.57,.78,.78,3.14)
        if i!=3:
            arc(x,y+1.825,2.98,1.83,1.58,'stone',.36,True)
            arc(x-.19*sign,y+1.825,2.93,1.83,1.59,'trim',.105,True)
            box('trim',x,y+1.825,4.69,.53,3.66,.17)
            box('stone',x,y+1.825,4.84,.61,3.66,.13)
        if i<3:
            banner(x,y-.53,4.57,.904,2.39,sign)
            sconce(x-sign*.421,y,2.24)
    for y,h in [(-1.02,3.25),(3.16,5.34)]:
        for j in range(3):
            box('trim',12.76*sign,y+(j-1)*.74,h,.16,.09,1.46)
        arc(12.77*sign,y,h+.71,.74,1.04,'trim',.137,True)
    for x in (5.21,8.89,12.67):
        box('trim',sign*x,-14.13,.951,.398,.387,1.9)
        box('stone',sign*x,-14.13,1.93,.503,.46,.131)
