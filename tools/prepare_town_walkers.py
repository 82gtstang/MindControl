"""Blender 4.3: blender -b -P tools/prepare_town_walkers.py -- <rigged GLB directory> [start end].
Reduce the approved Ravenshollow rigs to one draw call, one 512² atlas and one
in-place cycle each. World movement is handled by the game, never the clip.
"""
from pathlib import Path
import sys
import bpy
import json
import struct
import numpy as np

args = sys.argv[sys.argv.index('--') + 1:]
source = Path(args[0]).resolve()
target = Path(__file__).resolve().parents[1] / 'assets' / 'walkers'
target.mkdir(parents=True, exist_ok=True)


def scene_and_mesh(file):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.fps = 30
    bpy.ops.import_scene.gltf(filepath=str(file))
    rig, = [o for o in scene.objects if o.type == 'ARMATURE']
    obj, = [o for o in scene.objects if o.type == 'MESH' and o.find_armature()]
    return scene, rig, obj


def build(number):
    label = 'W%02d' % number
    file, = source.glob('%02d-*.glb' % number)
    scene, rig, body = scene_and_mesh(file)
    scene.frame_start, scene.frame_end = 0, 33
    tracks = rig.animation_data
    active = tracks.action
    assert active.name.startswith('Walk_InPlace')
    tracks.action = None
    for track in list(tracks.nla_tracks):
        tracks.nla_tracks.remove(track)
    for bone in rig.pose.bones:
        bone.matrix_basis.identity()
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = body
    body.select_set(True)
    mod = body.modifiers.new('Mobile silhouette', 'DECIMATE')
    mod.ratio = min(1.0, 8000.0 / len(body.data.polygons))
    bpy.ops.object.modifier_move_to_index(modifier=mod.name, index=0)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    body.name = body.data.name = label
    rig.name = rig.data.name = 'Rig_' + label
    rig.select_set(True)
    for clip in list(bpy.data.actions):
        if clip != active:
            bpy.data.actions.remove(clip)
    active.name = 'Walk'
    tracks.action = active
    scene.frame_set(0)
    material, = body.data.materials
    material.name = 'Cloth_' + label
    texture, = [node.image for node in material.node_tree.nodes if node.type == 'TEX_IMAGE']
    texture.name = 'Atlas_' + label
    texture.scale(512, 512)
    texture.pack()
    output = target / (label + '.glb')
    bpy.ops.export_scene.gltf(
        filepath=str(output), export_format='GLB', use_selection=True,
        export_image_format='JPEG', export_jpeg_quality=93,
        export_animation_mode='ACTIONS', export_frame_range=True,
        export_frame_step=1, export_force_sampling=True, export_all_influences=False)
    data = output.read_bytes()
    doc = json.loads(data[20:20 + struct.unpack_from('<I', data, 12)[0]])
    assert len(doc['animations']) == len(doc['skins']) == len(doc['images']) == 1
    assert len(doc['skins'][0]['joints']) == 31
    # Verify the reduced GLB after export, including skin transforms and floor contact.
    scene, rig, obj = scene_and_mesh(output)
    assert np.allclose(rig.animation_data.action.frame_range, [0., 33.], atol=.01)
    low, high = [], []
    for frame in range(34):
        scene.frame_set(frame)
        evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
        verts = np.empty(len(evaluated.data.vertices)*3, np.float32)
        evaluated.data.vertices.foreach_get('co', verts)
        z = verts.reshape(-1, 3)[:, 2]
        low.append(z.min())
        high.append(z.max())
        assert rig.pose.bones['root'].head.length < .001
    print('ROSTER', file.stem, len(data), len(obj.data.polygons),
          'feet', min(low), max(low), 'crown', min(high), max(high), flush=True)
    assert min(low) > -0.06 and max(low) < .055 and 1.48 < min(high) <= max(high) < 2.05


for index in range(int(args[1]) if len(args)>1 else 1, (int(args[2]) if len(args)>2 else 50)+1):
    build(index)
