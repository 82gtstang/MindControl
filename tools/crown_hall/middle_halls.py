"""The five middle levels of the keep. Coordinates in metres about the lift."""
def middle_court(L):
    from math import sin, cos, pi, atan2, degrees, hypot
    from random import Random
    rng=Random(833+L)
    pair=(-1,1)
    S,T,H,O,W,D,A,B,N,C,I,V,F='stone trim shade oak wood dark gold brass navy blue iron steel linen'.split()
    room={7:'Lower Keep',8:'Battlements',9:'Watch Hall',10:'High Gallery',11:'Inner Lookout'}[L]
    def g(label): group(room+' | '+label)
    def b(m,x,y,z,w,d,h,a=0):box(m,x,y,z+h/2,w,d,h,a)
    def zc(m,x,y,z,r,h,t=None,n=10):cyl(m,x,y,z+h/2,r,h,n,t)
    def hit(x,y,w,d,h):
        assert abs(x)-w/2>=1.25 and abs(y)-d/2>=1.35,(L,x,y,w,d)
        block(x,y,h/2,w,d,h)
    def edge(m,a,b,r=.03,t=None,n=6):rod(m,a,b,r,n,t)
    def ring(m,x,y,z,r,w=.022,axis='z',segments=20):
        def p(i):
            a=i*2*pi/segments
            u,v=r*cos(a),r*sin(a)
            if axis=='z':return (x+u,y+v,z)
            if axis=='y':return (x+u,y,z+v)
            return (x,y+u,z+v)
        for i in range(segments):edge(m,p(i),p(i+1),w,n=4)
    # Inset bays. Local u is horizontal, d measures forward from the wall face.
    # The reveal and mouldings have depth. The small leaded panes are one-sided
    # coloured inlays on that backing, also present in the mobile triangle stream.
    honey,ice,ruby,lapis='lunetteHoney lunetteIce lunetteRuby lunetteLapis'.split()
    palette.update(lunetteHoney='ffcd7a',lunetteIce='c5e2fb',
                   lunetteRuby='d23a29',lunetteLapis='3256a3')
    def bay(x,y,w,z,h,vertical=False,side=1,timber=False):
        def p(u,v,d):
            return (x-side*d,y-side*u,z+v) if vertical else (x+side*u,y-side*d,z+v)
        def strip(m,u,v,d,a,c,t):
            box(m,*p(u,v,d),t if vertical else a,a if vertical else t,c)
        sill,cap=(D,W) if timber else (H,T)
        spring=h*.612
        def arc(r,lift,base):
            return [(-r,0)]+[(r*a*(1-(j/6)**2),base+lift*j/6)
                    for a in pair for j in (range(7) if a<0 else range(5,-1,-1))]+[(r,0)]
        path=arc(w*.5,h-spring,spring)
        n=len(path)
        poly(sill,[p(u,v,d) for d in (-.026,.039) for u,v in path],
             [tuple(range(n)),tuple(reversed(range(n,2*n)))]+
             [(i,n+i,n+(i+1)%n,(i+1)%n) for i in range(n)])
        # Ribbed pointed hood with a brass inner fillet.
        last=path
        for m,r,d in ((cap,.94,.11),(B,.92,.113),(sill,.875,.059)):
            following=arc(.5*w*r,h*r-spring,spring)
            v0=.039 if m==cap else .11 if m==B else .113
            poly(m,[p(u,v,v0) for u,v in last]+[p(u,v,d) for u,v in following],
                 [(j,j+n,j+n+1,j+1) for j in range(n-1)])
            last=following
        for j in (-1,0,1):
            half=w*.124
            offset=w*.279*j
            a=h*(.643 if not j else .51)
            def pane(m,pts):
                face(m,[p(offset+half*u,v,.044) for u,v in pts])
            for i in range(4):
                low,high=h*.055+(a-h*.055)*i*.25,h*.055+(a-h*.055)*(i+1)*.25
                mid=(low+high)*.5
                c=honey if L in (9,10) or (i+j)%3==1 else ice
                for sign in pair:
                    for dy in pair:
                        end=low+.006 if dy<0 else high-.006
                        vs=[(.98*sign,end),(.07*sign,end),(.965*sign,mid)]
                        pane(c,vs if sign*dy>0 else vs[::-1])
                pane((ice if i%2 else honey) if j else (ruby if L==10 else lapis),
                     [(0,low+.008),(.865,mid),(0,high-.008),(-.865,mid)])
            pane(ice if j else honey,[(-.94,a),(.94,a),(.69,a+h*.052),(0,a+h*.102),(-.69,a+h*.052)])
            for t in pair:
                face(B,[p(offset+u0*half,v,.05)
                        for u0,v in ([(t,a),(t*1.09,a),(0,a+h*.12),(0,a+h*.103)] if t==1 else
                                      [(t,a),(0,a+h*.103),(0,a+h*.12),(t*1.09,a)])])
        # Six-lobed rose lights above the two shorter side windows.
        for s in pair:
            cx,cy=.222*s*w,.671*h
            for i in range(6):
                a=i*pi/3
                face(honey if i%2 else ruby if L==10 else ice,
                     [p(cx+w*.064*rad*cos(a+t),cy+h*.046*rad*sin(a+t),.048)
                      for t,rad in ((0,.11),(-.48,.62),(0,1),(.48,.62))])
        # Band the mullions and split the stone spandrel with a third rose.
        for t in pair:
            strip(B,.14*t*w,.332*h,.052,.022*w,.544*h,.035)
            strip(cap,.14*t*w,.084*h,.064,.049*w,.077*h,.074)
            strip(cap,.14*t*w,.574*h,.056,.041*w,.026*h,.061)
            for j in range(3):
                x0,z0=t*.289*w,(.245+j*.098)*h
                face(B,[p(x0+w*.015*cos(i*pi/2),z0+h*.019*sin(i*pi/2),.051) for i in range(4)])
        for i in range(8):
            a=i*pi*.25
            face(honey if i%2 else ice,[p(w*.054*f*cos(a+t),h*(.801+.048*f*sin(a+t)),.051)
                     for t,f in ((0,.12),(-.31,.71),(0,1),(.31,.71))])
        strip(sill,0,0,.066,w+.18,.141,.208)
        strip(cap,0,.067,.074,w+.226,.052,.25)
        for s in pair:
            strip(cap,s*w*.483,spring,.088,w*.098,.081,.174)
        strip(B,0,h*.955,.087,w*.068,h*.094,.107)
    def quatrefoil(x,y,z,r,m=A):
        for a in (0,pi*.5,pi,pi*1.5):
            face(m,[(x+u*r*cos(a)-v*r*sin(a),y,z+u*r*sin(a)+v*r*cos(a))
                    for u,v in ((.032,0),(.5,-.382),(1,0),(.5,.382))])
    if L<11:
        g('Gothic curtain | leaded glass and ashlar hoods')
        X,Y,bays=[(20.5,21.2,4),(14.5,15.4,3),(12.3,12.9,2),(10.1,10.5,2)][L-7]
        for sign in pair:
            for i in range(bays):
                pitch=(Y-1.9)/bays
                y=sign*(1.9+(i+.5)*pitch)
                for s in pair:
                    bay(s*(X-.758),y,pitch-1.93,.875,3.061,True,s)
                pitch=(X-1.9)/bays
                u=sign*(1.9+(i+.5)*pitch)
                # Keep the outermost stair runs and turn bays clear.
                normal=-1 if L in (7,9) else 1
                bay(u,normal*(Y-.758),pitch-1.97,.875,3.067,False,normal)
    # A brocaded field on the stair markers and rich repeated borders on carpets.
    def brocade(x,y,w,d):
        for s in pair:
            for axis in range(2):
                count=max(2,int(((w if axis==0 else d)-.76)/.26))
                for i in range(count):
                    off=((i+.5)/count-.5)*((w if not axis else d)-.76)
                    u,v=(x+off,y+s*(d*.5-.238)) if not axis else (x+s*(w*.5-.238),y+off)
                    for j in pair:
                        face(A if i%2 else B,[(u-.084*j,v,.026),(u,v-.052*j,.026),(u+.084*j,v,.026)])
    def pillar(x,y,h=3.31,timber=False):
        m,k=(O,W) if timber else (S,T)
        if timber:b(m,x,y,0,.254,.254,h)
        else:zc(m,x,y,0,.168,h,.136)
        for v,r,d in [(0,.251,.13),(.13,.207,.126),(.256,.17,.044),(h-.39,.19,.051),(h-.17,.226,.176)]:
            zc(k,x,y,v,r,d,n=8)
        hit(x,y,.37,.37,h)
    def arcade(x,y,w,vertical=False,timber=False,h=3.31):
        def uv(u,v,z):return (x+v,y+u,z) if vertical else (x+u,y+v,z)
        m,k=(O,W) if timber else (S,T)
        for s in pair:
            X,Y,_=uv(s*w/2,0,0)
            pillar(X,Y,h,timber)
            for t in range(6):
                def point(i):
                    a=i/6
                    return uv(s*w*.5*(1-a*a),0,h-.14-.87*(1-a))
                edge(k,point(t),point(t+1),.105,n=8)
            for t in range(3):
                u=s*w*(.18+.1*t)
                X,Y,Z=uv(u,0,h-.2-.112*t)
                b(m,X,Y,Z,.26 if vertical else .1*w,.1*w if vertical else .26,.20+.112*t)
        b(m,x,y,h-.109,.31 if vertical else w,w if vertical else .31,.174)
        b(k,x,y,h+.043,.381 if vertical else w,w if vertical else .381,.073)
    def wall(x,y,w,h=3.25,vertical=False,timber=False):
        dx,dy=(.225,w) if vertical else (w,.225)
        b(D if timber else H,x,y,0,dx,dy,h)
        count=max(1,round(w/.807))
        for j in range(9 if not timber else 1):
            k=count+(j%2)
            for i in range(k):
                t=-w*.5+w*(i+.5)/k
                X,Y=(x,y+t) if vertical else (x+t,y)
                m=rng.choice((O,W,O)) if timber else rng.choice((S,S,S,H,'tile'))
                a=w/k-.012
                step=h if timber else h/9
                b(m,X,Y,j*step,.246 if vertical else a,a if vertical else .246,step-.013)
        for v in (0,h-.097): b(W if timber else T,x,y,v,dx+.099,dy+.099,.134)
        hit(x,y,dx,dy,h)
    def lamp(x,y,z=2.02):
        zc(B,x,y,z,.09,.16,.134,8)
        zc('flame',x,y,z+.16,.112,.337,n=8)
        zc(B,x,y,z+.487,.16,.127,.039,8)
        for t in range(4):
            a=t*pi/2
            zc(I,x+.117*cos(a),y+.117*sin(a),z+.13,.017,.376,n=5)
        light('Amber lantern',(x,y-.12,z+.286),23,.165)
    def hearth(x,y):
        g('Firebrick chimney and grate')
        b('coal',x,y,0,2.327,.676,1.766)
        for j in range(6):
            for s in pair:b('clay',x+s*.974,y-.339,.222*j,.315,.615,.212)
        for j in range(11):
            a=pi*(j+.5)/11
            box(H,x+.889*cos(a),y-.356,1.143+.697*sin(a),.311,.648,.247,0,-degrees(a),0)
        b('coal',x,y,1.718,2.229,.853,.498)
        for i in range(5):b(I,x,y,2.16+i*.221,2.44-i*.333,1.095-i*.124,.226)
        b('coal',x,y,3.243,.837,.58,.523)
        b(I,x,y,3.744,1.016,.607,.116)
        b(S,x,y-.293,0,2.605,1.299,.218)
        for t in range(15):
            u=x+(t-7)*.097
            b(I,u,y-.87,.14,.035,.064,.36)
            edge('amber',(u,y-.63,.232),(u+.089,y-.551,rng.uniform(.66,1.44)),.165,.001)
            edge('flame',(u,y-.691,.231),(u-.109,y-.775,rng.uniform(.474,.873)),.099,.001)
        b(I,x,y-.865,.461,1.597,.055,.032)
        light('Forge embers',(x,y-1.016,.903),342,.413,(1,.291,.044))
        hit(x,y-.295,2.603,1.299,2.049)
    def desk(x,y,w=1.943,d=.845,h=.887,vertical=False):
        b(O,x,y,h-.174,w-.064,d-.064,.101)
        for i in range(5):
            b(W if i%2 else O,x,y+d*(i-2)/5,h-.073,w,d/5-.004,.073)
        for s in pair:
            for t in pair:
                X,Y=x+s*(w/2-.08),y+t*(d/2-.08)
                b(D,X,Y,0,.102,.103,h-.104)
                for v in (.061,h-.267): b(B,X,Y,v,.132,.132,.045)
        hit(x,y,w,d,h)
    def chart(x,y,h=.887):
        b(F,x,y,h,.813,.543,.016,-6)
        for t in range(11):
            a=(x-.28+.056*t,y+.095*sin(t),h+.018)
            edge('wine',a,(a[0]+.056,y+.095*sin(t+1),h+.018),.009,n=4)
        for i in pair:
            edge('bread',(x+.38*i,y-.311,h+.045),(x+.428*i,y+.275,h+.045),.049,n=8)
        candle(x-.564,y+.161,h)
    def candle(x,y,v):
        zc(B,x,y,v,.089,.047,.067)
        zc(F,x,y,v+.047,.042,.242)
        zc('flame',x,y,v+.289,.034,.114,.002,6)
    def globe(x,y,v,r):
        zc(B,x,y,v,r*.711,.088,r*.376)
        zc(A,x,y,v+.055,.045,r*.48)
        a=v+r*1.52
        for ax in 'xyz': ring(A,x,y,a,r,.015,ax)
        ring(B,x,y,a,r*1.13,.022,'y')
        ball('glass',x,y,a,r*.432,r*.432,r*.432,10,6)
        edge(B,(x-r*.6,y,a-r),(x+r*.6,y,a+r),.023)
    def rug(x,y,w,d,color):
        for j,m in enumerate([color,A,color,B,color]):
            k=[0,.05,.079,.137,.157][j]
            b(m,x,y,.006+j*.003,w-2*k,d-2*k,.007)
        brocade(x,y,w,d)
        for s in pair:
            for t in pair:b(A,x+s*(w/2-.245),y+t*(d/2-.245),.026,.094,.094,.003,45)
    def legend(x,y,w,base=.008):
        for r,m in ((1,A),(.958,C),(.92,N)):
            zc(m,x,y,base,w*r,.006,n=8)
            base+=.007
        for i in range(8):
            a=i*pi/4
            def pt(u,v=0):return (x+w*(cos(a)*u-sin(a)*v),y+w*(sin(a)*u+cos(a)*v),base)
            tip=pt(.87 if i%2==0 else .643)
            face(A,[pt(0),tip,pt(.19,.079)])
            face(F,[pt(0),pt(.19,-.079),tip])
    def standard(x,y,s=1,h=2.864,cloth=N):
        zc(T,x,y,0,.197,.206,.142)
        zc(B,x,y,.205,.047,h-.199)
        zc(A,x,y,h,.085,.149,.001)
        edge(A,(x-.085*s,y,h-.163),(x+1.026*s,y,h-.163),.024)
        p=x+.521*s
        b(cloth,p,y,h-1.447,.832,.041,1.271)
        for j in pair:
            b(A,p+j*.396,y,h-1.446,.022,.05,1.268)
            u=p+j*.409
            face(cloth,[(u,y,h-1.442),(u,y,h-1.75),(p,y,h-1.442)])
            face(cloth,[(u,y,h-1.75),(u,y,h-1.442),(p,y,h-1.442)])
            edge(A,(u,y,h-1.444),(u,y,h-1.739),.011,n=4)
            edge(A,(u,y,h-1.739),(p,y,h-1.444),.011,n=4)
            for v in range(6):
                quatrefoil(p+.339*j,y-.024,h-.298-v*.211,.039)
            # Gilded house device. The bird faces the centre aisle on each side.
            def motif(m,pts,d=.027):
                contours=[(p+s*i,y+j*d,h-.823+v) for i,v in pts]
                face(m,contours if s*j<0 else contours[::-1])
            motif(A,[(-.274,-.292),(-.118,-.036),(.101,.17),(.166,.155),
                     (.126,.038),(.09,-.068),(-.112,-.157)])
            motif(A,[(.018,.151),(.049,.231),(.133,.257),(.182,.205),
                     (.283,.172),(.169,.156),(.126,.06)],.03)
            motif(N,[(.104,.207),(.132,.19),(.152,.215),(.125,.226)],.032)
            for k in range(3):
                motif(B,[(-.054+k*.044,-.086),(.038+k*.01,.122),(-.207+.052*k,-.213)],.033)
            for t in pair:
                edge(A,(p+t*.055,y+j*.028,h-.881),(p+t*.071,y+j*.028,h-1.014),.011,n=4)
            b(A,p,y+j*.025,h-1.014,.44,.019,.021)
        for k in range(5):b(B,p+.185*(k-2),y,h-.205,.046,.074,.078)
        hit(x,y,.273,.273,h)
    def cask(x,y,s=1):
        zc(O,x,y,0,.307*s,.462*s,.361*s,12)
        zc(O,x,y,.462*s,.361*s,.462*s,.307*s,12)
        for v,r in ((.059,.329),(.425,.369),(.807,.332)):zc(I,x,y,v*s,r*s,.048*s,n=12)
        zc(W,x,y,.923*s,.283*s,.014,n=12)
        hit(x,y,.623*s,.623*s,.922*s)
    def rack(x,y,w,n,spears=True):
        for t in pair:b(O,x+t*w*.482,y,0,.092,.276,2.369 if spears else 1.598)
        for v in (.116,2.065 if spears else 1.127):b(W,x,y,v,w,.257,.102)
        for i in range(n):
            u=x+w*((i+.5)/n-.5)*.877
            if spears:
                v=2.244+.106*(i%4)
                zc(O,u,y-.129,.055,.035,v)
                zc(A,u,y-.129,v,.051,.106)
                zc(V,u,y-.129,v+.099,.081,.362,.002,4)
            else:
                zc(V,u,y-.129,.151,.005,1.102,.076,4)
                b(B,u,y-.129,1.227,.233,.058,.043)
                zc(D,u,y-.129,1.263,.039,.235)
                zc(A,u,y-.129,1.49,.061,.069)
        hit(x,y,w,.417,2.133)
    def effigy(x,y,statue=False):
        m=T if statue else V
        k=S if statue else I
        base=.591 if statue else .224
        b(H if statue else O,x,y,0,.855,.702,base)
        b(T if statue else B,x,y,base-.08,.898,.749,.083)
        b(H if statue else N,x,y+.168,base+.217,.546,.074,1.287)
        zc(m,x,y,base+.805,.279,.293,.185)
        zc(m,x,y,base+1.098,.191,.389,.302)
        zc(m,x,y,base+1.487,.302,.129,.155)
        zc(k,x,y,base+1.05,.224,.059)
        zc(m,x,y,base+1.614,.141,.228,.166)
        zc(m,x,y,base+1.842,.166,.128,.013)
        b(k,x,y-.147,base+1.749,.202,.04,.036)
        for s in pair:
            u=x+.15*s
            ball(m,u,y-.078,base+.086,.109,.197,.094)
            zc(m,u,y,base+.136,.087,.381,.111)
            zc(m,u,y,base+.552,.101,.342,.145)
            ball(m,u,y-.077,base+.527,.104,.077,.103)
            v=x+.322*s
            ball(m,v,y,base+1.475,.156,.187,.147)
            zc(k,v,y,base+1.403,.158,.027)
            edge(m,(v,y,base+1.417),(v+s*.062,y,base+1.087),.109,.077)
            edge(m,(v+s*.062,y,base+1.087),(v+s*.078,y-.166,base+.788),.091,.057)
            ball(m,v+s*.078,y-.166,base+.779,.073,.072,.092)
        hit(x,y,.871,.704,base+1.803)
    def shield(x,y,z,m):
        for i,c in enumerate((B,m)):
            w=.765-.082*i
            k=y-i*.024
            b(c,x,k,z,w,.043,w*.696)
            face(c,[(x-w/2,k-.021,z+.004),(x,k-.021,z-w*.563),(x+w/2,k-.021,z+.004)])
        b(A,x,y-.055,z-.217,.027,.045,.563)
        b(A,x,y-.055,z+.092,.447,.045,.027)
        ball(A,x,y-.089,z+.117,.081,.066,.079)
    def merlons(x,y,w):
        b(S,x,y,0,w,.292,.683)
        b(T,x,y,.659,w,.348,.085)
        n=max(2,int(w/.878))
        for i in range(n):
            a=x+w*((i+.5)/n-.5)
            b(S,a,y,.734,.443,.298,.421)
            b(T,a,y,1.151,.476,.341,.083)
        hit(x,y,w,.303,1.17)
    def flowers(x,y):
        zc(H,x,y,0,.308,.139,.283)
        zc(T,x,y,.133,.218,.547,.397)
        zc(S,x,y,.615,.42,.114)
        zc(D,x,y,.729,.367,.017)
        for i in range(15):
            a=i*2.399
            X,Y=x+.343*cos(a),y+.343*sin(a)
            h=.887+rng.random()*.41
            edge('green',(x,y,.71),(X,Y,h),.028)
            ball('leaf',X,Y,h-.122,.147,.095,.11,6,3)
            ball(('#b98bd4','#a057a5',F)[i%3],X,Y,h,.104,.09,.117,6,3)
        hit(x,y,.689,.689,.771)
    def tracery(x,y,w=1.6):
        bay(x,y-.065,w,.6,2.53)
        b(H,x,y,.006,w,.161,.573)
        b(T,x,y,.009,w,.177,.121)
        bay(x,y+.065,w,.6,2.53,side=-1)
        hit(x,y,w,.148,2.914)
    def arch_end(x,y,w):
        arcade(x,y,w)
        tracery(x,y,w-.37)
    def bookshelf(x,y,w=2.13):
        b(D,x,y+.163,0,w,.09,2.253)
        for dx in pair:b(O,x+dx*(w*.5-.045),y,.034,.092,.398,2.21)
        for k in range(6):
            b(W,x,y,.105+k*.404,w,.436,.062)
            if k==5:break
            for j in range(12):
                u=x+(w-.194)*(j-5.5)/12
                c=rng.choice([N,'green','red','wine',O,W,F])
                b(c,u,y-.008,.168+k*.404,(w-.194)/12-.009,.32,rng.uniform(.215,.331))
                b(A,u,y-.175,.221+k*.404,(w-.23)/12,.012,.014)
        hit(x,y,w,.425,2.223)
    def seat(x,y):
        for s in pair:
            for t in pair:b(O,x+.245*s,y+.213*t,0,.058,.058,.47)
            zc(B,x+.247*s,y+.215,.417,.044,.65)
            ball(A,x+.247*s,y+.215,1.072,.056,.056,.074)
        b(O,x,y,.416,.587,.531,.087)
        b(N,x,y,.5,.545,.475,.066)
        b(N,x,y+.224,.603,.476,.072,.397)
        hit(x,y,.544,.515,.931)
    def tool(x,y,z):
        a=rng.random()*pi
        dx,dy=.184*cos(a),.184*sin(a)
        edge(O,(x-dx,y-dy,z+.058),(x+dx,y+dy,z+.058),.03)
        edge(V,(x+dx-dy*.611,y+dy+dx*.611,z+.071),(x+dx+dy*.611,y+dy-dx*.611,z+.071),.064,n=5)
    def anvil(x,y):
        zc(O,x,y,0,.453,.537,.355,n=12)
        zc(I,x,y,.065,.449,.064,n=12)
        zc(I,x,y,.409,.396,.067,n=12)
        b('coal',x,y,.53,.584,.404,.063)
        zc(V,x,y,.592,.221,.221,.097,6)
        zc(I,x,y,.813,.11,.177,.237,6)
        edge(V,(x-.35,y,1.022),(x-.763,y,1.062),.103,.009)
        b(V,x,y,.963,.812,.245,.141)
        hit(x,y,.897,.759,1.082)
    if L==7:
        # The stair from the archive reaches the court from underneath.
        # Its long arrival lane at y=4.6 remains open to the next flight.
        g('Muster shield and eight-point compass')
        legend(0,-7.321,1.148)
        pts=[(-1.4,-1.865),(-1.4,-3.547),(-1.05,-4.382),(0,-5.239),(1.05,-4.382),(1.4,-3.547),(1.4,-1.865),(-1.4,-1.865)]
        for p,q in zip(pts,pts[1:]):edge(A,(*p,.023),(*q,.023),.053,n=4)
        g('Weapons store and central lancets')
        for s in pair:
            wall(s*7.285,10.394,10.38)
            arch_end(2.58*s,10.394,2.075)
            lamp(3.934*s,10.044)
            pillar(s*4.024,10.34)
            rack(3.166*s,9.392,2.404,8)
            cask(4.577*s,8.691,.873)
            # West wall is continuous. East wall ends before the upper aisle.
            g(('Smithy' if s<0 else 'Bowyer')+' | service door')
            wall(s*5.224,-3.193,3.241,vertical=True)
            arcade(s*5.224,-6.17,2.719,True)
            wall(s*5.224,-8.567,2.077,vertical=True)
            wall(s*9.363,-9.571,8.19,1.032)
            wall(s*13.463,-5.604,8.098,1.217,True)
            standard(s*4.845,-4.546,-s)
            standard(s*4.845,2.065,-s)
            lamp(s*5.498,-4.506)
            g(('Bellows' if s<0 else 'Harness')+' | northern arcade')
            wall(s*12.315,8.592,3.707,3.25,True)
            wall(s*5.224,8.592,3.707,3.25,True)
            for u in (7.003,10.542):arcade(s*u,6.755,3.541)
            for u in (5.931,11.832):lamp(s*u,6.529,2.182)
            for u in (8.308,9.917,11.521):merlons(s*u,1.795,1.587)
        hearth(-11.069,9.703)
        g('Smithy | coal bin and bellows')
        for i in range(7):
            f=i/6
            b(D if i%2 else W,-7.041,9.742,1.053+.173*i,2.178-f*.352,.553+.287*f,.164)
        for i in pair:b(O,-7.041+i*1.217,9.724,0,.145,.493,2.527)
        edge(I,(-7.101,9.485,1.742),(-10.328,8.981,.642),.132,.057)
        b(H,-7.248,8.161,0,2.829,1.456,.562)
        for j in range(5):
            for i in range(11):
                ball('coal' if i%3 else I,-8.412+.232*i,7.688+.226*j,.591+rng.random()*.124,.184,.172,.143,6,3)
        hit(-7.243,8.824,2.843,2.922,1.214)
        g('Smithy | vise bench and grind wheel')
        desk(-10.915,-2.814,3.34,1.273)
        for i in range(6):tool(-12.181+i*.487,-2.84+.264*sin(i),.887)
        anvil(-8.031,-3.851)
        for s in pair:b(O,-6.394+s*.239,-2.434,0,.112,.68,.754)
        edge(H,(-6.557,-2.434,.704),(-6.228,-2.434,.704),.503,n=18)
        edge(V,(-6.893,-2.434,.704),(-6.094,-2.434,.704),.074)
        hit(-6.396,-2.434,.74,1.025,1.142)
        g('Smithy | tempering trough')
        b('glass',-9.598,-7.796,.471,3.908,1.093,.079)
        for s in pair:
            b(S,-9.598+s*1.945,-7.796,0,.191,1.476,.637)
            for k in range(7):b(S,-9.598+(k-3)*.531,-7.796+s*.63,0,.514,.185,.638)
        hit(-9.598,-7.796,4.084,1.475,.638)
        for x,y in ((-12.58,-7.684),(-12.46,-6.782),(-12.541,7.603)):cask(x,y)
        g('Armory | fluted plate harness')
        for i in range(3):effigy(6.239+1.141*i,9.455)
        rack(6.994,7.469,2.269,7,False)
        for i in range(4):
            for j in range(2):shield(9.272+.828*i,10.185,1.116+j*1.348,(N,'red','green',D)[(j+i)%4])
        rack(10.658,8.677,2.724,9)
        g('Bowyer | ash bows and quivers')
        wall(9.377,-1.824,7.763,2.981,timber=True)
        for i in range(4):
            for n in range(8):
                def bow(t):return (10.997+(t-4)*.358,-2.024,.671+.517*i+.288*sin(t*pi/8))
                edge(W,bow(n),bow(n+1),.028,n=5)
            edge(F,bow(0),bow(8),.007,n=4)
        rack(7.305,-2.181,2.552,11)
        desk(9.984,-5.837,3.521,1.159)
        for i in range(7):
            edge(W,(8.421,-6.192+i*.106,.92),(10.22,-6.172+i*.106,.92),.015)
            edge(V,(10.226,-6.172+i*.106,.92),(10.328,-6.173+i*.106,.92),.032,.001,4)
        tool(11.146,-5.7,.889)
        seat(10.635,-4.687)
        for x in (6.462,7.378,12.572):cask(x,-8.123)
    if L==8:
        g('Blue stone routes to west and east doors')
        for s in pair:
            for i in range(8):
                x=s*(2.105+.968*i)
                b(C if i%2 else N,x,0,.003,.959,1.119,.017)
                for t in pair:
                    b(A,x,t*.553,.022,.968,.052,.007)
                    b(B,x,t*.434,.021,.968,.021,.006)
            for j in range(3):
                for t in pair:
                    b(A,s*(6.473+j*.427),t*.126,.022,.393,.057,.011,-s*t*43.)
            g(('West' if s<0 else 'East')+' | crenellated sentry office')
            merlons(5.404*s,-5.155,7.614)
            wall(9.172*s,-3.389,3.403,1.43,True)
            arcade(6.478*s,-1.813,3.296)
            wall(8.575*s,-1.813,1.188,1.28)
            wall(4.195*s,-1.813,1.222,1.28)
            rug(6.179*s,-3.548,3.557,2.394,'wine')
            desk(s*6.165,-3.825,1.91,.787)
            chart(s*6.165,-3.825)
            seat(s*6.194,-2.845)
            cask(s*8.69,-3.869)
            rack(s*3.29,-4.642,1.901,6)
            standard(3.512*s,-1.951,-s)
            flowers(8.615*s,-2.409)
            lamp(7.863*s,-2.021)
            g(('Dispatch' if s>0 else 'Quartermaster')+' | lancet office')
            wall(6.885*s,5.106,4.896)
            arch_end(s*2.967,5.089,2.694)
            arcade(s*6.411,1.956,3.966)
            wall(s*9.155,3.444,3.05,2.516,True)
            if s>0:bookshelf(6.523,4.702,3.297)
            else:
                rack(-6.521,4.639,3.298,9)
                shield(-8.556,4.887,1.484,N)
            desk(3.174*s,3.724,2.013,.865)
            chart(3.174*s,3.724)
            seat(3.424*s,2.678)
            rug(6.31*s,3.447,2.841,2.255,N)
            standard(4.242*s,4.638,-s,3.509)
            for u in (2.018,8.546):flowers(s*u,1.957)
            g(('West' if s<0 else 'East')+' | brass swivel ballista')
            x,y=6.668*s,3.203
            zc(O,x,y,.025,.685,.185,.608,12)
            zc(B,x,y,.182,.531,.106,n=12)
            for a in range(4):
                t=(a+.5)*pi*.5
                edge(D,(x+.557*cos(t),y+.557*sin(t),.208),(x+.119*cos(t),y+.119*sin(t),.937),.072,n=6)
            zc(B,x,y,.804,.245,.208)
            edge(O,(x-s*.997,y,.86),(x+s*.991,y,1.251),.122,n=8)
            edge(V,(x-s*.849,y,1.004),(x+s*1.121,y,1.398),.027)
            edge(V,(x+s*1.121,y,1.398),(x+s*1.345,y,1.443),.079,.002,4)
            for t in pair:
                edge(B,(x+.628*s,y,1.20),(x-.088*s,y+t*.911,1.067),.081,.029)
                edge(F,(x-.088*s,y+t*.911,1.067),(x-.596*s,y,1.076),.011)
            hit(x,y,1.683,1.35,1.327)
    if L==9:
        g('Night watch | timber dormitory')
        wall(-4.887,3.756,6.798,2.748,timber=True)
        for i in range(4):
            u=-7.358+1.649*i
            b(O,u,2.637,.386,1.218,1.917,.214)
            b(F,u,2.637,.6,1.105,1.846,.198)
            b(N,u,2.277,.796,1.127,1.204,.076)
            b(B,u,2.732,.872,1.13,.048,.012)
            ball(F,u,3.245,.839,.478,.214,.099)
            for s in pair:
                for t in pair:
                    b(D,u+.56*s,2.637+.90*t,0,.114,.119,.927)
                    zc(A,u+.56*s,2.637+.90*t,.928,.071,.081)
            hit(u,2.637,1.213,1.926,.843)
            if i<3:
                pillar(u+.832,3.48,2.836,True)
                lamp(u+.832,3.236,1.73)
            g('Sleeping bay '+str(i+1))
        g('Watch office | desk and charts')
        rug(-4.61,-2.696,4.119,2.283,'wine')
        desk(-4.445,-3.17,2.755,.934)
        chart(-4.371,-3.169)
        globe(-3.435,-3.114,.887,.315)
        seat(-4.694,-2.072)
        hearth(-7.249,-2.098)
        g('Signal flags and rope lockers')
        rack(-2.178,-3.384,1.707,5)
        for i in range(5):
            u=-2.178+.298*(i-2)
            b((N,'red','bread','green',F)[i],u,-3.623,1.204,.216,.062,.927)
        for x in (2.038,2.831):cask(x,-3.359,.762)
        g('Great bell | carved oak gallows')
        x=4.19
        for s in pair:
            u=x+s*1.279
            b(H,u,2.387,0,.655,.95,.486)
            b(T,u,2.387,.479,.728,1.087,.125)
            b(O,u,2.387,.591,.31,.384,3.019)
            for k in (1.763,3.207,3.524):b(I,u,2.387,k,.362,.418,.092)
            edge(D,(u,2.387,2.354),(x+s*.455,2.387,3.356),.108,n=5)
            hit(u,2.387,.679,.991,3.493)
        b(O,x,2.387,3.29,3.436,.364,.346)
        b(B,x,2.387,3.051,.499,.49,.385)
        g('Great bell | bronze bell and clapper')
        for v,r,t,h in ((1.364,.911,.886,.122),(1.486,.883,.699,.26),(1.746,.699,.536,.995),(2.741,.536,.412,.232),(2.973,.412,.144,.151)):
            zc(B,x,2.387,v,r,h,t,24)
        for v,r in ((1.369,.918),(1.482,.895),(1.796,.711),(1.891,.682),(2.52,.593),(2.585,.583),(2.784,.532)):
            ring(A,x,2.387,v,r,.026,'z',24)
        for i in range(16):
            a=i*pi/8
            u=x+.633*cos(a);v=2.387+.633*sin(a)
            ball(A,u,v,2.191,.052,.052,.139,6,3)
        zc(I,x,2.387,.884,.059,.614)
        ball(B,x,2.387,.906,.137,.137,.18,10,5)
        hit(x,2.38,1.54,1.521,3.29)
        g('Signal battery | four brass horns')
        for i in range(4):
            y=-3.482+.547*i
            x=7.409-.218*i
            for s in pair:
                b(O,x+s*.401,y,0,.144,.246,.957)
                b(B,x+s*.401,y,.835,.189,.284,.116)
            for a,bx,r,t in ((-.884,-.548,.092,.054),(-.548,.469,.054,.102),(.469,.74,.102,.152),(.74,.97,.152,.259)):
                edge(B,(x+a,y,1.009+.121*a),(x+bx,y,1.009+.121*bx),r,t,14)
            edge(A,(x+.961,y,1.125),(x+1.003,y,1.133),.283,n=14)
            edge(D,(x+1.002,y,1.133),(x+1.012,y,1.134),.237,n=14)
            hit(x,y,1.73,.43,1.127)
        for s in pair:
            standard(7.64*s,1.827*s,-s)
            standard(2.04*s,-1.837*s,s)
    if L==10:
        def portrait(x,y,v,seed,w=1.148):
            g('Dynastic portraits | panel '+str(seed+1))
            cloth=('wine',N,'green','red',D)[seed%5]
            b(D,x,y,v,w+.146,.093,w*1.36+.169)
            b('black',x,y-.049,v+.048,w,.034,w*1.386)
            for i,m in enumerate((B,A,O,A)):
                wid=w+.12-.065*i
                for s in pair:
                    b(m,x+s*wid/2,y-.064-i*.017,v+.0325*i,.038,.084,w*1.36+.138-.065*i)
                    b(m,x,y-.064-i*.017,v+w*.68+.069+s*(w*.68+.069-.0325*i),wid,.087,.039)
            for j in range(7):
                ball(A,x+(j-3)*w*.128,y-.102,v+w*1.36+.146,.045,.051,.071+.141*(j==3),6,3)
            # A separately cut cameo, pearl collar, mantle and diadem for each sitter.
            # The hair, trim and eye line share the same local profile when reversed.
            hand=1 if seed in (0,3) else -1
            def panel(m,d,pts):
                verts=[(x+hand*w*u,y-d,v+t*w) for u,t in pts]
                if sum(a[0]*b[2]-b[0]*a[2] for a,b in zip(verts,verts[1:]+verts[:1]))<0:verts.reverse()
                face(m,verts)
            def spot(m,d,u,t,r,h):
                panel(m,d,[(u+r*cos(i*pi/8),t+h*sin(i*pi/8)) for i in range(16)])
            hair=(O,'#bc9463',D,'#d0c0a1')[seed]
            skin=('#d59a64','#c89061','#a86f44','#d8aa83')[seed]
            spot('#64432b',.082,0,.803,.37,.475)
            spot('#35291f',.084,0,.803,.353,.459)
            for k in range(16):
                a=pi*k/15
                spot(B,.085,.282*cos(a),.84+.352*sin(a),.011,.014)
            spot(hair,.091,-.036,.888,.179,.168)
            panel(skin,.095,[(-.061,.643),(-.051,.814),(.124,.798),(.089,.604)])
            panel(cloth,.097,[(-.372,.148),(-.322,.535),(-.229,.662),(-.083,.704),
                                (.018,.65),(.14,.692),(.291,.59),(.358,.15)])
            for i in pair:
                panel(B,.099,[(-.012,.474),(.201*i,.668),(.246*i,.63),(.009,.412)])
                panel(D,.102,[(.19*i,.598),(.288*i,.157),(.198*i,.157)])
                panel(hair,.107,[(.154*i,.901),(.212*i,.69),(.107*i,.736),(.073*i,.921)])
            panel('#80472d',.108,[(-.121,.95),(.107,.981),(.155,.894),(.206,.819),
                                    (.159,.805),(.126,.721),(.051,.701),(-.12,.835)])
            panel(skin,.112,[(-.103,.97),(.084,.978),(.146,.921),(.133,.876),(.182,.832),
                            (.129,.825),(.118,.75),(.076,.728),(-.019,.751),(-.089,.848)])
            panel(hair,.115,[(-.115,.782),(-.177,.926),(-.132,1.047),(.087,1.038),
                             (.137,.965),(.055,.952),(-.038,.89),(-.086,.885)])
            spot(skin,.118,-.053,.846,.025,.036)
            panel(hair,.116,[(.047,.895),(.082,.903),(.132,.892),(.085,.888)])
            panel(D,.119,[(.049,.87),(.119,.878),(.098,.858)])
            spot(F,.121,.098,.874,.004,.004)
            panel('wine',.117,[(.067,.789),(.13,.787),(.102,.779)])
            if seed%2==0:
                panel(hair,.122,[(-.066,.814),(.051,.766),(.116,.768),(.086,.637),(-.011,.706)])
            else:
                spot(A,.127,-.059,.817,.016,.017)
                spot(F,.129,-.054,.791,.013,.02)
            for i in range(9):
                a=pi*i/8
                spot(F,.124,.195*cos(a),.625-.187*sin(a),.016,.019)
            spot(A,.127,0,.393,.044,.053)
            spot(ruby,.128,0,.39,.027,.033)
            panel(B,.128,[(-.17,.986),(.14,.986),(.15,1.026),(-.182,1.026)])
            for i in range(5):
                u=-.149+.067*i
                panel(A,.13,[(u-.029,1.021),(u+.029,1.021),(u,1.083+.047*(i%2))])
        def ship(x,y,v,i):
            g('Maritime cases | caravel '+str(i+1))
            desk(x,y,1.944,.853,v)
            for s in pair:
                for t in pair:zc(B,x+.894*s,y+.352*t,v,.016,1.496,n=5)
                for zz in (v,v+1.476):
                    b(A,x,y+s*.352,zz,1.814,.033,.032)
                    b(A,x+s*.894,y,zz,.029,.731,.032)
            for j in range(4):
                a=.486+j*.088
                b(W if j%2 else D,x,y,v+.084+.064*j,a*2,.203+.043*j,.066)
            for j in range(3):
                u=x+.433*(j-1)
                h=v+1.071+.184*(j==1)
                zc(W,u,y,v+.269,.022,h-v-.269)
                for k in range(2):
                    p=h-.117-.308*k
                    edge(B,(u-.213,y,p),(u+.213,y,p),.014)
                    for j2 in range(4):
                        def sail(t):return (y-.037-.055*sin(t*pi/4),p-.063*t)
                        a,z=sail(j2)
                        c,l=sail(j2+1)
                        vs=[(u-.179,c,l),(u+.179,c,l),(u+.179,a,z),(u-.179,a,z)]
                        face(F,vs)
                        face(F,vs[::-1])
                edge(D,(u,y,h),(x+.668*(1 if j>0 else -1),y,v+.351),.006,n=4)
            face('red',[(x,y,v+1.255),(x,y,v+1.103),(x+.304,y,v+1.181)])
        g('Portrait court | wine damask screen')
        wall(-4.652,7.244,6.479,3.558,timber=True)
        for j in range(3):portrait(-7.105+2.362*j,7.058,.861,j)
        for j in range(2):
            x=-5.893+2.341*j
            g('Marble sentinel '+str(j+1))
            effigy(x,6.413,True)
            lamp(x,6.696,2.615)
        g('North aisle | upholstered benches')
        for x in (-7.058,-4.689,-2.39):
            b(O,x,6.539,0,1.35,.507,.437)
            b('wine',x,6.503,.432,1.433,.533,.139)
            hit(x,6.53,1.385,.51,.554)
        g('West atelier | charcoal and oils')
        wall(-7.948,4.35,5.696,2.819,True,True)
        rug(-6.183,3.728,3.287,3.669,'wine')
        desk(-6.298,2.435,1.914,.853)
        chart(-6.298,2.435)
        zc('clay',-5.599,2.487,.887,.123,.194,.099)
        for i in range(7):
            a=(-5.594,2.484,1.012)
            p=(-5.616+.143*cos(i),2.478+.127*sin(i),1.353+.049*sin(i*3))
            edge(W,a,p,.014)
            ball(C if i%2 else 'red',*p,.021,.021,.056,6,3)
        for s in pair:edge(W,(-6.29+s*.494,4.417,.023),(-6.28,4.499,2.113),.045)
        edge(O,(-6.281,4.486,2.109),(-6.299,5.148,.024),.048)
        hit(-6.299,4.692,.983,.757,1.979)
        portrait(-6.29,4.354,.676,3,.857)
        g('Gilded light well | reflecting glass')
        for s in pair:
            x,y=-s*2.923,s*3.393
            b(N,x,y,.017,2.517,2.568,.034)
            for i in range(5):
                for j in range(5):
                    b(('#183c45','#214649','#21363d')[(i+j)%3],x+.485*(i-2),y+.493*(j-2),.051,.465,.476,.011)
            for t in pair:
                b(T,x,y+1.255*t,.017,2.609,.125,.147)
                b(T,x+1.255*t,y,.017,.125,2.609,.147)
                for i in range(7):
                    for X,Y in [(x+(i-3)*.412,y+1.255*t),(x+1.255*t,y+(i-3)*.412)]:
                        zc(S,X,Y,.164,.077,.57,.054,n=6)
                        zc(T,X,Y,.724,.056,.142,.097,n=6)
                b(T,x,y+1.255*t,.848,2.609,.16,.113)
                b(T,x+1.255*t,y,.848,.16,2.609,.113)
            hit(x,y,2.62,2.62,.953)
        g('East exhibit | naval history')
        rug(6.27,-3.695,3.749,4.32,'wine')
        wall(7.998,-3.693,4.449,2.839,True,True)
        for i in range(3):ship(6.218,-2.091-i*1.496,.784,i)
        for s in pair:
            standard(s*4.681,-s*1.624,s,2.634,'wine')
            flowers(s*7.332,-s*1.964)
    if L==11:
        def bird(x,y,v,white=False):
            m='black' if not white else 'wood'
            k='linen' if white else 'iron'
            for s in pair:
                zc(B,x+.043*s,y,v,.012,.119,n=5)
            ball(m,x,y,v+.219,.211,.109,.159,9,6)
            ball(k,x+.149,y,v+.329,.098,.102,.134)
            ball(m,x+.169,y,v+.401,.098,.089,.083)
            for s in pair:
                ball(k,x-.063,y+s*.072,v+.247,.193,.051,.083)
                for i in range(5):
                    edge('#ad8761' if white else '#2c303d',(x+.042-i*.036,y+s*.109,v+.271),
                         (x-.088-i*.044,y+s*.103,v+.208-.008*i),.023,.004,5)
                zc(B,x+.043*s,y,v+.057,.019,.028,n=6)
                ball(A,x+.192,y+.082*s,v+.411,.017,.014,.015,6,3)
            edge(D if white else I,(x+.231,y,v+.39),(x+.357,y,v+.376),.044,.003,n=5)
            for j in range(3):
                edge(m,(x-.11,y,v+.238),(x-.417,y-.051+j*.05,v+.135),.053,.018,n=5)
        def perch(x,y,h,white):
            for i in range(3):
                a=2*pi*i/3
                edge(W,(x,y,.145),(x+.291*cos(a),y+.291*sin(a),.05),.044)
            zc(O,x,y,.074,.049,h-.075)
            for v in (.153,h-.075):zc(B,x,y,v,.072,.069)
            edge(W,(x-.288,y,h),(x+.288,y,h),.054)
            bird(x,y,h+.043,white)
            hit(x,y,.348,.342,h)
        g('Stargazer | tracery windows')
        for j in range(3):arch_end(-2.571-1.992*j,5.114,1.97)
        for x in (-7.679,7.658):
            wall(x,3.398,3.588,1.33,True)
            lamp(x-.179*(1 if x>0 else -1),2.149,1.343)
        g('Brass telescope | azimuth mount')
        x,y=-3.894,3.351
        rug(x,y,3.669,2.799,'wine')
        zc(O,x,y,.032,.618,.147,n=12)
        zc(B,x,y,.172,.604,.076,n=12)
        for a in range(3):
            a*=2*pi/3
            edge(W,(x+.501*cos(a),y+.501*sin(a),.21),(x,y,1.163),.071,.054)
        zc(B,x,y,1.076,.132,.332)
        edge(B,(x,y-.262,1.509),(x,y+.263,1.509),.102)
        def point(v):return (x+v,y,1.544+.315*v)
        for i,(u,v,r) in enumerate(((-1.365,-1.01,.072),(-1.01,-.47,.092),(-.47,.36,.142),(.36,1.19,.199))):
            edge(A if i%2 else B,point(u),point(v),r,r*1.216,16)
            edge(D,point(v-.07),point(v),r*1.297,n=16)
            edge(B,point(v-.121),point(v-.073),r*1.32,n=16)
        edge('glass',point(1.189),point(1.199),.214,n=16)
        hit(x,y,2.32,.996,1.97)
        g('Survey instruments | celestial globe')
        zc(O,-6.771,2.797,0,.187,.797,.113)
        zc(W,-6.771,2.797,.791,.412,.062)
        globe(-6.771,2.797,.851,.472)
        hit(-6.771,2.797,.843,.843,1.638)
        g('Raven weather vane')
        x,y=-7.651,4.671
        zc(H,x,y,0,.301,1.403)
        zc(B,x,y,1.394,.054,2.116)
        for v in (1.417,2.066,2.514,3.16,3.422):zc(A,x,y,v,.093,.102)
        edge(A,(x-.293,y,2.654),(x+1.384,y,2.654),.022)
        edge(B,(x-.283,y,2.654),(x-.347,y,2.654),.093,.001)
        for i in range(8):
            a=x+.721+i*.114
            vs=[(u,y+.061*sin(6*u),z+.061*sin(8*u)) for u,z in [(a,2.47),(a+.114,2.47),(a+.114,2.85),(a,2.85)]]
            face(C,vs); face(C,vs[::-1])
        bird(x+.124,y,3.489)
        g('East office | pigeonholes and dispatches')
        wall(4.524,5.193,6.246,2.798,timber=True)
        for j in range(8):
            x=2.464+.454*j
            b(W,x,4.981,.084,.053,.522,2.28)
            if j==7:break
            for k in range(6):
                b(O,x+.229,4.99,.117+k*.427,.451,.499,.042)
                if k==5:break
                edge(F,(x+.273,5.156,.271+k*.427),(x+.194,4.702,.243+k*.427),.081,n=7)
        hit(4.056,5.009,3.317,.572,2.37)
        bookshelf(1.907,4.841,.919)
        desk(4.696,3.386,2.381,1.004)
        chart(4.696,3.386)
        seat(5.531,2.432)
        for s in pair:
            u=7.19*s if s>0 else -5.891
            zc(O,u,3.496,0,.214,.56,.277)
            zc(B,u,3.496,.516,.28,.055)
            for i in range(6):
                a=i*pi/3
                edge(F,(u,3.496,.385),(u+.244*cos(a),3.496+.212*sin(a),1.189+.192*cos(3*a)),.063,n=8)
            hit(u,3.496,.488,.481,.969)
        for s in pair:
            g('Rookery' if s<0 else 'Falcon mews')
            low=-5.216 if s<0 else -3.818
            merlons(s*4.59,low,6.159)
            wall(7.649*s,(low-1.668)*.5,abs(low)-1.668,1.479,True)
            rug(4.457*s,(low-1.411)*.5,4.075,abs(low)-1.826,N)
            for j in range(4):
                x=s*(2.427+j*1.044)
                perch(x,-2.088+.192*(1 if j%2 else -1),1.026+.229*(j%3),s>0)
            for t in pair:standard(1.935*s,1.857*t,s,2.552)
        g('Rookery | nesting boxes')
        for i in range(5):
            x=-7.083+i*.844
            b(D,x,-4.716,.109,.807,.433,1.758)
            for t in pair:b(W,x+t*.391,-4.943,.108,.062,.41,1.824)
            for j in range(3):
                b(O,x,-4.924,.123+j*.624,.804,.468,.047)
                if j<2:
                    ball('bread',x,-4.967,.182+j*.624,.252,.139,.107)
                    for k in pair:ball(F,x+k*.075,-5.019,.286+j*.624,.053,.042,.081,6,3)
            hit(x,-4.836,.8,.543,1.82)

    if L==7:
        g('Blacksmith | wrought copper hood and forge irons')
        x,y=-11.069,9.703
        for s in pair:
            u=x+s*1.025
            for j in range(3):
                b(I,u,y-.667,.121+j*.423,.352,.055,.074)
                for t in pair:ball(B,u+.111*t,y-.706,.156+j*.423,.026,.026,.026,5,3)
            edge(I,(u,y-.647,2.182),(x+.402*s,y-.363,3.221),.051,n=5)
            for i in (0,1):
                edge(B,(x+s*(.75+i*.293),y-.57,2.203),
                     (x+s*(.318+i*.105),y-.304,3.208),.023,n=5)
        for i in range(7):
            quatrefoil(x+.312*(i-3),y-.572,2.261,.094)
        for v in (2.143,3.241):b(B,x,y,v,2.503 if v<3 else .93,1.153 if v<3 else .641,.052)
        g('Warden | trophy shield and fluted helms')
        for j in range(3):
            x,y=6.239+1.141*j,9.455
            for i in range(3):
                zc(B if i%2 else I,x,y,1.046+.074*i,.284-i*.025,.057,.266-i*.025,10)
            for s in pair:
                for i in range(4):
                    u=x+s*(.084+.036*i)
                    edge(B,(x+.016*s,y-.222,1.385),(u,y-.205+.017*i,1.688),.012,n=5)
                for i in range(3):b(I,x+s*(.027+.026*i),y-.154,1.888,.012,.023,.054)
            b(B,x,y-.171,1.864,.017,.024,.208)
            for i in range(7):
                a=i*pi/11
                edge('red',(x,y-.019,2.132),(x-.024*i,y+.23*sin(a),2.162+.178*cos(a)),.04,.01,6)
        for i in range(4):
            for j in range(2):
                x=9.272+.828*i
                y=10.132
                for t in pair:
                    for k in range(3):
                        quatrefoil(x+.278*t,y,1.18+j*1.348+.153*k,.041)
        g('Fletcher | wrapped grips and linen vanes')
        for i in range(4):
            for j in range(9):
                edge(D if j%2 else B,(10.841+j*.035,-2.024,.951+.517*i),
                     (10.873+j*.035,-2.024,.951+.517*i),.04,n=6)
        for i in range(7):
            y=-6.192+i*.106
            for t in pair:
                face(F if i%2 else 'red',[(8.421,y,.929),(8.531,y+.041*t,.929),
                                         (8.693,y+.033*t,.929),(8.632,y,.929)][::(-t)])
    if L==8:
        g('Gate finials | watch and quartermaster')
        for s in pair:
            for x in (s*1.638,s*9.119,s*5.412):
                y=-5.155
                zc(H,x,y,.994,.214,.307,n=8)
                zc(T,x,y,1.293,.253,.103,n=8)
                zc(S,x,y,1.39,.184,.312,.095,8)
                zc(A,x,y,1.689,.109,.205,.002,6)
                quatrefoil(x,y-.213,1.157,.094)
            g(('East' if s>0 else 'West')+' | bronze ballista windlass')
            x,y=6.668*s,3.203
            edge(B,(x-.817*s,y-.41,.936),(x-.817*s,y+.41,.936),.042,n=6)
            for t in pair:
                ring(B,x-.814*s,y+.326*t,.936,.174,.019,'y',10)
                for j in range(5):
                    a=2*pi*j/5
                    edge(O,(x-.814*s,y+.326*t,.936),
                         (x-.814*s+.174*cos(a),y+.326*t,.936+.174*sin(a)),.021,n=4)
                edge(F,(x-.814*s,y+t*.073,.968),(x-.596*s,y,1.076),.016,n=5)
            for i in range(12):
                a=pi*i/6
                zc(A,x+.464*cos(a),y+.464*sin(a),.288,.037,.041,n=6)
        g('Compass route | double gold ribbon')
        for s in pair:
            for k in range(7):
                for t in pair:
                    x=s*(2.59+k*.97)
                    for a in pair:
                        face(A,[(x+.107*a,.335*t,.024),(x,.335*t+.067*a,.024),(x,.335*t-.067*a,.024)])
    if L==9:
        g('Dormitory | ribbed windows above the bunks')
        for i in range(4):
            x=-7.358+1.649*i
            bay(x,3.618,1.059,1.031,1.612,timber=True)
            for t in pair:
                for k in range(3):
                    b(A if k==1 else B,x,2.283+t*(.434+k*.041),.875,1.084,.022,.006)
                b(O,x,2.637+t*.893,.16,1.046,.069,.204)
            for j in range(7):
                k=x+.162*(j-3)
                b(W,k,1.74,.152,.152,.074,.418)
                ball(B,k,1.683,.343,.021,.015,.021,5,3)
        g('Bell tower | oak spandrels and original bronze foundry pattern')
        x,y=4.19,2.387
        for s in pair:
            for j in range(7):
                def crown(k):
                    a=k*pi/14
                    return x+s*1.117*cos(a),y-.154,2.286+.975*sin(a)
                edge(D,crown(j),crown(j+1),.083,n=6)
                a,b1,c=crown(j)
                edge(B,(a,b1-.079,c),(crown(j+1)[0],b1-.079,crown(j+1)[2]),.021,n=4)
            for v in (1.807,3.246,3.563):
                quatrefoil(x+1.279*s,y-.213,v,.081)
        for i in range(32):
            a=pi*(i+.5)/16
            def fleur(k,v):
                r=.704-.164*(v-1.746)
                return x+r*cos(k),y+r*sin(k),v
            z=2.01+.16*(i%2)
            face(A if i%2 else D,[fleur(a-.078,z),fleur(a,z-.137),fleur(a+.078,z),fleur(a,z+.137)])
        g('Guard desk | writing implements and dispatch slips')
        for j in range(3):
            b('linen',-5.376,-3.21,.888+.016*j,.401,.304,.015,j*8-6)
        zc('wine',-5.35,-3.208,.934,.058,.012,n=9)
        zc(I,-5.424,-2.917,.889,.081,.127,.049,7)
        edge(B,(-5.424,-2.917,1.007),(-5.505,-2.913,1.29),.011,n=4)
        edge(F,(-5.444,-2.917,1.073),(-5.553,-2.91,1.384),.047,.009,6)
    if L==10:
        g('Gallery | gilded damask panels and lancets')
        for j in range(3):
            x=-7.105+2.362*j
            b('wine',x,7.109,.061,1.45,.047,3.351)
            for t in pair:
                b(A,x+.707*t,7.071,.092,.028,.034,3.329)
                for k in range(12):quatrefoil(x+.669*t,7.065,.203+.274*k,.038)
                zc(B,x+t*.646,6.372,.614,.075,.145,.046,6)
                candle(x+t*.646,6.372,.756)
        for j in range(2):
            x=-5.893+2.341*j
            bay(x,7.113,.833,.514,2.873)
        for i in range(3):
            bay(7.863,-2.161-1.529*i,1.179,.667,2.023,True)
            bay(-7.812,2.429+1.667*i,1.371,.553,2.124,True,-1)
        g('Light courts | turned rails and corner fleurettes')
        for s in pair:
            x,y=-s*2.923,s*3.393
            for t in pair:
                for j in pair:
                    X,Y=x+1.255*t,y+1.255*j
                    zc(S,X,Y,.947,.125,.107,.088,8)
                    zc(B,X,Y,1.049,.102,.072,.057,8)
                    zc(A,X,Y,1.118,.078,.192,.003,6)
                b(A,x,y+1.255*t,.963,2.449,.047,.013)
                b(A,x+1.255*t,y,.963,.047,2.449,.013)
                for k in range(6):
                    a=(k-2.5)*.412
                    for u,v in ((a,t*1.255),(t*1.255,a)):
                        for j in pair:
                            X,Y=(j*.156,0) if u==a else (0,j*.156)
                            edge(T,(x+u+X,y+v+Y,.621),(x+u,y+v,.811),.031,n=4)
        g('Shipwright | gunports, gilding and silk ensigns')
        for i in range(3):
            y=-2.091-i*1.496
            for t in pair:
                for k in range(10):
                    b('black',6.218+(k-4.5)*.125,y+t*.169,1.069,.071,.027,.043)
                b(A,6.218,y+t*.174,1.12,1.487,.019,.015)
                for j in pair:
                    zc(B,6.218+.894*j,y+t*.352,2.287,.056,.116,.004,6)
    if L==11:
        g('Rookery | brass azimuth scales')
        for k in range(36):
            a=k*pi/18
            b(A,-3.894+.552*cos(a),3.351+.552*sin(a),.249,.082 if k%3==0 else .041,.016,.01,k*10)
        for t in pair:
            ring(B,-3.894,3.351+t*.212,1.509,.209,.018,'y',14)
            for i in range(8):
                angle=i*pi*.25
                edge(B,(-3.894,3.351+t*.212,1.509),
                     (-3.894+.208*cos(angle),3.351+t*.212,1.509+.208*sin(angle)),.012,n=4)
        g('Dispatch wall | wax seals and tide table')
        bay(6.723,5.057,1.306,.688,1.917,timber=True)
        for j in range(7):
            for k in range(5):
                x,z=2.658+.454*j,.243+k*.427
                edge(B,(x,4.697,z),(x,4.719,z),.056,n=6)
                edge('wine' if (j+k)%3 else 'red',(x,4.681,z),(x,4.697,z),.041,n=6)
        g('Rookery | scalloped eaves and nest ledges')
        for j in range(5):
            x=-7.083+j*.844
            for t in pair:
                box(O,x+t*.215,-4.869,1.93,.504,.641,.102,0,t*27)
                edge(B,(x,-4.543,2.042),(x+t*.442,-4.543,1.82),.026,n=5)
            quatrefoil(x,-4.492,1.765,.097)
            for v in (.381,1.124):
                ring(B,x,-4.492,v,.158,.019,'y',10)
                edge('black',(x,-4.508,v),(x,-4.487,v),.146,n=12)
    if L==10:
        g('Light court | gilded leaves under the reflecting glass')
        for s in pair:
            x,y=-s*2.923,s*3.393
            # Tiny gilt veins catch light between the balusters.
            for i in range(8):
                a=i*pi/4
                def leaf(u,v,z):return (x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a),z)
                face(B,[leaf(.098,0,.068),leaf(.673,-.188,.068),
                        leaf(1.126,0,.068),leaf(.673,.188,.068)])
                face('green' if i%2 else '#39554a',
                     [leaf(.214,0,.071),leaf(.687,-.144,.071),
                      leaf(1.046,0,.071),leaf(.687,.144,.071)])
                face(A,[leaf(.19,0,.073),leaf(.593,-.019,.073),
                        leaf(1.038,0,.073),leaf(.593,.019,.073)])
            zc(A,x,y,.064,.149,.023,n=12)
            zc('wine',x,y,.087,.106,.018,.067,8)
    if L==11:
        g('Astronomer | dial around the lift compass')
        # Stop shy of the wood perches and keep the entire lift panel exposed.
        for k in range(96):
            a=pi*k/48
            def pos(r,j):return (r*cos(a+j*pi/48),r*sin(a+j*pi/48),.011)
            for u,v,c in ((1.881,1.906,A),(2.098,2.112,B)):
                face(c,[pos(u,0),pos(v,0),pos(v,1),pos(u,1)])
            face(A if not k%4 else N,[pos(1.918,.445),pos(2.084 if k%4==0 else 1.996,.32),
                                       pos(2.084 if k%4==0 else 1.996,.68),pos(1.918,.555)])
        g('Bird chambers | iron and amber sconces')
        for s,y in ((1,-3.818),(-1,-5.216)):
            x=7.649*s
            for k in range(3):
                zc(H,x,y,.91+k*.269,.201-k*.033,.265,.171-k*.033,8)
            lamp(x,y,1.702)
        for u in (2.174,5.918):
            edge(B,(u,5.057,2.455),(u,4.606,2.455),.034,n=5)
            lamp(u,4.606,1.849)

middle_court(level)
