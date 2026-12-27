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
red=mat("Vermilion canvas",(.74,.055,.024))
ochre=mat("Ochre canvas",(.95,.46,.024))
stripe=mat("Sailcloth",(.94,.835,.59))
green=mat("Malachite canvas",(.016,.336,.14))
water=mat("Fountain water",(.035,.20,.23),.18)
bronze=mat("Aged bronze",(.21,.13,.065),.36,.7)

def barrel(x,y,z=0):
    lathe("Coopered oak barrel",[(0,0),(.33,0),(.38,.15),(.43,.43),(.38,.72),(.33,.85),(0,.85)],wood,(x,y,z),24)
    for h in (.12,.32,.62,.77):
        r=.38 if h in (.12,.77) else .425
        lathe("Iron hoop",[(r,h),(r+.018,h),(r+.018,h+.045),(r,h+.045)],iron,(x,y,z),24)


# Share actual furniture, hardware, tableware and leaded glass with the Crown.
# Medieval building shells are in metres while the joinery is in centimetres.
# Mobile meshes use the town material path with a single grain UV channel.
C.mats.update(Oak=wood, Iron=iron, Fieldstone=stone, Leather=leather)
C.finish_materials()
C.two_sided_panels=True
C.mats["Leaf"]=mat("Basil green",(.053,.203,.026))
C.mats["Rose"]=mat("Briar petals",(.66,.018,.058))
C.mats["Lime"]=mat("Bud green",(.25,.43,.057))

def finish_joinery():
    C.lamps.clear()
    for (label,edge),data in C.groups.items():
        obj=C.build_mesh(label,edge,data)
        uv=obj.data.uv_layers
        uv.remove(uv["Candlelight"])
        uv[0].name="UVMap"
    C.groups.clear()

def begin_house(name):
    reset()
    # A resumed partial generation must be identical to a clean generation.
    C.rng.seed("Crown"+name)
    random.seed("Town"+name)
    C.section=name+" fittings"
    key,base={
        "H5_Cottage_OneStory":("Lichen",(.173,.193,.068)),
        "H5_Cottage_TwoStory":("Kiln",(.37,.090,.036)),
        "H5_Cottage":("Smoked",(.111,.070,.064)),
        "A2_Armory":("Gunmetal",(.063,.070,.097)),
        "Blacksmith_Shop":("Russet",(.258,.081,.034)),
        "Sorcerer_Shop":("Amethyst",(.120,.050,.133)),
        "General_Store":("Copper",(.328,.127,.054)),
        "Guild_Hall":("Midnight",(.049,.066,.123)),
        "Town_Temple":("Slate",(.100,.145,.188)),
        "Stag_Inn":("Damson",(.087,.044,.086))
    }[name]
    return [mat(key+" shingle "+str(i),tuple(v*t for v in base))
            for i,t in enumerate((.73,1.,1.28))]

def pitched_roof(w,d,h,rise,roof):
    # Stagger individual overlapping courses. A clipped lower lip catches
    # sunlight without bevel modifiers on thousands of loose roof objects.
    slope=rise/(d*.5)
    span=w+.84
    rows=math.ceil((d*.5+.27)/.37)
    cols=math.ceil(span/.49)
    dx=span/cols
    dy=(d*.5+.27)/rows
    for shade in roof:
        C.mats[shade.name]=shade
    for sign in (-1,1):
        box("Roof deck",(0,sign*d/4,h+rise/2),(w+.74,math.hypot(d/2,rise)+.48,.14),wood,(-sign*math.atan(slope),0,0))
        for row in range(rows):
            y0=row*dy-.055
            y1=(row+1)*dy
            for i in range(cols+row%2):
                x0=max(0,i-row%2*.5)*dx-span/2
                x1=min(cols,i+1-row%2*.5)*dx-span/2-.007
                high=h+rise+random.uniform(.109,.123)
                a,b=(x0,x1) if sign>0 else (x1,x0)
                vs=[(x*100,sign*y*100,(high-y*slope+z)*100)
                    for x in (a,b) for y,z in ((y0,0),(y1,.057),(y1,-.019))]
                C.part(vs,[(0,3,4,1),(1,4,5,2),(0,1,2),(3,5,4)],random.choice(roof).name)
        box("Eave fascia",(0,sign*(d/2+.24),h-.25*slope),(span,.11,.19),wood)
    box("Ridge cap",(0,0,h+rise+.19),(span+.12,.31,.24),roof[0],bevel=.05)
    for side in (-1,1):
        xx=side*(w/2+.32)
        C.turn((xx*100,0,(h+rise+.2)*100),[(0,11),(15,10),(19,6),(23,9),(36,1)],"Brass",8)

def planter(x,y,z):
    # Oak trough with bindings, overlapping herbs, petals and trailing leaves.
    x,y,z=x*100,y*100,z*100
    C.block((x,y,z-13),(147,35,25),"Walnut")
    C.block((x,y,z-3),(152,39,6),"Oak")
    for dx in (-53,53):
        C.block((x+dx,y,z-15),(5,37,27),"Brass")
    for i in range(12):
        xx=x-62+11.2*i
        yy=y+C.rng.uniform(-11,8)
        zz=z+C.rng.uniform(5,16)
        C.turn((xx,yy,z),[(-2,11),(5,14),(zz-z+4,4)],"Leaf" if i%3 else "Lime",6)
        C.turn((xx,yy-3,zz),[(0,4),(4,8),(8,3)],"Rose" if i%4 else "Vellum",6)
        if i%4==1:
            for dr in range(4):
                C.turn((xx+4*(-1)**dr,y-20,z-dr*10),[(-8,2),(0,8),(6,6)],"Leaf" if dr%2 else "Lime",5)

def timber_bays(w,d,z,story):
    for side in (-1,1):
        x=side*(w*50+18)
        for h in (z*100+24,(z+story)*100-15):
            C.block((x,0,h),(20,d*100,20),"Walnut")
        for bay in range(5):
            yy=d*(bay-2)*24.6
            C.block((x,yy,(z+story*.5)*100),(22,21,story*100-22),"Oak")
            if bay in (0,2,4):
                for direction in (-1,1):
                    if abs(bay+direction)>4 or bay+direction<0: continue
                    C.beam((x,yy,(z+story)*100-142),(x,yy+direction*106,(z+story)*100-17),14,14,"Oak")
        for yy in (-d*34,d*34):
            C.pointed_window(x+side*9,yy,z*100+99,side*math.pi/2)
        if z==0:
            C.pointed_window(side*(w*50-26),0,96,-side*math.pi/2)
        # Wrought pendants kept tight to the front wall and clear of stairs.
        C.rod((side*w*28,-d*50+16,(z+story)*100-19),
              (side*w*28,-d*50+45,(z+story)*100-41),3)
        C.lantern((side*w*28,-d*50+45,(z+story)*100-68))

def dining(x,y,felt="Planks",seats=2):
    x,y=100*x,100*y
    r=64 if seats==4 else 51
    C.table(x,y,r,93.43,felt,floor=16)
    for i in range(seats):
        a=math.tau*i/seats
        C.chair(x+(r+30)*math.sin(a),y-(r+30)*math.cos(a),a,16)
    for side in (-1,1):
        C.tankard(x+18*side,y+23*side,94)
        C.disc((x-3,y+24*side,94),11,1,"Vellum",16)
    C.bottle(x-24,y,94,"Emerald")
    C.hanging((x+18,y,94),17,3)

def inn_bar():
    # Framed wainscoting, sockets and transverse beams break up the taproom.
    for x in (-845,-525,-160,174,552):
        C.block((x,0,311),(21,1178,23),"Walnut")
        for side in (-1,1):
            C.block((x,side*571,171),(20,24,307),"Oak")
            C.beam((x,side*559,231),(x,side*465,311),15,17,"Oak")
    for side in (-1,1):
        C.block((side*877,0,61),(13,1160,91),"Walnut")
        C.block((side*868,0,109),(11,1160,9),"Planks")
        for j in range(17):
            C.block((side*869,-544+68*j,61),(9,5,92),"Oak")
        C.pointed_window(side*875,220,117,-side*math.pi/2)
    C.block((220,571,132),(211,16,211),"Mortar")
    for side in (-1,1):
        for j in range(7):
            C.block((220+120*side,517,39+j*30),(62,18,28),"Limestone" if j%3 else "Fieldstone",1.2,rubble=True)
        C.hanging((220+side*112,513,268),13,4)
    for j in range(7):
        C.block((91+j*43,510,246),(41,24,37),"Fieldstone",1.5,rubble=True)
    C.block((220,505,266),(319,43,7),"Oak",1.8)
    C.block((220,514,48),(155,6,7),"Iron")
    for j in range(9):
        C.rod((149+18*j,514,24),(149+18*j,514,63),2)
    for j in range(4):
        C.rod((159+j*11,526,31+j*4),(266+j*9,537,54-j*6),8,"Walnut",7)
    for z in (30,103):
        C.block((-480,373,z),(596,7,9),"Walnut")
    for i in range(7):
        C.block((-774+i*98,374,66),(11,9,87),"Walnut")
        if i<6:
            x=-725+i*98
            C.block((x,373,66),(74,8,54),"Planks",1.4)
            if i%2: C.hanging((x,421,122),21,4)
            else: C.tankard(x,401,122)
    for z in (120,168,216):
        C.block((-480,566,z),(572,42,6),"Walnut")
        C.block((-480,544,z),(572,3,2),"Brass")
        for i in range(12):
            x=-735+45*i
            if i%4==0: C.tankard(x,559,z+3)
            else: C.bottle(x,559,z+3,C.rng.choice(("Emerald","Honey","Claret","Sapphire")))
    for x in (-756,-480,-204):
        C.block((x,566,175),(9,38,134),"Planks")
    # Keep the kitchen open to the hearth.
    C.herald(220,551,309,0,49,40,"Claret",True)
    for i in range(10):
        x=165+i*12
        C.turn((x,532,47),[(0,14),(20,10),(C.rng.uniform(32,85),.9)],"Blaze" if i%3 else "Coal",6)
        C.turn((x+3,521,47),[(0,10),(12,8),(C.rng.uniform(21,46),.5)],"Heart",6)
    for x in (-850,595):
        for y in (-340,120,440):
            C.rod((x,y,324),(x,y,293),2.5)
            C.lantern((x,y,265))

def chapel(d,h,roof):
    # West-front lancets flank a rose window with concentric mouldings.
    for side in (-1,1):
        C.pointed_window(side*394,-839,337,0,91,258)
        for t in (-1,1):
            C.pointed_window(side*634,393*t,391,side*math.pi/2,97,211)
        for x in (171,567):
            C.block((side*x,-831,380),(41,56,760),"Fieldstone",2)
            for z in (54,304,707):
                C.block((side*x,-831,z),(55,68,21),"Limestone",1)
    rose=C.Matrix.Rotation(math.pi/2,3,'X')
    C.turn((0,-837,539),[(0,118),(13,118)],"Limestone",24,rot=rose)
    C.turn((0,-851,539),[(0,107),(3,107)],"Dusk",24,rot=rose)
    for j in range(12):
        angle=math.tau*j/12
        dx,dz=math.cos(angle),math.sin(angle)
        C.rod((0,-858,539),(dx*108,-858,539+dz*108),3,"Brass")
        C.turn((dx*77,-855,539+dz*77),[(0,16),(3,16)],"Honey" if j%2 else "Twilight",8,rot=rose)
    C.turn((0,-859,539),[(0,34),(2,34)],"Gold",12,rot=rose)
    # The aisle stays open right from the doorway to the altar.
    for side in (-1,1):
        x=307*side
        for y in (-397,-190,17,224):
            C.block((x,y,61),(294,54,9),"Planks",1.5)
            C.block((x,y-24,85),(290,8,52),"Walnut",1.)
            for dx in (-124,124):
                C.block((x+dx,y,37),(12,43,42),"Oak")
        for y in (-500,-180,180,500):
            C.pointed_window(side*569,y,344,-side*math.pi/2,83,258)
        C.herald(side*269,772,611,0,135,295,"Sapphire")
    C.block((0,571,65),(288,116,98),"Fieldstone",3)
    C.block((0,571,118),(311,132,10),"Walnut",1)
    for x in (-118,-86,86,118):
        C.hanging((x,564,123),29 if abs(x)==118 else 19,5)
    C.wheel(0,10,462,135,12,ceiling=780)
    C.beam((-580,10,780),(580,10,780),29,26,"Walnut")
    # Stepped four-faced steeple rising above the main roof.
    y=d*.27
    box("Belfry body",(0,y,h+3),(3.55,3.55,6.3),stone)
    for s in (-1,1):
        C.pointed_window(0,y*100+s*181,h*100+441,math.pi if s>0 else 0)
        C.pointed_window(s*181,y*100,h*100+441,s*math.pi/2)
        for t in (-1,1):
            box("Belfry buttress",(s*1.75,y+t*1.75,h+3),(.31,.31,6.4),stone)
    for z in (4.1,6.2):
        box("Belfry cornice",(0,y,h+z),(4,4,.3),stone)
    for row in range(9):
        bottom=(9-row)*24
        z=h*100+640+row*57
        C.turn((0,y*100,z),[(0,bottom*1.415),(57,(bottom-20)*1.415)],roof[row%3].name,4,
               rot=C.Matrix.Rotation(math.pi/4,3,'Z'))
    C.rod((0,y*100,h*100+1130),(0,y*100,h*100+1260),5,"Gold")
    C.rod((-32,y*100,h*100+1223),(32,y*100,h*100+1223),5,"Gold")

def inn():
    roof=begin_house("Stag_Inn")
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
        C.lantern((x*100-95,483,444))
    box("Final room partition",(left+5*room,3.35,5),(.13,5.1,3.2),plaster)
    for x in (-5.8,-2.35,2.85):
        for y in (-3,.2): dining(x,y,"Emerald" if y>0 else "Planks")
    inn_bar()
    box("Bar front",(-4.8,4.2,.55),(6,.85,1.1),wood)
    box("Polished bar top",(-4.8,4.2,1.14),(6.2,1.05,.15),wood)
    for x in (-7,-5.8,-4.6,-3.4): barrel(x,5.35)
    box("Kitchen worktop",(5.25,5,1.13),(2.85,1.04,.18),wood)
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
                C.block((100*x,100*y,16+row*32),(60,15,30),"Fieldstone",rubble=True)
    pitched_roof(W,D,H,4,roof)
    for x in (-7.5,-4.5,-1.5,1.5,4.5,7.5):
        planter(x,-6.47,4.28)
    for side in (-1,1):
        for yy in (-420,0,420):
            C.pointed_window(side*928,yy,83,side*math.pi/2)
        C.pointed_window(side*882,-165,108,-side*math.pi/2)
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
                C.block((100*x,100*yy,16+row*32),(13,58,30),"Fieldstone",rubble=True)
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
            box("Dormer roof",(xx+side*.45,yy+.1,zz+1.19),(1.12,1.65,.15),roof[1],(0,side*.48,0))
    for side in (-1,1):
        for row in range(9):
            box("Entry cut-stone jamb",(side*1.25,-6.33,.14+row*.28),(.27,.35,.26),stone)
    box("Entry stone lintel",(0,-6.32,2.73),(2.8,.37,.29),stone)
    box("Entry stone step",(0,-6.27,.09),(2.9,.9,.18),stone)
    # The separate runtime hanging shop sign replaces the old blank board and bracket.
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
    C.rng.seed(name)
    C.section=name+" fittings"
    C.mats.update(Stripe=stripe,Colour=cloth)
    for y in (-.65,.65):
        box("Awning rail",(0,y,2.615),(2.87,.09,.15),wood)
    for x in (-1.25,1.25):
        C.turn((100*x,0,289),[(0,6),(8,6),(11,9),(21,2)],"Brass",8)
        C.lantern((100*x,-78,227))
    for x in (-1.25,1.25):
        for y in (-.65,.65): box("Oak post",(x,y,1.325),(.14,.14,2.65),wood)
    for i in range(8):
        x=-1.26+i*.36
        box("Counter board",(x,0,.89),(.355,1.25,.12),wood)
        box("Front plank",(x,-.59,.44),(.355,.09,.88),wood)
        fabric=cloth if i%2 else stripe
        for side in (-1,1):
            box("Canvas canopy",(x,side*.50,2.8),(.36,1.05,.055),fabric,(-side*.305,0,0),.003)
            hem=[(-18,266),(-18,248),(-13,240),(0,236),(13,240),(18,248),(18,266)]
            C.panel([(100*x+dx,side*99,z) for dx,z in hem],"Colour" if i%2 else "Stripe")
    for z in (.17,.81):
        box("Counter brace",(0,-.661,z),(2.89,.075,.09),wood)
    for x in (-.88,0,.88):
        lathe("Woven basket",[(0,0),(.20,0),(.29,.18),(.29,.23),(.25,.23),(.23,.06),(0,.06)],linen,(x,0,.95),20)
        for i in range(9):
            a=i*2.4;r=.17*math.sqrt(i/9)
            C.turn(((x+r*math.cos(a))*100,r*math.sin(a)*100,111),[(0,4),(5,7),(10,6),(12,3)],"Rose" if i%2 else "Lime",7)
    barrel(1.02,.8)
    export(name)

for name,fn in (("Stag_Inn",inn),("Market_Fountain",fountain),("Market_Stall_Red",lambda:stall("Market_Stall_Red",red)),("Market_Stall_Green",lambda:stall("Market_Stall_Green",green)),("Market_Stall_Ochre",lambda:stall("Market_Stall_Ochre",ochre))):
    if (not os.environ.get("RAVENSHOLLOW_ASSET") or os.environ["RAVENSHOLLOW_ASSET"]==name) and not cached(name): fn()
if not os.environ.get("RAVENSHOLLOW_ASSET"): building("General_Store",12,9,6.8,3.6,stories=2,dormers=2)
if not os.environ.get("RAVENSHOLLOW_ASSET"): building("Guild_Hall",15,11,7.2,4.4,stories=2,dormers=3)
if not os.environ.get("RAVENSHOLLOW_ASSET"): building("Town_Temple",12,16,8,5,stories=1,dormers=0)
