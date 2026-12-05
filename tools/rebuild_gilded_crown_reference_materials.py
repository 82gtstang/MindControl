"""Modeled Gilded Crown facade, based on the accepted entrance reference.
Actual geometry, not a generated concept image. Preview only; not an APK.
"""
import bpy, sys, math, random, json
from pathlib import Path
from mathutils import Vector
from math import sin, cos, pi
random.seed(42)
# Separate deterministic RNG for stone surface shape, so placements remain unchanged.
rock_rng=random.Random(415)
out=Path(sys.argv[sys.argv.index("--")+1]);out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine="CYCLES";scene.cycles.device="CPU";scene.cycles.samples=48;scene.cycles.use_denoising=True
scene.render.resolution_x=1920;scene.render.resolution_y=1200;scene.render.resolution_percentage=100
scene.world=bpy.data.worlds.new("Evening sky");scene.world.use_nodes=True
scene.world.node_tree.nodes["Background"].inputs[0].default_value=(.52,.62,.8,1)
scene.world.node_tree.nodes["Background"].inputs[1].default_value=.23
def material(name,color,rough=.7,metal=0,noise=None,emission=0):
    m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
    n=m.node_tree.nodes; l=m.node_tree.links;p=n.get("Principled BSDF")
    p.inputs["Base Color"].default_value=(*color,1);p.inputs["Roughness"].default_value=rough;p.inputs["Metallic"].default_value=metal
    if emission:
        p.inputs["Emission Color"].default_value=(*color,1);p.inputs["Emission Strength"].default_value=emission
    if noise:
        scale,strength,dist=noise
        tex=n.new("ShaderNodeTexNoise");tex.inputs["Scale"].default_value=scale;tex.inputs["Detail"].default_value=4
        coords=n.new("ShaderNodeTexCoord");mapping=n.new("ShaderNodeVectorMath");mapping.operation="MULTIPLY"
        mapping.inputs[1].default_value=(.16,6,6) if "wood" in name.lower() else (1,1,1)
        l.new(coords.outputs["Object"],mapping.inputs[0]);l.new(mapping.outputs[0],tex.inputs["Vector"])
        ramp=n.new("ShaderNodeValToRGB");ramp.color_ramp.elements[0].position=.17;ramp.color_ramp.elements[0].color=(*(v*.42 for v in color),1);ramp.color_ramp.elements[1].position=.83;ramp.color_ramp.elements[1].color=(*(min(v*1.45,1) for v in color),1)
        l.new(tex.outputs["Fac"],ramp.inputs[0]);l.new(ramp.outputs["Color"],p.inputs["Base Color"])
        b=n.new("ShaderNodeBump");b.inputs["Strength"].default_value=strength;b.inputs["Distance"].default_value=dist;l.new(tex.outputs["Fac"],b.inputs["Height"]);l.new(b.outputs["Normal"],p.inputs["Normal"])
    return m
# Dark weathered gray-brown stone: reference crop RGB approximately (78,69,68)
# under its original lighting; use a neutral-warm linear palette, not baked shadows.
stones=[material("Weathered limestone "+str(i),c,.91,noise=(5,.65,.036)) for i,c in enumerate([(.100,.088,.077),(.145,.128,.113),(.195,.175,.155),(.085,.084,.081),(.136,.134,.125),(.173,.153,.133)])]
def detailed_stone(m):
    n=m.node_tree.nodes;l=m.node_tree.links;p=n.get("Principled BSDF")
    coords=n.new("ShaderNodeTexCoord")
    def noise(scale,detail,rough):
        o=n.new("ShaderNodeTexNoise");o.inputs["Scale"].default_value=scale;o.inputs["Detail"].default_value=detail;o.inputs["Roughness"].default_value=rough;l.new(coords.outputs["Object"],o.inputs["Vector"]);return o
    broad=noise(3.7,4,.74);grain=noise(33,5,.8);micro=noise(155,3,.75)
    cell=n.new("ShaderNodeTexVoronoi");cell.feature="DISTANCE_TO_EDGE";cell.inputs["Scale"].default_value=8.5;l.new(coords.outputs["Object"],cell.inputs["Vector"])
    grainmix=n.new("ShaderNodeMixRGB");grainmix.blend_type="MULTIPLY";grainmix.inputs[0].default_value=.38;l.new(broad.outputs["Fac"],grainmix.inputs[1]);l.new(grain.outputs["Fac"],grainmix.inputs[2])
    base=tuple(m.diffuse_color[:3]);r=n.new("ShaderNodeValToRGB")
    r.color_ramp.elements[0].position=.12;r.color_ramp.elements[0].color=(*(v*.25 for v in base),1)
    r.color_ramp.elements[1].position=.83;r.color_ramp.elements[1].color=(*(v*1.45 for v in base),1)
    mid=r.color_ramp.elements.new(.44);mid.color=(*(v*.72 for v in base),1)
    l.new(grainmix.outputs[0],r.inputs[0]);l.new(r.outputs[0],p.inputs["Base Color"])
    height=n.new("ShaderNodeMixRGB");height.blend_type="MULTIPLY";height.inputs[0].default_value=.58;l.new(grain.outputs["Fac"],height.inputs[1]);l.new(cell.outputs["Distance"],height.inputs[2])
    coarse=n.new("ShaderNodeBump");coarse.inputs["Strength"].default_value=.72;coarse.inputs["Distance"].default_value=.035;l.new(height.outputs[0],coarse.inputs["Height"])
    fine=n.new("ShaderNodeBump");fine.inputs["Strength"].default_value=.48;fine.inputs["Distance"].default_value=.009;l.new(micro.outputs["Fac"],fine.inputs["Height"]);l.new(coarse.outputs["Normal"],fine.inputs["Normal"]);l.new(fine.outputs["Normal"],p.inputs["Normal"])
    rough=n.new("ShaderNodeMapRange");rough.inputs["To Min"].default_value=.72;rough.inputs["To Max"].default_value=.97;l.new(grain.outputs["Fac"],rough.inputs["Value"]);l.new(rough.outputs["Result"],p.inputs["Roughness"])
for m in stones:detailed_stone(m)
mortar=material("Recessed dark weathered mortar",(.042,.038,.032),.98,noise=(46,.65,.025))
wood=[material("Aged dark oak wood "+str(i),c,.7,noise=(12,.58,.028)) for i,c in enumerate([(.080,.032,.013),(.135,.056,.022),(.049,.019,.009),(.19,.085,.031)])]
for m in wood:
    n=m.node_tree.nodes;l=m.node_tree.links;p=n.get("Principled BSDF")
    tc=n.new("ShaderNodeTexCoord")
    grain=n.new("ShaderNodeVectorMath");grain.operation="MULTIPLY";grain.inputs[1].default_value=(.35,5,24);l.new(tc.outputs["Object"],grain.inputs[0])
    tex=n.new("ShaderNodeTexNoise");tex.inputs["Scale"].default_value=9;tex.inputs["Detail"].default_value=5;tex.inputs["Roughness"].default_value=.77;l.new(grain.outputs[0],tex.inputs["Vector"])
    r=n.new("ShaderNodeValToRGB");c=tuple(m.diffuse_color[:3]);r.color_ramp.elements[0].position=.22;r.color_ramp.elements[0].color=(*(v*.24 for v in c),1);r.color_ramp.elements[1].position=.78;r.color_ramp.elements[1].color=(*(v*1.6 for v in c),1);l.new(tex.outputs["Fac"],r.inputs[0]);l.new(r.outputs[0],p.inputs["Base Color"])
    b=n.new("ShaderNodeBump");b.inputs["Strength"].default_value=.55;b.inputs["Distance"].default_value=.018;l.new(tex.outputs["Fac"],b.inputs["Height"]);l.new(b.outputs["Normal"],p.inputs["Normal"])
iron=material("Black forged iron",(.06,.045,.035),.37,.8,noise=(18,.2,.018))
gold=material("Tarnished antique brass",(.47,.225,.042),.33,.83,noise=(37,.21,.008))
goldtext=material("Burnished raised gilding",(.78,.47,.105),.29,.77,noise=(54,.12,.004))
amber=material("Warm window glass",(.85,.31,.035),.28,.05,noise=(7,.15,.01),emission=.8)
flame=material("Lantern flame", (1,.36,.055),.35,emission=5)
red=material("Deep plum burgundy woven fabric",(.105,.011,.035),.9,noise=(110,.48,.007))
green=[material("Ivy leaf "+str(i),c,.6) for i,c in enumerate([(.035,.16,.034),(.085,.24,.045),(.16,.33,.055),(.25,.36,.075)])]
flowers=[material("Flower "+str(i),c,.7) for i,c in enumerate([(.57,.12,.65),(.8,.29,.64),(.94,.79,.82),(.85,.84,.48)])]
ground=material("Grass and earth",(.12,.19,.056),.96,noise=(21,.5,.05))
def bevel(o,w):
    if w>0:
        b=o.modifiers.new("Soft worn edges","BEVEL");b.width=w;b.segments=2
        n=o.modifiers.new("Weighted corner normals","WEIGHTED_NORMAL")
def cube(name,loc,dim,mat,b=.025,rot=0):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc)
    o=bpy.context.object;o.name=name;o.dimensions=dim
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.rotation_euler.z=rot;o.data.materials.append(mat)
    # Sculpt each block into a weather-worn, non-identical shape. Keep real scale.
    if name in ("Individual weathered stone","Weathered cobblestone","Door stone jamb","Window jamb stone","Deep stone window sill","Entrance threshold"):
        dims=Vector(dim)
        for v in o.data.vertices:
            v.co.x += rock_rng.uniform(-.045,.045)*dims.x
            v.co.y += rock_rng.uniform(-.09,.09)*dims.y
            v.co.z += rock_rng.uniform(-.075,.075)*dims.z
        bevel(o,min(b*1.15,.05))
        sub=o.modifiers.new("Stone surface tessellation","SUBSURF");sub.subdivision_type="SIMPLE";sub.levels=3;sub.render_levels=3
        tex=bpy.data.textures.new("Natural chipped rock "+name,type="CLOUDS");tex.noise_scale=.083;tex.noise_depth=2
        dis=o.modifiers.new("Actual eroded stone relief","DISPLACE");dis.texture=tex;dis.texture_coords="LOCAL";dis.strength=min(.036,min(dim)*.20);dis.mid_level=.5
    else:bevel(o,b)
    return o
def poly(name,points,y0,y1,mat,b=.01):
    # X/Z polygon extruded in Y
    v=[(x,y,z) for y in (y0,y1) for x,z in points];n=len(points)
    faces=[tuple(range(n-1,-1,-1)),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    me=bpy.data.meshes.new(name);me.from_pydata(v,[],faces);me.update()
    o=bpy.data.objects.new(name,me);scene.collection.objects.link(o);o.data.materials.append(mat);bevel(o,b);return o
def tube(name,pts,r,mat,closed=False):
    cv=bpy.data.curves.new(name,"CURVE");cv.dimensions="3D";cv.resolution_u=1;cv.bevel_depth=r;cv.bevel_resolution=2
    sp=cv.splines.new("POLY");sp.points.add(len(pts)-1)
    for p,co in zip(sp.points,pts):p.co=(*co,1)
    sp.use_cyclic_u=closed
    o=bpy.data.objects.new(name,cv);scene.collection.objects.link(o);o.data.materials.append(mat);return o
def rod(name,a,b,r,mat,n=12):
    a=Vector(a);b=Vector(b);d=b-a
    bpy.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=d.length,location=(a+b)/2)
    o=bpy.context.object;o.name=name;o.rotation_euler=d.to_track_quat("Z","Y").to_euler();o.data.materials.append(mat);return o
def sphere(name,pos,scale,mat,n=12):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=n,ring_count=6,location=pos)
    o=bpy.context.object;o.name=name;o.scale=scale;o.data.materials.append(mat)
    for p in o.data.polygons:p.use_smooth=True
    return o
def point(name,loc,power,color,r=.2):
    d=bpy.data.lights.new(name,"POINT");d.energy=power;d.color=color;d.shadow_soft_size=r
    o=bpy.data.objects.new(name,d);scene.collection.objects.link(o);o.location=loc
def aim(o,target):o.rotation_euler=(Vector(target)-o.location).to_track_quat("-Z","Y").to_euler()
# Front wall has genuinely open doorway; windows have recessed arched stone surrounds.
W=12;H=5.5;depth=5
for name,x,w in [("Left structural wall",-3.65,4.7),("Right structural wall",3.65,4.7)]:
    cube(name,(x,.34,2.75),(w,.62,H),mortar,.025)
cube("Door lintel structural wall",(0,.34,4.23),(2.6,.62,2.54),mortar)
for side in [-1,1]:
    cube("Side wall",(side*5.85,2.8,2.75),(.38,5.1,H),stones[1])
cube("Rear interior wall",(0,5.3,2.75),(12,.35,H),stones[2])
cube("Interior oak floor",(0,2.8,.015),(11.65,5.2,.12),wood[1])
cube("Roof overhang",(0,2.7,5.63),(12.5,6.0,.32),wood[2],.055)
row_edges=[.025]
while row_edges[-1]<5.39:row_edges.append(min(5.44,row_edges[-1]+rock_rng.uniform(.29,.47)))
for row in range(len(row_edges)-1):
    h=row_edges[row+1]-row_edges[row];z=(row_edges[row+1]+row_edges[row])/2
    if h<.12:continue
    x=-5.98
    while x<5.98:
        width=min(random.uniform(.36,.94),5.98-x);mid=x+width/2
        if width>.08 and not (abs(mid)<1.34+width/2 and z<3.05):
            if not (min(abs(mid-4.05),abs(mid+4.05))<.98+width/2 and 1.0<z<3.70):
                o=cube("Individual weathered stone",(mid,-.015+random.uniform(-.025,.02),z+random.uniform(-.012,.012)),(max(.045,width-.017),random.uniform(.25,.32),h-.022),random.choice(stones),.037)
                o.rotation_euler.y=random.uniform(-.027,.027)
        x+=width
# Continuous eave, stone threshold, and visible masonry approach.
cube("Dark oak eave",(0,-.23,5.4),(12.4,.48,.24),wood[2],.03)
cube("Ground",(0,0,-.20),(40,40,.22),ground,.02)
for row in range(5):
    x=-5.5
    while x<5.5:
        w=min(random.uniform(.42,.88),5.5-x)
        cube("Weathered cobblestone",(x+w/2,-.46-row*.57,-.025+random.uniform(-.015,.02)),(max(.03,w-.03),.535,.18),random.choice(stones),.04)
        x+=w
cube("Entrance threshold",(0,-.33,.07),(2.85,.8,.19),stones[2],.04)
for side in (-1,1):
    for i in range(7):
        cube("Door stone jamb",(side*1.44,-.19,.25+i*.42),(.32,.34,.39),stones[(i+2)%len(stones)],.04)
    cube("Oak door jamb",(side*1.29,-.12,1.53),(.15,.38,3.0),wood[2],.018)
cube("Oak lintel",(0,-.12,3.03),(2.72,.38,.19),wood[2])
# Two open door leaves are grouped under hinge empties, free central walkway.
for side in (-1,1):
    h=bpy.data.objects.new("Door hinge "+str(side),None);scene.collection.objects.link(h);h.location=(side*1.20,.12,.12);h.rotation_euler.z=-side*math.radians(78)
    parts=[]
    for i in range(6):
        p=cube("Solid oak door plank",(-side*(i+.5)*.19,0,1.39),(.183,.105,2.76),wood[i%4],.012);parts.append(p)
    for z in (.28,1.38,2.52):
        parts.append(cube("Door cross brace",(-side*.57,.075,z),(1.14,.12,.15),wood[2]))
    for z in (.45,2.25):parts.append(cube("Hand forged hinge",(-side*.18,-.075,z),(.36,.06,.095),iron,.012))
    parts.append(sphere("Brass door handle",(-side*.95,-.11,1.35),(.07,.07,.07),gold))
    for p in parts:p.parent=h
# Deep warm interior with beams, bench and tables, not a sky-colored opening.
for x in (-3,3):
    cube("Interior support post",(x,2,2.45),(.25,.25,4.8),wood[2])
for y in (1.3,3.4,5.0):
    cube("Interior ceiling joist",(0,y,4.65),(11.4,.28,.3),wood[2])
for x,y in [(-2.1,2.3),(2.0,2.8),(0,4.2)]:
    cube("Tavern oak table top",(x,y,1.03),(1.45,.85,.13),wood[1])
    for dx in (-.58,.58):
        for dy in (-.31,.31):cube("Table leg",(x+dx,y+dy,.53),(.12,.12,.98),wood[2])
    cube("Tavern bench",(x,y+.75,.48),(1.5,.32,.12),wood[0])
    for dx in (-.55,.55):cube("Bench leg",(x+dx,y+.75,.23),(.12,.15,.44),wood[2])
    point("Interior candle glow",(x,y,1.25),35,(1,.45,.12),.22)
point("Warm entrance interior",(0,2.4,2.9),330,(1,.49,.17),1)
point("Warm back room",(0,4.7,3),280,(1,.36,.1),1)
# Arched windows with individually modeled stone voussoirs and diamond lattice.
for x in (-4.05,4.05):
    z0=1.10;spring=2.85;r=.78
    outline=[(x-r,z0),(x+r,z0),(x+r,spring)]+[(x+r*cos(i*pi/32),spring+r*sin(i*pi/32)) for i in range(1,33)]
    poly("Amber arched glass",outline,-.16,-.08,amber,.015)
    tube("Oak arched window frame",[(a,-.23,b) for a,b in outline],.067,wood[2],True)
    for side in (-1,1):
        for i in range(5):cube("Window jamb stone",(x+side*(r+.15),-.20,z0+.17+i*.34),(.28,.35,.31),random.choice(stones),.025)
    for i in range(13):
        a=i*pi/13+.022;b=(i+1)*pi/13-.022
        pts=[(x+rr*cos(t),spring+rr*sin(t)) for rr,t in [(r+.06,a),(r+.35,a),(r+.35,b),(r+.06,b)]]
        poly("Arch keystone",pts,-.38,-.07,random.choice(stones),.023)
    cube("Deep stone window sill",(x,-.26,z0-.10),(2.1,.56,.18),stones[2],.035)
    def inside(xx,zz):
        return abs(xx)<=r-.055 and z0+.055<=zz<=spring+math.sqrt(max(0,(r-.055)**2-xx*xx))
    for direction in (-1,1):
        for b in [z0-.9+i*.33 for i in range(14)]:
            valid=[(x+xx,-.267,b+direction*xx) for xx in [-r+i*2*r/250 for i in range(251)] if inside(xx,b+direction*xx)]
            if len(valid)>3:tube("Diamond iron glazing bar",[valid[0],valid[-1]],.018,iron)
    rod("Central window mullion",(x,-.275,z0),(x,-.275,spring+r),.032,iron)
    rod("Window cross rail",(x-r,-.275,2.1),(x+r,-.275,2.1),.031,iron)
# Ornate sign: solid oak sculpted plaque, gold trim and sharp raised text both sides.
z=4.35;w=2.28
outline=[(-w+.15,-.44),(-w+.15,-.30),(-w,-.19),(-w,.21),(-w+.15,.30),(-w+.18,.47),(-.76,.47),(-.60,.64),(0,.77),(.60,.64),(.76,.47),(w-.18,.47),(w-.15,.30),(w,.21),(w,-.19),(w-.15,-.30),(w-.15,-.44),(.72,-.44),(0,-.59),(-.72,-.44)]
poly("Carved oak signboard",[(x,z+zz) for x,zz in outline],-.79,-.49,wood[0],.045)
for y,side in [(-.84,1),(-.44,-1)]:
    for inset,radius in [(1,.042),(.94,.017)]:
        tube("Gilt sculpted border",[(x*inset,y,z+zz*inset) for x,zz in outline],radius,gold,True)
    def text_obj(body,zz,size):
        cv=bpy.data.curves.new("Raised pub lettering","FONT");cv.body=body;cv.align_x="CENTER";cv.align_y="CENTER";cv.size=size;cv.extrude=.011;cv.bevel_depth=.004;cv.space_character=1.02
        fontpath=Path(r"C:\Windows\Fonts\timesbd.ttf")
        if fontpath.exists():cv.font=bpy.data.fonts.load(str(fontpath))
        o=bpy.data.objects.new("Readable raised letters "+str(side),cv);scene.collection.objects.link(o);o.location=(0,y,z+zz);o.rotation_euler=(pi/2,0,0 if side==1 else pi);o.data.materials.append(goldtext)
        bpy.context.view_layer.update()
        if o.dimensions.x>4.05:o.scale*=4.05/o.dimensions.x
    text_obj("The Gilded Crown Pub",-.035,.39)
    # Crown has a raised ring, pointed tips and jewel settings.
    crown=[(-.39,.29),(-.41,.45),(-.24,.36),(-.14,.61),(0,.43),(.14,.61),(.24,.36),(.41,.45),(.39,.29)]
    poly("Royal crown relief",[(x,z+zz) for x,zz in crown],min(y,y-side*.04),max(y,y-side*.04),goldtext,.015)
    for i in (-1,0,1):sphere("Red crown jewel",(i*.22,y-side*.055,z+.34),(.042,.025,.037),red)
    for side2 in (-1,1):
        pts=[(side2*(.1+.025*i),y-side*.012,z-.30+.07*sin(i*.26)) for i in range(48)]
        tube("Gold filigree",pts,.015,goldtext)
# Forged hanging arm and scrollwork, chain links as physical loops.
rod("Wall bracket upright",(-2.46,-.32,3.87),(-2.46,-.32,5.22),.068,iron)
rod("Extended horizontal sign arm",(-2.46,-.63,5.14),(2.47,-.63,5.14),.065,iron)
rod("Bracket diagonal support",(-2.46,-.36,4.32),(-1.28,-.63,5.14),.04,gold)
for shift,rr in [(-2.0,.26),(-1.53,.16)]:
    tube("Scrolled bracket",[(shift+rr*(1-i/90)*cos(i*.11),-.64,4.89+rr*(1-i/90)*sin(i*.11)) for i in range(91)],.028,gold)
for x in (-1.65,1.65):
    for i in range(4):
        zz=5.12-i*.105
        tube("Hanging brass chain link",[(x+.047*cos(t)*(1 if i%2==0 else .18),-.64+.047*cos(t)*(1 if i%2 else .18),zz+.069*sin(t)) for t in [j*2*pi/24 for j in range(24)]],.013,gold,True)
# Lanterns with actual metal cages and glow.
for x in (-1.88,1.88):
    zz=2.48;y=-.64
    rod("Lantern wall mounting arm",(x,-.13,3.03),(x,y,3.03),.042,iron)
    tube("Lantern curled hanger",[(x+.12*cos(i*.15),y,3.0+.12*sin(i*.15)) for i in range(32)],.027,iron)
    for i in range(6):
        a=i*pi/3;xx=x+.22*cos(a);yy=y+.22*sin(a)
        rod("Lantern cage rib",(xx,yy,zz-.28),(x+.28*cos(a),y+.28*sin(a),zz+.27),.023,iron)
        b=a+pi/3
        rod("Lantern frame base",(xx,yy,zz-.28),(x+.22*cos(b),y+.22*sin(b),zz-.28),.024,iron)
        rod("Lantern frame top",(x+.28*cos(a),y+.28*sin(a),zz+.27),(x+.28*cos(b),y+.28*sin(b),zz+.27),.024,iron)
    sphere("Glowing glass enclosure",(x,y,zz),(.20,.20,.25),amber)
    sphere("Warm flame core",(x,y,zz-.035),(.075,.075,.145),flame)
    bpy.ops.mesh.primitive_cone_add(vertices=6,radius1=.34,radius2=.06,depth=.25,location=(x,y,zz+.40));bpy.context.object.name="Hand forged lantern roof";bpy.context.object.data.materials.append(iron)
    rod("Lantern lower finial",(x,y,zz-.28),(x,y,zz-.43),.045,iron)
    point("Amber wall lighting",(x,y-.15,zz),100,(1,.40,.09),.27)
# Draped pennant meshes with fringe.
for x in (-2.64,2.64):
    z=3.38;y=-.42
    pts=[(x-.34,z),(x+.34,z),(x+.34,z-1.40),(x,z-1.66),(x-.34,z-1.40)]
    poly("Burgundy guild banner",pts,y-.025,y+.025,red,.012)
    tube("Gold banner edge",[(a,y-.047,b) for a,b in pts],.023,gold,True)
    rod("Banner hanging rail",(x-.46,y,z+.06),(x+.46,y,z+.06),.038,gold)
    for dx in (-.46,.46):sphere("Banner finial",(x+dx,y,z+.06),(.065,.065,.065),gold)
    # Raised crown heraldry, not a painted blurry glyph.
    herald=[(-.17,-.73),(-.19,-.47),(-.10,-.57),(0,-.38),(.10,-.57),(.19,-.47),(.17,-.73)]
    poly("Banner embroidered crown",[(x+a,z+b) for a,b in herald],y-.06,y-.047,goldtext,.006)
# Barrel staves, hoops, visible lid, wooden crate with diagonal bracing.
def barrel(x,y,r,h):
    for i in range(18):
        a=2*pi*i/18
        o=cube("Barrel oak stave",(x+r*.91*cos(a),y+r*.91*sin(a),h*.5),(r*.20,.085,h),wood[i%4],.025,a+pi/2)
    for zz in (h*.17,h*.82):
        tube("Iron barrel hoop",[(x+r*1.02*cos(i*2*pi/48),y+r*1.02*sin(i*2*pi/48),zz) for i in range(48)],.037,iron,True)
    bpy.ops.mesh.primitive_cylinder_add(vertices=32,radius=r*.87,depth=.075,location=(x,y,h-.025));bpy.context.object.name="Barrel oak lid";bpy.context.object.data.materials.append(wood[0])
barrel(2.52,-.9,.43,.93);barrel(3.4,-.64,.47,1.18)
for i in range(7):cube("Crate plank",(-2.75+(i-3)*.115,-.89,.40),(.11,.76,.75),wood[i%4],.016)
for y in (-1.3,-.49):
    for z in (.08,.73):cube("Crate horizontal brace",(-2.75,y,z),(.85,.09,.10),wood[2])
    for x in (-3.14,-2.36):cube("Crate vertical brace",(x,y,.4),(.09,.09,.76),wood[2])
    rod("Crate diagonal brace",(-3.12,y,.1),(-2.39,y,.73),.051,wood[2],4)
# Batch foliage and blossoms: triangulated, double-sided leaf clusters, individual petals.
def foliage(name,positions,matset):
    verts=[];faces=[];mi=[]
    for x,y,z,scale in positions:
        a=random.uniform(0,2*pi);u=Vector((cos(a)*scale,random.uniform(-.4,.4)*scale,sin(a)*scale));v=Vector((-sin(a)*scale*.53,random.uniform(-.4,.4)*scale,cos(a)*scale*.53));c=Vector((x,y,z));start=len(verts)
        verts.extend([c-u,c-v,c+u,c+v,c+Vector((0,-scale*.20,0))]);faces.extend([(start+j,start+(j+1)%4,start+4) for j in range(4)]);mi.extend([random.randrange(len(matset))]*4)
    me=bpy.data.meshes.new(name);me.from_pydata(verts,[],faces);me.update()
    o=bpy.data.objects.new(name,me);scene.collection.objects.link(o)
    for m in matset:o.data.materials.append(m)
    for p,i in zip(me.polygons,mi):p.material_index=i
def vine(x):
    leaves=[]
    for k in range(4):
        pts=[]
        for i in range(55):
            t=i/54;xx=x+.28*sin(t*13+k)+k*.12;zz=5.4-4.95*t;yy=-.40-.07*sin(t*8+k)
            pts.append((xx,yy,zz))
            for j in range(2):leaves.append((xx+random.uniform(-.14,.14),yy-random.uniform(0,.12),zz+random.uniform(-.13,.13),random.uniform(.075,.15)))
        tube("Twisting ivy stem",pts,.018,wood[2])
    foliage("Lush individual ivy leaves",leaves,green)
vine(-5.35);vine(5.2);vine(-3.16)
foliage("Ivy spilling along eave",[(random.uniform(-5.7,5.7),random.uniform(-.53,-.35),random.uniform(5.00,5.46),random.uniform(.06,.14)) for _ in range(500)],green)
def planter(x,y,z,w):
    cube("Oak flower box",(x,y,z),(w,.47,.31),wood[0],.04)
    for i in (-1,1):cube("Planter rim",(x,y+i*.23,z+.13),(w+.08,.075,.085),wood[2])
    leaves=[];blossoms=[]
    for i in range(170):
        xx=x+random.uniform(-w*.51,w*.51);yy=y+random.uniform(-.31,.21);zz=z+random.uniform(.10,.36)
        leaves.append((xx,yy,zz,random.uniform(.055,.11)))
        if i%3==0:
            for j in range(5):
                a=j*2*pi/5;blossoms.append((xx+.035*cos(a),yy-.035,zz+.035*sin(a),.035))
    foliage("Planter leaves",leaves,green);foliage("Five petal blossoms",blossoms,flowers)
for x in (-4.05,4.05):planter(x,-.58,.93,1.68)
for x in (-3.0,3.0):
    planter(x,-.75,1.93,.53)
    for dx in (-.24,.24):rod("Hanging flower chain",(x+dx,-.75,2.1),(x,-.38,2.95),.012,iron)
# Warm daylight, render actual modeled facade and readable entry.
d=bpy.data.lights.new("Warm sun","SUN");d.energy=1.5;d.angle=.13;d.color=(1,.88,.74);o=bpy.data.objects.new("Warm sun",d);scene.collection.objects.link(o);o.rotation_euler=(.65,-.48,-.4)
d=bpy.data.lights.new("Soft sky fill","AREA");d.energy=430;d.shape="DISK";d.size=8;o=bpy.data.objects.new("Soft sky fill",d);scene.collection.objects.link(o);o.location=(-4,-8,8);aim(o,(0,0,2.8))
d=bpy.data.cameras.new("Facade camera");cam=bpy.data.objects.new("Facade camera",d);scene.collection.objects.link(cam);scene.camera=cam;d.lens=42
cam.location=(0,-15.8,4.3);aim(cam,(0,.3,2.75))
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(out/"Gilded_Crown_Rebuilt.blend"))
for name,position,target in [("front",(0,-15.8,4.3),(0,.3,2.75)),("three-quarter",(7.5,-15.5,4.7),(0,.7,2.7)),("entry-detail",(2.1,-7,2.5),(0,.0,2.65)),("stone-detail",(4.8,-4.4,2.7),(5.1,-.1,2.7))]:
    cam.location=position;aim(cam,target);scene.render.filepath=str(out/(name+".png"));bpy.ops.render.render(write_still=True)
(out/"report.json").write_text(json.dumps({"objects":len(scene.objects),"meshes":sum(o.type=="MESH" for o in scene.objects),"curves":sum(o.type in ("CURVE","FONT") for o in scene.objects),"source":"reference-guided modeled geometry","door":"open hinged oak door leaves and lit interior","note":"Procedural materials require baking for mobile Unreal; no APK or import."},indent=2))
