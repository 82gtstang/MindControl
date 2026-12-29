"""Paint cutout leaf sprays and bend each spray around its branch in 3D."""
from math import pi,sin,cos,tau
from random import Random
import numpy as np
from mathutils import Vector as V
from ford_profiles import unit, sampled, Z


PALETTE={
    'Willow':[(.104,.19,.024),(.155,.262,.044),(.205,.299,.051),(.278,.374,.061)],
    'Oak':[(.065,.139,.029),(.125,.201,.021),(.167,.252,.028),(.23,.303,.049)],
    'Birch':[(.137,.248,.043),(.269,.36,.04),(.432,.424,.04),(.59,.452,.044)],
    'Spruce':[(.023,.065,.031),(.046,.114,.055),(.064,.132,.062),(.112,.171,.046)],
    'Apple':[(.08,.137,.009),(.139,.207,.016),(.114,.227,.019),(.177,.28,.031)],
    'Maple':[(.677,.024,.006),(.814,.047,.009),(.844,.162,.017),(.926,.318,.028)],
}


def spray(kind,tile):
    """One 256px brush. Paint individual blades in front of their stems."""
    rng=Random(851+tile*17)
    u=rng.uniform
    rgba=np.zeros((256,256,4),np.float32)
    hue=np.array(PALETTE[kind][tile],np.float32)
    rgba[:,:,:3]=hue
    bend=Random(1193+tile)
    relief=np.ones_like(rgba)
    relief[:,:,:3]=(.5,.5,1.)
    # Leaf axes and half widths in the card's UV coordinates. A vein, fine
    # corrugations and asymmetrical leaf edges keep the highlights varied.
    def mark(base,tip,width,color,shape='stem'):
        ax,ay=base;bx,by=tip
        dx,dy=bx-ax,by-ay
        sx=max(4,int((min(ax,bx)-width*1.6)*256));ex=min(252,int((max(ax,bx)+width*1.6)*256)+1)
        sy=max(4,int((min(ay,by)-width*1.6)*256));ey=min(252,int((max(ay,by)+width*1.6)*256)+1)
        if ex<=sx or ey<=sy:return
        y,x=np.ogrid[sy:ey,sx:ex]
        x=(x+.5)/256-ax;y=(y+.5)/256-ay
        d=max(dx*dx+dy*dy,1.e-8)
        t=(x*dx+y*dy)/d
        w=(x*dy-y*dx)/(width*d**.5)
        f=np.clip(t,0.,1.)
        if shape=='stem':
            span=1.-f*.56
            brightness=.81+.28*f
        else:
            g=np.maximum(0.,np.sin(pi*f))
            w=w-.26*g
            if shape=='petal':
                span=(.54+.57*f)*g**.48
                brightness=.79+.22*f+.045*np.cos(w*22.)
            elif shape=='needle':
                span=g**.34
                brightness=.69+.51*f
            else:
                span=g**(.77 if shape=='blade' else .64)
                if kind=='Oak':span*=.927+.085*np.sin(t*24)
                if kind=='Birch':span*=1.23-.56*f+.054*np.cos(t*58)
                rib=np.exp(-np.abs(w)*16.)
                vein=np.exp(-np.abs(np.sin((f-.2*np.abs(w))*17.))*9.)
                brightness=.63+.46*f+.14*w+.32*rib+.115*vein
        hit=(t>=0.)&(t<=1.)&(np.abs(w)<=span)
        patch=rgba[sy:ey,sx:ex]
        patch[hit,:3]=brightness[hit,None]*np.asarray(color)
        patch[hit,3]=1.
        # Different inclinations, midrib curvature and individual leaf
        # angles break up broad highlights on a folded spray.
        s,tangent=dx/d**.5,dy/d**.5
        slant=(f[hit]-.38)*.85+bend.uniform(-.72,.72)
        fold=w[hit]*.74+bend.uniform(-.83,.83)
        normal=np.stack((slant*s+fold*tangent,slant*tangent-fold*s,np.full_like(slant,.926)),axis=1)
        normal/=np.linalg.norm(normal,axis=1,keepdims=True)
        relief[sy:ey,sx:ex][hit,:3]=.5+.5*normal
    def axis(a,r):return np.array((r*cos(a),r*sin(a)))
    def blossom(point,size):
        blush=u(.45,1.)
        a=u(0.,tau)
        for i in range(5):
            white=np.array((1.,.864*blush,.829*blush+.112))*u(.9,1.2)
            mark(point,point+axis(a+i*tau/5,size*u(.89,1.1)),.465*size,white,'petal')
        for k in range(7):
            v=axis(a+k*tau/7,size*.21)
            mark(point-v*.2,point+v,size*.119,(1.,.6,.041),'needle')
    def blade(point,ang,size,tint):
        tip=point+axis(ang,size)
        if kind=='Maple':
            for k in (-2,-1,1,2):
                q=point+axis(ang,.11*size)
                mark(q,q+axis(ang+.65*k,size*(.96-.14*abs(k))),size*.172,tint,'blade')
            mark(point,tip,.191*size,tint,'blade')
        else:
            mark(point,tip,size*u(.295,.391),tint,'leaf')
    origin=np.array((.5,.017))
    axis_color=(.144,.083,.024)
    peak=np.array((u(.43,.57),.901))
    mark(origin,peak,.013,axis_color)
    flowers=[]
    if kind=='Willow':
        # These cards are tall and narrow in 3D, so the UV blades are short.
        for i in range(43):
            f=.023+i*.022
            side=(-1.)**i
            p=origin+(peak-origin)*f
            end=p+np.array((side*u(.166,.393)*(.94-.24*f),u(.035,.089)))
            mark(p,end,.009,axis_color)
            for j in (1.,.52):
                q=p+(end-p)*j
                tip=q+np.array((side*u(-.048,.112),u(.055,.125)))
                # Compensate for anisotropic card aspect.
                mark(q-(end-p)*.53,tip,u(.014,.025),hue*u(.52,1.45),'blade')
    elif kind=='Spruce':
        for i in range(23):
            f=.043+i*.041
            s=(-1.)**i
            p=origin+(peak-origin)*f
            d=axis(pi*.5+s*u(.83,1.39),u(.275,.381)*(1.-f**2*.84))
            mark(p,p+d,.012,hue*.69)
            for j in range(14):
                a=pi*.5+s*(1.+(-1)**j*u(.42,1.07))
                q=p+d*(.03+j*.074)
                mark(q,q+axis(a,u(.063,.161)),u(.007,.017),hue*u(.48,1.66),'needle')
        for i in range(32):
            p=origin+(peak-origin)*u(.36,1.)
            mark(p,p+axis(pi*.5+u(-1.32,1.32),u(.07,.145)),.015,hue*u(.52,1.66),'needle')
    else:
        count=12 if kind=='Birch' else 10
        for i in range(count):
            f=.061+i*(.823/count)
            side=(-1.)**i
            p=origin+(peak-origin)*f
            a=pi*.5+side*u(.88,1.58)
            d=axis(a,u(.221,.341)*(1.-.32*f))
            mark(p,p+d,.009,axis_color)
            brightness=u(.72,1.28)
            for j in range(6):
                q=p+d*(.053+.178*j)
                ang=a+(-1.)**j*u(.68,1.48) if j<5 else a
                tint=hue*brightness*u(.61,1.35)
                length=u(.089,.161) if kind=='Maple' else u(.081,.164) if kind=='Birch' else u(.104,.176)
                blade(q,ang,length,tint)
                if kind=='Apple' and j in (2,4,5) and rng.random()<.61:
                    flowers.append((q+axis(ang,length*.55),u(.048,.093)))
        for i in range(7):
            p=peak+axis(i*tau/7,.03)
            blade(p,i*tau/7,u(.06,.141),hue*u(.71,1.53))
        for p,s in flowers:blossom(p,s)
    return rgba,relief


def foliage(kind,terminals):
    """Bend strips in the growth direction, using different masks per flush."""
    rng=Random(9812)
    u=rng.uniform
    verts=[];tri=[];tex=[]
    def strip(path,across,widths,tile):
        count=len(path)-1
        x0=(tile+.005)*.25;x1=(tile+.995)*.25
        roll=u(-.34,.34)
        for i,(p,width) in enumerate(zip(path,widths)):
            tangent=(path[min(i+1,count)]-path[max(0,i-1)]).normalized()
            side=across.lerp(tangent.cross(across),roll*i/count)
            side=(side-side.dot(tangent)*tangent).normalized()
            if side.length<.1:side=tangent.orthogonal().normalized()
            a=len(verts)
            verts.extend((tuple(p-side*width*.5),tuple(p+side*width*.5)))
            v=(.008+.984*i/count)*.25
            if i:
                tri.extend(((a-2,a-1,a),(a,a-1,a+1)))
                tex.extend(((x0,v0),(x1,v0),(x0,v),(x0,v),(x1,v0),(x1,v)))
            v0=v

    def fan(base,axis,length,width,tile,roll):
        # Three-dimensional growth and fold, no camera-facing planes.
        axis.normalize()
        side=Z.cross(axis).normalized()
        if side.length<.1:side=V((1.,0.,0.))
        side=side*cos(roll)+axis.cross(side)*sin(roll)
        bend=axis.cross(side)*u(-.177,.167)*length+Z*.129*length
        mid=base+axis*(.52*length)+bend
        strip([base,mid,base+axis*length],side,[width*.56,width,width*.75],tile)

    if kind=='Willow':
        for o,floor,spread,num in terminals:
            for j in range(round(num*.763)):
                a=j*2.39996+u(-.27,.27)
                d=unit(a);side=unit(a+pi*.5)
                length=min(o.z-.185,(o.z-floor)*u(.58,1.035))
                reach=u(.571,1.14)*spread
                crest=u(.51,.976)
                phase=u(0.,tau);drift=u(-.25,.25)
                pts=[];widths=[]
                width=u(.373,.608)
                for t in (0.,.056,.138,.257,.411,.572,.718,.867,1.):
                    out=reach*(1.-(1.-t)**5.4)
                    wobble=sin(t*7.3+phase)*.063+cos(t*19.3+phase)*.021
                    h=crest*(1.-(1.-t)**7)-t**1.67*(length+crest)
                    pts.append(o+d*(out+wobble*t)+side*(drift*t+.076*sin(t*8)*t)+Z*h)
                    widths.append(width*(.17+.79*sin((t**.677)*pi)+.22*t))
                strip(pts,side,widths,rng.randrange(4))
    elif kind=='Spruce':
        for path,side,row in terminals:
            r=(path[-1]-path[0]).length
            d=side.cross(Z)
            # Needled skirts hang on both sides of each drooping limb.
            num=round(6.71*r)+4
            for j in range(num):
                t=.09+.903*(j+.41)/num
                p=sampled(path,t)
                s=side*((-1.)**j)
                scale=min(1.,r+.103)*(1.-.416*t*t)
                drop=scale*u(.382,.813)
                reach=scale*u(.245,.616)
                q=p+s*reach+d*u(.18,.51)*scale-Z*drop
                mid=p+s*reach*.72+d*.151*scale-Z*.21*drop
                w=scale*u(.376,.642)
                strip((p,mid,q),d+Z*u(-.6,.5),(.41*w,w,.791*w),rng.randrange(4))
                if j%4==1:
                    fan(p,d*.795+s*.12+Z*u(.16,.65),.451*scale,.522*scale,rng.randrange(1,4),u(-1.42,1.42))
            fan(path[-2],d*.71+Z*.346,.416*min(1.,r+.45),.373,rng.randrange(1,4),u(-1.31,1.31))
        for j in range(13):
            fan(V((-.04,.06,8.025)),unit(j*2.39)*.246+Z,.65,.287,rng.randrange(1,4),u(-1.1,1.1))
        for j in range(4):
            fan(V((-.03,.056,8.31)),unit(j*pi*.5)*.119+Z,.55,.157,2,u(-1.18,1.18))
    elif kind=='Birch':
        for path,side in terminals:
            for j in range(23):
                t=.246+.753*(j+.41)/23
                s=side*(-1.)**j
                axis=s*u(.36,.811)+side.cross(Z)*u(.09,.42)+Z*(u(-.65,.331)+(.42 if t<.52 else 0.))
                fan(sampled(path,t),axis,u(.421,.97),u(.394,.881),rng.randrange(4),u(-1.41,1.41))
    else:
        for terminal in terminals:
            if kind=='Oak':
                anchor,axis,scale=terminal
                scale*=1.098
                count=15
            else:
                base,anchor=terminal
                axis=(anchor-base).normalized()*.508
                scale=.746 if kind=='Apple' else 1.049
                count=23 if kind=='Apple' else 21
            flush=rng.randrange(4)
            for j in range(count):
                a=j*2.39996+u(-.24,.24)
                d=unit(a)*u(.48,1.019)+axis*.56+Z*u(-.823,.943)
                length=scale*u(.63,1.182)
                width=scale*u(.71,1.211)
                if kind=='Maple':
                    d.z+=.46
                    width*=.842
                    if anchor.z<3.4:d.z=max(-.24,d.z)
                    length*=.968
                k=rng.choice((flush,flush,rng.randrange(4)))
                fan(anchor,d,length,width,k,u(-1.36,1.36))
    return np.asarray(verts,np.float32),np.asarray(tri,np.int32),np.asarray(tex,np.float32).reshape(-1,3,2)
