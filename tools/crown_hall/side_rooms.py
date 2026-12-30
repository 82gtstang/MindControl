"""Furnish the rooms of the Crown Hall. All coordinates are in metres."""

def furnish_rooms():
    from math import sin, cos, tau
    import random
    dice = random.Random(422)

    # Room primitives. B and Z start at the bottom surface, E takes radii.
    wood,oak,navy,gold,steel,dark,leaf,herb = "wood","oak","navy","gold","steel","dark","leaf","green"
    def B(m,x,y,z,w,d,h,angle=0):
        box(m,x,y,z+h/2,w,d,h,angle)
    def E(m,x,y,z,u,v,w):
        ball(m,x,y,z,u,v,w,7,4)
    def Z(m,x,y,z,h,r,rt=None,n=9):
        cyl(m,x,y,z+h/2,r,h,n,rt)
    def F(m,a,b,r,rt=None,n=7):
        rod(m,a,b,r,n,rt)
    def hit(x,y,z,w,d,h):
        block(x,y,z+h/2,w,d,h)

    def rug(x,y,z,w,d):
        for j,m in enumerate((navy,gold,navy,gold,navy)):
            inset=(0,.065,.092,.17,.19)[j]
            B(m,x,y,z+.002*j,w-2*inset,d-2*inset,.006)
        for a in (-1,1):
            for b in (-1,1):
                X,Y=x+a*(w/2-.28), y+b*(d/2-.28)
                B(gold,X,Y,z+.014,.13,.13,.005,45)
                B(navy,X,Y,z+.019,.075,.075,.004,45)
        for s in (-1,1):
            for i in range(11):
                for u,v in ((s*(w/2-.132),d*(i-5)/13),(w*(i-5)/13,s*(d/2-.132))):
                    B(gold,x+u,y+v,z+.015,.041,.041,.005,45)

    def table(x,y,z,w,d,h):
        B(wood,x,y,z+h-.19,w-.08,d-.08,.14)
        for a in (-1,1):
            for b in (-1,1):
                for v,s,t in ((0,.135,.105),(.105,.10,h-.27),(h-.24,.145,.09)):
                    B(oak,x+a*(w*.5-.13),y+b*(d*.5-.13),z+v,s,s,t)
            B(wood,x+a*(w*.5-.13),y,z+.14,.082,d-.25,.09)
        B(oak,x,y,z+.14,w-.26,.082,.09)
        for i in range(5):
            B(oak if i!=3 else wood,x+w*(i-2)/5,y,z+h-.07,w/5-.008,d,.07)
        hit(x,y,z,w,d,h)

    def pot(x,y,z,r,m):
        Z(m,x,y,z,r*1.06,r*.62,r)
        Z(gold,x,y,z+r*.94,.024,r*1.04)
        Z(dark,x,y,z+1.055*r,.01,r*.91)

    def pitcher(x,y,z,r,m):
        Z(m,x,y,z,r*1.18,r*.684,r,10)
        Z(m,x,y,z+r*1.18,r*.61,r,r*.417,10)
        Z(m,x,y,z+r*1.79,r*.54,r*.417,r*.478,10)
        Z(gold,x,y,z+r*2.33,r*.105,r*.548,n=10)
        Z(dark,x,y,z+r*2.43,r*.01,r*.431,n=10)
        arc=[(x+r*u,y,z+r*v) for u,v in ((.418,2.19),(1.282,2.07),(1.387,1.43),(.91,1.02))]
        for a,b in zip(arc,arc[1:]): F(m,a,b,r*.093,n=5)

    def plant(x,y,z,s):
        pot(x,y,z,.24*s,wood)
        Z(oak,x,y,z+.2*s,.52*s,.04*s)
        for i in range(9):
            a=tau*i/9
            E(leaf if i%3 else herb,x+.19*s*cos(a),y+.17*s*sin(a),z+(.78+.16*sin(a*3))*s,
              .18*s,.16*s,.25*s)

    def helmet(x,y,z):
        Z(steel,x,y,z,.20,.129,.156)
        Z(steel,x,y,z+.2,.126,.156,.025)
        Z(gold,x,y,z+.32,.052,.041,0)
        B(dark,x,y-.142,z+.125,.195,.035,.038)
        B(gold,x,y-.164,z+.07,.017,.015,.143)
        Z(gold,x,y,z,.016,.134)
        for s in (-1,1):
            F(gold,(x+s*.137,y,z+.188),(x+s*.141,y-.025,z+.188),.031,n=6)
            for i in range(3):
                B(dark,x+s*(.028+.019*i),y-.137+.008*i,z+.048,.009,.016,.047)

    def sentinel(x,y,p):
        for elev,w,t,m in ((0,.87,.065,wood),(.065,.84,.028,gold),(.093,.76,p-.142,oak),(p-.049,.872,.049,wood)):
            B(m,x,y,elev,w,w,t)
        hit(x,y,0,.85,.82,2+p)
        B(navy,x,y+.126,p+.32,.53,.112,1.23)
        Z(dark,x,y,p+.98,.79,.18)
        Z(steel,x,y,p+.83,.31,.282,.18)
        Z(steel,x,y,p+1.12,.398,.19,.297)
        Z(steel,x,y,p+1.518,.13,.297,.14)
        Z(gold,x,y,p+1.07,.055,.216)
        Z(gold,x,y,p+1.607,.04,.195,.15)
        F(gold,(x,y-.255,p+1.28),(x,y-.294,p+1.28),.065,.024,4)
        F("wine",(x,y-.294,p+1.28),(x,y-.298,p+1.28),.025,n=6)
        helmet(x,y,p+1.636)
        for s in (-1,1):
            u=x+s*.144
            E(steel,u,y-.055,p+.079,.104,.185,.084)
            Z(steel,u,y,p+.12,.38,.073,.116,7)
            Z(steel,u,y,p+.48,.16,.114,.092,7)
            Z(steel,u,y,p+.64,.28,.092,.118,7)
            Z(gold,u,y,p+.483,.033,.116,n=7)
            E(steel,u,y-.084,p+.551,.104,.057,.094)
            F(gold,(x,y-.256,p+1.286),(x+s*.199,y-.168,p+1.431),.014,n=5)
            F(gold,(x,y-.244,p+1.281),(x+s*.13,y-.169,p+1.136),.011,n=5)
            v=x+s*.307
            E(steel,v,y,p+1.51,.144,.172,.153)
            Z(gold,v,y,p+1.438,.022,.152,n=8)
            for k in range(3):
                Z(steel,v+s*k*.01,y,p+1.38-.056*k,.052,.139-k*.013,.157-k*.013,n=8)
            for lo,hi,r,R,m in ((1.18,1.444,.071,.112,steel),(1.136,1.187,.098,.083,gold),
                                 (.902,1.14,.056,.091,steel),(.865,.906,.072,.075,gold),(.74,.868,.053,.067,steel)):
                def arm(t): return (v+s*(1.45-t)*.115,y-.136*max(1.16-t,0.),p+t)
                F(m,arm(lo),arm(hi),r,R,7)

    # West armory
    group("Armory | Gilt rug")
    rug(-8.87,-10.78,.006,3.45,3.78)
    for pos in [(-11.39,-8.03,.55),(-9.74,-8.38,.21),(-11.60,-10.05,.35),(-11.67,-12.38,.20)]:
        group("Armory | Sentinel %s"%abs(pos[0]))
        sentinel(*pos)

    group("Armory | Polearms")
    for h in (.22,1.94):
        B(wood,-12.57,-10.61,h,.205,4.97,.116)
    for k in range(10):
        y=-8.55-k*.47
        v=2.54+.23*(k%3)
        Z(oak,-12.42,y,.04,v,.035,n=6)
        Z(gold,-12.42,y,v,.11,.055,n=6)
        Z(steel,-12.42,y,v+.1,.382,.102,0.,5)
        if k%3==2: B(steel,-12.42,y+.105,v-.055,.056,.22,.16)
    hit(-12.51,-10.61,0,.38,4.97,2.7)

    # Mounted shields in the colors of the crown
    def shield(x,y,z):
        for m,w,d in ((gold,.922,0),(navy,.827,-.03)):
            B(m,x,y+d,z-.024,w,.064,w*.675)
            t=y+d-.03
            face(m,[(x-w/2,t,z-.02),(x,t,z-w*.63),(x+w/2,t,z-.02)])
        B(gold,x,y-.079,z-.364,.054,.048,.793)
        B(gold,x,y-.084,z+.088,.535,.048,.063)
        E(gold,x,y-.16,z+.081,.091,.18,.087)
        for s in (-1,1):
            for j in range(3):
                F(gold,(x+s*.11,y-.117,z+.212+j*.046),(x+s*(.251+.047*j),y-.117,z+.277+j*.091),.032,.002,5)
            for j in range(4):
                E("brass",x+s*.429,y-.036,z+.059+j*.15,.019,.016,.019)
    group("Armory | Heraldry and sword rack")
    for x in (-10.29,-8.9):
        shield(x,-7.32,2.29)
    for h in (.245,1.38,2.17):
        B(wood,-6.55,-7.425,h,2.28,.27,.108)
    for x in (-7.635,-5.465):
        B(oak,x,-7.425,.02,.101,.27,2.31)
        Z(gold,x,-7.425,2.33,.19,.084,0)
    for i in range(6):
        x,y=-7.41+i*.344,-7.565
        Z(steel,x,y,.166,1.25,.004,.064,4)
        B(gold,x,y,1.412,.277,.068,.052)
        Z(wood,x,y,1.46,.213,.032,n=6)
        Z(gold,x,y,1.673,.066,.055,n=6)
    hit(-6.55,-7.44,0,2.28,.414,2.27)

    group("Armory | Warden's halberd")
    Z(wood,-8.18,-7.54,.018,2.62,.052)
    Z(gold,-8.18,-7.54,2.454,.129,.079)
    Z(steel,-8.18,-7.54,2.583,.409,.066,0.,5)
    for s in (-1,1):
        inner=(-8.18,-7.54,2.52)
        edge=[(-8.18+s*u,-7.54,2.52+v) for u,v in ((.04,.04),(.163,.141),(.222,.083),(.258,-.145),(.092,-.042),(.04,-.042))]
        for p,q in zip(edge,edge[1:]):
            for t in (-1,1):
                mid=(inner[0],inner[1]+t*.039,inner[2])
                face(steel,[mid,p,q] if t*s==1 else [mid,q,p])

    group("Armory | Smith bench")
    table(-7.55,-10.88,.02,1.47,2.6,.94)
    helmet(-7.64,-10.09,.96)
    a,b=(-7.38,-10.58,1.),(-7.95,-11.818,1.)
    F(steel,a,b,.067,.009,4)
    F(gold,(-7.57,-10.49,1.),(-7.19,-10.67,1.),.029)
    F(wood,a,(-7.25,-10.296,1.),.036)
    E(gold,-7.25,-10.296,1.,.053,.053,.057)
    B(navy,-7.976,-10.83,.962,.42,.69,.025,-5)
    B("brass",-7.994,-10.83,.99,.09,.18,.028,-5)
    group("Armory | Watchman's candles")
    Z("brass",-7.198,-11.913,.96,.053,.144,.127)
    Z(gold,-7.198,-11.913,1.013,.297,.063,.034)
    Z("brass",-7.198,-11.913,1.310,.039,.117)
    Z("linen",-7.198,-11.913,1.349,.273,.054)
    Z("flame",-7.198,-11.913,1.622,.151,.044,0.,6)
    light("Bench candle",(-7.198,-11.913,1.719),19,.118)
    group("Armory | Ironbound coffer")
    B(oak,-10.123,-13.082,.035,1.68,.784,.78)
    B(wood,-10.123,-13.082,.755,1.7,.792,.117)
    for x in (-10.807,-10.12,-9.439):
        B("iron",x,-13.082,.026,.071,.818,.861)
    B("brass",-10.12,-13.509,.59,.169,.038,.172)
    for i in range(5):
        B(oak,-10.123,-13.398+.158*i,.864,1.67,.149,.034)
    for x in (-10.807,-10.12,-9.439):
        B("iron",x,-13.082,.882,.077,.822,.035)
        for j in range(3):
            E("brass",x,-13.331+.22*j,.918,.028,.028,.015)
    hit(-10.123,-13.082,0,1.70,.81,.89)

    # East kitchen
    group("Kitchen | Corbelled stone hearth")
    B("shade",12.106,-9.48,0,1.346,3.9,.159)
    B("trim",12.134,-9.48,.159,1.275,3.72,.141)
    B("coal",12.70,-9.48,.30,.159,2.953,1.586)
    for i in range(7):
        for y in (-11.06,-7.90):
            B("trim" if i%2 else "stone",12.25,y,.30+i*.237,1.054,.435,.227)
    B("shade",12.239,-9.48,1.94,1.124,3.571,.408)
    B("trim",12.181,-9.48,2.27,1.29,3.784,.22)
    # Stone flue with sloping cheeks
    for j in range(5):
        def profile(t):
            u=11.607+t*.635
            v=1.781-.963*t
            return [(x,y,2.49+1.57*t) for x,y in ((u,-9.48-v),(12.779,-9.48-v),(12.779,-9.48+v),(u,-9.48+v))]
        lower,upper=profile(j/5),profile((j+1)/5)
        for k in range(4):
            i=(k+1)%4
            face("stone" if j%2 else "trim",[lower[k],lower[i],upper[i],upper[k]])
    B("stone",12.51,-9.48,4.06,.54,1.636,1.05)
    B("trim",12.47,-9.48,5.079,.622,1.78,.142)
    for x in (11.785,12.378):
        B("iron",x,-9.48,.357,.067,2.59,.102)
        for y in (-10.607,-8.362): B("iron",x,y,.286,.1,.108,.12)
    for i in range(11):
        B("iron",12.08,-10.6+i*.224,.46,.732,.047,.041)
    for i in range(5):
        F(wood,(11.843,-10.41+.29*i,.59),(12.357,-9.716+.285*i,.683),.115)
    for i in range(11):
        x,y=11.86+dice.random()*.394,-10.52+.201*i
        h=dice.uniform(.421,1.021)
        F("amber",(x,y,.627),(x+.136,y+.149,.627+h),.185,.007,6)
        F("flame",(x-.075,y,.617),(x-.16,y-.061,.627+h*.711),.145,.008,6)
    hit(12.106,-9.48,0,1.346,3.90,2.49)
    light("Hearth embers",(11.578,-9.48,1.127),364,.428,(1,.312,.048))

    group("Kitchen | Cookware and dried herbs")
    table(9.215,-7.831,0,2.309,.869,.896)
    B(wood,9.215,-7.365,2.865,2.771,.134,.124)
    for x in (7.992,10.442):
        B("brass",x,-7.375,2.812,.073,.35,.225)
    F("iron",(7.871,-7.511,2.917),(10.548,-7.511,2.917),.036)
    for j in range(5):
        x=8.104+j*.54
        if j in (1,2):
            for k in range(6):
                a=tau*k/6
                F("bread" if j==1 else "green",(x,-7.489,2.93),
                    (x+.144*cos(a),-7.518+.113*sin(a),2.04+.119*sin(a*2)),.018,.058,5)
        else:
            B("iron",x,-7.51,2.279,.049,.07,.63)
            F("brass",(x,-7.45,2.13),(x,-7.58,2.13),.233,.26,12)
            F("iron",(x,-7.58,2.13),(x,-7.59,2.13),.226,.226,12)
    for x in (8.661,9.74):
        pot(x,-7.82,.896,.316,"brass")
        for s in (-1,1):
            B("brass",x+s*.338,-7.82,1.123,.173,.058,.047)
    group("Kitchen | Apothecary shelf")
    for x in (4.774,6.978):
        B(wood,x,-7.594,.018,.064,.652,2.351)
    for i in range(5):
        z=.185+i*.515
        B(oak,5.876,-7.594,z,2.287,.668,.065)
        for k in range(3):
            x=5.236+k*.626
            if i==4: plant(x,-7.594,z+.065,.718)
            else: pot(x,-7.594,z+.065,.186+.036*((k+i)%3),["clay","linen",oak][(i*2+k)%3])
    hit(5.876,-7.594,0,2.287,.668,2.37)
    group("Kitchen | Casks")
    for x,y in [(5.07,-12.01),(5.07,-13.16),(6.125,-13.16),(12.14,-12.191)]:
        Z(oak,x,y,.025,.56,.411,.482,12)
        Z(oak,x,y,.585,.56,.482,.411,12)
        for z,r in ((.081,.437),(.558,.491),(1.054,.435)):
            Z("iron",x,y,z,.057,r,n=12)
        Z(wood,x,y,1.145,.013,.369,n=12)
        hit(x,y,0,.866,.866,1.145)

    def harvest(x,y,z,m):
        pot(x,y,z,.324,oak)
        for i in range(8):
            a=tau*i/7
            r=.199 if i<7 else 0
            E(m if i%3 else "bread",x+r*cos(a),y+r*sin(a),z+.346+.102*(i==7),.084,.087,.087)

    group("Kitchen | Bread board and fresh produce")
    table(8.314,-10.996,0,1.798,3.064,.94)
    B("linen",8.056,-11.928,.942,.344,1.317,.014)
    B("linen",8.056,-12.541,.608,.344,.022,.345)
    harvest(7.981,-9.883,.94,"red")
    harvest(8.748,-11.37,.94,"green")
    plant(8.668,-10.636,.942,.868)
    for x,y in ((8.652,-12.045),(8.80,-9.966),(7.91,-10.838)):
        E("bread",x,y,1.047,.222,.279,.132)
        for k in (-1,0,1): B("linen",x,y+.116*k,1.162-abs(k)*.014,.25,.019,.009,-14)
    B("wood",7.747,-11.591,.947,.476,.594,.044)
    B("steel",7.713,-11.51,.994,.08,.307,.018,16.)
    B("coal",7.78,-11.747,.987,.045,.189,.035,16.)
    for j in range(4):
        E("red",7.591,-11.376-j*.111,1.046,.056,.054,.061)
    pitcher(8.759,-12.448,.941,.124,"clay")
    pitcher(7.63,-12.274,.941,.109,"linen")
    group("Kitchen | Market crate")
    B(wood,11.28,-13.27,.018,1.867,.821,.826)
    for x in (10.438,11.28,12.119):
        B(oak,x,-13.27,0,.109,.891,.89)
    for k in range(4):
        B(oak,11.28,-13.697,.071+k*.212,1.869,.026,.166)
    harvest(10.875,-13.27,.844,"green")
    harvest(11.71,-13.27,.844,"linen")
    hit(11.28,-13.27,0,1.867,.821,.881)
    group("Kitchen | Pottery dresser")
    for y in (-13.647,-11.819):
        B(oak,12.605,y,1.447,.369,.072,1.883)
    for k in range(3):
        h=1.56+k*.758
        B(wood,12.571,-12.731,h,.448,1.967,.063)
        for i in range(3):
            y=-13.309+.574*i
            if i==k: pitcher(12.546,y,h+.063,.153,"clay")
            else: pot(12.546,y,h+.063,.182,("linen","clay")[i%2])

    # Upper galleries
    def seat(x,y,z,w,sign):
        for a in (-1,1):
            for b in (-1,1):
                B(wood,x+a*(w/2-.073),y+.311*b,z,.083,.083,.402)
            B(oak,x+a*(w/2-.064),y,z+.397,.107,.778,.332)
            B(gold,x+a*(w/2-.064),y,z+.729,.115,.781,.032)
        B(oak,x,y,z+.278,w,.814,.118)
        B(navy,x,y,z+.396,w-.143,.753,.132)
        B(wood,x,y+.372*sign,z+.395,w,.134,.756)
        B("blue",x,y+.298*sign,z+.467,w-.139,.118,.621)
        if w>1.31:
            for a in (-1,1):
                B("linen" if a>0 else "blue",x+a*.41,y+.126,z+.522,.417,.213,.417,13*a)
        hit(x,y,z,w,.822,1.149)

    for s in (-1,1):
        side="West" if s<0 else "East"
        z=4.6
        group(side+" gallery | Library")
        X=11.816*s
        B(wood,X,13.669,z,1.471,.158,2.573)
        for t in (-1,1):
            B(oak,X+t*.685,13.429,z,.113,.546,2.58)
        for i in range(6):
            B(oak,X,13.429,z+.071+i*.492,1.52,.55,.074)
            if i==5: break
            for k in range(10):
                x=X-.556+.123*k
                h=dice.uniform(.287,.402)
                B(dice.choice(["wine",navy,oak,"green","clay","linen"]),x,13.381,z+.145+i*.492,.112,.318,h)
                B("brass",x,13.215,z+.205+i*.492,.106,.014,.015)
        hit(X,13.429,z,1.52,.55,2.58)
        group(side+" gallery | Reading nook")
        rug(9.487*s,11.581,z+.002,3.703,3.434)
        plant(7.962*s,13.186,z,1.668)
        if s<0:
            table(-9.545,11.658,z+.013,1.535,.893,.813)
            seat(-9.661,12.692,z+.012,.827,1)
            seat(-9.14,10.64,z+.012,.827,-1)
            B("linen",-9.385,11.591,z+.83,.527,.413,.025,12)
            B("wine",-9.346,11.528,z+.854,.388,.336,.049,-8)
            x,y=-10.034,11.698
        else:
            seat(9.563,12.811,z+.013,1.964,1)
            table(9.816,11.283,z+.013,1.255,.71,.623)
            B("wine",9.657,11.196,z+.638,.445,.326,.092,16)
            table(11.583,12.13,z,.852,.762,.826)
            x,y=11.583,12.13
            group("East gallery | Court lute")
            E("bread",x,y+.088,z+1.137,.235,.176,.308)
            B(oak,x,y-.015,z+1.324,.088,.082,.552)
            B("brass",x,y-.001,z+1.859,.125,.09,.162,-11)
            F("dark",(x,y-.047,z+1.171),(x,y-.105,z+1.171),.069,n=11)
            B(wood,x,y-.091,z+.986,.163,.062,.031)
            for j in (-1,0,1):
                F("linen",(x+j*.019,y-.125,z+1.015),(x+j*.015,y-.057,z+1.916),.004,n=4)
                F(wood,(x-.117,y,z+1.942+j*.047),(x+.117,y,z+1.942+j*.047),.014,n=5)
            y-=.257
        group(side+" gallery | Candles")
        light(side+" study candles",(x,y,z+1.366),32,.137)
        for k in (-1,0,1):
            u=x+k*.175
            h=.286+.116*(k==0)
            Z(gold,u,y,z+.826,.063,.079)
            Z("linen",u,y,z+.889,h,.037)
            Z("flame",u,y,z+.889+h,.127,.041,0.,6)
        group(side+" gallery | Music stand")
        x,y=12.305*s,10.903
        B(wood,x,y,z,.599,.491,.119)
        B(oak,x,y,z+.119,.168,.167,.961)
        B(gold,x,y,z+.205,.215,.213,.072)
        B(gold,x,y,z+1.014,.262,.24,.079)
        box(oak,x,y,z+1.183,.773,.595,.115,0,0,25)
        box(wood,x,y-.261,z+1.102,.771,.067,.119,0,0,25)
        box("wine",x,y-.039,z+1.26,.584,.405,.034,0,0,25)
        for t in (-1,1):
            box("linen",x+.139*t,y-.054,z+1.287,.267,.37,.024,0,0,25)
            for i in range(4):
                box(dark,x+.139*t,y-.087+i*.05,z+1.289+i*.0233,.191,.009,.007,0,0,25)
        hit(x,y,z,.774,.609,1.345)

furnish_rooms()
