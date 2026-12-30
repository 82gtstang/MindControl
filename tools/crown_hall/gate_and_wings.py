"""The guard floors and palace bridge courtyards. Units are metres from the lift."""
rng=random.Random(600+level)
palette.update(basalt='3f414d',zinc='696d74',silver='c9d1d9',ebony='241c22',rope='ce9561',cyan='227473',deep='123746',peach='f2943b',boxwood='467738',iris='9366c3',laurel='5d8b47',ivory='fff1cf')
palette.update(stainedAmber='ef9d42',stainedJade='25988d',stainedRuby='b62432',
               stainedAzure='2d68cc',stainedPearl='ffe4ad',parchment='d9b978',walnut='522718')
def bar(m,a,b,r=.03,k=6,t=None):rod(m,a,b,r,k,t)
def roundbar(m,x,y,z,r,h,n=8,r2=None):cyl(m,x,y,z+h*.5,r,h,n,r2)
def ring(m,x,y,z,r,w):
    for i in range(12):
        def q(j):return x+r*cos(j*pi/6),y,z+r*sin(j*pi/6)
        bar(m,q(i),q(i+1),w,5)
def rose(x,y,z,r,frame='brass',glass='gold'):
    # Pierced six-petal rosettes with a contrasting central boss.
    def p(a,d,dy=0):return x+d*r*cos(a),y+dy*r,z+d*r*sin(a)
    for j in range(6):
        a=j*pi/3
        face(glass,[p(a,.12),p(a-.42,.48),p(a,.93),p(a+.42,.48)])
        for k in (-1,1):
            bar(frame,p(a+k*.42,.48),p(a,.93),r*.042,4)
    bar('gold',(x,y,z),(x,y-.126*r,z),.175*r,6)
def inlay(x,y,z,r,hue='gold',accent='brass'):
    for i in range(8):
        a=i*pi/4
        def p(t,d):return (x+r*d*cos(t),y+r*d*sin(t),z)
        for f,mat in ((-1,hue),(1,accent)):
            face(mat,[p(a,0),p(a,.75 if i%2 else 1),p(a+f*pi/8,.304)][::f])
def lancet(x,y,base,w,h):
    # Recessed window above the guard racks and the toll boxes.
    def u(dx,t,v=0):return (x+w*dx,y-v,base+h*t)
    for s in (-1,1):
        def curve(i):return u(s*(.5-.02*i*i),.704+.0592*i)
        points=[u(s*.5,0)]+[curve(i) for i in range(6)]
        face('stainedAmber',points[::s]+[u(0,0)])
        for A,B in zip(points,points[1:]):bar('trim',A,B,.061)
        for j in range(3):
            for n in range(5):
                xx=s*(j+.5)*.147
                t=(n+.5)*.132
                col='stainedPearl' if j==1 or n%2 else 'stainedRuby'
                face(col,[u(xx+a,t+b,.014) for a,b in ((0,-.061),(.068,0),(0,.061),(-.068,0))])
        bar('brass',u(.47*s,0,.021),u(.47*s,.693,.021),.031)
        bar('brass',u(s*.45,.655,.022),u(s*.239,.77,.022),.021)
        bar('brass',u(s*.239,.77,.022),u(0,.655,.022),.021)
    bar('brass',u(0,0,.021),u(0,.693,.021),.031)
    rose(x,y-.023,base+h*.823,.117*w,'iron','stainedPearl')
    box('trim',x,y,base,w+.27,.227,.132)
    box('brass',x,y-.125,base,w+.15,.025,.041)
def shield(x,y,z,k,field):
    # Convex heater shield. The boss turns the light across the enamel.
    rim=[(-.34,.44),(-.35,.096),(-.267,-.199),(0,-.449),(.267,-.199),(.35,.096),(.34,.44)]
    def p(q,t=1,d=0):return (x+k*t*q[0],y-k*d,z+k*t*q[1])
    for j,b in enumerate(rim):
        a=rim[j-1]
        face('brass',[p(a),p(b),p(b,.884,.031),p(a,.884,.031)])
        face(field,[p(a,.884,.031),p(b,.884,.031),(x,y-.103*k,z)])
    rose(x,y-.11*k,z+.025*k,.231*k)
    for a,b in rim:
        bar('gold',p((a,b),.95,.025),p((a,b),.95,.045),.019*k,5)
def flag(x,y,z,k=1):
    for s in (-1,1):
        face('navy',[(x,y,z),(x+s*.48*k,y,z),(x+s*.48*k,y,z-1.58*k),(x,y,z-1.32*k)])
        bar('gold',(x+s*.48*k,y,z),(x+s*.48*k,y,z-1.58*k),.021*k)
        bar('gold',(x,y,z-1.32*k),(x+s*.48*k,y,z-1.58*k),.021*k)
    bar('brass',(x-.6*k,y,z),(x+.6*k,y,z),.041*k)
    bird=[(-.37,.55),(-.21,.50),(-.18,.42),(-.05,.41),(.27,.78),(.39,1.07),(.09,.87),(.04,1),(.13,1.08),(-.09,1.08),(-.02,.86),(-.15,.68),(-.2,.55)]
    face('gold',[(x+a*k,y-.026,z-b*k) for a,b in bird])
def lamp(x,y,z,k=1):
    for i in (-1,1):cyl('brass',x,y,z+i*.192*k,.143*k,.045*k,8)
    cyl('amber',x,y,z,.125*k,.35*k,8)
    cyl('brass',x,y,z+.29*k,.155*k,.155*k,8,.021*k)
    for i in range(5):cyl('iron',x+.121*k*cos(i*2*pi/5),y+.121*k*sin(i*2*pi/5),z,.016*k,.39*k,5)
    cyl('gold',x,y,z+.398*k,.032*k,.091*k,6,.005*k)
    cyl('gold',x,y,z-.142*k,.134*k,.015*k,8)
    cyl('gold',x,y,z+.142*k,.134*k,.015*k,8)
def arch(x,y,w,h,depth=.36,stone='stone'):
    # Pointed double-centred arch, alternating cut stones with leaded inner ribs.
    r=w/2; spring=h-.535*w
    for s in (-1,1):
        xx=x+s*(r+.12)
        box(stone,xx,y,spring/2,.24,depth,spring)
        for zz in (.12,spring-.09):box('trim',xx,y,zz,.35,depth+.085,.165)
        def p(i,off,dy):
            a=pi*i/24
            return (x+s*((r*2+off)*cos(a)-r),y+dy,spring+(h-spring+off)*sin(a)/.866)
        for j in range(8):
            mat=stone if j%2 else 'shade'
            v=[p(t,d,dy) for dy in (-depth/2,depth/2) for t,d in ((j,0),(j,.205),(j+1,.205),(j+1,0))]
            poly(mat,v,[(0,1,2,3),(7,6,5,4),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)])
            bar('trim',p(j,.01,-depth/2),p(j+1,.01,-depth/2),.05)
def bench(x,y,w,d,h=.82,blocker=True):
    for a in (-1,1):
        for b in (-1,1):
            xx=x+a*(w*.5-.09);yy=y+b*(d*.5-.08)
            box('oak',xx,yy,(h-.10)/2,.095,.095,h-.10)
            cyl('brass',xx,yy,h-.209,.076,.049,6)
        box('dark',x,y+a*(d/2-.072),h-.18,w-.1,.08,.18)
    for i in range(4):box('wood' if i%2 else 'oak',x,y+d*(i-1.5)*.25,h-.056,w,d*.25-.006,.112)
    if blocker:block(x,y,h/2,w,d,h)
def scroll(x,y,z):
    box('linen',x,y,z+.012,.41,.31,.018)
    for s in (-1,1):bar('linen',(x+s*.21,y-.17,z+.049),(x+s*.21,y+.17,z+.049),.045,8)
    for j in range(5):box('dark',x,y-.088+.041*j,z+.023,.19+.08*rng.random(),.006,.003)
    cyl('red',x+.125,y-.119,z+.027,.032,.011,8)
    inlay(x+.125,y-.119,z+.034,.027)
    for f in (-1,1):box('wine',x+.125+.018*f,y-.162,z+.023,.017,.069,.005,18*f)
    X=x+.365
    cyl('ebony',X,y,z+.051,.066,.094,8,.051)
    cyl('brass',X,y,z+.104,.059,.023,8)
    bar('ivory',(X,y,z+.105),(X+.159,y+.018,z+.489),.009)
    for i in range(9):
        a=i/9
        b=.067*sin((i+1)*pi/10)
        for s in (-1,1):
            tip=X+.052+.105*a
            h=z+.23+.244*a
            face('parchment' if s<0 else 'ivory',
                 [(tip,y+.011,h),(tip+s*b,y+.011,h+.049-s*.016),(tip+.011,y+.011,h+.033)][::s])
def cask(x,y,z,k=1):
    roundbar('oak',x,y,z,.29*k,.46*k,12,.345*k)
    roundbar('wood',x,y,z+.46*k,.345*k,.46*k,12,.29*k)
    for t,r in ((.09,.31),(.41,.352),(.81,.317)):roundbar('iron',x,y,z+t*k,r*k,.048*k,12)
    cyl('brass',x+.13*k,y,z+.93*k,.044*k,.024*k)
def bed(x,y,z,m='navy'):
    for s in (-1,1):
        for t in (-1,1):box('oak',x+.418*s,y+.884*t,z+.408,.09,.09,.816)
        box('wood',x+s*.43,y,z+.318,.114,1.82,.22)
        box('wood',x,y+s*.886,z+.318,.92,.095,.22)
    box('linen',x,y,z+.445,.762,1.69,.194)
    box(m,x,y-.251,z+.559,.79,1.16,.066)
    for t in (-.69,.245):box('gold',x,y+t,z+.594,.783,.03,.005)
    ball('ivory',x,y+.59,z+.588,.337,.184,.096,10,5)
def chest(x,y,w):
    box('oak',x,y,.27*w,w,.63*w,.54*w)
    for i in range(8):
        ang=i*pi/8
        box('wood',x,y+.284*w*cos(ang),.54*w+.204*w*sin(ang),w,.084*w,.149*w,roll=degrees(ang))
    for s in (-1,1):
        box('brass',x+s*.37*w,y,.273*w,.077*w,.676*w,.546*w)
        for i in range(8):
            ang=i*pi/8
            box('brass',x+s*.37*w,y+.30*w*cos(ang),.54*w+.23*w*sin(ang),.079*w,.08*w,.154*w,roll=degrees(ang))
    box('gold',x,y-.34*w,.469*w,.165*w,.07*w,.182*w)
def rug(x,y,w,d,m):
    for a,col in enumerate((m,'gold',m)):
        box(col,x,y,.009+a*.004,w-a*.12,d-a*.12,.004)
    for s in (-1,1):
        for t in (-1,1):inlay(x+s*(w/2-.29),y+t*(d/2-.29),.022,.163)
        for i in range(-6,7):
            u=x+w*i/14
            inlay(u,y+s*(d/2-.082),.024,min(.12,w*.025),'wine','blue')
            inlay(x+s*(w/2-.082),y+d*i/14,.024,min(.12,d*.025),'wine','blue')
def prison():
    for i,x in enumerate((-4.79,-1.39,2.01)):
        group('Gaol | Barred cell '+str(i+1))
        arch(x,5.04,2.68,2.92,.39,'zinc')
        block(x,5.04,1.54,3.4,.42,3.08)
        for k in range(16):
            xx=x+(k-7.5)*.165
            ht=1.7+1.12*(1-abs(k-7.5)/8)**.63
            roundbar('iron',xx,5.,0,.031,ht)
        for z in (.19,.84,1.89):box('iron',x,4.985,z,2.77,.077,.081)
        box('brass',x+.43,4.906,1.12,.172,.097,.24)
        bar('iron',(x+.43,4.854,1.132),(x+.43,4.837,1.132),.034,8)
        box('iron',x+.43,4.829,1.083,.032,.014,.067)
        # Shared hinge rail, two curled, forged braces and quatrefoil.
        for s in (-1,1):
            xx=x+s*.493
            box('iron',xx,4.909,.971,.074,.061,1.94)
            for z in (.19,.84,1.89):
                cyl('zinc',xx,4.896,z,.071,.147,8)
                for k in (-1,1):cyl('brass',xx,4.896,z+.064*k,.076,.021,8)
            chain=[(x+s*1.29,4.932,1.976),(x+s*.847,4.932,2.142),
                   (x+s*.583,4.932,2.408),(x+s*.339,4.932,2.11),(x+s*.293,4.932,1.921)]
            for A,B in zip(chain,chain[1:]):bar('iron',A,B,.041)
            ring('brass',x+s*.865,4.926,2.069,.116,.018)
        ring('iron',x,4.911,2.334,.315,.035)
        for j in range(4):
            a=j*pi*.5
            ring('zinc',x+.15*cos(a),4.90,2.334+.15*sin(a),.134,.024)
        shield(x,4.827,2.334,.431,'wine')
        for s in (-1,1):box('basalt',x+1.56*s,6.09,1.56,.25,2.24,3.12)
        lamp(x-1.42,4.69,2.05)
        group('Gaol | Cot and pitcher '+str(i+1))
        bed(x-.54,6.18,0,'zinc')
        bench(x+.73,6.53,.75,.61,.66,False)
        roundbar('clay',x+.70,6.49,.66,.14,.28,8,.091)
        box('sky',x,7.16,2.12,1.15,.031,.57)
        for j in range(-3,4):box('iron',x+j*.16,7.115,2.12,.044,.06,.64)
    group('Gaol | Blue grates')
    for x in (-3.77,2.66):
        box('deep',x,.28,.014,1.34,1.38,.018)
        for i in range(-3,4):
            for angle in (0,90):box('steel',x+(i*.19 if angle else 0),.28+(i*.19 if not angle else 0),.028,1.38,.046,.026,angle)
    group('Warden | Turnkey booth')
    bench(-2.74,-2.59,2.62,.81,.99)
    solid('dark',-2.74,-4.13,1.14,2.69,.17,2.28)
    for s in (-1,1):solid('oak',-2.74+s*1.286,-3.39,.53,.116,1.44,1.06)
    for i in range(8):
        x=-3.68+i*.27
        bar('iron',(x,-4.06,1.87),(x,-3.9,1.87),.024)
        ring('gold',x,-3.903,1.813,.078,.016)
        bar('brass',(x,-3.90,1.756),(x,-3.90,1.516),.02)
        box('gold',x+.037,-3.90,1.545,.09,.035,.057)
    lamp(-3.66,-2.55,1.20);scroll(-2.74,-2.563,1.0)
    # The turnkey looks north towards the cells. Frame his desk on both
    # sides and leave the original key ring board exposed from the counter.
    group('Warden | Carved oak grill and tally counter')
    for sign in (-1,1):
        x=-2.74+1.242*sign
        for y in (-4.044,-2.389):
            box('walnut',x,y,1.126,.121,.121,2.252)
            for h in (.147,.918,2.176):box('oak',x,y,h,.177,.173,.109)
            cyl('brass',x,y,2.388,.071,.242,7,.015)
            ball('gold',x,y,2.542,.041,.041,.054,6,3)
        for h in (1.047,2.226):box('dark',x,-3.246,h,.123,1.684,.089)
        for j in range(8):
            u=-3.955+j*.201
            box('oak',x,u,1.626,.046,.046,1.124)
            for side in (-1,1):
                bar('brass',(x,u,1.89),(x,u+.093*side,2.079),.017,5)
        for t in range(8):
            a=-3.851+t*.319
            u=-2.582+.389*sign
            box('walnut',a,u,.474,.321,.061,.918)
            box('oak',a,u+.037*sign,.483,.261,.024,.743)
            box('dark',a,u+.052*sign,.483,.211,.015,.624)
            box('brass',a,u+.064*sign,.483,.104,.018,.108,pitch=45)
    box('brass',-2.74,-4.132,2.284,2.657,.191,.077)
    for i in range(7):
        u=-3.728+i*.318
        box('oak',u,-4.247,1.131,.285,.081,1.974)
        box('dark',u,-4.299,1.13,.223,.036,1.757)
        rose(u,-4.327,1.71,.108)
    group('Warden | Stores')
    for i in range(3):
        for j in range(2):cask(-6.05+i*.913,-6.43+j*.816,0,.93)
    block(-5.15,-6.05,.45,2.56,1.51,.9)
    arch(-5.19,-5.17,2.56,3.02)
    group('Gaol | Sea channel and timber dock')
    for i in range(17):
        x=-6.49+i*.462
        face('deep' if i%3 else 'cyan',[(x-.23,-7.23,.01),(x+.23,-7.23,.01),(x+.23,-6.09,.01),(x-.23,-6.09,.01)])
    for j in range(7):box('wood',-.44,-7.135+j*.173,.043,1.57,.162,.073)
    for s in (-1,1):
        for t in (0,1):roundbar('oak',-.44+s*.84,-7.07+t*.97,0,.086,.75)
        bar('rope',(-.44+s*.84,-7.07,.668),(-.44+s*.84,-6.10,.668),.034)
    for x in (-6.2,4.0):
        flag(x,4.58,2.83);lamp(x,4.53,1.14)
def gate():
    group('Gatehouse | Heraldic lights and wall hangings')
    for x in (-5.02,-3.22,0,3.22,5.02):
        lancet(x,7.104,1.162 if x else .626,1.17 if x else 1.642,1.914 if x else 2.544)
    for f in (-1,1):
        x=f*1.683
        for y in (-2.99,3.91,6.82):
            for i in range(6):
                a=pi*i/3
                cyl('shade',x+.141*cos(a),y+.141*sin(a),1.565,.037,2.527,5)
            for z in (.287,2.84,2.955):cyl('brass',x,y,z,.203,.041,8)
            if y!=3.91:
                shield(x,y-.23,2.114,.873,'navy' if f<0 else 'wine')
        # Groined ribs connect the existing posts above the walkable lane.
        for y in (-2.99,3.91):
            P=(x,y,2.71)
            for i in range(1,7):
                t=i/6
                Q=(x*(1-t*t),y,2.71+.581*t)
                bar('trim',P,Q,.097)
                bar('brass',(P[0],y-.094,P[2]),(Q[0],y-.094,Q[2]),.029)
                P=Q
    for y in (-2.99,3.91):
        box('shade',0,y,3.217,.308,.305,.243)
        rose(0,y-.167,3.217,.092)
    group('Gatehouse | Bunk room')
    for j in range(2):
        x=-3.57+j*1.33
        for z in (0,1.06):
            bed(x,2.68,z)
            inlay(x,2.443,z+.601,.198)
        for f in (-1,1):
            for s in (-1,1):
                box('oak',x+f*.418,2.68+s*.884,.942,.091,.091,.31)
                cyl('brass',x+f*.418,2.68+s*.884,1.909,.064,.112,7,.014)
        block(x,2.68,.96,.985,1.91,1.92)
    group('Gatehouse | Weapons')
    for j in range(8):
        x=-4.26+j*.306
        cyl('wood',x,6.41,1.18,.03,2.36)
        roundbar('steel',x,6.41,2.33,.103,.37,6,.002)
    for z in (.32,1.52):box('oak',-3.23,6.4,z,2.65,.16,.114)
    for j in range(3):
        shield(-4.038+j*.815,6.288,1.151,.904,'navy' if j%2==0 else 'wine')
    block(-3.23,6.41,1.27,2.67,.32,2.54)
    group('Gatehouse | Soldiers’ table')
    rug(-2.9,-1.17,3.26,3.12,'navy')
    bench(-3,-1.1,1.91,.80);bench(-3,-1.98,1.82,.38,.42)
    lamp(-3.66,-1.12,1.038);scroll(-2.74,-1.02,.82)
    for j in range(3):
        x=-3.431+.478*j
        cyl('zinc',x,-1.337,.894,.064,.141,8,.086)
        cyl('brass',x,-1.337,.956,.093,.026,8)
        cyl('ivory',x,-1.337,.974,.072,.011,8)
        ring('brass',x+.087,-1.336,.899,.039,.011)
    group('Toll house | Ledger and scales')
    rug(4.29,1.11,3.93,3.60,'wine')
    bench(4.45,1.53,2.71,.83,.88);scroll(4.45,1.54,.885)
    x=3.67;y=1.53
    cyl('brass',x,y,1.32,.034,.88)
    cyl('gold',x,y,.915,.18,.061)
    bar('gold',(x-.38,y,1.72),(x+.38,y,1.72),.022)
    for s in (-1,1):
        for t in (-1,1):bar('brass',(x+s*.36,y,1.72),(x+s*.36,y+t*.161,1.36),.008)
        cyl('gold',x+s*.36,y,1.335,.127,.078,10,.181)
    lamp(5.41,1.55,1.094)
    for j in range(8):
        x=4.288+.127*(j%4)
        for k in range(1+(3*j)%5):
            cyl('gold' if j%2 else 'silver',x,1.243+j//4*.104,.889+k*.019,.048,.017,8)
    for j in range(4):
        box(('wine','ivory','navy','walnut')[j],5.063,1.597,.934+j*.111,.322,.451,.109,-6+j*5)
        box('parchment',5.067,1.591,.934+j*.111,.328,.457,.081,-6+j*5)
    inlay(5.063,1.597,1.328,.124)
    group('Toll house | Strongboxes')
    for x in (2.47,3.86,5.25):chest(x,5.89,1.119)
    block(3.86,5.89,.45,4.1,.93,.9)
    group('Toll house | Timber winch')
    for s in (-1,1):
        box('oak',4.73+.86*s,-1.66,.67,.16,.63,1.34)
        cyl('brass',4.73+.86*s,-1.66,1.378,.107,.119)
    bar('dark',(3.69,-1.66,1),(5.93,-1.66,1),.37,16)
    for i in range(18):bar('rope',(4.05+.075*i,-1.66,1),(4.115+.075*i,-1.66,1),.431,18)
    for j in range(8):
        a=j*pi/4
        bar('wood',(5.81,-1.66,1),(5.81,-1.66+.69*cos(a),1+.69*sin(a)),.04)
        bar('brass',(5.81,-1.66+.689*cos(a),1+.689*sin(a)),(5.81,-1.66+.739*cos(a),1+.739*sin(a)),.049)
    for x in (3.89,5.56,5.81):
        r=.558 if x>5.7 else .459
        for j in range(18):
            def cog(t,u):return (u,-1.66+r*cos(pi*t/9),1+r*sin(pi*t/9))
            bar('iron',cog(j,x),cog(j+1,x),.041,5)
            bar('gold',cog(j,x-.054),cog(j,x+.054),.029,5)
    block(4.72,-1.66,.78,2.33,1.4,1.56)
    for s in (-1,1):
        group('Gatehouse | Arcade '+str(s))
        for y in (-2.99,3.91,6.82):
            cyl('stone',1.68*s,y,1.63,.147,3.26,8)
            block(1.68*s,y,1.62,.31,.31,3.24)
            for z in (.132,3.095):box('trim',1.68*s,y,z,.44,.44,.244)
        flag(1.65*s,3.68,3.01,.88);lamp(1.67*s,3.643,1.1)
        if studio:
            group('Existing | Gate parapet '+str(s))
            for j in range(16):
                a=pi*j/8
                box('stone',4.97*s+1.63*cos(a),-8.83+1.63*sin(a),1.1,.66,.36,2.36,degrees(a)-90)
                if j%2:box('trim',4.97*s+1.63*cos(a),-8.83+1.63*sin(a),2.56,.62,.38,.56,degrees(a)-90)
    group('Gatehouse | Gateway')
    arch(0,-7.05,2.96,3.02)
    for x in (-1.9,1.9):lamp(x,-7.11,2.36)
    for f in (-1,1):
        flag(f*2.676,-7.371,3.117,1.526)
        lamp(f*2.138,-7.316,1.763,1.203)
        for j in range(4):
            box('shade',f*1.593,-7.068,.293+j*.272,.296,.42,.238)
        for i in range(12):
            a=pi*i/36
            def q(t):return (f*(3.16*cos(t)-1.482),-7.286,1.436+2.0*sin(t))
            bar('brass',q(a),q(a+pi/36),.042)
    # Raised portcullis with the lowest tips above the 2.3 m lintel.
    for i in range(-7,8):
        x=i*.148
        top=3.172-abs(i)*.062
        box('iron',x,-7.026,(2.456+top)*.5,.065,.08,top-2.456)
        cyl('zinc',x,-7.026,2.387,.005,.143,4,.069)
        bar('brass',(x,-7.116,2.563),(x,-6.933,2.563),.035)
    box('iron',0,-7.028,2.566,2.217,.137,.073)
    if studio:
        group('Existing | Drawbridge hinge')
        box('stone',0,-10.1,-.029,5.4,5,.34)
        for n in range(28):box('wood' if n%2 else 'oak',0,-12.40-(n+.5)*8.8/28,.02,4.4,.307,.18)
        for s in (-1,1):
            bar('iron',(2.1*s,-12.41,2.8),(2.1*s,-19.82,.21),.074)
            box('iron',2.1*s,-16.81,.134,.13,8.8,.11)
if level==1:prison()
elif level==2:gate()
def flowerpot(x,y,k=1):
    roundbar('clay',x,y,0,.37*k,.73*k,10,.54*k)
    roundbar('brass',x,y,.65*k,.565*k,.086*k,10)
    roundbar('oak',x,y,.68*k,.082*k,1.59*k,7,.039*k)
    for i in range(6):
        a=i*2.4
        u=x+k*.45*cos(a);v=y+k*.45*sin(a);h=k*(1.63+i*.16)
        bar('oak',(x,y,1.29*k),(u,v,h),.041*k)
        ball('boxwood' if i%2 else 'laurel',u,v,h,.52*k,.52*k,.55*k,6,3)
        ball('peach',u+.36*k*cos(a),v+.36*k*sin(a),h+.18*k,.152*k,.152*k,.152*k,6,3)
    block(x,y,.65*k,1.07*k,1.07*k,1.30*k)
def wing(side):
    tag='Sun garden' if side<0 else 'Eastern salon'
    X=249*side;Y=-21 if side<0 else 77
    if studio:
        group('Existing | '+tag+' plate and approach bridges')
        box('shade',X,Y,-.61,148,120,1.22)
        for j in range(2):
            y=Y-38.5*j*side
            w=12.8 if j else 31.64
            box('stone',side*159.25,y,-.71,31.5,w,1.42)
            for a in (-1,1):
                box('trim',side*159.25,y+a*(w*.5-.45),.67,31.5,.88,1.34)
                for n in range(8):
                    box('stone',side*(145+n*3.9),y+a*(w*.5-.45),2.15,.79,.97,1.92)
        for a in (-1,1):
            for n in range(7):
                xx=side*(178.2+n*23.6)
                box('stone',xx,Y+57*a,4.03,5,5.9,8.06)
            box('trim',X,Y+58*a,.66,148,1.35,1.32)
        for k in range(121):
            box('stone',X+side*(-39+(k+.5)*58/121),Y+side*34,(k+1)*.2-.105,.49,9.5,.21)
        box('stone',X+side*28.5,Y+side*34,23.56,19,10.5,1.28)
        box('stone',X+side*48,Y,23.56,20,93.1,1.28)
    group(tag+' | Sunstone pavement')
    pavement(X,Y,148,120,24,20)
    group(tag+' | Transept runners')
    for col,z,w in [('gold',.021,10.42),('navy',.037,10.09)]:
        box(col,X,Y,z,148,w,.01)
        box(col,X-side*49,Y-19.25*side,z+.001,w*.65,38.5,.01)
        box(col,X-side*61.5,Y-38.5*side,z+.002,25,w*.65,.01)
    for j in range(13):
        inlay(X+11*j-66,Y,.066,2.57,'gold','ivory')
        inlay(X+11*j-66,Y,.069,.437,'navy','blue')
    for f in (-1,1):
        box('gold',X,Y+f*4.418,.051,147,.153,.012)
        for i in range(-26,27):
            xx=X+2.755*i
            face('gold',[(xx+u,Y+f*3.947+v,.062) for u,v in ((-.24,0),(0,-.24),(.24,0),(0,.24))])
    for sign in (-1,1):
        for n in range(7):
            x=X+(n-3)*19.75
            y=Y+sign*12.5
            if n==1 or n==5:continue
            group(tag+' | Arcade '+str((sign,n)))
            for z,r,h,m in [(0,1.42,.41,'shade'),(.41,1.22,.46,'trim'),(.87,.87,8.94,'stone'),(9.81,1.13,.56,'gold'),(10.37,1.48,.56,'trim')]:
                roundbar(m,x,y,z,r,h,10)
            block(x,y,5.46,2.56,2.56,10.92)
            flag(x,y-1.49,8.5,2.65)
            for h in (1.21,9.43):roundbar('brass',x,y,h,.928,.147,10)
            bar('brass',(x,y,10.85),(x,y,13.66),.295,7,.041)
            # Brass fillets on each fluted column, leading to the cornice.
            for i in range(10):
                phi=pi*i/5
                face('gold',[(x+.879*cos(phi+da),y+.879*sin(phi+da),z)
                             for da,z in ((-.041,1.333),(.041,1.333),(.041,9.45),(-.041,9.45))])
        # Traceried arches span the five existing piers. Keep all relief
        # above the banners and out of the lanes to both bridges.
        group(tag+' | Vault ribs')
        for lo,hi in ((-3,-1),(-1,0),(0,1),(1,3)):
            l,r=X+lo*19.75,X+hi*19.75
            y=Y+sign*12.5
            for f in (-1,1):
                def q(j,d=0,h=0):
                    a=j/7
                    return ((l+r)/2+.5*f*(r-l)*(1-a*a), y+d, 10.89+h+9.35*a)
                # A continuous trim ribbon avoids internal caps at the seams.
                def trim(j,k):
                    p=q(j,-.377)
                    a=atan2(9.35,-f*(r-l)*j/7)
                    return p[0]-k*.087*sin(a),p[1],p[2]+k*.087*cos(a)
                for j in range(7):
                    bar('trim',q(j),q(j+1),.37,6)
                    face('gold',[trim(j,-1),trim(j+1,-1),trim(j+1,1),trim(j,1)])
            shield((l+r)/2,y-.407,19.7,2.16,'navy')
    # Preserve the through lane, the passage from the secondary crossing
    # at u=-38.5 and the full run of the original minstrel stairs at u=34.
    if side<0:
        group('Sun garden | Clipped parterre and reflecting pool')
        y=Y+26
        for rad,z,mat in [(8.20,.28,'trim'),(7.74,.38,'deep'),(7.42,.43,'cyan')]:
            roundbar(mat,X,y,0,rad,z,32)
        for j in range(3):
            h=1.62*j
            roundbar('stone',X,y,h,.85,1.37,12,.51)
            roundbar('trim',X,y,h+1.37,1.34,.39,24,3.9-j)
            roundbar('cyan',X,y,h+1.76,3.75-j,.051,24)
            for k in range(8):
                a=k*pi/4
                bar('sky',(X+(3.9-j)*cos(a),y+(3.9-j)*sin(a),h+1.776),(X+(4.12-j)*cos(a),y+(4.12-j)*sin(a),h+.24),.060)
        block(X,y,1.4,14.78,14.78,2.8)
        for z in (-1,1):
            for j in range(4):
                u=X+z*(14+j*6.8)
                group('Sun garden | Orange trees '+str((z,j)))
                for t in (-1,1):flowerpot(u,y+t*5,2.4)
                solid('boxwood',u,y,.71,3,5.6,1.42)
                for i in range(10):
                    ball('iris' if i%2 else 'linen',u+rng.uniform(-1.15,1.15),y+rng.uniform(-2.4,2.4),1.46,.36,.4,.29,5,3)
    else:
        for i in range(5):
            x=X-30+i*15
            y=Y-25
            group('Eastern salon | Marble courtier '+str(i+1))
            block(x,y,2.75,3.13,3.13,5.5)
            for z,r,h,m,r2 in [(0,1.61,.26,'trim',1.61),(.26,1.22,1.98,'stone',1.22),(2.24,1.45,.39,'trim',1.45),(2.63,1.17,2.27,'marble',.547),(4.90,.53,1.17,'marble',.864)]:
                roundbar(m,x,y,z,r,h,10,r2)
            ball('marble',x,y,6.49,.478,.478,.647,10,5)
            for s in (-1,1):bar('marble',(x+.75*s,y,5.89),(x+.98*s,y-.5,4.6),.24,7,.168)
            bar('gold',(x+.95,y-.47,2.58),(x+.95,y-.47,7.04),.06)
            box('gold',x,y+4,4.77,7,.34,8.7)
            box('navy',x,y+3.8,4.77,6.69,.09,8.25)
            flag(x,y+3.735,8.6,4.75)
            block(x,y+4,4.6,7,.4,9.2)
    for k in (-1,1):
        x=X+side*k*(61 if k<0 else 53)
        y=Y-22*side
        group(tag+' | Reception room '+str(k))
        rug(x,y,14.9,12.44,'wine' if k<0 else 'blue')
        for a in (-1,1):
            bench(x,y+a*2.41,7.19,1.6,.95)
            for i in range(-3,4):
                u=x+i*.952
                cyl('linen',u,y+a*2.21,.987,.28,.038,12)
                roundbar('brass',u+.117,y+a*2.84,.95,.071,.24,8,.12)
                bench(u,y+a*3.87,.68,.68,.46)
                box('dark',u,y+a*4.16,1,.72,.14,.96)
            lamp(x,y+a*2.38,1.38,1.94)
        for a in (-1,1):
            flowerpot(x+a*6,y,1.81)
    group(tag+' | Minstrel balcony')
    for j in range(5):
        x=X+side*49
        y=Y+(j-2)*15
        box('blue',x,y,24.218,7.22,14.99,.026)
        for a in (-1,1):
            lamp(x+7.6*a,y,25.25,4.7)
            block(x+7.6*a,y,24.83,1.28,1.28,1.26)
def pavement(x,y,w,d,cols,rows):
    for j in range(rows):
        for i in range(cols):
            u=x+w*((i+.5)/cols-.5)
            v=y+d*((j+.5)/rows-.5)
            if not x and abs(u)<34 and abs(v)<22:continue
            tone=('b7a694','cdc0ac','bfae9c','d4c4ae')[(i*3+j+j//3)%4]
            face(tone,[(u+dx*(w/cols-.098)/2,v+dy*(d/rows-.098)/2,.0019)
                       for dx,dy in ((-1,-1),(1,-1),(1,1),(-1,1))])
def wings():
    if studio:
        group('Existing | High court foundation')
        box('shade',0,0,-1.29,287,296.8,2.49)
    group('Bridge court | Inlaid quatrefoil and sunstone pavement')
    pavement(0,0,286,294,47,49)
    # A cut stone knot framed in gilded brass at the scale of the court.
    # This sits below the route markers and leaves the active lift untouched.
    for n in range(128):
        def node(i,r,z):
            a=pi*i/64
            d=r*(1-.255*abs(sin(a*2)))
            return d*cos(a),d*sin(a),z
        for r,w,z,col in ((92,1.33,.008,'navy'),(92,.80,.011,'gold'),(95,.31,.012,'brass'),
                          (59,.66,.013,'gold'),(57,.31,.014,'brass')):
            face(col,[node(n,r-w,z),node(n,r+w,z),node(n+1,r+w,z),node(n+1,r-w,z)])
        if n%4==0:
            x,y,_=node(n,72,0)
            inlay(x,y,.008,2.58,'navy','brass')
    for f in (-1,1):
        for t in (-1,1):
            x,y=f*106,t*109
            for i,col in enumerate(('brass','ivory','blue')):
                box(col,x,y,.006+i*.006,20-i*1.7,20-i*1.7,.004,45)
            inlay(x,y,.022,10.3,'gold','ivory')
    group('Bridge court | Four gold routes')
    def stripe(a,b,c,d,w):
        for j,mat in enumerate(('gold','blue')):
            box(mat,(a+c)/2,(b+d)/2,.043+j*.011,abs(a-c)+w-j*.36,abs(b-d)+w-j*.36,.009)
    for s in (-1,1):
        stripe(2*s,0,119*s,0,3.02)
        for Y in ((-21,17.5) if s<0 else (38.5,77)):
            stripe(119*s,0,119*s,Y,2.06)
            stripe(119*s,Y,143*s,Y,2.10)
        for t in (-1,1):
            for i in range(4):
                x=s*(9+i*8.4);y=t*10.8
                if i==2 and t==1:continue
                group('Courtyard | Potted citrus '+str((s,t,i)))
                flowerpot(x,y,1.51)
            group('Courtyard | Pier and royal standard '+str((s,t)))
            for z,r,h,m in [(0,.93,.47,'trim'),(.47,.66,6.37,'stone'),(6.84,.814,.49,'trim'),(7.33,.794,1.85,'gold')]:
                roundbar(m,13*s,6*t,z,r,h,8,.017 if m=='gold' else r)
            block(13*s,6*t,4.,1.6,1.6,8.)
            flag(13*s,6*t-.81,6.68,2.24)
        wing(s)
    group('Courtyard | Lift knotwork')
    for n in (3.,5.2,5.38):
        for t in range(48):
            a=t*pi/24
            box('gold',n*cos(a),n*sin(a),.025,.098,2*n*pi/48+.012,.018,degrees(a))
if level==13:wings()
