"""Shared Gilded Crown and Ravenshollow joinery. All dimensions in cm."""
import random
from mathutils.geometry import normal
from math import sin, cos, pi, tau, sqrt
from collections import defaultdict
import numpy as np
import bpy
from mathutils import Vector, Matrix
rng = random.Random(8951)
mats = {}
lamps = []


def surface(name, rgb, rough=.56, metal=0., emission=0., pattern=None):
    if name in mats: return  # A town building may already have a compatible local surface.
    m = bpy.data.materials.new("Hall_"+name)
    m.use_nodes = True
    mats[name] = m
    node = m.node_tree.nodes.get("Principled BSDF")
    node.inputs["Base Color"].default_value = (*rgb,1)
    node.inputs["Roughness"].default_value = rough
    node.inputs["Metallic"].default_value = metal
    if emission:
        node.inputs["Emission Color"].default_value = (*rgb,1)
        node.inputs["Emission Strength"].default_value = emission
    if not pattern:
        return
    # Tiling color maps are carried inside the GLB; no procedural shader dependency.
    n = 512 if pattern=="weave" else 1024
    y,x = np.mgrid[:n,:n]/n
    gen = np.random.default_rng(439+len(name))

    def noise(w,h):
        a = gen.standard_normal((h,w))
        i,j = (x*w).astype(int),(y*h).astype(int)
        u,v = x*w-i,y*h-j
        u,v = u*u*(3-2*u), v*v*(3-2*v)
        return (1-v)*((1-u)*a[j,i]+u*a[j,(i+1)%w])+v*((1-u)*a[(j+1)%h,i]+u*a[(j+1)%h,(i+1)%w])

    f = gen.standard_normal((n,n))
    if pattern=="grain":
        warp = x*60 + .32*noise(4,8)+.42*np.sin(tau*(4*x+y))
        for u,v in ((.21,.35),(.72,.76)):
            d = ((x-u)/.052)**2+((y-v)/.078)**2
            warp += (x-u)*58*np.exp(-d)
        light = 1+.19*noise(22,3)+.12*noise(210,9)+.11*f+.13*np.sin(tau*warp)
        light -= .29*(np.sin(tau*(warp*3+.18*noise(10,6)))>.9)
        light += .19*noise(6,2)
    elif pattern=="rock":
        light = 1+.13*noise(6,8)+.14*noise(17,13)+.1*noise(47,61)+.15*noise(150,127)+f*.12
        light -= .27*(np.abs(noise(7,9)+.06*noise(71,82))<.06)
    else:
        light = 1+.12*f+.085*np.sin(tau*x*152)*np.cos(tau*y*152)+.09*noise(11,14)
    rgba = np.ones((n,n,4),np.float32)
    rgba[:,:,:3] = np.clip(light[...,None]*np.array(rgb),.002,.98)
    image = bpy.data.images.new("Crown_"+name,n,n,alpha=False)
    image.pixels.foreach_set(rgba.ravel())
    image.pack()
    tex = m.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image = image
    m.node_tree.links.new(tex.outputs["Color"],node.inputs["Base Color"])



def finish_materials():
    surface("Oak",(.155,.055,.023),.43,pattern="grain")
    surface("Planks",(.265,.114,.047),.46,pattern="grain")
    surface("Walnut",(.071,.024,.012),.38,pattern="grain")
    surface("Fieldstone",(.235,.183,.145),.9,pattern="rock")
    surface("Limestone",(.365,.286,.212),.82,pattern="rock")
    surface("Shale",(.119,.098,.094),.87,pattern="rock")
    surface("Mortar",(.044,.032,.023),.93)
    surface("Iron",(.047,.038,.034),.34,.63)
    surface("Brass",(.61,.302,.067),.29,.68)
    surface("Gold",(.88,.492,.115),.31,.49,.17)
    surface("Silver",(.39,.39,.42),.27,.66)
    surface("Velvet",(.33,.014,.028),.81,pattern="weave")
    surface("Claret",(.184,.009,.021),.84,pattern="weave")
    surface("Sapphire",(.024,.049,.153),.79,pattern="weave")
    surface("Leather",(.174,.031,.019),.48,pattern="weave")
    surface("Emerald",(.016,.113,.065),.5,pattern="weave")
    surface("Vellum",(.79,.611,.35))
    surface("Amber",(1.,.32,.048),.28,0.,3.2)
    surface("Fire",(1.,.58,.162),.3,0.,8.)
    surface("Blaze",(1.,.207,.012),.35,0.,1.8)
    surface("Heart",(1.,.57,.086),.3,0.,3.8)
    surface("Coal",(.95,.085,.004),.5,0.,2.)
    surface("Twilight",(.074,.155,.325),.22,0.,.62)
    surface("Dusk",(.028,.054,.112),.25,0.,.57)
    surface("Honey",(.56,.185,.036),.23,0.,.73)

# Avoid thousands of bpy operators and draw calls. Each section is built as
# indexed geometry, with a single chamfer pass per edge size, then merged.
groups = defaultdict(lambda: ([],[],[],[],[]))
section = "Hall"
I = Matrix.Identity(3)


def part(pts, fs, material, bevel=0., smooth=False, axis=2):
    vs,faces,ids,norms,grain = groups[section,bevel]
    base = len(vs)
    vs.extend(pts)
    sh = rng.random()
    vec = tuple(axis) if not isinstance(axis,int) else tuple(I[axis])
    for face in fs:
        faces.append(tuple(i+base for i in face))
        ids.append(material)
        norms.append(smooth and len(face)==4)
        grain.append((*vec,sh))


def block(p, size, mat="Oak", edge=0., yaw=0., rot=None, rubble=False):
    a,b,c = (d/2 for d in size)
    r = rot if rot is not None else (Matrix.Rotation(yaw,3,'Z') if yaw else I)
    verts = [Vector(p)+r@Vector((x,y,z)) for z in (-c,c) for x,y in ((-a,-b),(a,-b),(a,b),(-a,b))]
    if rubble:
        for v in verts:
            for k in range(3):
                v[k] += rng.uniform(-.78,.78)
    if rubble and edge and size[1] == 11:
        # Wall stones have inset backs. Chamfer only the visible rim.
        # Clipped profiles keep two storeys of masonry inexpensive on Android.
        for i in (0,1,4,5):
            sign=-1 if i in (0,4) else 1
            step=1 if i<2 else -1
            verts.append(verts[i]+r@Vector((-sign*edge,0,step*edge)))
            verts[i]+=r@Vector((0,edge,0))
        part(verts,[(3,2,1,0),(4,5,6,7),(8,9,11,10),(1,2,6,5),(2,3,7,6),(3,0,4,7),
                    (0,1,9,8),(1,5,11,9),(5,4,10,11),(4,0,8,10)],mat)
        return
    part(verts,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)],
         mat,edge,axis=r.col[max(range(3),key=lambda i:size[i])])


def beam(a,b,w,d,mat="Oak",edge=0):
    a,b = Vector(a),Vector(b)
    block((a+b)*.5,(w,d,(a-b).length),mat,edge,rot=(b-a).to_track_quat('Z','Y').to_matrix())


def turn(pos,profile,mat,n=10,scale=1.,rot=None):
    r = rot if rot is not None else I
    pts = [Vector(pos)+r@Vector((radius*cos(tau*i/n),radius*scale*sin(tau*i/n),z))
           for z,radius in profile for i in range(n)]
    faces = [(i*n+j,i*n+(j+1)%n,(i+1)*n+(j+1)%n,(i+1)*n+j)
             for i in range(len(profile)-1) for j in range(n)]
    faces += [tuple(reversed(range(n))),tuple(range(len(pts)-n,len(pts)))]
    part(pts,faces,mat,smooth=True,axis=r.col[2])


def rod(a,b,r,mat="Iron",n=6):
    v = Vector(b)-Vector(a)
    turn(a,[(0,r),(v.length,r)],mat,5 if r<2 else n,rot=v.to_track_quat('Z','Y').to_matrix())


def path(points,r,mat="Brass",n=6):
    for a,b in zip(points,points[1:]):
        rod(a,b,r,mat,n)


def disc(p,rad,h,mat,n=32,scale=1.):
    turn(p,[(0,rad),(h,rad)],mat,n,scale)


two_sided_panels = False


def panel(pts,mat):
    # Double-sided in Blender and in the Android hall materials.
    part(pts,[tuple(range(len(pts)))],mat)
    if two_sided_panels:
        # A paper-thin reverse face keeps heraldry and awnings visible on the
        # single-sided mobile town shader, without coincident triangles.
        n=normal([Vector(p) for p in pts])
        part([Vector(p)-n*.11 for p in reversed(pts)],[tuple(range(len(pts)))],mat)


def hanging(p,h=18,r=4):
    x,y,z=p
    turn(p,[(0,r*1.6),(2,r*1.85),(4,r*1.45)],"Brass",10)
    turn((x,y,z+4),[(0,r),(h-1,r),(h,r*.8)],"Vellum",10)
    turn((x,y,z+4+h),[(0,.7),(2,r*.61),(4,r*.48),(9,.12)],"Fire",7)


def lantern(p):
    x,y,z=p
    for h,r in ((-18,12),(15,12)):
        turn((x,y,z+h),[(0,r),(2,r+1),(4,r)],"Iron",8)
    turn((x,y,z),[(-14,8),(0,10),(15,8)],"Amber",8)
    turn((x,y,z+19),[(0,12),(8,4),(11,3)],"Iron",8)
    for i in range(4):
        a=tau*i/4+pi/4
        rod((x+10*cos(a),y+10*sin(a),z-16),(x+10*cos(a),y+10*sin(a),z+16),1.25)
    disc((x,y,z-2),11,2,"Brass",8)
    lamps.append(((x,y,z),55,26,(1,.46,.15)))


def rubble(p, size, pale=False):
    block(p,size,rng.choices(["Fieldstone","Shale","Limestone"],[6,1,4] if pale else [6,3,1])[0],
          1.65,rubble=True)



def pointed_window(x,y,base,angle,wide=61,high=103):
    # Local +Y points towards the wall, -Y into the room.
    def q(u,v,z):
        return (x+u*cos(angle)-v*sin(angle),y+u*sin(angle)+v*cos(angle),base+z)
    outline=[(-wide,0),(wide,0)]+[(wide*cos(i*pi/16),high+wide*sin(i*pi/16)) for i in range(17)]
    panel([q(u,0,z) for u,z in outline],"Dusk")
    path([q(u,-3,z) for u,z in outline+[outline[0]]],5,"Oak",8)
    for k in (-1,0,1):
        a=wide*k*.49
        rod(q(a,-4,0),q(a,-4,high+sqrt(wide**2-a*a)),2.8,"Walnut")
    for dz in (16,high):
        rod(q(-wide,-3,dz),q(wide,-3,dz),2.6,"Oak")
    # Individual cool panes contrast with the warm flame light.
    for i in range(-4,5):
        for j in range(8):
            u,z=i*12,13+j*21+(i%2)*10.5
            if z>high+sqrt(wide**2-u*u)-12: continue
            d=[(u-11,z),(u,z-9.7),(u+11,z),(u,z+9.7)]
            panel([q(a,-.8,b) for a,b in d],rng.choice(["Twilight","Dusk","Twilight","Honey" if abs(i)==4 else "Dusk"]))
    block(q(0,-2,-5),(2*wide+23,22,9),"Planks",1.2,angle)


def herald(x,y,z,a,wide,drop,mat,shield=False):
    def q(u,v,h):
        return (x+cos(a)*u-sin(a)*v,y+sin(a)*u+cos(a)*v,z+h)
    w=wide*.5
    edge=[(-w,0),(0,w*.32 if shield else 0),(w,0),(w*.86,-.70*drop),(0,-drop),(-w*.86,-.70*drop)]
    if shield:
        panel([q(u,0,h) for u,h in edge],mat)
        path([q(u,-1,h) for u,h in edge+[edge[0]]],3,"Gold")
    else:
        rod(q(-w-10,0,5),q(w+10,0,5),2.8,"Brass")
        hem=[]
        for j in range(17):
            t=j/16
            u=w*(2*t-1)
            v=2.8*cos(t*tau*3)
            h=-(1-.28*abs(2*t-1))*drop
            hem.append(q(.93*u,v-1,h))
            if j:
                panel([up,q(u,v,3),q(.93*u,v,h),low],mat)
            up,low=q(u,v,3),q(.93*u,v,h)
        path([q(-w,1,3)]+hem+[q(w,1,3)],1.8,"Gold")
        for i in (-1,0,1):
            rod(q(i*w*.72,-2,0),q(i*w*.72,-2,9),2.5,"Gold")
    # Applied, cut-metal lilies with an elongated central petal.
    def badge(vertices):
        panel([q(w*t,-5,-.406*drop+w*h) for t,h in vertices],"Gold")
    badge([(0,.8),(.19,.44),(.055,-.12),(.09,-.42),(0,-.68),(-.09,-.42),(-.055,-.12),(-.19,.44)])
    for s in (-1,1):
        badge([(s*u,h) for u,h in ((.08,-.15),(.21,.17),(.36,.31),(.55,.28),(.65,.11),(.52,-.1),(.48,.07),(.35,.085),(.24,-.025),(.19,-.2))])
        badge([(s*u,h) for u,h in ((.08,-.28),(.19,-.28),(.34,-.43),(.18,-.4))])
    rod(q(-.27*w,-6,-drop*.406-w*.22),q(.27*w,-6,-drop*.406-w*.22),w*.056,"Gold")


def wheel(x,y,z,r,num,ceiling=530):
    def ring(radius,h,thick,material):
        path([(x+cos(tau*j/36)*radius,y+sin(tau*j/36)*radius,z+h) for j in range(37)],thick,material,6)
    ring(r,0,4,"Iron")
    ring(r,11,4,"Iron")
    ring(r*.99,5,1.5,"Brass")
    for i in range(num):
        a=i*tau/num
        u=x+r*cos(a)
        v=y+r*sin(a)
        rod((u,v,z-1),(u,v,z+14),3)
        if not i%2:
            rod((x,y,z),(u,v,z),2.3)
        if i%(num//4)==0:
            aa,bb=Vector((u,v,z+5)),Vector((x,y,z+123))
            rod(aa,bb,1.2)
            for j in range(13):
                disc(aa.lerp(bb,j/13),2.1,4,"Brass",6)
        hanging((u,v,z+12),rng.uniform(10,21),4.6)
    turn((x,y,z-17),[(0,2),(9,8),(23,9),(26,5)],"Brass")
    rod((x,y,z+120),(x,y,ceiling),3)
    if x==398:beam((x,y-180,526),(x,y+180,526),12,12,"Oak")
    lamps.append(((x,y,z-25),545,110,(1,.61,.30)))


def bottle(x,y,z,m):
    turn((x,y,z),[(0,4.1),(1,4.8),(16,4.8),(21,1.9),(27,1.9),(28,2.3)],m,8)
    disc((x,y,z+28),1.7,2.6,"Planks",7)
    if rng.random()<.58:disc((x,y,z+6),4.9,6,"Vellum",8)


def tankard(x,y,z):
    turn((x,y,z),[(0,5.6),(2,6.2),(15,5.2),(16,5.4)],"Oak",10)
    for h in (1,12):disc((x,y,z+h),6.3,1.5,"Brass",10)
    disc((x,y,z+16),5.6,1.4,"Vellum",10)
    path([(x+5,y,z+3),(x+9,y,z+3),(x+9,y,z+13),(x+5,y,z+13)],1.1)


def chair(x,y,a,z=0,small=False):
    def p(u,v,h):
        return (x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a),z+h)
    top=39 if small else 46
    for s in (-1,1):
        for t in (-1,1):
            turn(p(s*16,t*16,0),[(0,3.3),(6,3),(21,1.9),(27,3.6),(top-6,3.5)],"Walnut",8)
        block(p(s*19,-18,top+16),(5,5,62),"Oak",.9,a)
        disc(p(s*19,-18,top+47),3.5,4,"Brass",8)
        block(p(0,s*16,top-11),(35,4,7),"Walnut",.65,a)
    block(p(0,0,top-7),(43,42,6),"Oak",1.4,a)
    block(p(0,0,top-2),(41,40,5),"Leather",1.6,a)
    block(p(0,-19,top+25),(38,5,42),"Oak",1.6,a)
    block(p(0,-16,top+25),(33,6,37),"Leather",1.55,a)
    for s in (-1,1):
        for h in (11,22,33,41):
            rod(p(14*s,-14,top+h),p(14*s,-11,top+h),1.15,"Brass",6)
    block(p(0,-19,top+46),(40,7,7),"Planks",.9,a)


def table(x,y,r,z,m,scale=1.,floor=0):
    turn((x,y,floor),[(0,31),(6,31),(10,22),(14,16),(20,12),(33,18),(47,13),(z-floor-14,19),(z-floor-10,35)],"Walnut",12)
    for h,w in ((floor+8,27),(floor+32,18.5),(z-14,20)):
        disc((x,y,h),w,2,"Brass",12)
    turn((x,y,z-12),[(0,r-6),(2,r-2),(4,r),(9,r),(11,r-2),(12,r-4)],"Oak",48,scale)
    disc((x,y,z-4),r+.25,1.3,"Brass",48,scale)
    disc((x,y,z),r-6,.23,"Gold",48,scale)
    disc((x,y,z+.22),r-7,.35,m,48,scale)
    for j in range(16):
        a=tau*j/16
        disc((x+(r-5)*cos(a),y+(r-5)*scale*sin(a),z),.78,.6,"Gold",6)


def build_mesh(label,edge,data):
    vs,faces,ids,norms,grain=data
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata([v*.01 if isinstance(v,Vector) else Vector(v)*.01 for v in vs],[],faces)
    mesh.update()
    obj=bpy.data.objects.new(label,mesh)
    bpy.context.collection.objects.link(obj)
    slots={name:i for i,name in enumerate(dict.fromkeys(ids))}
    for name in slots:mesh.materials.append(mats[name])
    mesh.polygons.foreach_set('material_index',np.array([slots[i] for i in ids],dtype=np.int32))
    mesh.polygons.foreach_set('use_smooth',np.array(norms,dtype=bool))
    uv=mesh.uv_layers.new(name="Grain")
    indices=np.empty(len(mesh.loops),np.int32)
    mesh.loops.foreach_get("vertex_index",indices)
    points=np.array(vs,dtype=np.float32)
    normal=np.empty(len(faces)*3,np.float32)
    mesh.polygons.foreach_get("normal",normal)
    normal=normal.reshape(-1,3)
    g=np.array(grain,dtype=np.float32)
    u=np.cross(g[:,:3],normal)
    bad=np.linalg.norm(u,axis=1)<.1
    u[bad]=np.cross(normal[bad],np.array([.39,.59,.72]))
    u/=np.maximum(.001,np.linalg.norm(u,axis=1)[:,None])
    v=np.cross(normal,u)
    repeat=np.array([len(i) for i in faces])
    coords=points[indices]
    col=np.sum(coords*np.repeat(u,repeat,axis=0),axis=1)/99+np.repeat(g[:,3],repeat)
    row=np.sum(coords*np.repeat(v,repeat,axis=0),axis=1)/175+np.repeat(g[:,3],repeat)
    uv.data.foreach_set("uv",np.stack([col,row],axis=1).astype(np.float32).ravel())
    bounce=np.full(len(points),.135,np.float32)
    for source,power,sz,tint in lamps:
        d2=np.sum((points-np.array(source,dtype=np.float32))**2,axis=1)
        bounce+=power*11/(d2+sz*sz+370)
    lumen=mesh.uv_layers.new(name="Candlelight")
    lumen.data.foreach_set("uv",np.stack([np.minimum(bounce[indices],1.75),np.full(len(indices),.5)],axis=1).astype(np.float32).ravel())
    mesh.uv_layers.active_index=0
    if edge:
        mod=obj.modifiers.new("Planed edges","BEVEL")
        mod.width=edge*.01
        mod.segments=1
        mod.limit_method="ANGLE"
        mod.angle_limit=.4
        mod.use_clamp_overlap=False
        mod.harden_normals=True
    return obj

