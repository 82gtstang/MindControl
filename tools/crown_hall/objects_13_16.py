"""Isolate the existing upper works and furnish the garden, shops, treasury and hall."""
from math import tau
palette.update(lapis='172e70',pearl='f0dfbd',moss='315845',bronze='a06431',
               cabochon='1b87b2',ruby='bd1845',sapphire='2547cb',rose='dd7085',
               jade='198966',mauve='9865ce',satin='d3a75e', citrine='ffd056')
def ring(m,x,y,z,r,t,n=16,flip=False):
    def pt(i):
        a=tau*i/n
        return (x+r*cos(a),y,z+r*sin(a)) if flip else (x+r*cos(a),y+r*sin(a),z)
    for i in range(n):rod(m,pt(i),pt(i+1),t,5)
def turn(x,y,z,profile,n=12):
    for (a,w,_),(b,v,col) in zip(profile,profile[1:]):
        cyl(col,x,y,z+(a+b)*.5,w,b-a,n,v)
def petal(x,y,z,r,m='gold',flat=True,N=8):
    ps=[]
    for i in range(N*2):
        a=pi*i/N
        R=r*(.3 if i%2 else 1)
        ps.append((x+R*cos(a),y+R*sin(a) if flat else y,z if flat else z+R*sin(a)))
    for i in range(len(ps)):face(m,[(x,y,z),ps[i-1],ps[i]])
def jewel(x,y,z,r,col):
    ball('gold',x,y,z,r*1.19,r*.62,r*1.28,8,4)
    ball(col,x,y-r*.38,z,r,r*.62,r*1.05,7,4)
def petalbox(x,y,z,w,d,h):
    solid('trim',x,y,z+.5*h,w,d,h)
    for dz in (.05,h-.044):
        box('marble',x,y,z+dz,w+.096,d+.09,.09)
    for j in range(5):
        u=x+w*(j-2)*.189
        ball('moss',u,y,z+h,.157*w,.56*d,.29,7,4)
        for i in range(3):
            a=2.4*j+2.094*i
            v=u+.092*w*cos(a);b=y+.38*d*sin(a);c=z+h+.23+.065*sin(7*a)
            for k in range(5):
                ball(('rose','pearl','mauve')[i],v+.06*cos(k*tau/5),b+.06*sin(k*tau/5),c,.061,.066,.046,5,3)
            ball('citrine',v,b,c+.041,.041,.042,.037,5,3)
def piano(x,y):
    # Short grand with a moulded tail, raised lid and a visible wire bed.
    contour=[(-1.01,-.74),(1.01,-.74),(1.01,-.11),(.93,.18),(.64,.36),(.24,.48),(.036,.61),(-.109,1.13),(-.238,1.43),(-.5,1.56),(-.86,1.48),(-1.01,1.29)]
    def rim(z,slope):
        return [(x+u,y+v,z+slope*(u+1.01)) for u,v in contour]
    for bottom,top,slope,c in [(.71,1.052,0,'ebony'),(.71,.741,0,'gold'),(1.048,1.086,0,'gold'),(1.102,1.189,.587,'ebony'),(1.181,1.199,.587,'gold')]:
        low=rim(bottom,slope);high=rim(top,slope)
        for j in range(len(low)):
            face(c,[low[j-1],low[j],high[j],high[j-1]])
        if c=='ebony':face(c,list(reversed(low)))
        if slope and c=='gold':face('ebony',high)
    rod('gold',(x+.79,y-.4,1.04),(x+.79,y-.4,2.181),.023,8)
    for j in range(31):
        u=x-.924+j*.061
        rod('brass',(u,y-.59,.827),(u,y+(1.34 if j<12 else .43-(j-12)*.029),.854),.008,5)
    box('ebony',x,y-.882,.748,2.04,.39,.159)
    for j in range(28):
        u=x-.923+j*.0683
        box('ivory',u,y-.906,.843,.066,.302,.037)
        if j%7 not in (2,6):box('black',u+.034,y-.858,.88,.033,.18,.041)
    for s in (-1,1):
        box('ebony',x+.985*s,y-.884,.843,.074,.381,.18)
        jewel(x+.986*s,y-1.08,.841,.032,'sapphire')
    for u,v in [(-.89,-.644),(.89,-.644),(-.636,1.231)]:
        turn(x+u,y+v,0,[(0,.09,''),(.052,.09,'gold'),(.57,.055,'ebony'),(.64,.095,'gold'),(.726,.11,'ebony')])
    box('ebony',x,y-.49,.394,.14,.144,.642)
    for i in (-1,0,1):box('gold',x+.068*i,y-.644,.092,.05,.244,.052)
    block(x,y-.28,.51,2.,1.57,1.02);block(x-.457,y+.905,.51,1.097,1.204,1.02)
    solid('ebony',x,y-1.529,.453,.852,.45,.112)
    for i in (-1,1):
        for j in (-1,1):cyl('ebony',x+i*.36,y-1.529+j*.159,.22,.043,.45)
    box('navy',x,y-1.529,.523,.847,.44,.076)
    block(x,y-1.529,.236,.86,.45,.472)
def chaise(x,y):
    solid('oak',x,y,.424,2.423,.863,.156)
    solid('navy',x,y+.352,.844,2.45,.185,1.052)
    for s in (-1,1):
        for t in (-1,1):
            turn(x+s*1.037,y+t*.301,0,[(0,.081,''),(.068,.079,'gold'),(.28,.047,'oak'),(.38,.108,'brass')])
        box('blue',x+.524*s,y-.065,.592,1.039,.681,.189)
        box('blue',x+s*1.14,y,.78,.156,.815,.527)
        rod('gold',(x+s*1.143,y-.43,1.01),(x+s*1.143,y+.387,1.01),.046,9)
        for i in range(6):
            u=i/5
            rod('gold',(x+1.2*u*s,y+.256,1.392-.112*u*u),(x+1.2*(u+.2)*s,y+.256,1.392-.112*(u+.2)**2),.031)
        for j in range(3):ball('gold',x+s*(.167+.333*j),y+.249,1.01,.029,.025,.029)
    item(13)
    # Embroidered front and piped edge share the pitch of the tilted cushion.
    def tuft(u,v):
        return (x-.774+u*cos(.21)-v*sin(.21),y-.086+v*.218,.949+u*sin(.21)+v*cos(.21))
    box('satin',x-.774,y+.015,.949,.464,.19,.497,0,-12,-12)
    for i in range(16):
        a=i*pi/8;b=a+pi/8
        def tip(t,r):return tuft(r*cos(t),r*sin(t))
        face('navy',[tuft(0,0),tip(a,.071 if i%2 else .183),tip(b,.183 if i%2 else .071)])
    for s in (-1,1):
        rod('gold',tuft(-.225,.244*s),tuft(.225,.244*s),.012,6)
        rod('gold',tuft(.225*s,-.244),tuft(.225*s,.244),.012,6)
        a,b,c=tuft(.225*s,-.244)
        rod('gold',(a,b,c),(a,b,c-.063),.01,5,.026)
    item(7)
    box('navy',x+.784,y+.017,.922,.509,.215,.478,0,14,-18)
    petal(x+.78,y-.106,.922,.169,'gold',False,6)
def wings():
    take(2,'Courtyard | Potted citrus (-1, -1, 0)')
    # Distinct leaf sprays, vein ridges and hanging fruit on the entry topiary.
    x,y,k=-9,-10.8,1.51
    ring('brass',x,y,.085,.586,.041)
    ring('gold',x,y,.825,.776,.031)
    for i in range(6):
        a=i*2.4
        u=x+k*.45*cos(a);v=y+k*.45*sin(a);z=k*(1.63+i*.16)
        for j in range(15):
            t=a+2.39996*j;d=(j-7)/8
            r=.669*sqrt(1-d*d)
            b=u+r*cos(t);c=v+r*sin(t);h=z+d*.71
            def leaf(l,w,H):
                return (b+cos(t)*l-sin(t)*w,c+sin(t)*l+cos(t)*w,h+H)
            A=leaf(-.185,0,-.067);B=leaf(.073,-.124,.075)
            C=leaf(.341,0,.184*sin(5*t));D=leaf(.073,.124,.075)
            E=leaf(.087,0,.162)
            m=('moss','laurel','leaf','boxwood')[j%4]
            poly(m,[A,B,C,D,E],[(0,1,4),(1,2,4),(2,3,4),(3,0,4),(3,2,1,0)])
        for j in range(3):
            t=a+1.65*j
            b=u+.68*cos(t);c=v+.68*sin(t);h=z-.143-.17*sin(3*t)
            ball('ed8c18',b,c,h,.159,.157,.172,9,5)
            rod('moss',(b,c,h+.147),(u,v,z+.102),.018,5)
    take(3,'Clipped parterre and reflecting pool')
    take(4,'Marble courtier 3',hi=(253,53.8,10))
    # A folded mantle, circlet and carved face on the central musician.
    for i in range(12):
        a=i*pi/6
        rod('pearl',(249+.48*cos(a),52+.48*sin(a),4.914),(249+1.08*cos(a),52+1.08*sin(a),2.72),.083,6,.163)
    ball('marble',249,51.538,6.46,.099,.108,.141)
    ring('gold',249,52,6.768,.46,.063)
    for s in (-1,1):
        ball('stone',249+s*.19,51.595,6.593,.081,.041,.045)
        ball('marble',249+s*.42,51.98,6.239,.133,.172,.39)
    item(1);piano(259.6,96.6)
    item(7);chaise(255.89,97.64)
    item(8)
    x,y=255.9,96.28
    solid('walnut',x,y,.519,1.56,.732,.107)
    for s in (-1,1):
        box('brass',x+.701*s,y,.579,.021,.685,.02)
        for t in (-1,1):
            turn(x+.648*s,y+.27*t,0,[(0,.063,''),(.088,.052,'brass'),(.39,.039,'wood'),(.466,.076,'gold')])
    block(x,y,.254,1.52,.72,.508)
    turn(x,y,.572,[(0,.117,''),(.145,.154,'gold'),(.352,.083,'ivory'),(.374,.108,'gold')])
    for j in range(11):
        a=tau*j/11
        rod('green',(x,y,.91),(x+.213*cos(a),y+.213*sin(a),1.177+.091*sin(4*a)),.012)
        ball('rose' if j%3 else 'linen',x+.213*cos(a),y+.213*sin(a),1.177+.091*sin(4*a),.089,.086,.089)
    take(9,'Pier and royal standard (1, 1)',where=lambda x,y,z,w,d,h,m:y<5.65)
    take(10,'Lift knotwork')
    for k in range(8):
        a=k*pi/4
        def p(r,t=0):return (r*cos(a)-t*sin(a),r*sin(a)+t*cos(a),.073)
        face('gold',[p(3.04),p(3.43,-.145),p(4.738),p(3.43,.145)])
    take(12,'Orange trees (-1, 0)',(-265,2,-1),(-261,8,3))
    for i in range(14):
        a=tau*i/14
        x=-263+cos(a);y=5+2.273*sin(a)
        rod('moss',(x,y,1.42),(x,y,1.806),.026)
        for k in range(6):
            t=tau*k/6
            ball('rose' if i%3 else 'ruby',x+.138*cos(t),y+.138*sin(t),1.795,.119,.121,.108,6,4)
        ball('citrine',x,y,1.831,.094,.096,.086,6,4)
    item(5);petalbox(-253.18,-4.826,0,2.402,1.105,.658)
    item(6)
    x,y=-249,-4.826
    solid('marble',x,y,.486,3.06,.734,.172)
    for s in (-1,1):
        solid('trim',x+1.193*s,y,.217,.354,.687,.438)
        for v in (-.277,.277):
            rod('gold',(x-1.507,y+v,.58),(x+1.507,y+v,.58),.015)
        jewel(x+1.196*s,y-.351,.229,.121,'jade')
    item(14)
    x,y=255.85,101.
    solid('stone',x,y+.541,1.733,3.108,.292,3.46)
    for s in (-1,1):
        solid('trim',x+s*1.288,y,.92,.501,.825,1.833)
        jewel(x+s*1.288,y-.454,1.481,.136,'sapphire')
    solid('trim',x,y,1.884,3.268,1.017,.25)
    solid('coal',x,y,.095,2.319,.949,.19)
    box('navy',x,y+.314,2.713,2.718,.123,1.332)
    petal(x,y+.238,2.715,.537,'gold',False)
    for j in range(6):
        u=x-.735+.286*j
        rod('oak',(u,y-.34,.31),(u+.121,y+.25,.284),.118)
        cyl('flame',u,y,.55,.14,.63+.21*sin(j*8),6,.011)
    take(15,'Pier and royal standard (1, 1)',lo=(12.5,5.83,7.32))
    for h,r in [(7.362,.797),(7.479,.758),(8.746,.217),(9.094,.084)]:ring('brass',13,6,h,r,.043)
    for j in range(8):
        a=j*pi/4
        rod('brass',(13+.782*cos(a),6+.782*sin(a),7.362),(13+.043*cos(a),6+.043*sin(a),9.119),.029,6)
        a+=pi/8
        ball('sapphire',13+.61*cos(a),6+.61*sin(a),7.706,.089,.089,.121,8,4)
    ball('gold',13,6,9.236,.138,.138,.157)
    item(16)
    # Standalone cloister rail behind the planting, well clear of the bridge lane.
    x,y=-249.,15.61
    solid('trim',x,y,.139,9.904,.462,.278)
    solid('trim',x,y,1.415,9.996,.448,.21)
    block(x,y,.749,9.98,.417,1.5)
    for j in range(-6,7):
        turn(x+.78*j,y,.275,[(0,.185,''),(.157,.114,'marble'),(.595,.073,'stone'),(.725,.113,'trim'),(1.04,.181,'marble')],8)
    item(18)
    for k,mat,h,w in [(0,'blue',.972,.573),(1,'brass',.981,.049),(2,'brass',.981,.049)]:
        box(mat,188,54.59+(k==1)*.224-(k==2)*.224,h,7.204,w,.011)
    for i in range(7):petal(188+(i-3)*.83,54.59,.99,.184)
def arcade():
    # New stock on the counters is sized for this arcade, not the full width of the hall.
    x,y=-8.91,6.86
    take(1,'Silks stall -8',(-9.20,6.49,1.035),(-8.62,7.3,1.689))
    # Roll of embroidered silk resting on the stack, selvedge carried across both ends.
    rod('cabochon',(x-.316,y,1.747),(x+.316,y,1.747),.116,18)
    for s in (-1,1):
        rod('brass',(x+s*.331,y,1.747),(x+s*.319,y,1.747),.108,16)
        rod('dark',(x+s*.333,y,1.747),(x+s*.337,y,1.747),.038,10)
        rod('gold',(x+s*.263,y,1.747),(x+s*.289,y,1.747),.118,16)
    for j in range(7):petal(x+.073*(j-3),y-.118,1.747,.037,'gold',False,5)
    take(2,'Silks stall -8',(-10.92,6.1,.054),(-6.92,7.6,1.029))
    take(3,'Jewels stall 2.',(1.78,6.45,1.034),(2.32,7.18,1.765))
    turn(2.05,6.86,1.664,[(0,.285,''),(.08,.168,'wine'),(.17,.138,'velvet'),(.19,.135,'gold')])
    jewel(2.05,6.574,1.231,.077,'ruby')
    take(4,'Perfumer stall -3',(-3.71,6.52,1.034),(-3.15,7.23,1.96))
    jewel(-3.43,6.602,1.28,.09,'cabochon')
    ring('gold',-3.43,6.86,1.378,.251,.012)
    item(5)
    # Copper still, finial, bent cooling worm, and the receiving vessel.
    x,y=-5.811,7.973
    turn(x,y,0,[(0,.27,''),(.12,.322,'brass'),(.21,.246,'coal'),(.62,.321,'bronze'),(.84,.349,'brass'),(.95,.343,'gold'),(1.03,.276,'bronze'),(1.14,.354,'bronze'),(1.36,.137,'bronze'),(1.49,.086,'gold')],18)
    path=[(0,1.46),(.029,1.61),(.109,1.67),(.215,1.673),(.356,1.61),(.413,1.48),(.417,.76),(.511,.67),(.696,.635),(.77,.573),(.77,.483)]
    for (a,b),(u,v) in zip(path,path[1:]):rod('bronze',(x+a,y,b),(x+u,y,v),.035,8)
    for h in (.151,.697,1.107):ring('gold',x,y,h,.321,.016)
    turn(x+.77,y,0,[(0,.119,''),(.224,.182,'brass'),(.31,.192,'gold'),(.376,.068,'bronze'),(.435,.076,'gold')])
    block(x+.295,y,.691,1.337,.617,1.382)
    take(6,'Perfumer stall -3',(-3.69,5.559,3.05),(-3.17,5.93,6.36))
    take(7,'Silks stall -8',where=lambda x,y,z,w,d,h,m:z>3.231 or (5.8<y<6.221 and z>.07 and x<-6.62) or (5.8<y<6.221 and z>.07 and x>-11.18))
    take(8,'Citron tree -15.96')
    item(9)
    x,y=-13.48,13.88
    solid('trim',x,y,1.824,2.61,.53,3.648)
    box('cabochon',x,y-.283,1.743,2.401,.062,3.386)
    for s in (-1,1):
        for i in range(7):
            def arch(j):
                a=j/7
                return (x+s*1.16*(1-a*a),y-.362,2.139+1.348*a)
            rod('gold',arch(i),arch(i+1),.059,6)
        cyl('marble',x+s*1.158,y-.364,1.076,.117,2.15)
    for j in range(6):
        for k in range(5):
            petal(x+(k-2)*.4,y-.32,.774+.282*j,.13,'gold',False)
    turn(x,y-.437,0,[(0,.49,''),(.226,.292,'marble'),(.51,.24,'trim'),(.682,.873,'marble'),(.775,.892,'trim'),(.783,.823,'glass')],16)
    rod('gold',(x,y-.302,1.957),(x,y-.738,1.942),.083,8)
    rod('glass',(x,y-.738,1.945),(x,y-.755,.782),.039)
    ring('ivory' if 'ivory' in palette else 'pearl',x,y-.755,.787,.216,.009)
    block(x,y-.58,.393,1.69,1.32,.786)
    take(11,'Garden tea table',lo=(10.75,-5,1.028),hi=(12,-3.5,2))
    turn(11.36,-4.26,.979,[(0,.218,''),(.097,.433,'brass'),(.147,.471,'gold')],20)
    ball('citron',11.36,-4.26,1.261,.147,.16,.156)
    take(12,'Garden tea table',lo=(13,-7,0),hi=(14,-1,.93))
    for s in (-1,1):
        box('satin',13.69,-4.26+s*.62,1.016,.33,.682,.46,0,-10)
        petal(13.69,-4.26+s*.62,1.259,.157)
    take(10,'Garden tea table',(10,-6,.066),(12.76,-2,1))
    ring('gold',11.36,-4.26,.981,1.077,.027,36)
    for j in range(16):
        a=j*pi/8
        petal(11.36+.827*cos(a),-4.26+.827*sin(a),.981,.162,'cabochon',True,6)
    item(13)
    x,y=-7.36,8.154
    for s in (-1,1):
        turn(x+s*.759,y,0,[(0,.151,''),(.14,.094,'brass'),(2.261,.066,'wood'),(2.455,.139,'gold'),(2.682,.012,'brass')])
    rod('gold',(x-.767,y,2.348),(x+.767,y,2.348),.051)
    for j,m in enumerate(['sapphire','ruby','jade','wine','citrine','mauve']):
        u=x+(j-2.5)*.224
        rod(m,(u,y-.108,.464),(u,y-.108,2.378),.113,10)
        for z in (.55,.669,2.294):cyl('gold',u,y-.108,z,.114,.027)
    block(x,y-.052,1.201,1.603,.37,2.402)
    take(14,'Perfumer stall -3',(-2.384,6.52,1.033),(-1.83,7.23,1.981))
    jewel(-2.118,6.6,1.275,.079,'rose')
    item(15)
    x,y=8.824,7.291
    turn(x,y,1.03,[(0,.208,''),(.053,.091,'gold'),(.226,.046,'brass')])
    rod('brass',(x,y-.037,1.611),(x,y+.028,1.611),.386,24)
    rod('steel',(x,y-.041,1.611),(x,y-.05,1.611),.329,24)
    ring('gold',x,y-.047,1.611,.368,.025,22,True)
    for j in range(8):
        a=j*pi/4
        jewel(x+.381*cos(a),y-.05,1.611+.381*sin(a),.031,'sapphire')
    item(16)
    x,y=5.49,-11.241
    solid('oak',x,y,.511,1.101,.429,1.022)
    box('wine',x,y,1.059,1.157,.493,.079)
    for j,m in enumerate(['ruby','jade','sapphire','rose']):
        u=x+.263*(j-1.5)
        cyl('gold',u,y,1.131,.106,.069,8)
        ball(m,u,y,1.207,.088,.098,.112,8,4)
    for s in (-1,1):
        box('gold',x+s*.55,y,1.114,.046,.49,.068)
        box('gold',x,y+s*.236,1.114,1.114,.042,.062)
    take(17,'Citrus court fountain',hi=(20,15.002,9),lo=(-20,13,2.8))
    item(18)
    box('marble',7.65,1.77,.009,1.056,1.056,.012)
    box('cabochon',7.65,1.77,.015,.877,.877,.014)
    ring('gold',7.65,1.77,.027,.38,.018,16)
    petal(7.65,1.77,.035,.327,'pearl')
    take(19,'Perfumer stall -3',(-6.015,9,.05),(-.86,9.901,4.1))

def regalia(n,x,y,r,cloth):
    item(n)
    R=r*.558
    turn(x,y,1.30,[(0,R*.82,''),(.066,R*.93,'brass'),(.138,R,'gold'),(.31,R,'brass'),(.362,R*1.084,'gold')],24)
    ball(cloth,x,y,1.638,R*.97,R*.97,R*.84,16,8)
    for j in range(12):
        a=j*pi/6
        X=x+R*cos(a);Y=y+R*sin(a)
        ball('gold',X,Y,1.522,R*.145,R*.145,.094,7,4)
        ball('ruby' if j%2 else 'sapphire',X+.044*cos(a),Y+.044*sin(a),1.523,R*.102,R*.102,.068,7,4)
        rod('gold',(X,Y,1.61),(X+.052*cos(a),Y+.052*sin(a),1.798),.077,7,.027)
        ball('pearl',X+.052*cos(a),Y+.052*sin(a),1.826,.037,.037,.037)
        if j%3==0:
            def q(k):
                t=k*pi/20
                return x+R*1.028*cos(t)*cos(a),y+R*1.028*cos(t)*sin(a),1.69+R*sin(t)
            for k in range(10):
                rod('gold',q(k),q(k+1),.035,7)
                ball('pearl',*q(k),.039,.039,.039,6,3)
    ball('gold',x,y,1.74+R,.082,.082,.082)
    jewel(x,y,1.884+R,.085,'ruby' if n==13 else 'sapphire')
def treasury():
    take(17,'Moonlit cathedral windows 1',(8.795,13.779,-.09),(8.93,14.27,11.4))
    take(3,'Moonlit cathedral windows 1',(8.96,13.839,.676),(11.937,14.333,11.312),
         where=lambda x,y,z,w,d,h,m:w<4.41)
    take(1,'Suspended armillary',where=lambda x,y,z,w,d,h,m:abs(x)<5.19 and abs(y)<5.19 and
         (max(w,d)<6.57 or (abs(x)<.01 and abs(y)<.01)) and not (2.81<h<2.99 and 3.3<abs(x)<3.6))
    take(2,'Celestial floor atlas')
    # A dark substrate keeps the gold azimuths legible away from the inlaid slab.
    for i in range(96):
        def edge(k,r,z):return (r*cos(k*pi/48),r*sin(k*pi/48),z)
        face('lapis',[edge(i,1.82,.024),edge(i,10.22,.024),edge(i+1,10.22,.024),edge(i+1,1.82,.024)])
        rod('brass',edge(i,10.22,.027),edge(i+1,10.22,.027),.023,5)
    item(4)
    for s in (-1,1):
        # Folded swags anchored to the wall at the open viewing balcony.
        def curtain(i,j):
            a=i/18;t=j/9
            return (s*(5.22-1.75*(1-t)*a-.81*t*a+.41*sin(t*pi)),13.633+.131*cos(a*8*pi),10.093-t*(7.71+.164*cos(6*pi*a)))
        for i in range(18):
            for j in range(9):
                face('gold' if j==8 or i in (0,17) else 'navy',[curtain(i,j),curtain(i+1,j),curtain(i+1,j+1),curtain(i,j+1)])
        for k in range(7):
            jewel(s*(3.39+k*.305),13.41,9.941,.085,'sapphire')
        rod('gold',(s*3.068,13.547,10.16),(s*5.58,13.547,10.16),.071)
        rod('gold',(s*4.385,13.48,5.14),(s*5.677,13.48,5.14),.087)
    # Replace the simple pins inside the three vitrines with the individual regalia.
    for i in range(3):
        label='Crown jewels '+str(i)
        take(8,label,where=lambda x,y,z,w,d,h,m: z<1.36 or z>2.56 or h>1.18)
        discard_rest(label)
    regalia(5,-12.33,-10.56,1.06,'sapphire')
    regalia(13,-16.72,-8.98,.69,'velvet')
    item(6)
    x,y=-16.72,-12.23
    turn(x,y,1.30,[(0,.318,''),(.084,.259,'gold'),(.196,.197,'brass')])
    ball('sapphire',x,y,1.821,.362,.362,.362,20,10)
    ring('gold',x,y,1.82,.362,.044,24)
    ring('gold',x,y,1.82,.362,.033,24,True)
    rod('gold',(x,y,2.124),(x,y,2.444),.029)
    rod('gold',(x-.106,y,2.345),(x+.106,y,2.345),.028)
    jewel(x,y,2.339,.038,'ruby')
    item(7)
    x,y=-12.33,-11.186
    for k in range(15):
        t=k/14
        q=(x-.383+.766*t,y-.158*sin(pi*t),1.461-.095*sin(pi*t))
        if k:rod('gold',last,q,.013)
        jewel(*q,.044 if k%2==0 else .031,'sapphire' if k%2==0 else 'pearl')
        last=q
    jewel(x,y-.143,1.313,.066,'sapphire')
    for s in (-1,1):rod('brass',(x+.383*s,y,1.302),(x+.383*s,y,1.46),.019)
    take(9,'Cartography desk',(11,-11.2,-.01),(14.714,-9.091,1.69))
    take(10,'Vaulted side chamber 1',(11.191,-7.85,-1),(14.525,-6.991,3.132))
    for k in range(9):
        x=11.609+k*.304
        rod('linen',(x,-7.591,3.103),(x,-7.072,3.103),.078,10)
        ball('gold',x,-7.61,3.103,.057,.019,.057,8,4)
    take(11,'Moonlit cathedral windows 1',(6.62,12.6,.876),(8.02,13.261,2.119))
    ring('gold',7.31,12.89,1.352,.446,.019,22)
    take(12,'Vaulted side chamber 1',(8.75,-13.746,0),(16.94,-7.292,.101),where=lambda x,y,z,w,d,h,m:h<.04)
    box('navy',12.91,-12.392,.047,1.433,1.127,.007)
    for i in range(18):
        def arc(j):return (12.91+.437*cos(1+j*.238),-12.392+.437*sin(1+j*.238),.058)
        rod('gold',arc(i),arc(i+1),.02+.046*sin(i*pi/18),6)
    petal(13.103,-12.38,.071,.192)
    take(14,'Moonlit cathedral windows 1',(6.034,12.381,-.02),(8.456,13.475,.875))
    for s in (-1,1):
        box('gold',7.31+s*.91,12.89,.604,.143,.122,.086)
        box('gold',7.31+s*.91,12.89,.098,.143,.122,.087)
    take(15,'Moonlit cathedral windows -1',(-18.16,12.05,3.43),(-15.536,12.51,8.271))
    petal(-16.88,12.089,6.159,.593,'gold',False)
    take(16,'Astronomers balcony',where=lambda x,y,z,w,d,h,m:z<1.76 and h<2.)
    for j in range(15):
        x=(j-7)*.748
        cyl('trim',x,14.47,1.389,.099,.586)
        ball('brass',x,14.47,1.672,.129,.129,.129)
    box('trim',0,14.47,1.652,11.334,.366,.147)
    block(0,14.47,1.406,11.334,.33,.582)

def roof():
    take(1,'Raven seat | gilt throne and insignia')
    take(2,'Keep | Raven rose window')
    take(2,'Star cloister',(-3.4,12.5,5.33),(3.4,13.4,12.215),where=lambda x,y,z,w,d,h,m:max(w,h)<.84)
    take(3,'Keep | High apse',(3.622,12.78,1.755),(6.94,13.314,11.65),where=lambda x,y,z,w,d,h,m:w<3.46)
    take(4,'carved northern screen')
    take(5,'East | crown brazier')
    take(6,'East | altar flowers')
    take(7,'West feast | trestles')
    # The west place setting, outer seat in the fifth bay from the end.
    x,y=-4.546,.319
    settings='West feast | place settings'
    take(8,settings,(x+.061,y+.165,.861),(x+.211,y+.239,1.052))
    take(9,settings,(x-.013,y-.013,.859),(x+.013,y+.013,.893))
    ring('gold',x,y,.892,.135,.007,20)
    take(15,settings,(x-.108,y-.211,.851),(x+.108,y-.18,.884))
    for s in (-1,1):
        ball('gold',x-.083+s*.029,y-.199,.88,.005,.005,.006)
    take(16,settings,(x-.13,y-.12,.894),(x+.13,y+.126,.923))
    # Tiny gilt embroidery and the turned-over hem give the napkin depth.
    for s in (-1,1):rod('gold',(x+.091*s,y-.043,.899),(x,y+.094,.899),.004,5)
    petal(x,y,.902,.019)
    take(13,'West feast | fruits',(-4.22,-5.228,.86),(-3.88,-4.875,1.17))
    take(14,'West feast | fruits',(-4.306,-4.235,.86),(-3.79,-3.653,1.189))
    take(10,'East gallery | Court lute')
    take(11,'East gallery | Music stand')
    take(12,'Ironbound coffer')
    take(17,'Kitchen | Pottery dresser')
    take(18,"Warden's halberd")
    take(19,'Cookware and dried herbs',(8.231,-8.238,.91),(9.042,-7.399,1.725))
    ring('iron',8.661,-7.82,1.333,.268,.017)
    take(20,'Cookware and dried herbs',(9.055,-7.749,1.78),(9.343,-7.254,2.796))
    cyl('satin',9.184,-7.51,2.764,.074,.057)
    take(21,'Kitchen | Apothecary shelf',(4.962,-7.892,.247),(5.523,-7.302,.705),where=lambda x,y,z,w,d,h,m:w<.516)
    petal(5.236,-7.807,.451,.075,'navy',False)
    take(22,'Bread board and fresh produce',(7.466,-11.979,.94),(7.985,-11.243,1.181))
    take(23,'Kitchen | Market crate')

{13:wings,14:arcade,15:treasury,16:roof}[level]()

