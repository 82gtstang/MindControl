"""The guard floors and palace bridge courtyards. Units are metres from the lift."""
rng=random.Random(600+level)
palette.update(basalt='3f414d',zinc='696d74',silver='c9d1d9',ebony='241c22',rope='ce9561',cyan='227473',deep='123746',peach='f2943b',boxwood='467738',iris='9366c3',laurel='5d8b47',ivory='fff1cf')
def bar(m,a,b,r=.03,k=6,t=None):rod(m,a,b,r,k,t)
def roundbar(m,x,y,z,r,h,n=8,r2=None):cyl(m,x,y,z+h*.5,r,h,n,r2)
def ring(m,x,y,z,r,w):
    for i in range(12):
        def q(j):return x+r*cos(j*pi/6),y,z+r*sin(j*pi/6)
        bar(m,q(i),q(i+1),w,5)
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
        for t in (-1,1):box('gold',x+s*(w/2-.29),y+t*(d/2-.29),.022,.20,.20,.005,45)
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
    group('Gatehouse | Bunk room')
    for j in range(2):
        x=-3.57+j*1.33
        for z in (0,1.06):bed(x,2.68,z)
        block(x,2.68,.96,.985,1.91,1.92)
    group('Gatehouse | Weapons')
    for j in range(8):
        x=-4.26+j*.306
        cyl('wood',x,6.41,1.18,.03,2.36)
        roundbar('steel',x,6.41,2.33,.103,.37,6,.002)
    for z in (.32,1.52):box('oak',-3.23,6.4,z,2.65,.16,.114)
    block(-3.23,6.41,1.27,2.67,.32,2.54)
    group('Gatehouse | Soldiers’ table')
    rug(-2.9,-1.17,3.26,3.12,'navy')
    bench(-3,-1.1,1.91,.80);bench(-3,-1.98,1.82,.38,.42)
    lamp(-3.66,-1.12,1.038);scroll(-2.74,-1.02,.82)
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
    group(tag+' | Transept runners')
    for col,z,w in [('gold',.021,10.42),('navy',.037,10.09)]:
        box(col,X,Y,z,148,w,.01)
        box(col,X-side*49,Y-19.25*side,z+.001,w*.65,38.5,.01)
        box(col,X-side*61.5,Y-38.5*side,z+.002,25,w*.65,.01)
    for j in range(13):
        box('gold',X+11*j-66,Y,.051,1.41,1.41,.02,45)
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
def wings():
    if studio:
        group('Existing | High court foundation')
        box('shade',0,0,-1.29,287,296.8,2.49)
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
