"""Upper guest bays for the Stag Inn, in the joinery's centimetres."""
from math import cos, pi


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
    C.block((x, 392, 406), (163, 134, 12), cloth, 4)
    C.block((x, 454, 412), (162, 19, 6), "Linen", 2)
    for v in (340, 350):
        C.block((x, v, 412), (155, 3, 1), "Vellum")
    for s in (-1, 1):
        C.block((x+s*36, 497, 411), (67, 46, 19), "Linen", 9, s*.06)
        C.block((x+s*81, 429, 393), (4, 122, 27), cloth, 1)
        C.block((x+s*84, 433, 594), (8, 226, 11), "Oak", 1)
        for y in (326, 540):
            u = x+s*84
            C.turn((u, y, 340), [(0,7),(13,7),(20,5),(63,5),(70,7),
                                   (77,4),(235,4),(241,7),(249,6),(260,6)], "Walnut", 8)
            for z in (415, 579):
                C.disc((u, y, z), 6, 3, "Brass", 8)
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
        prev_top = top
        hem.append(bottom)
    C.path(hem, 1.25, "Gold", 5)


def _rug(C, x, cloth):
    # Flush weave. All pieces share edges so the mobile depth buffer
    # never has to resolve overlapping bands or stacked decals.
    def rect(w, h):
        return [(x+u, 221+v, 340.65) for u, v in ((-w,-h),(w,-h),(w,h),(-w,h))]
    outer = rect(89, 76)
    for w, h, dye in ((84,71,cloth), (81,68,"Vellum"), (71,58,cloth), (69,56,"Vellum")):
        inner = rect(w, h)
        for i in range(4):
            C.part([outer[i-1], outer[i], inner[i], inner[i-1]], [(0,1,2,3)], dye)
        outer = inner
    diamond = [(x+u, 221+v, 340.65) for u,v in ((0,-56),(69,0),(0,56),(-69,0))]
    for i in range(4):
        C.part([diamond[i-1], outer[i], diamond[i]], [(0,1,2)], "Walnut")
    C.part(diamond, [(0,1,2,3)], cloth)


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
        _bed(C, x-side*18, cloth)
        # A bedside drawer, standing lamp and a book bound in the room colour.
        u = x+side*106
        C.block((u, 467, 374), (57, 51, 68), "Oak", 1)
        C.block((u, 467, 410), (62, 56, 6), "Walnut", 1)
        for h in (359, 390):
            C.block((u, 440, h), (47, 6, 25), "Planks", 1)
            C.rod((u, 437, h), (u, 432, h), 2.5, "Brass", 8)
        C.lantern((u, 476, 431))
        C.block((u, 451, 414), (25, 16, 2), "Vellum", 0, .12)
        C.block((u, 451, 416), (26, 17, 1), cloth, 0, .12)
