"""Crown chamber fittings in metres, facing the south doors."""

def furnish_banquet():
    import math as m
    import random as rnd
    rng = rnd.Random(764)
    pi, cos, sin = m.pi, m.cos, m.sin

    def cloth(poly,z,mat="gold"):
        # Inlaid metal thread sits just proud of the velvet.
        if sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(poly,poly[1:]+poly[:1])) < 0:
            poly = poly[::-1]
        face(mat,[(a,b,z) for a,b in poly])

    def stitch(a,b,w,z,mat="gold"):
        dx,dy=b[0]-a[0],b[1]-a[1]
        factor=w/(2*m.hypot(dx,dy))
        dx,dy=dx*factor,dy*factor
        cloth([(a[0]+dy,a[1]-dx),(b[0]+dy,b[1]-dx),
               (b[0]-dy,b[1]+dx),(a[0]-dy,a[1]+dx)],z,mat)

    def gilt_runner():
        group("Processional carpet | knotted gold border")
        lo,hi=-13.85,9.50
        box("navy",0,(lo+hi)*.5,.012,3.06,hi-lo,.024)
        box("blue",0,(lo+hi)*.5,.025,2.95,hi-lo-.1,.006)
        cloth([(-1.44,lo+.075),(1.44,lo+.075),(1.44,hi-.075),(-1.44,hi-.075)],.029,"navy")
        for x,w in ((1.49,.027),(1.428,.011),(1.176,.023),(1.13,.011)):
            corners=[(-x,lo+1.53-x),(x,lo+1.53-x),(x,hi-1.53+x),(-x,hi-1.53+x)]
            for a,b in zip(corners, corners[1:]+corners[:1]):
                stitch(a,b,w,.031)
        # A lattice of crossed lozenges with a leaf in each void.
        for turn,n,length in ((False,39,hi-lo-.48),(True,5,2.58)):
            for s in (-1,1):
                for i in range(n):
                    def knot(u,v):
                        t=(i+.5+v)*length/n
                        return (-length*.5+t,(hi+lo)*.5+s*(.5*(hi-lo)-.24+u)) if turn else (s*(1.3+u),lo+.24+t)
                    for e in (-1,1):
                        stitch(knot(0,-.48),knot(e*.102,0),.017,.032)
                        stitch(knot(e*.102,0),knot(0,.48),.017,.032)
                        cloth([knot(.025*e,0),knot(.08*e,.085),knot(.04*e,-.15)],.033)
                        cloth([knot(.11*e,.43),knot(.093*e,.20),knot(.032*e,.425)],.033)
                    cloth([knot(0,-.26),knot(.034,0),knot(0,.26),knot(-.034,0)],.034)
        for s in (-1,1):
            for e in (-1,1):
                x,y=s*1.095,hi-.44 if e==1 else lo+.44
                for u,v in ((.15,.02),(.18,.18),(.02,.15)):
                    cloth([(x,y),(x-s*(u+.058),y-e*(v+.003)),(x-s*u*1.85,y-e*v*1.85),
                           (x-s*(u+.003),y-e*(v+.058))],.033)
        for i in range(3):
            z=.15*(i+1)
            y=9.50+i*.30
            end=11.13 if i==2 else y+.30
            box("navy",0,y-.01,z-.065,2.20,.022,.15)
            box("navy",0,(y+end)*.5,z+.01,2.20,end-y,.025)
            for s in (-1,1):
                box("gold",s*1.018,(y+end)*.5,z+.024,.034,end-y,.005)
                box("gold",s*1.018,y-.023,z-.068,.034,.006,.15)
            rod("brass",(-1.13,y-.028,z+.027),(1.13,y-.028,z+.027),.016,6)

    def spire(x,y,z,h,r):
        cyl("dark",x,y,z+h*.355,r,h*.71,8,r*.87)
        for f,fr in ((.04,1.28),(.11,1.08),(.64,1.01),(.70,1.31)):
            cyl("gold" if f in (.11,.70) else "brass",x,y,z+h*f,r*fr,r*.45,8)
        cyl("wood",x,y,z+h*.835,r*1.25,h*.255,8,r*.09)
        for dx,dy in ((-1,0),(1,0),(0,-1)):
            rod("gold",(x+dx*r*1.24,y+dy*r*1.24,z+h*.707),(x,y,z+h*.97),.012,4,.006)
        cyl("gold",x,y,z+h*.97,r*.36,r*1.36,6,.005)

    def tracery(x,y,z,w,shoulder,tip,mat="gold",r=.024):
        for s in (-1,1):
            last=(x+s*w,y,z)
            for f in (0,.33,.65,1):
                p=(x+s*w*(1-f*f),y,shoulder+(tip-shoulder)*f)
                rod(mat,last,p,r,6)
                last=p

    def throne():
        group("Raven seat | three marble steps")
        for i in range(3):
            width=5.1-.48*i
            start=9.5+.30*i
            length=13.7-start
            z=.15*i
            box("shade",0,start+length*.5,z+.075,width-.06,length-.04,.15)
            box("marble",0,start+length*.5,z+.116,width,length,.067)
            box("brass",0,start-.006,z+.075,width-.055,.012,.015)
        # The tread art keeps its three courses, but movement follows one
        # continuous ramp so a capsule never catches the next riser.
        angle=m.atan2(.45,.90)
        block(0,9.95+.05*m.sin(angle),.225-.05*m.cos(angle),4.14,m.hypot(.45,.90),.1,-m.degrees(angle))
        block(0,12.05,.225,4.14,3.3,.45)
        group("Raven seat | carved northern screen")
        x0=0
        for j in (-2,-1,0,1,2):
            x=1.02*j
            w=.52 if abs(j)<=1 else .42
            bottom=.46 if abs(j)<=1 else .16
            top=(3.20,2.68,2.24)[abs(j)]
            ztip=(4.82,3.19,2.88)[abs(j)]
            box("dark",x,12.64,bottom*.5+top*.5,w*2,.29,top-bottom)
            # Tympanum filling the pitched timber canopy.
            for d in (-1,1):
                verts=[(x-w,12.64+d*.145,top),(x+w,12.64+d*.145,top),(x,12.64+d*.145,ztip)]
                face("wood",verts if d<0 else verts[::-1])
                rod("brass",(x+w*d,12.64,top),(x,12.64,ztip),.114,6)
                rod("gold",(x+w*d,12.47,top),(x,12.47,ztip),.036,5)
            for s in (-1,1):
                box("wood",x+s*w*.67,12.46,(bottom+top-.16)*.5,.07,.08,top-bottom-.24)
            box("wood",x,12.47,(top+bottom)*.5,w*1.1,.085,top-bottom-.26)
            tracery(x,12.387,bottom+.19,w*.8,top-.40,top+.42,"brass",.043)
            tracery(x,12.37,bottom+.24,w*.62,top-.46,top+.22,"gold")
            if j:
                for s in (-1,1):
                    tracery(x+s*.125,12.36,bottom+.35,.102,top-.54,top-.25,"gold",.013)
                cyl("gold",x,12.35,top-.135,.057,.2,6,.004)
            else:
                tracery(x,12.394,2.85,.32,3.23,3.85,"gold",.026)
                cyl("gold",x,12.40,3.98,.065,.29,6,.001)
        for s in (-1,1):
            for dx,h,r in ((.61,3.93,.099),(1.47,3.50,.124),(2.49,3.13,.084)):
                spire(s*dx,12.27,.46 if dx<2.0 else .16,h,r)
        spire(0,12.59,4.72,.74,.06)
        block(0,12.51,1.58,5.04,.57,2.96)
        group("Raven seat | gilt throne and insignia")
        # High-backed seat, curved arm caps, brass nailheads and raised cushion.
        for s in (-1,1):
            for y in (11.20,11.99):
                x=s*.519
                box("wood",x,y,1.002,.143,.153,1.10)
                box("brass",x,y,.54,.204,.20,.11)
                box("gold",x,y,.632,.16,.16,.042)
                cyl("gold",x,y,1.39,.117,.065,8)
                box("gold",x,y-.076,.979,.037,.013,.651)
            box("oak",s*.521,11.588,1.49,.203,.979,.169)
            box("gold",s*.521,11.577,1.566,.211,.996,.056)
            rod("gold",(s*.521,11.115,1.465),(s*.521,11.015,1.465),.116,8,.085)
            rod("navy",(s*.521,11.016,1.465),(s*.521,11.002,1.465),.053,8)
            spire(s*.47,12.018,1.50,1.64,.057)
        box("wood",0,11.61,1.00,1.151,.959,.18)
        box("brass",0,11.61,.914,1.17,.969,.048)
        box("gold",0,11.61,1.055,1.184,.973,.041)
        box("navy",0,11.58,1.132,.873,.831,.103)
        ball("blue",0,11.545,1.164,.44,.436,.077,10,4)
        box("wood",0,12.022,1.931,.923,.18,1.692)
        box("blue",0,11.902,1.911,.811,.091,1.486)
        face("blue",[(-.405,11.856,2.651),(.405,11.856,2.651),(0,11.856,2.952)])
        tracery(0,11.813,1.17,.436,2.57,2.987,"gold",.042)
        tracery(0,11.810,1.211,.38,2.536,2.88,"brass",.014)
        for s in (-1,1):
            for j in range(4):
                x=.29-.046*j
                z=2.476-.066*j
                wing=[(s*.008,11.849,2.32-j*.037),(s*x*.54,11.849,z-.08),(s*x,11.849,z+.082)]
                face("gold",wing if s==1 else wing[::-1])
            rod("gold",(0,11.844,2.18),(s*.111,11.844,2.068),.031,5,.01)
        ball("gold",0,11.832,2.295,.052,.025,.125,7,3)
        ball("gold",0,11.821,2.426,.049,.033,.05,7,3)
        block(0,11.60,1.59,1.23,1.073,2.24)

    def blossoms(x,y,z,k):
        # A bouquet of six-sided leaves and cream flower heads.
        for j in range(21):
            angle=j*2.399
            t=((j+.5)/21)**.5
            a=x+k*.474*t*cos(angle)
            b=y+k*.474*t*sin(angle)
            c=z+k*(.33+.43*(1-t*t)**.5+rng.uniform(-.05,.07))
            rod("green",(x,y,z),(a,b,c),.018*k,3)
            for e in (-1,1):
                q=angle+e*.52
                p=(x+(a-x)*.55,y+(b-y)*.55,z+(c-z)*.55)
                r=(a+.188*k*cos(q),b+.188*k*sin(q),c-.143*k)
                left=(a-.12*k*sin(q),b+.12*k*cos(q),c-.215*k)
                right=(a+.12*k*sin(q),b-.12*k*cos(q),c-.215*k)
                for tri in ([p,right,r],[p,r,left]):
                    face("green" if e<0 else "leaf",tri)
                    face("green",tri[::-1])
            if j%3!=1:
                ball("white" if j%3==0 else "linen",a,b,c,.107*k,.101*k,.076*k,5,3)
                cyl("gold",a,b,c+.07*k,.03*k,.032*k,5)
        cyl("brass" if k<1 else "iron",x,y,z-.14*k,.157*k,.39*k,9,.237*k)
        cyl("gold",x,y,z+.046*k,.247*k,.048*k,9)

    def flanks():
        for s in (-1,1):
            group(("West" if s<0 else "East")+" | altar flowers")
            x=s*4.66
            y=11.19
            cyl("iron",x,y,.09,.291,.18,10,.214)
            cyl("brass",x,y,.207,.181,.19,9,.092)
            cyl("iron",x,y,.533,.099,.468,10,.212)
            cyl("brass",x,y,.752,.228,.07,10)
            blossoms(x,y,1.121,1.19)
            block(x,y,.649,.586,.586,1.298)
            group(("West" if s<0 else "East")+" | crown brazier")
            x=s*3.023
            y=10.001
            for h,w in ((.13,.669),(1.23,.608)):
                box("iron",x,y,h,w,w,.109)
                box("brass",x,y,h+.069,w+.004,w+.004,.043)
            for sx in (-1,1):
                for sy in (-1,1):
                    xx,yy=x+sx*.258,y+sy*.258
                    cyl("brass",xx,yy,.664,.063,1.316,6,.047)
                    cyl("gold",xx,yy,1.05,.069,.046,6)
            cyl("coal",x,y,1.501,.179,.298,11,.419)
            cyl("brass",x,y,1.641,.429,.08,11)
            cyl("coal",x,y,1.68,.388,.036,11)
            for i in range(8):
                t=2*pi*i/8
                r=.196 if i else 0
                a,b=x+r*cos(t),y+r*sin(t)
                h=.818 if i==0 else rng.uniform(.254,.582)
                rod("amber",(a,b,1.699),(a-.051,b+.045,1.699+h*.6),.129,6,.071)
                rod("flame",(a-.051,b+.045,1.699+h*.49),(a+.077,b,1.699+h),.087,5,.003)
            block(x,y,.845,.784,.784,1.69)

    def feast_table(x):
        group(("West" if x<0 else "East")+" feast | trestles and joinery")
        for j in range(-3,4):
            box("oak" if j%3 else "wood",x+j*.22,-.2,.801,.218,10.4,.113)
        for s in (-1,1):
            box("dark",x+s*.666,-.2,.669,.095,10.208,.148)
            box("brass",x+s*.719,-.2,.675,.012,10.2,.024)
            box("brass",x+s*.509,-.2,.86,.022,10.4,.008)
        box("wood",x,-.2,.264,.117,10.328,.094)
        for y in (-5.149,-2.681,-.2,2.281,4.749):
            box("wood",x,y,.717,1.438,.158,.093)
            box("dark",x,y,.115,1.246,.237,.11)
            for side in (-1,1):
                xx=x+side*.504
                cyl("wood",xx,y,.408,.081,.732,6,.096)
                cyl("brass",xx,y,.548,.098,.042,6)
                box("oak",xx,y,.082,.2,.225,.164)
                rod("wood",(x,y,.642),(xx,y,.136),.076,5)
                rod("brass",(x,y-.083,.642),(xx,y-.083,.136),.018,4)
            cyl("brass",x,y,.413,.084,.514,6,.037)
            box("dark",x,y,.586,.123,.12,.088)
        box("navy",x,-.20,.865,.429,10.396,.014)
        for s in (-1,1):
            box("gold",x+s*.197,-.2,.876,.013,10.386,.004)
        block(x,-.2,.439,1.554,10.414,.878)

    def chair(x,y,s):
        # The legs continue through the seat rail as the rear stiles.
        for e in (-1,1):
            box("wood",x+s*.237,y+e*.235,.593,.057,.057,1.186)
            box("oak",x-s*.217,y+e*.207,.211,.056,.056,.422)
            cyl("gold",x+s*.237,y+e*.235,1.185,.049,.113,5,.003)
        box("dark",x,y,.407,.536,.528,.084)
        box("blue",x,y,.471,.491,.486,.083)
        box("navy",x+s*.239,y,.759,.061,.429,.664)
        box("brass",x+s*.243,y,1.099,.086,.479,.038)
        box("gold",x+s*.245,y,.975,.077,.101,.107,roll=45)
        box("wood",x,y,.177,.479,.041,.041)
        box("wood",x+s*.236,y,.159,.059,.454,.039)

    def cup(x,y):
        cyl("brass",x,y,.866,.053,.014,7,.038)
        cyl("gold",x,y,.915,.012,.089,5)
        cyl("brass",x,y,.991,.029,.107,7,.063)
        cyl("wine",x,y,1.046,.049,.005,7)

    def place(x,y,side):
        cyl("gold",x,y,.873,.124,.032,10,.153)
        cyl("linen",x,y,.890,.117,.006,10)
        cup(x-side*.138,y-side*.193)
        box("steel",x,y+side*.199,.866,.194,.023,.013)
        box("wood",x+side*.083,y+side*.199,.869,.093,.03,.018)
        box("gold",x,y-side*.199,.866,.184,.023,.011)
        # Folded triangular linen napkin on alternate plates.
        if y>0:
            cloth([(x-.10,y-.065),(x+.107,y-.037),(x,y+.107)],.897,"navy")
        else:
            ball("bread",x,y,.92,.074,.044,.035,6,3)

    def candelabrum(x,y):
        z=.872
        cyl("brass",x,y,z+.032,.171,.064,10,.108)
        cyl("gold",x,y,z+.102,.071,.116,8,.037)
        cyl("brass",x,y,z+.362,.026,.518,7)
        for i,(dx,dy) in enumerate(((0,0),(-.209,.061),(.209,-.061),(-.057,-.206),(.057,.206))):
            a,b=x+dx,y+dy
            h=z+.455 if i else z+.635
            if i:
                rod("gold",(x,y,z+.225),(a,b,z+.342),.017,5)
                rod("gold",(a,b,z+.342),(a,b,h),.017,5)
            cyl("gold",a,b,h,.031,.064,7,.082)
            candle=.206+rng.random()*.065
            cyl("linen",a,b,h+.031+candle*.5,.026,candle,6)
            cyl("flame",a,b,h+.079+candle,.032,.108,5,.001)

    def fruit(x,y):
        cyl("brass",x,y,.912,.131,.086,10,.239)
        cyl("gold",x,y,.951,.244,.023,10)
        for k in range(11):
            theta=2*pi*k/7
            r=.148 if k<7 else .072
            a,b,c=x+r*cos(theta),y+r*sin(theta),.994+(.076 if k>=7 else 0.)
            ball(("red","bread","green","wine","red")[k%5],a,b,c,.068,.061,.057,6,3)

    gilt_runner()
    throne()
    flanks()
    for s in (-1,1):
        x=4.05*s
        name="West" if s<0 else "East"
        feast_table(x)
        for d in (-1,1):
            for i in range(10):
                y=-4.881+i*1.04
                group("%s | seat %s %02d"%(name,"A" if d<0 else "B",i+1))
                chair(x+d*.966,y,d)
                block(x+d*.966,y,.569,.559,.547,1.138)
                group(name+" feast | place settings")
                place(x+d*.496,y,d)
        group(name+" feast | gilt candelabra")
        for y in (-2.63,2.23):
            candelabrum(x,y)
        group(name+" feast | blossom centrepiece")
        blossoms(x,-.2,1.081,.652)
        cyl("brass",x,-.2,.892,.14,.04,10)
        group(name+" feast | fruits and trenchers")
        for y in (-3.933,1.074,3.533):
            fruit(x,y)
        for y in (-5.037,-1.49,4.582):
            cyl("gold",x,y,.898,.164,.056,10,.218)
            for j in (-1,0,1):
                ball("bread",x+j*.094,y,.961,.065,.121,.052,6,3)

furnish_banquet()
