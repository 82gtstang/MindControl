"""Upper guest bays for the Stag Inn, in the joinery's centimetres."""
from math import cos, sin, pi, tau


def _door(C, x, numeral, cloth):
    # The frames, number boards and plinths leave the same 156 cm opening
    # from floor to lintel, with no transverse threshold to catch a foot.
    for s in (-1, 1):
        C.block((x+s*119, 120, 466), (64, 10, 252), "Plaster")
        C.block((x+s*84, 120, 466), (12, 22, 252), "Oak", 1)
        C.block((x+s*84, 120, 354), (12, 28, 28), "Walnut")
        C.block((x+s*84, 120, 582), (12, 28, 10), "Planks", 1)
        C.block((x+s*120, 114, 383), (60, 5, 86), "Walnut")
        C.block((x+s*120, 111, 383), (43, 3, 59), "Planks")
        C.block((x+s*120, 111, 429), (60, 9, 7), "Oak", 1)
    C.block((x, 120, 637), (302, 10, 64), "Plaster")
    C.block((x, 120, 600), (201, 21, 16), "Walnut", 1)
    C.block((x, 120, 658), (302, 16, 13), "Oak")
    C.block((x, 112, 626), (69, 6, 46), "Oak", 2)
    C.block((x, 109, 626), (61, 2, 38), cloth)
    for s in (-1, 1):
        C.block((x+s*30, 107, 626), (2, 2, 39), "Brass")
        C.block((x, 107, 626+s*19), (61, 2, 2), "Brass")
    u = x - sum(19 if c == "V" else 10 for c in numeral) / 2
    for c in numeral:
        if c == "I":
            C.block((u+5, 107, 626), (3, 2, 24), "Gold")
            for h in (614, 638):
                C.block((u+5, 107, h), (8, 2, 2), "Gold")
            u += 10
        else:
            for s in (-1, 1):
                C.beam((u+9.5, 107, 614), (u+9.5+s*8, 107, 638), 3, 2, "Gold")
            u += 19


def _pillow(C, x, y, side):
    # Shell of two softly compressed domes meeting at the piped seam.
    def place(u,v,h):
        yaw = side*.086
        return (x+u*cos(yaw)-v*sin(yaw),y+u*sin(yaw)+v*cos(yaw),410+h+v*.108)
    rings = ((.1,-7),(.84,-5),(1.,0),(.84,6),(.57,9),(.11,10.5))
    points = []
    for r,h in rings:
        for k in range(16):
            a = tau*k/16
            u,v = cos(a),sin(a)
            points.append(place(34*r*u/((abs(u)+.002)**.52),23*r*v/((abs(v)+.002)**.52),h))
    faces = [(j*16+i,j*16+(i+1)%16,(j+1)*16+(i+1)%16,(j+1)*16+i)
             for j in range(5) for i in range(16)]
    faces += [tuple(reversed(range(16))),tuple(range(80,96))]
    C.part(points,faces,"Linen",smooth=True,axis=0)


def _bed(C, x, cloth):
    # Carved posts sit beyond the path across the room. Gold piping follows
    # the actual pleats in the short canopy, with the window visible below.
    C.block((x, 432, 372), (168, 216, 22), "Walnut", 2)
    C.block((x, 432, 391), (160, 211, 22), "Linen", 6)
    C.block((x, 432, 399), (158, 208, 9), "Vellum", 3)
    C.block((x, 540, 412), (164, 9, 78), "Oak", 2)
    C.block((x, 535, 425), (148, 3, 38), cloth)
    C.block((x, 540, 452), (166, 13, 7), "Planks", 1)
    C.block((x, 326, 382), (167, 9, 32), "Oak", 2)
    C.block((x, 321, 382), (147, 3, 18), "Planks")
    C.block((x, 392, 406), (163, 134, 11), cloth, 4)
    C.stag.flat(cloth,x,387,412,154,115)
    C.block((x, 454, 412), (162, 19, 6), "Linen", 2)
    for v in (450,457):
        C.block((x,v,415.1),(157,1.5,.6),cloth)
    # Raised mouldings flank a strip of woven gold on the footboard.
    C.stag.panel(cloth,[(x+u,319,382+h) for u,h in ((-71,-8),(71,-8),(71,8),(-71,8))],
                 crop=(0,0,1,.111))
    for z in (371,393):
        C.block((x,319,z),(149,5,4),"Walnut",.5)
    for y,z in ((531,441),(311,595)):
        C.block((x,y,z),(155,3,3),"Brass")
    for s in (-1,1):
        for h in (374,390):
            C.rod((x+s*75,322,h),(x+s*75,317,h),1.5,"Brass")
        for p in (-1,1):
            C.block((x+s*69+p*3,530,425),(3,4,26),"Brass")
    for s in (-1, 1):
        _pillow(C,x+s*36,497,s)
        C.block((x+s*81, 429, 393), (4, 122, 27), cloth, 1)
        C.block((x+s*84, 433, 594), (8, 226, 11), "Oak", 1)
        for y in (326, 540):
            u = x+s*84
            C.turn((u, y, 340), [(0,7),(13,7),(20,5),(63,5),(70,7),
                                   (77,4),(235,4),(241,7),(249,6),(260,6)], "Walnut", 8)
            for z in (415, 571):
                C.turn((u,y,z),[(0,5),(2,7),(5,6),(8,4)],"Brass",8)
                C.disc((u,y,z+10),5,1.2,"Gold",8)
            if y == 326:
                # Rising lozenges of warm inlay follow the turned shaft.
                for z in (434,466,498,530):
                    for sign in (-1,1):
                        C.beam((u,y-4,z),(u+sign*3.9,y-2,z+15),1.15,1.15,"Brass")
                        C.beam((u+sign*3.9,y-2,z+15),(u,y-4,z+30),1.15,1.15,"Brass")
            C.turn((u, y, 600), [(0,4),(7,6),(13,2)], "Brass", 8)
    C.block((x, 433, 599), (180, 227, 6), "Planks", 1)
    C.block((x, 326, 593), (180, 8, 10), "Walnut", 1)
    hem = []
    for i in range(25):
        u = x-90+i*7.5
        v = 316+2.5*cos(i*pi/2)
        h = 567+8*cos(i*pi/4)
        top, bottom = (u, v, 598), (u, v, h)
        if i:
            C.panel((prev_top, hem[-1], bottom, top), cloth)
            # Cut each panel from the same atlas border, following the folds.
            sample = (hem[-1],bottom,top,prev_top)
            C.stag.panel(cloth,[(a,b-.56,c) for a,b,c in sample],
                         crop=((i-1)/24,0,1/24,.17))
        prev_top = top
        hem.append(bottom)
    C.path(hem, 1.25, "Gold", 5)
    for u,v,h in hem[2::4]:
        C.turn((u,v,h-12),[(0,2.6),(6,1.2),(8,1.8),(12,.65)],"Brass",6)
    # Tie back the curtains along the two sides, clear of the sleeping area.
    for sign in (-1,1):
        pleats = []
        for i in range(9):
            t = i/8
            u = x+sign*(82+3*cos(.5*pi*i))
            line = [(u,526-83*t,590),(u,526-51*t,518),
                    (u,526-23*t,474),(u,526-42*t,406)]
            if i:
                for k in range(3):
                    C.panel((pleats[k],pleats[k+1],line[k+1],line[k]),cloth)
            pleats = line
        C.block((x+sign*82,514,474),(10,28,6),"Brass",1.)


def _rug(C, x, cloth):
    C.stag.flat(cloth,x,221,340.65,178,152)


def _wainscot(C,x,cloth):
    for side in (-1,1):
        u = x+side*143
        C.block((u,352,395),(4,440,104),"Walnut")
        for h,dye in ((439,"Brass"),(444,"Planks"),(352,"Oak")):
            C.block((u-side*2,352,h),(6,439,2 if dye=="Brass" else 6),dye)
        for y in range(175,572,88):
            C.block((u-side*2,y,396),(3,79,77),"Oak")
            C.block((u-side*3,y,396),(3,68,66),"Planks")
    # A tapestry opposite the reading lamp establishes the room colour.
    side = 1 if cloth in ("Sapphire","Emerald") else -1
    u = x+side*140
    C.rod((u,162,604),(u,294,604),2.6,"Brass")
    C.stag.panel(cloth,[(u,228-side*v,h) for v,h in
                         ((-57,467),(57,467),(57,603),(-57,603))])
    C.rod((u,170,467),(u,286,467),1.6,"Brass")


def guest_rooms(C):
    for i in range(6):
        x = -880 + 302*i
        C.block((x, 355, 504.5), (11, 460, 329), "Plaster")
        C.block((x, 120, 504.5), (16, 24, 329), "Walnut", 1)
        C.block((x, 359, 348), (15, 452, 16), "Oak")
        C.block((x, 359, 650), (21, 452, 20), "Walnut")
    shades = ("Emerald", "Claret", "Sapphire", "Velvet", "Emerald")
    for i, numeral in enumerate(("I", "II", "III", "IV", "V")):
        x = -729 + 302*i
        side = 1 if i % 2 else -1
        cloth = shades[i]
        _door(C, x, numeral, cloth)
        _rug(C, x, cloth)
        C.pointed_window(x, 580, 463, 0, 59, 85)
        _wainscot(C,x,cloth)
        _bed(C, x-side*18, cloth)
        # A bedside drawer, standing lamp and a book bound in the room colour.
        u = x+side*106
        C.block((u, 467, 374), (57, 51, 68), "Oak", 1)
        C.block((u, 467, 410), (62, 56, 6), "Walnut", 1)
        for h in (359, 390):
            C.block((u, 440, h), (47, 6, 25), "Planks", 1)
            C.block((u,437,h),(39,2,18),"Walnut",.5)
            C.block((u,436,h),(34,1.6,14),"Burr")
            C.rod((u,436,h),(u,431,h),2.8,"Brass",8)
            C.rod((u-6,431,h),(u+6,431,h),1.5,"Brass")
        C.lantern((u, 476, 431))
        C.block((u, 451, 414), (25, 16, 2), "Vellum", 0, .12)
        C.block((u, 451, 416), (26, 17, 1), cloth, 0, .12)
