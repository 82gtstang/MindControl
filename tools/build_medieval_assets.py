import bpy, math, os, sys, random, hashlib, json
from mathutils import Vector
import numpy as np
out=os.path.abspath(sys.argv[sys.argv.index("--")+1])
os.makedirs(out,exist_ok=True)
random.seed(42)
def mat(name,color,rough=.8,metal=0):
 m=bpy.data.materials.new(name); m.diffuse_color=(*color,1); m.use_nodes=True
 p=m.node_tree.nodes.get("Principled BSDF"); p.inputs["Base Color"].default_value=(*color,1); p.inputs["Roughness"].default_value=rough; p.inputs["Metallic"].default_value=metal
 if any(k in name.lower() for k in ("oak","plaster","limestone","terracotta","iron","leather")):
  n=1024; rng=np.random.default_rng(sum(map(ord,name)))
  y,x=np.mgrid[0:n,0:n].astype(np.float32)/n
  noise=rng.random((n,n),dtype=np.float32)-.5
  grain=np.sin(2*np.pi*(x*48+.6*np.sin(y*15)+.18*np.sin(y*73)))
  broad=np.sin(x*31+y*17)*np.cos(y*23-x*9)
  height=(.5+.16*grain+.09*broad+.13*noise) if "oak" in name.lower() else (.5+.12*broad+.23*noise+.06*np.sin(x*190)*np.cos(y*173))
  rgb=np.clip(np.asarray(color)[None,None,:]*(.65+.7*height[:,:,None]),0,1)
  gy,gx=np.gradient(height); normal=np.stack((-gx*2,-gy*2,np.ones_like(height)),axis=-1);normal/=np.linalg.norm(normal,axis=-1,keepdims=True);normal=normal*.5+.5
  for label,arr in (("Color",rgb),("Normal",normal)):
   im=bpy.data.images.new(name+" "+label,width=n,height=n,alpha=True)
   if label=="Normal": im.colorspace_settings.name="Non-Color"
   im.pixels.foreach_set(np.concatenate((arr,np.ones((n,n,1))),axis=-1).astype(np.float32).ravel());im.pack()
   tex=m.node_tree.nodes.new("ShaderNodeTexImage");tex.image=im
   if label=="Color": m.node_tree.links.new(tex.outputs["Color"],p.inputs["Base Color"])
   else:
    nm=m.node_tree.nodes.new("ShaderNodeNormalMap");nm.inputs["Strength"].default_value=.65;m.node_tree.links.new(tex.outputs["Color"],nm.inputs["Color"]);m.node_tree.links.new(nm.outputs["Normal"],p.inputs["Normal"])
 return m
wood=mat("Weathered oak",(.16,.075,.035)); plaster=mat("Lime plaster",(.68,.56,.39)); stone=mat("Limestone",(.32,.31,.28)); clay=[mat("Terracotta %d"%i,(.30+i*.035,.105+i*.012,.045)) for i in range(5)]
iron=mat("Forged iron",(.24,.26,.28),.38,.8); glass=mat("Amber glass",(.55,.33,.08),.3); leather=mat("Leather",(.22,.09,.04))
def box(n,p,d,m,rot=(0,0,0),bevel=.012):
 # Direct mesh creation avoids thousands of context-changing bpy operators.
 import bmesh
 mesh=bpy.data.meshes.new(n); bm=bmesh.new()
 bmesh.ops.create_cube(bm,size=1)
 for v in bm.verts:
  v.co.x*=d[0];v.co.y*=d[1];v.co.z*=d[2]
 bm.to_mesh(mesh);bm.free()
 uv=mesh.uv_layers.new(name="UVMap")
 for poly in mesh.polygons:
  axis=max(range(3),key=lambda i:abs(poly.normal[i]))
  u,v=[i for i in range(3) if i!=axis]
  for li in poly.loop_indices:
   co=mesh.vertices[mesh.loops[li].vertex_index].co
   uv.data[li].uv=(co[u],co[v])
 o=bpy.data.objects.new(n,mesh);bpy.context.collection.objects.link(o);o.location=p;o.rotation_euler=rot;o.data.materials.append(m)
 if bevel:
  b=o.modifiers.new("Rounded edges","BEVEL");b.width=bevel;b.segments=2
  o.modifiers.new("Weighted normals","WEIGHTED_NORMAL")
 return o
def beam(n,a,b,w,m):
 a,b=Vector(a),Vector(b);o=box(n,(a+b)/2,(w,w,(b-a).length),m);o.rotation_euler=(b-a).to_track_quat("Z","Y").to_euler()
def reset(): bpy.ops.object.select_all(action="SELECT");bpy.ops.object.delete(use_global=False)
def cached(n):
 resume=os.environ.get("MEDIEVAL_RESUME")=="1"
 signature=hashlib.sha256(open(__file__,"rb").read()+open(os.path.join(os.path.dirname(__file__),"ravenshollow_assets.py"),"rb").read()).hexdigest()
 extensions=[".blend",".glb",".fbx"]
 if os.environ.get("MEDIEVAL_SKIP_PREVIEWS")!="1":
  extensions.append(".png")
  if n in ("H5_Cottage","A2_Armory","Blacksmith_Shop","Sorcerer_Shop"):
   extensions.extend("_floor%d.png"%i for i in range(1,4))
 marker=os.path.join(out,n+".complete.json")
 if resume and os.path.isfile(marker):
  try:
   with open(marker) as f: checkpoint=json.load(f)
   if checkpoint["signature"]==signature and all(os.path.getsize(os.path.join(out,n+ext))==checkpoint["sizes"][ext] and checkpoint["sizes"][ext]>1024 for ext in extensions):
    print("MEDIEVAL_RESUMED "+n,flush=True)
    return True
  except (OSError,ValueError,KeyError): pass
 return False
def export(n):
 resume=os.environ.get("MEDIEVAL_RESUME")=="1"
 signature=hashlib.sha256(open(__file__,"rb").read()+open(os.path.join(os.path.dirname(__file__),"ravenshollow_assets.py"),"rb").read()).hexdigest()
 extensions=[".blend",".glb",".fbx"]
 if os.environ.get("MEDIEVAL_SKIP_PREVIEWS")!="1":
  extensions.append(".png")
  if n in ("H5_Cottage","A2_Armory","Blacksmith_Shop","Sorcerer_Shop"):
   extensions.extend("_floor%d.png"%i for i in range(1,4))
 marker=os.path.join(out,n+".complete.json")
 if os.path.exists(marker): os.remove(marker)
 scene=bpy.context.scene
 bpy.context.view_layer.update()
 points=[o.matrix_world @ Vector(v) for o in scene.objects if o.type=="MESH" for v in o.bound_box]
 lo=Vector(tuple(min(p[i] for p in points) for i in range(3)))
 hi=Vector(tuple(max(p[i] for p in points) for i in range(3)))
 center=(lo+hi)/2;span=max((hi-lo).length,.1)
 bpy.ops.object.camera_add(location=center+Vector((1,-1.5,.85))*span)
 cam=bpy.context.object
 cam.rotation_euler=(center-cam.location).to_track_quat("-Z","Y").to_euler()
 cam.data.type="ORTHO";cam.data.ortho_scale=span*1.12;scene.camera=cam
 scene.render.engine="CYCLES"
 scene.cycles.samples=16
 scene.cycles.use_denoising=True
 scene.world.use_nodes=True
 scene.world.node_tree.nodes.get("Background").inputs[0].default_value=(.55,.55,.55,1)
 scene.world.node_tree.nodes.get("Background").inputs[1].default_value=.65
 bpy.ops.object.light_add(type="AREA",location=center+Vector((-.7,-1,1.5))*span)
 lamp=bpy.context.object;lamp.data.energy=180*span*span;lamp.data.shape="DISK";lamp.data.size=span;lamp.rotation_euler=(center-lamp.location).to_track_quat("-Z","Y").to_euler()
 scene.display.shading.light="STUDIO"
 scene.display.shading.color_type="MATERIAL"
 scene.display.shading.show_shadows=True
 scene.display.shading.show_cavity=True
 scene.render.resolution_x=1600;scene.render.resolution_y=1600;scene.render.resolution_percentage=100
 scene.render.image_settings.file_format="PNG";scene.render.filepath=os.path.join(out,n+".png")
 if os.environ.get("MEDIEVAL_SKIP_PREVIEWS")!="1":
  bpy.ops.render.render(write_still=True)
  if n in ("H5_Cottage","A2_Armory","Blacksmith_Shop","Sorcerer_Shop"):
   for level in range(3):
    floorheight={"H5_Cottage":3.2,"A2_Armory":3.6,"Blacksmith_Shop":3.6,"Sorcerer_Shop":3.8}[n]
    z=level*floorheight
    hidden=[]
    for obj in scene.objects:
     if obj.type=="MESH" and min((obj.matrix_world@Vector(v)).z for v in obj.bound_box)>=z+floorheight-.08:
      obj.hide_render=True;hidden.append(obj)
    cam.location=Vector((span*.38,-span*.45,z+span*.7))
    cam.rotation_euler=(Vector((0,0,z+floorheight*.35))-cam.location).to_track_quat("-Z","Y").to_euler()
    scene.render.filepath=os.path.join(out,n+"_floor"+str(level+1)+".png")
    bpy.ops.render.render(write_still=True)
    for obj in hidden: obj.hide_render=False
 bpy.data.objects.remove(cam,do_unlink=True)
 bpy.data.objects.remove(lamp,do_unlink=True)
 bpy.ops.object.select_all(action="DESELECT")
 meshes=[o for o in scene.objects if o.type=="MESH"]
 for o in meshes: o.select_set(True)
 bpy.context.view_layer.objects.active=meshes[0]
 bpy.ops.object.convert(target="MESH")
 bpy.ops.object.join()
 joined=bpy.context.object;joined.name=n;joined.data.name=n
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 bpy.ops.export_scene.gltf(filepath=os.path.join(out,n+".glb"),export_format="GLB",export_materials="EXPORT")

 bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,n+".blend"))
 bpy.ops.export_scene.fbx(filepath=os.path.join(out,n+".fbx"),apply_unit_scale=True,axis_forward="-Y",axis_up="Z",bake_anim=False)
 if resume:
  sizes={ext:os.path.getsize(os.path.join(out,n+ext)) for ext in extensions}
  if min(sizes.values())<=1024: raise RuntimeError("Incomplete export "+n)
  with open(marker+".tmp","w") as f: json.dump({"signature":signature,"sizes":sizes},f)
  os.replace(marker+".tmp",marker)
  print("MEDIEVAL_CHECKPOINT "+n,flush=True)

def sphere(n,p,d,m):
 bpy.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=12,location=p);o=bpy.context.object;o.name=n;o.dimensions=d;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(m)
 for f in o.data.polygons:f.use_smooth=True
def building(name,w,d,h,rise,stories=3,dormers=0):
 if cached(name): return
 reset()
 # Full-size timber and masonry structure with open entrance.
 # Three full stories with progressively projecting timber upper levels.
 story=h/stories
 cottage=name.startswith("H5_Cottage")
 basew,based=w,d
 amber=mat("Lantern luminous amber",(.9,.48,.12),.4)
 shader=amber.node_tree.nodes.get("Principled BSDF")
 shader.inputs["Emission Color"].default_value=(1,.38,.08,1)
 shader.inputs["Emission Strength"].default_value=2.0
 door=1.8 if cottage else 2.8
 for level in range(stories):
  z=level*story; W=w+level*.55; D=d+level*.35
  for side in (-1,1):
   box("Side wall",(side*W/2,0,z+story/2),(.32,D,story),stone if level==0 else plaster)
  box("Rear wall",(0,D/2,z+story/2),(W,.32,story),stone if level==0 else plaster)
  opening=door if level==0 else 0
  for side in (-1,1):
   box("Front wall",(side*(W+opening)/4,-D/2,z+story/2),((W-opening)/2,.32,story),stone if level==0 else plaster)
  if level==0: box("Door header",(0,-D/2,(story+2.5)/2),(door,.32,story-2.5),wood)
  # Two fixed parallel flights with full-height shafts and 1.8 m landings.
  shaft_left=basew/2-3.6
  shaft_right=W/2
  run=based*.62
  if level:
   main_left=-W/2
   box("Continuous upper deck",((main_left+shaft_left)/2,0,z+.08),(shaft_left-main_left,D,.16),wood)
   for side in (-1,1):
    landing=(D-run)/2
    box("Full width stair landing",((shaft_left+shaft_right)/2,side*(run/2+landing/2),z+.08),(shaft_right-shaft_left,landing,.16),wood)
  else:
   box("Continuous ground deck",(0,0,z+.08),(W,D,.16),wood)
  for side in (-1,1):
   y=side*(D/2+.19)
   beam("Story sill",(-W/2,y,z+.18),(W/2,y,z+.18),.24,wood) if level else None
   beam("Story crown",(-W/2,y,z+story-.12),(W/2,y,z+story-.12),.24,wood)
   for j in range(7):
    x=-W/2+j*W/6
    if level==0 and side==-1 and abs(x)<door/2: continue
    beam("Oak post",(x,y,z+.15),(x,y,z+story-.15),.22,wood)
   if level:
    for j in range(6):
     x=-W/2+j*W/6
     beam("Diagonal brace",(x,y,z+.2),(x+W/6,y,z+story-.2),.15,wood)
    for x in (-W*.32,0,W*.32):
     box("Upper window frame",(x,y+side*.08,z+story*.56),(1.35,.18,1.65),wood)
     box("Upper glazing",(x,y+side*.19,z+story*.56),(1.12,.045,1.4),glass)
     for k in range(5):
      box("Lead mullion",(x-.56+k*.28,y+side*.27,z+story*.56),(.065,.09,1.48),iron)
      box("Lead crossbar",(x,y+side*.27,z+story*.56-.7+k*.35),(1.20,.09,.065),iron)
  for side in (-1,1):
   for yy in (-D*.28,D*.28):
    xx=side*(W/2-.35);zz=z+story*.72
    box("Lantern wall bracket",(xx,yy,zz+.22),(.38,.08,.08),iron)
    box("Lantern glowing glass",(xx-side*.18,yy,zz),(.16,.18,.28),amber)
    for dx in (-.09,.09):
     for dy in (-.1,.1):
      box("Lantern cage",(xx-side*.18+dx,yy+dy,zz),(.025,.025,.32),iron)
    for dz in (-.17,.17):
     box("Lantern cap",(xx-side*.18,yy,zz+dz),(.23,.25,.05),iron)
  if level<stories-1:
   count=math.ceil(story/.16)
   direction=1 if level%2==0 else -1
   lane=basew/2-(2.72 if level%2==0 else .97)
   run=based*.62
   tread=run/count
   for k in range(count):
    yy=direction*(-run/2+(k+.5)*tread)
    top=z+.16+(k+1)*story/count
    height=top-(z+.16)
    box("Stair solid tread",(lane,yy,z+.16+height/2),(1.52,tread+.012,height),wood,bevel=.003)
   # Handrail resides outside both clear passenger lanes.
   if level%2==0:
    rail=shaft_left-.06
    beam("Stair handrail",(rail,-run/2,z+1.12),(rail,run/2,z+story+1.12),.065,wood)
   else:
    rail=basew/2-.14
    beam("Stair handrail",(rail,run/2,z+1.12),(rail,-run/2,z+story+1.12),.065,wood)
  if level:
   for x in (-W*.32,-W*.08):
    if level==2 or cottage:
     box("Bed frame",(x,D*.30,z+.35),(1.35,2.15,.38),wood)
     box("Mattress",(x,D*.30,z+.61),(1.24,2.02,.18),leather)
     box("Pillow",(x,D*.30+.72,z+.77),(1.05,.48,.15),plaster)
     box("Headboard",(x,D*.30+1.05,z+.75),(1.4,.12,1.2),wood)
    else:
     for k in range(4):
      box("Storage shelf",(x,D*.32,z+.45+k*.52),(1.7,.65,.09),wood)
      for j in range(3):
       box("Storage crate",(x-.55+j*.55,D*.32,z+.68+k*.52),(.45,.48,.36),wood)
   box("Writing table",(-W*.30,-D*.28,z+.82),(1.5,.75,.12),wood)
   for dx in (-.62,.62):
    for dy in (-.29,.29):
     box("Table leg",(-W*.30+dx,-D*.28+dy,z+.4),(.11,.11,.8),wood)
   for j in range(9):
    yy=-run/2+j*run/8
    beam("Baluster",(shaft_left-.08,yy,z+.16),(shaft_left-.08,yy,z+.95),.055,wood)
   beam("Landing railing",(shaft_left-.08,-run/2,z+.95),(shaft_left-.08,run/2,z+.95),.09,wood)
  elif cottage:
   box("Dining tabletop",(-W*.18,0,.82),(2.2,1.1,.13),wood)
   for x in (-W*.18-.9,-W*.18+.9):
    for yy in (-.4,.4): box("Dining leg",(x,yy,.4),(.14,.14,.8),wood)
   for yy in (-.95,.95):
    box("Dining bench",(-W*.18,yy,.47),(2.1,.4,.12),wood)
    for x in (-W*.18-.8,-W*.18+.8): box("Bench leg",(x,yy,.23),(.15,.32,.46),wood)
   box("Hearth",(-W*.32,D*.35,.3),(2.1,1.3,.6),stone)
 w+=(stories-1)*.55;d+=(stories-1)*.35
 for side in (-1,1):
  angle=math.atan2(rise,d/2)
  box("Roof deck",(0,side*d/4,h+rise/2),(w+.65,math.hypot(d/2,rise)+.4,.16),wood,(-side*angle,0,0))
  for row in range(int((d/2+.3)/.32)+1):
   y=side*(row+.5)*.32
   for col in range(int((w+.65)/.42)+1):
    x=-w/2-.3+col*.42+(row%2)*.12
    box("Overlapping fired clay tile",(x,y,h+rise-abs(y)*rise/(d/2)+.12),(.43,.46,.065+random.uniform(-.008,.008)),random.choice(clay),(-side*angle,0,random.uniform(-.015,.015)),.008)
 for j in range(dormers):
  x=(j-(dormers-1)/2)*2.6
  y=-d*.30
  z=h+rise*(1-abs(y)/(d/2))
  box("Dormer front",(x,y-.35,z+.65),(1.65,.16,1.55),plaster)
  box("Dormer oak frame",(x,y-.45,z+.72),(1.18,.12,1.24),wood)
  box("Dormer glazing",(x,y-.53,z+.72),(.94,.04,1.02),glass)
  box("Dormer mullion",(x,y-.56,z+.72),(.055,.05,1.02),iron)
  box("Dormer crossbar",(x,y-.56,z+.72),(.94,.05,.055),iron)
  for side in (-1,1):
   box("Dormer cheek",(x+side*.79,y+.28,z+.55),(.14,1.25,1.3),wood)
   box("Dormer pitched roof",(x+side*.46,y+.22,z+1.55),(1.12,1.65,.15),clay[2],(0,side*.48,0))
 # Closed solid gable prisms, matching the uppermost wall and roof footprint.
 for side in (-1,1):
  x=side*w/2
  verts=[(x+dx,-d/2,h-.03) for dx in (-.16,.16)]
  verts += [(x+dx,d/2,h-.03) for dx in (-.16,.16)]
  verts += [(x+dx,0,h+rise) for dx in (-.16,.16)]
  mesh=bpy.data.meshes.new("Solid gable")
  mesh.from_pydata(verts,[],[(0,4,2),(1,3,5),(0,2,3,1),(0,1,5,4),(2,4,5,3)])
  mesh.update()
  uv=mesh.uv_layers.new(name="UVMap")
  for loop in mesh.loops:
   v=mesh.vertices[loop.vertex_index].co;uv.data[loop.index].uv=(v.y/d+.5,(v.z-h)/rise)
  ob=bpy.data.objects.new("Closed solid gable",mesh);bpy.context.collection.objects.link(ob);ob.data.materials.append(plaster)
  for edge in (-1,1): beam("Gable rafter",(x,0,h+rise),(x,edge*d/2,h),.2,wood)
  beam("Gable sill",(x,-d/2,h),(x,d/2,h),.2,wood)
  beam("Gable king post",(x,0,h),(x,0,h+rise),.2,wood)
 w,d=basew,based
 for j in range(13):
  a=j*math.pi/12
  x=door*.5*math.cos(a);z=1.75+door*.5*math.sin(a)
  box("Arched doorway voussoir",(x,-d/2-.25,z),(.24,.35,.28),stone,(0,-a,0),.025)
 for side in (-1,1):
  for j in range(7):
   box("Door jamb stone",(side*(door*.5+.12),-d/2-.23,.13+j*.25),(.25,.35,.24),stone,bevel=.022)
 for x in (-w*.32,w*.32):
  box("Recessed window frame",(x,-d/2-.22,1.8),(1.3,.18,1.5),wood)
  box("Window glazing",(x,-d/2-.33,1.8),(1.12,.04,1.32),glass)
  for j in range(5): box("Lead mullion",(x-.56+j*.28,-d/2-.41,1.8),(.065,.10,1.40),iron)
  for j in range(5): box("Lead crossbar",(x,-d/2-.41,1.14+j*.33),(1.20,.10,.065),iron)
  box("Window sill",(x,-d/2-.4,1.06),(1.45,.4,.13),stone)
 for side in (-1,1):
  for row in range(4):
   for col in range(int(w/.48)):
    x=-w/2+.24+col*.48+(row%2)*.12
    if side<0 and abs(x)<door/2+.2: continue
    box("Individual foundation block",(x,side*(d/2+.18),.12+row*.22),(.46,.22,.205),stone)
 for side in (-1,1):
  for row in range(int(h/.28)):
   for j in range(int(d/.65)):
    yy=-d/2+.33+j*.65+(row%2)*.16
    box("Interior stone course",(side*(w/2-.19),yy,.14+row*.28),(.10,.63,.265),stone,bevel=.014)
  for yy in (() if side==1 and stories>1 else (-d*.32,0,d*.32)):
   box("Interior oak pillar",(side*(w/2-.38),yy,h/2),(.35,.35,h),wood)
   box("Lantern frame",(side*(w/2-.65),yy,2.4),(.23,.23,.35),iron)
   box("Lantern amber pane",(side*(w/2-.78),yy,2.4),(.035,.17,.25),glass)
 if not cottage:
  for x in (-w*.32,0):
   for z in (.45,1.05,1.65,2.25): box("Display shelf",(x,d/2-.6,z),(w*.28,.65,.09),wood)
   for dx in (-w*.13,w*.13): box("Shelf upright",(x+dx,d/2-.6,1.35),(.1,.65,2.7),wood)
  box("Merchant counter",(-w*.10,-.6,.55),(w*.25,.85,1.1),wood)
 if cottage:
  foliage=mat("Ivy green",(.08,.24,.035))
  blossom=mat("Rose blossom",(.65,.12,.18))
  for x in (-w*.32,w*.32):
   box("Oak flower planter",(x,-d/2-.48,.88),(1.5,.48,.32),wood)
   for j in range(12):
    xx=x-.62+j*.11
    beam("Flower stem",(xx,-d/2-.48,1.02),(xx,-d/2-.48,1.28),.018,foliage)
    sphere("Flower",(xx,-d/2-.48,1.28),(.13,.13,.09),blossom)
   for j in range(32):
    z=.3+j*.095
    sphere("Ivy leaf",(x+math.sin(j*.7)*.23,-d/2-.24,z),(.16,.06,.12),foliage)
 if name=="A2_Armory":
  for x in (-w*.34,-w*.15,0):
   yy=d*.22
   box("Armor display pedestal",(x,yy,.14),(.85,.75,.28),wood)
   box("Armor support",(x,yy,.95),(.12,.12,1.5),wood)
   sphere("Steel breastplate",(x,yy,1.43),(.68,.39,.65),iron)
   sphere("Helmet",(x,yy,1.98),(.34,.35,.39),iron)
   box("Visor slit",(x,yy-.18,1.99),(.24,.025,.045),wood)
   for side in (-1,1):
    sphere("Shoulder plate",(x+side*.39,yy,1.65),(.29,.33,.25),iron)
    for j in range(5):
     box("Overlapping arm plate",(x+side*.39,yy,1.47-j*.09),(.19,.25,.105),iron)
   sphere("Display shield",(x,d/2-.95,2.7),(.68,.13,.9),wood)
   sphere("Shield boss",(x,d/2-1.04,2.7),(.23,.12,.23),iron)
 if name=="Sorcerer_Shop":
  for side in (-1,1):
   for row in range(4):
    for j in range(9):
     x=(-w*.32 if side<0 else 0)-w*.12+j*w*.03
     z=.57+row*.6
     sphere("Potion bottle",(x,d/2-.6,z),(.15,.15,.22),glass)
     box("Potion cork",(x,d/2-.6,z+.14),(.055,.055,.07),wood)
 if name=="Blacksmith_Shop":
  box("Stone forge",(-w*.25,d*.3,.65),(2,1.8,1.3),stone)
  box("Anvil stand",(-1,0,.5),(.8,.8,1),wood)
  box("Anvil",(-1,0,1.1),(1.1,.45,.25),iron)
 if name=="Town_Temple":
  # Distinct bell tower and steep spire, with carved stone cornices.
  for side in (-1,1):
   box("Belfry side",(side*1.7,d*.27,h+1.4),(.30,3.5,3.2),stone)
   box("Belfry jamb",(side*1.4,d*.27-1.7,h+1.4),(.45,.35,3.2),stone)
   box("Belfry jamb",(side*1.4,d*.27+1.7,h+1.4),(.45,.35,3.2),stone)
  box("Belfry cornice",(0,d*.27,h+3.1),(3.9,3.9,.35),stone)
  for side in (-1,1):
   box("Steep spire",(side*.95,d*.27,h+4.65),(3.6,4,.22),clay[2],(0,-side*.95,0))
  beam("Temple finial",(0,d*.27,h+6),(0,d*.27,h+7),.12,iron)
 if name=="General_Store":
  for x in (-4.5,-3,-1.5,0):
   for row in range(3):
    for j in range(3):
     box("Merchandise crate",(x+j*.45-.45,d/2-.70,.63+row*.60),(.39,.38,.32),wood)
 if name=="Guild_Hall":
  for x in (-3,0,3):
   box("Council table",(x,.6,.86),(2.2,1.05,.16),wood)
   for dx in (-.9,.9):
    for dy in (-.4,.4): box("Council table leg",(x+dx,.6+dy,.39),(.14,.14,.78),wood)
 if cottage or name=="Blacksmith_Shop":
  for side in (-1,1):
   box("Hollow chimney side",(w*.25+side*.6,d*.15,h+rise),(.2,1.4,2.6),stone)
   box("Hollow chimney end",(w*.25,d*.15+side*.6,h+rise),(1,.2,2.6),stone)
 export(name)

exec(compile(open(os.path.join(os.path.dirname(__file__),"ravenshollow_assets.py"),encoding="utf-8").read(),"ravenshollow_assets.py","exec"))
if os.environ.get("RAVENSHOLLOW_ONLY")=="1":
 raise SystemExit(0)

building("H5_Cottage",10,12,9.6,4.2,dormers=2)
building("H5_Cottage_OneStory",9,11,3.2,3.8,stories=1,dormers=1)
building("H5_Cottage_TwoStory",10,11.5,6.4,4.0,stories=2,dormers=2)
reset()
for x in (-.35,.35): box("Stand foot",(x,0,.05),(.5,.45,.1),wood)
box("Stand post",(0,0,.85),(.1,.1,1.7),wood)
sphere("Breastplate",(0,0,1.27),(.65,.37,.68),iron)
sphere("Helmet",(0,0,1.86),(.34,.36,.42),iron)
box("Visor slit",(0,-.18,1.87),(.25,.025,.045),wood)
for side in (-1,1):
 sphere("Pauldron",(side*.38,0,1.5),(.27,.33,.24),iron)
 for i in range(5): box("Armor lame",(side*.36,0,1.33-i*.075),(.18,.23,.085),iron)
export("A2_ArmorStand")
reset()
for i in range(4): box("Shelf",(0,0,.2+i*.48),(1.8,.48,.055),wood)
for x in (-.87,.87): box("Shelf upright",(x,0,.95),(.08,.48,1.9),wood)
export("A2_Shelves")

building("A2_Armory",13,16,10.8,5)
reset()
sphere("Shield body",(0,0,.55),(.65,.12,.95),wood)
sphere("Iron boss",(0,-.075,.62),(.23,.12,.23),iron)
for x in (-.2,.2): box("Iron strap",(x,-.07,.55),(.055,.035,.65),iron)
export("A2_Shield")
reset()
box("Sword blade",(0,0,.64),(.065,.025,.85),iron,bevel=.009)
box("Crossguard",(0,0,.22),(.24,.05,.055),iron)
box("Leather grip",(0,0,.12),(.045,.045,.17),leather)
sphere("Pommel",(0,0,.025),(.075,.075,.075),iron)
export("Blacksmith_Sword")
reset()
box("Anvil base",(0,0,.12),(.55,.4,.24),iron)
box("Anvil waist",(0,0,.35),(.28,.25,.3),iron)
box("Anvil face",(0,0,.56),(.85,.32,.15),iron)
export("Blacksmith_Anvil")
reset()
sphere("Potion flask",(0,0,.12),(.19,.19,.23),glass)
box("Bottle neck",(0,0,.26),(.065,.065,.12),glass)
box("Cork",(0,0,.33),(.07,.07,.045),wood)
export("Sorcerer_Potion")

building("Blacksmith_Shop",13,16,10.8,5)
building("Sorcerer_Shop",13,16,11.4,5.2)
leaf=mat("Herb foliage",(.12,.36,.08))
for i,name in enumerate(("Lavender","Chamomile","Bloodleaf","Mint","Silverleaf","BlueSage","Firebloom","Moonflower","LemonBalm","Yarrow")):
 reset()
 colors=[(.45,.15,.65),(.85,.72,.12),(.75,.12,.16),(.22,.55,.25),(.65,.72,.85),(.28,.35,.85),(.95,.45,.12),(.72,.28,.55),(.55,.72,.32),(.85,.85,.72)]
 flower=mat(name,colors[i])
 for stem in range(3+i%3):
  a=stem*2.4; x=.035*math.cos(a);y=.035*math.sin(a);h=.19+.035*(i%4)+random.random()*.06
  beam("Stem",(0,0,0),(x,y,h),.006,leaf)
  for j in range(3):
   o=sphere("Leaf",(x+.025*math.cos(a+j*2),y+.025*math.sin(a+j*2),h*(.3+j*.19)),(.075,.025,.008),leaf)
  for petal in range(5+i%3):
   t=petal*2*math.pi/(5+i%3)
   sphere("Petal",(x+.016*math.cos(t),y+.016*math.sin(t),h),(.024,.018,.012),flower)
 export("Herb_"+name)
