"""Raven watch, caravan and guild clothes on the market gait skeleton. Dimensions in rig metres."""
from math import sin,cos,tau,pi
import bpy
import numpy as np
from mathutils import Vector

def cloth(role):
    colors=[(.15,.056,.026),(.039,.019,.013),(.35,.19,.083),(.85,.49,.117),
            (.14,.205,.265),(.39,.46,.54),(.017,.024,.033),(.63,.5,.31),
            (.47,.22,.116),(.032,.012,.006),(.72,.62,.46),(.21,.061,.036),
            (.028,.077,.235),(.009,.029,.086),(.566,.105,.018),(.021,.235,.29)]
    if role=='Magus':
        colors[12:15]=[(.159,.038,.211),(.038,.014,.055),(.303,.12,.47)]
    if role=='Wayfarer':
        colors[12:15]=[(.12,.166,.082),(.031,.057,.029),(.18,.053,.018)]
    N=1024
    y,x=np.mgrid[:N,:N]
    rng=np.random.default_rng(1120)
    twill=.044*(np.sin(x*1.75+y*1.75)+np.cos(y*2.77-x*1.455))
    mottled=.055*np.sin(x*.05+y*.07)*np.cos(y*.128)+.032*np.cos(x*.163)
    z=np.mod(y,256)
    intensity=(.83+rng.normal(0.,.074,(N,N))+twill+mottled+.12*np.cos((z-190)/75))
    index=(y//256)*4+(x//256)
    metal=(index>=3)&(index<=5)
    intensity[metal]+=np.exp(-((z[metal]-179)/34)**2)*.62
    rgb=np.clip(np.array(colors)[index]*intensity[:,:,None],.001,1.)
    name='Brocade_'+role
    img=bpy.data.images.new(name,width=N,height=N,alpha=False)
    img.pixels.foreach_set(np.dstack((rgb,np.ones((N,N)))).astype('f').ravel())
    img.pack()
    mat=bpy.data.materials.new(name);mat.use_nodes=True
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=.62
    tex=mat.node_tree.nodes.new('ShaderNodeTexImage');tex.image=img
    mat.node_tree.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
    return mat

def costume(rig,source,role):
    verts,faces,weights,uvs=[],[],[],[]
    guard=role=='Guard'
    wizard=role=='Magus'
    def surface(bone,material,rows,n=16,fold=0.):
        start=len(verts)
        for z,rx,ry,x,y,*rest in rows:
            for i in range(n):
                a=tau*i/n
                d=1.+fold*sin(8*a)
                verts.append((x+rx*sin(a)*d,z+(rest[0]*cos(a) if rest else 0.),-y+ry*cos(a)*d))
                weights.append(bone if isinstance(bone,str) else bone(z))
        def uv(a,b):return ((material%4+.03+.94*a)*.25,(material//4+.03+.94*b)*.25)
        last=len(rows)-1
        for j in range(last):
            for i in range(n):
                a=start+j*n+i;b=start+j*n+(i+1)%n
                faces.append((a,b,b+n,a+n))
                u=i/n;v=(i+1)/n;y=j/last;w=(j+1)/last
                uvs.extend((uv(u,y),uv(v,y),uv(v,w),uv(u,w)))
        for j in (0,last):
            seq=list(range(start+j*n,start+(j+1)*n))
            if not j:seq.reverse()
            faces.append(seq)
            uvs.extend(uv(.5+.45*cos(i*tau/n),.5+.45*sin(i*tau/n)) for i in seq)
    def oval(j,m,x,y,z,rx,ry,rz,n=12):
        surface(j,m,[(z+sin(t*.49)*rz,rx*cos(t*.49),ry*cos(t*.49),x,y) for t in range(-3,4)],n)
    def band(j,m,x,y,z,w,d,h):
        surface(j,m,[(z+t*h,w*s,d*s,x,y)for t,s in ((-.5,.97),(-.34,1),(.34,1),(.5,.97))])
    def torso(z):
        if z<.69:return 'Pelvis'
        return 'Spine' if z<.816 else 'Chest'
    # Bloused wool, quilted tunic and a shaped split hem.
    surface(torso,12,[(.502,.15,.123,0,0,-.026),(.575,.14,.1,0,0),(.651,.122,.097,0,.003),
        (.712,.115,.085,0,0),(.757,.115,.087,0,0),(.825,.133,.099,0,0),
        (.9,.153,.105,0,.002),(.946,.152,.078,0,0),(.972,.053,.058,0,.002)],32,.034)
    surface('Pelvis',3,[(.50,.153,.126,0,0,-.026),(.511,.152,.126,0,0,-.025)],32,.034)
    band('Pelvis',1,0,0,.679,.132,.103,.061)
    for z in [.658,.70]:band('Pelvis',2,0,0,z,.1325,.1035,.005)
    oval('Pelvis',3,0,-.104,.678,.027,.005,.022)
    oval('Pelvis',15,0,-.110,.678,.013,.004,.012)
    for i in (-1,1):
        oval('Pelvis',0,i*.111,-.075,.631,.048,.026,.055)
        oval('Pelvis',2,i*.111,-.091,.653,.048,.015,.027)
        oval('Pelvis',3,i*.111,-.104,.641,.007,.004,.007)
    if not wizard:
        for j in range(10):
            x=.116-.022*j
            oval(torso(.72+j*.024),0,x,-.099+abs(x)*.32,.72+j*.024,.025,.008,.026,8)
    for s,suffix in ((1,'_L'),(-1,'_R')):
        leg,shin,foot,arm,fore,hand=[a+suffix for a in ('Thigh','Shin','Foot','UpperArm','Forearm','Hand')]
        surface(leg,13,[(.31,.049,.049,.071*s,-.01),(.386,.061,.061,.070*s,0),(.483,.067,.071,.064*s,0),(.605,.072,.082,.062*s,0)])
        surface(shin,1,[(.058,.038,.045,.079*s,.006),(.095,.037,.043,.079*s,.009),(.20,.049,.05,.077*s,.01),(.277,.055,.059,.074*s,.004),(.352,.049,.05,.071*s,-.009)])
        oval(foot,1,.079*s,-.028,.046,.043,.084,.049)
        band(foot,6,.079*s,-.028,.014,.045,.086,.018)
        for z in (.121,.259,.29):band(shin,0,.077*s,.004,z,.054 if z>.2 else .043,.061 if z>.2 else .051,.016)
        oval(shin,4 if guard else 0,.071*s,-.032,.342,.053,.049,.064)
        if guard:
            surface(shin,4,[(.096,.041,.05,.079*s,0),(.227,.052,.066,.077*s,0),(.3,.058,.069,.074*s,.001)])
            band(shin,3,.074*s,.001,.3,.059,.07,.011)
        # Overlapping sleeve rolls, fitted vambraces and fingered gauntlets.
        surface(arm,12,[(.77,.043,.049,s*.154,0),(.815,.05,.052,s*.147,0),(.89,.058,.06,s*.128,0),(.95,.066,.064,s*.111,.004),(.968,.035,.045,s*.103,.004)])
        surface(fore,4 if guard else 0,[(.613,.032,.037,s*.222,-.013),(.665,.035,.041,s*.207,-.011),(.747,.049,.05,s*.172,-.004),(.793,.046,.05,s*.152,0)])
        for z,x,r in [(.646,.213,.039),(.753,.17,.051)]:
            band(fore,3 if guard else 2,x*s,-.01,z,r,r+.006,.014)
        oval(hand,1,.222*s,-.016,.607,.03,.035,.047)
        for i in range(4):oval(hand,1,.217*s,-.037+i*.015,.571,.016,.009,.032-(i==3)*.009,8)
        oval(hand,0,.204*s,-.046,.601,.014,.013,.024,8)
        for k in range(3):
            z=.882+k*.029;x=(.142-k*.011)*s;r=.073-k*.003
            band(arm,4 if guard else 13,x,.006,z,r,.083,.043)
            band(arm,3 if guard else 2,x,.006,z-.017,r+.002,.084,.007)
        oval(arm,5 if guard else 12,.12*s,.006,.956,.071,.079,.04)
    band('Neck',6,0,0,.987,.057,.055,.12)
    if guard:
        surface('Head',4,[(.983,.061,.067,0,-.007),(1.022,.075,.084,0,0),(1.081,.078,.088,0,0),(1.12,.072,.08,0,0),(1.15,.05,.056,0,0),(1.169,.012,.012,0,0)],24)
        band('Head',3,0,0,1.094,.081,.092,.013)
        band('Head',6,0,0,1.066,.080,.09,.027)
        oval('Head',3,0,-.088,1.063,.009,.007,.054)
        for i in [-3,-2,-1,1,2,3]:
            oval('Head',6,.012*i,-.086+abs(i)*.002,1.024,.0028,.004,.016,8)
        for z in (.83,.879,.928):
            oval('Chest',3,0,-.113,z,.012,.006,.013)
        for side in (-1,1):
            for j in range(6):oval('Chest',3,side*(.009+j*.009),-.11+.002*j,.843+.010*j,.008,.005,.016,8)
        # Fitted scabbard and brass chape.
        surface('Pelvis',1,[(.304,.014,.015,.159,.155),(.68,.022,.028,.142,-.019)])
        band('Pelvis',3,.158,.152,.314,.017,.019,.033)
        band('Pelvis',3,.143,-.018,.68,.031,.063,.014)
        surface('Pelvis',0,[(.686,.014,.014,.142,-.019),(.785,.012,.012,.14,-.066)])
        oval('Pelvis',3,.14,-.066,.79,.019,.019,.019)
    else:
        # Caravan traveller and scholar wear a deep cowl with a face inset.
        surface('Head',12,[(.954,.102,.097,0,.019),(.99,.081,.08,0,.012),(1.057,.089,.084,0,.011),(1.138,.085,.104,0,.007),(1.177,.05,.066,0,.038),(1.19,.018,.023,0,.079)],24,.028)
        oval('Head',13,0,-.052,1.053,.076,.055,.089,20)
        oval('Head',8,0,-.062,1.05,.064,.051,.075,24)
        hair=9 if wizard else 0
        for s in (-1,1):
            oval('Head',9,.023*s,-.113,1.07,.018,.003,.004)
            oval('Head',10,.023*s,-.11,1.058,.011,.003,.004)
            oval('Head',9,.022*s,-.113,1.058,.004,.002,.004)
            oval('Head',hair,.012*s,-.119,1.028,.017,.009,.006)
        oval('Head',8,0,-.114,1.045,.009,.012,.018)
        for j in range(-4,5):
            oval('Head',hair,j*.011,-.096+abs(j)*.005,.986+abs(j)*.004,.021,.025,(.075 if wizard else .041)-abs(j)*.002)
        for i in range(3):
            band('Chest',13 if i%2 else 12,0,0,.931+i*.017,.158-i*.021,.109-i*.006,.028)
        oval('Chest',3,0,-.114,.913,.022,.01,.026)
        oval('Chest',15,0,-.122,.913,.013,.007,.017)
        if wizard:
            surface(torso,13,[(.29,.154,.132,0,.026),(.492,.166,.134,0,0),(.64,.132,.103,0,0)],32,.028)
            band('Pelvis',3,0,.026,.297,.16,.139,.017)
        else:
            oval('Chest',0,0,.138,.806,.142,.09,.161)
            band('Chest',2,0,.145,.895,.15,.091,.065)
    me=bpy.data.meshes.new("Fair_"+role)
    me.from_pydata(verts,[],faces);me.update()
    uv=me.uv_layers.new(name='UVMap')
    uv.data.foreach_set('uv',np.array(uvs,np.float32).ravel())
    for p in me.polygons:p.use_smooth=len(p.vertices)==4
    me.materials.append(cloth(role))
    ob=bpy.data.objects.new(me.name,me);bpy.context.collection.objects.link(ob)
    ob.parent=rig;ob.matrix_basis=source.matrix_basis.copy()
    for bone in rig.data.bones:
        group=ob.vertex_groups.new(name=bone.name)
        ids=[i for i,w in enumerate(weights) if w==bone.name]
        if ids:group.add(ids,1.,'REPLACE')
    assert all(v.groups for v in me.vertices)
    mod=ob.modifiers.new('Market rig','ARMATURE');mod.object=rig
    return ob
