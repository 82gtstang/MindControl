"""Actual mesh head closeups; not a synthetic image or a texture refinement."""
import bpy, sys
from pathlib import Path
from mathutils import Vector
root=Path(sys.argv[sys.argv.index("--")+1])
out=root/"individual"/"Barmaid_NoTray"
bpy.ops.wm.open_mainfile(filepath=str(out/"Barmaid_NoTray.blend"))
scene=bpy.context.scene
meshes=[o for o in scene.objects if o.type=="MESH"]
bounds=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
lo=Vector(tuple(min(p[i] for p in bounds) for i in range(3)))
hi=Vector(tuple(max(p[i] for p in bounds) for i in range(3)))
height=hi.z-lo.z
if height<=1e-6: raise RuntimeError("Invalid upright character height")
# Center on the upper head geometry rather than on the arms or whole body.
head_points=[o.matrix_world@v.co for o in meshes for v in o.data.vertices if (o.matrix_world@v.co).z>hi.z-height*.13]
if not head_points: raise RuntimeError("No head points")
center=Vector(((min(p.x for p in head_points)+max(p.x for p in head_points))/2,(min(p.y for p in head_points)+max(p.y for p in head_points))/2,hi.z-height*.08))
cam=scene.camera
cam.data.type="ORTHO"
cam.data.ortho_scale=height*.24
scene.render.resolution_x=1200
scene.render.resolution_y=1200
for label,d in [("head-front",(0,-1,0)),("head-front-right",(.707,-.707,0)),("head-right",(1,0,0)),("head-back",(0,1,0)),("head-left",(-1,0,0)),("head-front-left",(-.707,-.707,0))]:
    cam.location=center+Vector(d).normalized()*height*3
    cam.rotation_euler=(center-cam.location).to_track_quat("-Z","Y").to_euler()
    scene.render.filepath=str(out/(label+".png"))
    bpy.ops.render.render(write_still=True)
