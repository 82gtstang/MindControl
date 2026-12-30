"""Blender reference geometry only. Unreal retains the real stairs, railings, lift
and destructible floor seal. The cutaway shows the stair beneath that seal.
"""
def keep_stair_display(L):
    from math import atan2, degrees, hypot
    def build(title,a,b,z,h,w,n=20,special=False,gaol=False):
        group('Existing | '+title)
        run=hypot(b[0]-a[0],b[1]-a[1])
        dx,dy=(b[0]-a[0])/run,(b[1]-a[1])/run
        yaw=degrees(atan2(dy,dx))
        def at(t,v,k):
            return a[0]+dx*t-dy*v,a[1]+dy*t+dx*v,z+k
        def node(j):
            if j==n:return run,h
            if special:return j*(run-.60)/(n-1),j*(h-.22)/(n-1)
            return j*run/n,j*h/n
        for i in range(n):
            t0,h0=node(i)
            t1,h1=node(i+1)
            thick=.32 if gaol else .249
            box('shade' if gaol else 'stone',*at(.5*(t0+t1),0,h1-thick*.5),t1-t0+.003,w,thick,yaw)
            box('trim',*at(t0+.016,0,h1-.017),.059,w,.035,yaw)
            if i%4==1 and not gaol:
                box('blue',*at(.5*(t0+t1),0,h1+.004),t1-t0,.62,.008,yaw)
                for q in (-1,1):
                    box('gold',*at(.5*(t0+t1),q*.079,h1+.012),.24,.046,.007,yaw+q*38)
        for side in (-1,1):
            v=(w*.5+.073)*side
            for i in range(n+1):
                t,k=node(i)
                if i<n:
                    t1,k1=node(i+1)
                    box('shade',*at((t+t1)*.5,v,k1-.077),t1-t+.004,.134,.45,yaw)
                    rod('oak',at(t,v,k+.91),at(t1,v,k1+.91),.057,7)
                    rod('gold',at(t,v,k+.862),at(t1,v,k1+.862),.027,6)
                cyl('iron' if gaol else 'trim',*at(t,v,k+.484),.041,.884,7)
                cyl('brass',*at(t,v,k+.706),.056,.078,6)
                if i in (0,n):
                    box('shade',*at(t,v,k+.486),.178,.166,1.041,yaw)
                    box('trim',*at(t,v,k+1.03),.205,.205,.087,yaw)
                    cyl('gold',*at(t,v,k+1.15),.078,.162,7,.002)
            if z<0:
                # Level guard around the incoming stair opening, clear at the top.
                rod("oak",at(0,v,1.055-z),at(run,v,1.055-z),.055,7)
                for j in range(n+1):
                    cyl("iron",*at(j*run/n,v,.521-z),.033,1.05,6)
        if z<0:
            rod("oak",at(0,-w*.5,1.055-z),at(0,w*.5,1.055-z),.052,7)
            for i in range(6):cyl("iron",*at(0,(i/5-.5)*w,.53-z),.032,1.06,6)
    if L==1:
        build('Thirty-eight steps toward the gaol',(-10.8,3.7),(4.7,3.7),-6.70,6.7,3,38,gaol=True)
    if L in (1,2):
        build('Passage beneath the sealed floor',(5.6,-5),(.6,-5),0 if L==1 else -3.6,3.60,3.40)
    # Geometry agrees with RavenKeep::Flights in game units, including
    # the longer, flatter last step before the library.
    for i,(a,b) in enumerate((((-5.65,-4.7),(-5.65,3.3)),((-4.2,6),(2.8,6)),
            ((5.65,4.3),(5.65,-4.3)),((-5.65,-3.1),(-5.65,2.4)),((-4.35,4.6),(5,4.6)))):
        if L in (i+2,i+3):
            build(('Ascent to ' if L==i+2 else 'Arrival from ')+('floor %02d'%(i+3 if L==i+2 else i+2)),a,b,0 if L==i+2 else -3.6,3.60,1.90,special=i==3)

keep_stair_display(level)
