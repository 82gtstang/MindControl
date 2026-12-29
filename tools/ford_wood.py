"""Bark details for the moss patches and Maggie's oak.

blender -b -t 2 --python-exit-code 1 -P tools/ford_wood.py -- OUTPUT_DIR
Both mobile meshes share the same pair of embedded colour and normal maps.
The perch branch is authored along +Z, from the origin to 2.09 metres.
"""
from math import cos, sin, tau
from pathlib import Path
from random import Random
import sys

import bpy
import numpy as np
from mathutils import Vector

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ford_trees import LIMITS, timber
from river_wood import bark, rasterize


def snag():
    # Scale this small tree up for the same ring density and welded collars
    # used for the mature Ford trees. Restore metre units after remeshing.
    paths = []
    def limb(points, radii):
        paths.append(([Vector(p) * 4. for p in points], [r * 4. for r in radii]))

    limb([(0, 0, -.072), (.026, .012, .21), (.056, 0, .54),
          (.043, .012, .78), (.081, .008, 1.035), (.084, .008, 1.23)],
         [.28, .216, .174, .178, .148, .137])
    limb([(.052, .03, .52), (.113, .081, .682), (.234, .111, .806),
          (.37, .121, .90), (.426, .185, 1.036)],
         [.145, .132, .101, .078, .066])
    limb([(.045, .013, .681), (-.092, -.048, .752), (-.153, -.134, .856),
          (-.147, -.161, .927)], [.118, .095, .069, .054])
    # A healed knot projects slightly past the bark on the downslope side.
    limb([(.069, -.1, .41), (.115, -.176, .483)], [.089, .051])
    rng = Random(887)
    for j in range(7):
        a = (j + rng.uniform(-.14, .14)) * tau / 7
        bend = rng.uniform(-.44, .44)
        def root(distance, turn, z):
            return (distance * cos(a + turn), distance * sin(a + turn), z)
        limb([root(.105, 0, rng.uniform(.33, .61)), root(.196, .04, .224),
              root(.275, bend * .39, .102), root(.353, bend * .74, .037),
              root(rng.uniform(.42, .55), bend, -.066)], [.074, .087, .087, .061, .026])

    LIMITS['Snag'] = (.023, 5480, 2.5)
    points, faces, uv = timber(paths, 'Snag')
    points /= 4.
    return points, faces, uv


def broken_end(points):
    # Uneven weathering toward the pith and split fibres near the rim.
    # Deform after painting so that the end grain follows the splinters.
    x, y, z = points.T
    a, r = np.arctan2(y - .008, x - .084), np.hypot(y - .008, x - .084)
    lip = np.clip((r - .054) / .08, 0., 1.)
    split = .05*np.sin(a+.45) + .033*np.cos(4*a) + .026*np.cos(9*a) + .012*np.sin(17*a)
    z += np.clip((z - 1.05) / .18, 0., 1.) * (lip * (.076 + split) - .08)
    for cx, cy, height in ((.426, .185, 1.036), (-.147, -.161, .927)):
        d = np.hypot(x - cx, y - cy)
        z += .026 * np.sin(132*x - 49*y) * np.clip((z-height+.06)*17, 0., 1.) * (d < .1)


def bough(size):
    # Keep the two end centres precise. Shallow flutes and bark collars
    # interrupt the taper without displacing the character's support.
    points, faces, uv = [], [], []
    sides, steps = 38, 35
    def triangle(indices, coords):
        faces.append(indices)
        uv.append(coords)
    def chart(j, i):
        return ((68 + (size-136)*j/steps) / size, (6 + (size//4-12)*i/sides) / size)
    for j in range(steps+1):
        t = j / steps
        z = 2.09*t
        if j == 1: z = .012
        if j == steps-1: z = 2.078
        x = .04*sin(2.5*tau*t)*sin(.5*tau*t)
        y = .048*sin(1.08*tau*t)*sin(.5*tau*t)
        radius = .134 - .043*t + .014*(1.-t)**9 + .006*t**8
        if j in (0, steps): radius *= .91
        radius += .016*np.exp(-((t-.415)/.046)**2) + .009*np.exp(-((t-.72)/.027)**2)
        for i in range(sides):
            a = tau*i/sides
            r = radius * (1. + .054*sin(4*a+z) + .027*cos(9*a-z) + .021*sin(15*a+2*z))
            points.append((x + r*cos(a), y + r*sin(a), z))
            if j:
                k = (j-1)*sides
                p, q = k+i, k+(i+1)%sides
                u, v = chart(j-1, i), chart(j-1, i+1)
                w, h = chart(j, i), chart(j, i+1)
                triangle((p, q, q+sides), (u, v, h))
                triangle((p, q+sides, p+sides), (u, h, w))
    for j, cx in ((0, 34), (steps, size-34)):
        points.append((0, 0, 2.09*j/steps))
        def cap(i):
            a = tau*i/sides
            return ((cx+27*cos(a))/size, (size/8+27*sin(a))/size)
        for i in range(sides):
            a, b = (i, i+1) if j else (i+1, i)
            triangle((len(points)-1, j*sides+a%sides, j*sides+b%sides),
                     ((cx/size, .125), cap(a), cap(b)))
    return np.asarray(points, np.float32), np.asarray(faces), np.asarray(uv, np.float32)


def paint(size, trunk, branch):
    # The tree baker reserves the bottom quarter for foliage. It holds the
    # entire bough here, so both meshes can share one mobile material.
    pos, faces, chart = trunk
    uv, mapped = rasterize(pos, faces, chart, size)
    wood, tris, strip = branch
    # Invert the baker's five-texel border for the strip and then take its
    # first quarter, leaving five or more texels of bleed on every side.
    bottom = size//4
    _, strip_map = rasterize(wood, tris, (strip*size-5)/[size-10, size-bottom-10], size)
    mapped = np.vstack((strip_map[:bottom], mapped))
    good = np.isfinite(mapped[:, :, 0])
    rgb = np.full((size, size, 3), (.106, .07, .042), np.float32)
    relief = np.zeros((size, size), np.float32)
    for region, living in ((slice(bottom, None), False), (slice(0, bottom), True)):
        valid = good[region]
        p = mapped[region][valid]
        xyz = p.copy()
        if living:
            xyz[:, 2] += 1.6
        color, height = bark(xyz)
        # Narrower fissures and cork scales on the smaller pieces.
        finer, grain = bark(xyz * 1.94)
        color = .38*color + .62*finer
        height = .44*height + .74*grain
        x, y, z = p.T
        if not living:
            age = np.clip(.44*z + .18*np.sin(x*34-y*11), 0., .7)
            grey = color.mean(axis=1)[:, None] * (1.24, 1.22, 1.13)
            color += age[:, None] * (grey-color)
            exposed = np.clip((z-1.206)*49., 0., 1.)
            r = np.hypot(x-.084, y-.008)
        else:
            exposed = np.clip((z-2.074)*64., 0., 1.)
            r = np.hypot(x, y)
        # End grain, radial checks and the dark band below the bark.
        a = np.arctan2(y, x if living else x-.084)
        grain = .72 + 1.6*r + .2*np.sin(r*489.+.83*np.cos(5*a)) + .27*height
        checks = np.clip((np.cos(7*a+.8*np.sin(5*a)+.26*np.sin(54*r))-.95)*15., 0., 1.)
        grain *= 1.-checks*np.clip((r-.045)*30., 0., 1.)
        exposed *= np.clip(((.091 if living else .128)-r)*103., 0., 1.)
        color += exposed[:, None] * (grain[:, None]*(.243, .158, .096)-color)
        rgb[region][valid] = color
        relief[region][valid] = height + .36*exposed*grain
    for _ in range(5):
        for axis, step in ((0, 1), (0, -1), (1, 1), (1, -1)):
            extend = ~good & np.roll(good, step, axis)
            rgb[extend] = np.roll(rgb, step, axis)[extend]
            relief[extend] = np.roll(relief, step, axis)[extend]
            good |= extend
    dy, dx = np.gradient(relief)
    normal = np.stack((-1.38*dx, -1.38*dy, np.ones_like(dx)), axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    encoded = np.where(rgb > .0031308, 1.055*rgb**(1./2.4)-.055, rgb*12.92)
    return uv, encoded, normal*.5+.5


def shader(albedo, relief):
    mat = bpy.data.materials.new('RavenRiver_Wood')
    mat.use_nodes = True
    graph = mat.node_tree
    bsdf = graph.nodes.get('Principled BSDF')
    bsdf.inputs['Roughness'].default_value = .86
    for rgb, name in ((albedo, 'Albedo'), (relief, 'Normal')):
        h, w, _ = rgb.shape
        im = bpy.data.images.new('FordWood_'+name, w, h, alpha=False)
        if name == 'Normal':
            im.colorspace_settings.name = 'Non-Color'
        rgba = np.ones((h, w, 4), np.float32)
        rgba[:, :, :3] = np.clip(rgb, 0., 1.)
        im.pixels.foreach_set(rgba.ravel())
        im.update()
        im.pack()
        tex = graph.nodes.new('ShaderNodeTexImage')
        tex.image = im
        if name == 'Normal':
            n = graph.nodes.new('ShaderNodeNormalMap')
            graph.links.new(tex.outputs['Color'], n.inputs['Color'])
            graph.links.new(n.outputs['Normal'], bsdf.inputs['Normal'])
        else:
            graph.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])
    return mat


def export(out, name, pos, faces, uv, mat):
    name = 'Grove_Ford' + name
    assert 1250 <= len(faces) <= 6000
    assert np.isfinite(pos).all() and 0. <= uv.min() and uv.max() <= 1.
    a, b, c = pos[faces].transpose(1, 0, 2)
    assert np.min(np.linalg.norm(np.cross(b-a, c-a), axis=1)) > 1.e-11
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(pos.tolist(), [], faces.tolist())
    mesh.update()
    mesh.uv_layers.new(name='UVMap').data.foreach_set('uv', uv.astype(np.float32).ravel())
    mesh.polygons.foreach_set('use_smooth', np.ones(len(faces), bool))
    mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.gltf(filepath=str(out/(name+'.glb')), export_format='GLB',
                              use_selection=True, export_animations=False)
    print('FORD_WOOD', name, len(faces), 'triangles', 'bounds', pos.min(axis=0), pos.max(axis=0))


def main():
    out = Path(sys.argv[sys.argv.index('--')+1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    size = 1024
    trunk, branch = snag(), bough(size)
    chart, albedo, relief = paint(size, trunk, branch)
    broken_end(trunk[0])
    mat = shader(albedo, relief)
    export(out, 'Snag', trunk[0], trunk[1], chart, mat)
    export(out, 'Bough', *branch, mat)


if __name__ == '__main__':
    main()
