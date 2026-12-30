"""Watch, portrait gallery, rookery and throne hall inventory.
Local coordinates in metres, east X and north Y. Existing placements are
detached by primitive, leaving the surrounding architecture in its own mesh.
"""
from math import tau

A,B,I,W,D,O,T,F,U,N='gold brass iron wood dark oak trim linen wine navy'.split()
sides=(-1,1)

def base(m,x,y,z,w,d,h,a=0):box(m,x,y,z+h*.5,w,d,h,a)

def stem(m,x,y,z,r,h,rt=None,n=10):cyl(m,x,y,z+h*.5,r,h,n,rt)

def band(m,x,y,z,r,d=.01,n=16,axis='z'):
    def at(i):
        t=i*tau/n
        if axis=='z':return x+r*cos(t),y+r*sin(t),z
        return x+r*cos(t),y,z+r*sin(t)
    for i in range(n):rod(m,at(i),at(i+1),d,4)

def hit(x,y,w,d,h):block(x,y,h/2,w,d,h)

def knob(x,y,z,r=.029):
    rod(B,(x,y,z),(x,y-.046,z),r,8,r*.65)
    ball(A,x,y-.049,z,r,r*.86,r,7,4)

def chest(x,y,z,w,d,h,with_lid=True):
    for j in range(4):base(O if j%2 else W,x,y,z+.211*h*j,w,d,.205*h)
    for s in sides:
        u=x+s*w*.382
        for t in sides:
            base(I,u,y+t*d*.50,z,w*.059,.029,h*.91)
            for j in range(3):ball(B,u,y+t*(d*.51+.012),z+h*(.17+j*.31),.015,.015,.015,5,3)
        for v in (0,.792):
            base(I,x,y,z+v*h,w+.044,d+.027,.07*h)
        if with_lid:
            base(B,u,y,z+.97*h,w*.059,d+.014,h*.067)
        else:base(O,x,y+s*d*.467,z+h*.83,w,.12*d,.175*h)
    if with_lid:
        base(O,x,y,z+.859*h,w+.026,d+.028,.122*h)
        base(B,x,y-d*.51-.028,z+.486*h,.132,.047,h*.487)
        rod(I,(x,y-d*.51-.046,z+h*.686),(x,y-d*.51-.062,z+h*.686),.024,7)
        box(I,x,y-d*.51-.063,z+h*.624,.017,.014,.055)

def stool(x,y,roundtop=False):
    for s in sides:
        for t in sides:
            rod(O,(x+s*.182,y+t*.156,.019),(x+s*.139,y+t*.134,.426),.036,7,.046)
            rod(B,(x+s*.171,y+t*.15,.079),(x+s*.17,y+t*.15,.118),.041,7)
        box(W,x,y+s*.143,.184,.318,.038,.037)
        box(O,x+s*.16,y,.222,.037,.312,.044)
    if roundtop:
        stem(W,x,y,.417,.267,.077,.279,16)
        stem(B,x,y,.462,.28,.012,None,16)
    else:
        base(D,x,y,.399,.42,.384,.061)
        for j in range(3):base(W if j%2 else O,x,y+.157*(j-1),.456,.497,.155,.066)
    hit(x,y,.452,.444,.491)

def candle(x,y,z,h=.27):
    stem(B,x,y,z,.093,.046,.052)
    stem(F,x,y,z+.042,.039,h)
    stem('flame',x,y,z+h+.042,.036,.114,.002,6)
    stem('amber',x,y,z+h+.043,.042,.052,.003,6)

def rosevase(x,y,z):
    for u,r,h,t,m in ((0,.122,.045,.15,B),(.04,.108,.17,.199,N),(.197,.199,.132,.129,N),(.32,.125,.057,.101,A),(.371,.108,.039,.149,B)):
        stem(m,x,y,z+u,r,h,t,14)
    for j in range(9):
        a=j*2.3999
        X,Y=x+.233*cos(a),y+.233*sin(a)
        Z=z+.661+.108*cos(j*2)
        rod('green',(x,y,z+.348),(X,Y,Z),.012,4)
        ball('leaf',.75*X+.25*x,.75*Y+.25*y,Z-.105,.109,.067,.058,6,3)
        for k in range(4):
            ball('red' if k%2 else U,X+.045*cos(k*1.571),Y+.045*sin(k*1.571),Z,.058,.058,.063,5,3)
        ball('damask',X,Y,Z+.043,.04,.04,.053,5,3)

def watch():
    take(1,'bronze bell and clapper')
    take(1,'Bell tower',where=lambda x,y,z,w,d,h,m:1.84<z<2.41 and abs(x-4.19)<.79)
    # Bronze bead course and the cast raven crest.
    for j in range(32):
        a=tau*j/32
        ball(A,4.19+.617*cos(a),2.387+.617*sin(a),2.452,.021,.021,.027,6,3)
    path=[(-.19,-.193),(-.112,-.012),(-.074,.082),(.015,.111),(.072,.187),(.139,.17),(.204,.114),(.122,.112),(.119,.014),(.029,-.061),(.03,-.113),(.088,-.129),(-.057,-.127),(-.045,-.09)]
    face(B,[(4.19+u,1.695,2.158+v) for u,v in path[::-1]])
    for s in sides:rod(A,(4.19+s*.085,1.702,2.142),(4.19+s*.085,1.82,2.142),.035,6)
    take(2,'carved oak gallows')
    take(2,'Bell tower')
    take(3,'Signal battery',where=lambda x,y,z,w,d,h,m: -3.74<y<-3.24)
    take(4,'Signal flags',where=lambda x,*rest:x<0)
    # A bright free-flying streamer answers the alarm horn on the east platform.
    item(5)
    x,y=6.159,2.875
    stem(T,x,y,0,.248,.28,.146)
    stem(B,x,y,.237,.041,2.65)
    stem(A,x,y,2.862,.088,.195,.003,8)
    for v in (.27,2.21,2.76):stem(A,x,y,v,.084,.067)
    hit(x,y,.333,.33,2.86)
    for s in sides:
        def flutter(i,v):
            a=i/14
            return x+a*1.673, y+.174*sin(a*9),2.471+s*(.223-v*(1-a)*.232)+.054*cos(a*12)-.239*a
        for i in range(14):
            pts=[flutter(i,0),flutter(i,1),flutter(i+1,1),flutter(i+1,0)]
            face('#c24912' if i%4<2 else '#e46014',pts[::s])
            rod(A,pts[0],pts[-1],.011,4)
    x,y=3.842,-3.145
    item(6)
    chest(x,y,0,1.033,.811,.712,False)
    hit(x,y,1.07,.84,.739)
    for i in range(5):
        r=.047+.059*i
        band('#c29f5c',x,y,.657,r,.035,18)
    rod('bread',(x+.29,y,.682),(x+.42,y-.556,.615),.033)
    rod('bread',(x+.42,y-.556,.615),(x+.381,y-.544,.163),.034)
    # Detach the second cot. The dormitory inserts supply its buffalo plaid.
    x=-5.709
    take(9,'Sleeping bay 1',(x+.673,3,1.65),(x+1,3.365,2.452))
    rod(I,(x+.832,3.236,2.323),(x+.832,3.236,2.55),.019,6)
    rod(I,(x+.832,3.236,2.55),(x+.832,3.539,2.55),.023,6)
    take(18,'Sleeping bay 1',where=lambda x,y,z,w,d,h,m:m==N or (m==B and d<.06 and w>1))
    take(18,'ribbed windows',(x-.68,1.77,.87),(x+.68,2.79,.90))
    for j in range(4):
        box('#454469',x,1.804+j*.192,.876,1.116,.087,.007)
    for j in range(18):
        rod('#514d71',(x+(j-8.5)*.061,1.677,.868),(x+(j-8.5)*.061,1.653,.783),.012,4)
    take(7,'Sleeping bay 1',where=lambda X,y,z,w,d,h,m:X<x+.65)
    take(7,'ribbed windows',(x-.66,1.58,0),(x+.66,3.59,.62))
    item(8)
    chest(-4.879,2.31,0,.368,.95,.449)
    hit(-4.879,2.31,.399,.95,.445)
    take(10,'Firebrick chimney')
    box('trim',-7.249,-2.587,2.112,2.483,.21,.188)
    for t in sides:
        box('brass',-7.249,-2.695,2.112+t*.082,2.487,.044,.032)
    g='Watch office'
    take(11,g,(-5.059,-2.452,.06),(-4.281,-1.717,1.22))
    for s in sides:
        base(O,-4.694+s*.268,-2.18,.464,.069,.078,.256)
        base(U,-4.694+s*.268,-2.072,.694,.083,.48,.062)
    box(U,-4.694,-1.89,.798,.44,.058,.367)
    take(12,g,(-3.812,-3.55,.885),(-3.043,-2.745,1.98))
    take(13,g,(-4.842,-3.563,.889),(-3.911,-2.824,1.24))
    for t in range(4):
        for k in range(3):
            stem(B,-4.63+k*.193,-3.362+t*.101,.905,.008,.003,None,5)
    take(14,g,where=lambda x,y,z,w,d,h,m:z>.04)
    for s in sides:
        base(O,-4.445+s*.594,-2.723,.562,1.12,.046,.205)

        ball(A,-4.445+s*.594,-2.684,.661,.042,.03,.043,6,3)
    take(15,'Guard desk',where=lambda x,y,z,w,d,h,m:y>-3.0)
    band(A,-5.424,-2.917,.926,.074,.008,10)
    take(16,'Guard desk')
    for s in sides:box(B,-5.376,-3.21,.935,.328,.009,.009,s*24)
    item(17)
    stool(-5.703,-2.094)
    item(19)
    # Timber entry leaf, set against the inside of the north return.
    x,y=-1.221,3.58
    hit(x,y,1.043,.183,2.374)
    for i in range(5):base(W if i%2 else O,x+(i-2)*.169,y,0,.163,.104,2.23)
    for t in sides:base(D,x+t*.468,y,.003,.103,.139,2.396)
    box(W,x,y,2.294,1.032,.159,.153)
    for v in (.421,1.783):
        box(I,x-.164,y-.059,v,.603,.062,.084)
        for j in range(3):knob(x-.401+.19*j,y-.081,v,.017)
    band(B,x+.318,y-.107,1.018,.076,.013,12,'y')
    knob(x+.318,y-.074,1.096)
    take(20,'ribbed windows',(-3.085,3.41,.948),(-1.733,3.84,3.071))
    item(21)
    x,y=4.079,3.647
    base('shade',x,y,0,3.471,.253,.171)
    base(T,x,y,.803,3.44,.241,.111)
    for k in range(9):
        u=x+(k-4)*.407
        stem('stone',u,y,.154,.092,.123,.072,8)
        stem(T,u,y,.267,.071,.395,.048,8)
        stem('stone',u,y,.642,.052,.169,.098,8)
    for s in sides:base(T,x+s*1.73,y,0,.211,.284,1.01)
    hit(x,y,3.658,.288,.943)
    take(22,'Signal battery',(6.54,1.66,0),(7.95,2.09,3.36))


def cabriole(x,y,z,h):
    stem(B,x,y,z,.058,.066,.041,8)
    stem(O,x,y,z+.066,.036,h-.288,.06,7)
    ball(W,x,y,z+h-.22,.079,.078,.084,7,4)
    stem(B,x,y,z+h-.163,.069,.043)
    stem(D,x,y,z+h-.12,.064,.119,.091,8)

def upholstery(x,y,w,d):
    for u in sides:
        for t in sides:cabriole(x+u*(w*.5-.082),y+t*(d*.5-.075),0,.434)
        for v in (.372,.505):
            box(B,x,y+u*(d*.5-.011),v,w,.035,.031)
        base(U,x+u*(w*.5-.052),y+.01,.512,.118,d-.041,.212)
        ball('velvet',x+u*(w*.5-.052),y-.014,.747,.101,d*.53,.086,8,4)
        knob(x+u*(w*.5-.054),y-d*.46,.728,.036)
    base(D,x,y,.366,w,d,.131)
    base(U,x,y,.488,w-.05,d-.021,.114)
    hit(x,y,w,d,.902)

def gallery():
    # The first three paintings and the easel study use individually modelled cameos.
    for n,j in ((1,2),(2,1),(3,3),(13,4)):
        take(n,'Dynastic portraits | panel '+str(j))
        x=-6.29 if j==4 else -7.105+2.362*(j-1)
        y=4.218 if j==4 else 6.917;z=.676 if j==4 else .861
        w=.857 if j==4 else 1.148
        for s in sides:
            for t in range(8):
                ball(A,x+s*(w*.5+.043),y,z+.156+t*w*.166,.03,.028,.031,6,3)
    take(4,'Marble sentinel 1',where=lambda x,y,z,w,d,h,m:z<2.591)
    # The sword and cross guard rest in the effigy's gloved hands.
    x=-5.893
    box(T,x,6.085,1.146,.062,.041,1.109)
    box(T,x,6.085,1.649,.439,.057,.061)
    stem(T,x,6.085,1.672,.043,.234)
    ball('marble',x,6.085,1.93,.067,.066,.061)
    for t in sides:
        rod(T,(x+t*.383,6.243,1.347),(x+t*.104,6.106,1.643),.069)
        ball(T,x+t*.105,6.081,1.648,.084,.091,.087)
    take(5,'North aisle',where=lambda x,y,z,w,d,h,m:-5.1<x<-4.3)
    x,y=-4.689,6.512
    for i in range(12):
        u=(i-5.5)/5.5
        X=x+.644*u;Y=y+.198-.199*u**4
        height=.472-.238*u**4
        base(U,X,Y,.529,.129,.115,height)
        ball('velvet',X,Y,.516+height,.093,.081,.084,7,4)
        ball(A,X,Y-.068,.603+height*.413,.014,.012,.015,5,3)
    box(B,x,y-.246,.438,1.373,.016,.021)
    for t in sides:
        ball('velvet',x+t*.665,y-.047,.661,.096,.204,.103)
    take(6,'caravel 3',(4.46,-1.79,0),(5.813,-1.527,3.03))
    # Folded drapery either side of the northern lancet.
    item(27)
    x=-5.893
    for j in range(20):
        def ribbon(k,f):
            a=k/20
            return (x+(a-.5)*1.458,6.966+.047*cos(a*tau*6),
                    3.346-.058*sin(a*pi)-f*(.184+.304*sin(a*pi)))
        p=[ribbon(j,1),ribbon(j+1,1),ribbon(j+1,0),ribbon(j,0)]
        face('velvet' if j%3 else U,p)
        rod(A,p[0],p[1],.017,4)
        if j%2==0:
            u,v,z=p[0];stem(A,u,v,z-.117,.02,.117,.007,5)
    rod(B,(x-.861,6.965,3.371),(x+.861,6.965,3.371),.029,8)
    for t in sides:ball(A,x+t*.88,6.965,3.371,.07,.061,.074)
    # A fifth oil portrait is mounted on the back of the new alcove.
    x,y=4.576,4.772
    item(15)
    base(O,x,y,0,2.538,.142,3.231)
    hit(x,y,2.662,.294,3.285)
    for k in range(20):
        box('velvet' if k%2 else U,x+(k-9.5)*.121,y-.07,1.655,.113,.092,3.132)
    for t in sides:
        stem(B,x+t*1.248,y,0,.071,3.328)
        stem(A,x+t*1.248,y,3.324,.083,.275,.001,7)
        base(D,x+t*1.211,y,.012,.193,.476,.156)
    for v in (.146,3.113):
        box(B,x,y-.088,v,2.557,.116,.089)
        for k in range(21):ball(A,x+(k-10)*.12,y-.148,v,.031,.026,.034,5,3)
    item(14)
    def layer(m,z,w,h,d):
        box(m,x,y-d,z,w,.062,h)
    layer(D,2.113,1.491,1.847,.159)
    layer(A,2.113,1.421,1.796,.183)
    layer(B,2.113,1.313,1.697,.206)
    layer('#402c21',2.113,1.267,1.639,.217)
    for t in sides:
        for k in range(13):
            ball(A,x+t*.667,y-.248,1.365+k*.124,.035,.032,.051,6,3)
    for k in range(11):
        a=k*pi/10
        ball(A,x+.432*cos(a),y-.235,3.003+.079*sin(a),.054,.042,.083+.067*(k==5),6,3)
    def profile(m,d,pts):
        face(m,[(x+X,y-.26-d,Z+2.113) for X,Z in pts])
    profile('wood',.006,[(-.29,.08),(-.31,.45),(-.229,.664),(.102,.698),(.272,.514),(.262,.055),(.322,-.26),(.052,-.17)])
    profile('#f3ba88',.009,[(-.239,.45),(-.271,.289),(-.347,.19),(-.276,.177),(-.231,.03),(-.108,.037),(-.106,-.29),(.135,-.298),(.011,.417),(-.168,.561)])
    profile('#1c5050',.013,[(-.503,-.712),(-.414,-.281),(-.173,-.136),(-.084,-.267),(.081,-.073),(.399,-.261),(.501,-.712)])
    profile(D,.014,[(-.149,.326),(-.261,.342),(-.219,.298)])
    profile('wine',.015,[(-.21,.122),(-.261,.13),(-.241,.092)])
    for i in range(9):
        a=i*pi/8
        ball(F,x+.207*cos(a),y-.285,1.965-.192*sin(a),.022,.017,.022,6,3)
    item(16)
    Y=y-.442
    base(W,x,Y,.843,2.267,.739,.078)
    base(O,x,Y,.721,2.168,.679,.131)
    base(B,x,Y,.818,2.232,.714,.042)
    for t in sides:
        for u in sides:cabriole(x+t*.98,Y+u*.26,0,.745)
        box(A,x+.516*t,Y-.347,.765,.86,.021,.015)
        knob(x+.516*t,Y-.359,.769)
    hit(x,Y,2.267,.746,.909)
    item(21)
    rosevase(x-.738,Y,.921)
    item(7)
    u=x+.733
    stem(B,u,Y,.921,.211,.128,.062)
    stem(A,u,Y,1.027,.054,.426)
    for k in (-2,-1,0,1,2):
        a=u+.164*k;v=1.716-.116*abs(k)
        rod(B,(u,Y,1.344),(a,Y,1.286),.026)
        rod(A,(a,Y,1.286),(a,Y,v),.023)
        candle(a,Y,v,.217)
    item(20)
    u,v=2.478,4.226
    upholstery(u,v,.784,.665)
    base(O,u,v+.312,.452,.702,.073,1.139)
    base(U,u,v+.269,.713,.623,.037,.828)
    for t in sides:
        stem(B,u+t*.366,v+.306,.384,.039,1.26)
        stem(A,u+t*.366,v+.306,1.622,.061,.25,.001,6)
        rod(B,(u+t*.354,v+.27,1.493),(u,v+.27,1.768),.052)
    # The atelier retains its old easel and desk, with their supplies separable.
    g='West atelier'
    take(8,g,(-7.25,4.29,0),(-5.515,5.213,2.42),where=lambda x,y,z,w,d,h,m:z>.042)
    box(O,-6.29,4.281,.639,1.221,.177,.076)
    take(12,g,(-5.814,2.313,.892),(-5.382,2.62,1.585))
    band(B,-5.599,2.487,.98,.116,.009)
    take(17,g,(-7.397,1.926,.048),(-5.151,2.983,1.411))
    item(18)
    a,b=-6.883,2.286
    # The palette has an actual drilled thumb hole.
    for j in range(20):
        def rim(k,r):
            ang=k*tau/20
            return a+(.282*cos(ang) if r else .04*cos(ang)+.098),b+(.163*sin(ang) if r else .04*sin(ang)-.074)
        for t in (0,1):
            face(W,[(*rim(k,r),.907+t*.037) for k,r in [(j,0),(j,1),(j+1,1),(j+1,0)]][::2*t-1])
            face(O,[(*rim(k,t),.907+v*.037) for k,v in [(j,0),(j+1,0),(j+1,1),(j,1)]])
    for j,m in enumerate((U,'red',A,'green',N,'black')):
        ball(m,a+.205*cos(j*.664),b+.108*sin(j*.664),.95,.038,.033,.023,6,3)
    item(19);stool(-6.59,3.426,True)
    item(22)
    x,y=6.585,4.143
    for z,w,h,m in ((0,.873,.152,D),(.141,.753,.949,O),(1.09,.862,.079,B),(1.16,.941,.081,D)):
        base(m,x,y,z,w,w,h)
    for t in sides:base(B,x+t*.321,y-.381,.189,.047,.033,.828)
    base(W,x,y-.38,.241,.471,.052,.716)
    hit(x,y,.951,.942,1.741)
    item(9)
    stem('marble',x,y,1.241,.297,.216,.169)
    ball(T,x,y,1.486,.387,.196,.169,12,6)
    stem('marble',x,y,1.458,.147,.295,.105)
    ball('marble',x,y,1.878,.206,.209,.277,14,8)
    for t in sides:
        ball(T,x+t*.192,y,1.861,.048,.046,.083,7,4)
        ball('shade',x+t*.078,y-.195,1.913,.051,.009,.019,7,4)
        ball('marble',x+t*.078,y-.202,1.938,.062,.018,.016,7,4)
        for k in range(5):ball(T,x+.188*t,y+.011,2.058-k*.056,.064,.108,.067,6,3)
    rod(T,(x,y-.177,1.941),(x,y-.237,1.838),.023,7,.041)
    ball(T,x,y-.192,1.784,.068,.02,.017,8,4)
    for k in range(12):ball(T,x+.163*cos(k*tau/12),y+.15*sin(k*tau/12),2.057,.066,.065,.102)
    for i,n in enumerate((11,23,24)):
        g='Maritime cases | caravel '+str(i+1)
        y=-2.091-1.496*i
        # The brass skeleton and tabletop belong to the case, not to the model.
        take(n,g,(5.433,y-.256,.853),(7.003,y+.256,1.135))
        # Each display has its own rig. The earlier generic topsides are
        # removed below without touching the glass frame or display table.
        take(None,g,(5.433,y-.256,1.1351),(7.003,y+.256,2.117))
        # The rigging is rebuilt with lateens, brig yards or a raised stern.
        item(n)
        lines=([(-.423,1.746),(.025,2.058),(.47,1.895)],
               [(-.289,2.151),(.34,2.048)],
               [(-.459,1.815),(-.046,2.178),(.405,2.037)])[i]
        for j,(dx,h) in enumerate(lines):
            m=6.218+dx
            rod(W,(m,y,1.121),(m,y,h),.022,7,.015)
            for side in sides:
                rod(D,(m,y,h-.11),(m+.163*side,y+side*.153,1.10),.006,4)
            if (i==0 and j<2) or (i==2 and j==0):
                p=(m-.27,y,1.213);q=(m+.157,y,h-.052);r=(m+.182,y-.066,1.227)
                rod(O,p,q,.016)
                face(F,[p,r,q]);face(F,[q,r,p])
            else:
                span=.265 if i==1 else .179
                for t in range(2):
                    z=h-.129-t*.341
                    rod(B,(m-span-.019,y,z),(m+span+.019,y,z),.014)
                    cloth=(F,N,U)[i]
                    for k in range(5):
                        a=k/5;b=(k+1)/5
                        def corner(s,d):return m+s*span*(1-.1*d),y-.03-.065*sin(pi*d),z-.306*d
                        vs=[corner(-1,b),corner(1,b),corner(1,a),corner(-1,a)]
                        color=A if k==4 and i else cloth
                        face(color,vs);face(color,vs[::-1])
                    if i:
                        face(F,[(m-.061,y-.097,z-.148),(m,y-.11,z-.217),(m+.061,y-.097,z-.148),(m,y-.11,z-.061)])
        x,h=max(lines,key=lambda a:a[1])
        def flag():return [(6.218+x,y,h),(6.218+x,y,h-.123),(6.434+x,y,h-.062)]
        face('red',flag());face('red',flag()[::-1])
        if i==2:
            box(D,5.649,y,1.193,.321,.372,.174)
            box(A,5.649,y,1.28,.348,.379,.031)
            for t in sides:
                for p in range(3):box('amber',5.56+.091*p,y+t*.189,1.209,.061,.01,.074)
        take(n,'Shipwright',(5.449,y-.239,.99),(6.977,y+.239,1.165))
        for t in sides:
            rod(W,(6.218+t*.634,y,1.043),(6.218+t*.847,y,1.248+.052*i),.049,7,.017)
        if i==2:
            for side in sides:
                for j in range(7):box(B,6.218+.18*(j-3),y+side*.168,1.021,.035,.02,.039)
    take(10,'caravel 1')
    take(10,'Shipwright',(5.196,-2.553,2.21),(7.21,-1.603,2.46))
    for sign in sides:
        for k in range(3):
            base(W,6.218+.574*(k-1),-2.091+sign*.352,.078,.546,.051,.582)
            box(D,6.218+.574*(k-1),-2.091+sign*.384,.348,.416,.023,.479)
            if sign<0:knob(6.218+.574*(k-1),-2.477,.55)
    take(25,'Gilded light well',(-4.321,1.94,.09),(-1.611,2.234,1.15))
    take(25,'Light courts',(-4.321,1.94,.09),(-1.611,2.234,1.358))
    take(26,'Paving',(-1.6,-1.419,-.01),(1.6,1.419,.01))
    # The marble flags have a shallow backing bed underneath the visible finish.
    vs,fs,ms=item(26)
    for f in list(fs):
        if len(f)!=4:continue
        pts=[vs[k] for k in f]
        poly('onyx',[(x,y,-.047) for x,y,z in pts]+pts,
             [(3,2,1,0),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])


def lookout():
    take(1,'Raven weather vane')
    x,y=-7.651,4.671
    rod(A,(x,y-.569,2.188),(x,y+.329,2.188),.022)
    rod(B,(x,y-.568,2.188),(x,y-.702,2.188),.094,5,.001)
    for v in (1.764,2.794,2.913):band(A,x,y,v,.081,.016,10)
    take(20,'Brass telescope',where=lambda x,y,z,w,d,h,m:z<.032)
    for t in sides:
        for j in range(13):box('gold',-3.894+(j-6)*.212,3.351+t*1.121,.029,.041,.041,.006,45)
    take(2,'Brass telescope')
    take(2,'brass azimuth scales')
    take(3,'celestial globe')
    take(4,'pigeonholes and dispatches',(2.392,4.566,.05),(5.693,5.149,2.432))
    take(4,'wax seals and tide table',(2.427,4.543,.131),(5.649,4.921,2.365))
    base(D,4.052,4.932,2.371,3.433,.608,.093)
    base(B,4.052,4.912,2.346,3.321,.591,.029)
    for t in range(7):
        for k in range(5):box(B,2.692+t*.454,4.729,.136+k*.427,.106,.033,.043)
    take(5,'pigeonholes and dispatches',(6.816,3.136,.0),(7.52,3.879,1.543))
    for j in range(16):
        a=j*tau/16
        rod(A,(7.19+.226*cos(a),3.496+.226*sin(a),.093),(7.19+.278*cos(a),3.496+.278*sin(a),.506),.008,4)
    take(6,'Rookery | nesting boxes')
    take(6,'Rookery | scalloped eaves')
    for i in range(5):
        for j in range(2):
            base(O,-7.083+i*.844,-4.428,.219+j*.741,.511,.348,.056)
            box(B,-7.083+i*.844,-4.261,.243+j*.741,.514,.037,.023)
    for t in sides:
        g='Rookery' if t<0 else 'Falcon mews'
        x,y=t*4.515,-2.28
        take(8 if t<0 else 9,g,(x-.46,y-.41,1.539),(x+.399,y+.247,2.257))
        # Closed talons, layered tail feathers and the falcon’s dark hood.
        for s in sides:
            for k in range(3):
                rod(B,(x+s*.046,y,1.568),(x+s*.047+.011*k,y+(k-1)*.063,1.503),.009,5)
            ball('black',x+.213,y+.085*s,1.936,.011,.012,.014,6,3)
            if t>0:
                ball('linen',x+.156,y+s*.076,1.838,.052,.032,.062,6,3)
                rod(D,(x+.192,y+s*.079,1.938),(x+.146,y+s*.111,1.797),.024,6,.007)
        if t>0:rod(B,(x+.328,y,1.906),(x+.354,y,1.846),.024,6,.004)
        if t<0:take(7,g,(x-.425,y-.392,.031),(x+.37,y+.335,1.534))
    take(21,'Falcon mews',where=lambda x,y,z,w,d,h,m:z<.031)
    take(12,'Bird chambers',(5.68,4.42,1.718),(6.141,5.167,2.649))
    band(B,5.918,4.606,2.46,.07,.012,10,'y')
    take(23,'Stargazer',(-5.721,4.891,0),(-3.45,5.349,3.778))
    # New workbench in the eastern office.
    x,y=2.641,3.381
    item(22)
    base(D,x,y,.677,1.398,1.007,.098)
    for j in range(5):base(O if j%2 else W,x,y+(j-2)*.218,.776,1.498,.216,.084)
    for t in sides:
        for s in sides:cabriole(x+t*.584,y+s*.407,0,.698)
        base(O,x+.305*t,y+.485,.507,.571,.063,.211)
        ball(B,x+.305*t,y+.549,.623,.038,.034,.038,7,4)
    hit(x,y,1.509,1.073,.861)
    item(10)
    # Bridle loops are modelled as continuous buckled leather straps.
    for t in sides:
        base(O,x+t*.614,y-.436,.819,.088,.099,1.185)
        stem(A,x+t*.614,y-.436,1.962,.059,.14,.009,7)
    base(W,x,y-.44,1.733,1.411,.119,.243)
    for j in range(4):
        u=x+.29*(j-1.5);v=y-.244
        rod(B,(u,y-.427,1.84),(u,v,1.826),.017,7)
        ball(A,u,v,1.845,.047,.052,.057)
        height=.574+.177*(j%2)
        for k in range(16):
            def p(a):
                th=a*tau/16
                return u+.072*cos(th),v-.046*sin(th),1.858+(sin(th)-1)*height*.48
            rod(W if j%2 else D,p(k),p(k+1),.027,5)
        band(B,u,v+.036,1.819-height,.058,.012,10,'y')
    item(13)
    a,b=x+.283,y+.112
    # The long cuff flares away from the palm, and each finger tapers independently.
    rod('#783c22',(a,b-.279,.96),(a,b-.009,.943),.127,10,.083)
    for u,r in ((-.079,.103),(-.261,.136)):
        rod(B,(a,b+u,.956),(a,b+u+.024,.956),r,10)
    ball(O,a,b+.065,.944,.099,.129,.064,10,5)
    for j in range(4):
        xx=a+(j-1.5)*.045
        rod('#844b2f',(xx,b+.124,.948),(xx+(j-1.5)*.006,b+.274-.017*(j-1)**2,.89),.027,7,.019)
    rod(W,(a-.053,b+.026,.945),(a-.15,b+.143,.914),.048,8,.028)
    item(14)
    a,b=x-.263,y+.066
    stem(N,a,b,.863,.148,.137,.132,12)
    ball(N,a,b,1.006,.132,.138,.103,10,5)
    band(A,a,b,.889,.147,.01,15)
    rod(O,(a,b+.118,.942),(a,b+.16,.915),.056,7,.011)
    for k in range(3):
        rod('#b76e3d',(a,b,1.088),(a+.038*(k-1),b-.045,1.227+.041*k),.016,6,.038)
        rod(D,(a+.038*(k-1),b-.045,1.227+.041*k),(a+.057*(k-1),b-.163,1.241+.041*k),.038,6,.003)
    item(11)
    a,b=4.072,1.978
    stem(W,a,b,.012,.377,.082,.412,14)
    for i in range(16):
        th=tau*i/16
        def at(k):
            r=.376*sqrt(max(0,1-(k/6)**2))
            return a+r*cos(th),b+r*sin(th),.369+.415*k/6
        rod(O,(a+.383*cos(th),b+.383*sin(th),.073),at(0),.019,5)
        for k in range(6):rod('bread',at(k),at(k+1),.014,5)
    for v in (.097,.163,.34,.412,.482,.609,.72):
        r=.381*sqrt(max(0,1-(max(0,v-.369)/.415)**2))
        band(W,a,b,v,r,.017,16)
    band(B,a,b,.829,.117,.023,12,'y')
    hit(a,b,.78,.758,.769)
    item(16)
    a,b=-2.263,-4.632
    chest(a,b,0,.862,.711,.734)
    for t in sides:
        box(O,a+.25*t,b,.841,.636,.86,.075,0,(-26 if t<0 else 26))
    base(B,a,b,.97,.059,.891,.073)
    knob(a,b-.36,.604)
    hit(a,b,.93,.861,.903)
    item(15)
    a,b=-5.198,-4.061
    stem(O,a,b,0,.284,.17,.401,11)
    for k in range(6):
        band('bread' if k%2 else W,a,b,.046+.027*k,.313+.017*k,.026,14)
    for k in range(19):
        t=tau*k/19
        rod(W,(a+.328*cos(t),b+.328*sin(t),.058),(a+.395*cos(t+.467),b+.395*sin(t+.467),.23+.042*cos(k)),.019,4,.003)
    item(17)
    ball('#dad5c4',a,b,.33,.236,.203,.162,10,5)
    for t in sides:
        ball('#a69684',a-.061,b+.149*t,.351,.207,.079,.124,9,4)
        for k in range(4):
            rod('#afa493',(a-.026-.042*k,b+.217*t,.389),(a-.172-.041*k,b+.193*t,.285),.03,5,.006)
    ball('#60958d',a+.159,b,.457,.083,.083,.127)
    ball('#c6bfab',a+.185,b,.565,.097,.092,.091)
    rod('#9f7863',(a+.243,b,.576),(a+.338,b,.543),.037,6,.003)
    for t in sides:ball(I,a+.226,b+.081*t,.587,.015,.013,.014)
    item(18)
    chest(-6.701,-1.963,0,1.136,.785,.643)
    hit(-6.701,-1.963,1.164,.792,.648)
    item(19)
    a,b=6.046,5.009
    base(O,a,b,.671,.741,.133,.932)
    for j in range(4):
        u=a+.164*(j%2*2-1);z=.903+.386*(j//2)
        box(F,u,b-.081,z,.298,.026,.343,0,(-1)**j*4)
        knob(u,b-.105,z+.102,.023)
        for k in range(4):box(D,u,b-.103,z-.052*k,.14+.02*(k%3),.007,.009)


def throne_room():
    # Exclude the thin gilt carpet strips on the lower steps from the throne.
    take(23,'Crimson throne',where=lambda x,y,z,w,d,h,m:y<7)
    take(1,'Crimson throne')
    # Paired sculpted bird finials cap the throne's armrests.
    for t in sides:
        x=.82*t
        ball(B,x,7.872,2.075,.091,.155,.128)
        ball(A,x,7.758,2.182,.078,.083,.082)
        rod(B,(x,7.71,2.183),(x,7.578,2.154),.041,7,.001)
        for k in range(4):
            rod(A,(x+t*.081,7.816+.021*k,2.121-.018*k),
                (x+t*.085,8.124+.015*k,1.994-.028*k),.025,5,.005)
        for u in sides:ball('black',x+.064*u,7.721,2.205,.012,.013,.013,5,3)
    g='Raised court and canopy'
    take(9,g,(3.241,5.91,0),(4.62,6.536,4.165))
    # Separate the dais first so the hanging silks remain movable independently.
    take(23,g,where=lambda x,y,z,w,d,h,m:w>2.8 and z<.723)
    take(23,'Gilded altar risers',where=lambda x,y,z,w,d,h,m:y>5.33)
    take(2,g,where=lambda x,y,z,w,d,h,m:y>7.62)
    take(3,'Sunburst rose')
    take(4,'Sanctuary and clerestory',(4.072,9.31,3.23),(6.426,9.50,9.378))
    take(5,'Scribe desk 11.63 1',where=lambda x,y,z,w,d,h,m:y>-9.758)
    for s in sides:
        x=-11.63+s*.513
        box(W,x,-9.691,.704,.972,.054,.149)
        box(D,x,-9.722,.704,.779,.029,.093)
        knob(x,-9.745,.707,.034)
    take(21,'Petitioner pew 11.63 1',where=lambda x,y,z,w,d,h,m:m==U)
    for i in range(10):
        box(A,11.63+(i-4.5)*.209,-9.225,.576,.03,.03,.006,45)
    take(6,'Petitioner pew 11.63 1')
    for j in range(5):
        x=11.63+(j-2)*.48
        box(D,x,-9.593,.736,.435,.021,.487)
        for t in sides:
            box(O,x+t*.163,-9.61,.678,.032,.027,.332)
            rod(B,(x+t*.165,-9.617,.832),(x,-9.617,.963),.014,5)
    take(7,'Black and ivory pavement',where=lambda x,y,z,w,d,h,m:z>.022)
    take(7,'Gilded altar risers')
    take(7,'Gold compass and lift inlay')
    box(U,0,-3.23,.024,3.38,22.10,.006)
    item(8)
    x,y=2.271,11.862
    upholstery(x,y,.843,.816)
    base(O,x,y+.369,.463,.736,.089,1.126)
    base('velvet',x,y+.301,.645,.597,.066,.898)
    for s in sides:
        stem(B,x+s*.389,y+.33,.421,.052,1.269)
        stem(A,x+s*.389,y+.33,1.661,.074,.259,.006,7)
        rod(B,(x+s*.354,y+.303,1.492),(x,y+.303,1.899),.046,7)
        for k in range(5):knob(x+s*.244,y+.288,.749+k*.176,.018)
    item(10)
    x,y=10.77,10.42
    for z,r,h,t,m in [(0,.264,.098,.287,D),(.095,.247,.181,.09,B),(.276,.104,.076,.105,A),(.348,.069,.868,.048,B),
                        (1.206,.118,.08,.068,A),(1.285,.055,.365,.099,B),(1.64,.157,.054,.17,A)]:
        stem(m,x,y,z,r,h,t,12)
    candle(x,y,1.694,.438);hit(x,y,.488,.472,1.696)
    item(11)
    # Sloped reading stand with an open, bound and illuminated manuscript.
    x,y=-12.83,10.53
    for z,w,h,m in [(0,.938,.121,D),(.112,.784,.11,O),(.218,.578,1.027,O),(1.232,.716,.092,B)]:
        base(m,x,y,z,w,w*.771,h)
    for s in sides:
        stem(B,x+s*.219,y-.22,.215,.027,1.017)
        rod(A,(x+s*.219,y-.223,1.037),(x,y-.223,1.199),.022,7)
    box(O,x,y,1.333,1.207,.819,.099,0,0,21)
    box(B,x,y-.389,1.286,.851,.045,.061)
    for s in sides:
        box(U,x+s*.221,y,1.407,.443,.665,.035,0,4*s,21)
        box(F,x+s*.212,y-.014,1.441,.417,.631,.059,0,4*s,21)
        for k in range(12):
            dy=(k-5.5)*.041
            box(D if k>0 else 'red',x+s*.218,y-.03+dy,1.472+.384*dy,.241 if k%3==1 else .317,.008,.009,0,4*s,21)
    hit(x,y,1.183,.806,1.326)
    item(12)
    x,y=2.177,-14.131
    rod(B,(x,y-.032,1.769),(x,y-.032,2.379),.092,8,.049)
    for t in sides:
        rod(A,(x,y,1.911),(x+t*.241,y+.239,2.048),.034,7)
        rod(B,(x+t*.241,y+.239,2.048),(x+t*.241,y+.239,2.258),.033,7)
        candle(x+t*.241,y+.239,2.251)
    band(A,x,y+.037,2.169,.138,.022,12,'y')
    take(13,'Privy council chamber',(-1.672,10.779,.025),(1.678,14.147,1.066))
    band(A,0,12.47,.931,1.525,.017,32)
    band(B,0,12.47,.931,.851,.021,24)
    for i in range(16):
        a=tau*i/16
        def point(t,r):return (r*cos(t),12.47+r*sin(t),.937)
        face(A,[point(a-.189,.138),point(a,.763 if i%2==0 else .41),point(a+.189,.138)])
    take(14,'Privy council chamber',(-6.66,13.44,.0),(-2.193,14.314,3.816))
    take(15,'Side arcade 1',(7.56,2.263,2.759),(8.017,2.866,4.832))
    for i in range(8):
        band(A,7.84,2.56,3.689+i*.146,.082,.012,8,'y')
    take(16,'Carved choir stalls 1 3.81',(5.31,3.26,0),(7.168,4.379,3.174))
    take(17,'Side arcade -1',(-8.66,6.78,0),(-8.015,7.695,4.78))
    take(18,'Petitioner pew 15.13 7')
    for t in sides:
        stem(O,15.13+t*1.276,7.31,.885,.065,.234,.045)
        stem(A,15.13+t*1.276,7.31,1.115,.076,.177,.003,6)
    item(19)
    x,y=15.633,10.995
    for z,r,h,t,m in ((0,.522,.151,.443,'stone'),(.145,.397,.583,.262,T),(.724,.317,.107,.328,A)):
        stem(m,x,y,z,r,h,t,12)
    rosevase(x,y,.831)
    hit(x,y,.812,.812,1.148)
    take(20,'Court carpet -1 -7.86')
    box(U,-13.33,-7.86,.024,7.01,10.73,.006)
    # A raised portcullis leaves the three-metre entrance clear.
    item(22)
    y=-14.46
    for i in range(17):
        x=(i-8)*.231
        h=2.03-.288*abs(x)**1.7
        stem(I,x,y,2.872,.033,h,None,6)
        stem(B,x,y,2.707,.004,.176,.062,6)
        stem(A,x,y,2.968,.049,.085,.049,6)
    for z in (3.012,3.301,3.563):
        box(I,0,y,z,4.116,.077,.082)
        for i in range(9):knob((i-4)*.462,y-.043,z,.022)
    for t in sides:rod(B,(0,y,4.922),(t*2.019,y,3.681),.048)
    take(24,'Sanctuary and clerestory',(3.094,10.048,2.05),(4.703,10.158,7.896),where=lambda x,y,z,w,d,h,m:abs(x-4.47)>.004 or y>10.055)
    # Deep ruby inset glass, delimited by the original lead cames.
    mats=item(24)[2]
    for j,m in enumerate(mats):
        if m=='daypane':mats[j]='rubyglass'
        elif m=='white':mats[j]='fireglass'
        elif m==F:mats[j]='sunpane'
    take(25,'Privy council chamber',(11.419,14.245,.548),(14.538,14.437,6.846))
    take(26,'Outer curtain 1',(-2.804,-14.829,3.42),(2.809,-14.136,5.499))
    take(27,'Black and ivory pavement',(2.022,-5.666,0),(4.472,-3.369,.022))
    # Back each individual lozenge with a thin stone bed so the samples have thickness.
    vs,fs,ms=item(27)
    for f,m in zip(list(fs),list(ms)):
        if len(f)!=4:continue
        pts=[vs[k] for k in f]
        poly(m,[(x,y,.004) for x,y,z in pts]+pts,
             [(3,2,1,0),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])

{9:watch,10:gallery,11:lookout,12:throne_room}[level]()

