"""Decorate fixed parts of moving assemblies, and keep the UE actor authoritative.
host() isolates their functional counterparts in the Blender cutaways only.
"""
if level==2:
    host(1,'Drawbridge hinge',where=lambda x,y,z,w,d,h,m:y<-12.33)
    item(1)
    for s in (-1,1):
        # Hinge bosses and chain fairleads bolted to the abutment. Never span the road.
        x=2.35*s
        box('iron',x,-12.256,.246,.348,.256,.168)
        for k in (-1,1):
            box('iron',x+.135*k,-12.256,.407,.067,.201,.36)
            cyl('brass',x+.135*k,-12.255,.592,.063,.06,8)
        rod('brass',(x-.213,-12.259,.436),(x+.213,-12.259,.436),.087,12)
        for j in range(8):
            a=j*pi/4
            rod('gold',(x-.082,-12.259+.113*cos(a),.436+.113*sin(a)),
                       (x+.082,-12.259+.113*cos(a),.436+.113*sin(a)),.049,6)
    host(19,'Ascent to floor 03')
    item(19)
    for k in (-1,1):
        x=-5.65+k*1.023
        for j in range(20):
            t=j/20
            cyl('brass',x,-4.7+8*t,.85+3.6*t,.054,.037,8)
        rod('brass',(x,-4.70,1.069),(x,3.3,4.669),.033,7)
elif level==6:
    host(2,'Movable bookcase and treasure',lo=(-4,-4.29,-1))
    item(2)
    # Carved uprights installed outside the moving panel's full travel.
    for s in (-1,1):
        x=-1+s*1.919
        for j in range(4):
            box('brass',x,-3.551,.12+j*.65,.17,.069,.099)
            box('oak',x,-3.562,.436+j*.65,.128,.078,.548)
            box('gold',x,-3.505,.434+j*.65,.079,.042,.079,0,45)
    box('oak',-1,-3.548,2.752,4.014,.088,.205)
    for j in range(15):
        box('gold',-1+.248*(j-7),-3.482,2.757,.11,.052,.112,0,45)
    host(3,'Ascent to floor 07')
    item(3)
    for s in (-1,1):
        y=4.60+s*1.022
        for j in range(20):
            t=j/20
            cyl('brass',-4.35+9.35*t,y,.872+3.6*t,.054,.046,7)
        rod('brass',(-4.35,y,1.066),(5.,y,4.666),.031,7)
elif level==8:
    host(11,'West | town bridge approach',where=lambda x,y,z,w,d,h,m:x < -20.50)
    item(11)
    for s in (-1,1):
        box('gold',-27.7,-3.+s*.764,.051,14.39,.046,.014)
        for i in range(5):
            x=-20.5-(i+.5)*14.4/5
            y=-3.+s*2.04
            box('brass',x,y,1.80,1.286,.607,.112)
            cyl('gold',x,y,2.036,.136,.351,6,.019)
    host(19,'Split return stair and turn landing')
    item(19)
    for i in range(24):
        x=10.35-(i+.5)*8.9/24
        z=(i+.36)*4.4/24
        for s in (-1,1):
            box('brass',x,-10.15+s*.87,z+.008,.339,.085,.012)
elif level==12:
    take(28,'Outer sentry stairs -1',hi=(0,-2.24,8))
    take(29,'Outer sentry stairs -1',lo=(-24,-2.239,0))
    # The upper end is a lookout, with pointed ribs open towards the aisle.
    for s in (-1,1):
        x=-21+1.30*s
        for y in (9.22,12.87):
            cyl('stone',x,y,5.583,.112,3.172,8)
            cyl('gold',x,y,7.233,.173,.155,8)
            cyl('brass',x,y,7.551,.181,.622,8,.008)
        for j in range(8):
            def rib(t):
                return (-21+s*1.30*(1-t*t),12.88,7.21+1.32*t)
            rod('trim',rib(j/8),rib((j+1)/8),.084,6)
    cyl('gold',-21,11.152,4.015,.925,.019,16)
    cyl('blue',-21,11.152,4.028,.874,.013,16)
    for j in range(8):box('gold',-21,11.152,4.039,.117,1.596,.008,j*22.5)
elif level==13:
    host(11,'Sun garden plate and approach bridges',(-175,-37,-3),(-143,-5,6))
    item(11)
    box('navy',-159.25,-21,.043,31.50,2.53,.021)
    for s in (-1,1):
        box('gold',-159.25,-21+1.21*s,.058,31.5,.087,.016)
        for j in range(13):
            box('gold',-173.9+2.44*j,-21,.063,.158,.672,.014,45*s)
    host(17,'Sun garden plate and approach bridges',(-269,-60,-.22),(-209,-50,25))
    item(17)
    for j in range(121):
        x=-210.-(j+.5)*58/121
        for s in (-1,1):
            box('brass',x,-55+4.06*s,.2*(j+1)+.008,.467,.177,.014)
