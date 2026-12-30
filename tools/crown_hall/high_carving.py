"""Belfry screens, vaulted ribs and inlaid plinths. All offsets in metres.
The high arcade starts above walking clearance. The small column relief
stays inside the existing bases. This pass has no collision of its own.
"""
def span(m,a,b,w,d=None):
    v=Vector(b)-Vector(a)
    box(m,*((Vector(a)+Vector(b))*.5),v.length,w,d or w,
        degrees(atan2(v.y,v.x)),-degrees(atan2(v.z,math.hypot(v.x,v.y))))
def gilt_disc(x,y,z,r):
    rod('brass',(x,y,z),(x,y-.052,z),r,12)
    rod('gold',(x,y-.05,z),(x,y-.077,z),r*.775,12)
    rod('lapis',(x,y-.07,z),(x,y-.087,z),r*.618,12)
    for i in range(8):
        a=i*pi/4
        face('gold',[(x+R*r*cos(a+t),y-.094,z+R*r*sin(a+t))
                     for t,R in [(-.34,.18),(0,.57),(.34,.18),(0,0)]])
def crest_column(x,y,h,k):
    for z,w,H,m,rt in [(0,.41,.18,'trim',.42),(.18,.34,.48,'shade',.259),
                       (.66,.296,.06,'gold',.309),(.72,.302,.14,'trim',.21),(.86,.21,.69,'stone',.021),
                       (1.55,.058,.084,'brass',.061),(1.634,.078,.254,'gold',.002)]:
        cyl(m,x,y,h+k*(z+H*.5),w*k,H*k,8,rt*k)

def archhead(x,y,z,r,rise,w):
    for s in (-1,1):
        def p(i):
            a=i*pi/27.
            return (x+s*r*(2*cos(a)-1),y,z+rise*sin(a)*2/sqrt(3))
        for i in range(9):span('trim' if i%3 else 'stone',p(i),p(i+1),w,w*1.25)
def clerestory():
    group('Throne Hall | Ribbed triforium')
    for s in (-1,1):
        x=s*6.04
        # Polychrome stone banding on the main apse.
        for u,r,h in [(s*4.47,.44,7.38),(s*5.99,.52,10.15)]:
            for z in (1.14,2.2,3.26,4.32,5.38,6.44,7.50,8.56):
                if z>h-.73:break
                cyl('shade',u,10.04,z,r*(1.045-.133*z/h),.026,12)
                if z==5.38:cyl('brass',u,10.04,z+.071,r*1.005,.045,12)
            crest_column(u,10.025,h,.84 if h<9 else 1.15)
        for j in range(3):
            cx=s*(7.48+2.58*j)
            # These narrow lancets fill the formerly blank upper wall.
            box('ashlarDark',cx,10.61,9.72,2.58,.36,5.50)
            x0=cx;zc=8.11
            box('joint',x0,10.389,9.32,1.91,.10,2.96)
            for p in (-1,1):
                u=x0+p*.39
                for i in range(6):
                    z=zc+(.5+i)*.371
                    box('wallwash' if i%3 else 'sunpane',u,10.314,z,.687,.042,.343)
                    for sign in (-1,1):
                        face('fireglass',[(u,10.278,z-.164),(u+sign*.212,10.278,z),(u,10.278,z+.164)])
                for k in (-1,1):
                    face('daypane',[(u,10.31,zc+2.22),(u+.35*k,10.31,zc+2.22),(u,10.31,zc+2.80)])
                archhead(u,10.26,zc+2.22,.362,.624,.063)
            for dx in (-.794,0,.794):box('trim',cx+dx,10.274,9.223,.102,.139,2.32)
            archhead(cx,10.23,zc+2.24,.85,1.268,.16)
            box('trim',cx,10.255,8.04,2.16,.315,.152)
            box('gold',cx,10.078,8.01,2.20,.034,.03)
            gilt_disc(cx,10.245,11.013,.214)
            ux=cx+s*1.26
            box('stone',ux,10.171,9.71,.26,.435,5.33)
            box('brass',ux,9.941,9.6,.058,.046,4.23)
            crest_column(ux,10.171,12.51,.73)
        for z,h,w,m in [(7.23,.28,.77,'trim'),(7.47,.17,.57,'brass'),(7.69,.22,.664,'stone'),
                        (11.99,.15,.56,'shade'),(12.21,.247,.68,'trim'),(12.37,.04,.737,'gold'),(12.485,.17,.825,'trim')]:
            box(m,9.96*s,10.34,z,7.83,w,h)
        for j in range(16):
            box('trim',s*(6.18+j*.49),10.013,12.038,.275,.275,.169)
        for j in range(12):
            # A second bead moulding follows the pointed arch above the rose.
            def profile(i,r,y):
                a=i*pi/36
                return (s*r*(2*cos(a)-1),y,7.38+r*2*sin(a)/sqrt(3))
            for r,y,t,m in [(4.91,9.91,.187,'stone'),(4.91,9.805,.04,'gold'),(4.24,9.701,.069,'brass')]:
                span(m,profile(j,r,y),profile(j+1,r,y),t)
            if j%2:gilt_disc(*profile(j,4.704,9.642),.103)
    crest_column(0,10.,12.17,.92)
    group('Throne Hall | Gilded altar risers')
    for k in range(4):
        for s in (-1,1):
            x=s*(2.49-.0725*k)
            z=.085+.17*k
            y=5.422+k*.31
            for t in (-1,1):box('brass',x,y,z+t*.05,2.061-.144*k,.019,.016)
            for j in range(7):
                u=x+s*(j-3)*(.27-.018*k)
                face('gold',[(u+a,y-.012,z+b) for a,b in [(0,-.046),(.105,0),(0,.046),(-.105,0)]])
    # Brocaded inner carpet borders and repeating woven leaf pairs.
    for s in (-1,1):
        for j in range(58):
            z=.042
            y=-14+j*.336
            x=1.393*s
            for t in (-1,1):
                face('brass',[(x+s*a,y+t*b,z) for a,b in [(0,0),(-.061,.078),(-.086,.152),(-.022,.099)]])
            face('gold',[(x+a,y+b,z+.001) for a,b in [(-.031,0),(0,-.058),(.031,0),(0,.058)]])

def crown():
    group('Keep | Star cloister and gilded blind arches')
    for s in (-1,1):
        for j in range(3):
            x=s*(7.946+1.662*j)
            archhead(x,13.174,11.62,.729,.875,.105)
            for dx in (-.743,.743):
                box('trim',x+dx,13.193,11.33,.124,.189,.637)
            gilt_disc(x,13.09,11.78,.273)
        for u in (3.56,7.04,12.7):
            crest_column(s*u,13.57,12.93,.797)
            for z in (2.,3.98,5.92,7.86,9.8,11.74):
                cyl('brass',s*u,13.57,z,.286,.08,12)
                cyl('trim',s*u,13.57,z+.088,.294,.062,12)
    for i in range(32):
        a=i*pi/16
        def bead(t,r,y):return (r*cos(t),y,8.65+r*sin(t))
        span('gold',bead(a,3.405,13.30),bead(a+pi/16,3.405,13.30),.051)
        if i%2:
            gilt_disc(*bead(a,3.26,13.246),.12)
        for sign in (-1,1):
            face('moonpane' if i%2 else 'frostpane',[bead(a,1.37,13.179),bead(a+.072*sign,1.50,13.179),bead(a,1.825,13.179)])
    for j in range(39):
        x=(j-19)*.64
        box('trim',x,13.607,13.06,.33,.465,.34)
        box('brass',x,13.364,13.04,.17,.045,.218)
if level==12:clerestory()
if level==16:crown()
