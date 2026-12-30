"""Cut the keep's props away from their old scene batches at the primitive level.
Positions below are local metres. Secondary copies stay in their original batches.
"""
from math import sin, cos, pi, degrees

def turned(m,x,y,z,profile,n=12):
    """Turn one continuous cross section. Profiles run up the outside, down inside."""
    pts=[(x+r*cos(2*pi*i/n),y+r*sin(2*pi*i/n),z+h) for h,r in profile for i in range(n)]
    sides=[]
    for j in range(len(profile)-1):
        for i in range(n):
            a,b=j*n+i,j*n+(i+1)%n
            sides.append((a,b,b+n,a+n))
    sides.append(tuple(range(n-1,-1,-1)))
    sides.append(tuple(range(len(pts)-n,len(pts))))
    poly(m,pts,sides)

def bow(m,x,y,z,r,wire,count=12,start=0,sweep=2*pi):
    def p(i):
        a=start+sweep*i/count
        return (x+r*cos(a),y,z+r*sin(a))
    for i in range(count):rod(m,p(i),p(i+1),wire,5)

def bail(m,x,y,z,r,wire,count=10):
    bow(m,x,y,z,r,wire,count,0,pi)
    for s in (-1,1):ball('brass',x+r*s,y,z,wire*1.55,wire*1.55,wire*1.55,6,3)

def barrel_crate(x,y,z):
    for j in range(4):
        box('oak' if j%2 else 'wood',x,y,z+.073+.145*j,.758,.573,.141)
    for k in (-1,1):
        u=x+k*.286
        box('iron',u,y,z+.29,.072,.607,.606)
        for h in (.073,.51):
            for v in (-1,1):ball('steel',u,y+v*.31,z+h,.019,.012,.019,6,3)
    for h in (.04,.536):
        for v in (-1,1):box('dark',x,y+.296*v,z+h,.76,.028,.072)

def basket(x,y,z,w,d,h):
    # Interleaved rails with upright reeds and a flared rim.
    box('oak',x,y,z+.012,w*.84,d*.84,.024)
    for i in range(9):
        a=i*.125
        k=.84+a*.16
        col=('wood','c59c57')[i%2]
        for sign in (-1,1):
            box(col,x,y+sign*k*d*.48,z+.021+h*.116*i,w*k,.029,h*.108)
            box(col,x+sign*k*w*.48,y,z+.021+h*.116*i,.029,d*k,h*.108)
    for sign in (-1,1):
        for j in range(-4,5):
            rod('ae783f',(x+w*j/10*.84,y+sign*d*.41,z),(x+w*j/10,y+sign*d*.48,z+h),.012,4)
        for j in range(-3,4):
            rod('ae783f',(x+sign*w*.41,y+d*j/8*.84,z),(x+sign*w*.48,y+d*j/8,z+h),.012,4)

def brazier(x,y,z,r):
    # The grate and the fire crown are separate solids within one brazier.
    for i in range(10):
        a=pi*i/5
        def p(j,s):return x+r*s*cos(a),y+r*s*sin(a),z+r*j
        rod('iron',p(.0,.52),p(1.26,1),r*.074,5)
        rod('gold',p(1.26,1),p(1.54,1.07),r*.093,5,.003)
        rod('amber',p(.28,.26),p(1.4+.24*sin(a*3),.63),r*.275,5,.002)
        rod('flame',p(.53,.19),p(1.58+.37*cos(a*5),.32),r*.216,5,.002)
    for h,s in ((.025,.59),(.532,.779),(1.155,1.014)):
        cyl('iron',x,y,z+h*r,r*s,r*.136,10)
        cyl('brass',x,y,z+(h+.035)*r,r*(s+.014),r*.035,10)
    cyl('flame',x,y,z+r*1.655,.265*r,r*1.061,7,.001)

if level==1:
    # Use the middle cell. Separate the bed, pitcher, table and its barred window.
    take(1,'Barred cell 2',where=lambda x,y,z,w,d,h,m:4.77<y<5.32)
    take(2,'Cot and pitcher 2',where=lambda x,y,z,w,d,h,m:x<-1.41 and y<7.07)
    for k in range(8):
        box('a48158' if k%2 else 'bd9b69',-1.93,5.578+k*.128,.594,.785,.043,.008)
    for j in range(-9,10):
        box('rope',-1.93+j*.04,5.329,.539,.018,.023,.103)
    take(15,'Cot and pitcher 2',where=lambda x,y,z,w,d,h,m:m=='clay')
    turned('ivory',-.69,6.49,.66,[(.005,.145),(.13,.148),(.22,.123),(.255,.101)])
    turned('clay',-.69,6.49,.66,[(.25,.108),(.32,.082),(.345,.101),(.368,.099),(.369,.083),(.302,.068)])
    bow('clay',-.568,6.49,.871,.089,.02,10,-1.63,3.57)
    take(16,'Cot and pitcher 2',where=lambda x,y,z,w,d,h,m:x>-1.40 and y<7.02)
    box('oak',-.66,6.53,.204,.65,.075,.061)
    item(13)
    x,y=-.61,5.75
    turned('wood',x,y,0,[(.362,.163),(.393,.203),(.461,.203),(.474,.184)])
    for j in range(3):
        a=2*pi*j/3
        rod('oak',(x+.204*cos(a),y+.204*sin(a),0),(x+.117*cos(a),y+.117*sin(a),.384),.039,7,.033)
    item(14)
    x,y=-1.118,5.727
    turned('oak',x,y,0,[(.009,.147),(.324,.183),(.325,.16),(.06,.124)])
    for z in (.052,.261,.313):cyl('iron',x,y,z,.161+.104*z,.027,12)
    cyl('sky',x,y,.286,.153,.013,12)
    bail('iron',x,y,.269,.187,.011)
    take(4,'Turnkey booth',where=lambda x,y,z,w,d,h,m:-4.02<y<-3.82 and z>1.39)
    box('oak',-2.731,-4.023,1.714,2.244,.087,.58)
    for s in (-1,1):box('brass',-2.731,-3.967,1.717+s*.256,2.194,.021,.017)
    take(5,'Turnkey booth',where=lambda x,y,z,w,d,h,m:x<-3.45 and z>1.005 and y>-2.9)
    bow('brass',-3.66,-2.55,1.708,.081,.013)
    take(7,'Turnkey booth',where=lambda x,y,z,w,d,h,m:x>-2.48 and z>1.005 and y>-2.91)
    turned('ebony',-2.375,-2.563,.99,[(0,.071),(.045,.077),(.087,.065),(.09,.058)],8)
    take(6,'Turnkey booth',where=lambda x,y,z,w,d,h,m:-3.061<x<-2.483 and z>1.005 and y>-2.91)
    box('dark',-2.74,-2.563,.998,.518,.373,.015)
    for side in (-1,1):
        box('ivory',-2.74+side*.101,-2.563,1.037,.187,.284,.037,pitch=-8*side)
        for j in range(6):
            box('ebony',-2.74+side*.102,-2.481-j*.031,1.057,.129,.004,.002,pitch=-8*side)
    take(3,'Warden | Turnkey booth')
    take(3,'Carved oak grill')
    take(9,'Warden | Stores',where=lambda x,y,z,w,d,h,m:abs(x+6.05)<.22 and abs(y+5.614)<.2)
    for k in range(12):
        a=pi*k/6
        rod('iron',(-6.05+.289*cos(a),-5.614+.289*sin(a),.069),(-6.05+.326*cos(a),-5.614+.326*sin(a),.42),.004,4)
    item(8)
    barrel_crate(-5.31,-4.475,0)
    block(-5.31,-4.475,.29,.76,.621,.58)
    item(17)
    turned('ae814b',-4.522,-4.536,0,[(0,.165),(.103,.228),(.39,.203),(.527,.084),(.57,.053),(.681,.134)],9)
    cyl('rope',-4.522,-4.536,.553,.083,.045,9)
    block(-4.522,-4.536,.298,.42,.42,.596)
    item(18)
    basket(-5.329,-4.475,.58,.49,.409,.253)
    take(10,'Blue grates',where=lambda x,y,z,w,d,h,m:x<0)
    for f in (-1,1):
        box('iron',-3.77+.676*f,.28,.034,.068,1.43,.056)
        box('iron',-3.77,.28+.676*f,.034,1.42,.068,.056)
        for t in (-1,1):cyl('brass',-3.77+.676*f,.28+.676*t,.065,.026,.018,7)
    take(12,'Sea channel',where=lambda x,y,z,w,d,h,m:y<-5.99 and m not in ('cyan','deep'))
    for x in (-1.28,.4):
        for y in (-7.07,-6.10):
            for k in range(4):cyl('rope',x,y,.53+.033*k,.103,.031,8)
    # Under the dock's back lintel. Keep the secret stair to the east free.
    item(11)
    for i in range(-5,6):
        x=-.44+.182*i
        box('iron',x,-7.224,1.78,.051,.063,2.84)
        cyl('steel',x,-7.224,.244,.003,.244,4,.057)
        for z in (.54,1.3,2.06,2.82):
            rod('brass',(x,-7.297,z),(x,-7.149,z),.025,6)
    for z in (.54,1.3,2.06,2.82):box('steel',-.44,-7.187,z,1.97,.057,.065)
    block(-.44,-7.2,1.52,1.98,.084,3.04)
    item(19)
    box('iron',-6.655,-1,1.658,.112,.143,.563)
    rod('iron',(-6.65,-1,1.431),(-6.356,-1,1.70),.045)
    brazier(-6.356,-1,1.70,.182)
    item(20)
    x,y=-5.288,-4.913
    turned('iron',x,y,2.07,[(0,.051),(.105,.169),(.141,.159),(.49,.15),(.565,.174),(.705,.038)],8)
    cyl('amber',x,y,2.403,.178,.364,8)
    for i in range(8):
        a=i*pi/4
        cyl('brass',x+.176*cos(a),y+.176*sin(a),2.393,.012,.384,5)
    for j in range(6):bow('iron',x,y,2.81+j*.094,.058,.012,8)
    item(21)
    # The door is recessed against the west wall. North remains the prison aisle.
    x,y=-6.646,-2.99
    for i in range(-5,6):
        h=2.397-.021*i*i
        box('oak' if i%2 else 'wood',x,y+i*.125,h/2,.093,.121,h)
    for k in (-1,1):
        for h in (.485,1.535):
            box('iron',x+.068,y+k*.386,h,.047,.56,.073)
            for i in range(3):rod('brass',(x+.089,y+k*(.179+.195*i),h),(x+.122,y+k*(.179+.195*i),h),.022)
        cyl('trim',x,y+k*.733,.91,.074,1.82,7)
        for i in range(7):
            def apex(t):return (x,y+.733*k*(1-t*t),1.82+.739*t)
            rod('trim',apex(i/7),apex((i+1)/7),.072)
        box('dark',x+.067,y+.167*k,1.0,.074,.138,.222)
        ball('brass',x+.141,y+.167*k,1.01,.052,.052,.052)

if level==2:
    # Drawbridge and stair remain attached to the live castle controller.
    take(2,'Gatehouse | Gateway',where=lambda x,y,z,w,d,h,m:abs(x)<1.09 and -7.10<y<-6.99 and z>=2.35 and m in ('iron','zinc','brass'))
    for i in range(-7,8):
        x=i*.148
        if abs(i)<5:ball('brass',x,-7.088,2.793,.022,.014,.022,6,3)
    box('iron',0,-7.033,2.793,1.39,.076,.048)
    take(3,'Timber winch')
    for dx in (-.86,.86):
        box('oak',4.73+dx,-1.66,.081,.327,1.251,.162)
        for dy in (-.546,.546):
            rod('wood',(4.73+dx,-1.66+dy,.114),(4.73+dx,-1.66,1.06),.064,6)
    take(4,'Gatehouse | Gateway',where=lambda x,y,z,w,d,h,m:x<-1.868 and y<-7.344 and z>.614)
    for u in (-3.589,-1.763):ball('gold',u,-7.371,3.117,.081,.079,.089)
    take(5,'Gatehouse | Bunk room',where=lambda x,y,z,w,d,h,m:x<-2.94)
    for h in (.23,.486,.739,.999,1.263,1.526):
        box('wood',-3.305,1.71,h,.299,.082,.053)
    for x in (-3.448,-3.161):
        box('oak',x,1.71,.819,.053,.078,1.637)
        cyl('brass',x,1.71,1.624,.046,.051,7)
    take(14,'Gatehouse | Weapons',where=lambda x,y,z,w,d,h,m:abs(x+4.26)<.021 and m in ('wood','steel'))
    for z in (.083,1.77,2.203,2.329):cyl('brass',-4.26,6.41,z,.039,.051,7)
    take(6,'Gatehouse | Weapons')
    for x in (-4.486,-1.972):
        box('oak',x,6.41,.918,.103,.149,1.835)
        box('wood',x,6.41,.067,.147,.313,.134)
        for h in (.321,1.52):
            ball('gold',x,6.318,h,.041,.026,.041,6,3)
    for j in range(1,8):
        cyl('brass',-4.26+j*.306,6.41,2.297,.044,.083,7)
    item(7)
    x,y,z=-3.31,-.926,.82
    turned('zinc',x,y,z,[(0,.168),(.033,.164),(.138,.149),(.215,.11),(.254,.067),(.286,.013)],12)
    for h,r in ((.016,.177),(.273,.047)):cyl('brass',x,y,z+h,r,.026,12)
    for j in range(4):
        a=pi*j/2
        def p(r,h):return x+r*cos(a),y+r*sin(a),z+h
        for m,n in zip([(.171,.021),(.151,.144),(.111,.222)],[(.151,.144),(.111,.222),(.015,.289)]):
            rod('iron',p(*m),p(*n),.013,5)
        ball('gold',*p(.148,.133),.014,.014,.014,6,3)
    box('iron',x,y-.167,z+.074,.045,.033,.136)
    take(13,'Soldiers’ table',where=lambda x,y,z,w,d,h,m:z<.034)
    for j in range(-4,4):
        a=j*pi/4
        face('gold',[(-2.9,-1.17,.026),(-2.9+.84*cos(a),-1.17+.84*sin(a),.026),(-2.9+.24*cos(a+.31),-1.17+.24*sin(a+.31),.026)])
    take(16,'Soldiers’ table',where=lambda x,y,z,w,d,h,m:abs(x+3.431)<.155 and y<-1.25 and z>.834)
    cyl('iron',-3.431,-1.337,.833,.079,.02,9)
    take(9,'Soldiers’ table',where=lambda x,y,z,w,d,h,m:y<-1.673)
    box('oak',-3,-1.98,.135,1.68,.075,.067)
    take(8,'Soldiers’ table',where=lambda x,y,z,w,d,h,m:z<.815)
    for t in (-1,1):
        box('navy',-3,-1.1+t*.41,.649,.371,.021,.367)
        box('brass',-3,-1.1+t*.41,.493,.383,.031,.023)
    box('navy',-3,-1.1,.823,.37,.831,.006)
    take(11,'Ledger and scales',where=lambda x,y,z,w,d,h,m:x<4.167 and z>.88)
    turned('brass',3.67,1.53,.883,[(.035,.127),(.095,.067),(.144,.05),(.177,.061)])
    ball('gold',3.67,1.53,1.789,.042,.042,.056)
    take(10,'Ledger and scales',where=lambda x,y,z,w,d,h,m:.06<z<.88)
    for i in (-1,0,1):
        x=4.45+i*.818
        box('oak',x,1.162,.361,.809,.064,.697)
        box('dark',x,1.118,.371,.713,.04,.58)
        for sign in (-1,1):
            u=x+.315*sign
            box('wood',u,1.093,.314,.048,.028,.513)
            rod('wood',(u,1.093,.566),(x,1.093,.672),.029,5)
            bow('brass',x+sign*.071,1.074,.478,.051,.011)
    take(12,'Toll house | Strongboxes',where=lambda x,y,z,w,d,h,m:x<3.05)
    for s in (-1,1):
        for k in range(3):
            ball('steel',2.47+s*.414,5.503,.124+.194*k,.019,.015,.019,7,3)
    bow('gold',2.47,5.446,.459,.094,.022)
    box('black',2.47,5.468,.538,.019,.013,.058)
    item(17)
    # A shallow freestanding shelf against the back wall, behind the chests.
    x,y=5.146,6.774
    box('dark',x,y+.148,1.155,1.534,.076,2.31)
    for sign in (-1,1):
        box('oak',x+sign*.744,y,1.135,.093,.36,2.27)
        rod('wood',(x+sign*.789,y-.139,2.26),(x,y-.139,2.658),.072,6)
    for j in range(5):
        h=.102+j*.514
        box('wood',x,y,h,1.526,.38,.069)
        box('brass',x,y-.192,h,1.509,.017,.019)
        if j==4:break
        for i in range(10):
            u=x-.616+i*.136
            t=.28+.042*((j+2*i)%4)
            box(('wine','oak','ebony','navy','linen')[(i+j)%5],u,y,h+.036+t*.5,.121,.299,t)
            for k in (.073,t-.011):box('brass',u,y-.154,h+k,.119,.01,.021)
    block(x,y,1.241,1.591,.384,2.482)
    # Replace the two uncollided preview parapets with full gate towers.
    for side in (-1,1):
        groups.pop('Existing | Gate parapet '+str(side),None)
        if side<0:item(15)
        else:group('Gatehouse | Eastern bastion')
        x,y=side*4.97,-9.36
        turned('ashlar',x,y,0,[(-3.78,1.624),(-1.753,1.564),(-1.462,1.431),(2.148,1.431),(2.571,1.624),(2.814,1.624)],20)
        for z,r,h in ((-1.567,1.566,.127),(-1.422,1.49,.123),(2.115,1.485,.097),(2.456,1.611,.089),(2.74,1.676,.148)):
            cyl('trim',x,y,z,r,h,20)
        for k in range(20):
            a=pi*k/10
            def p(r,z):return x+r*cos(a),y+r*sin(a),z
            box('stone',*p(1.413,2.376),.53,.224,.44,degrees(a))
            if k%2==0:
                box('stone',*p(1.416,3.11),.443,.518,.606,degrees(a))
                box('trim',*p(1.419,3.401),.474,.545,.074,degrees(a))
            if k%4==1:
                box('gold',*p(1.427,1.212),.089,.189,.797,degrees(a))
                box('black',*p(1.472,1.212),.029,.123,.72,degrees(a))
                box('amber',*p(1.49,1.212),.016,.049,.612,degrees(a))
        block(x,y,0,2.352,2.352,6.78)
        for h in (-1,1):
            block(x+h*1.283,y,0,.386,1.481,6.78)
            block(x,y+h*1.283,0,1.481,.386,6.78)
        if side<0:item(18)
        else:group('Gatehouse | Eastern signal')
        turned('iron',x,y,2.814,[(0,.295),(.091,.295),(.123,.248),(.424,.184)])
        brazier(x,y,3.235,.423)

if level==3:
    palette.setdefault('rope','ce9561')
    service='flowers 1'
    hearth='fireside snug'
    pantry='jars and cheese'
    bake='kneading bench and loaves'
    copper='tiled hearth and hanging copper'
    roast='chopping block and roast'
    x=-2.677
    take(1,'long table 1')
    take(1,'checked linen 1')
    for s in (-1,1):
        box('oak',x+.727*s,-.469,.16,.082,3.759,.067)
        for j in (-1,1):box('dark',x,-.462+j*1.98,.228,1.391,.095,.091)
    take(2,service,(x-.269,-.687,.81),(x+.269,-.115,1.57))
    turned('clay',x,-.389,.818,[(0,.092),(.103,.153),(.194,.117),(.246,.101)])
    for z in (.892,.936):cyl('brass',x,-.389,z,.153,.01,10)
    take(3,service,(x-.19,-2.156,.81),(x+.19,-2.062,1.57))
    for side in (-1,1):
        u=x+side*.122
        rod('brass',(x,-2.101,.927),(u,-2.101,1.009),.015)
        turned('brass',u,-2.101,1.001,[(0,.012),(.063,.025),(.073,.049),(.097,.051)],8)
        cyl('ivory',u,-2.101,1.165,.022,.135,8)
        cyl('flame',u,-2.101,1.262,.019,.083,6,.001)
    take(4,hearth,(-2.054,-4.566,.083),(-.186,-3.767,3.431))
    # Cast raven plaque at the centre of the mantel.
    box('trim',-1.12,-4.461,1.815,.623,.051,.613)
    for f in (-1,1):
        box('brass',-1.12+.309*f,-4.493,1.815,.021,.021,.611)
        box('brass',-1.12,-4.493,1.815+f*.295,.621,.021,.022)
    ball('iron',-1.107,-4.504,1.823,.111,.022,.137,10,5)
    ball('iron',-1.191,-4.504,1.93,.067,.024,.066)
    rod('iron',(-1.173,-4.5,1.927),(-1.333,-4.5,1.892),.046,5,.001)
    rod('iron',(-1.087,-4.508,1.796),(-.912,-4.508,1.616),.076,5,.026)
    ball('gold',-1.209,-4.53,1.946,.009,.008,.009)
    for sign in (-1,1):
        rod('iron',(-1.094+sign*.046,-4.516,1.751),(-1.142+sign*.046,-4.516,1.622),.009)
    take(5,hearth,(-2.426,-6.532,.05),(-1.68,-5.83,1.24))
    ball('velvet',-2.066,-6.177,.538,.207,.223,.057,12,4)
    for sign in (-1,1):
        rod('wood',(-2.066+sign*.148,-6.238+sign*.128,.815),(-2.066+sign*.148,-6.238+sign*.128,.646),.034,6)
    take(28,hearth,where=lambda x,y,z,w,d,h,m:z<.041)
    for i in range(-6,7):
        for s in (-1,1):box('gold',-1.12+.168*i,-5.909+.827*s,.04,.084,.084,.004,45)
    take(27,hearth,(-1.44,-6.712,.05),(-.793,-6.129,.578))
    turned('oak',-1.12,-6.432,.542,[(0,.387),(.019,.414),(.037,.409)],20)
    item(26)
    x,y=-2.628,-5.586
    for j in range(2):
        for sign in (-1,1):
            rod('wood' if j else 'oak',(x+sign*.083,y-.295,.184+.186*j),(x+sign*.083,y+.295,.184+.186*j),.092,7)
    for t in (-1,1):
        bow('iron',x,y+t*.212,.326,.242,.023,10,pi,pi)
        for side in (-1,1):
            u=x+.216*side
            rod('iron',(u,y+t*.212,.006),(u,y+t*.212,.478),.019)
            ball('brass',u,y+t*.212,.496,.035,.035,.041)
    block(x,y,.245,.49,.615,.49)
    # The objects are separated before taking the remaining stove and cabinetry.
    take(20,copper,where=lambda x,y,z,w,d,h,m:y<1.79 and abs(x-2.79)<.032 and z<2.691)
    rod('wood',(2.79,1.685,2.651),(2.79,1.685,2.918),.035,8)
    take(8,copper,where=lambda x,y,z,w,d,h,m:y<1.79)
    for k in range(1,5):
        u=2.79+.384*k
        rod('wood',(u,1.685,2.651),(u,1.685,2.918),.027,8)
        bow('brass',u,1.685,2.966,.043,.009,8)
    for k in (-1,1):
        rod('iron',(3.56+.864*k,1.685,3.235),(3.56+.864*k,2.267,3.271),.034)
    for j in range(20):
        def point(k):return (3.558+.879*cos(k*pi/10),1.685+.34*sin(k*pi/10),2.963)
        rod('brass',point(j),point(j+1),.023,6)
        if j%5==0:rod('iron',point(j),(3.558,1.685,3.234),.014)
    for j in range(-1,2):
        rod('brass',(3.558+.384*j,1.685,2.963),(3.558+.384*j,1.685-.34+.034*abs(j),2.963),.014)
    take(6,copper)
    for i in (-1,1):
        for j in range(4):
            box('brass',3.52+i*.694,2.044,.354+j*.242,.181,.021,.019)
    item(21)
    x,y=3.52,2.237
    turned('iron',x,y,.601,[(0,.133),(.053,.225),(.138,.258),(.257,.225),(.312,.187),(.347,.226),(.364,.207),(.34,.186),(.299,.159)])
    cyl('chestnut',x,y,.921,.164,.012,12)
    bail('iron',x,y,.841,.265,.014)
    rod('iron',(x,y,1.088),(x,y,1.391),.015)
    # North bake room, clear of both landings. Two stone oven mouths share a tiled hood.
    item(7)
    x,y=5.215,6.525
    solid('stone',x,y,.291,2.295,1.116,.582)
    box('trim',x,y,.604,2.356,1.159,.081)
    for t in (-1,1):
        u=x+t*.554
        box('iron',u,y+.393,1.01,.98,.178,.782)
        for s in (-1,1):box('greenTile',u+s*.442,y,.826,.159,1.062,.417)
        for k in range(11):
            a=(k+.5)*pi/11
            box('greenTile' if k%2 else 'pine',u+.443*cos(a),y,1.016+.443*sin(a),.145,1.087,.186,pitch=-degrees(a)+90)
        for k in (-1,0,1):
            rod('wood',(u-.289,y-.195,.681+.03*k),(u+.289,y+.031*k,.688),.055,7)
            cyl('amber',u+k*.142,y-.154,.824,.088,.365,6,.004)
            cyl('flame',u+k*.126,y-.201,.784,.061,.278,6,.003)
    box('brass',x,y,1.543,2.336,1.166,.102)
    for j in range(6):
        w=2.267-j*.193
        for k in range(9):
            box('greenTile' if (j+k)%3 else 'pine',x+w*(k-4)/9,y,1.654+.126*j,w/9-.007,1.067-.089*j,.119)
    box('shade',x,y,2.794,1.126,.621,.928)
    for z in (2.348,3.165):box('trim',x,y,z,1.321,.731,.093)
    block(x,y,1.896,2.282,1.095,2.64)
    # Bakehouse, one scored loaf and one ready-to-be-shaped dough ball.
    take(31,bake,where=lambda x,y,z,w,d,h,m:y<-.89 and m=='ivory' and x>5.96)
    u=sum(pt[0] for pt in item(31)[0])/len(item(31)[0])
    for a in (-1,1):rod('linen',(u+.042*a,-1.024,.912),(u+.04*a,-.963,.915),.009,5)
    take(14,bake,where=lambda x,y,z,w,d,h,m:.53<y<.79 and x>5.93 and z>.821)
    take(22,bake,where=lambda x,y,z,w,d,h,m:5.405<x<5.78 and 1.974<y<2.401 and 1.57<z<1.793 and m in ('ivory','bread'))
    take(10,bake,where=lambda x,y,z,w,d,h,m:x>4.919 and y>2.01)
    for t in (-1,1):
        rod('oak',(5.78+t*.854,2.146,2.25),(5.78,2.146,2.538),.077,7)
    take(9,bake,where=lambda x,y,z,w,d,h,m:x>5.86)
    box('oak',6.294,-.186,.247,.609,2.117,.069)
    item(16)
    basket(6.287,-.703,.289,.494,.556,.265)
    for j in range(14):
        a=pi*.773*j
        r=.179 if j<9 else .081
        u,v=6.287+r*cos(a),-.703+r*sin(a)
        z=.573+.079*(j>=9)
        ball('red' if j%3 else 'leaf',u,v,z,.068,.068,.077,7,4)
        rod('dark',(u,v,z+.046),(u+.013,v,z+.093),.007,4)
    take(17,pantry,where=lambda x,y,z,w,d,h,m:abs(x-3.03)<.093 and abs(y+7.016)<.074 and 1.49<z<1.83)
    take(18,pantry,where=lambda x,y,z,w,d,h,m:abs(x-5.365)<.093 and abs(y+6.974)<.074 and 1.49<z<1.82)
    take(11,pantry,where=lambda x,y,z,w,d,h,m:y<-6.727 and x<4.331)
    take(12,pantry,where=lambda x,y,z,w,d,h,m:y<-6.727 and x>4.511)
    item(19)
    rod('oak',(4.642,-6.638,2.406),(6.527,-6.638,2.406),.038)
    for u in (4.706,6.462):rod('oak',(u,-6.922,2.179),(u,-6.638,2.406),.039,5)
    for i in range(6):
        u=4.897+.273*i
        rod('rope',(u,-6.638,2.406),(u,-6.638,2.227),.009,5)
        for j in range(3):
            ball(('chestnut','b35931','bread','8a3421')[i%4],u+.022*(j%2),-6.638,2.146-j*.168,.063,.067,.088,7,4)
            cyl('rope',u+.011,-6.638,2.066-j*.168,.026,.018,6)
    # Carving board and food.
    take(15,roast,where=lambda x,y,z,w,d,h,m:-.154<y<.846 and z>.806)
    cyl('pewter',3.678,.369,.802,.356,.024,16,.382)
    cyl('brass',3.678,.369,.817,.384,.009,16)
    cyl('pewter',3.678,.369,.823,.361,.009,16)
    take(23,roast,where=lambda x,y,z,w,d,h,m:z<.795)
    box('wood',3.675,.291,.233,.704,1.604,.07)
    for f in (-1,1):
        for j in range(5):box('dark',3.67+f*.374,.294-.18*2+j*.18,.427,.029,.165,.352)
    item(35)
    x,y,z=3.897,.968,.945
    ball('sage',x,y,z,.152,.163,.146,10,5)
    for j in range(10):
        a=j*pi*.2
        u,v=x+.126*cos(a),y+.126*sin(a)
        ball('leaf' if j%2 else '758c39',u,v,z,.062,.062,.146,7,4)
        rod('b8c883',(x+.101*cos(a),y+.101*sin(a),z-.123),(u+.052*cos(a),v+.052*sin(a),z+.047),.008,4)
    take(24,'carved arcade',where=lambda x,y,z,w,d,h,m:abs(x+1.001)<.795)
    item(25)
    for j in range(9):
        a=j*2.4
        u,v=-2.586+.127*cos(a),2.474+.057*sin(a)
        rod('sage',(-2.586,2.481,2.322),(u,v,1.814),.009,4)
        for k in range(3):
            ball('leaf' if (k+j)%2 else 'sage',u+.033*cos(a+k),v,1.818+.087*k,.046,.041,.092,5,3)
    rod('iron',(-2.586,2.704,2.576),(-2.586,2.481,2.322),.014,5)
    cyl('rope',-2.586,2.481,2.226,.044,.064,8)
    # Setting facing the western aisle. A turned cup, blade and separate fork.
    take(13,service,where=lambda x,y,z,w,d,h,m:abs(x+2.279)<.108 and abs(y+2.254)<.102 and z<.854)
    take(32,service,where=lambda x,y,z,w,d,h,m:abs(x+2.279)<.059 and abs(y+2.055)<.038)
    take(33,service,where=lambda x,y,z,w,d,h,m:abs(x+2.279)<.102 and abs(y+2.411)<.027)
    for u in (-2.216,-2.179):cyl('gold',u,-2.411,.813,.005,.005,6)
    item(34)
    x,y=-2.265,-2.46
    box('oak',x+.024,y,.799,.086,.021,.017)
    rod('steel',(x-.021,y,.798),(x-.08,y,.799),.008,6)
    for f in (-1,1):rod('steel',(x-.077,y,.799),(x-.144,y+.011*f,.8),.005,5,.003)
    take(36,service,where=lambda x,y,z,w,d,h,m:abs(x+2.677)<.198 and abs(y-.363)<.207)
    cyl('brass',-2.677,.363,.916,.226,.019,10)
    item(30)
    x,y=-6.217,6.518
    turned('trim',x,y,0,[(0,.241),(.116,.249),(.235,.136),(.445,.278),(.519,.343),(.585,.369),(.631,.391)])
    for j in range(17):
        a=j*2.397
        u,v=x+cos(a)*.304,y+sin(a)*.266
        z=.784+.246*(j%4)*.33
        rod('sage',(x,y,.615),(u,v,z),.013,4)
        ball('leaf',u,v,z,.096,.086,.116,6,3)
        ball('ivory' if j%2 else 'apple',u,v,z+.123,.067,.063,.074,6,3)
    block(x,y,.377,.685,.695,.754)
    take(29,'terracotta pavers',where=lambda x,y,z,w,d,h,m:-3.712<x<-2.316 and -3.773<y<-2.517)

if level==4:
    x,y=-.762,-.774
    council='woven map and chart chest'
    archive='pigeonholes and manuscript bench'
    charts='rack of charts'
    records='packet drawers'
    take(1,'octagonal oak map table')
    take(1,'Relief |')
    take(1,'Council | chair',where=lambda u,v,z,w,d,h,m:math.hypot(x-u,y-v)<1.393 and z<.82)
    # Recessed panels with gold diamond bosses follow the table's octagon.
    for i in range(8):
        a=i*pi/4+pi/8
        for r,w,h,m in ((1.243,.932,.459,'oak'),(1.257,.811,.378,'dark'),(1.271,.72,.304,'wood')):
            box(m,x+r*cos(a),y+r*sin(a),.395,.038,w,h,degrees(a))
        box('brass',x+1.307*cos(a),y+1.307*sin(a),.394,.034,.142,.142,degrees(a),roll=45)
    take(2,'Council | chair 1',where=lambda u,v,z,w,d,h,m:u>.957)
    for q in (-1,1):
        rod('wood',(1.5,y+.186*q,1.059),(1.5,y,1.257),.034,6)
        rod('brass',(1.47,y+.181*q,1.059),(1.47,y,1.242),.014,6)
    ball('gold',1.5,y,1.261,.039,.039,.051)
    take(3,council,where=lambda x,y,z,w,d,h,m:4.29<y<4.506 and z>.88)
    for i in (-1,1):
        box('gold',-1.402+1.774*i,4.37,1.983,.02,.014,1.934)
        rod('brass',(-3.365,4.343,1.983+i*.965),(.561,4.343,1.983+i*.965),.027,7)
    take(5,'slate medallion',where=lambda x,y,z,w,d,h,m:z>.0125)
    item(4)
    # A burgundy folded standard on the outside of the left record wall.
    x,y=-3.804,-.246
    def banner(u,z):return x+.046*cos(u*23),y+u,z
    rod('brass',(x,y-.604,2.89),(x,y+.604,2.89),.036,8)
    for i in (-1,1):
        ball('gold',x,y+i*.614,2.89,.044,.044,.064)
        rod('iron',(x,y+i*.337,2.89),(x-.135,y+i*.337,2.89),.031)
    for j in range(16):
        u,v=(j-8)*.059,(j-7)*.059
        za,zb=1.438-.588*abs(u),1.438-.588*abs(v)
        face('wine' if j%2 else 'garnet',[banner(u,za),banner(v,zb),banner(v,2.885),banner(u,2.885)])
        rod('gold',banner(u,za),banner(v,zb),.014,5)
    for s in (-1,1):rod('gold',banner(.475*s,2.88),banner(.475*s,1.16),.018)
    ball('gold',x+.064,y,2.1,.016,.146,.212,9,5)
    ball('gold',x+.062,y-.11,2.322,.022,.096,.093)
    rod('gold',(x+.064,y-.123,2.344),(x+.064,y-.321,2.312),.041,6,.002)
    for k in range(3):
        rod('gold',(x+.067,y+.048,2.014),(x+.064,y+.266-k*.047,1.741-k*.04),.049,5,.002)
    item(12)
    x,y=-.693,-1.531
    turned('brass',x,y,.933,[(0,.079),(.014,.083),(.034,.069),(.058,.029)])
    cyl('gold',x,y,1.143,.013,.362,7)
    ball('gold',x,y,1.343,.025,.025,.035)
    box('velvet',x+.081,y,1.218,.161,.022,.166)
    for sign in (-1,1):
        rod('gold',(x+.086+sign*.067,y-.014,1.226),(x+.086,y-.014,1.273),.009)
    take(6,charts,where=lambda x,y,z,w,d,h,m:-4.33<y<-3.57)
    for s in (-1,1):
        rod('wood',(3.941+s*.471,-3.756,.122),(3.941+s*.471,-3.963,1.677),.036)
        ball('brass',3.941+s*.476,-3.963,1.748,.057,.058,.077)
    item(7)
    x,y=3.663,-5.368
    turned('oak',x,y,0,[(.008,.263),(.644,.279),(.649,.237),(.107,.221)],12)
    for z in (.061,.545):
        cyl('brass',x,y,z,.281,.052,12)
    for k in range(7):
        a=2.399*k
        u,v=x+.184*cos(a),y+.184*sin(a)
        p=(u,v,.824+k*.035)
        rod('paper' if k%3 else 'ivory',(u,v,.361),p,.064,8)
        cyl('oak',u,v,p[2]+.002,.027,.009,8)
    block(x,y,.36,.55,.55,.72)
    take(8,archive,where=lambda x,y,z,w,d,h,m:y>-1.251)
    for j in range(-2,3):box('oak',-5.375+j*.391,-1.034,1.246,.035,.289,2.31)
    for s in (-1,1):
        rod('wood',(-5.375+1.204*s,-1.104,2.508),(-5.375,-1.104,2.838),.065)
    take(9,records,where=lambda x,y,z,w,d,h,m:y>3.362)
    for j in range(3):
        for k in range(5):
            u=3.535+1.827*(2*j-2.5)/6
            box('brass',u,3.529,.27+k*.4326,.116,.013,.05)
            box('ivory',u,3.518,.27+k*.4326,.092,.009,.03)
    take(10,records,where=lambda x,y,z,w,d,h,m:z<.792)
    box('wood',3.961,.447,.351,.662,1.27,.682)
    for i in range(3):
        v=.447+(i-1)*.393
        box('dark',3.62,v,.357,.063,.38,.578)
        box('oak',3.58,v,.357,.046,.308,.504)
        ball('gold',3.543,v,.503,.029,.029,.029)
    take(11,'platen, spindle and galley',where=lambda x,y,z,w,d,h,m:y>2.124)
    for sign in (-1,1):
        ball('brass',-5.626+sign*.795,3.-.276*sign,1.811,.071,.071,.071,7,4)
    take(15,council,where=lambda x,y,z,w,d,h,m:-.225<x<.425 and z<.715 and y<4.032)
    for s in (-1,1):
        box('iron',.185+s*.178,3.55,.29,.054,.021,.284)
        bow('brass',.185+s*.178,3.534,.34,.038,.008,7)
    take(19,charts,where=lambda x,y,z,w,d,h,m:y<-5.828 and z<.792)
    for f in (-1,1):box('wood',4.836+f*.994,-6.305,.222,.089,.68,.065)
    take(17,charts,where=lambda x,y,z,w,d,h,m:abs(x-4.836)<.327 and y<-5.981 and z>.79)
    for j in range(8):
        u=4.663+.031*j
        v=-6.233+.037*cos(j*1.45)
        ball('sage',u,v,.813,.043,.031,.007,7,3)
        rod('lake',(u,v-.108,.815),(u+.031,-6.341+.037*cos((j+1)*1.45),.815),.003,4)
    take(20,council,where=lambda x,y,z,w,d,h,m:x<-3.072 and 3.826<y<4.245)
    for s in (-1,1):
        rod('brass',(-3.317,4.047,.319),(-3.317+.203*s,4.047,.059),.022)
        ball('brass',-3.317+.203*s,4.047,.058,.039,.039,.049)
    item(13)
    x,y=-5.428,.164
    box('ivory',x,y,.803,.394,.241,.026)
    for s in (-1,1):rod('ink',(x+s*.193,y+.12,.819),(x,y-.036,.822),.002,4)
    cyl('wine',x,y-.036,.833,.049,.019,12)
    cyl('red',x,y-.036,.845,.034,.006,9)
    for s in (-1,1):box('gold',x+s*.011,y-.036,.851,.009,.039,.004,-32*s)
    item(14)
    x,y=-6.076,.23
    box('paper',x,y,.862,.418,.297,.137)
    for s in (-1,1):
        box('oak',x,y,.863,.421,.018,.154)
        box('oak',x+.068*s,y,.863,.017,.309,.154)
        bow('wood',x+.049*s,y,.972,.044,.008,8)
    item(16)
    x,y=4.165,-6.316
    rod('ivory',(x-.215,y,.856),(x+.213,y,.856),.064,9)
    rod('wine',(x-.032,y,.856),(x+.032,y,.856),.066,9)
    for sign in (-1,1):
        rod('oak',(x+sign*.204,y,.856),(x+sign*.264,y,.856),.039,8)
        ball('brass',x+.262*sign,y,.856,.034,.051,.051,7,4)
        box('red',x+.037*sign,y-.086,.801,.041,.13,.009,22*sign)
    item(18)
    x,y=3.95,.003
    box('oak',x,y,.813,.421,.217,.041)
    for sign in (-1,1):
        u=x+sign*.123
        turned('ink',u,y,.831,[(0,.064),(.063,.079),(.108,.056),(.13,.062)],8)
        cyl('brass',u,y,.962,.066,.019,8)
        ball('gold',u,y,.984,.026,.026,.026)
    cyl('brass',x,y,.929,.049,.186,9)
    for j in (-1,0,1):
        u=x+j*.093
        rod('ivory',(x,y,.996),(u,y,1.317),.006)
        for side in (-1,1):
            face('ink' if j==1 else 'paper',[(x+j*.04,y,1.122),(u+.034*side,y,1.241),(u,y,1.328)])
