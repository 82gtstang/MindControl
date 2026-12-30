"""Lighting and saved work cameras. These do not enter the mobile stream."""
def point(o,at):
    o.rotation_euler=(Vector(at)-o.location).to_track_quat('-Z','Y').to_euler()
def camera(name,loc,at,lens=50):
    c=bpy.data.cameras.new(name)
    c.lens=lens
    c.clip_end=1000
    o=bpy.data.objects.new(name,c)
    scene.collection.objects.link(o)
    o.location=loc
    point(o,at)
    return o
c=camera('01   The Crown Hall',(0.52,-50,27.8),(0,0,3.19),45)
camera('02   Approach the throne',(0,-8.4,2.18),(0,10,4.07),31)
camera('03   The armory',(-4.83,-12.95,2.45),(-9.65,-9.78,1.09),25)
camera('04   The royal kitchens',(5.2,-12.6,2.4),(10.66,-9.77,1.35),24)
camera('05   Western study',(-10.02,7.34,6.4),(-9.77,13.28,6.01),22)
camera('06   Upper bridge',(17.26,-5.47,8.5),(12,7.5,4.13),29)
scene.camera=c
scene.world=bpy.data.worlds.new('Morning haze')
scene.world.use_nodes=True
bg=scene.world.node_tree.nodes.get('Background')
bg.inputs[0].default_value=(.58,.75,1.,1)
bg.inputs[1].default_value=.475
sun=bpy.data.lights.new('Late morning','SUN')
sun.angle=.136
sun.energy=3.35
sun.color=(1.,.82,.592)
o=bpy.data.objects.new('Late morning',sun)
scene.collection.objects.link(o)
o.location=(-18,6,16)
point(o,(0,0,0))
l=bpy.data.lights.new('High skylight','AREA')
l.energy=1840
l.shape='DISK'
l.size=10
l.color=(1.,.932,.849)
o=bpy.data.objects.new('High skylight',l)
scene.collection.objects.link(o)
o.location=(5,-5,16)
point(o,(0,5,2))
# A slate plinth stands in for the existing palace terrace in the game.
bpy.ops.mesh.primitive_cube_add(size=1,location=(0,0,-.28))
plinth=bpy.context.object
plinth.name='Studio only | Existing rooftop'
plinth.dimensions=(39,31.8,.52)
plinth.data.materials.append(mat('#645e5a'))
bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
b=plinth.modifiers.new('Chamfer','BEVEL')
b.width=.14
b.segments=3
scene.render.engine='CYCLES'
scene.cycles.samples=104
scene.cycles.max_bounces=3
scene.cycles.caustics_reflective=False
scene.cycles.caustics_refractive=False
scene.cycles.sample_clamp_indirect=1.35
scene.cycles.sample_clamp_direct=6.0
scene.cycles.use_adaptive_sampling=True
scene.cycles.adaptive_threshold=.018
scene.cycles.use_light_tree=True
scene.cycles.use_denoising=False
scene.render.resolution_x=1800
scene.render.resolution_y=1200
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.18
finish.studio_lights(scene,16,[])
scene.use_nodes=True
tree=scene.node_tree
tree.nodes.clear()
rl=tree.nodes.new('CompositorNodeRLayers')
gl=tree.nodes.new('CompositorNodeGlare')
gl.glare_type='FOG_GLOW'
gl.quality='HIGH'
gl.threshold=1.9
gl.size=6
gl.mix=-.76
output=tree.nodes.new('CompositorNodeComposite')
tree.links.new(rl.outputs['Image'],gl.inputs['Image'])
tree.links.new(gl.outputs['Image'],output.inputs['Image'])
bpy.ops.object.select_all(action='DESELECT')
bpy.context.view_layer.objects.active=c
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.clip_end=2000
            space.overlay.show_overlays=False
            space.shading.color_type='MATERIAL'
            space.shading.show_cavity=True
            space.shading.cavity_type='WORLD'
            space.region_3d.view_distance=32.
            space.region_3d.view_perspective='CAMERA'
            space.region_3d.view_camera_zoom=5
scene.render.filepath='//Ravenhollow-Crown-Hall.png'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Ravenhollow-Crown-Hall.blend'),compress=True)
if '--preview' in args:
    scene.render.resolution_percentage=55
    scene.cycles.samples=10
    scene.render.filepath=str(out/'preview.png')
    bpy.ops.render.render(write_still=True)
