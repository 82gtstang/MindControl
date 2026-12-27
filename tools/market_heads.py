"""Anatomical heads in the local frame of the Ravenshollow service skeleton.
The portrait atlas is sampled only for albedo. Skull, facial planes, raised
hair locks, ears and nape are geometry. UV1 holds closed eyelid coordinates.
"""
import bpy
from math import sin,cos,exp,sqrt,pi,tau
from pathlib import Path
import random

# quadrant, centreline, pupils (left/right), nose, lips, chin, head width, height
ROLES={
 'Guard':(0,321,(237,241),(407,241),345,419,556,1.00,1.00),
 'Wayfarer':(1,319,(232,246),(403,247),348,416,579,1.035,.995),
 'Magus':(2,326,(242,247),(417,247),361,439,582,.975,1.02),
 'Ranger':(3,327,(243,247),(416,247),350,430,577,.97,1.007),
}
def clamp(x,lo,hi):return max(lo,min(hi,x))
def smooth(x):
    t=clamp(x,0.,1.)
    return t*t*(3.-2.*t)
def gauss(x):return exp(-x*x)

# Cross sections in the front, sagittal and occipital planes. Units are mm in
# the bind skeleton. Row positions correspond to landmarks on the first face.
sections=[
 (-72,2,3,-3),(-65,18,21,-21),(-46,33,41,-42),(-14,44,54,-55),
 (29,51,62,-65),(85,54.5,66,-70),(148,55,67.5,-73),
 (198,54,68,-73.5),(219,54,67,-73),(244,54.5,65,-72),
 (278,55.2,67,-70),(318,54,68,-66),(351,52.4,68,-60),
 (386,51.6,68,-53),(419,50.1,68,-44),(453,46.5,67,-32),
 (478,43,66,-21),(505,37,67,-6),(528,31,67,10),(544,25,65,20),
 (556,16,61,31),(561,3,50,43)]
def interpolate(rows,y):
    i=next((k for k in range(1,len(rows)) if y<=rows[k][0]),len(rows)-1)
    a,b,c,d=rows[max(0,i-2)],rows[i-1],rows[i],rows[min(i+1,len(rows)-1)]
    h=c[0]-b[0];t=clamp((y-b[0])/h,0.,1.)
    def part(j):
        u=(c[j]-a[j])/(c[0]-a[0]); v=(d[j]-b[j])/(d[0]-b[0])
        return b[j]+(c[j]-b[j])*smooth(t)+h*t*(1.-t)*(u*(1.-t)-v*t)
    return tuple(part(j)for j in range(1,len(b)))

def build_head(body,role):
    cell,cx,L,R,nose,mouth,chin,width,stretch=ROLES[role]
    rng=random.Random(4351+cell)
    grey=role=='Magus'
    longbeard=role in ('Magus','Ranger','Wayfarer')
    ox=627*(cell%2);oy=627*(cell//2)
    vertices=[];faces=[];maps=[];closed=[];weights=[]
    def uv(x,y):
        return ((ox+clamp(x,5,622))/1254,1.-(oy+clamp(y,5,622))/1254)
    def vertex(x,y,z,u,v,b=1.,eyelid=False):
        vertices.append((x*.001*width,1.061+(y-1.061)*stretch,z*.001))
        maps.append(uv(u,v))
        shut=v
        if eyelid:
            ex,ey=L if u<cx else R
            dx=abs(u-ex)/43.
            if dx<1. and abs(v-ey)<32.:
                # Remap the upper lid over the iris, keeping the canthi fixed.
                edge=(1.-dx*dx)**.68
                height=v-ey
                seam=7.*edge-1.5
                w=smooth((32.-abs(height))/12.)*smooth((1.-dx)/.22)
                dest=ey+(-15.*edge+min(0.,height-seam)*.45 if height<seam else 13.*edge+(height-seam)*.65)
                shut=v+(dest-v)*w
        closed.append(uv(u,shut))
        weights.append(b)
        return len(vertices)-1
    def bridge(r1,r2):
        for i in range(len(r1)):
            j=(i+1)%len(r1)
            faces.append((r1[i],r2[i],r2[j],r1[j]))
    def sample(a,t):
        rx,front,rear=interpolate(sections,t)
        c=cos(a);s=sin(a)
        centre=.5*(front+rear)
        x=s*rx
        z=centre+(front-centre)*c
        # Increase brow and zygomatic width relative to the jaw.
        m=gauss((t-291)/132.)
        z+=s*s*c*(21.+m*7.) if c>0 else 0.
        p=x/.267
        q=abs(p)
        if c>0:
            def g(px,py,sx,sy):return gauss((q-px)/sx)*gauss((t-py)/sy)
            relief=(4.1*g(79,205,71,25)-6.65*g(85,240,57,28)
                +3.55*g(87,244,30,16)+3.6*g(108,293,53,40)
                +1.9*g(16,228,33,36)+9.2*g(0,295,27,65)
                +10.4*g(0,330,32,25)+6.8*g(32,341,15,13)
                -2.6*g(27,350,12,6)+3.4*g(0,351,10,14)
                -1.35*g(0,382,9,22)+2.5*g(0,407,64,18)
                +2.7*g(0,429,50,12)-1.95*g(0,419,71,4)
                -1.6*g(0,455,44,13)+2.2*g(0,500,56,38)
                -2.3*g(59+(t-370)*.45,378,11,41)-2.6*g(148,374,42,52))
            z+=relief*smooth(c*2.2)
            if longbeard:z+=(3.+cell*.75)*g(0,506,170,65)
        # The underside rises into the neck behind the jaw, even in profile.
        y=1.061-(t-241.)*.000266+(.019 if longbeard else .021)*smooth((t-396)/157.)*smooth((1.-c)*.92)
        y-=.003*smooth((t-424)/115.)*longbeard
        y+=.0038*smooth((t-500.)/61.)
        y-=.007*gauss((t-456.)/80.)*(1.-max(0.,c))
        y+=(1.-c)*.002*gauss((t-450.)/72.)
        # Blend the overhanging beard underside into a single plane at its tip.
        w=smooth((t-535.)/26.)
        y=y*(1.-w)+w*(.989 if longbeard else .993)
        return x,y,z
    landmarks=[(-75,3),(40,43),(150,149),(241,(L[1]+R[1])*.5),
               (345,nose),(419,mouth),(556,chin),(567,chin+2)]
    def skin(a,t):
        x,y,z=sample(a,t)
        c=cos(a);s=sin(a)
        v,=interpolate(landmarks,t)
        # Preserve the eyes and mouth in projected coordinates. Tuck side UVs
        # into sideburn and hair swatches where no profile photo is available.

        p=x/.267
        p*=((R[0]-cx) if p>0 else (cx-L[0]))/85.
        p+=5.*s*gauss((t-203)/85.)*smooth((abs(p)-100.)/55.)
        limit=172.-15.*smooth((t-398.)/100.)+12.*gauss((t-152.)/82.)
        # Compress the outer face into the temple, then wrap to the sideburn.
        q=abs(p)
        wrap=118.+(limit-118.)*(1.-exp(-(q-118.)/(limit-118.))) if q>118. else q
        u=cx+(-1. if p<0 else 1.)*wrap
        if c<.55:
            # Continue each hair or beard colour around the side of the head.
            # Split the chart behind each ear to avoid pulling forehead and
            # jaw texels right around the back of the skull.
            a1=abs((a+pi)%tau-pi)
            ext=smooth((.55-c)/.38)
            if t>347.:
                spot=(143.,135.,145.,141.)[cell]
                f=smooth((t-347.)/76.)
                span=(149.-40.*f)*(1.-.56*smooth((t-453.)/83.))
                spot=spot*(1.-f)+span*f
                u=u*(1.-ext)+(cx+(1. if s>=0. else -1.)*(spot+22.*sin(7.1*a1+t*.004)))*ext
                v=v*(1.-ext)+(v+(chin-v)*.33*f)*ext
            else:
                u=u*(1.-ext)+(cx+s*(165.+13.*cos(7.1*a1)))*ext
        if c<-.065:
            u=cx+sin(a)*126.
            v=10.+.053*(t+70.)+13.*sin(4.*a)**2
        return vertex(x,y,z,u,v,1.,c>.4)
    N=80
    rows=sorted(set(list(range(-72,199,9))+list(range(198,460,5))+list(range(458,560,7))+[561]))
    prev=None
    for t in rows:
        row=[skin(i*tau/N,t)for i in range(N)]
        if prev is not None:bridge(prev,row)
        else:faces.append(tuple(row))
        prev=row
    faces.append(tuple(reversed(row)))
    # Collar and a two-bone neck blended into the base of the skull.
    prev=None
    for h,r,d,f,b in [(1.048,42.,44.,-9.,1.),(1.017,39.,47.,-5.,.78),(.999,36.,46.,-4.,.36),(.977,39.,42.,-8.,0.),(.963,42.,40.,-12.,0.)]:
        row=[]
        for j in range(40):
            a=tau*j/40.
            row.append(vertex(r*sin(a),h,d*cos(a)+f,cx+sin(a)*124.,604.-cos(a)*7.,b))
        if prev:bridge(prev,row)
        prev=row
    # Sculpted ear lobes with helix, inner fold and recessed concha.
    for sign in (-1,1):
        prev=None
        for r,d in [(0.06,-5.),(.70,-4.),(1.,0.),(.91,3.),(.79,3.5),(.57,.2),(.41,1.3),(.2,-.5),(.03,0.)]:
            row=[]
            for k in range(24):
                a=tau*k/24
                horizontal=r*cos(a)*sign
                high=r*sin(a)
                x=(55.+horizontal*(7.25+high*1.3)+high*1.65+.6*d)*sign
                u=(cx+sign*(194.+horizontal*19.))
                v=313.-high*59.
                row.append(vertex(x,1.043+.0205*high,-.1-6.*horizontal-2.*high+d,u,v))
            if prev:bridge(row,prev)
            else:faces.append(tuple(reversed(row)))
            prev=row
        faces.append(tuple(prev))
    # Overlap layers of swept hair along the hairline, around the ears
    # and down to the occipital ridge, breaking up the silhouette.
    line=[71,69,41,83][cell]
    def border(a):
        c=cos(a)
        return (line+11*sin(5*a+.3)+5*sin(11*a)+173*smooth((.83-c)/.62)
                +153*smooth((.12-c)/.80)-47*gauss((c-.46)/.17))
    def hair(a,t,dist,u,v):
        x,y,z=sample(a,t)
        ny=clamp((130.-t)/199.,-.35,1.)
        e=sqrt(max(0.,1.-ny**2))
        return vertex(x+dist*sin(a)*e,y+.001*ny*dist,z+dist*cos(a)*e,u,v)
    for layer,n in enumerate([71,67,65]):
        for j in range(n):
            a=(j+.16*rng.random()+.14*layer)*tau/n
            end=border(a)
            t0=([-68,-39,-9][layer]+(end-line)*[.05,.28,.62][layer])
            t1=end-[.49,.25,0.][layer]*(end+6.)+rng.uniform(-6.,8.)
            w=tau/n*rng.uniform(.43,.82)
            height=rng.uniform(1.4,4.25)*[.85,.87,1.3,1.48][cell]
            sweep=[.18,.069,-.38,.34][cell]*rng.uniform(.56,1.27)
            mid=cx+rng.uniform(-136.,136.)
            prev=None
            for k in range(7):
                q=k/6
                t=t0+q*(t1-t0)
                row=[]
                for side in [-1.,0.,1.]:
                    a1=a+sweep*(1.-q)+w*side*(.15+.85*sin(pi*q)**.65)+.035*sin(q*6.28+a*4)
                    d=-.75+(height+1.5)*sin(pi*q)**.7*(1.-.64*abs(side))
                    if cell==1:d+=.9*sin(12.*q)
                    row.append(hair(a1,t,d,mid+side*8.,6.+q*(29. if grey else 44.)))
                if prev:
                    for k2 in range(2):
                        faces.append((prev[k2],row[k2],row[k2+1],prev[k2+1]))
                prev=row
    # Short, tapered sideburns and beard tufts are confined to the jaw.
    # Their bases continue under the ears. The tips turn under the mandible.
    for side in (-1.,1.):
        for k in range(26):
            theta=side*(1.254+.014*k)
            t1=(355. if longbeard else 316.)-48.*gauss((abs(theta)-1.45)/.15)
            if abs(theta)>1.5:t1=418.
            start=173.+rng.uniform(-21.,26.)
            u0=cx+side*rng.uniform(91.,157.)
            prev=None
            for n in range(7):
                w=n/6.
                t=start+(t1-start)*w
                row=[]
                for dx in (-1,0,1):
                    a1=theta-.06*side*sin(pi*w)+dx*.034*(1.-.89*w**4)
                    d=-.4+(1.37-.85*abs(dx))*sin(pi*w)**.5
                    row.append(hair(a1,t,d,u0+dx*6.,9.+w*32.))
                if prev:
                    for j in (0,1):faces.append((prev[j],row[j],row[j+1],prev[j+1]))
                prev=row
        if longbeard:
            for k in range(47):
                theta=side*(.85+.89*k/47.)
                start=374.+58.*cos(theta*1.42)+rng.uniform(-15.,17.)
                end=499.+17.*cos(theta)+rng.uniform(-11.,9.)
                u0=cx+side*rng.uniform(57.,91.)
                prev=None
                for n in range(7):
                    w=n/6.
                    t=start+(end-start)*w
                    row=[]
                    for dx in (-1,0,1):
                        a1=theta+side*(.17-.31*w)+dx*.036*(1.-.89*w**5)
                        d=-.4+(.52+1.3*(1.-abs(dx)))*sin(pi*w)**.7
                        row.append(hair(a1,t,d,u0+dx*4.,(399. if cell==1 else 434.)+w*54.))
                    if prev:
                        for j in (0,1):faces.append((prev[j],row[j],row[j+1],prev[j+1]))
                    prev=row
    # Build the facial section on its own, then keep one skinned UE mesh.
    me=bpy.data.meshes.new('Head_'+role)
    me.from_pydata(vertices,[],faces);me.update()
    for poly in me.polygons:poly.use_smooth=True
    for name,data in [('UVMap',maps),('Lid',closed)]:
        layer=me.uv_layers.new(name=name)
        for loop in me.loops:layer.data[loop.index].uv=data[loop.vertex_index]
    me.uv_layers.active_index=0
    me.uv_layers[0].active_render=True
    mat=bpy.data.materials.new('Visage_'+role)
    mat.use_nodes=True
    tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image=bpy.data.images.load(str(Path(__file__).resolve().parents[1]/'assets/market/Visages.jpg'),check_existing=True)
    bs=mat.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=.62
    if 'Specular IOR Level' in bs.inputs:bs.inputs['Specular IOR Level'].default_value=.26
    mat.node_tree.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
    me.materials.append(mat)
    ob=bpy.data.objects.new(me.name,me);bpy.context.collection.objects.link(ob)
    ob.parent=body.parent;ob.matrix_basis=body.matrix_basis.copy()
    face=ob.vertex_groups.new(name='Head')
    neck=ob.vertex_groups.new(name='Neck')
    for w in set(weights):
        ids=[i for i,v in enumerate(weights)if v==w]
        if w:face.add(ids,w,'REPLACE')
        if w<1:neck.add(ids,1.-w,'REPLACE')
    body.data.uv_layers[0].name='UVMap'
    body.data.uv_layers.new(name='Lid',do_init=True)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active=body
    ob.select_set(True);body.select_set(True)
    bpy.ops.object.join()
    body.data.uv_layers.active_index=0;body.data.uv_layers[0].active_render=True
    return body
