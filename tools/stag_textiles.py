"""Bake colour and relief maps for the Stag Inn using standard glTF materials."""
import bpy
import numpy as np
from math import pi, tau


def _finish(name, rgb, relief, strength, roughness):
    # A tangent-space map keeps the pile and stitching visible in grazing light.
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    connect = mat.node_tree.links.new
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = roughness
    h, w = relief.shape
    dx = np.roll(relief,1,1)-np.roll(relief,-1,1)
    dy = np.roll(relief,1,0)-np.roll(relief,-1,0)
    normal = np.stack((dx*strength,dy*strength,np.ones_like(dx)),axis=-1)
    normal = .5+.5*normal/np.linalg.norm(normal,axis=-1,keepdims=True)
    for channel, values in (("Base Color",rgb),("Normal",normal)):
        image = bpy.data.images.new(name+" "+channel,w,h,alpha=False)
        if channel == "Normal":
            image.colorspace_settings.name = "Non-Color"
        data = np.ones((h,w,4),np.float32)
        data[:,:,:3] = np.clip(values,0,1)
        image.pixels.foreach_set(data.ravel())
        image.pack()
        tex = nodes.new("ShaderNodeTexImage")
        tex.image = image
        output = tex.outputs["Color"]
        if channel == "Normal":
            bump = nodes.new("ShaderNodeNormalMap")
            connect(output,bump.inputs["Color"])
            output = bump.outputs["Normal"]
        connect(output,bsdf.inputs[channel])
    return mat


def upholstery():
    # The joinery's grain UVs span 99 x 175 cm. Cut diamonds 16 x 17.5 cm.
    y,x = np.mgrid[:512,:512].astype(np.float32)/512
    a,b = (x*6+y*10)%1-.5, (x*6-y*10)%1-.5
    seam = .5-np.maximum(abs(a),abs(b))
    d = np.hypot(.5-abs(a),.5-abs(b))
    near = np.minimum(abs(a),abs(b))
    nails = d < .065
    stitch = (abs(seam-.053)<.012) & ((near*15)%1<.59)
    grain = np.random.default_rng(309).standard_normal(x.shape).astype(np.float32)
    pad = np.sqrt(np.maximum(0,(1-4*a*a)*(1-4*b*b)))
    value = .55+.6*pad-.32*np.exp(-45*seam)+.08*grain
    rgb = value[:,:,None]*np.array([.175,.039,.019])
    rgb[stitch] = [.44,.211,.083]
    rgb[nails] = [.73,.406,.119]
    return _finish("Stag_Cordovan",rgb,pad+.31*nails+.08*stitch+.03*grain,1.3,.45)


def _damask():
    # Four colourways in one mobile material. Pattern border follows each piece
    # rather than tiling across seams in a world-space projection.
    y,x = (np.mgrid[:512,:512].astype(np.float32)-255.5)/248
    r = np.hypot(x,y)
    a = np.arctan2(y,x)
    edge = np.maximum(abs(x),abs(y))
    run = np.where(abs(x)>abs(y),y,x)
    cross = np.cos(6*pi*x)*np.cos(6*pi*y)
    leaves = np.abs(np.sin(3*pi*x)*np.sin(3*pi*y))
    emboss = np.exp(-25*abs(cross-.25))
    # Floriate rosette, with eight trefoil tips inside a knotted ring.
    lobe = np.cos(8*a)
    orbit = .483+.064*lobe+.014*np.cos(16*a)
    burst = r/(.69+.19*lobe)
    oval = np.hypot((abs(x)-.60)*1.14,(abs(y)-.60)*1.14)
    vine = .916+.034*np.sin(10*pi*run)
    wave = np.abs(np.cos(10*pi*run))
    stroke = ((abs(edge-.982)<.010)|(abs(edge-.868)<.008)|
              (abs(edge-.812)<.006)|(abs(edge-.840)<.004)|
              (abs(edge-vine)<.009)|((abs(edge-.918)+wave*.04)<.02)|
              (abs(oval-.147)<.010)|(oval<.036)|
              (abs(r-orbit)<.014)|(abs(r-orbit-.045)<.006)|
              (abs(r-.336)<.010)|(abs(r-.387)<.007)|
              (abs(r-.313)<.024*(lobe+.32))|
              (abs(burst-.254)<.015)|(abs(burst-.153)<.011)|
              (r<.055)|((r>.593)&(r<.75-abs(np.sin(4*a))*.89)))
    # Diamonds set on the diagonal paths between the rosette and the border.
    flower = np.arctan2(abs(y)-.60,abs(x)-.60)
    stroke |= (oval<.103+.023*np.cos(6*flower))&(oval>.054)
    shade = 1+.17*cross+.35*emboss+.17*leaves
    shade[(abs(edge-.916)<.043)|(abs(r-orbit-.025)<.022)] *= .46
    shade[(burst<.25)|(r<.328)] *= 1.62
    grain = np.random.default_rng(441).standard_normal(x.shape).astype(np.float32)
    slub = 1+.14*np.sin(89*pi*x)*np.cos(92*pi*y)+.125*grain
    colors = np.empty((1024,1024,3),np.float32)
    relief = np.empty((1024,1024),np.float32)
    for i,tint in enumerate(((.012,.139,.089),(.253,.018,.039),
                             (.024,.071,.222),(.167,.022,.111))):
        mat = shade[:,:,None]*np.array(tint)
        mat[stroke] = (.84,.47,.136)
        mat[stroke & ((edge<.86)&(r>.54))] = (.82,.616,.28)
        u,v = 512*(i%2),512*(i//2)
        colors[v:v+512,u:u+512] = mat*slub[:,:,None]
        relief[v:v+512,u:u+512] = .27*shade+stroke*.63+.051*grain
    return _finish("Stag_Damask",colors,relief,.64,.73)


class Damask:
    """Batch the cut pieces in one material slot, sharing an inset UV atlas."""
    def __init__(self):
        self.verts, self.faces, self.coords = [],[],[]

    def panel(self, shade, corners, crop=(0.,0.,1.,1.)):
        i = ("Emerald","Claret","Sapphire","Velvet").index(shade)
        x,y,w,h = crop
        for pt,(u,v) in zip(corners,((x,y),(x+w,y),(x+w,y+h),(x,y+h))):
            self.verts.append(tuple(.01*a for a in pt))
            self.coords.append(((i%2*512+8+496*u)/1024,(i//2*512+8+496*v)/1024))
        self.faces.append(tuple(range(len(self.verts)-4,len(self.verts))))

    def flat(self,shade,x,y,z,w,d):
        self.panel(shade,[(x+u*w/2,y+v*d/2,z) for u,v in ((-1,-1),(1,-1),(1,1),(-1,1))])

    def finish(self):
        mesh = bpy.data.meshes.new("Tailored linen")
        mesh.from_pydata(self.verts,[],self.faces)
        mesh.update()
        uv = mesh.uv_layers.new(name="UVMap")
        uv.data.foreach_set("uv",np.array(self.coords,np.float32).ravel())
        obj = bpy.data.objects.new("Tailored linen",mesh)
        bpy.context.collection.objects.link(obj)
        mesh.materials.append(_damask())


def veneer():
    # Book-matched burr with curled pores. Four pairs of eyes in each repeat.
    y,x = np.mgrid[:512,:512].astype(np.float32)/512
    noise = np.random.default_rng(887).standard_normal(x.shape).astype(np.float32)
    knot = np.cos(2*tau*x+.38*np.sin(y*tau*4))+.46*np.cos(3*tau*y)
    ray = 24*knot+8*np.sin(tau*(x+y))+.47*np.sin(55*tau*x)
    grain = np.sin(ray+.17*noise)
    cut = np.sin(tau*(31*x+2*y)+2*knot)
    pores = np.maximum(.0, np.sin(ray*5+noise)-.71)
    value = 1+.14*grain+.06*cut+.12*noise+.12*knot-.79*pores
    rgb = value[:,:,None]*np.array([.246,.073,.025])
    return _finish("Stag_WalnutBurr",rgb,grain+.25*cut-pores,.18,.32)
