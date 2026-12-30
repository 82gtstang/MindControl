"""Paired upper-palace switchbacks. Coordinates are metres from the lower floor.
The lower floor and the receiving floor's cutout are built by RavenCitadel.
"""
from math import atan2, ceil, cos, degrees, hypot, sin

rise_total = {13:154., 14:123.2, 15:123.2}[level]
flights = 12 if level == 13 else 10
rise = rise_total / flights
run, near, far = 30., 2.5, 32.5
mid = (near + far)*.5
length = hypot(run, rise)
steps = ceil(rise/.18)
depth = run/steps
riser = rise/steps


def straight_guard(x, y, top, width, depth):
    """Continuous collision behind the stone apron and gilded handrail."""
    block(x,y,top+.575,width,depth,1.15)
    box('stone',x,y,top+.413,width,depth,.826)
    for z,h,mat in ((.13,.15,'trim'),(.921,.198,'navy'),(1.083,.134,'gold')):
        box(mat,x,y,top+z,width+.018,depth+.018,h)


def flight(hand, i):
    direction = 1 if i%2 == 0 else -1
    x = hand*(22.2 if direction == 1 else 25.4)
    start = near if direction == 1 else far
    bottom = rise*i
    center = bottom+rise*.5
    angle = atan2(direction*rise,run)
    pitch = degrees(angle)
    # Offset the centre along the downward face normal. This puts both
    # ends of the sloping top exactly on the adjoining walking surfaces.
    block(x,mid+.06*sin(angle),center-.06*cos(angle),3.,length,.12,pitch)
    box('shade',x,mid+.14*sin(angle),center-.14*cos(angle),3.,length,.28,roll=pitch)
    for k in range(steps):
        y = start+direction*(k+.5)*depth
        z = bottom+(k+1)*riser
        box('tile' if k%2 else 'stone',x,y,z-riser*.5-.01,3.,depth,riser+.02)
        edge = start+direction*k*depth
        face('brass' if k%5 == 0 else 'trim',
             [(x+dx,edge+direction*dy,z+.001) for dx,dy in
              ((-1.5,0),(1.5,0),(1.5,.047),(-1.5,.047))])
    for sign in (-1,1):
        u=x+sign*1.433
        # Top and bottom of the guard are parallel to the walkable ramp.
        block(u,mid,center+.57,.134,length,1.16*cos(angle),pitch)
        for z,h,w,m in ((.19,.39,.132,'stone'),(.49,.086,.115,'brass'),
                        (.96,.19,.132,'navy'),(1.11,.102,.15,'gold')):
            box(m,u,mid,center+z,w,length,h*cos(angle),roll=pitch)
        for j in range(13):
            y=start+direction*run*j/12
            z=bottom+rise*j/12
            box('trim',u,y,z+.563,.137,.18,1.126)
            if j%3 == 0:
                box('brass',u,y,z+1.132,.167,.223,.154)
        for j in range(12):
            y=start+direction*run*(j+.5)/12
            z=bottom+rise*(j+.5)/12
            box('oak',u,y,z+.685,.089,.091,.639)


def turn(hand, i):
    # Slabs span both lanes including the 20 cm split between their rails.
    # The open fourth edge meets the ascending and returning flights.
    end = 1 if i%2 == 0 else -1
    y = (far if end == 1 else near) + end*1.60
    x = hand*23.80
    z = rise*(i+1)
    solid('stone',x,y,z-.185,6.2,3.2,.37)
    straight_guard(x,y+end*1.53,z,6.2,.14)
    for dx in (-3.03,3.03):
        straight_guard(x+dx,y,z,.14,3.2)
        u=x+dx
        v=y+end*1.51
        box('trim',u,v,z+.752,.237,.237,1.50)
        cyl('brass',u,v,z+1.606,.176,.269,6,.12)
        cyl('amber',u,v,z+1.899,.134,.341,6)
        cyl('gold',u,v,z+2.202,.183,.303,6,.012)
    # A blue and gold chevron points into the correct return lane.
    box('navy',x,y,z+.004,1.51,1.51,.008)
    for s in (-1,1):
        box('gold',x,y+s*.234,z+.014,.842,.107,.012,-s*hand*end*36.)


for side, name in ((-1,'West'),(1,'East')):
    for i in range(flights):
        group('Ascent | %s flight %02d'%(name,i+1))
        flight(side,i)
        if i+1 < flights:
            group('Ascent | %s landing %02d'%(name,i+1))
            turn(side,i)
    group('Ascent | %s upper opening'%name)
    # Leave y=2.5 completely open at the receiving floor, with no raised lip.
    for x in (23.75,27.05):
        straight_guard(side*x,mid,rise_total,.10,run)
    straight_guard(side*25.4,far+.05,rise_total,3.4,.10)
