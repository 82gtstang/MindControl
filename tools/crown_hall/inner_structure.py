"""Cutaway of existing engine geometry for the Blender floor exhibits only."""
def inner_shell(L):
    from math import atan2, degrees, hypot, sin, cos, pi
    def g(name):group('Existing | '+name)
    S,T,H,A='stone','trim','shade','gold'
    pair=(-1,1)
    def slab(m,x,y,base,w,d,h):box(m,x,y,base+h/2,w,d,h)
    tiers=[(0,3,20.5,21.2,12.45,1),(3,8,14.5,15.4,10.35,-1),
           (8,12,12.3,12.9,8.8,1),(12,16,10.1,10.5,6.65,-1)]
    ix=L-7
    X,Y=(tiers[max(0,ix-1)][2:4])
    def run(i,t):
        start,end,width,depth,far,side=t
        direction=-1 if (end-i)%2 else 1
        outer=(direction<0)==(start==0)
        axis=side*(depth-(2.85 if outer else 5.25))
        return axis,direction,outer
    def flight(i,t,z):
        start,end,width,depth,far,side=t
        axis,direction,outer=run(i,t)
        first=far if direction<0 else 1.45
        length=far-1.45
        def segment(x,z0,d,h,n):
            for j in range(n):
                p=x+direction*d*(j+.5)/n
                top=z0+h*(j+.36)/n
                slab(S,p,axis,top-.21,d/n+.01,2.16,.21)
            box(H,x+direction*d*.5,axis,z0+h*.5-.198,hypot(d,h),2.16,.235,0,-direction*degrees(atan2(h,d)))
        if start<8:segment(first,z,length,4.4,24)
        else:
            segment(first,z,length-.6,4.18,32 if start==12 else 23)
            segment(first+direction*(length-.6),z+4.18,.6,.22,2)
        y=axis+side*(1.2 if outer else -1.2)
        for m,h,d,w in ((S,2.47,1.42,.17),(A,3.195,.13,.20)):
            box(m,(far+1.45)*.5,y,z+h,hypot(length,4.4),w,d,0,-direction*degrees(atan2(4.4,length)))
    if ix:
        t=tiers[ix-1]
        g('Arrival stair and rail guards')
        flight(t[1]-1,t,-4.4)
        y=run(t[1]-1,t)[0]
        near,far=1.45,t[4]
    else:
        g('Archive return flight')
        y=4.6
        near,far=-5.,5.
        for i in range(20):
            slab(S,-4.35+(i+.5)*9.35/20,y,-3.6,9.35/20+.005,1.90,(i+1)*.18)
    for s in pair:
        slab(S,(near+far)*.5,y+(.95 if not ix else 1.08)*s,0,far-near,.16,1.07)
        slab(T,(near+far)*.5,y+(.95 if not ix else 1.08)*s,1.06,far-near,.183,.042)
    slab(S,far if ix else near,y,0,.16,2.16 if ix else 1.9,1.07)

    if ix<4:
        t=tiers[ix]
        begin,end,w,d,far,side=t
        g('Split return stair and turn landing')
        # First two flights in each cutaway, leaving the flights overhead out.
        for i in (begin,begin+1):
            flight(i,t,4.4*(i-begin))
        direction=run(begin,t)[1]
        lip=side*(d-7.8)
        outer=side*(d-.80)
        y=side*(d-4.05)
        mid=(far+1.45)*.5
        slab(S,mid,y,0,far-1.45,.21,8.45)
        for u in (1.45-1.07,far+1.07):
            slab(T,u,(lip+outer)*.5,4.04,2.14,abs(lip-outer),.36)
            slab(H,u+(-1 if u<1.45 else 1)*.961,(lip+outer)*.5,4.398,.16,abs(outer-lip),1.08)
        slab(H,mid,lip,4.397,far-1.45,.2,1.08)
        slab(A,mid,lip,5.47,far-1.45,.214,.054)
        g('Inner curtain and gallery piers')
        for u in (-far-1.55,-2.76,far-2.08):
            v=side*(d-7.95)
            slab(S,u,v,0,.64,.64,4.28)
            slab(T,u,v,4.21,.94,.94,.29)
        for k in pair:
            u=-3
            slab(S,u,y+k*2.11,0,.39,1.74,3.66)
        slab(S,-3,y,2.62,.39,2.7,1.04)
        slab(T,-3,y,2.47,.59,3.21,.25)
        slab(S,-far-.97,y,0,.34,5.9,3.88)
        slab('navy',-far-.76,y,.48,.09,1.81,2.85)
        slab(A,-far-.69,y,.82,.07,.26,1.87)
        # The next tier steps in from this landing, with a central open door.
        for s in pair:
            for k in pair:
                p=s*(w-.30)
                slab(S,p,k*(d+1.9)*.5,0,.8,d-1.9,1.37)
                slab(S,k*(w+1.9)*.5,s*(d-.30),0,w-1.9,.8,1.37 if s>0 else .71)
                for j in range((4,3,2,2)[ix]+1):
                    v=j/(4,3,2,2)[ix]
                    for a,c in ((p,k*(1.9+(d-1.9)*v)),(k*(1.9+(w-1.9)*v),s*(d-.34))):
                        h=3.81 if c>0 else 1.25
                        slab(S,a,c,0,1.14,1.14,h)
                        slab(T,a,c,h,1.29,1.29,.153)
    else:
        g('Abbey ascent | four rising runs to the throne hall')
        for j in range(4):
            h=j*9.4
            x=14.2+j*22.4
            gap=3.6 if j else 4.1
            slab(S,x-gap/2,0,h-.92,gap,4,.92)
            for k in range(48):
                slab(S,x+(k+.5)*18.8/48,0,h+(k+1)*9.4/48-.32,18.8/48+.005,4,.32)
            box(T,x+9.4,0,h+4.18,hypot(18.8,9.4),4,.62,0,-degrees(atan2(9.4,18.8)))
            for s in pair:
                slab(H,x-gap/2,s*1.92,h-.02,gap,.16,1.2)
                for m,z,d,w in ((S,.32,1.61,.16),(A,1.23,.06,.19)):
                    box(m,x+9.4,s*1.92,h+4.7+z,hypot(18.8,9.4),w,d,0,-degrees(atan2(9.4,18.8)))
    g('Castle terrace | battlements and merlons')
    def parapet(l,r,s,end=True):
        def segment(u,w,z,h,d,m):
            if end:slab(m,s*(X-.2),u,z,d,w,h)
            else:slab(m,u,s*(Y-.2),z,w,d,h)
        segment((r+l)/2,r-l,0,1.12,.58,S)
        count=max(1,int((r-l)/2.12))
        for j in range(count):segment(l+(j+.5)*(r-l)/count,.99,1.12,.93,.76,T)
    for s in pair:
        if ix:
            parapet(-X,-1.8,s,False)
            parapet(1.8,X,s,False)
        else:parapet(-X,X,s,False)
        if ix==1 or (ix==4 and s>0):
            opening=(-3 if s<0 else 11) if ix==1 else 0
            span=2.13 if ix==1 else 2.
            parapet(-Y,opening-span,s)
            parapet(opening+span,Y,s)
        elif ix:parapet(-Y,Y,s)
    if ix==1:
        for s,y in ((-1,-3),(1,11)):
            g(('West' if s<0 else 'East')+' | town bridge approach')
            size=14.4
            mid=s*(X+.5*size)
            slab(S,mid,y,-1.16,size,4.52,1.16)
            slab('blue',mid,y,0,size,1.68,.026)
            for k in pair:
                slab(H,mid,y+2.04*k,-.02,size,.44,1.12)
                slab(A,mid,y+.79*k,.024,size,.056,.033)
                for j in range(5):slab(T,s*(X+(j+.5)*size/5),y+2.04*k,1.1,1.28,.58,.761)
            for j in range(16):
                h=1.89+3.51*(1-(j+.5)/16)**2
                slab(H,s*(X+size*(j+.5)/16),y,-h,size/16+.01,4.19,h-1.105)
            # The game runner turns at 17.3 m from the lift, then
            # crosses the threshold of the offset bridge at 20.5 m.
            slab('blue',s*13.272,0,.003,8.056,1.75,.024)
            slab('blue',s*17.30,y*.5,.004,1.75,abs(y)+1.75,.025)
            slab('blue',s*18.90,y,.005,3.20,1.75,.026)
            for k in pair:
                for u in (9.85,14.1,19.80):
                    v=0 if u<17.3 else y
                    box(A,s*u,v+k*.316,.036,1.15,.13,.021,-s*k*38)
                box(A,s*(17.30+.316*k),y*.65,.037,1.15,.13,.021,90+s*k*38)
inner_shell(level)
