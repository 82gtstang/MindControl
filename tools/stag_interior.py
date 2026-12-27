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
    stag(C,-79,565,202,0,1.09)
