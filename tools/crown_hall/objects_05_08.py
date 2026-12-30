"""Royal apartments, library, smithy and watch. Item codes are local to each floor.
Keep fittings attached to their working furniture separate from the furniture.
Coordinates below are in metres in the local landing frame.
"""
from math import sin,cos,pi,radians
sides=(-1,1)
def loop(m,x,y,z,r,t,vertical=False,n=14):
    def pt(i):
        a=i*2*pi/n
        return (x+r*cos(a),y,z+r*sin(a)) if vertical else (x+r*cos(a),y+r*sin(a),z)
    for j in range(n):rod(m,pt(j),pt(j+1),t,5)

def crest(x,y,z,r,points=8):
    """Small faceted gold star, viewed from the south."""
    def p(a,k):return x+r*k*cos(a),y,z+r*k*sin(a)
    for i in range(points):
        a=i*2*pi/points
        for f,m in [(-1,'brass'),(1,'gold')]:
            face(m,[(x,y-r*.08,z),p(a,1. if i%2==0 else .70),p(a+f*pi/points,.26)][::f])

def turn(m,x,y,z,h,r):
    for a,b,w,v in [(0,.13,.86,1),(.13,.22,1,.64),(.22,.74,.64,.9),(.74,1,1.1,.87)]:
        cyl(m,x,y,z+h*(a+b)*.5,r*w,(b-a)*h,8,r*v)
    for a in (.18,.74):
        cyl('brass',x,y,z+h*a,r*1.15,.023,8)

def book_cover(x,y,z,w,d,t,m):
    box('linen',x,y,z+t*.49,w-.013,d-.016,t*.79)
    for f in (0,1):box(m,x,y,z+.006+f*(t-.012),w,d,.012)
    rod(m,(x-w*.5+.016,y-d*.5,z+t*.5),(x-w*.5+.016,y+d*.5,z+t*.5),t*.49,8)
    for f in (-.41,-.29,.29,.41):
        rod('brass',(x-w*.5+.016,y+d*f-.006,z+t*.5),(x-w*.5+.016,y+d*f+.006,z+t*.5),t*.52,8)
    for f in sides:
        box('gold',x+f*(w*.5-.029),y,z+t+.002,.007,d-.047,.003)
        box('gold',x,y+f*(d*.5-.023),z+t+.002,w-.052,.007,.003)
    box('brass',x,y,z+t+.003,.073,.073,.003,45)

def diamond(m,x,y,z,r):
    box(m,x,y,z,r,.014,r,pitch=45)

def pitcher(x,y,z):
    for h,r,w,t in [(0,.05,.095,.091),(.05,.134,.091,.134),(.184,.109,.134,.059),(.293,.119,.059,.071)]:
        cyl('linen',x,y,z+h+r*.5,w,r,12,t)
    for h,r in [(0,.097),(.058,.103),(.192,.135),(.29,.071),(.41,.084)]:
        cyl('gold',x,y,z+h+.006,r,.015,12)
    rod('linen',(x-.046,y,z+.346),(x-.16,y,z+.431),.051,8,.022)
    for i in range(7):
        def p(t):return x+.068+.146*sin(t*pi/7),y,z+.254+.109*cos(t*pi/7)
        rod('brass',p(i),p(i+1),.016,5)
    crest(x,y-.137,z+.162,.074,6)

if level==5:
    # Separate the two beds, including the turned finials, tied curtains and
    # front valances. Lift the rugs just clear of the parquet weave.
    for i,s in enumerate(sides):
        x=s*3.329
        src=("Queen's" if s<0 else "King's")+" suite | four-poster"
        take(23+i,src,where=lambda u,v,z,w,d,t,m:z<.041)
        if s<0:
            take(3,src,(x-.49,-2.42,.069),(x+.49,-1.90,.798))
            for q in sides:
                for j in range(6):
                    a=pi*j/6;b=pi*(j+1)/6
                    def rail(t):return (x+.333*q,-2.12+.246*cos(t),.45+.166*sin(t))
                    rod('brass',rail(a),rail(b),.022,5)
                for a in range(3):crest(x+q*(.119+a*.081),-2.352,.227,.047,4)
                for j in range(4):ball('gold',x+q*.333,-2.368,.076+.111*j,.016,.018,.016)
            loop('brass',x,-2.414,.377,.042,.01,True,10)
        else:
            # The second coffer serves as the upholstered foot bench.
            take(15,src,(x-.49,-2.42,.069),(x+.49,-1.90,.798))
            ball('wheat',x,-2.119,.568,.477,.237,.101,16,6)
            for k in range(-2,3):
                for q in sides:
                    ball('brass',x+k*.14,-2.119+.066*q,.653-.008*k*k,.02,.02,.009,6,3)
        take(1+i,src)
        cloth='garnet' if s<0 else 'wheat'
        for j in range(6):
            u=x+.213*(j-2.5)
            ball(cloth,u,.207,1.013,.112,.045,.249,8,5)
            for k in (0,1):ball('gold',u,.161,.947+.142*k,.017,.013,.017,6,3)
        for t in sides:
            for f in sides:
                u,v=x+.735*t,-.729+1.008*f
                cyl('gold',u,v,2.654,.046,.2,7,.001)
                for z in (.199,.277,1.75,2.033):cyl('brass',u,v,z,.069,.031,8)
        crest(x,.191,1.335,.148)
    take(10,'spring blossom tree')
    take(11,'lavender beds')
    # A removable 80 cm parquet panel assembled from individual inlaid slats.
    take(27,'oak parquet',(-.42,.275,-.01),(.42,1.072,.018))
    box('wood',0,.716,.004,.808,.824,.017)

    # At the entrance to the queen's chamber, convert the dark stand into a
    # fitted night cabinet. The flower stems and bowl remain individually editable.
    src="Queen's suite | screens"
    take(14,src,(-4.4,-3.94,0),(-3.57,-3.10,.699))
    box('oak',-3.943,-3.483,.359,.558,.592,.595)
    box('wood',-3.943,-3.795,.3,.473,.055,.398)
    box('wood',-3.943,-3.795,.574,.473,.055,.111)
    for h in (.288,.568):
        ball('gold',-3.943,-3.855,h,.039,.039,.039)
        loop('brass',-3.943,-3.867,h-.041,.044,.011,True,10)
    take(17,src,(-4.4,-3.97,.704),(-3.5,-3.06,1.7))
    for i in range(8):
        a=i*2.4
        u,v=-3.934+.178*cos(a),-3.46+.173*sin(a)
        rod('fern',(-3.934,-3.46,.915),(u,v,1.36),.01,4)
        for k in range(5):
            b=k*2*pi/5
            ball('red' if i%2 else 'velvet',u+.036*cos(b),v+.036*sin(b),1.33+.019*cos(a),.043,.037,.05,6,3)
        ball('garnet',u,v,1.362+.019*cos(a),.036,.033,.039,6,3)

    take(12,"King's suite | screens",(2.1,-2.513,0),(2.371,.663,3.47))
    # Carved ogees on the bedroom partition, aligned with the existing jambs.
    for k in range(3):
        v=-1.97+1.034*k
        for f in sides:
            for j in range(6):
                def p(i):
                    a=i/6
                    return 2.143,v+f*.437*(1-a*a),1.936+.773*a
                rod('brass',p(j),p(j+1),.036,6)
            box('brass',2.144,v+f*.437,1.122,.064,.061,1.675)
            for j in range(4):
                rod('gold',(2.128,v+f*.36,.91+j*.235),(2.128,v-f*.36,1.26+j*.235),.012,4)

    item(13)
    x,y=3.329,.618
    rod('brass',(x-.83,y,3.018),(x+.83,y,3.018),.036,9)
    for j in range(16):
        def thread(k,h):return x-.717+.0896*k,y-.017*cos(k*pi*.5),h
        face('wine',[thread(j,1.401),thread(j+1,1.401),thread(j+1,3.022),thread(j,3.022)])
        for z in (1.458,2.949):rod('gold',thread(j,z),thread(j+1,z),.014,4)
        cyl('wheat',x-.671+.0896*j,y,1.354,.014,.103,5,.024)
    for q in sides:
        for j in range(9):diamond('brass',x+q*.634,y-.029,1.568+.157*j,.067)
    loop('brass',x,y-.034,2.198,.485,.016,True,24)
    crest(x,y-.058,2.198,.414)
    # Site the bench, reading chair and hearth by the west windows.
    music='stone hearth and reading chairs'
    take(22,music,(-6.66,6.14,0),(-4.455,7.43,3.5))
    for f in sides:
        for j in range(4):diamond('brass',-5.506+f*.819,6.59,.372+.224*j,.081)
    box('shade',-5.506,6.777,2.652,.549,.041,.549,pitch=45)
    crest(-5.506,6.755,2.652,.366)
    take(9,music,(-4.746,4.77,0.049),(-4.03,5.43,1.273))
    a=radians(42)
    for j in sides:
        u=-4.369+j*.211*cos(a);v=5.106+j*.211*sin(a)
        box('velvet',u,v,.728,.114,.408,.076,42)
        ball('gold',u+.153*sin(a),v-.153*cos(a),.699,.055,.057,.064,7,4)
    for j in (-1,0,1):
        ball('garnet',-4.369+.112*j*cos(a)-.178*sin(a),5.106+.112*j*sin(a)+.178*cos(a),.862,.096,.084,.235,7,5)

    take(16,music,(-3.9,4.796,.05),(-2.915,5.58,.68))
    cyl('wood',-3.388,5.171,.668,.559,.039,24)
    cyl('brass',-3.388,5.171,.641,.558,.018,24)
    for i in range(16):
        a=i*pi/8
        rod('brass',(-3.388+.392*cos(a),5.171+.29*sin(a),.574),(-3.388+.392*cos(a),5.171+.29*sin(a),.641),.018,6,.01)
    take(6,'carved golden harp')
    ball('gold',-6.206,4.152,1.862,.096,.082,.109,9,4)
    for j in range(12):
        t=(j+.5)/14
        ball('gold',-6.203+.985*t,4.171,1.877-.416*t-.196*sin(t*pi),.019,.073,.025,6,3)

    take(8,'easel and gown',(-.34,5.87,0),(.76,6.99,2.6))
    for f in sides:
        ball('ivory',.182+f*.243,6.438,1.486,.123,.128,.148)
        rod('linen',(.182+f*.267,6.456,1.446),(.182+f*.321,6.481,1.193),.088,8,.071)
    for j in range(18):
        a=pi*j/9
        rod('ivory',(.182+.142*cos(a),6.438+.142*sin(a),1.201),(.182+.357*cos(a),6.438+.357*sin(a),.081),.023,5,.058)
    ball('gold',.182,6.438,1.773,.07,.07,.09)
    take(7,'easel and gown',(-2.15,6.274,.883),(-.952,6.68,1.85))
    for f in sides:
        rod('wood',(-1.381+f*.39,6.268,.796),(-1.381+f*.39,6.606,1.713),.034,7)
        rod('oak',(-1.381+f*.39,6.574,1.534),(-1.381+f*.39,6.608,.794),.029,7)
        rod('brass',(-1.829,6.466+f*.108,1.241+f*.391),(-.933,6.466+f*.108,1.241+f*.391),.031,9)
        for j in range(5):
            t=j/4
            ball('leaf',-1.44+f*.147*t,6.424-.078*t,1.193-.189*t,.048,.051,.028,6,3)

    item(19)
    x,y=-1.648,5.522
    for i in range(4):
        a=i*pi/2+.511;turn('oak',x+.172*cos(a),y+.172*sin(a),.02,.391,.041)
    cyl('brass',x,y,.419,.258,.042,14)
    ball('garnet',x,y,.464,.266,.266,.095,15,6)
    for i in range(12):
        a=i*pi/6
        ball('gold',x+.189*cos(a),y+.189*sin(a),.529,.016,.016,.014,5,3)
    block(x,y,.252,.463,.463,.504)
    item(18)
    x,y=-5.778,5.231
    turn('oak',x,y,0,1.146,.049)
    for i in range(3):
        a=i*2*pi/3
        rod('wood',(x,y,.322),(x+.31*cos(a),y+.31*sin(a),.027),.037,7)
    box('oak',x,y,1.272,.756,.477,.049,roll=31)
    box('linen',x,y-.021,1.313,.66,.441,.041,roll=31)
    for i in sides:
        for j in range(9):
            box('ink',x+.167*i,y+.026*(j-4)-.04,1.334+.016*(j-4),.21,.005,.006,roll=31)
    block(x,y,.62,.539,.364,1.24)

    bath='bronze slipper tub'
    take(5,bath,(3.99,4.99,.04),(6.288,6.677,.788))
    cyl('brass',5.04,5.79,.102,.462,.083,14)
    crest(5.04,5.227,.486,.159)
    take(21,bath,(2.193,6.901,1.001),(3.211,7.2,2.68))
    for q in sides:
        for i in range(6):
            def pt(k):return (2.701+.49*q*(1-(k/6)**2),6.975,2.264+.421*k/6)
            rod('brass',pt(i),pt(i+1),.036,8)
        diamond('gold',2.701+q*.432,6.961,1.096,.1)
    crest(2.701,6.936,2.475,.107)
    take(20,bath,(2.393,6.29,.821),(3.029,6.905,1.054))
    pitcher(2.699,6.654,.99)
    take(4,bath,(1.605,6.242,.038),(3.687,7.126,.797))
    for i in sides:
        u=2.66+i*.57
        box('oak',u,6.54,.579,.703,.377,.173)
        box('wood',u,6.337,.583,.648,.029,.126)
        ball('brass',u,6.299,.586,.052,.03,.046)
        loop('gold',u,6.275,.528,.039,.009,True,9)
    item(25)
    x,y=-3.526,6.877
    box('stone',x,y,.862,1.384,.476,.346)
    for z in (.742,1.029):box('trim',x,y,z,1.451,.512,.046)
    for i in range(15):
        u=x+.082*(i-7)
        ball('sage',u,y,1.066,.129,.123,.153,6,3)
        rod('fern',(u,y,1.097),(u,y-.301,.887),.029,5)
        for j in range(3):
            ball('lilac' if i%3 else 'ivory',u,y-.283,.961-.069*j+.129*cos(i),.062,.076,.087,5,3)
    item(26)
    x,y=-.359,2.846
    rod('gold',(x-.511,y,2.875),(x+.511,y,2.875),.03,8)
    for j in range(16):
        def p(k,t):
            u=k/16-.5
            return x+u*(1-.703*sin(t*pi))+.219*sin(t*pi),y+(.067+.014*cos(k*pi))*cos(k*pi)+.136*sin(t*pi),2.868-2.68*t
        for i in range(8):
            face('wheat' if j%4 in (0,1) else 'c38f47',[p(j,i/8),p(j+1,i/8),p(j+1,(i+1)/8),p(j,(i+1)/8)])
        rod('brass',p(j,.494),p(j+1,.494),.026,5)
        rod('gold',p(j,1),p(j+1,1),.013,5)

if level==6:
    take(1,'West | curving oak stacks')
    for j in range(8):
        a=radians(-26+j*9.4)
        x,y=-3.874*cos(a),-.39+3.41*sin(a)
        # Brass crest sits on the arched crown of each segment.
        u=x+.206*cos(a);v=y-.206*sin(a)
        ball('brass',u,v,1.934,.049,.049,.047,7,4)
        for f in sides:
            rod('brass',(x+.30*f*sin(a),y+.30*f*cos(a),2.172),(u,v,2.283),.019,5)

    src='reading desk and illuminated book'
    take(5,'compass rose and gold inlay')
    take(6,src,(.701,-.94,.02),(1.245,-.312,.536))
    for i in sides:
        box('brass',.967+i*.204,-.644,.483,.013,.416,.029)
        box('brass',.967,-.644+i*.199,.483,.412,.013,.029)
        for j in sides:
            u=.967+.187*i;v=-.644+.183*j
            for h in (.105,.363):cyl('brass',u,v,h,.044,.041,7)
            ball('gold',u,v,.518,.019,.019,.013,6,3)
    take(9,src,(-.336,-.853,.842),(.33,-.312,1.15))
    # Illuminated ivy border and ribbon page markers.
    for q in sides:
        x=q*.244; y=-.546
        box('brass',x,y,.977,.007,.389,.004)
        box('gold',x-.014*q,y,.975,.006,.389,.003)
        box('blue' if q<0 else 'red',q*.063,y-.223,.931,.038,.218,.005)
        for i in range(7):
            ball('garnet' if i%2 else 'pine',x,y-.158+i*.052,.982,.017,.011,.009,5,3)
    take(12,src,(.305,-.295,.856),(.551,.025,1.53))
    ball('amber',.417,-.169,1.249,.143,.139,.181,12,6)
    for h,r in ((1.08,.085),(1.4,.078),(1.426,.052)):
        cyl('brass',.417,-.169,h,r,.027,9)
    for k in range(7):
        a=pi*2*k/7
        for f in sides:
            rod('gold',(.417+.071*cos(a),-.169+.071*sin(a),1.246+.163*f),
                (.417+.149*cos(a),-.169+.149*sin(a),1.246),.009,4)
    cyl('gold',.417,-.169,1.469,.034,.092,7,.004)
    take(14,src,(-.609,-.417,.848),(-.24,.028,1.23))
    for i in range(4):
        a=radians(9*i)
        for x in (-.078,.078):
            box('gold',-.419+x*cos(a)+.143*sin(a),-.228+x*sin(a)-.143*cos(a),.899+i*.076,.014,.008,.069,9*i)
    book_cover(-.419,-.228,1.165,.261,.304,.062,'wine')
    take(4,src,(-.6,-.77,0),(.6,.014,.855))
    for i in range(8):
        a=(i+.5)*pi/4;u,v=cos(a),sin(a)
        box('wood',u*.496,-.39+v*.496,.427,.024,.335,.485,22.5+45*i)
        box('oak',u*.516,-.39+v*.516,.427,.025,.277,.413,22.5+45*i)
        box('gold',u*.529,-.39+v*.529,.443,.02,.121,.12,22.5+45*i,roll=45)
    cyl('brass',0,-.39,.094,.584,.043,8)
    cyl('dark',0,-.39,.036,.592,.065,8)

    source='bronze globe and celestial sphere'
    take(7,source,(.8,-2.5,-1),(2.5,-1,2.4))
    for k in range(3):
        a=k*2*pi/3
        turn('oak',1.935+.347*cos(a),-1.885+.347*sin(a),.037,1.128,.048)
        rod('brass',(1.935,-1.885,.119),(1.935+.347*cos(a),-1.885+.347*sin(a),.15),.026)
    for z in (.94,1.39):
        loop('brass',1.935,-1.885,z,.326,.009,n=24)
    take(8,source)
    x,y,z=-2.121,-1.446,1.269
    for j in range(24):
        def pt(k):
            a=k*pi/12
            return x+.36*cos(a),y+.282*sin(a),z+.225*sin(a)
        rod('brass',pt(j),pt(j+1),.026,6)
    for i in range(8):
        a=i*pi/4
        rod('gold',(x,y,z),(x+.207*cos(a),y+.207*sin(a),z),.034,5,.003)

    # The primary folio remains on its own copyist's desk. The standing
    # lectern is against the north end of the eastern stack aisle.
    take(15,'illuminated folio table')
    for f in sides:
        x=.327*f
        box('wood',x,2.712,.678,.563,.084,.105)
        ball('brass',x,2.654,.678,.041,.037,.039,7,4)
    take(10,'eastern scriptorium',(5.748,-2.313,.01),(6.713,.339,.826),
         where=lambda x,y,z,w,d,h,m:z<.79)
    # Slender cabinet doors and a sloping manuscript frame with a brass pencil lip.
    for f in sides:
        box('oak',5.873,-.925+.563*f,.401,.075,1.063,.574)
        box('wood',5.831,-.925+.563*f,.401,.022,.921,.493)
        ball('gold',5.784,-.925+.171*f,.441,.032,.037,.034)
    box('dark',6.243,-.955,.958,.382,.721,.049,pitch=-29)
    box('linen',6.241,-.956,.996,.336,.612,.021,pitch=-29)
    rod('brass',(6.034,-1.337,.901),(6.034,-.569,.901),.028,7)
    for j in range(7):
        xx=6.137+j*.029
        for f in sides:
            box('ink',xx,-.956+f*.147,1.011+(xx-6.241)*.555,.007,.184,.004,pitch=-29)
    # Move the original scriptorium's sheet and lamp to this grouped item.
    take(10,'eastern scriptorium',(5.748,-2.313,.791),(6.713,.339,1.44))
    item(13)
    book_cover(6.248,-1.972,.795,.345,.361,.112,'wine')
    item(17)
    x,y=5.966,-1.388
    cyl('brass',x,y,.891,.061,.191,9,.078)
    for h in (.823,.956,.984):cyl('gold',x,y,h,.081,.014,9)
    for j in range(4):
        q=-.087+.059*j
        u=x+q; v=y+q
        rod('brass',(x,y,.914),(u,v,1.329),.009,4)
        for f in sides:
            rod('linen',(x+q*.29+f*.01,y+.29*q,1.045),(u+.037*f,v,1.217),.009,4,.018)
            rod('linen',(u+.037*f,v,1.217),(x+q*1.26,y+q*1.26,1.357),.018,4,.002)

    item(16)
    x,y=-2.999,1.784
    cyl('clay',x,y,2.319,.121,.303,9,.213)
    cyl('brass',x,y,2.458,.223,.037,10)
    for j in range(6):
        a=j*pi/3
        u,v=x+.251*cos(a),y+.253*sin(a)
        rod('fern',(x,y,2.422),(u,v,2.584),.014,4)
        for i in range(9):
            h=2.585-i*(.049+.016*(j%3))
            rod('fern',(u,v,h),(u+.092*cos(i),v+.063*sin(i),h-.09),.024,4,.012)
            ball('sage' if i%2 else 'leaf',u+.074*cos(i),v+.063*sin(i),h-.054,.068,.07,.081,6,3)
    item(18)
    x,y=5.996,-2.883
    box('dark',x,y,.507,1.247,.625,1.013)
    for k in sides:
        u=x+k*.286
        box('oak',u,y-.307,.519,.548,.071,.787)
        box('wood',u,y-.341,.519,.438,.053,.671)
        diamond('brass',u,y-.381,.511,.129)
        ball('gold',u,y-.399,.511,.044,.028,.044,6,4)
        box('brass',x+k*.599,y,.539,.038,.672,1.035)
        box('oak',x+k*.586,y,1.119,.065,.713,.227,roll=16)
    box('wood',x,y,1.043,1.18,.688,.062,roll=16)
    for j in range(-3,4):
        rod('paper',(x+j*.151,y-.311,1.037),(x+j*.151,y+.296,1.216),.073,9)
        rod('linen',(x+j*.151,y-.324,1.035),(x+j*.151,y-.292,1.044),.062,8)
        rod('dark',(x+j*.151,y-.325,1.033),(x+j*.151,y-.303,1.041),.019,8)
    block(x,y,.599,1.258,.661,1.198)

    take(11,'Painted saints',(-4.665,-4.121,.49),(-3.401,-4.,3.196))
    x,y,z=-4.02,-4.117,1.749
    # Enamel raven, brass beak and black leading over a pair of amber lights.
    for mat,pts in [('brass',[(-.447,-.531),(-.341,-.132),(.081,.223),(.416,.242),(.26,-.224)]),
                    ('navy',[(-.374,-.43),(-.201,-.087),(.15,.261),(.278,.187),(.181,-.129)]),
                    ('blue',[(-.285,-.207),(-.066,.269),(.111,.224),(.019,.046)]),
                    ('navy',[(.028,.216),(.141,.418),(.242,.412),(.323,.323),(.229,.168)]),
                    ('gold',[(.249,.37),(.433,.278),(.267,.287)])]:
        face(mat,[(x+u,y,z+v) for u,v in reversed(pts)])
        y-=.005
    ball('gold',x+.201,y,z+.331,.021,.013,.021)
    for f in sides:
        rod('brass',(x+.051*f,y,z-.077),(x+.079*f,y,z-.342),.018,5)
    box('brass',x,y,z-.339,.524,.026,.048)
    take(19,'Jewel-glass lancets',(-.843,7.02,.591),(.843,7.211,3.36))
    for s in sides:
        x=.976*s
        for q in sides:
            rod('trim',(x+.204*q,7.113,.892),(x+.204*q,7.113,2.286),.039)
            rod('trim',(x+.204*q,7.113,2.286),(x,7.113,2.747),.041)
        box('stainedAmber',x,7.139,1.613,.399,.032,1.443)
        face('stainedPearl',[(x-.206,7.121,2.315),(x+.206,7.121,2.315),(x,7.121,2.722)])
        for k in range(5):diamond('brass',x,7.106,1.098+.239*k,.123)
        box('stone',x,7.119,.884,.463,.121,.081)

def case(x,y,z,w,h,d,lid=True):
    box('dark',x,y,z+h*.5,w,d,h)
    for j in range(6):
        box('wood',x+(j-2.5)*w/6,y-d*.5,z+h*.5,w/6-.008,.031,h-.053)
    if lid:
        for j in range(8):
            a=(j+.5)*pi/8
            box('oak' if j%2 else 'wood',x,y+d*.5*cos(a),z+h+d*.272*sin(a),
                w,d*.193,.05,roll=-65+130*j/7)
    else:
        box('dark',x,y+d*.5,z+1.42*h,w,.08,h*.94,roll=-11)
        for i in range(5):
            u=x+w*(i-2)*.157
            rod('steel',(u,y-d*.39,z+h+.032),(u,y+d*.39,z+h+.041),.019,6)
            rod('oak',(u,y-d*.39,z+h+.041),(u,y-d*.147,z+h+.044),.04,7)
    for f in sides:
        for h0 in (.055,h-.018):box('iron',x,y+f*d*.51,z+h0,w+.044,.048,.056)
        u=x+f*w*.372
        box('iron',u,y,z+h*.459,.067,d+.061,h)
        if lid:
            for j in range(9):
                def p(k):return u,y+d*.516*cos(k*pi/9),z+h+(d*.285+.025)*sin(k*pi/9)
                rod('iron',p(j),p(j+1),.039,6)
        for j in range(3):
            ball('brass',u,y-d*.5-.048,z+.051+j*(h-.067)*.5,.025,.023,.025,6,3)
    box('brass',x,y-.5*d-.036,z+h-.098,.133,.039,.169)
    ball('coal',x,y-.5*d-.056,z+h-.113,.016,.017,.033,7,4)
    block(x,y,z+h*.636,w,d,1.272*h)

if level==7:
    take(1,'Firebrick chimney')
    take(1,'wrought copper hood')
    detail='Smithy | coal bin'
    take(13,detail,(-8.761,7.342,-.1),(-5.644,8.91,.971))
    x,y=-7.248,8.161
    for s in sides:
        box('oak',x,y+s*.733,.32,2.809,.06,.557)
        for j in range(8):
            u=x+(j-3.5)*.342
            box('wood',u,y+s*.76,.311,.322,.041,.552)
            for z in (.114,.511):ball('steel',u,y+s*.792,z,.019,.017,.019,6,3)
        for z in (.114,.511):box('iron',x,y+s*.777,z,2.82,.016,.055)
    take(2,detail)
    for z in (1.128,1.957):
        box('brass',-7.041,9.31,z,1.843,.072,.041)
    box('oak',-7.04,9.721,2.509,2.624,.46,.154)
    rod('brass',(-7.048,9.694,2.11),(-7.048,9.694,2.514),.034,7)
    detail='vise bench and grind'
    take(3,detail,(-8.87,-4.416,-.03),(-7.544,-3.27,1.349))
    crest(-8.031,-3.991,.887,.095)
    for j in range(15):
        a=j*2*pi/15
        rod('wood',(-8.031+.448*cos(a),-3.851+.448*sin(a),.04),(-8.031+.351*cos(a),-3.851+.351*sin(a),.516),.018,5)
    take(4,detail,(-7.04,-3.042,-.03),(-5.614,-1.717,1.43))
    rod('iron',(-6.096,-2.434,.704),(-6.096,-2.434,.321),.026)
    rod('wood',(-6.096,-2.434,.321),(-5.906,-2.434,.321),.041)
    for f in sides:
        rod('wood',(-6.393+.236*f,-2.845,.086),(-6.393+.236*f,-2.441,.703),.043,5)
        box('wood',-6.393+.236*f,-2.441,.083,.152,.96,.086)
    take(6,detail)
    # Braced bench front and working screw vise.
    box('oak',-10.915,-2.814,.201,3.17,1.019,.134)
    box('iron',-10.76,-3.424,.799,.494,.307,.219)
    box('steel',-10.76,-3.521,.941,.504,.097,.116)
    rod('steel',(-10.76,-3.541,.788),(-10.76,-3.727,.788),.073)
    rod('steel',(-10.858,-3.729,.512),(-10.657,-3.729,1.069),.017,6)

    take(5,'tempering trough',(-12.04,-8.736,-.1),(-7.175,-6.898,1.063))
    for s in sides:
        box('trim',-9.598,-7.796+s*.639,.656,4.071,.212,.057)
        box('trim',-9.598+s*1.937,-7.796,.656,.21,1.074,.057)

    hall='fluted plate harness'
    take(7,hall,(5.654,8.983,-.2),(6.764,9.899,2.522))
    take(7,'trophy shield',(5.654,8.983,-.2),(6.764,9.899,2.522))
    for s in sides:
        for i in range(3):
            u=6.239+s*(.325+.021*i)
            cyl('steel',u,9.455,1.636-i*.068,.151,.053,9,.147)
            cyl('brass',u,9.455,1.603-i*.068,.153,.019,9)
        for j in range(4):
            ball('brass',6.239+s*.147,9.328,.471+j*.064,.019,.017,.019,6,3)
    take(8,hall,(5.774,7.07,-.2),(8.19,7.849,2.567))
    take(9,hall,(9.217,8.297,-.2),(12.168,9.073,3.091))
    for j in range(0,9,2):
        x=10.658+2.724*((j+.5)/9-.5)*.877
        y=8.548;z=2.244+.106*(j%4)
        for s in sides:
            # Winged axe blades with broadened polished edges.
            shape=[(.025,-.15),(.089,-.074),(.154,-.139),(.171,.136),(.085,.074),(.027,.132)]
            for t in sides:
                face('steel',[(x+s*u,y+t*.014,z+h) for u,h in shape][::s*t])
            rod('iron',(x+s*.154,y,z-.139),(x+s*.171,y,z+.136),.015,5)
    take(19,hall,(8.803,9.784,.291),(12.233,10.328,3.294))
    take(19,'trophy shield',(8.803,9.784,.291),(12.233,10.328,3.294))
    box('oak',10.514,10.255,1.842,3.395,.062,2.712)
    for z in (.541,1.743,3.143):box('brass',10.514,10.195,z,3.391,.101,.036)

    item(10)
    x,y,z=-3.161,10.061,2.619
    for i,(m,r) in enumerate([('gold',.506),('blue',.461)]):
        profile=[(0,-.58),(.401,-.312),(.511,.428),(0,.587),(-.511,.428),(-.401,-.312)]
        for j,p in enumerate(profile):
            q=profile[(j+1)%len(profile)]
            face(m,[(x,y-.045-i*.026,z),(x+p[0]*r*2,y-.029*i,z+p[1]*r*2),
                    (x+q[0]*r*2,y-.029*i,z+q[1]*r*2)])
    crest(x,y-.083,z,.364)
    box('oak',x,y+.13,z,.36,.309,.718)

    bow='ash bows and quivers'
    take(23,bow,(9.279,-2.078,.526),(12.792,-1.979,1.014))
    take(23,'wrapped grips',(9.279,-2.078,.526),(12.792,-1.979,1.014))
    take(11,bow,(9.279,-2.078,1.03),(12.792,-1.979,2.98))
    take(11,'wrapped grips',(9.279,-2.078,1.03),(12.792,-1.979,2.98))
    for s in sides:
        u=10.997+s*.903
        box('oak',u,-2.084,1.586,.118,.073,2.617)
        cyl('brass',u,-2.084,2.948,.097,.189,7,.013)
        for j in range(4):rod('gold',(u,-1.967,.822+j*.517),(u,-2.22,.822+j*.517),.031)
    take(24,bow,(8.222,-6.219,.901),(10.353,-6.143,.971))
    take(24,'wrapped grips',(8.222,-6.219,.901),(10.353,-6.143,.971))
    take(22,bow,(8.129,-6.454,-.01),(11.929,-5.186,1.421))
    take(22,'wrapped grips',(8.129,-6.454,.901),(11.929,-5.186,.991))
    item(12)
    x,y=11.499,-5.655
    cyl('oak',x,y,1.328,.121,.875,12,.182)
    for h,r in ((.92,.131),(1.712,.189),(1.747,.189)):cyl('gold',x,y,h,r,.025,12)
    for j in range(9):
        a=j*2*pi/9
        u,v=x+.155*cos(a),y+.155*sin(a)
        rod('wood',(x+.083*cos(a),y+.083*sin(a),1.243),(u,v,2.091),.011,5)
        rod('linen',(u-.01*cos(a),v-.01*sin(a),1.96),(u+.018*cos(a),v+.018*sin(a),2.063),.022,4,.034)
    for f in sides:
        rod('dark',(x+.145,y,1.627),(x+.379,y,1.303),.036,6)
        rod('dark',(x+.379,y,1.303),(x+.122,y,.951),.036,6)

    item(14)
    for s in sides:
        rod('iron',(-11.817,-3.216+.074*s,.934),(-11.432,-3.204,.935),.018,6)
        rod('iron',(-11.432,-3.204,.935),(-11.251,-3.204-.083*s,.935),.021,6)
        rod('steel',(-11.251,-3.204-.083*s,.935),(-11.213,-3.204-.035*s,.938),.023,5)
    cyl('brass',-11.432,-3.204,.945,.034,.066,8)
    item(15)
    rod('oak',(-10.444,-3.202,.934),(-9.855,-3.164,.931),.032,8)
    box('iron',-9.861,-3.173,.962,.134,.308,.135,-5)
    for s in sides:box('steel',-9.86+.012*s,-3.172+.152*s,.962,.129,.044,.129,-5)
    item(16)
    x,y=-11.826,-6.423
    cyl('wood',x,y,.244,.204,.485,12,.263)
    cyl('glass',x,y,.493,.225,.013,12)
    for a,r in ((.044,.214),(.293,.245),(.458,.27)):cyl('iron',x,y,a,r,.036,12)
    for i in range(12):
        def p(k):return x+.264*cos(k*pi/12),y,.418+.272*sin(k*pi/12)
        rod('iron',p(i),p(i+1),.014,5)
    block(x,y,.277,.492,.492,.554)
    item(17);case(-10.224,-4.036,.022,.914,.405,.517,False)

    item(21)
    x,y=10.47,2.447
    box('oak',x,y,.761,2.057,.954,.158)
    for f in sides:
        for s in sides:turn('dark',x+s*.883,y+f*.359,.005,.706,.069)
    box('wine',x+.29,y,.855,.466,1.045,.022)
    box('wine',x+.29,y-.524,.611,.466,.021,.506)
    crest(x+.29,y-.54,.534,.174)
    block(x,y,.423,2.057,.953,.846)
    item(20)
    x,y=10.034,2.477
    cyl('steel',x,y,.904,.231,.133,12,.161)
    ball('steel',x,y,1.105,.186,.181,.233,12,7)
    cyl('brass',x,y,1.151,.198,.029,12)
    box('coal',x,y-.176,1.133,.254,.024,.031)
    for j in range(-2,3):box('iron',x+.036*j,y-.177,1.054,.016,.021,.097)
    rod('brass',(x,y-.188,1.053),(x,y-.175,1.258),.016)
    item(18)
    x,y,z=10.747,2.44,.888
    cyl('brass',x,y,z,.344,.045,16)
    cyl('iron',x,y,z+.034,.314,.041,16)
    ball('brass',x,y,z+.05,.115,.115,.104,10,5)
    for j in range(8):
        a=j*pi/4
        rod('brass',(x,y,z+.06),(x+.268*cos(a),y+.268*sin(a),z+.06),.013,5)
        ball('gold',x+.268*cos(a),y+.268*sin(a),z+.063,.022,.022,.016,6,3)
    take(25,'Muster shield',(-1.67,-5.577,-.096),(1.137+0.54,-1.672,.122))
    face('shade',[(-1.31,-1.918,.012),(-1.31,-3.512,.012),(-1.02,-4.339,.012),
                  (0,-5.166,.012),(1.02,-4.339,.012),(1.31,-3.512,.012),(1.31,-1.918,.012)])
    take(27,'Weapons store',(-4.054,10.281,-.048),(-3.982,10.394,3.501),where=lambda x,y,z,w,d,h,m:d>.26)
    for i in range(8):
        a=i*pi*.25
        rod('trim',(-4.024+.138*cos(a),10.34+.138*sin(a),2.93),(-4.024+.317*cos(a),10.34+.317*sin(a),3.39),.038,6)
    item(26)
    x,y=-5.08,-3.331
    for i in range(11):
        b=(i-5)*.116
        h=1.828+.593*(1-(b/.671)**2)
        box('wood' if i%3 else 'oak',x,y+b,h*.5,.054,.111,h)
    for s in sides:
        box('trim',x,y+.715*s,.903,.257,.149,1.816)
        box('iron',x+.043,y,1.003+s*.591,.039,1.243,.077)
        for j in range(7):
            def pt(i):
                a=i*pi/14
                return x,y+s*.715*cos(a),1.799+.715*sin(a)
            rod('trim',pt(j),pt(j+1),.11,8)
    ball('brass',x+.102,y+.402,.968,.069,.053,.076)

if level==8:
    take(1,'East | brass swivel ballista')
    take(1,'East | bronze ballista windlass',where=lambda x,y,z,w,d,h,m:z<.362)
    take(13,'East | bronze ballista windlass')
    x,y,z=5.851,3.203,.936
    for i in range(9):
        rod('linen',(x,y-.166+.037*i,z),(x,y-.14+.037*i,z),.068,8)
    src='East | crenellated sentry'
    take(4,src,(2.217,-2.095,-.1),(3.621,-1.904,3.078))
    take(6,src,(5.814,-3.172,.06),(6.594,-2.486,1.257))
    for s in sides:
        x,y=6.194+.262*s,-2.845
        rod('brass',(x,y+.219,1.107),(6.194,y+.219,1.322),.041)
        rod('oak',(x,y-.193,.494),(x,y-.193,.802),.037)
        rod('wood',(x,y-.193,.802),(x,y+.236,.802),.044)
    crest(6.194,-2.676,.805,.164)
    take(7,'Dispatch | lancet',(2.058,3.135,.01),(4.231,4.216,1.43))
    take(8,'Dispatch | lancet',(4.852,2.178,.002),(7.815,4.721,.038))
    take(5,'Dispatch | lancet',(8.077,1.47,0),(9.146,2.429,1.531))
    take(14,'Blue stone routes',(-4.52,-.711,-.05),(-1.51,.732,.054))
    take(14,'double gold ribbon',(-4.52,-.711,-.05),(-1.51,.732,.054))
    take(18,'Gate finials',(-5.906,-5.53,.902),(-5.021,-4.82,2.147))
    take(20,'Quartermaster | lancet',(-4.193,4.823,.0),(-1.747,5.304,3.374))
    item(21)
    case(2.716,-3.638,.018,1.107,.461,.584)

    # Round feeder tower overlooking the west bridge, outside the stair apron.
    x,y=-18.819,-6.83
    item(12)
    for h,r,d,t,m in [(0,1.219,.212,1.146,'trim'),(.212,1.146,.419,.968,'stone'),
                      (.626,.968,2.852,.873,'stone'),(3.475,.881,.389,1.118,'shade'),
                      (3.852,1.137,.363,1.137,'stone'),(4.213,1.183,.117,1.181,'trim')]:
        cyl(m,x,y,h+d*.5,r,d,18,t)
    for k in range(12):
        a=pi*k/6
        u,v=x+1.034*cos(a),y+1.034*sin(a)
        box('stone',u,v,4.564,.287,.393,.512,30*k)
        box('trim',u,v,4.86,.342,.428,.101,30*k)
        if k%3==0:
            box('coal',x+.928*cos(a),y+.928*sin(a),2.175,.062,.118,.845,30*k)
            box('trim',x+.928*cos(a),y+.928*sin(a),1.751,.112,.279,.101,30*k)
        rod('trim',(x+.934*cos(a),y+.934*sin(a),3.297),(u,v,3.933),.094,7,.127)
    for h in range(1,9):cyl('shade',x,y,.626+.319*h,.991-.011*h,.013,18)
    block(x,y,2.186,2.039,2.037,4.372)

    item(3)
    cyl('brass',x,y,5.441,.053,2.224,9)
    cyl('gold',x,y,6.666,.106,.231,8,.01)
    for k in range(12):
        def p(i,f):
            t=i/12
            return x+1.727*t,y+.087*sin(i*.65),6.019+(.51-.508*t)*f+.091*cos(i*.55)
        face('blue',[p(k,-1),p(k+1,-1),p(k+1,1),p(k,1)])
        for s in sides:rod('gold',p(k,s),p(k+1,s),.022,5)
    # A beacon, flag and crest at the opposite end of the garden walls.
    item(2)
    x,y=11.752,7.823
    cyl('iron',x,y,.133,.449,.233,12,.241)
    turn('iron',x,y,.225,.617,.19)
    cyl('iron',x,y,.913,.266,.328,12,.594)
    for h in (1.052,1.404):loop('gold',x,y,h,.565,.049,n=12)
    for i in range(12):
        a=i*pi/6
        u,v=x+.563*cos(a),y+.563*sin(a)
        rod('iron',(u,v,1.049),(u,v,1.459),.041,6)
        rod('amber',(x+.31*cos(a),y+.31*sin(a),1.089),
            (x+.45*cos(a+.31),y+.378*sin(a+.31),1.663+.216*cos(i*3)),.174,6,.008)
    cyl('flame',x,y,1.565,.352,1.024,11,.019)
    block(x,y,.746,.945,.946,1.492)

    item(15)
    x,y=9.169,3.316
    rod('brass',(x,y,2.465),(x,y,3.221),.033)
    rod('brass',(x,y,3.217),(x,y-.223,3.217),.039)
    rod('gold',(x-.692,y-.217,3.23),(x+.692,y-.217,3.23),.036,7)
    for j in range(16):
        def p(k,t):
            a=k/16-.5
            return x+1.163*a,y-.217-.082*cos(k*pi/2),3.225-t*(1.248+.672*abs(a))
        face('navy',[p(j,0),p(j,1),p(j+1,1),p(j+1,0)])
        rod('gold',p(j,1),p(j+1,1),.017,5)
    # Brass house bird on the hanging banner, including the raised beak and wing.
    for yy in (-.316,-.118):
        for m,pts in [('gold',[(-.36,-.35),(-.16,-.033),(-.031,.141),(.128,.168),
                              (.18,.306),(.287,.319),(.425,.233),(.279,.215),(.197,.02),
                              (.062,-.082),(-.106,-.123)]),
                      ('brass',[(-.267,-.176),(-.023,.131),(.09,.111),(.039,.01)])]:
            vertices=[(x+a,y+yy+(.006 if m=='gold' else 0),2.55+b) for a,b in pts]
            face(m,vertices if yy>-.2 else vertices[::-1])
        ball('navy',x+.243,y+yy,2.809,.016,.012,.016,6,3)
    for s in sides:
        rod('gold',p(0 if s<0 else 16,0),p(0 if s<0 else 16,1),.02,5)
        rod('brass',(x+s*.257,y-.217,3.212),(x+s*.257,y-.217,3.121),.038)
    item(16)
    x,y=-8.406,3.413
    cyl('oak',x,y,.309,.376,.604,12,.456)
    for h,r in [(.082,.403),(.527,.467)]:cyl('iron',x,y,h,r,.066,12)
    cyl('dark',x,y,1.078,.113,1.005,8,.051)
    for k in range(18):
        a=k*2.4
        u,v=x+.367*cos(a),y+.378*sin(a)
        h=1.363+k*.045
        rod('oak',(x,y,1.093),(u,v,h),.036,5,.014)
        ball('leaf' if k%3 else 'green',u,v,h,.247,.255,.269,7,4)
        if k%3==1:ball('bread',x+.564*cos(a),y+.574*sin(a),h-.113,.084,.081,.089,6,3)
    block(x,y,.701,.857,.849,1.402)

    # Marble crossing set into the runner immediately before the west turn.
    item(9)
    x,y=-12.644,0.
    for j,(m,r) in enumerate([('brass',1.316),('gold',1.271),('navy',1.196),('blue',1.122)]):
        cyl(m,x,y,.044+.004*j,r,.008,8)
    for i in range(8):
        a=i*pi/4
        for s in sides:
            face('gold' if s>0 else 'brass',[(x,y,.067),(x+1.047*cos(a),y+1.047*sin(a),.067),
                 (x+.373*cos(a+s*pi/8),y+.373*sin(a+s*pi/8),.067)][::s])
    item(10)
    x,y=-19.816,-3
    for f in sides:
        v=y+f*2.019
        for j in range(9):
            box('stone' if j%2 else 'trim',x,v,.187+j*.371,.731,.608,.368)
        for h in (.136,.47,3.224,3.411):
            box('trim',x,v,h,.889,.784,.129)
        for s in sides:cyl('brass',x+.342*s,v,1.84,.066,2.997,8)
        cyl('stone',x,v,3.877,.271,.941,8,.189)
        cyl('trim',x,v,4.511,.211,.417,8,.002)
        block(x,v,1.751,.745,.707,3.502)
        for j in range(10):
            def pt(i,s=0):
                t=i/10
                return x+s*.217,y+f*2.012*(1-t*t),3.339+t*2.017
            rod('trim',pt(j),pt(j+1),.267,8)
            for s in sides:rod('brass',pt(j,s),pt(j+1,s),.087,6)
    cyl('trim',x,y,5.486,.224,.411,8)
    cyl('gold',x,y,5.894,.171,.437,8,.002)
    item(17)
    x,y=-18.679,-1.258
    for h,w,d,m in [(0,.742,.167,'stone'),(.166,.589,.911,'trim'),(1.07,.722,.138,'stone'),(1.204,.811,.067,'trim')]:
        box(m,x,y,h+d*.5,w,w,d)
    for f in sides:
        box('shade',x,y+.303*f,.604,.387,.034,.567)
        box('stone',x+.303*f,y,.604,.034,.389,.567)
        crest(x,y+.327*f,.598,.194)
    block(x,y,.641,.72,.721,1.282)
