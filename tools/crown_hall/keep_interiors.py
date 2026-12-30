"""Hand built Crown keep rooms 03–06. +Y is the map's north edge.
The stair builder owns the shell and the stair apertures on these floors.
"""
def lower_keep_furnishings(L):
    import math as m
    import random as rand
    R=rand.Random(7023+L)
    pi,s,c=m.pi,m.sin,m.cos
    palette.update(garnet='6e1628',velvet='9c2033',damask='ad574d',wheat='c78736',
                   fern='233e2b',sage='63863f',laurel='807f43',lilac='9559b1',
                   apple='f5ced7',peach='ffd29f',paper='d2ad75',ink='2f241d',
                   ocean='233b68',lake='316687',ivory='f8e8c8',onyx='35303a',
                   chestnut='9f5633',pine='16464a',pewter='7e898e',greenTile='276047',
                   stainedAmber='ef9d42',stainedJade='25988d',stainedRuby='b62432',
                   stainedAzure='2d68cc',stainedPearl='ffe4ad')
    def label(txt):
        group(('%02d | '%L)+txt)
    def segment(mat,x,y,z,X,Y,Z,r,n=5,t=None):
        rod(mat,(x,y,z),(X,Y,Z),r,n,t)
    def ring(mat,x,y,z,r,w,n=32):
        for i in range(n):
            a,b=2*pi*i/n,2*pi*(i+1)/n
            segment(mat,x+r*c(a),y+r*s(a),z,x+r*c(b),y+r*s(b),z,w,4)
    def tile(mat,x,y,z,w,d,h=.007,deg=0.0):
        box(mat,x,y,z,w,d,h,deg)
    def sunburst(x,y,z,r,petals=8,dye='brass',tip='gold'):
        # Flat inlaid facets, light and dark on opposite sides of each ray.
        def p(a,d):return (x+r*d*c(a),y+r*d*s(a),z)
        for j in range(petals):
            a=2*pi*j/petals
            for f,col in ((1,dye),(-1,tip)):
                ray=[p(0,0),p(a,1 if not j%2 else .74),p(a+f*pi/petals,.31)]
                face(col,ray[::f])
    def lancet(x,y,angle,base,h,w,dye):
        # Leaded glass in two pointed lights and a small six-petal rose.
        a=m.radians(angle)
        def p(u,z,v=0):return (x+u*w*c(a)+v*s(a), y+u*w*s(a)-v*c(a),base+z*h)
        def light(u,r,t,q,col,mat,v,th):
            # Circular haunches ending at a sharp apex.
            def nodes(f):
                return [p(u+f*r,0,v)]+[p(u+f*r*(1-i*i/16),t+q*i/4,v) for i in range(5)]
            left,right=nodes(-1),nodes(1)
            face(col,right+left[-2::-1])
            for side in (left,right):
                for A,B in zip(side,side[1:]):rod(mat,A,B,th,4)
        light(0,.5,.64,.36,'iron','trim',0,.047)
        for f in (-1,1):
            light(f*.243,.214,.54,.18,'stainedPearl','brass',.015,.023)
            for row in range(4):
                for j in range(2):
                    u=f*(.144+j*.197)
                    t=.077+row*.133
                    face(dye if (row+j)%2 else 'stainedAmber',
                         [p(u+du,t+dt,.023) for du,dt in ((0,-.062),(.091,0),(0,.062),(-.091,0))])
        for i in range(6):
            b=i*pi/3
            def opal(phi,r):return p(r*c(phi),.803+r*w/h*s(phi),.012)
            face('stainedRuby' if i%2 else 'stainedAmber',
                 [opal(b,.018),opal(b-.42,.072),opal(b,.135),opal(b+.42,.072)])
        box('trim',*p(0,0,.004),w+.135,.106,.087,angle)
        box('gold',*p(0,0,.062),w+.067,.02,.026,angle)
    def chapel_glass():
        label("Keep | Jewel-glass lancets and rose lights")
        dye={3:'stainedJade',4:'stainedRuby',5:'stainedAmber',6:'stainedAzure'}[L]
        for f in (-1,1):
            for u in (-2.7,2.7):lancet(f*6.694,u,-f*90,1.234,1.861,1.49,dye)
        for u in ({3:(-4.24,0,4.24),4:(-5.21,4.24),5:(-3.93,0,5.13),6:(-4.24,0,4.24)})[L]:
            lancet(u,7.145,0,.899,2.246,1.52,dye)
    def bordered(x,y,w,d,mat='garnet',trim='gold'):
        tile(mat,x,y,.017,w,d,.022)
        for dx in (.062,.14):
            for f in (-1,1):
                tile(trim,x+f*(w*.5-dx),y,.030,.017,d-2*dx)
                tile(trim,x,y+f*(d*.5-dx),.030,w-2*dx,.017)
        for k in range(2):
            n=max(2,round((w,d)[k]*3.8))
            for j in range(n):
                u=((j+.5)/n-.5)*((w,d)[k]-.19)
                for f in (-1,1):
                    dx,dy=(u,f*(d*.5-.10)) if not k else (f*(w*.5-.1),u)
                    tile(trim,x+dx,y+dy,.032,.055,.055,.005,45)
    def base(x,y,w,d,h=.79):
        box('wood',x,y,h-.048,w,d,.096)
        for f in (-1,1):
            box('dark',x,y+f*(d*.5-.075),h-.138,w-.12,.067,.118)
            box('brass',x,y+f*(d*.5-.036),h-.135,w-.12,.009,.019)
            for e in (-1,1):
                a,b=x+f*(w*.5-.104),y+e*(d*.5-.104)
                box('oak',a,b,(h-.08)*.5,.089,.089,h-.08)
                box('dark',a,b,.075,.122,.122,.15)
        block(x,y,h*.5,w,d,h)
    def stool(x,y,deg=0,cloth='garnet',back=True):
        a=m.radians(deg)
        def local(mat,X,Y,z,w,d,h):
            box(mat,x+X*c(a)-Y*s(a),y+X*s(a)+Y*c(a),z,w,d,h,deg)
        for i in (-1,1):
            for j in (-1,1):
                height=1.085 if j>0 and back else .435
                local('oak',i*.187,j*.183,height/2,.053,.053,height)
            if back:
                A=x+.187*i*c(a)-.183*s(a)
                B=y+.187*i*s(a)+.183*c(a)
                cyl('gold',A,B,1.105,.042,.118,5,.002)
        local('dark',0,0,.422,.465,.442,.071)
        local(cloth,0,0,.48,.43,.41,.061)
        if back:
            local(cloth,0,.182,.798,.354,.058,.467)
            local('brass',0,.183,1.036,.397,.07,.035)
            for side in (-1,1):
                local('brass',.196*side,0,.683,.059,.448,.045)
                local('oak',.196*side,-.179,.575,.044,.044,.217)
        h=1.1 if back else .51
        block(x,y,h*.5,.457,.457,h)
    def flower(x,y,z,k=1,col='ivory'):
        cyl('brass',x,y,z+.129*k,.11*k,.252*k,8,.143*k)
        cyl('gold',x,y,z+.249*k,.159*k,.036*k,8)
        for i in range(13):
            a=i*2.4
            r=.283*k*(i/13)**.5
            u,v=x+r*c(a),y+r*s(a)
            t=z+k*(.68-.19*(i/13)+R.random()*.08)
            segment('sage',x,y,z+.22*k,u,v,t,.012*k,4)
            ball('fern' if i%2 else 'sage',u,v,t-.09*k,.079*k,.065*k,.119*k,5,3)
            ball(col if i%3 else 'peach',u,v,t,.074*k,.068*k,.058*k,5,3)
    def lamp(x,y,z,k=1):
        cyl('brass',x,y,z+.025*k,.108*k,.05*k,7,.059*k)
        cyl('gold',x,y,z+.128*k,.038*k,.175*k,7,.024*k)
        cyl('brass',x,y,z+.23*k,.044*k,.045*k,7,.09*k)
        cyl('ivory',x,y,z+.33*k,.031*k,.16*k,7)
        cyl('flame',x,y,z+.473*k,.034*k,.131*k,6,.001*k)
    def candle_tree(x,y,h):
        cyl('brass',x,y,.054,.19,.103,8,.097)
        cyl('iron',x,y,h/2,.037,h,7)
        for i in (-1,0,1):
            u=x+i*.163
            p=h-.105*abs(i)
            segment('brass',x,y,h-.245,u,y,p,.019)
            lamp(u,y,p,.79)
    def ledge(x,y,z,w,d,mat='wood'):
        box(mat,x,y,z,w,d,.072)
        box('brass',x,y-d/2,z,w,.022,.024)
    def book(x,y,z,w=.32):
        for f in (-1,1):
            box("oak",x+f*w*.258,y,z+.018,w*.56,w*.727,.032,pitch=-10*f)
            box("ivory",x+f*w*.25,y,z+.063,w*.494,w*.69,.059,pitch=-10*f)
            def leaf(u,v):
                return (x+u*w,y+v*w,z+.098+.176*(u*f-.25)*w)
            for j in range(9):
                u=.11 if j<2 and f<0 else .19
                t=.257-j*.061
                end=f*.25+.184
                face('garnet' if j==8 else 'ink',[leaf(q,r) for q,r in (
                    (end-.184-u,t),(end,t),(end,t+.012),(end-.184-u,t+.012))])
            if f<0:
                face('red',[leaf(u,v) for u,v in ((-.45,.167),(-.355,.167),(-.355,.274),(-.45,.274))])
                face('gold',[(a,b,d+.001) for a,b,d in (leaf(u,v) for u,v in ((-.436,.18),(-.368,.18),(-.403,.26)))])
    def scroll(x,y,z,w=.45):
        for f in (-1,1):
            segment('paper',x+f*w*.46,y-.16,z+.039,x+f*w*.46,y+.16,z+.039,.038,7)
        box("ivory",x,y,z+.007,w*.902,.31,.013)
        for j in range(3):
            box('ink',x,y+.061-.04*j,z+.015,w*.48,.008,.004)
    def chest(x,y,w=.87):
        solid("oak",x,y,.224,w,.456,.448)
        for j in range(5):
            a=pi*(j+.5)/5
            box('wood',x,y+.228*c(a),.444+.148*s(a),w,.16,.043,roll=m.degrees(a)-90)
        for i in (-1,1):
            box("brass",x+i*w*.37,y,.291,.042,.482,.584)
        box("dark",x,y-.232,.44,w,.027,.055)
        box('gold',x,y-.258,.414,.1,.035,.134)
    def arch(x,y,w,turn=False,sill=0,door=False,screen=False):
        # Centre of opening on north-south or east-west wall. Arches spring
        # above the player's head. Door leaves fold tight against each jamb.
        a,b=((0,1) if turn else (1,0))
        def p(u,v,z):
            return (x+a*u-b*v,y+b*u+a*v,z)
        def plank(mat,u,v,z,length,depth,h):
            box(mat,*p(u,v,z),length,depth,h,90 if turn else 0)
        rise=2.15
        for side in (-1,1):
            u=side*w/2
            A,B,_=p(u,0,0)
            solid("oak" if screen else "stone",A,B,1.137,.194,.194,2.274)
            for z in (.113,2.136):
                plank('brass' if screen else 'trim',u,0,z,.279,.281,.187)
            if door:
                plank('wood',u+side*.06,.289,1.01,.082,.639,2.02)
                for z in (.21,1.59):plank('iron',u+side*.06,.29,z,.10,.654,.071)
            for mat,r,shift in (('wood' if screen else 'trim',.088,0),('gold' if screen else 'shade',.034,.102)):
                last=p(u,-shift,rise)
                for j in range(1,6):
                    t=j*.2
                    pos=p(u*(1-t*t),-shift,rise+.649*t)
                    rod(mat,last,pos,r,6)
                    last=pos
        plank("oak" if screen else "stone",0,0,3.076,w+.185,.22,.53)
        block(x,y,3.076,.22 if turn else w+.185,w+.185 if turn else .22,.53)
        if sill:
            plank('oak',0,0,sill/2,w-.164,.262,sill)
            plank('wood',0,0,sill,w,.495,.082)
            block(x,y,sill/2,.465 if turn else w,w if turn else .465,sill)
    def wall(x,y,w,d,screen=False):
        solid('oak' if screen else 'stone',x,y,1.68,w,d,3.36)
        for z in (.12,2.945,3.227):
            box('brass' if screen else 'trim',x,y,z,w+.034,d+.034,.078)
        if screen:
            for f in (-1,1):
                box('dark',x+f*(w/2-.047),y+f*(d/2-.047),1.58,.099,.099,3.16)
            n=round(max(w,d)/.272)
            for j in range(n):
                a=(j+.5)/n-.5
                box('wood',x+(a*w if w>d else 0),y+(a*d if d>w else 0),1.58,.031 if w>d else w+.045,.031 if d>w else d+.045,3.16)
    def fire(x,y,w=1.68,stove=False):
        # Hood, fireback, burning split logs and a carved mantel.
        col='greenTile' if stove else 'stone'
        box('coal',x,y+.23,.704,w,.1,1.399)
        box('shade',x,y,.104,w+.139,.689,.208)
        for f in (-1,1):
            box('trim' if not stove else col,x+f*(w/2-.102),y,.793,.203,.556,1.26)
            box('brass' if stove else 'trim',x+f*(w/2-.102),y,1.30,.28,.635,.19)
        for i in range(6):
            t=i/6
            box(col,x,y+.096*t,1.467+.137*i,w+.089-.45*w*t,.699-.218*t,.141)
            box('shade' if not stove else 'fern',x,y+.096*t,1.401+.137*i,w+.10-.45*w*t,.725-.218*t,.027)
        box(col,x,y+.11,2.76,w*.65,.419,1.221)
        box("brass",x,y-.352,1.383,w+.19,.064,.045)
        # Bronze fire dogs and twisted grate bars, green tile chimney bosses.
        for f in (-1,1):
            u=x+f*w*.291
            cyl('iron',u,y-.235,.43,.034,.49,7)
            ball('brass',u,y-.235,.695,.066,.066,.081,7,3)
        for j in range(-5,6):
            u=x+j*w*.048
            segment('iron',u-.033,y-.241,.214,u+.033,y-.241,.483,.016)
        box('iron',x,y-.241,.483,w*.592,.043,.039)
        for j in range(5):
            for i in range(-1,2):
                u=x+i*.173
                box('brass' if stove else 'oak',u,y-.142+j*.034,1.5+j*.137,.093,.116,.093,pitch=45)
        for h in (2.365,2.984):
            box('brass' if stove else 'trim',x,y+.116,h,w*.70,.468,.091)
        for j in range(4):
            box("dark",x,y-.069,.235+j*.056,w*.52,.116,.123,yaw=(-1)**j*16)
        for j in range(9):
            u=x+w*(j-4)*.054
            h=.37+.328*R.random()
            segment("amber",u,y-.037,.35,u+.047,y-.054,.35+h*.76,.098,6,.029)
            segment("flame",u,y-.089,.395,u-.047,y-.095,.35+h,.071,5,.003)
        block(x,y,1.31,w+.11,.694,2.62)

    def crock(x,y,z,col='clay',r=.096):
        cyl(col,x,y,z+.93*r,r*.8,1.86*r,7,r)
        cyl("brass",x,y,z+1.85*r,r*1.05,.193*r,7)
        cyl("dark",x,y,z+1.964*r,r*.804,.094*r,7)
    def produce(x,y,z,kind='apple'):
        cyl('wood',x,y,z+.05,.148,.098,8,.217)
        for j in range(10):
            a=2.4*j
            r=.149 if j<6 else .07
            col=R.choice(('red','sage','wheat')) if kind=='apple' else kind
            ball(col,x+r*c(a),y+r*s(a),z+.125+.081*(j>=6),.071,.072,.079,5,3)
    def pantry_rack(x,y,w,count,kind):
        solid('dark',x,y+.157,1.128,w,.073,2.256)
        block(x,y,1.128,w,.41,2.256)
        for f in (-1,1):
            box('oak',x+f*(w*.5-.041),y,1.137,.083,.41,2.273)
        for j in range(5):
            z=.101+.456*j
            ledge(x,y,z,w,.413)
            for t in range(count):
                xx=x+(t-(count-1)/2)*(w-.18)/count
                if kind in ('bread','cheese'):
                    if kind=='bread':
                        ball('bread',xx,y-.032,z+.149,.174,.139,.114,8,4)
                        for k in (-1,0,1):
                            box('ivory',xx+k*.063,y-.076,z+.244-.019*abs(k),.018,.112,.011,yaw=-22)
                    else:
                        cyl('wheat',xx,y,z+.148,.155,.222,9)
                        cyl('ivory',xx,y,z+.2,.157,.015,9)
                else:
                    crock(xx,y-.042,z+.04,R.choice(('pine','garnet','clay','linen','greenTile','steel')),.139)
    def refectory():
        label("Service | carved arcade and oak cupboards")
        for j in range(3):
            x=-2.593+j*1.592
            arch(x,2.727,1.592,sill=.92)
            for f in (-1,1):
                a=x+f*.369
                box('wood',a,2.578,.473,.669,.043,.746)
                box('dark',a,2.548,.473,.614,.031,.628)
                box('oak',a,2.522,.473,.569,.018,.573)
                crock(a,2.627,.966,'clay')
                for k in (-1,0,1):
                    q=a+k*.172
                    segment('brass',q,2.653,2.285,q,2.653,2.015,.01,4)
                    for i in range(3):
                        ball(('sage','wheat','red')[j],q+.021*(i%2),2.653,2.015-.093*i,.048,.056,.076,5,3)
            produce(x,2.665,.964,'bread')
        label("Service | kitchen doors")
        arch(2.2,2.727,1.637,door=True)
        wall(4.894,2.727,3.722,.168)
        arch(2.03,.013,2.06,turn=True,door=True)
        wall(2.03,1.869,.156,1.639)
        wall(2.03,-1.72,.156,1.42)
        arch(3.23,-2.426,1.577,door=False)
        wall(2.233,-2.426,.411,.153)
        wall(4.549,-2.426,1.09,.161)
        arch(5.923,-2.426,1.625,door=True)
        label("Service | tiled hearth and hanging copper")
        fire(3.52,2.333,1.596,True)
        for k in range(5):
            x=2.79+.384*k
            segment("brass",x,1.685,3.252,x,1.685,2.616,.013)
            segment("clay",x,1.717,2.516,x,1.643,2.516,.158,10)
            segment("brass",x,1.635,2.516,x,1.619,2.516,.139,10)
        segment('iron',2.592,1.685,3.235,4.528,1.685,3.235,.036)
        label("Service | chopping block and roast")
        base(3.671,.299,.855,1.757)
        ball('chestnut',3.67,.32,.958,.26,.376,.157,9,4)
        for f in (-1,1):
            segment('bread',3.67+f*.134,.122,.945,3.67+f*.217,-.102,.989,.096,6,.041)
            ball('ivory',3.67+f*.223,-.132,.996,.06,.069,.049,6,3)
        crock(3.641,1.016,.792,'steel')
        produce(3.688,-.32,.79,'leaf')
        label("Bakehouse | kneading bench and loaves")
        pantry_rack(5.78,2.325,1.69,4,'bread')
        wall(4.812,1.36,.149,2.589)
        base(6.297,-.185,.755,2.326)
        for j in range(5):
            ball("ivory",6.265+R.uniform(-.13,.13),-.991+j*.241,.856,.113,.111,.072,7,3)
        segment("wood",6.097,.586,.862,6.524,.743,.862,.066,7)
        segment("oak",6,.551,.862,6.614,.776,.862,.024,5)
        label("Dry stores | jars and cheese")
        for j in (0,1):
            u=3.257+2.335*j
            arch(u,-4.054,1.521,door=True)
            for f in (-1,1):
                if j==1 and f==1:wall(6.579,-4.054,.369,.154)
                else:wall(u+f*.956,-4.054,.389,.154)
            pantry_rack(u,-6.974,1.997,4,'cheese' if j else 'jars')
            for f in (-1,1):crock(u+f*.709,-6.149,0,'paper',.246)
        wall(4.43,-5.591,.124,3.128)
        wall(2.141,-5.591,.152,3.121)
        label("Common room | terracotta pavers")
        for i in range(17):
            for j in range(22):
                tile('clay' if (i+j)%3 else 'chestnut',-4.279+.366*i,-5.236+.352*j,.006,.359,.345,.011)
        for j in (0,1):
            x=-2.677+2.784*j
            label("Refectory | long table "+str(j+1))
            base(x,-.462,1.086,4.271)
            for f in (-1,1):
                base(x+f*.727,-.469,.301,3.866,.459)
            label("Refectory | checked linen "+str(j+1))
            tile("ivory",x,-.461,.802,.582,4.26,.014)
            # Single woven surface in place of hundreds of stacked boxes.
            for k in range(80):
                y0=-2.591+k*.05325
                for q in range(11):
                    u=x-.291+q*.582/11
                    col=('ivory','damask','garnet')[(k%2)+(q%2)]
                    face(col,[(u+dx,y0+dy,.812) for dx,dy in ((0,0),(.582/11,0),(.582/11,.05325),(0,.05325))])
            for f in (-1,1):
                box("ivory",x,-.462+f*2.143,.613,.582,.012,.39)
                for k in range(5):box("damask",x-.212+.106*k,-.462+f*2.154,.613,.053,.01,.39)
            label("Refectory | plates, cups, orchard fruit and flowers "+str(j+1))
            for side in (-1,1):
                for k in range(7):
                    y=-2.254+.592*k
                    X=x+.398*side
                    cyl('pewter',X,y,.814,.097,.042,10,.127)
                    cyl('brass',X,y,.837,.127,.006,10,.131)
                    cyl('ivory',X,y,.842,.11,.006,10)
                    # Cutlery, faceted goblet, wine and a serving at each place.
                    box('steel',X,y-.157,.802,.15,.024,.014)
                    box('dark',X+.079*side,y-.157,.802,.07,.02,.018)
                    cyl('brass',X,y+.199,.801,.046,.018,7,.018)
                    cyl('gold',X,y+.199,.838,.014,.064,6)
                    cyl('brass',X,y+.199,.906,.029,.081,8,.061)
                    cyl('wine',X,y+.199,.948,.052,.004,8)
                    ball('bread',X-.031,y,.871,.051,.063,.033,6,3)
                    for a in (-1,1):ball('red' if k%2 else 'sage',X+.044,y+a*.031,.869,.027,.025,.028,5,3)
                produce(x,-.42+side*.783,.821)
                lamp(x,-.433+side*1.668,.824)
            flower(x,-.389,.823,.858)
        label("Ingle | semicircular fireside snug")
        fire(-1.12,-4.179)
        for f in (-1,1):
            for k in range(5):
                a=(k+.5)*.245
                x=-1.12+f*(.891+1.152*s(a))
                y=-5.319+1.155*c(a)
                box("stone",x,y,.657,.313,.139,1.314,-f*m.degrees(a))
                box("trim",x,y,1.323,.327,.181,.089,-f*m.degrees(a))
                block(x,y,.672,.288,.194,1.344)
            candle_tree(-1.12+f*1.123,-4.877,1.281)
            stool(-1.12+f*.946,-6.177,-f*139)
        bordered(-1.12,-5.909,2.898,2.104)
        base(-1.12,-6.432,.612,.524,.58)
        lamp(-1.12,-6.432,.58,.83)
    def globe(x,y,r=.357):
        cyl('dark',x,y,.066,.268,.13,9,.189)
        cyl('oak',x,y,.42,.092,.631,7,.067)
        t=.78+r
        ball('paper',x,y,t,r,r,r,16,10)
        for i in range(15):
            a,b=R.uniform(0,pi*2),R.uniform(-1.22,1.22)
            ball('sage',x+r*.943*c(a)*c(b),y+r*.943*s(a)*c(b),t+r*.943*s(b),.096,.081,.075,6,3)
        ring('gold',x,y,t,r+.061,.024,18)
        for k in range(22):
            a,b=pi*k/11,pi*(k+1)/11
            segment('brass',x+(r+.063)*c(a),y,t+(r+.063)*s(a),x+(r+.063)*c(b),y,t+(r+.063)*s(b),.028)
        block(x,y,t*.66,r*2,r*2,t*1.32)
    def map_panel(x,y,z,w,h):
        box("paper",x,y,z,w,.038,h)
        for d in (-1,1):
            box('oak',x,y,z+d*h*.5,w+.14,.092,.085)
            box('garnet',x+d*w*.5,y,z,.081,.087,h)
        for k in range(8):
            a=k*.37
            X=x+w*(-.36+.1*k)
            Z=z+.153*h*s(a*2.58)
            ball('fern' if k%2 else 'sage',X,y-.019,Z,.087*w,.012,.126*h,8,4)
            for j in (-1,1):
                u=X+j*w*.034
                face('shade',[(u-w*.041,y-.035,Z),(u+w*.041,y-.035,Z),(u,y-.035,Z+h*.152)])
        for i in range(12):
            a,b=i/12,(i+1)/12
            segment('lake',x+w*(a-.5)*.88,y-.044,z+.152*h*s(a*11),x+w*(b-.5)*.88,y-.044,z+.152*h*s(b*11),.012)
    def rack(x,y,w,h,parcels=False):
        solid('dark',x,y+.165,h/2,w,.066,h)
        block(x,y,h/2,w,.387,h)
        for k in range(6):
            z=.12+k*(h-.224)/5
            ledge(x,y,z,w,.392)
            if k==5:break
            for j in range(6):
                u=x+w*(j-2.5)/6
                if parcels and j%2==0:
                    box("paper",u,y,z+.15,w/7,.31,.209)
                    box("dark",u,y,z+.15,.025,.322,.222)
                else:
                    for ix in range(2):
                        a=u+R.uniform(-.034,.034)
                        t=z+.112+ix*.149
                        segment("ivory",a,y+.14,t,a,y-.206,t,.069,7)
                        segment("paper",a,y-.206,t,a,y-.209,t,.049,7)
                        segment("dark",a,y-.209,t,a,y-.213,t,.017,6)
        for f in (-1,1):
            box('oak',x+f*w*.5,y,h*.51,.093,.395,h*1.02)
        if parcels:
            for j in range(-2,3):box("oak",x+j*w/6,y,h*.5,.042,.385,h)
    def relief(x,y):
        label("High council | octagonal oak map table")
        cyl("dark",x,y,.354,1.333,.708,8)
        for h,r,col in ((.095,1.397,'wood'),(.684,1.421,'brass'),(.756,1.63,'oak'),(.828,1.633,'brass'),(.873,1.618,'dark')):
            cyl(col,x,y,h,r,.074,8)
        cyl('lake',x,y,.913,1.347,.033,8)
        for j in range(8):
            a=j*pi/4
            cyl('brass',x+1.345*c(a),y+1.345*s(a),.458,.047,.598,7)
            u,v=x+2.079*c(a),y+2.079*s(a)
            label("Council | chair "+str(j+1))
            stool(u,v,m.degrees(a)-90)
            if j%2:lamp(x+1.47*c(a),y+1.47*s(a),.911,.82)
            else:scroll(x+1.44*c(a),y+1.44*s(a),.914,.243)
        label("Relief | carved coast and rivers")
        # Carve an irregular coast and winding valley into continuous terrain.
        def land(j,k):
            u,v=.058*j,.058*k
            sea=v+.45-.236*s(5*u)-.05*s(12*u)
            river=abs(u-.21*s(6*v))-.048+max(v-.61,0)
            dist=min(1.216-m.hypot(u,v),sea,river)
            h=.045+.016*s(13*u)*c(v*19)+.046*(v+.49)
            return x+u,y+v,.9295+min(h,dist*.76)
        for j in range(-21,21):
            for k in range(-21,21):
                pts=[land(j+i,k+t) for i,t in ((0,0),(1,0),(1,1),(0,1))]
                if max(p[2] for p in pts)<.9295:continue
                col='paper' if min(p[2] for p in pts)<.936 else R.choice(('sage','laurel','fern'))
                face(col,pts)
                X,Y,Z=pts[0]
                if Z>.963 and R.random()<.11:
                    cyl("fern",X,Y,Z+.045,.029,.119,5,.002)
        for i in range(8):
            a=pi*(i+.5)/4
            sunburst(x+1.366*c(a),y+1.366*s(a),.914,.087)
        label("Relief | snow peaks, watchtowers and army standards")
        for j in range(17):
            u=R.uniform(-.803,.757)
            v=.72-.35*abs(u)+R.uniform(-.117,.157)
            h=R.uniform(.142,.497)
            cyl("shade",x+u,y+v,1.019+.5*h,.187,h,6,.002)
            cyl("ivory",x+u,y+v,1.019+.804*h,.079,.421*h,6,.002)
        for j,(u,v) in enumerate(((-.671,.106),(.591,.182),(.441,-.613),(-.383,-.27))):
            for sx in (-1,1):
                for sy in (-1,1):
                    a,b=x+u+sx*.066,y+v+sy*.066
                    cyl("marble",a,b,1.067,.037,.248,6)
                    cyl("blue" if j%2 else "wine",a,b,1.217,.053,.091,6,.001)
            box("stone",x+u,y+v,1.032,.14,.14,.204)
            cyl("gold",x+u,y+v,1.26,.011,.589,5)
            box("wine" if j%2 else "blue",x+u+.077,y+v,1.438,.151,.021,.114)
    def war_room():
        # Limit the northeast office to the west of the up flight.
        x,y=-.762,-.774
        label("High council | scarlet and slate medallion")
        for r,z,col in ((3.31,.012,'onyx'),(2.95,.023,'brass'),(2.908,.031,'garnet'),(2.757,.038,'gold'),(2.729,.047,'wine')):
            cyl(col,x,y,z,r,.011,12)
        for j in range(60):
            a=2*pi*j/60
            dist=2.84*c(pi/12)/c((a%(pi/6))-pi/12)
            sunburst(x+dist*c(a),y+dist*s(a),.056,.117,6,'wheat','gold')
        for f in (-1,1):
            tile('brass',x+f*3.015,y,.008,.025,10.45)
            tile('brass',x,y+f*5.215,.008,6.04,.025)
        relief(x,y)
        label("High council | woven map and chart chest")
        wall(-1.411,4.535,4.659,.16)
        map_panel(-1.402,4.422,1.983,3.673,1.941)
        base(-1.377,4.002,2.447,.645)
        book(-1.382,3.948,.792,.56)
        for a in (-1,1):
            lamp(-1.41+a*.97,4,.791)
            candle_tree(-1.424+a*1.893,4.047,1.335)
        globe(-2.871,2.831,.309)
        chest(.185,3.805,.614)
        label("Records | cross passages")
        for a in (-3.928,2.478):
            for b in (-3.026,1.691):arch(a,b,1.594,True,door=True)
            for p,q in ((-5.66,-3.823),(-2.229,.894),(2.488,2.817)):
                wall(a,(p+q)*.5,.148,q-p)
        wall(-5.358,-.581,2.696,.136)
        wall(3.499,-.581,1.891,.136)
        label("Archives | pigeonholes and manuscript bench")
        rack(-5.375,-.949,2.344,2.498)
        base(-5.947,-3.823,1.269,1.054)
        book(-5.942,-3.76,.794,.566)
        lamp(-6.321,-3.847,.791,.805)
        stool(-5.91,-4.731,180)
        candle_tree(-6.393,-2.136,1.269)
        chest(-5.213,-5.783)
        label("Cartography | rack of charts")
        for k in range(3):
            u,v=3.941,-1.105-k*1.429
            for d in (-1,1):box('oak',u+d*.476,v,.866,.074,.098,1.732)
            map_panel(u,v,1.047,.886,1.079)
            box('wood',u,v,.23,1.049,.48,.121)
            block(u,v,.899,1.039,.246,1.798)
        base(4.836,-6.305,2.164,.801)
        scroll(4.836,-6.316,.795,.557)
        lamp(5.544,-6.214,.792)
        label("Dispatch office | packet drawers")
        rack(3.535,3.699,1.827,2.387,True)
        base(3.961,.447,.752,1.349)
        scroll(3.95,.44,.793)
        lamp(3.941,.937,.791,.867)
        label("Press room | platen, spindle and galley")
        base(-5.622,2.989,1.613,1.311,.734)
        for d in (-1,1):
            box("dark",-5.626+d*.643,3,.813,.131,.182,1.62)
            box("brass",-5.626+d*.643,3,1.51,.162,.198,.123)
        box('oak',-5.626,3,1.553,1.557,.226,.163)
        box('iron',-5.626,3,.969,1.055,.774,.093)
        cyl('iron',-5.626,3,1.409,.079,.848,8)
        for j in range(8):cyl('brass',-5.626,3,1.163+j*.079,.094,.022,8)
        segment('oak',-6.405,3.27,1.811,-4.847,2.73,1.811,.047,7)
        block(-5.626,3,1.271,1.527,.656,1.092)
        tile("ivory",-5.626,2.746,.747,.701,.653,.023)
        base(-5.731,.201,1.571,.752)
        scroll(-5.758,.169,.795,.594)
        lamp(-6.273,.222,.795)
        for u in (-2.764,1.326):candle_tree(u,-5.821,1.156)
    def suite(x,y,col,trim):
        # Corner canopy posts, brass finials, lined valances, gathered curtains.
        bordered(x,y-.157,2.042,3.15,col,trim)
        box("dark",x,y,.305,1.452,2.10,.247)
        box("ivory",x,y,.52,1.391,2.046,.208)
        box(col,x,y-.266,.647,1.413,1.542,.084)
        box(trim,x,y-.735,.697,1.421,.107,.021)
        box('wood',x,y+1.01,.781,1.55,.121,1.175)
        block(x,y,.406,1.513,2.09,.812)
        for i in (-1,1):
            a=x+i*.734
            ball("ivory",x+i*.312,y+.745,.706,.338,.184,.119,8,4)
            for j in (-1,1):
                b=y+j*1.009
                cyl("oak",a,b,1.21,.058,2.413,8)
                cyl("brass",a,b,2.51,.076,.22,7,.002)
                block(a,b,1.211,.122,.124,2.422)
                for k in range(4):
                    xx=a-i*.095*k
                    yy=b+.031*(k%2)
                    segment(col,xx,yy,2.274,a,b,1.105,.081,6,.043)
                    segment(col,a,b,1.105,xx,yy,.119,.043,6,.087)
                cyl('gold',a,b,1.105,.113,.094,7)
            box('brass',a,y,2.319,.061,2.088,.104)
            box(col,x,y+i*1.011,2.217,1.512,.109,.22)
            box(trim,x,y+i*1.011,2.106,1.516,.12,.038)
        box(col,x,y,2.353,1.53,2.042,.062)
        # Folded scallops on all four canopy rails. The fringe follows the
        # gathered velvet in three dimensions, clear of the bed curtains.
        for a in (0,pi/2,pi,3*pi/2):
            wide=abs(c(a))>.5
            w,d=(1.511,1.098) if wide else (2.023,.816)
            def point(i,frac):
                u=(i/32-.5)*w
                v=d+(.014+frac*.033)*c(i*pi/2)
                return (x+u*c(a)+v*s(a),y+u*s(a)-v*c(a),2.404-frac*(.314+.192*abs(s(i*pi/16))))
            for j in range(32):
                face('velvet' if col=='garnet' else col,[point(j,1),point(j+1,1),point(j+1,0),point(j,0)])
                rod('gold',point(j,1),point(j+1,1),.012,4)
                if j%2==0:
                    u,v,t=point(j,1)
                    cyl(trim,u,v,t-.046,.013,.092,4,.021)
        # Embroidered silk, turned corner posts, ribboned coverlet.
        for f in (-1,1):
            for e in (-1,1):
                u,v=x+.735*f,y+e*1.008
                for z in (.149,1.387,2.354):
                    cyl('brass',u,v,z,.082,.094,8,.061)
                ball('gold',u,v,2.512,.069,.069,.084,8,4)
                sunburst(x+.552*f,y+.751*e,2.394,.118,8,trim,'ivory')
            tile('gold',x+f*.641,y,2.391,.027,1.83,.008)
            tile('gold',x,y+f*.896,2.39,1.277,.027,.009)
        for i in range(16):
            a=pi*i/8
            sunburst(x+.386*c(a),y+.566*s(a),2.396,.068,6,trim,'ivory')
        sunburst(x,y,2.396,.323,12,'brass','gold')
        sunburst(x,y-.263,.693,.236,8,'gold','ivory')
        for j in range(7):
            sunburst(x+.154*(j-3),y-.914,.693,.056,6,'brass','ivory')
        block(x,y,2.28,1.539,2.053,.276)
        chest(x,y-1.391,.904)
    def orchard():
        label("Court | lavender beds and box hedges")
        x,y=0,-.746
        solid('shade',x,y,.133,2.107,2.194,.266)
        for f in (-1,1):
            box('fern',x+f*.968,y,.332,.201,2.14,.214)
            box('fern',x,y+f*.982,.332,2.145,.189,.214)
        for k in range(122):
            a,b=x+R.uniform(-.831,.831),y+R.uniform(-.868,.868)
            t=.341+R.random()*.139
            segment('sage',a,b,.234,a+.033,b,t,.023,4,.011)
            cyl('lilac' if k%4 else 'apple',a+.033,b,t+.049,.038,.149,4,.006)
        label("Court | spring blossom tree")
        segment('oak',x,y,.249,x-.08,y,1.285,.183,8,.12)
        for j in range(10):
            a=2.4*j
            t=1.41+R.random()*.773
            u,v=x+.58*c(a),y+.568*s(a)
            segment('oak',x-.08,y,.936+j*.031,u,v,t,.083,7,.045)
            segment('dark',x,y,.517,x+.496*c(a),y+.496*s(a),.29,.104,5,.027)
            for k in range(3):
                th=a+(.663*(k-1))
                X,Y=u+.362*c(th),v+.378*s(th)
                H=t+R.uniform(.247,.685)
                segment('oak',u,v,t,X,Y,H,.045,5,.016)
                ball('sage',X,Y,H,.261,.232,.233,6,3)
                for i in range(7):
                    a1=2.4*i
                    ball('ivory' if i%3 else 'apple',X+.227*c(a1),Y+.213*s(a1),H+R.uniform(-.113,.198),.087,.089,.091,5,3)
        for f in (-1,1):
            for e in (-1,1):
                a,b=x+f*.977,y+e*1.024
                cyl('marble',a,b,.418,.102,.811,7)
                flower(a,b,.821,.486)
    def chamber():
        orchard()
        label("Court | oak parquet")
        for i in range(22):
            for j in range(25):
                u,v=(i-10.5)*.403,(j-12)*.412+.51
                if abs(u)<1.05 and abs(v+.74)<1.08:continue
                # Basket weave parquet in hand-matched slats.
                if v>5.02 and u>3.4:continue
                for t in (-1,0,1):
                    a=(i+j)%2
                    col=('7c472f','995f3d','8b5438','784630')[(j+2*i+t)%4]
                    face(col,[(u+(dx if a else dy),v+(dy if a else -dx),.014)
                              for dx,dy in ((-.198,-.064+t*.134),(.198,-.064+t*.134),
                                            (.198,.064+t*.134),(-.198,.064+t*.134))])
        for f in (-1,1):
            label(("Queen's" if f<0 else "King's")+" suite | four-poster and coffer")
            suite(f*3.329,-.729,'garnet' if f<0 else 'wheat','wheat' if f<0 else 'brass')
            label(("Queen's" if f<0 else "King's")+" suite | screens and alcove")
            wall(f*2.241,-.918,.116,3.176,True)
            arch(f*2.241,-3.22,1.428,True,screen=True)
            wall(f*3.391,.719,2.341,.107,True)
            base(f*3.943,-3.483,.674,.715,.72)
            flower(f*3.934,-3.46,.723,.964,'apple')
            candle_tree(f*2.694,-2.469,1.014)
        label("Music room | stone hearth and reading chairs")
        wall(-3.594,2.706,1.837,.127)
        arch(-1.813,2.706,1.741,door=True,screen=True)
        wall(.083,2.706,2.05,.119,True)
        fire(-5.506,6.879,1.845)
        bordered(-3.52,4.826,3.68,2.83)
        stool(-4.369,5.106,42)
        stool(-3.292,4.077,191)
        base(-3.388,5.171,.856,.674,.685)
        flower(-3.381,5.19,.687,.618,'apple')
        lamp(-3.101,5.116,.689,.604)
        label("Music room | carved golden harp")
        a,b=-5.757,4.152
        cyl('dark',a,b,.096,.331,.179,8)
        segment('brass',a,b,.167,a-.446,b,1.876,.116,8,.075)
        segment('gold',a,b,.167,a+.539,b,1.46,.117,8,.064)
        for i in range(14):
            t=i/14
            xx=a-.446+.985*t
            yy=1.876-.416*t-.196*s(t*pi)
            top=(xx,b,yy)
            if i:rod('brass',last,top,.058,7)
            last=top
            segment('gold',xx,b,yy,a+.512*t,b,.206+1.15*t,.008,4)
        rod("brass",last,(a+.539,b,1.46),.054,7)
        block(a,b,.933,.989,.267,1.866)
        label("Music room | easel and gown")
        base(-1.527,6.267,1.491,.738)
        book(-1.507,6.245,.796,.506)
        box('oak',-1.381,6.53,1.223,.737,.072,.833,roll=-13)
        box('ivory',-1.381,6.473,1.223,.673,.081,.768,roll=-13)
        for j in range(6):
            ball('apple' if j%2 else 'red',-1.399+.113*c(j),6.36,1.214+.119*s(j),.059,.042,.06,6,3)
        cyl('dark',.182,6.438,.871,.047,1.74,8)
        cyl('ivory',.182,6.438,.65,.389,1.147,11,.146)
        cyl('linen',.182,6.438,1.381,.149,.346,9,.242)
        cyl('gold',.182,6.438,1.213,.159,.055,9)
        block(.182,6.438,.802,.576,.576,1.604)
        label("Bath | checkerboard, bronze slipper tub and basin")
        arch(2.072,2.706,1.927,door=True,screen=True)
        wall(3.763,2.706,1.477,.153,True)
        wall(1.126,5,.145,4.448)
        for j in range(10):
            for i in range(7):
                tile('onyx' if (i+j)%2 else 'ivory',3.691+j*.31,4.56+i*.392,.012,.306,.386,.022)
        X,Y=5.04,5.79
        for i in range(24):
            a,b=i*pi/12,(i+1)*pi/12
            segment("gold",X+1.007*c(a),Y+.632*s(a),.746,X+1.007*c(b),Y+.632*s(b),.746,.039,6)
            Z=.103+.048*c(a)
            face('brass',[(X+.779*c(a),Y+.445*s(a),Z),(X+.779*c(b),Y+.445*s(b),.103+.048*c(b)),(X+1.007*c(b),Y+.632*s(b),.746),(X+1.007*c(a),Y+.632*s(a),.746)])
            face('lake',[(X,Y,.655),(X+.989*c(a),Y+.61*s(a),.655),(X+.989*c(b),Y+.61*s(b),.655)])
        for f in (-1,1):
            for e in (-1,1):ball('brass',X+f*.584,Y+e*.277,.108,.087,.078,.111,7,3)
        block(X,Y,.397,1.94,1.179,.794)
        base(2.66,6.711,1.97,.785)
        cyl('marble',2.708,6.657,.892,.207,.193,12,.321)
        cyl('lake',2.708,6.657,.989,.232,.01,12)
        box('brass',2.701,7.098,1.679,.951,.111,1.332)
        box('steel',2.701,7.028,1.679,.83,.062,1.22)
        flower(2.002,6.73,.798,.865,'apple')
        lamp(3.398,6.731,.794)
    def stack(x,y,ang,width,h,rows=4):
        # Each case presents its spines toward the reading table.
        a=m.radians(ang)
        def B(col,u,v,z,w,d,t):
            box(col,x+u*c(a)-v*s(a),y+u*s(a)+v*c(a),z,w,d,t,ang)
        B('dark',0,.122,h/2,width,.091,h)
        for f in (-1,1):
            B('oak',f*(width*.5-.039),0,h*.5,.081,.392,h)
            B('brass',f*(width*.5-.039),-.204,h*.5,.021,.024,h)
            X=x+f*(width*.5-.038)*c(a)
            Y=y+f*(width*.5-.038)*s(a)
            cyl('brass',X,Y,h+.077,.073,.169,5,.01)
            block(x+f*width*.25*c(a),y+f*width*.25*s(a),h*.5,
                  width*.5*abs(c(a))+.344*abs(s(a)),width*.5*abs(s(a))+.344*abs(c(a)),h)
        for k in range(rows+1):
            z=.084+(h-.119)*k/rows
            B('oak',0,0,z,width+.019,.411,.066)
            if k==rows:break
            n=round((width-.171)/.106)
            for j in range(n):
                u=(width-.177)*((j+.5)/n-.5)
                t=(h-.119)/rows*R.uniform(.52,.799)
                w=(width-.177)/n*.929
                col=R.choice(('wood','oak','chestnut','paper','pine','wine','ocean','red','dark'))
                B(col,u,-.042,z+.031+t*.5,w,.229,t)
                # Vary gilt leather bindings and stamped title plates.
                for o,th,mat in ((.14,.012,'brass'),(.72,.049,'paper'),(.89,.013,'gold')):
                    v=-.159
                    def point(X,Z):return (x+X*c(a)-v*s(a),y+X*s(a)+v*c(a),z+.031+t*o+Z)
                    face(mat,[point(u+d*w*.398,k*th*.5) for d,k in ((-1,-1),(1,-1),(1,1),(-1,1))])
        B('brass',0,-.016,h-.106,width+.023,.428,.025)
        B('dark',0,.005,h+.028,width+.017,.428,.055)
        B('wood',0,.005,h+.071,width+.024,.433,.032)
        for f in (-1,1):
            u=f*.258
            def pt(q,t):return (x+q*c(a)+.232*s(a),y+q*s(a)-.232*c(a),t)
            rod('brass',pt(u,h-.366),pt(u*.67,h-.209),.016,4)
            rod('brass',pt(u*.67,h-.209),pt(0,h-.121),.015,4)
            cyl('gold',*pt(u,h+.149),.034,.176,6,.004)
    def library():
        label("Great library | compass rose and gold inlay")
        x,y=0,-.39
        for r,z,col in ((1.724,.014,'brass'),(1.692,.024,'pine'),(1.571,.036,'gold'),(1.538,.045,'pine')):
            cyl(col,x,y,z,r,.014,46)
        for j in range(36):
            a=j*pi/18
            sunburst(1.457*c(a),y+1.457*s(a),.057,.085,6,'wheat','gold')
            for f in (-1,1):
                u,v=1.266*c(a),y+1.266*s(a)
                tile('brass',u,v,.057,.177,.033,.006,m.degrees(a)+f*41)
        label("Great library | reading desk and illuminated book")
        cyl("oak",x,y,.404,.531,.807,8)
        cyl("brass",x,y,.766,.771,.082,8)
        cyl("dark",x,y,.818,.769,.074,8)
        block(x,y,.431,1.392,1.393,.862)
        book(x,y-.156,.857,.603)
        lamp(x+.417,y+.221,.857)
        for i in range(4):box('wine' if i%2 else 'paper',x-.419,y+.162,.899+i*.076,.248,.286,.074,9*i)
        for f in (-1,1):stool(x+f*.967,y-.254,0,'pine',False)
        for f in (-1,1):
            label(("West" if f<0 else "East")+" | curving oak stacks")
            # Segmented concentric stacks flank two broad cross-aisles.
            for i in range(8):
                a=m.radians(-26+9.4*i)
                u,v=f*3.874*c(a),y+3.41*s(a)
                ang=m.degrees(a)*f-90*f
                # Local +Y goes outward. Curve faces inward.
                stack(u,v,ang,.649,2.083)
                if i%3==0:lamp(u,v,2.172,.766)
            label(("West" if f<0 else "East")+" | inner cases")
            for i in range(3):
                a=m.radians(12+18*i)
                u,v=f*2.06*c(a),y+2.01*s(a)
                stack(u,v,m.degrees(a)*f-90*f,.643,1.624,3)
        label("Great library | bronze globe and celestial sphere")
        globe(1.935,-1.885,.391)
        X,Y=-2.121,-1.446
        cyl("oak",X,Y,.433,.158,.855,8,.081)
        cyl("brass",X,Y,.855,.258,.113,8)
        ring('gold',X,Y,1.269,.328,.019,14)
        for v in (0,pi/2):
            for i in range(14):
                a,b=i*pi/7,(i+1)*pi/7
                segment('brass',X+.351*c(v)*c(a),Y+.351*s(v)*c(a),1.269+.351*s(a),
                        X+.351*c(v)*c(b),Y+.351*s(v)*c(b),1.269+.351*s(b),.015)
        ball('gold',X,Y,1.269,.106,.107,.102,8,4)
        block(X,Y,.872,.465,.454,1.744)
        label("Great library | eastern scriptorium")
        base(6.201,-.931,.799,2.508)
        book(6.172,-.971,.794,.477)
        scroll(6.249,-1.609,.794)
        lamp(6.163,-.117,.794)
        stool(5.416,-.976,90,'pine',False)
        flower(6.181,1.129,0,1.192)
        label("Great library | illuminated folio table")
        base(0,2.981,1.439,.577)
        book(.133,2.922,.792,.691)
        for f in (-1,1):lamp(.08+f*.613,2.976,.791,.957)
        # The hidden shelf slides along the north side of the partition.
        # All cabinet relief stays on the vault side, outside its path.
        label("Treasure vault | Painted saints, folios and carpet")
        for u in (-5.49,-4.02,2.029,3.591,5.171):
            lancet(u,-4.055,0,.575,2.463,1.147,'stainedAzure' if u<3 else 'stainedRuby')
        bordered(-1,-5.638,2.56,2.772,'garnet')
        for f in (-1,1):
            for j in range(5):sunburst(-1+f*.939,-4.71-j*.455,.037,.134,8,'ivory','gold')
        for f in (-1,1):
            x=-1+f*2.125
            for k in range(4):
                u=x+f*(.275+.753*k)
                box('dark',u,-4.063,.247,.718,.111,.461)
                box('wood',u,-4.128,.247,.62,.023,.369)
                box('brass',u,-4.159,.247,.163,.031,.164,pitch=45)
    chapel_glass()
    {3:refectory,4:war_room,5:chamber,6:library}[L]()

lower_keep_furnishings(level)
