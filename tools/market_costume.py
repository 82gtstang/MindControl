"""Tailored layers for the watch, merchant and scholar on the market gait rig.
Coordinates expressed in metres, +Z up and -Y forward before the rig transform.
"""
from math import sin, cos, pi, tau, sqrt, copysign
from pathlib import Path
from collections import defaultdict

import bpy
from mathutils import Vector

BLUE,RED,GREEN,VIOLET,MAIL,STEEL,BRASS,IRON,LINEN,TAN,HIDE,FUR,ROYAL,WINE,WOOD,VIOLET_EDGE=range(16)
ATLAS = Path(__file__).resolve().parents[1]/"assets"/"market"/"Costumes.jpg"

def cloth(role):
    name='Brocade_'+role
    mat=bpy.data.materials.get(name)
    if mat:
        return mat
    image=bpy.data.images.load(str(ATLAS),check_existing=True)
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=.5
    bs.inputs['Metallic'].default_value=.09 if role in ('Guard','Ranger') else .025
    tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image=image
    mat.node_tree.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
    return mat


def ease(t):
    t=min(1.,max(0.,t))
    return t*t*(3.-2.*t)


def transition(lo,hi,at,half_width,z):
    t=ease(.5+.5*(z-at)/half_width)
    return {lo:1.-t,hi:t}


def upper(x,y,z):
    if z<.766:
        return transition('Pelvis','Spine',.716,.049,z)
    return transition('Spine','Chest',.832,.055,z)


def skirt(x,y,z):
    # The cloth follows each thigh. The central pleats share both sides.
    t=ease((.624-z)/.198)
    lr=ease(.5+4.5*x)
    return {'Pelvis':1.-t,'Thigh_L':t*lr,'Thigh_R':t*(1.-lr)}


def uv(tile,u,v):
    return ((tile%4+.045+.91*u)*.25, 1.-(tile//4+.955-.91*v)*.25)


def costume(rig,source,role):
    guard=role=='Guard'
    ranger=role=='Ranger'
    watch=guard or ranger
    scholar=role=='Magus'
    carrier=role=='Wayfarer'
    coat={'Guard':BLUE,'Ranger':GREEN,'Magus':VIOLET,'Wayfarer':RED}[role]
    border=coat+12
    combined=defaultdict(list)
    verts,faces,coords=[],[],[]
    def point(bone,x,y,z):
        idx=len(verts)
        verts.append((x,z,-y))
        links={bone:1.} if isinstance(bone,str) else bone(x,y,z)
        for joint,w in links.items():
            if w>0:
                combined[joint,w].append(idx)
        return idx

    def quad(indices,texture):
        faces.append(indices)
        coords.extend(texture)

    def loops(rings,tile,reps=1,cap=True):
        # The UV seam is on the back, or on each side seam for tunic panels.
        n=len(rings[0])
        last=len(rings)-1
        for k,(lo,hi) in enumerate(zip(rings,rings[1:])):
            m=tile if isinstance(tile,int) else tile[k]
            wrap=n//4 if m==MAIL else reps
            height=3 if m==MAIL else last
            for i in range(n):
                j=(i+1)%n
                a=((i*wrap+(n//2 if wrap>1 else 0))%n)/n
                b=a+wrap/n
                u=(k%height)/height; v=u+1./height
                quad((lo[i],lo[j],hi[j],hi[i]),(uv(m,a,u),uv(m,b,u),uv(m,b,v),uv(m,a,v)))
        if cap:
            for k in (0,last):
                order=list(range(n))
                if not k:order.reverse()
                m=tile if isinstance(tile,int) else tile[0 if k==0 else -1]
                quad([rings[k][i] for i in order],[uv(m,.5+.42*sin(tau*i/n),.5+.42*cos(tau*i/n)) for i in order])

    def shell(bone,tile,rows,n=16,fold=0.,reps=1,tilt=0.,square=1.,drape=None):
        # Rows give height, width/depth radii, lateral and back offsets, and hem bias.
        acc=[]
        cs=1./sqrt(1.+tilt*tilt)
        for k,row in enumerate(rows):
            h,w,d,x,y,*rest=row
            ring=[]
            for j in range(n):
                a=tau*(j/n-.5)
                z=h+(rest[0]*cos(a) if rest else 0.)
                bias=1.+fold*(.52*sin(11.*a+7.*z)+.32*sin(7.*a-11.*z)+.18*cos(15.*a+47.*z))
                sx=sin(a); sy=cos(a)
                side=w*bias*copysign(abs(sx)**square,sx)
                X=x+side*cs
                Y=y-d*bias*copysign(abs(sy)**square,sy)
                Z=z-side*cs*tilt
                if drape:
                    X,Y,Z=drape(a,X,Y,Z,k)
                ring.append(point(bone,X,Y,Z))
            acc.append(ring)
        loops(acc,tile,reps)

    def oval(bone,m,x,y,z,w,d,h,n=10,l=4):
        shell(bone,m,[(z+h*sin(t),w*cos(t),d*cos(t),x,y)
                       for t in [2.72*(i/l-.5) for i in range(l+1)]],n)

    def band(bone,m,x,y,z,w,d,h,n=16,tilt=0.,square=1.,bias=0.,reps=1):
        shell(bone,m,[(z+t*h,w*rad,d*rad,x+tilt*t*h,y,bias) for t,rad in
                      ((-.5,.965),(-.38,1.),(.38,1.),(.5,.965))],n,tilt=tilt,square=square,reps=reps)

    def line(bone,m,path,r,n=6,flat=1.):
        acc=[]
        path=list(map(Vector,path))
        for k,p in enumerate(path):
            axis=(path[min(k+1,len(path)-1)]-path[max(0,k-1)]).normalized()
            ref=Vector((0,1,0)) if abs(axis.y)<.925 else Vector((1,0,0))
            u=ref.cross(axis).normalized()
            v=axis.cross(u).normalized()
            radius=r[k] if isinstance(r,(list,tuple)) else r
            acc.append([point(bone,*(p+radius*(u*cos(i*tau/n)+flat*v*sin(i*tau/n)))) for i in range(n)])
        loops(acc,m)

    def buckle(bone,x,y,z,w,d):
        corners=[(x+a*w,y,z+b*d) for a,b in ((-1,-1),(1,-1),(1,1),(-1,1),(-1,-1))]
        line(bone,BRASS,corners,.00275)
        line(bone,BRASS,[(x-w,y-.002,z),(x+.004,y-.004,z)],.00175)

    # Tunic and undershirt. The various cuts share eased spine and hip weights.
    belly=.016 if carrier else 0.
    hem=.466 if watch else .484
    shell(skirt,MAIL if guard else coat,[(hem,.137,.103,0,.001,.009),(hem+.011,.136,.103,0,.001,.009),
       (.524,.134,.101,0,.003),(.568,.123,.095,0,.003),(.61,.115,.089,0,.004),(.675,.102,.076,0,.002)],
       n=32,fold=.062 if not guard else .017,reps=2)
    shell(upper,MAIL if guard else HIDE if ranger else coat,
       [(.601,.116,.09,0,.004),(.638,.111,.083,0,.004),(.678,.103,.076,0,.003),
        (.707,.102,.079,0,.001),(.719,.104,.081+belly*.5,0,.003),(.741,.107,.08+belly,0,.004),
        (.764,.107,.08+belly,0,.003),(.815,.116,.085+belly*.52,0,.004),(.86,.127,.087,0,.005),
        (.899,.133,.088,0,.006),(.927,.137,.077,0,.009),(.950,.115,.066,0,.01),
        (.968,.076,.056,0,.011),(.977,.047,.044,0,.012)],32,.024 if guard else .055,2)
    if guard:
        # Rolled cuirass with a medial keel and fluted overlapping faulds.
        def keel(a,x,y,z,k):
            return x,y-.013*max(cos(a),0.)**16,z-.024*max(cos(a),0.)**6*(1.-k/8)
        shell(upper,STEEL,[(.704,.112,.086,0,0),(.743,.113,.09,0,0),(.788,.121,.092,0,0),
            (.84,.135,.103,0,0),(.866,.139,.107,0,0),(.899,.143,.100,0,.001),
            (.927,.138,.087,0,.004),(.944,.119,.079,0,.005),(.955,.087,.067,0,.009)],
            32,reps=2,drape=keel)
        for k in range(3):
            z=.704+.024*k
            shell(upper,[BRASS,IRON if k==0 else STEEL],[(z,.125,.104,0,-.003,-.014),
                (z+.004,.125,.104,0,-.003,-.014),(z+.036,.114,.092,0,-.003,-.014)],24,reps=2)
        # Enamelled escutcheon with gilt chevron and star.
        def badge(m,y,scale):
            shell('Chest',m,[(.859-.053*scale,.002,.002,0,y+.002),(.859-.029*scale,.03*scale,.004,0,y),
                (.859+.03*scale,.038*scale,.004,0,y),(.859+.043*scale,.013*scale,.003,0,y+.006)],12,square=.54)
        badge(BRASS,-.119,1.);badge(BLUE,-.123,.889)
        line('Chest',BRASS,[(-.022,-.129,.851),(0,-.129,.868),(.022,-.129,.851)],.0033)
        for a in range(4):
            line('Chest',BRASS,[(0,-.129,.882),(.01*sin(a*pi/2),-.129,.882+.011*cos(a*pi/2))],[.003,.00065])
    elif ranger:
        # Leather jack with brass rivets in offset courses.
        for k in range(5):
            z=.747+.035*k
            for i in range(-2,3):
                x=(i+.5*(k%2))*.036
                y=-.085*sqrt(1.-(x/(.111+.005*k))**2)-.003
                oval(upper,BRASS,x,y,z,.003,.003,.003,6,2)
    elif carrier:
        shell('Chest',LINEN,[(.819,.008,.008,0,-.086),(.873,.036,.013,0,-.079),
             (.926,.055,.023,0,-.061),(.972,.061,.046,0,.008)],20,.075)
        for k in range(4):
            z=.732+.026*k
            oval(upper,BRASS,0,-.096,z,.005,.005,.005,8,3)
        for s in (-1,1):
            line('Chest',WINE,[(0,-.097,.812),(.031*s,-.094,.875),(.057*s,-.075,.925),(.066*s,-.034,.96)],.009,8,.46)
    else:
        # Long, split over-robe with weight falloff to either thigh and calf.
        def robe(x,y,z):
            t=ease((.42-z)/.24)*.68
            lr=ease(.5+4.8*x)
            return {j:w*(1.-t) for j,w in skirt(x,y,z).items() if w>0} | {'Shin_L':lr*t,'Shin_R':(1.-lr)*t}
        shell(robe,[BRASS,border,BRASS]+[coat]*8,[(.17,.179,.139,0,.01,.042),(.174,.179,.139,0,.01,.042),
            (.213,.172,.137,0,.01,.04),(.218,.172,.137,0,.01,.04),(.26,.17,.135,0,.01,.04),
            (.30,.168,.13,0,.01,.035),(.361,.164,.126,0,.01,.032),(.42,.156,.118,0,.008,.024),
            (.49,.15,.114,0,.006,.016),(.546,.135,.109,0,.004,.009),(.606,.125,.103,0,.004),
            (.693,.112,.085,0,.002)],40,.078,2)
        for s in (-1,1):
            line(upper,border,[(.041*s,-.065,.672),(.035*s,-.082,.76),(.028*s,-.089,.88),(.044*s,-.072,.936)],.014,8,.42)
    # Kidney belt, cast buckle, flap purse with a stud.
    band('Pelvis',HIDE,0,.002,.67,.123,.094,.047,24,bias=-.007,reps=2)
    for z in (.65,.69): band('Pelvis',TAN,0,.002,z,.124,.095,.003,24,bias=-.007)
    buckle('Pelvis',0,-.097,.663,.025,.017)
    band('Pelvis',TAN,-.092,-.072,.611,.037,.026,.081,12,square=.6)
    band('Pelvis',HIDE,-.092,-.081,.628,.038,.026,.037,12,square=.55)
    oval('Pelvis',BRASS,-.092,-.109,.620,.0055,.003,.0055,8,3)
    for s in (-1,1):
        band('Pelvis',TAN,.052*s,-.083,.666,.009,.009,.052,8,square=.45)
        oval('Pelvis',BRASS,.072*s,-.079,.666,.0034,.003,.0034,6,3)

    # A stand collar articulates with the neck. The outer gorget and mantle
    # remain on the chest so the face can turn independently of the shoulders.
    band('Neck',MAIL if guard else HIDE if ranger else LINEN if carrier else VIOLET,
         0,.012,.973,.048,.044,.044,20)
    shell('Chest',[BRASS if watch else border,STEEL if guard else HIDE if ranger else coat,border,BRASS],
        [(.929,.104,.088,0,.006,-.013),(.934,.105,.089,0,.006,-.013),(.963,.083,.073,0,.008,-.008),
         (.977,.062,.057,0,.01,-.003),(.980,.062,.057,0,.01,-.003)],24,reps=2)
    if ranger or scholar:
        shell('Chest',[border,FUR,FUR,coat],[(.895,.142,.103,0,.01,-.014),
             (.911,.151,.112,0,.011,-.013),(.941,.135,.105,0,.012,-.01),
             (.969,.103,.076,0,.012,-.005),(.982,.062,.062,0,.012,-.003)],32,.083,2)
        oval('Chest',BRASS,0,-.112,.912,.024,.009,.024,12,4)
        oval('Chest',coat,0,-.121,.912,.017,.007,.017,10,3)
        for s in (-1,1):
            line('Chest',BRASS,[(0,-.113,.89),(.034*s,-.101,.865),(.07*s,-.086,.855),
                 (.104*s,-.065,.879),(.127*s,-.053,.911)],.0026)
            for x,y,z in ((.031,-.104,.866),(.071,-.09,.854),(.104,-.066,.88)):
                oval('Chest',BRASS,x*s,y,z,.004,.004,.004,6,2)
    if guard:
        # Cobalt vanguard panel. The pointed tabard splits with the stride.
        def panel(x,y,z):
            return skirt(x,y,z)
        shell(panel,[BRASS,ROYAL,BLUE,BLUE,ROYAL],
            [(.404,.043,.007,0,-.11,-.027),(.41,.046,.008,0,-.11,-.028),
             (.444,.052,.008,0,-.11,-.021),(.505,.047,.009,0,-.106,-.012),
             (.571,.04,.008,0,-.102,-.004),(.656,.035,.006,0,-.095)],
            20,reps=2,square=.41)
        for s in (-1,1):
            line(panel,BRASS,[(s*.034,-.098,.661),(s*.038,-.106,.571),
                 (s*.045,-.109,.505),(s*.049,-.116,.444),(s*.042,-.113,.399)],.0022)
        line('Chest',BRASS,[(-.064,-.091,.935),(-.049,-.103,.916),(0.,-.112,.906),
                             (.049,-.103,.916),(.064,-.091,.935)],.0037)
        for side in (-1,1):
            for k in range(5):
                a=(k-2)*.36
                x=side*(.078+.012*cos(a))
                z=.836+.072*sin(a)
                y=-(.107-.014*abs(z-.86)/.066)*sqrt(1.-(x/.141)**2)-.001
                oval('Chest',BRASS,x,y,z,.0035,.004,.0035,6,3)
    if watch:
        # Side tassets, belt-hung scabbard, grip wrapped in dyed cord.
        for s in (-1,1):
            for k in range(3):
                z=.514+k*.037; w=.053-k*.003
                shell(skirt,[BRASS if guard else TAN,STEEL if guard else HIDE],
                      [(z,w,.023,.084*s,-.076),(z+.004,w,.024,.084*s,-.076),
                       (z+.053,w-.004,.017,.082*s,-.069)],12,square=.54)
                for edge in (-1,1):
                    oval(skirt,BRASS,.084*s+.032*edge,-.100,z+.014,.0032,.002,.0032,6,2)
        def edge(z):
            # Angle the pommel towards the midline, clear of the swinging elbow.
            return (.122+(.644-z)*.28,-.039+(.644-z)*.81,z)
        def hilt(m,lo,hi,r,n=8,flat=.52):
            line('Pelvis',m,[edge(lo),edge(hi)],r,n,flat)
        hilt(HIDE,.31,.675,[.015,.025],10)
        hilt(BRASS,.293,.328,[.003,.017])
        hilt(BRASS,.644,.668,.027)
        line('Pelvis',BRASS,[(.105,-.104,.636),edge(.677),(.122,-.023,.714)],.007)
        hilt(TAN,.678,.787,.012,10,.9)
        for k in range(6):
            z=.691+.015*k
            hilt(BRASS,z,z+.0027,.0124,8,.95)
        oval('Pelvis',BRASS,*edge(.793),.015,.017,.021,10,4)
    if carrier or ranger:
        if carrier:
            # A stitched pack, a blanket roll and two leather harness straps.
            band('Chest',TAN,0,.131,.81,.123,.068,.233,20,square=.45)
            band('Chest',HIDE,0,.15,.88,.127,.061,.083,20,square=.45)
            for s in (-1,1):
                line('Chest',HIDE,[(.067*s,.201,.716),(.067*s,.217,.872),(.067*s,.181,.927)],
                     .012,8,.52)
                buckle('Chest',s*.067,.214,.83,.012,.014)
            line('Chest',GREEN,[(-.153,.136,.952),(.153,.136,.952)],.041,16)
            for s in (-1,1):
                line('Chest',TAN,[(s*.076,.136,.952),(s*.093,.136,.952)],.043,16)
                line(upper,TAN,[(s*.086,.111,.904),(s*.087,.024,.966),(s*.091,-.053,.942),
                    (s*.091,-.067,.89),(s*.084,-.069,.824),(s*.071,-.053,.755),(s*.086,.024,.738)],
                    .013,10,.48)
                buckle('Chest',s*.091,-.075,.884,.012,.015)
        else:
            line(upper,TAN,[(-.113,-.006,.944),(-.086,-.085,.895),(-.03,-.096,.829),
                 (.044,-.086,.755),(.097,-.051,.686)],.019,10,.34)
            buckle('Chest',-.031,-.103,.834,.016,.018)
    if guard or scholar:
        # A deep folded half cloak and graduated woven edge.
        def cloak(x,y,z):
            return upper(x,y,z) if z>.66 else {'Pelvis':1.}
        shell(cloak,[border,coat,coat,coat,coat,coat,coat],
           [(.368,.156,.038,0,.152,.012),(.389,.155,.038,0,.151,.012),
            (.45,.154,.034,0,.144),(.587,.144,.035,0,.123),(.667,.133,.035,0,.113),
            (.80,.13,.038,0,.097),(.902,.132,.044,0,.091),(.949,.119,.033,0,.068)],32,.13,2)
    for s,suffix in ((1,'_L'),(-1,'_R')):
        thigh,shin,foot,toe,arm,fore,hand=[a+suffix for a in
                ('Thigh','Shin','Foot','Toe','UpperArm','Forearm','Hand')]
        def legs(x,y,z):
            if z<.21:return transition(foot,shin,.095,.033,z)
            if z<.48:return transition(shin,thigh,.343,.048,z)
            return transition(thigh,'Pelvis',.615,.071,z)
        def sole(x,y,z):
            return transition(foot,toe,.059,.029,-y)
        def arms(x,y,z):
            if z<.70:return transition(hand,fore,.626,.027,z)
            if z<.87:return transition(fore,arm,.795,.051,z)
            return transition(arm,'Chest',.98,.028,z)
        # Fitted breeches with diagonal folds on the inside of the knee.
        shell(legs,HIDE if watch else TAN,[(.19,.032,.034,.077*s,.006),(.252,.042,.045,.076*s,.004),
            (.28,.046,.048,.074*s,.002),(.292,.047,.051,.074*s,0,.005),
            (.304,.05,.053,.073*s,-.001,-.004),(.328,.046,.049,.072*s,-.006),
            (.345,.046,.05,.071*s,-.009),(.372,.047,.05,.07*s,-.007),
            (.396,.055,.055,.068*s,-.004,.009),(.418,.055,.059,.067*s,-.002),
            (.475,.062,.068,.064*s,-.001),(.537,.063,.074,.062*s,.002),
            (.595,.061,.068,.06*s,.005),(.633,.055,.064,.059*s,.009)],16,.056,2)
        # The sole follows the toe bone at push-off, with a leather heel and welt.
        band(foot,HIDE,.079*s,.011,.012,.034,.043,.024,12,square=.65)
        shell(sole,[IRON,TAN,HIDE,HIDE,HIDE,HIDE],[(.009,.039,.085,.079*s,-.032,.001),
             (.02,.041,.088,.079*s,-.033,.001),(.023,.041,.087,.079*s,-.033,.001),
             (.046,.038,.086,.079*s,-.032,-.005),(.062,.037,.069,.079*s,-.018,-.013),
             (.080,.036,.05,.079*s,0,-.007),(.113,.033,.041,.079*s,.012)],16,square=.78)
        shell(legs,HIDE,[(.066,.036,.052,.079*s,.002),(.084,.036,.041,.079*s,.012),
            (.105,.035,.042,.079*s,.013),(.121,.038,.044,.079*s,.007,.007),
            (.133,.038,.044,.079*s,.007,-.002),(.152,.037,.041,.079*s,.008,.009),
            (.19,.042,.046,.078*s,.006),(.245,.05,.055,.076*s,.005),
            (.281,.053,.057,.074*s,.002)],16,.037)
        if guard:
            shell(shin,[BRASS,STEEL,STEEL,STEEL,BRASS],[(.124,.041,.046,.079*s,.006),
                (.13,.043,.047,.079*s,.006),(.155,.043,.047,.079*s,.006),
                (.236,.052,.057,.076*s,.003),(.292,.055,.062,.074*s,0,.015),
                (.297,.055,.062,.074*s,0,.015)],16,reps=2)
            shell(legs,[BRASS,IRON,IRON,STEEL,STEEL,BRASS],
                  [(.295,.04,.046,.074*s,-.022,-.017),(.301,.043,.047,.074*s,-.022,-.017),
                   (.324,.052,.05,.072*s,-.021,-.006),(.34,.057,.054,.072*s,-.02),
                   (.357,.052,.052,.071*s,-.016,.007),(.369,.049,.047,.071*s,-.014,.013),
                   (.374,.048,.047,.071*s,-.014,.013)],14,square=.73)
            for dx in (-.037,.037):
                oval(legs,BRASS,.072*s+dx,-.066,.344,.004,.003,.004,6,3)
        else:
            band(shin,TAN,.074*s,.002,.273,.057,.061,.05,16,bias=.014)
            band(shin,HIDE,.074*s,.002,.26,.058,.063,.012,16,bias=.014)
        band(shin,TAN,.078*s,.008,.123,.043,.049,.013,14,bias=.004)
        oval(shin,BRASS,.117*s,-.011,.123,.004,.006,.005,6,3)
        # One continuous weighted sleeve with diagonal, slightly asymmetric creases.
        def cx(z):return s*(.222-.406*(z-.625)+.013*ease((z-.79)/.128))
        def cy(z):return -.014+.065*(z-.625)
        tilt=-.406*s
        widths=[(.615,.017),(.65,.023),(.705,.033),(.748,.041),(.756,.044),(.769,.039),
            (.781,.045),(.797,.04),(.809,.044),(.834,.047),(.86,.049),(.884,.052),
            (.906,.055),(.925,.057),(.941,.054),(.957,.045),(.966,.025)]
        sleeve=MAIL if guard else LINEN if carrier else coat
        rows=[]
        for k,(z,r) in enumerate(widths):
            if carrier or scholar:r*=1.+.20*ease((z-.698)/.124)
            rows.append((z,r,r*1.08,cx(z),cy(z),(.008*sin(k*1.76+s*.38) if 3<=k<=11 else 0.)))
        shell(arms,sleeve,rows,16,.045 if guard else .108,2,tilt)
        if carrier:
            for z in (.722,.737,.754):
                band(arms,LINEN,cx(z),cy(z),z,.052,.057,.021,16,tilt=tilt,bias=.005)
        elif scholar:
            band(arms,border,cx(.723),cy(.723),.723,.047,.052,.055,16,tilt=tilt,reps=2)
        else:
            for k in range(3 if guard else 2):
                z=.865+.031*k
                r=.061+.005*k
                x=cx(z)+s*.004
                shell(arm,[BRASS if guard else TAN,STEEL if guard else HIDE,IRON],
                      [(z-.02,r+.005,r+.012,x+s*.008,cy(z)),(z-.014,r+.005,r+.012,x+s*.006,cy(z)),
                       (z+.019,r-.004,r+.002,x-s*.008,cy(z)),(z+.023,r-.009,r-.004,x-s*.01,cy(z))],
                      16,tilt=tilt,reps=2)
                oval(arm,BRASS,x+s*.018,cy(z)-r-.006,z,.004,.005,.005,6,3)
            z=.936
            oval(arm,STEEL if guard else FUR,.114*s,.007,z,.067,.078,.044,18,7)
            if guard:
                for j in range(5):
                    a=(j-2)*.58
                    oval(arm,BRASS,(.115+.064*sin(a))*s,.006-.076*cos(a),z-.004,.004,.004,.004,6,3)
        # A leather glove with individually curved fingers, thumb and cuff.
        shell(fore,[BRASS if watch else HIDE,STEEL if guard else TAN,HIDE],
             [(.627,.03,.035,cx(.627),cy(.627)),(.638,.031,.036,cx(.638),cy(.638)),
              (.704,.044,.048,cx(.704),cy(.704)),(.713,.044,.049,cx(.713),cy(.713))],
              16,reps=2,tilt=tilt)
        for z in (.647,.692):
            band(fore,HIDE,cx(z),cy(z),z,.036 if z<.67 else .045,.041 if z<.67 else .05,
                 .009,14,tilt)
            oval(fore,BRASS,cx(z)+.012*s,cy(z)-(.039 if z<.67 else .048),z,.004,.004,.004,6,2)
        shell(arms,HIDE,[(.569,.015,.024,.23*s,-.02),(.582,.018,.032,.231*s,-.019),
             (.604,.021,.033,.226*s,-.017),(.625,.022,.026,.222*s,-.014),
             (.656,.024,.03,.211*s,-.011)],14)
        for digit,length in enumerate((.042,.047,.044,.036)):
            y=-.043+.0155*digit
            z=.586-.004*sin(digit*1.1)
            line(hand,HIDE,[(.231*s,y,z),(.234*s,y,z-length*.32),(.225*s,y-.001,z-length*.75),
                  (.214*s,y-.002,z-length),(.209*s,y-.003,z-length+.003)],
                 [.009,.0084,.0075,.0063,.003],7)
            if watch:
                oval(hand,STEEL if guard else TAN,.247*s,y,z+.003,.005,.006,.009,6,3)
        line(hand,TAN,[(.219*s,-.031,.611),(.214*s,-.050,.599),(.202*s,-.054,.581),(.202*s,-.044,.572)],
             [.014,.012,.009,.007],8)

    mesh=bpy.data.meshes.new('Fair_'+role)
    mesh.from_pydata(verts,[],faces)
    mesh.update()
    uvmap=mesh.uv_layers.new(name='UVMap')
    uvmap.data.foreach_set('uv',[component for pair in coords for component in pair])
    for poly in mesh.polygons:
        poly.use_smooth=len(poly.vertices)==4
    mesh.materials.append(cloth(role))
    obj=bpy.data.objects.new(mesh.name,mesh)
    bpy.context.collection.objects.link(obj)
    obj.parent=rig
    obj.matrix_basis=source.matrix_basis.copy()
    groups={b.name:obj.vertex_groups.new(name=b.name) for b in rig.data.bones}
    for (name,weight),ids in combined.items():
        groups[name].add(ids,weight,'REPLACE')
    assert all(1<=len(v.groups)<=4 and abs(sum(link.weight for link in v.groups)-1.)<1.e-5 for v in mesh.vertices)
    mod=obj.modifiers.new('Market rig','ARMATURE')
    mod.object=rig
    return obj
