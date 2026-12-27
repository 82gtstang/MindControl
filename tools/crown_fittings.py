"""Stationary fittings for the Crown. Hall-local centimetres, Z up."""
from math import cos, sin, pi, tau
from mathutils import Matrix, Vector
from crown_joinery import block, disc, panel, part, rod, turn


def open_ring(origin, section, material, sides=16):
    """Revolve a closed wall section, leaving the bore completely open."""
    pts = [Vector(origin) + Vector((radius*cos(tau*i/sides), radius*sin(tau*i/sides), h))
           for h,radius in section for i in range(sides)]
    faces = []
    for j in range(len(section)):
        bottom, top = j*sides, (j+1)%len(section)*sides
        for i in range(sides):
            k = (i+1)%sides
            faces.append((bottom+i, bottom+k, top+k, top+i))
    part(pts, faces, material)


def crown_seal(x, y, z, facing, radius, enamel):
    """A gilt coronet on an enamel boss, matched between taps and theatre."""
    n = Vector((cos(facing), sin(facing), 0))
    u = Vector((-n.y, n.x, 0))
    center = Vector((x,y,z))
    size = n.to_track_quat('Z','Y').to_matrix()
    turn(center, [(-.35*radius, .84*radius), (-.17*radius, radius),
                  (0,radius),(.08*radius,.9*radius)], "Brass", 16, rot=size)
    turn(center, [(.07*radius,.82*radius),(.105*radius,.82*radius)], enamel, 16, rot=size)
    def face(points):
        panel([center+radius*(.12*n+a*u+Vector((0,0,b))) for a,b in points],"Gold")
    face([(-.4,-.39),(.4,-.39),(.4,-.29),(-.4,-.29)])
    face([(-.4,-.21),(.4,-.21),(.47,.02),(-.47,.02)])
    for a,b,c in ((-.47,-.18,-.58),(-.23,.23,0),(.18,.47,.58)):
        face([(a,0),(b,0),(c,.53 if c==0 else .33)])


def beer_tap(y, enamel):
    # The drip grate, handle pivot and spout lip are all measured relative
    # to the same service lane as the moving glass and lever in Unreal.
    tray = y-20
    block((505,tray,96.24),(19,22,.48),"Brass",.12)
    block((505,tray,96.52),(18,21,.22),"Iron")
    for i in range(-4,5):
        block((505,tray+i*2.24,96.805),(17,1.05,.39),"Silver",.10)
    for side in (-1,1):
        block((505+side*9,tray,96.68),(.85,22,.64),"Brass",.1)
        block((505,tray+side*10.5,96.68),(18,.85,.64),"Brass",.1)

    # Turned oak pump with an engraved brass foot, neck and crown finial.
    base = (507,y+13,96)
    turn(base,[(0,9.4),(.9,9.4),(1.8,8.2),(3.6,8.2),(5.5,6),
               (8,5),(9,6)],"Brass",16)
    turn(base,[(8.8,5.5),(16,4.5),(30,4.5),(34,5.5)],"Walnut",16)
    for h,r in ((2,8.3),(9,6.2),(14,5.2),(29,5.2),(34,6.1),(50,6.7)):
        disc((507,y+13,96+h),r,.95,"Gold",16)
    turn(base,[(34,5.8),(37,5.8),(40,7),(48,7),(51,6),(54,3.8),
               (55,4),(57,3),(59,1.3)],"Brass",16)
    crown_seal(500.3,y+13,139,pi,7,enamel)
    for i in range(8):
        a = i*tau/8
        disc((507+7*cos(a),y+13+7*sin(a),100.2),.67,.82,"Iron",6)

    # Horizontal valve body, pivot bearing and angled downspout. The tap
    # handle is animated at (507,y-6,143) and does not belong to the hall.
    turn((507,y+9,140),[(0,3.9),(6,3.9),(7,2.7),(19,2.7),(20,2.2)],
         "Brass",12,rot=Matrix.Rotation(pi/2,3,'X'))
    for d in (2,-2,-10):
        rod((507,y+d,140),(507,y+d-1.1,140),3.45,"Gold",12)
    disc((507,y-6,140),2.85,3,"Iron",12)
    disc((507,y-6,142.2),3.05,.8,"Gold",12)
    rod((507,y-10,140),(505,y-20,140),1.82,"Brass",10)
    # An annular lip with a recessed dark bore lets the stream exit at 135.
    open_ring((505,tray,135),[(0,1.72),(.65,1.72),(1.2,1.5),(3,1.5),
                              (4,2.15),(5.8,2.15),(6.7,1.56),(6.7,1),(0,1)],
              "Brass",12)
    disc((505,tray,136),1.04,.45,"Iron",12)


def prop_barrel(x, y):
    # Solid, bowed oak staves with fine dark seams and real interior faces.
    # The two canes sit directly on the recessed 23 cm deck in the barrel.
    origin = Vector((x,y,0))
    shape = [(0,20.45),(15,21.65),(33,22.1),(51,21.65),(65.35,20.45),
             (66,20.1),(66,19.25),(65.35,18.85),(0,18.85)]
    for i in range(16):
        a = i*tau/16
        points = [origin+Vector((r*cos(angle),r*sin(angle),h)) for h,r in shape
                  for angle in (a+.003,a+tau/16-.003)]
        faces = []
        for j in range(len(shape)):
            k,l = 2*j, 2*((j+1)%len(shape))
            faces.append((k,k+1,l+1,l))
        faces += [tuple(range(0,len(points),2)),tuple(reversed(range(1,len(points),2)))]
        part(points,faces,"Planks" if i in (1,5,9,12,15) else "Oak")
    open_ring(origin,[(0,19.15),(65,19.15),(65,18.8),(0,18.8)],"Walnut")
    disc((x,y,20),19.6,3,"Walnut",16)
    for h,r in ((3,21.45),(16,22.58),(50,22.58),(63,21.45)):
        open_ring(origin,[(h-2.05,r-.44),(h-1.54,r),(h+1.54,r),
                          (h+2.05,r-.44),(h+2.05,r-1.46),(h-2.05,r-1.46)],"Brass")
        for i in range(8):
            a = (2*i+.5)*tau/16
            normal = Vector((cos(a),sin(a),0))
            center = Vector((x,y,h))
            rod(center+normal*(r-.7),center+normal*(r+.07),.78,"Gold")
    for a in (pi/16,pi/16-pi/2,pi/16+pi/2,pi/16+pi):
        crown_seal(x+21.90*cos(a),y+21.90*sin(a),33,a,5.45,"Claret")
