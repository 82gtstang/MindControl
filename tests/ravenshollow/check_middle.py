"""Overlay the 07–11 RH01 furniture on the routes in citadel.cpp, Unreal cm."""
from math import ceil, hypot

def check_middle(level,boxes):
    if not 7 <= level <= 11:
        raise ValueError('Expected a keep landing')
    count=0
    def path(label,*points):
        nonlocal count
        for (x0,y0),(x1,y1) in zip(points,points[1:]):
            steps=max(1,ceil(hypot(x1-x0,y1-y0)/3.))
            for i in range(steps+1):
                x=x0+(x1-x0)*i/steps
                y=y0+(y1-y0)*i/steps
                count+=1
                for box in boxes:
                    hit=box.contact(x,y)
                    if hit and hit[1]<-.02 and hit[2]>.02:
                        raise ValueError(f'Floor {level}, {label} at {x:.1f}, {y:.1f} cm hits #{box.index} ({box.x:.1f}, {box.y:.1f})')
    origin=(0.,0.)
    if level==7:
        path('archive arrival',(460,500),(460,680),(0,680),origin)
        for u in (-44,0,44):
            path('archive to rising stair',(460+u,500),(460+u,1344+u),(1835+u,1344+u),(1835+u,1245))
    else:
        arrival={8:1835,9:-1015,10:765,11:-525}[level]
        path('arrival to lift',(arrival,145),(arrival,0),origin)
    if level<=10:
        # Arrival from the lift on the same slab as the outgoing stair.
        x,start,turn,room,back={7:(1835,1245,1344,1715,-1197),8:(-1015,1035,1134,-1135,-987),
                               9:(1005,145,46,885,-832),10:(-765,145,46,-645,-617)}[level]
        path('lift to rising stair',origin,(0,turn),(x,turn))
        for side in (-49,0,49):
            path('first tread',(x+side,turn),(x+side,start))
        if level!=7:path('loggia',origin,(room,0),(room,back))
        else:path('first loggia',(x,turn),(1413,turn),(1413,0),(room,0),(room,back))
    if 8<=level<=10:
        a,b={8:(1657,1567),9:(1407,1347),10:(1167,1127)}[level]
        for sign in (-1,1):
            path('setback terrace',origin,(sign*a,0))
            path('side doorway',origin,(0,sign*b))
    if level==8:
        for side,bridge,outer in ((-1,-300,-7650),(1,1100,6110)):
            for offset in (-50,0,50):
                path('ward approach',(1835,offset),(offset,offset),(offset,side*1730+offset),
                     (bridge+offset,side*1730+offset),(bridge+offset,side*2200))
            for offset in (-74,0,74):
                path('bridge deck',(bridge+offset,side*2050),(bridge+offset,outer))
    if level==11:
        path('lookout crosswalk',(460,640),(-320,640),(-320,-640))
        for offset in (-50,0,50):
            path('abbey stair',(offset,0),(offset,1420))
    print(f'Keep floor {level} passed {count} player-capsule samples')
    return count
