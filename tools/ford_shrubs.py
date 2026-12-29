"""Build the Ford understory with Blender and its bundled NumPy.
blender -b -t 2 --python-exit-code 1 -P tools/ford_shrubs.py -- OUTPUT_DIR

Each shrub has one smooth welded woody frame and curled leaf sprays. Roses
also have individual petals. One pair of embedded maps serves all three.
"""
from pathlib import Path
import sys
from math import cos, sin, pi, tau
from random import Random

import bpy
from mathutils import Vector as V
import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ford_profiles import unit, Z
from ford_trees import timber, material, LIMITS
from ford_canopy import spray

# Horizontal clearance, height above soil and scaffold budget in triangles.
SHRUBS = {'Hazel': (1.24, 1.574, 1700), 'Juniper': (1.365, .958, 1510),
          'Rose': (1.097, 1.287, 1510)}
GOLDEN = 2.39996323


def twig(tile):
    """Show the single alternate hazel leaves and paired serrated rose leaflets."""
    rose = tile >= 8
    rng = Random(266905 + tile)
    u = rng.uniform
    hue = np.array([(.043,.111,.019), (.094,.185,.031),
                    (.154,.273,.049), (.248,.357,.069)][tile % 4])
    if rose:
        hue *= (.46, .58, .72)
    rgb = np.zeros((256,256,4),np.float32)
    rgb[:,:,:3] = hue
    normal = np.ones_like(rgb)
    normal[:,:,:3] = (.5,.5,1.)
    y,x = np.mgrid[0:256,0:256]/256 + .5/256

    def stem(ax,ay,bx,by,thick):
        dx,dy = bx-ax,by-ay
        d = np.hypot(dx,dy)
        t = ((x-ax)*dx+(y-ay)*dy)/(d*d)
        v = ((x-ax)*dy-(y-ay)*dx)/(d*thick)
        mask = (t>=0.) & (t<=1.) & (abs(v)<1.-.55*t)
        rgb[mask,:3] = (.128,.089,.024)
        rgb[mask,3] = 1.

    def blade(ax,ay,ang,length):
        # Corrugations separate side veins. Fine teeth follow the margin.
        dx,dy = cos(ang),sin(ang)
        width = length*u(.269,.332) if rose else length*u(.365,.434)
        t = ((x-ax)*dx+(y-ay)*dy)/length
        span = np.maximum(0.,np.sin(t*pi))
        v = ((x-ax)*dy-(y-ay)*dx)/width+u(-.27,.27)*span
        if rose:
            edge = span**.671
        else:
            edge = span**.55*(1.065-.18*t+.087*np.cos(5*t))
        edge *= .966+.034*np.sin(98*t+v*1.61)
        mask = (t>=0.) & (t<=1.) & (abs(v)<edge)
        v,t = v[mask],t[mask]
        center = np.exp(-abs(v)*31.)
        phase = (t-.219*abs(v)**1.53)*26.
        veins = np.exp(-np.square(np.sin(phase)*6.3))
        fold = np.sin(phase*2.)*.056
        brightness = .664+.32*t+.106*v+.421*center+.147*veins+fold
        rgb[mask,:3] = brightness[:,None]*hue*u(.655,1.34)
        rgb[mask,3] = 1.
        slope = .94*(t-.421)+u(-.43,.43)+2.*fold
        side = v*.73+u(-.56,.56)-center*np.sign(v)*.28
        n = np.stack((slope*dx+side*dy,slope*dy-side*dx,np.ones_like(v)),axis=1)
        normal[mask,:3] = .5+.5*n/np.linalg.norm(n,axis=1)[:,None]

    x1,y1 = u(.433,.557),.72
    stem(.5,.015,x1,y1,.014)
    for k in range(6 if rose else 8):
        t = .15+(.225*(k//2) if rose else .112*k)
        side = (-1)**k
        a,b = .5+t*(x1-.5),.015+t*(y1-.015)
        ax,ay = a+u(.072,.125)*side,b+u(.02,.061)
        stem(a,b,ax,ay,.008)
        blade(ax,ay,pi*.5-side*u(.82,1.443),u(.201,.286))
    blade(x1,y1,pi*.5+u(-.29,.29),.25)
    return rgb,normal


def atlas():
    color = np.ones((1024,1024,4),np.float32)
    normal = np.ones_like(color)
    y,x = (np.mgrid[0:256,0:256]+.5)/256
    for k in range(16):
        loc = np.s_[(k//4)*256:(k//4+1)*256,(k%4)*256:(k%4+1)*256]
        c,n = color[loc],normal[loc]
        if k<4 or 8<=k<12:
            c[:],n[:] = twig(k)
            continue
        if k<8:
            # The Ford conifer brush, in blue-green and sage.
            c[:],n[:] = spray('Spruce',k-4)
            c[:,:,:3] *= ((.88,1.29,2.09),(1.,1.21,1.79),
                          (1.18,1.33,1.75),(1.44,1.56,2.41))[k-4]
            continue
        if k==12:
            grain = np.sin(x*143+1.91*np.sin(8*y)+.89*np.cos(4*x+14*y))
            h = grain*.42+.31*np.cos(47*x-5*y)+.19*np.sin(83*y+52*x)
            c[:,:,:3] = (.81+.39*h[:,:,None])*(.141,.081,.049)
        elif k==13:
            h = np.sin(121*x)*np.cos(50*y)
            c[:,:,:3] = (.815+.18*h[:,:,None])*(1.,.457,.035)
        else:
            w = 2.*x-1.
            edge = (.42+.73*y)*np.maximum(0.,np.sin(y*pi))**.342
            edge += .043*np.sin(7.*w+5.*y)
            c[:,:,3] = (abs(w)<edge)&(y>.02)&(y<.972-.042*np.exp(-65*w*w))
            h = .98*np.sin(9*w+1.75*y)+.25*np.sin(31*w-3*y)
            h += 2.72*np.exp(-((y-.856)/.08)**2)
            light = .68+.37*y+.046*h+.033*np.cos(w*67.+y)
            tint = (1.,.674,.424) if k==14 else (1.,.382,.371)
            c[:,:,:3] = light[:,:,None]*((.69,.047,.057)+y[:,:,None]**1.4*(np.array(tint)-(.69,.047,.057)))
        dy,dx = np.gradient(h)
        slopes = np.stack((-dx,-dy,np.ones_like(x)),axis=2)
        n[:,:,:3] = .5+.5*slopes/np.linalg.norm(slopes,axis=2)[:,:,None]
    rgb = color[:,:,:3]
    rgb[:] = np.where(rgb>.0031308,1.055*np.maximum(rgb,0.)**(1./2.4)-.055,rgb*12.92)
    return color,normal


def scaffold(name,rng):
    """Coppice stools, horizontal fans and arching canes, all rooted at Z=0."""
    u = rng.uniform
    paths,shoots = [],[]
    juniper = name=='Juniper'
    rose = name=='Rose'
    for i in range(12 if juniper else 11):
        a = GOLDEN*i+u(-.18,.18)
        d,s = unit(a),unit(a+pi/2)
        # Decrease the height of spreading outer leaders.
        reach = (.227+.739*(i/11.)**.62)*u(.82,1.14)
        r = reach*(1.18 if juniper else .811)
        h = (.79-.57*reach if juniper else 1.39-.632*reach)*u(.86,1.16)
        droop = (.166 if juniper else .69 if rose else .365)*reach
        bend = u(-.165,.165)
        pts = [V((0.,0.,-.081))]
        for t in (.08,.27,.436,.605,.788,1.):
            radius = r*(.086+.914*t**(1.07 if juniper else 1.46))
            z = h*t+droop*sin(pi*t)*.64
            pts.append(d*radius+s*(bend*sin(t*3.)+t*u(-.058,.058))+Z*z)
        paths.append((pts,[.057,.04,.029,.021,.016,.012,.009]))
        shoots.append((pts[-1],d*.81+Z*.64,True))
        for k in range(2,6):
            p = pts[k]
            side = s*(-1.)**(i+k)
            extension = d*u(.037,.224)+side*u(.13,.291)+Z*u(.024,.183)
            if juniper:
                extension.z *= .37
            if k==2 and i%2:
                extension.z -= .114
            end = p+extension
            elbow = p.lerp(end,.49)+Z*u(.016,.063)
            paths.append(([p,elbow,end],[.016,.012,.0085]))
            shoots.append((end,extension.normalized(),False))
            if juniper:
                shoots.append((elbow,d+side*.31,False))
    # Low suckers break up the outline around the stool.
    for i in range(8):
        a = tau*i/8 + u(-.29,.29)
        d = unit(a)
        reach = u(.45,.81) if juniper else u(.31,.54)
        p = V((0.,0.,.063))
        end = d*reach+Z*u(.146,.345)
        elbow = p.lerp(end,.53)+Z*u(.039,.107)
        paths.append(([p,elbow,end],[.024,.015,.009]))
        shoots.append((end,d,None))
    return paths,shoots


def tile_uv(tile,uv):
    return (np.asarray(uv)*.97+.015+(tile%4,tile//4))*.25


class Canopy:
    def __init__(self):
        self.vertices,self.faces,self.uv = [],[],[]

    def strip(self,points,side,widths,tile,twist):
        count = len(points)-1
        for i,(p,w) in enumerate(zip(points,widths)):
            t = i/count
            aim = (points[min(count,i+1)]-points[max(0,i-1)]).normalized()
            across = (side-aim*aim.dot(side)).normalized()
            if across.length<.1:
                across = aim.orthogonal().normalized()
            across = across*cos(t*twist)+aim.cross(across)*sin(t*twist)
            a = len(self.vertices)
            self.vertices.extend((tuple(p-across*w*.5),tuple(p+across*w*.5)))
            if i:
                self.faces.extend(((a-2,a-1,a),(a,a-1,a+1)))
                v = (i-1)/count
                self.uv.extend(tile_uv(tile,[(0,v),(1,v),(0,t),(0,t),(1,v),(1,t)]))

    def stalk(self,base,p):
        # Slim taper between the end of the old cane and its new flowers.
        axis = (p-base).normalized()
        side = axis.orthogonal().normalized()
        up = axis.cross(side)
        first = len(self.vertices)
        for i in range(4):
            angle = i*pi*.5
            radial = side*cos(angle) + up*sin(angle)
            self.vertices.extend((tuple(base+radial*.006),tuple(p+radial*.004)))
            a,b = first+i*2,first+((i+1)%4)*2
            self.faces.extend(((a,b,a+1),(b,b+1,a+1)))
            self.uv.extend(tile_uv(12,[(.1,.1),(.18,.1),(.1,.9),(.18,.1),(.18,.9),(.1,.9)]))

    def rose(self,p,axis,size,rng):
        # Concentric whorls with rolled edges, separate peach and pink washes.
        axis.normalize()
        radial = axis.orthogonal().normalized()
        tangent = axis.cross(radial)
        phase = rng.uniform(0.,tau)
        for i in range(16):
            a = phase+i*GOLDEN
            d = radial*cos(a)+tangent*sin(a)
            s = axis.cross(d)
            open_amount = (1.-i/18.)**.74
            reach = size*open_amount
            width = size*(.614+.62*open_amount)
            height = size*(1.01-.58*open_amount)*rng.uniform(.89,1.12)
            mid = p+d*(reach*.55)+axis*(height*.89)
            tip = p+d*reach+axis*height
            tile = 14 if i<11 and rng.random()<.75 else 15
            self.strip((p,mid,tip),s,(width*.311,width,width*.98),tile,rng.uniform(-.29,.29))
        for i in range(3):
            across = radial*cos(i*pi/3)+tangent*sin(i*pi/3)
            self.strip((p,p+axis*(size*.9)),across,(.16*size,.18*size),13,0.)

    def grow(self,name,shoots,rng):
        juniper = name=='Juniper'
        rose = name=='Rose'
        u = rng.uniform
        for j,(p,d,leader) in enumerate(shoots):
            hue = min(3,max(0,int((.6+2.07*p.z)+u(-1.7,.62))))
            count = 7 if juniper else 8 if rose else 11
            if leader is None:
                count = 7 if rose else 10
            for k in range(count):
                a = k*GOLDEN+j+u(-.139,.139)
                outward = unit(a)
                direction = outward*.78+d*.574
                direction.z = u(.017,.946) if juniper else u(-.84,.598)+.312*d.z
                direction.normalize()
                length = u(.249,.454) if juniper else u(.221,.392)
                if p.z<.33:
                    direction.z = max(-.249,direction.z)
                w = length*(u(.46,.776) if juniper else u(.77,1.16))
                side = Z.cross(direction).normalized()
                turn = u(-1.35,1.35)
                side = side*cos(turn)+direction.cross(side)*sin(turn)
                mid = p+direction*(length*.49)+Z*(length*u(.048,.228))
                tile = hue if k%3 else rng.randrange(4)
                self.strip((p,mid,p+direction*length),side,(w*.481,w,w*.83),
                           tile+(4 if juniper else 8 if rose else 0),u(-.491,.491))
            if rose and (leader or (j%3==1 and p.z>.45)):
                out = V((p.x,p.y,0.)).normalized()
                # Lift the bloom clear of the last pair of leaflets.
                stalk = (out*.79+d*.417+Z*(.677 if leader else .165)).normalized()
                flower = p+stalk*u(.234,.309)
                self.stalk(p,flower)
                self.rose(flower,out+d*.241+Z*u(.24,.8),u(.073,.096),rng)


def export(out,name,textures):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rng = Random(13617+list(SHRUBS).index(name))
    radius,height,budget = SHRUBS[name]
    paths,shoots = scaffold(name,rng)
    # The same voxel union and UV projection as the full-size Ford trees.
    LIMITS[name] = (.0062,budget,radius)
    bark,tris,chart = timber(paths,name)
    canopy = Canopy()
    canopy.grow(name,shoots,rng)
    pos = np.vstack((bark,canopy.vertices))
    faces = np.vstack((tris,np.array(canopy.faces)+len(bark)))
    uv = np.vstack((tile_uv(12,chart.reshape(-1,2)),canopy.uv))
    pos[:,:2] *= radius/np.hypot(*pos[:,:2].T).max()
    pos[:,2] *= height/pos[:,2].max()
    label = 'Grove_Ford'+name
    mesh = bpy.data.meshes.new(label)
    mesh.from_pydata(pos.tolist(),[],faces.tolist())
    mesh.update()
    assert not mesh.validate(verbose=True)
    assert len(uv)==len(mesh.loops) and np.all((uv>0.)&(uv<1.))
    assert np.isfinite(pos).all() and 2500<=len(faces)<=6000
    assert min(f.area for f in mesh.polygons)>1.e-12
    mesh.uv_layers.new(name='FordUnderstory').data.foreach_set('uv',uv.astype('f').ravel())
    mesh.polygons.foreach_set('use_smooth',np.ones(len(faces),bool))
    mesh.materials.append(material('Shrubs',*textures))
    ob = bpy.data.objects.new(label,mesh)
    bpy.context.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    print('FORD_SHRUB',label,len(faces),'triangles, height',height,'radius',radius,flush=True)
    bpy.ops.export_scene.gltf(filepath=str(out/(label+'.glb')),export_format='GLB',
                              use_selection=True,export_animations=False)


if __name__=='__main__':
    args = sys.argv[sys.argv.index('--')+1:]
    folder = Path(args[0]).resolve()
    folder.mkdir(parents=True,exist_ok=True)
    maps = atlas()
    for species in (args[1:] or SHRUBS):
        export(folder,species,maps)
