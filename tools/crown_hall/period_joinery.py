"""Late medieval metalwork, tracery and embroidery, authored in metres.

Each fitting is attached in the local space of the member that carries it.
Relief is real geometry, including the open centres of the punched straps.
"""
from mathutils import Vector
from math import pi, tau, sin, cos, sqrt, ceil

class Relief:
    """A panel and its local tangent frame. Positive depth faces the viewer."""
    def __init__(self,craft,at):
        self.craft=craft
        self.at=at
        self.n=(Vector(at(0,0,1))-Vector(at(0,0,0))).normalized()

    def path(self,m,xy,r,z=0,loop=False):
        # Three vertices across each section give a raised centre and
        # independently lit left and right bevels along a curved line.
        n=len(xy)
        vs=[];fs=[]
        for i,(x,y) in enumerate(xy):
            a,b=xy[(i-1)%n if loop else max(0,i-1)]
            c,d=xy[(i+1)%n if loop else min(n-1,i+1)]
            k=r/max(.00001,sqrt((c-a)**2+(d-b)**2))
            u,v=(b-d)*k,(c-a)*k
            vs.extend((self.at(x-u,y-v,z),self.at(x,y,z+r*.91),self.at(x+u,y+v,z)))
            if i<n-1 or loop:
                j=i*3;t=(j+3)%(n*3)
                fs.extend(((j,t,t+1,j+1),(j+1,t+1,t+2,j+2)))
        self.craft.patch(vs,fs,m,False)

    def plate(self,m,xy,z,h):
        if sum(x*xy[(j+1)%len(xy)][1]-y*xy[(j+1)%len(xy)][0] for j,(x,y) in enumerate(xy))<0:
            xy=xy[::-1]
        self.craft.rings([[self.at(x,y,t) for x,y in xy] for t in (z,z+h)],m,smooth=False)

    def stud(self,m,x,y,r,d=0,n=7):
        foot=Vector(self.at(x,y,d-.002))
        self.craft.rod(m,foot,foot+self.n*(.003+r*.53),r,n,.56*r)

    def foil(self,m,x,y,r,breadth,z=0,leaves=4):
        xy=[]
        for j in range(leaves*8):
            a=tau*j/(leaves*8)+pi*.5
            q=r*(.514+.486*abs(cos((a-pi*.5)*leaves*.5)))
            xy.append((x+cos(a)*q,y+sin(a)*q))
        self.path(m,xy,breadth,z,True)

    def rosette(self,x,y,r,z=0):
        # A six-petal repoussé boss. The curled tips stand proud of the backing.
        for j in range(6):
            a=j*pi/3
            def pt(t,w,h):
                return self.at(x+r*(t*cos(a)-w*sin(a)),y+r*(t*sin(a)+w*cos(a)),z+r*h)
            self.craft.patch([pt(.08,0,.07),pt(.63,-.25,.035),pt(.96,0,.121),pt(.63,.25,.035),pt(.58,0,.207)],
                [(0,1,4),(1,2,4),(2,3,4),(3,0,4)],'brass',False)
        self.stud('gold',x,y,.172*r,z+r*.12,8)

    def fence(self,x,y,w,h,m='brass',z=0):
        a=w*.5;b=h*.5
        self.path(m,[(x-a,y-b),(x+a,y-b),(x+a,y+b),(x-a,y+b)],min(.0084,h*.036,w*.036),z,True)

    def lozenges(self,x,y,w,h,n,m='brass',z=0):
        step=w/n
        radius=min(step*.39,h*.438)
        for j in range(n):
            u=x+(j+.5)*step-w/2
            self.path(m,[(u-step*.49,y),(u,y+radius),(u+step*.49,y),(u,y-radius)],.068*radius,z,True)
            self.stud('gold' if m=='brass' else 'brass',u,y,.213*radius,z)
        for side in (-1,1):
            a=y+side*h*.482
            self.path(m,[(x-w*.5,a),(x+w*.5,a)],min(h*.055,.0071),z)

    def tracery(self,x,y,w,h,z=0):
        # Paired lancets meeting under a single pointed canopy.
        base=y-h*.46;spring=y+h*.142
        trim=min(.013,w*.032,h*.016)
        def pointed(u,rad,high,apex,m,r):
            path=[(u-rad,base)]
            for i in range(8):
                t=i/7
                path.append((u-rad*(1-t*t),high+(apex-high)*(1.4*t-.4*t*t)))
            for i in range(6,-1,-1):
                t=i/7
                path.append((u+rad*(1-t*t),high+(apex-high)*(1.4*t-.4*t*t)))
            path.append((u+rad,base))
            self.path(m,path,r,z,False)
        self.fence(x,y,w*.96,h*.993,'woodLine',z)
        pointed(x,w*.426,spring,y+.463*h,'brass',trim)
        for side in (-1,1):
            u=x+w*side*.196
            pointed(u,w*.168,y-.085*h,spring+.008*h,'wood',trim*.925)
            self.foil('brass',u,y-.115*h,min(.11*w,.105*h),trim*.375,z,3)
            self.path('wood',[(u,base),(u,y-.215*h)],trim*.8,z)
        self.foil('gold',x,y+.232*h,min(.163*w,.144*h),trim*.693,z,4)
        self.path('brass',[(x-w*.457,base),(x+w*.457,base)],trim,z)

    def strap(self,x,y,l,direction,sd=.0,metal='iron'):
        # Forged hinge leaf with two divided, recurved arms and a pierced tip.
        s=direction
        def pt(u,v):return (x+l*s*u,y+l*v)
        self.plate(metal,[pt(u,v) for u,v in ((0,-.084),(.164,-.084),(.215,-.052),(.72,-.026),
                    (.818,-.061),(1.,0),(.818,.061),(.72,.026),(.215,.052),(.164,.084),(0,.084))],sd-.001,l*.019)
        a=Vector(self.at(x,y-l*.109,sd+l*.021))
        self.craft.rod('iron',a,Vector(self.at(x,y+l*.109,sd+l*.021)),l*.029,10)
        for side in (-1,1):
            # A tapered return spring follows a half turn at the root.
            line=[pt(.52,0),pt(.462,side*.062),pt(.387,side*.151)]
            for j in range(12):
                t=j/11;a=.31*pi+t*pi*1.73
                r=.155-.112*t
                line.append(pt(.292+r*cos(a),side*(.057+r*sin(a))))
            self.path(metal,line,l*.031,sd+.0009)
            self.path('brass',line,l*.0078,sd+l*.028)
            self.stud('brass',*line[-1],l*.022,sd+l*.008)
        self.path('brass',[pt(.07,0),pt(.791,0)],.009*l,sd+l*.02)
        for u in (.105,.277,.609):
            self.stud('brass',*pt(u,0),l*.024,sd+l*.019,7)
        self.stud('brass',*pt(.829,0),l*.036,sd+l*.019,8)
        self.stud('coal',*pt(.829,0),l*.021,sd+l*.039,8)

    def knocker(self,x,y,r):
        self.foil('iron',x,y,r*1.15,r*.097,0)
        self.stud('iron',x,y,r*.637,0,10)
        self.rosette(x,y,r*.56,r*.32)
        def point(a):
            return Vector(self.at(x+r*cos(a),y+r*(sin(a)-1.),r*.38+r*.122*(1.-sin(a))))
        for j in range(20):
            self.craft.rod('brass',point(j*tau/20),point((j+1)*tau/20),r*.116,6)
        self.stud('iron',x,y-2*r,.304*r)

    def lock(self,x,y,w,h):
        points=[(x+u*w,y+v*h) for u,v in ((-.5,0),(-.305,-.16),(-.224,-.35),(0,-.52),(.224,-.35),(.305,-.16),
                  (.5,0),(.305,.19),(.293,.43),(-.293,.43),(-.305,.19))]
        self.plate('iron',points,0,.011)
        self.path('brass',points,min(.006,w*.041),.011,True)
        for s in (-1,1):self.stud('brass',x+s*.305*w,y,.063*w,.012)
        self.stud('brass',x,y,.176*w,.011,12)
        self.stud('black',x,y,.084*w,.013+w*.089,9)
        self.plate('black',[(x-.021*w,y),(x+.021*w,y),(x+.071*w,y-.16*h),(x-.071*w,y-.16*h)],.013+.086*w,.004)

def panel(craft,m,at,X,Y,Z):
    """Attach carvings to the timber, in the member's own orientation."""
    name=craft.name
    code=craft.num
    face=Relief(craft,lambda x,y,d:at(x,-Y-d,y))
    wood=m in ('wood','dark','oak','walnut','chestnut','ebony','woodLine')
    if not craft.item:
        if not wood or 'choir stall' not in name or Z<.523 or X>.174:return
        side=Relief(craft,lambda x,y,d:at(X+d,x,y))
        if Y>.47:
            side.tracery(0,0,Y*1.81,Z*1.83)
        return

    if code in ('03-28','05-23','05-24','08-08','11-20','11-21','12-20') and (
             min(X,Y)>.49 and Z<.017 and m in ('navy','wine','garnet','wheat')):
        # Layered floorcloths use the topmost (smaller) field.
        if code in ('08-08','11-20','11-21') and 2*X>{'08-08':2.71,'11-20':3.53,'11-21':3.95}[code]:return
        field=Relief(craft,lambda x,y,d:at(x,y,Z+.0018+d))
        r=min(X,Y)*.467
        border='d3ad70' if m!='wheat' else '704133'
        field.fence(0,0,X*1.599,Y*1.599,border)
        for i in range(3):
            field.foil(border if i%2==0 else '8d5b32',0,0,r*(1.-.115*i),.0112*r,0,8 if code!='11-20' else 6)
        for k in range(8):
            a=k*pi/4
            field.foil(border,r*.365*cos(a),r*.365*sin(a),r*.117,r*.011,0,4)
        field.foil(border,0,0,r*.188,r*.018,0,4)
        for s in (-1,1):
            for q in (-1,1):
                field.foil(border,X*s*.603,Y*q*.603,r*.249,.011*r,0,4)
            # Individually cut wool fringe hanging from the short ends.
            for j in range(47):
                t=X*(j-23)/24
                h=.039*(1+.235*sin(j*11.13))
                field.path(border,[(t,s*(Y-.011)),(t+.002,s*(Y+h*.51)),(t+.007*sin(j),s*(Y+h))],.0062,-.002)
        return
    if (code in ('02-12','04-15','05-03','05-15','16-12','01-08') and
            X>.28 and Y>.18 and Z>.163 and m in ('oak','wood')):
        # Pinned iron leaves, a fitted escutcheon and end handles.
        length=min(X*.584,Z*1.11)
        for s in (-1,1):
            face.strap(s*X*.72,-Z*.21,length,-s,.002)
            face.foil('brass',s*X*.44,Z*.433,Z*.176,Z*.026,0,4)
            face.foil('brass',s*X*.466,-Z*.658,Z*.154,Z*.022,0,3)
            face.fence(s*X*.43,-Z*.061,X*.512,Z*1.47,'brass',.002)
            for zz in (-.731,-.43,.14,.44,.739):
                face.stud('iron',s*X*.741,zz*Z,.029*X,.028 if code=='02-12' else .015)
            side=Relief(craft,lambda x,y,d:at(s*(X+d),s*x,y))
            side.fence(0,0,1.84*Y,1.75*Z,'iron')
            side.knocker(0,Z*.279,.393*min(Y,Z))
            for k in (-1,1):side.strap(k*Y*.854,-Z*.567,min(.857*Y,Z*.84),-k)
        face.lock(0,Z*.216,.349*X,.874*Z)
        for j in range(-1,2):
            face.path('woodLine',[(-X,.404*Z*j),(X,.404*Z*j)],.003,0)

    chair=any(s in name for s in ('chair','settee','throne','ceremonial seat','pew','stall','bench'))
    if chair and m in ('velvet','navy','garnet','red','blue','wine') and X>.152 and Z>.163 and Y<.159:
        # The central heraldic charge on a throne remains visible.
        throne='throne' in name
        if (code=='13-07' and X<.31) or Z<X*.154:return
        w,h=1.76*X,1.78*Z
        rise=.014 if not throne else .003
        face.fence(0,0,w,h,'brass',rise)
        for s in (-1,1):
            for i in range(9):
                face.stud('gold',s*w*.5,(i-4)*h*.12,min(.012,X*.035),rise+.001)
            if throne:
                for k in range(4):
                    face.foil('brass',s*X*.718,(k-1.5)*Z*.367,min(X,Z)*.098,min(X,Z)*.012,.006,3)
        if not throne:
            for i in range(max(1,round(w/(1.146*h)))):
                count=max(1,round(w/(1.146*h)))
                u=w*((i+.5)/count-.5)
                r=min(w/count,h)*.306
                face.foil('brass',u,0,r,.046*r,rise)
                face.foil('gold',u,0,r*.765,.031*r,rise)
                face.rosette(u,0,r*.448,rise+.001)
        if code=='13-07' and X>1.:
            for s in (-1,1):
                for j in range(6):
                    u=(j-2.5)*w/6
                    face.foil('brass',u,s*h*.384,.072,.006,rise,3)
        elif throne:
            face.lozenges(0,-Z*.622,1.14*X,.228*Z,5,'gold',.004)
    if chair and wood and X>.244 and Y>.181 and .033<Z<.221:
        face.lozenges(0,0,X*1.842,Z*1.49,max(3,min(14,round(1.03*X/Z))),'brass')
    if (wood and X>.22 and Y<.11 and Z>.16 and
              (code in ('05-14','02-10','16-04','12-18') or 'choir stall' in name) and m!='dark'):
        n=max(1,round(X/max(.126,Z*.593)))
        for j in range(n):
            face.tracery(X*1.88*((j+.5)/n-.5),0,1.84*X/n,1.765*Z)
    if code in ('05-01','05-02') and m=='wood' and Z>.47 and Y<.119 and X>.64:
        for j in range(-1,2):
            face.tracery(j*.629*X,0,.602*X,1.848*Z)
    if code in ('05-01','05-02') and m in ('garnet','wheat') and X>.62 and Y>.59 and .01<Z<.06:
        cloth=Relief(craft,lambda x,y,d:at(x,y,Z+d))
        cloth.fence(0,0,X*1.777,Y*1.772,'brass',.002)
        for s in (-1,1):
            for k in (-1,1):
                cloth.rosette(s*X*.72,k*Y*.718,.093*X,.004)
            for k in range(-3,4):
                cloth.foil('brass',s*X*.847,k*Y*.214,.057*X,.004,.003,3)
        if Z<.038:
            for k in range(-2,3):
                cloth.foil('gold',X*k*.24,0,X*.09,.004,.004)
        if Z>.038:
            for i in range(4):
                cloth.foil('brass',0,0,X*(.489-.055*i),.005,.004,8)
            for k in range(6):
                a=tau*k/6
                cloth.rosette(X*.249*cos(a),X*.249*sin(a),X*.057,.006)
    if code=='13-01' and m=='ebony' and X>.77 and Y>.151 and Z>.057:
        face.lozenges(0,0,1.89*X,1.45*Z,21,'brass')
    if not wood:return
    table=any(t in name for t in ('table','desk','bench','console','lectern','dresser'))
    if table and X>.308 and .029<Z<.128 and Y>.024:
        if Y>.235:
            for s in (-1,1):
                # An openwork frieze cut beneath the desk top.
                apron=Relief(craft,lambda x,y,d:at(s*x,-s*(Y-.018+d),y))
                n=max(3,min(11,round(6.4*X)))
                w=X*1.643/n
                for j in range(n):
                    u=(j-(n-1)*.5)*w
                    r=min(w*.326,.062)
                    apron.foil('wood',u,-Z-r*.711,r,.162*r,-.001,3)
                    apron.foil('brass',u,-Z-r*.711,r*.752,.064*r,.001,3)
                    apron.stud('brass',u,-.42*Z,.010)
                apron.path('oak',[(-n*w*.5,-Z-.005),(n*w*.5,-Z-.005)],.011)
            face.lozenges(0,0,1.84*X,1.42*Z,min(17,max(4,round(X/.071))),'brass')
        elif m=='dark' and Z>.045:
            face.lozenges(0,0,1.82*X,1.55*Z,max(3,min(14,round(X/.127))),'wood')
    if code=='16-07' and m=='dark' and X<.068 and Y>4.0:
        for s in (-1,1):
            apron=Relief(craft,lambda x,y,d:at(s*(X+d),s*x,y))
            apron.lozenges(0,0,Y*1.96,1.66*Z,44,'brass')

def fittings(craft):
    # Keep the moving drawbridge and secret shelving clear of fixed hardware.
    if craft.num=='01-21':
        p=Relief(craft,lambda x,y,d:(-6.598+d,-2.99+x,y))
        p.knocker(0,1.187,.116)
        for z in (.485,1.535):
            for s in (-1,1):p.strap(s*.636,z,.568,-s,.048)
    if craft.num=='07-26':
        p=Relief(craft,lambda x,y,d:(-5.052+d,-3.331+x,y))
        for z in (.412,1.594):p.strap(-.619,z,1.043,1,.039)
        p.lock(.319,1.031,.179,.293)
        p.foil('brass',0,2.048,.202,.019,0,4)
        p.rosette(0,2.048,.097)
    if craft.num=='09-19':
        p=Relief(craft,lambda x,y,d:(-1.221+x,3.527-d,y))
        for z in (.421,1.783):p.strap(-.401,z,.683,1,.039)
        p.knocker(-.035,1.262,.111)
    if craft.num=='12-01':
        # The paired reliefs flank the raven, with a lower band of gilded wheels.
        p=Relief(craft,lambda x,y,d:(x,7.774-d,y))
        for j in range(-3,4):
            p.foil('brass',.212*j,.862,.094,.012,0)
            p.rosette(.212*j,.862,.051,.004)
    if craft.num=='16-01':
        for s in (-1,1):
            p=Relief(craft,lambda x,y,d:(.52*s+x,11.119-d,y))
            p.foil('brass',0,1.242,.062,.008,.006)
            p.rosette(0,1.242,.036,.011)
