# Executed in the medieval generator namespace after its shared helpers.
import math

def lathe(name, profile, material, center=(0,0,0), segments=48):
    verts=[(center[0]+r*math.cos(i*2*math.pi/segments),center[1]+r*math.sin(i*2*math.pi/segments),center[2]+z) for r,z in profile for i in range(segments)]
    faces=[(j*segments+i,j*segments+(i+1)%segments,(j+1)*segments+(i+1)%segments,(j+1)*segments+i) for j in range(len(profile)-1) for i in range(segments)]
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update()
    uv=mesh.uv_layers.new()
    for poly in mesh.polygons:
        for li in poly.loop_indices:
            idx=mesh.loops[li].vertex_index
            uv.data[li].uv=(idx%segments/segments,idx//segments/(len(profile)-1))
        poly.use_smooth=True
    obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj);obj.data.materials.append(material)
    return obj

linen=mat("Woven linen plaster",(.57,.45,.29))
red=mat("Weathered red leather cloth",(.28,.055,.035))
green=mat("Green leather cloth",(.075,.21,.13))
water=mat("Fountain water",(.035,.20,.23),.18)
bronze=mat("Aged bronze",(.21,.13,.065),.36,.7)

def barrel(x,y,z=0):
    lathe("Coopered oak barrel",[(0,0),(.33,0),(.38,.15),(.43,.43),(.38,.72),(.33,.85),(0,.85)],wood,(x,y,z),24)
    for h in (.12,.32,.62,.77):
        r=.38 if h in (.12,.77) else .425
        lathe("Iron hoop",[(r,h),(r+.018,h),(r+.018,h+.045),(r,h+.045)],iron,(x,y,z),24)

def table(x,y,z=0):
    box("Oak plank table",(x,y,z+.79),(1.7,.85,.12),wood)
    for dx in (-.68,.68):
        for dy in (-.31,.31): box("Table leg",(x+dx,y+dy,z+.38),(.13,.13,.76),wood)
    for dy in (-.74,.74):
        box("Bench",(x,y+dy,z+.43),(1.65,.34,.12),wood)
        for dx in (-.66,.66): box("Bench leg",(x+dx,y+dy,z+.20),(.13,.24,.40),wood)
    for dx in (-.46,.4):
        lathe("Pewter tankard",[(0,0),(.10,0),(.10,.17),(.08,.17),(.08,.03),(0,.03)],iron,(x+dx,y,z+.86),16)

def inn():
    reset()
    W,D,H=18,12,6.8
    # Shell with genuine entry and floor opening.
    for z,material in ((1.7,stone),(5.1,plaster)):
        for side in (-1,1): box("Side wall",(side*W/2,0,z),(.28,D,3.4),material)
        box("Rear wall",(0,D/2,z),(W,.28,3.4),material)
        for side in (-1,1): box("Front wall",(side*5.1,-D/2,z),(7.8,.28,3.4),material)
        if z>2: box("Upper front center",(0,-D/2,z),(2.4,.28,3.4),material)
        else: box("Entry lintel",(0,-D/2,2.95),(2.4,.30,.9),wood)
    box("Ground floor",(0,0,.08),(W,D,.16),wood)
    # Ascend toward the front hall, so the upper landing never faces a bedroom partition.
    box("Upper floor main",(-1.25,0,3.32),(15.5,D,.16),wood)
    box("Stair rear landing",(7.75,5.0,3.32),(2.5,2.0,.16),wood)
    box("Stair front landing",(7.75,-4.75,3.32),(2.5,2.5,.16),wood)
    count=22
    run=7.5
    for i in range(count):
        y=4.0-(i+.5)*run/count
        top=.16+(i+1)*3.24/count
        box("Stair solid tread",(7.75,y,top-.09),(1.92,run/count+.012,.18),wood,bevel=.003)
    beam("Stair handrail",(6.62,4.0,1.12),(6.62,-3.5,4.36),.065,wood)
    # Five private rooms along the back, each with a doorway facing the hall.
    left=-8.8; room=3.02
    for i in range(5):
        a=left+i*room;b=a+room;x=(a+b)/2
        box("Room partition",(a,3.35,5.0),(.13,5.1,3.2),plaster)
        for side in (-1,1): box("Room door jamb wall",(x+side*1.065,.8,5.0),(.85,.15,3.2),plaster)
        box("Room doorway lintel",(x,.8,6.30),(1.28,.16,.6),wood)
        box("Bed frame",(x+.45,3.9,3.65),(1.5,2.1,.40),wood)
        box("Mattress",(x+.45,3.9,3.94),(1.43,2.04,.19),linen)
        box("Quilt",(x+.45,3.65,4.06),(1.45,1.40,.10),red if i%2 else green)
        box("Pillow",(x+.45,4.57,4.10),(1.12,.44,.15),linen)
        box("Headboard",(x+.45,4.96,4.05),(1.55,.13,1.1),wood)
        box("Dresser",(x-.95,4.85,3.85),(.65,.75,.82),wood)
        for z in (3.64,3.91,4.12): box("Drawer pull",(x-.95,4.45,z),(.18,.04,.04),bronze)
        box("Woven rug",(x,2.05,3.42),(1.45,1.15,.025),red if i%2 else green)
        box("Lantern",(x-.95,4.83,4.42),(.15,.15,.22),glass)
    box("Final room partition",(left+5*room,3.35,5),(.13,5.1,3.2),plaster)
    for x in (-5.8,-1.8,2.2):
        for y in (-3,0): table(x,y)
    box("Bar front",(-4.8,4.2,.55),(6,.85,1.1),wood)
    box("Polished bar top",(-4.8,4.2,1.14),(6.2,1.05,.15),wood)
    for x in (-7,-5.8,-4.6,-3.4): barrel(x,5.35)
    box("Kitchen worktop",(2.5,4.8,.95),(3,1.1,.18),wood)
    for x in (4.5,6):
        box("Kitchen cabinet",(x,5,.52),(1.1,.85,1.04),wood)
    # Stone fireplace with recessed firebox.
    for x in (1.0,3.4): box("Hearth jamb",(x,5.55,1.25),(.65,.75,2.5),stone)
    box("Hearth lintel",(2.2,5.55,2.45),(3,.8,.45),stone)
    box("Hearth slab",(2.2,5,.12),(3,1.65,.24),stone)
    box("Chimney",(2.2,6.40,7.0),(1.4,1.0,7.5),stone)
    for x in (1.8,2.2,2.6): box("Hearth logs",(x,5.4,.35),(.23,.8,.22),wood)
    # Detailed facade and roof.
    for side in (-1,1):
        y=side*(D/2+.16)
        for x in range(-9,10,3):
            for z in (1.7,5.1):
                if abs(x)<1.3 and side==-1 and z<3: continue
                box("Timber post",(x,y,z),(.23,.24,3.35),wood)
        for z in (.3,3.4,6.7):
            if side==-1 and z==.3:
                for sign in (-1,1): box("Timber belt",(sign*5.15,y,z),(7.9,.24,.23),wood)
            else: box("Timber belt",(0,y,z),(18.3,.24,.23),wood)
        for i in range(6):
            x=-7.5+i*3
            box("Window frame",(x,y+side*.07,5.15),(1.55,.20,1.65),wood)
            box("Amber glazing",(x,y+side*.18,5.15),(1.30,.04,1.4),glass)
            for dx in (-.43,0,.43): box("Lead mullion",(x+dx,y+side*.22,5.15),(.045,.06,1.42),iron)
            for dz in (-.45,0,.45): box("Lead crossbar",(x,y+side*.22,5.15+dz),(1.32,.06,.045),iron)
            box("Stone sill",(x,y+side*.22,4.36),(1.7,.4,.13),stone)
        for row in range(10):
            for col in range(29):
                x=-8.8+col*.62+(row%2)*.25
                if side==-1 and abs(x)<1.3: continue
                box("Masonry course",(x,y,.16+row*.32),(.60,.15,.30),stone,bevel=.018)
        angle=math.atan2(4,6)
        box("Roof deck",(0,side*3,8.8),(18.8,7.5,.17),wood,(-side*angle,0,0))
        for row in range(19):
            yy=side*(row+.5)*.33
            for col in range(44):
                x=-9.25+col*.43+(row%2)*.12
                box("Clay roof tile",(x,yy,10.9-abs(yy)*4/6),(.45,.47,.065),random.choice(clay),(-side*angle,0,0),.008)
    for side in (-1,1):
        for row in range(12):
            box("Gable infill",(side*9,0,6.8+(row+.5)*4/12),(.28,12*(1-(row+1)/12)+.1,4/12),plaster)
        beam("Gable rafter",(side*9,-6,6.8),(side*9,0,10.8),.22,wood)
        beam("Gable rafter",(side*9,6,6.8),(side*9,0,10.8),.22,wood)
    # Lower tavern windows, heavy lintels and pronounced side framing.
    for side in (-1,1):
        y=side*6.25
        for x in (-6,-3,3,6):
            box("Tavern window casing",(x,y,1.85),(1.6,.22,1.45),wood)
            box("Tavern amber pane",(x,y+side*.14,1.85),(1.33,.04,1.17),glass)
            for dx in (-.43,0,.43): box("Window mullion",(x+dx,y+side*.18,1.85),(.06,.07,1.23),iron)
            for dz in (-.38,0,.38): box("Window bar",(x,y+side*.18,1.85+dz),(1.36,.07,.055),iron)
            box("Window lintel",(x,y,2.65),(1.8,.42,.23),stone)
            box("Window sill",(x,y,1.08),(1.8,.42,.16),stone)
        x=side*9.17
        for row in range(10):
            for col in range(19):
                yy=-5.75+col*.60+(row%2)*.22
                box("Side masonry",(x,yy,.16+row*.32),(.13,.58,.30),stone,bevel=.02)
        for yy in (-5.8,-2.9,0,2.9,5.8):
            box("Side timber post",(x,yy,5.1),(.24,.23,3.4),wood)
        for z in (3.4,6.7): box("Side timber sill",(x,0,z),(.24,12.2,.22),wood)
        for yy in (-4.35,1.45):
            beam("Diagonal brace",(x,yy-1.35,3.55),(x,yy+1.35,6.56),.16,wood)
        for yy in (-2.9,2.9):
            box("Side window frame",(x+side*.15,yy,5.1),(.16,1.55,1.65),wood)
            box("Side glazing",(x+side*.25,yy,5.1),(.04,1.3,1.4),glass)
            for off in (-.42,0,.42):
                box("Side mullion",(x+side*.28,yy+off,5.1),(.055,.055,1.42),iron)
                box("Side crossbar",(x+side*.28,yy,5.1+off),(.055,1.33,.055),iron)
    for xx in (-5.5,0,5.5):
        yy=-3.8;zz=8.65
        box("Dormer wall",(xx,yy-.38,zz+.3),(1.65,.15,1.55),plaster)
        box("Dormer frame",(xx,yy-.48,zz+.4),(1.12,.12,1.16),wood)
        box("Dormer glass",(xx,yy-.56,zz+.4),(.9,.035,.94),glass)
        box("Dormer mullion",(xx,yy-.60,zz+.4),(.055,.045,.97),iron)
        for side in (-1,1):
            box("Dormer cheek",(xx+side*.78,yy+.28,zz+.3),(.14,1.25,1.4),wood)
            box("Dormer roof",(xx+side*.45,yy+.1,zz+1.19),(1.12,1.65,.15),clay[2],(0,side*.48,0))
    for side in (-1,1):
        for row in range(9):
            box("Entry cut-stone jamb",(side*1.25,-6.33,.14+row*.28),(.27,.35,.26),stone)
    box("Entry stone lintel",(0,-6.32,2.73),(2.8,.37,.29),stone)
    box("Entry stone step",(0,-6.27,.09),(2.9,.9,.18),stone)
    box("Hanging sign board",(2.3,-6.65,2.5),(1.3,.12,.75),wood)
    beam("Sign bracket",(2.3,-6,3.2),(2.3,-7,3.2),.12,iron)
    export("Stag_Inn")

def fountain():
    reset()
    lathe("Carved basin",[(0,0),(3.7,0),(3.75,.18),(3.55,.36),(3.55,.7),(3.72,.77),(3.72,.88),(3.22,.88),(3.22,.67),(3.15,.22),(0,.22)],stone)
    for i in range(48):
        a=i*math.tau/48
        box("Carved rim block",(3.48*math.cos(a),3.48*math.sin(a),.80),(.42,.43,.18),stone,(0,0,a),.045)
    lathe("Lower water",[(3.17,.55),(0,.55)],water)
    lathe("Sculpted column",[(.95,.32),(.95,.45),(.63,.63),(.39,1.05),(.48,1.5),(.34,1.95),(.7,2.08),(.7,2.2)],stone)
    lathe("Upper scalloped bowl",[(0,2.10),(.75,2.1),(1.35,2.4),(1.43,2.56),(1.43,2.66),(1.22,2.66),(1.11,2.44),(0,2.35)],stone)
    lathe("Upper water",[(1.22,2.55),(0,2.55)],water)
    lathe("Finial",[(.43,2.5),(.29,2.78),(.42,3.03),(.26,3.26),(.10,3.5),(0,3.55)],bronze)
    export("Market_Fountain")

def stall(name, cloth):
    reset()
    for x in (-1.25,1.25):
        for y in (-.65,.65): box("Oak post",(x,y,1.45),(.14,.14,2.9),wood)
    for i in range(12):
        x=-1.32+i*.24
        box("Counter board",(x,0,.89),(.235,1.25,.12),wood)
        box("Front plank",(x,-.59,.44),(.235,.09,.88),wood)
        for side in (-1,1):
            box("Canvas canopy",(x,side*.43,2.85),(.25,.91,.055),cloth if i%2 else linen,(-side*.20,0,0),.01)
        box("Canvas valance",(x,-.9,2.65),(.24,.045,.24),cloth if i%2 else linen)
    for x in (-.88,0,.88):
        lathe("Woven basket",[(0,0),(.20,0),(.29,.18),(.29,.23),(.25,.23),(.23,.06),(0,.06)],linen,(x,0,.95),20)
        for i in range(9):
            a=i*2.4;r=.17*math.sqrt(i/9)
            sphere("Market produce",(x+r*math.cos(a),r*math.sin(a),1.15),(.13,.13,.13),red if i%2 else green)
    barrel(1.02,.8)
    export(name)

for name,fn in (("Stag_Inn",inn),("Market_Fountain",fountain),("Market_Stall_Red",lambda:stall("Market_Stall_Red",red)),("Market_Stall_Green",lambda:stall("Market_Stall_Green",green))):
    if (not os.environ.get("RAVENSHOLLOW_ASSET") or os.environ["RAVENSHOLLOW_ASSET"]==name) and not cached(name): fn()
if not os.environ.get("RAVENSHOLLOW_ASSET"): building("General_Store",12,9,6.8,3.6,stories=2,dormers=2)
if not os.environ.get("RAVENSHOLLOW_ASSET"): building("Guild_Hall",15,11,7.2,4.4,stories=2,dormers=3)
if not os.environ.get("RAVENSHOLLOW_ASSET"): building("Town_Temple",12,16,8,5,stories=1,dormers=0)
