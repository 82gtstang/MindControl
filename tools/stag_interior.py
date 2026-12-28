"""Stag Inn public rooms and guest stair. Dimensions in centimetres, +Y into the inn."""
import math

# 18 x 18 cm rise, 32 cm going. The stair opens onto both levels end-on.
# The inn uses the actual triangles for collision. Keep the well free of beams.
START, END, MID = 80, 656, -200
FLOOR, DECK = 16, 340
LOW, HIGH = -341, -59


def floorboards(C, left, right, near, far, h):
    """Stagger the joints over a continuous dark subfloor."""
    C.block(((left+right)/2, (near+far)/2, h-8.6),
            (right-left, far-near, 14.8), "Walnut")
    rows = math.ceil((far-near)/26.)
    width = (far-near)/rows
    for j in range(rows):
        x = left
        while x < right:
            length = min(right-x, (120,255,185,305)[j%4] if x==left else 315)
            if right-x-length < 56:
                length = right-x
            C.block((x+length/2, near+(j+.5)*width, h-.7),
                    (length-.32, width-.25, 1.4), "Planks")
            x += length


def carpet(C, x, y, w, d, z, shade="Emerald"):
    C.block((x,y,z+.44),(w,d,.96),shade)
    for off,weight in ((4,2.1),(9,.85)):
        for side in (-1,1):
            C.block((x+side*(w/2-off),y,z+1.),(weight,d-2*off,.22),"Vellum")
            C.block((x,y+side*(d/2-off),z+1.12),(w-2*off,weight,.14),"Vellum")
    if shade=="Claret":
        C.stag.flat(shade,x,y,z+1.4,w-26,d-26)
        return
    count = max(1, int((w-32)/53))
    for k in range(count):
        u=x+(k-(count-1)/2)*(w-32)/count
        C.block((u,y,z+1),(18,18,.26),"Vellum",yaw=math.pi/4)
        C.block((u,y,z+1.18),(13,13,.19),shade,yaw=math.pi/4)
        C.block((u,y,z+1.34),(4,4,.16),"Vellum",yaw=math.pi/4)


def stag(C,x,y,z,yaw=0,scale=1.):
    """A cut brass hart and two branched antlers on a green shield."""
    def p(u,v,h):
        return (x+scale*(u*math.cos(yaw)-v*math.sin(yaw)),
                y+scale*(u*math.sin(yaw)+v*math.cos(yaw)), z+h*scale)
    edge=[p(u,0,h) for u,h in ((-42,50),(42,50),(39,-18),(26,-38),(0,-55),
                                (-26,-38),(-39,-18))]
    C.panel(edge,"Emerald")
    C.path(edge+[edge[0]],2.15*scale,"Brass")
    def leaf(outline,depth=-3):
        C.panel([p(u,depth,h) for u,h in outline],"Gold")
    leaf([(-11,0),(0,5),(11,0),(7,-21),(4,-32),(0,-35),(-4,-32),(-7,-21)])
    for s in (-1,1):
        leaf([(8*s,-8),(20*s,-1),(25*s,6),(9*s,1)],-3.4)
        for line in (((5,2),(20,15),(28,28),(29,39)),
                     ((13,9),(9,20),(9,28)),((23,20),(19,31),(19,41)),
                     ((24,22),(33,26))):
            C.path([p(u*s,-4,h) for u,h in line],1.76*scale,"Gold")
        C.rod(p(6*s,-4,-10),p(6*s,-5,-10),1.3*scale,"Walnut",6)
    C.rod(p(0,-4,-30),p(0,-5,-30),3.1*scale,"Walnut",8)


def staircase(C):
    floorboards(C,-900,900,-600,600,FLOOR)
    floorboards(C,-900,START,-600,600,DECK)
    floorboards(C,START,END,-600,LOW,DECK)
    floorboards(C,START,END,HIGH,600,DECK)
    floorboards(C,END,900,-600,600,DECK)
    # Cross-grain stringers and a closed underside. No floor sliver across the top.
    for i in range(18):
        x=START+i*32
        h=FLOOR+18*(i+1)
        C.block((x+16,MID,(FLOOR+h)/2),(32,274,h-FLOOR),"Oak")
        C.block((x+15.7,MID,h-2),(32.6,275,4.4),"Planks",.46)
        C.block((x+16,MID,h+.58),(32,158,.82),"Emerald")
        C.block((x-.53,MID,h-8.7),(1,158,17.4),"Emerald")
        for s in (-1,1):
            C.block((x+16,MID+s*73,h+1.03),(32,2.6,.22),"Vellum")
            C.block((x-1.08,MID+s*73,h-8.6),(.25,2.6,17.4),"Vellum")
        C.rod((x-1,MID-85,h-16),(x-1,MID+85,h-16),1.17,"Brass")
    # Newels flank the path. Only the far end of the *upstairs* void is closed.
    def post(x,y,z,lamp=False):
        C.block((x,y,z+49),(13,13,100),"Walnut",.86)
        for dh,size,mat in ((7,17,"Oak"),(16,15,"Brass"),(86,15,"Brass"),(99,17,"Planks")):
            C.block((x,y,z+dh),(size,size,3.5),mat,.5)
        if lamp:
            C.lantern((x,y,z+119))
        else:
            C.turn((x,y,z+101),[(0,5),(4,4),(9,6.5),(15,4),(18,1)],"Brass",8)
    def railing(a,b,n):
        for dh,w,d,mat in ((10,6,6,"Walnut"),(92,7,8,"Walnut"),(96,2.2,6,"Brass")):
            C.beam((a[0],a[1],a[2]+dh),(b[0],b[1],b[2]+dh),w,d,mat,.48)
        for i in range(1,n):
            t=i/n
            x,y,z=[u+(v-u)*t for u,v in zip(a,b)]
            C.turn((x,y,z+9),[(0,2.9),(10,2.9),(17,1.9),(39,3.6),(46,2.2),(74,2.1),(84,3.3)],"Oak",6)
    for s in (-1,1):
        y=MID+130*s
        post(START+3,y,FLOOR+8,True)
        post(END-4,y,DECK,True)
        railing((START,y,FLOOR+10),(END,y,DECK+10),36)
        C.beam((START,y,FLOOR+2),(END,y,DECK+2),14,13,"Walnut",.8)
        # Separate continuous guarding on the upper gallery.
        yg=MID+s*148
        for x in (68,360,652):
            post(x,yg,DECK)
        railing((68,yg,DECK),(652,yg,DECK),32)
        C.block((368,yg,328),(600,15,21),"Walnut")
    railing((68,LOW,DECK),(68,HIGH,DECK),16)
    # Long sight line up the flight to the inn's crest.
    stag(C,875,MID,515,-math.pi/2,1.46)
    for y in (-420,20):
        C.pointed_window(876,y,429,-math.pi/2,62,106)
    for y in (-339,-61):
        C.block((873,y,506),(18,20,325),"Walnut")
        C.rod((869,y,568),(829,y,543),3)
        C.lantern((829,y,514))
    # Upper hall runner turns out onto a clear 2.2 m landing.
    carpet(C,-24,32,1612,113,DECK)
    carpet(C,763,-178,146,298,DECK)
    carpet(C,-8,MID,149,173,FLOOR)


def lounge(C):
    # A reading nook looking into the stairwell with two tables and a bookcase.
    C.block((0,0,675),(1780,1180,12),"Oak")
    for x in (-851,-560,-258,44,346,648,868):
        C.block((x,-236,658),(22,699,22),"Walnut")
        C.block((x,-575,501),(20,17,323),"Oak")
    for z in (360,636):
        C.block((0,-575,z),(1750,17,15),"Walnut")
    for x in (-708,-409,-108,195,496,760):
        C.pointed_window(x,-566,420,math.pi,66,109)
    for y in (-460,-188):
        C.pointed_window(-874,y,527,math.pi/2,49,74)
    for x in (-555,-245,104,407,707):
        C.rod((x,-12,663),(x,-12,609),2.3)
        C.lantern((x,-12,581))
    for x in (-638,-258):
        carpet(C,x,-270,321,304,DECK,"Claret")
        C.table(x,-270,58,416,"Emerald",floor=DECK)
        for i in range(3):
            a=(i+.5)*math.tau/3
            C.chair(x+96*math.sin(a),-270-96*math.cos(a),a,DECK)
        C.tankard(x-22,-296,417)
        C.hanging((x-27,-255,417),20,4.6)
        for i in range(2):
            C.block((x+12,-269,418+3*i),(32,23,3),"Leather" if i==0 else "Walnut",.7,-.28+.21*i)
            C.block((x+12,-269,418.4+3*i),(32.3,22.2,1.3),"Vellum",yaw=-.28+.21*i)
        C.rod((x,-270,667),(x,-270,610),2.1)
        C.lantern((x,-270,582))
    for y in (-460,-188):
        C.block((-860,y,427),(34,163,174),"Walnut")
        for r in range(4):
            z=360+36*r
            C.block((-841,y,z),(12,163,5),"Planks")
            for j in range(13):
                t=19+(r*7+j*5)%12
                u=y-71+j*11.7
                C.block((-838,u,z+2+t/2),(10,10,t),("Claret","Leather","Emerald","Sapphire")[(r+j*3)%4])
                C.block((-832.5,u,z+t-3),(1,10,1.5),"Brass")
        for i in (-1,1):
            C.block((-840,y+80*i,427),(15,6,175),"Oak")
        C.hanging((-855,y-42,514),24,4)
    stag(C,-875,-323,546,math.pi/2,.95)
    # Window seat at the far end of the landing, beyond the last doorway.
    C.pointed_window(760,578,414,0,72,115)
    for x in (666,855):
        C.block((x,568,503),(14,18,326),"Oak")
        C.rod((x,561,568),(x,524,547),2.4)
        C.lantern((x,524,517))
        C.block((x,523,371),(12,66,62),"Walnut",1.)
    C.block((760,523,359),(180,62,38),"Oak",1.)
    C.block((760,523,383),(174,61,11),"Velvet",4.)
    for x in (693,827):
        C.block((x,541,404),(36,22,32),"Emerald",5.)
    carpet(C,760,345,164,205,DECK,"Claret")


def ground_hall(C,dining):
    # Keep the center of the room open all the way from the outside door.
    for x in (-6.84,-3.25):
        for y in (-3.48,.44):
            carpet(C,x*100,y*100,299,317,FLOOR,"Claret")
            dining(x,y,"Emerald" if y>0 else "Planks",4)
    dining(5.88,1.81,"Emerald",4)
    carpet(C,588,181,302,308,FLOOR,"Claret")
    # Cabinetry beneath the tall end of the staircase.
    for j in range(3):
        x=458+70*j
        C.block((x,-60,76),(68,19,120),"Walnut",1.1)
        C.block((x,-49,80),(59,5,97),"Planks",1.2)
        C.block((x,-46,80),(47,3,81),"Oak",1.)
        C.rod((x-17,-44,99),(x-17,-38,99),3,"Brass")
    C.block((528,-59,140),(221,32,9),"Planks",1.8)
    for x in (457,597):
        C.hanging((x,-53,145),21,4)
    for x in (-686,-342,344,712):
        C.pointed_window(x,-577,94,math.pi,64,105)
    # Enclosed spaces below the upper gallery use short-chain lanterns.
    for x,y in ((-684,-348),(-325,-348),(-684,44),(-325,44),(588,181),(4,-382),(4,150)):
        C.rod((x,y,324),(x,y,292),2.3)
        C.lantern((x,y,263))
    # A hanging on the plaster between the hearth and the key cabinet.
    C.stag.panel("Emerald",[(-137,565,124),(-21,565,124),(-21,565,264),(-137,565,264)])
    for z in (124,264):
        C.rod((-145,565,z),(-13,565,z),2.25,"Brass")
    for x in (-132,-26):
        C.turn((x,565,109),[(0,3.6),(8,1.3),(10,2.4),(15,.9)],"Brass",6)


def reception(C):
    """Countertop and service bay. Leave the keeper clear at (-340,514)."""
    for z in (30,103):
        C.block((-480,373,z),(596,7,9),"Walnut")
        C.block((-480,369,z),(591,2,1.4),"Brass")
    for i in range(7):
        C.block((-774+i*98,374,66),(11,9,87),"Walnut")
        if i<6:
            x = -725+i*98
            C.block((x,373,66),(79,8,56),"Burr",1.4)
            for s in (-1,1):
                C.block((x,368,66+24*s),(72,2,3),"Oak")
                C.block((x+34*s,368,66),(3,2,50),"Oak")
                for sign in (-1,1):
                    C.beam((x,368,66+s*20),(x+sign*29,368,66),1.7,1.7,"Brass")
            C.block((x,367,66),(11,3,11),"Walnut",rot=C.Matrix.Rotation(.7854,3,'Y'))
            C.rod((x,367,66),(x,364,66),3.4,"Brass",8)
            if i<3:
                if i==1: C.hanging((x,421,122),21,4)
                else: C.tankard(x,401,122)
    # Drinks at the far end. Keep the innkeeper's head and shoulders clear.
    for z in (120,168,216):
        C.block((-599,566,z),(334,42,6),"Walnut")
        C.block((-599,544,z),(334,3,2),"Brass")
        for i in range(7):
            x = -735+45*i
            if i%4==0: C.tankard(x,559,z+3)
            else: C.bottle(x,559,z+3,C.rng.choice(("Emerald","Honey","Claret","Sapphire")))
    for x in (-756,-441):
        C.block((x,566,175),(9,38,134),"Planks")
    for x in (-443,-208):
        C.rod((x,317,319),(x,317,264),2)
        C.lantern((x,317,235))
        C.hanging((x,426,121.5),29,5)
    stag(C,-340,568,252,scale=.88)
    _keys(C)
    _register(C)


def _keys(C):
    # Five keys on turned pegs, large enough to read from the guest side.
    C.block((-233,572,182),(112,10,82),"Walnut",2.)
    C.block((-233,566,182),(97,5,68),"Burr")
    for z in (150,214):
        C.block((-233,562,z),(95,5,1.4),"Brass")
    for i in range(5):
        u = -269+18*i
        label = ("I","II","III","IV","V")[i]
        x = u-sum(8 if c=="V" else 4 for c in label)/2
        for c in label:
            if c=="V":
                for s in (-1,1):
                    C.beam((x+4,562,199),(x+4+s*3.5,562,209),1.3,1.3,"Gold")
                x += 8
            else:
                C.block((x+2,562,204),(1.3,1,10),"Gold")
                x += 4
        C.rod((u,565,193),(u,554,193),1.6,"Brass")
        C.rod((u,554,193),(u,552,193),2.65,"Walnut")
        C.path([(u+5*math.cos(j*math.pi/4),556,187+5*math.sin(j*math.pi/4))
                for j in range(9)],1.12,"Gold")
        C.rod((u,556,182),(u,556,164),1.1,"Gold")
        for h in (166,170):
            C.block((u+2,556,h),(6,2,2),"Gold")


def _register(C):
    # Two opened signatures with individually ruled pages and a silk marker.
    C.block((-340,414,122.1),(103,68,1.3),"Emerald")
    for s in (-1,1):
        C.block((-340,414+s*31,122.92),(96,1.1,.5),"Brass")
        C.block((-340+48*s,414,122.92),(1.1,62,.5),"Brass")
        u = -340+14*s
        C.block((u,414,123.7),(28,37,1.7),"Leather")
        C.block((u,414,126),(26,35,3),"Vellum",.7)
        C.block((u,426,127.64),(16,.87,.32),"Claret")
        for j in range(6):
            C.block((u,421-3.6*j,127.64),(19-j%3*2,.33,.32),"Walnut")
    C.block((-340,404,127.9),(1.6,34,.38),"Claret")
    # A feather in a squat inkwell beside the book.
    C.turn((-301,428,122.8),[(0,4),(2,5),(7,4),(8,2),(10,2)],"Sapphire",10)
    C.disc((-301,428,131),2.6,1.1,"Brass",10)
    C.rod((-301,428,132),(-288,428,161),.63,"Brass")
    C.panel([(-296,428,142),(-296,428,151),(-288,428,162),
             (-287,428,152),(-291,428,146)],"Vellum")
    # A polished brass service bell with a darker wooden plinth.
    C.turn((-408,397,121.5),[(0,10),(2,10),(4,8)],"Walnut",16)
    C.turn((-408,397,125.5),[(0,8),(1,9),(3,7),(7,6),(9,3),(9.5,1.)],"Brass",16)
    C.turn((-408,397,135),[(0,1),(2,1),(3,3),(4,3)],"Gold",10)
