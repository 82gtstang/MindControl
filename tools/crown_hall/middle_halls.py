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
            for a in (-1,1):
                t=y+a*.027
                edge(A,(p,t,h-.898),(p+j*.292,t,h-.661),.058,.006)
                edge(A,(p,t,h-.924),(p+j*.228,t,h-.811),.04,.003)
        ball(A,p,y,h-.849,.072,.046,.187)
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
        b('glass',x,y,.626,w,.067,1.77)
        b(T,x,y,.5,w+.2,.251,.16)
        for i in range(5):
            u=x+w*(i-2)/4
            b(T if i%2==0 else H,u,y-.063,.654,.075 if i%2==0 else .028,.124,1.704)
        for j in range(3):b(H,x,y-.046,1.033+.484*j,w,.058,.037)
        for s in pair:
            for i in range(5):
                def at(a):return (x+s*w*.5*(1-a*a),y-.069,2.348+.755*a)
                p,q=at(i/5),at((i+1)/5)
                edge(T,p,q,.069)
                vertices=[(x,y,2.312),p,q]
                face('glass',vertices if s>0 else vertices[::-1])
        ring(B,x,y-.108,2.576,.259,.026,'y',12)
        for i in range(4):
            a=i*pi/2
            ring(T,x+.124*cos(a),y-.107,2.576+.124*sin(a),.111,.019,'y',8)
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
            # Layers of shallow relief retain legibility with the mobile material.
            for m,u,t,rx,rz,fwd in ((cloth,0,.391,.332,.327,.106),('brass',0,.597,.222,.089,.112),
                ('clay',0,.89,.207,.265,.113),('bread',.019,.839,.155,.204,.122),
                (O,-.017,1.002,.184,.112,.133),('linen',.052,.844,.044,.029,.142),
                (D,.053,.844,.019,.017,.148),('clay',-.016,.702,.06,.021,.145)):
                ball(m,x+u*w,y-fwd,v+t*w,rx*w,.011,rz*w,10,6)
            for i in range(5):
                u=x+(i-2)*.067*w
                zc(A,u,y-.141,v+1.052*w,.034,.124*w+.038*(i%2),.003,5)
            for i in range(8):
                a=i*pi/7
                ball(A,x+.184*w*cos(a),y-.132,v+(.55-.237*sin(a))*w,.029,.016,.033,6,3)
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
        g('Inlaid marble promenade')
        for i in range(-10,11):
            for j in range(-7,10):
                x,y=.758*i,.758*j
                if abs(x)<.37 and abs(y)<.37:continue
                if (x>0 and y>1.62) or (x<0 and y< -1.62) or x==0:continue
                if abs(x)<1.139 and abs(y)<1.139:continue
                b('coal' if (i+j)%2 else 'marble',x,y,.002,.748,.748,.013)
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
                    b(('glass','sky',C)[(i+j)%3],x+.485*(i-2),y+.493*(j-2),.051,.465,.476,.011)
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

middle_court(level)
