"""Small-scale modelling in metres. Works on complete, isolated primitives.

Every primitive remembers its first point while the inventory separates the
items. A replacement never crosses an item boundary and never changes a UE
collision proxy. Flat cuts, caps and bevels retain their sharp seams.
"""
from array import array
from math import sin,cos,tau,pi,sqrt
from mathutils import Vector
from functools import lru_cache
import random
import period_joinery

_parts={}
_smooth={}
def mark(verts,faces,shape):
    # All three constructors create fresh tuples. Retain the first one to
    # avoid ID reuse if part of a case is removed by the inventory pass.
    _parts[id(verts[0])]=(verts[0],shape,len(verts),len(faces))

def projection(nx,ny,nz):
    """Inverse X/Y swizzle. Split smooth vertices at the UV projection seam."""
    a,b,c=abs(ny),abs(nx),abs(nz)
    return 2 if c+.0001>=max(a,b) else 0 if a+.0001>=b else 1

class stream:
    """The projection plane participates only in deduplication, not in RH01."""
    def __init__(self,verts):self.verts=verts
    def __iter__(self):return (row[:10] for row in self.verts)
    def __len__(self):return len(self.verts)

def normals(name,mesh):
    mask=_smooth.get(name)
    if not mask:return None
    assert len(mesh.polygons)==len(mask), (name,len(mesh.polygons),len(mask))
    mesh.polygons.foreach_set('use_smooth',mask)
    mesh.update()
    out=array('f',[0.])* (3*len(mesh.loops))
    mesh.corner_normals.foreach_get('vector',out)
    return out

@lru_cache(None)
def circle(n):return tuple((cos(tau*i/n),sin(tau*i/n)) for i in range(n))

class Sculpt:
    def __init__(self,name,level):
        self.points=[]; self.faces=[]; self.mats=[]; self.smooth=bytearray()
        self.name=name.lower()
        self.level=level
        self.item=name.startswith('Items | ')
        self.num=name[8:13] if self.item else ''
        self.rng=random.Random(name)
        self.seed=self.rng.uniform(0,tau)

    def patch(self,pts,faces,m,smooth=True):
        base=len(self.points)
        self.points.extend(pts)
        start=len(self.faces)
        self.faces.extend(tuple(base+k for k in f) for f in faces)
        n=len(self.faces)-start
        self.mats.extend([m]*n)
        self.smooth.extend(bytes((smooth,))*n)

    def rings(self,rows,m,cap=True,smooth=True):
        """Stitch consecutive cross-sections, preserving hard caps."""
        n=len(rows[0]); nf=len(rows)
        self.patch((p for row in rows for p in row),
                   ((j+i,j+(i+1)%n,j+(i+1)%n+n,j+i+n)
                    for j in range(0,(nf-1)*n,n) for i in range(n)),m,smooth)
        if cap:
            end=len(self.points); start=end-n*nf
            self.faces += [tuple(reversed(range(start,start+n))),tuple(range(end-n,end))]
            self.mats.extend((m,m))
            self.smooth.extend((0,0))

    def rod(self,m,a,b,r,n=8,tip=None,profile=None):
        t=b-a
        if t.length<.00001:return
        o=t.normalized()
        u=Vector((1.,0.,0.)) if abs(o.z)>.999999 else Vector((-o.y,o.x,0.)).normalized()
        v=o.cross(u)
        if tip is None:tip=r
        if profile is None:profile=((0,r),(1,max(tip,.00015)))
        radial=[u*c+v*s for c,s in circle(n)]
        rows=[]
        for frac,radius in profile:
            p=a+t*frac
            rows.append([tuple(p+dir*radius) for dir in radial])
        self.rings(rows,m)

    def ellipsoid(self,m,x,y,z,rx,ry,rz,n,h,kind='round'):
        rows=[]
        for j in range(h+1):
            q=(j/h-.5)*pi
            t=sin(q); r=max(.012,cos(q))
            row=[]
            for i,(c,s) in enumerate(circle(n)):
                a=i*tau/n
                R,H=r,t
                if kind=='fruit':
                    R*=1+.119*t+.021*cos(5*a)*t*t
                    H=t*.966-max(0,t)**16*.21+max(0,-t)**16*.075
                elif kind=='loaf':
                    R*=1+.031*sin(3*a+z*12)+.019*cos(7*a+t*4)
                    H=max(-.71,t)+.035*cos(a*4+t*3)*r
                elif kind=='plump':
                    R=r**.64
                    H=(1 if t>0 else -1)*abs(t)**.52
                row.append((x+rx*c*R,y+ry*s*R,z+rz*H))
            rows.append(row)
        self.rings(rows,m)

    def leaf(self,m,a,b,w,lift,frill=0):
        # A bent rib with rolled edges. Closed underside prevents backface
        # loss on single-sided mobile materials.
        side=b-a
        u=Vector((-side.y,side.x,0.)).normalized()*w
        pts=[tuple(a)]
        for k,width in ((.31,.89),(.63,1.)):
            center=a+side*k;center.z+=lift
            for d in (-1,0,1):
                p=center+u*(d*width)
                p.z+=w*(.188 if d==0 else -.11+frill*sin(k*17+d))
                pts.append(tuple(p))
        pts.append(tuple(b))
        faces=[(0,1,2),(0,2,3),(1,4,5,2),(2,5,6,3),(4,7,5),(5,7,6)]
        self.patch(pts,faces,m)
        self.patch(pts,(f[::-1] for f in faces),m)

    def spray(self,p,r,large=False,ivy=False):
        n=21 if large else 4 if ivy else 5
        rand=self.rng.uniform
        colors=('1c4220','36572b','567934','47652b','73933b','314e24')
        for j in range(n):
            a=j*2.39996+self.seed
            H=rand(-.74,.78) if large else rand(-.58,.61)
            radius=rand(.82,1.24)
            dir=Vector((cos(a)*r.x*radius,sin(a)*r.y*radius,H*r.z*1.26))
            stem=p+dir*.36 if large else p
            tip=p+dir
            if large:
                self.rod('36502c',p,stem,.022*r.x,4,.01*r.x)
            self.leaf(self.rng.choice(colors),stem,tip,
                      min(r.x,r.y)*(.229 if large else .41),r.z*rand(.06,.26),.127 if ivy else .03)

    def bloom(self,m,p,r,small=False):
        # Petal bowls around a raised heart, tilted with the stem.
        dark=self.rng.choice(('6d1525','8e263a','933844'))
        scarlet=m in ('wine','rose','apple','red','velvet','garnet','damask','ruby')
        petals=(dark,'bd4251','de6263') if scarlet else ('e9b7a1','f5d9bd','f9ebcd') if m in ('peach','white','linen','ivory','pearl') else (m,m,'cca7ce')
        turn=self.rng.uniform(0,tau)
        normal=Vector((.48*cos(turn),.48*sin(turn),.85)).normalized()
        t=Vector((-sin(turn),cos(turn),0))
        u=normal.cross(t)
        num=6 if small else 10
        for i in range(num):
            a=i*2.4+turn
            d=cos(a)*t+sin(a)*u
            side=-sin(a)*t+cos(a)*u
            factor=1. if i<6 else .65
            pts=[]
            for L,w,h in ((.04,.076,-.43),(.54,.37,-.05),(1.,.32,.29)):
                for k in (-1,0,1):
                    q=p+(d*((L-.092*abs(k))*factor)+side*k*w+normal*(h+.115*abs(k)+.45*(1-factor)+.064*cos(i)))*r
                    pts.append(tuple(q))
            faces=[(0,3,4,1),(1,4,5,2),(3,6,7,4),(4,7,8,5)]
            c=petals[(2 if i<6 else 0) if i%3 else 1]
            self.patch(pts,faces,c);self.patch(pts,(f[::-1] for f in faces),c)
        self.rod('d39535' if not scarlet else dark,p-normal*r*.29,p+normal*r*.24,r*.199,6,r*.156)

    def flame(self,m,a,b,r):
        # Teardrop wick and a second, wind-bent tongue on large fires.
        t=b-a
        bend=self.rng.uniform(-.62,.62)
        for j in range(2 if r>.066 and m=='flame' else 1):
            rows=[]
            for f,w in ((0,.21),(.17,.73),(.36,.77),(.65,.40),(.82,.20),(1.,.009)):
                p=a+t*f*(1.-j*.242)
                p.x+=r*(bend*f+.244*sin(tau*f+j)+j*.69)
                p.y+=r*(.19*sin(pi*f)-.25*j)
                rows.append([(p.x+r*w*c*(1-.31*j),p.y+r*w*s*(.77-.28*j),p.z) for c,s in circle(7)])
            self.rings(rows,'fireglass' if j else m)
        if r<.05 and m=='flame':self.rod('coal',a-t*.15,a+t*.14,r*.092,5,r*.078)

    def ball(self,m,x,y,z,rx,ry,rz,n,h):
        code=self.num
        p=Vector((x,y,z)); r=Vector((rx,ry,rz)); radius=max(rx,ry,rz)
        garden=(self.level in (3,5,8,13) or code in ('06-16','10-21','12-19','14-08','14-17','16-06','16-20')
                or 'flower' in self.name or 'blossom' in self.name or 'citron' in self.name or
                'caravel 3' in self.name or 'scriptorium' in self.name or 'nook' in self.name or 'apothecary' in self.name)
        tree=any(word in self.name for word in ('tree','citrus','potted','reception room'))
        if garden and m in ('sage','leaf','boxwood','green','laurel','moss','fern') and (
                 self.level!=3 or code in ('03-25','03-30','03-02','03-16','03-35') or rz>rx*1.34):
            if code=='03-16':
                self.ellipsoid('759032',x,y,z,rx,ry,rz,10,7,'fruit')
                self.leaf('46662c',p+Vector((0,0,rz)),p+Vector((rx*.88,ry*.37,rz*.72)),rx*.239,rz*.192)
            elif code=='03-35':
                self.spray(p,r,False,True)
            else:
                self.spray(p,r,radius>.206,code=='06-16')
            return
        if garden and m in ('peach','apple','ivory','rose','garnet','red','wine','white','linen',
                             'damask','#b98bd4','#a057a5','lilac','pearl','mauve','iris','velvet') and (
                 code in ('03-02','03-30','05-17','05-25','10-21','12-19','13-08','13-12','16-06') or
                 self.level==5 and m in ('peach','apple','ivory') and rx<.103 or
                 self.level==3 and m in ('peach','ivory') and 'orchard fruit' in self.name or
                 self.level==8 and not tree or 'caravel 3' in self.name or 'flower' in self.name or
                 'centrepiece' in self.name or self.level==13 and m in ('iris','linen') and 'orange trees' in self.name):
            self.bloom(m,p,max(rx,ry)*1.25,code in ('05-10','05-25','13-12','10-21','12-19') or not self.item)
            return
        fruit=(m=='citron' or tree and m in ('bread','ed8c18','peach') or
               m in ('red','green','wine','sage','wheat','bread') and any(word in self.name for word in
                    ('fruit bowl','apple basket','fruit dish','fresh produce','market crate','fruits and trenchers')))
        if fruit and max(rx,ry)<min(rx,ry)*1.45:
            color='e97213' if m=='peach' else 'b7221e' if m=='red' else '698725' if m=='green' else m
            self.ellipsoid(color,x,y,z,rx,ry,rz,10,7,'fruit')
            t=p+Vector((rx*.117,ry*.066,rz*1.326))
            self.rod('oak',p+Vector((0.,0.,rz*.687)),t,rx*.048,5,rx*.037)
            angle=self.rng.uniform(0,tau)
            self.leaf('476320',t-Vector((0,0,.224*rz)),t+Vector((rx*cos(angle),ry*sin(angle),-.284*rz)),rx*.214,rz*.089)
            return
        food=(self.level==3 or self.level==16 and not 'lute' in self.name or code=='14-11')
        if food and m=='bread' and code!='03-19':
            self.ellipsoid('b76429',x,y,z,rx,ry,rz,16,10,'loaf')
            # Golden baked edges of three scores across the crown.
            for j in (-1,0,1):
                pts=[]
                for k in range(7):
                    v=(k-3)*.202
                    for s in (-1,1):
                        u=.412*j+.212*v+s*.053*cos(2.4*v)
                        pts.append((x+rx*u,y+ry*v,z+rz*(sqrt(max(.001,1-u*u-v*v))+.011)))
                self.patch(pts,[(i,i+1,i+3,i+2) for i in range(0,12,2)],'eeb67b')
            return
        if m in ('ruby','jade','sapphire','garnet','citrine','cabochon','rubyglass') and radius<.24 and self.level>=12:
            # Step-cut facets with a flat table.
            rows=[[(x+rx*r*c,y+ry*r*s,z+rz*q) for c,s in circle(10)]
                  for q,r in ((-1,.077),(-.1,1),(.117,1),(.72,.71),(.89,.54))]
            self.rings(rows,m,smooth=False)
            return
        if m=='coal' and code=='07-13':
            # Coal stays angular.
            return False
        n=max(n,7 if radius<.043 else 11 if radius<.156 else 16)
        h=max(h,4 if radius<.043 else 6 if radius<.156 else 9)
        cushion=m in ('linen','ivory','blue','velvet','garnet') and ry>rz*1.43 and rx>.16
        self.ellipsoid(m,x,y,z,rx,ry,rz,n,h,'plump' if cushion else 'round')

    def spindle(self,m,a,b,r,n,tip):
        height=(b-a).length
        if m in ('flame','amber') and tip<r*.25 and abs(a.z-b.z)>height*.41:
            self.flame(m,a,b,r)
            return
        if m in ('sage','green','leaf','bread') and self.num=='16-20':
            self.spray(a*.28+b*.72,Vector((r*2.36,r*2.36,height*.45)))
        # Preserve explicitly hexagonal fasteners, cut shafts and arrow tips.
        if n<5 or r<.008 or height<.006:return False
        angular=m in ('trim','shade','ashlar','stone','marble','tile','coal','black') and not self.item
        if angular:return False
        if m in ('ruby','sapphire','glass','amber','sunpane','moonpane','frostpane','wallwash'):return False
        count=max(n,8 if r<.024 else 11 if r<.065 else 16 if r<.21 else 24)
        if self.item and .018<r<.082 and height>.31 and abs(a.z-b.z)>.96*height and (
                 m in ('oak','wood','chestnut','dark') and any(t in self.name for t in
                                      ('stool','chair','bench','table','desk','settee','bed','console'))):
            profile=[]
            for f,k in ((0,1),(.045,1),(.062,1.163),(.109,1.163),(.127,.84),(.222,.79),
                        (.32,1.07),(.37,1.015),(.58,.772),(.76,.834),(.811,1.076),(.87,1.12),(.887,.92),(1,1)):
                profile.append((f,(r*(1-f)+tip*f)*k))
            self.rod(m,a,b,r,count,tip,profile)
        elif self.item and r>.055 and min(r,tip)>.04 and height>.036 and abs(tip-r)<.041:
            e=min(.0045,height*.105,r*.05)
            self.rod(m,a,b,r,count,tip,((0,r-e),(e/height,r),(1-e/height,tip),(1,tip-e)))
        else:self.rod(m,a,b,r,count,tip)

    def panel(self,m,pts,w,d,h):
        a,b,_,c,e=map(Vector,pts[:5])
        width,depth,height=(b-a).length,(c-a).length,(e-a).length
        if min(width,depth,height)<.001:return False
        u=(b-a)/width;v=(c-a)/depth;t=(e-a)/height
        X=width*.5;Y=depth*.5;Z=height*.5
        mid=(a+Vector(pts[6]))*.5
        def at(x,y,z):return tuple(mid+u*x+v*y+t*z)
        # Recess the upholstery under the embroidered star, which lies on
        # the forward plane of each of the two tilted throw cushions.
        if self.num in ('13-07','13-13') and .44<width<.53 and .45<height<.51:
            mid+=v*.0115
        period_joinery.panel(self,m,at,X,Y,Z)
        cloth=m in ('blue','velvet','satin','navy','red','wine','damask','garnet','linen','ivory','wool','brocade','paper','wheat')
        pad=cloth and min(X,Y,Z)>.019 and max(X,Y,Z)>.145 and any(tag in self.name for tag in
                 ('chair','bed','settee','throne','sofa','cot','bunk','sleeping','blanket','upholster','bench','stool','cushion','dormitory','seat','pew'))
        # Table runners and blankets have alternating compression folds and hem rolls.
        if cloth and .003<Z<.031 and min(X,Y)>.132 and any(tag in self.name for tag in ('table','cloth','blanket')):
            K,L=(32,8) if X>Y else (8,32)
            rows=[]
            for i in range(L+1):
                y=2*i/L-1;row=[]
                for k in range(K+1):
                    x=2*k/K-1
                    wave=sin(17*x+7*y)+.44*sin(5*x-29*y)+.29*cos(41*x+39*y)
                    z=Z+.0022*wave
                    row.append(at(x*X,y*Y,z))
                rows.append(row)
            ps=sum(rows,[])
            self.patch(ps,[(i,i+1,i+K+2,i+K+1) for i in range(L*(K+1)) if (i+1)%(K+1)],m)
            for edge in (rows[0],rows[-1],[r[0] for r in rows],[r[-1] for r in rows]):
                self.patch(edge+[tuple(Vector(p)-t*height) for p in edge],
                           [(i,i+1,i+len(edge)+1,i+len(edge)) for i in range(len(edge)-1)],m)
            self.patch(pts,[(3,2,1,0)],m,False)
            return
        trim=m in ('wood','dark','oak','woodLine','ebony','walnut','chestnut','steel','iron','brass','gold','trim','marble')
        if not pad and (not trim or min(X,Y,Z)<.013 or max(X,Y,Z)<.106 or max(X,Y,Z)>3.8):return False
        if not self.item and not pad:
            if max(X,Y,Z)<.268 or min(X,Y,Z)<.028:return False
            if not any(w in self.name for w in ('chair','armory','throne','cabinet','table','bench','desk','stool','coffer','hearth','bed','cot','bunk','locker','wardrobe','fireplace')):
                return False
        # Cross-section around a rectangular panel. Rounded corners for
        # stuffing, a sharper stopped chamfer for stone and carpentry.
        R=min(X,Y,Z)*(.458 if pad else .19)
        R=min(.065 if pad else .007,R)
        rows=[]
        profile=((-Z,R*.641),(-Z+R*.42,R*.21),(-Z+R,0),(0,-R*.108),(Z-R,0),(Z-R*.42,R*.21),(Z,R*.641)) if pad else ((-Z,R*.821),(-Z+R,0),(Z-R,0),(Z,R*.821))
        for z,cut in profile:
            row=[]
            for j in range(4):
                for k in range(4 if pad else 2):
                    ang=(j+k/(3 if pad else 1))*pi*.5
                    x=(1 if j in (0,3) else -1)*(X-R)+(R-cut)*cos(ang)
                    y=(1 if j in (0,1) else -1)*(Y-R)+(R-cut)*sin(ang)
                    row.append(at(x,y,z))
            rows.append(row)
        self.rings(rows,m,smooth=pad)
        if not pad and m in ('wood','dark','oak','ebony','walnut','chestnut') and self.item and (
                X>.46 and Y>.24 and .03<Z<.131 and 'table' in self.name):
            # Double bead moulding let into the apron edges.
            for offset,radius in ((-.456,.0053),(.421,.0034)):
                for j in (-1,1):
                    self.rod('woodLine',Vector(at(-X+.012,j*Y,Z*offset)),Vector(at(X-.012,j*Y,Z*offset)),radius,7)
                    self.rod('woodLine',Vector(at(j*X,-Y+.012,Z*offset)),Vector(at(j*X,Y-.012,Z*offset)),radius,7)
            for j in (-1,1):
                for k in (-1,1):
                    self.rod('brass',Vector(at(j*(X-.046),k*(Y-.046),Z-.006)),Vector(at(j*(X-.046),k*(Y-.046),Z+.001)),.008,10)
        if pad and min(X,Y)>.139:
            for a,b in zip(rows[4],rows[4][1:]+rows[4][:1]):
                self.rod('bc884b' if m not in ('ivory','linen') else 'bd9768',Vector(a),Vector(b),.0037,5)

    def sack(self,vs):
        # A puckered canvas mouth, rolled seam and tied lengths of rope.
        x,y,z=(sum(p[i] for p in vs[:9])/9 for i in range(3))
        rows=[]
        for h,r,gather in ((0,.169,.01),(.012,.204,.039),(.043,.229,.054),
                (.097,.236,.032),(.16,.228,.046),(.186,.225,.037),(.205,.232,.039),
                (.249,.232,.022),(.32,.224,.039),(.396,.205,.061),(.439,.179,.088),
                (.489,.133,.107),(.528,.078,.155),(.556,.066,.091),(.577,.076,.135),
                (.612,.103,.178),(.648,.126,.213),(.677,.136,.221),(.673,.127,.213),
                (.638,.106,.191),(.586,.056,.13),(.557,.031,.119)):
            row=[]
            for j,(c,s) in enumerate(circle(48)):
                a=j*tau/48
                radius=r*(1.+gather*(.62*cos(8*a+.81*sin(h*9))+.36*sin(13*a+1.81*h)+.224*cos(4*a+h*23)))
                dz=min(h*.1,.004)*sin(4*a+h*29)+max(h-.568,0)*.18*sin(5*a)
                row.append((x+c*radius+.029*h,y+s*radius*.932,z+h+dz))
            rows.append(row)
        self.rings(rows,'ae814b')
        for j in (4,28):
            for k in range(14):
                a,b=Vector(rows[k][j]),Vector(rows[k+1][j])
                self.rod('d3ac77',a,b,.0031,5)
                self.rod('583c20',a.lerp(b,.25),a.lerp(b,.65),.0037,5)
        def cord(t):
            return Vector((x+.016+.081*cos(t),y+.077*sin(t),z+.532+.011*t/tau))
        for i in range(120):
            self.rod('66472d' if i%3 else '996638',cord(tau*i/30),cord(tau*(i+1)/30),.0074,6)
        for s in (-1,1):
            prev=cord(-pi/2+2*tau)
            for j in range(10):
                t=(j+1)/10
                p=Vector((x+.019+s*.054*sin(t*2.6),y-.077-.132*t,z+.548-.092*t-.043*t*t))
                self.rod('rope',prev,p,.007,6)
                prev=p

    def rewrite(self,vs,fs,ms):
        # Faces of a primitive are always consecutive and its lowest
        # numbered vertex is in the first face. Copy all other geometry as
        # authored, including the stitched vaults and figurative artwork.
        a=b=i=0
        def original(end,stop):
            if stop==b:return
            delta=len(self.points)-a
            self.points.extend(vs[a:end])
            if delta:self.faces.extend(tuple(x+delta for x in f) for f in fs[b:stop])
            else:self.faces.extend(fs[b:stop])
            self.mats.extend(ms[b:stop])
            self.smooth.extend(bytes(stop-b))
        if self.num=='01-17' and ms[0]=='ae814b':
            self.sack(vs)
            b=len(fs)
            i=b
        while i<len(fs):
            base=min(fs[i])
            record=_parts.get(id(vs[base]))
            if record is None:
                i+=1
                continue
            _,shape,nv,nf=record
            m=ms[i]
            if shape[0]=='box' and not self.item and self.level>=13:
                i+=nf
                continue
            original(base,i)
            if shape[0]=='box':replaced=self.panel(m,vs[base:base+nv],*shape[1:])
            elif shape[0]=='rod':replaced=self.spindle(m,*shape[1:])
            else:replaced=self.ball(m,*shape[1:])
            a=base;b=i
            i+=nf
            if replaced is not False:
                a+=nv;b+=nf
        original(len(vs),len(fs))
        if self.item:period_joinery.fittings(self)
        assert len(self.faces)==len(self.mats)==len(self.smooth)
        if any(self.smooth):_smooth[self.name_key]=self.smooth
        return self.points,self.faces,self.mats

def refine(groups,palette,level):
    _smooth.clear()
    for name,src in list(groups.items()):
        if name.startswith(('Paving |','Existing |','Ascent |')) or not src[1]:continue
        sculpt=Sculpt(name,level)
        sculpt.name_key=name
        groups[name]=sculpt.rewrite(*src)
    _parts.clear()
