# Quick pictures of people without the game (Cycles), tiled into one; also bakes how much sky each point sees.
import math
import os

import bpy
import numpy as np
from mathutils import Vector

OUT = os.path.expanduser('~/RallyTools/out/crowd/').replace('\\', '/')
os.makedirs(OUT, exist_ok=True)


def scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine, s.cycles.device, s.cycles.use_denoising = 'CYCLES', 'CPU', True
    s.view_settings.view_transform = 'AgX'
    return s


def put(name, mesh, tint=None):
    v, n, c, m, e, t = mesh.data()
    q, k = np.stack([v[:, 0], -v[:, 2], v[:, 1]], -1), np.stack([n[:, 0], -n[:, 2], n[:, 1]], -1)
    me = bpy.data.meshes.new(name)
    me.from_pydata(q.tolist(), [], t.tolist())
    col = c.copy()
    if tint:
        for i, w in tint.items():
            col[m[:, 1].round() == i, :3] *= w
    me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', col.astype('f4').ravel())
    me.attributes.new('Rough', 'FLOAT', 'POINT').data.foreach_set('value', m[:, 0].astype('f4'))
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nt = mat.node_tree
    b, a, r = nt.nodes['Principled BSDF'], nt.nodes.new('ShaderNodeVertexColor'), nt.nodes.new('ShaderNodeAttribute')
    a.layer_name, r.attribute_name = 'Col', 'Rough'
    nt.links.new(a.outputs[0], b.inputs['Base Color']), nt.links.new(r.outputs['Fac'], b.inputs['Roughness'])
    me.materials.append(mat)
    me.polygons.foreach_set('use_smooth', np.ones(len(t), bool))
    me.normals_split_custom_set_from_vertices(k.tolist())
    me.update()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def show(items, name, views, res=(520, 900), samples=32):
    """items: (mesh, tint, x, z, yaw); views: (angle from the front to the person's right, distance, eye height, aim point, lens)."""
    s = scene()
    for i, (mesh, tint, x, z, yaw) in enumerate(items):
        o = put(f'p{i}', mesh, tint)
        o.location, o.rotation_euler = (x, -z, 0), (0, 0, yaw)
    w = bpy.data.worlds.new('w')
    s.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (.62, .72, .85, 1)
    w.node_tree.nodes['Background'].inputs[1].default_value = .75
    sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))
    sun.data.energy, sun.data.angle, sun.rotation_euler = 3.0, .02, (math.radians(50), 0, math.radians(-35))
    s.collection.objects.link(sun)
    g = bpy.data.meshes.new('ground')
    g.from_pydata([(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [], [(0, 1, 2, 3)])
    gm = bpy.data.materials.new('g')
    gm.use_nodes = True
    gm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.10, .10, .06, 1)
    g.materials.append(gm)
    s.collection.objects.link(bpy.data.objects.new('ground', g))
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
    s.collection.objects.link(cam)
    s.camera, s.cycles.samples = cam, samples
    cam.data.sensor_fit = 'VERTICAL'
    s.render.resolution_x, s.render.resolution_y = res
    files = []
    for i, (a, d, h, aim, lens) in enumerate(views):
        a = math.radians(a)
        aim = Vector((aim[0], -aim[2], aim[1]))
        cam.location = aim + Vector((math.sin(a) * d, math.cos(a) * d, h - aim.z))
        cam.rotation_euler, cam.data.lens = (aim - cam.location).to_track_quat('-Z', 'Y').to_euler(), lens
        f = f'{OUT}{name}_{i}.png'
        s.render.filepath = f
        bpy.ops.render.render(write_still=True)
        files.append(f)
    W, H = res
    img = np.ones((H, W * len(files), 4), 'f4')
    for i, f in enumerate(files):
        im = bpy.data.images.load(f)
        a = np.empty(W * H * 4, 'f4')
        im.pixels.foreach_get(a)
        img[:, i * W:(i + 1) * W] = a.reshape(H, W, 4)
        os.remove(f)
    o = bpy.data.images.new('tile', W * len(files), H)
    o.pixels.foreach_set(img.ravel())
    o.filepath_raw, o.file_format = f'{OUT}{name}.png', 'PNG'
    o.save()
    print('PICTURE', f'{OUT}{name}.png')


def shade(mesh, reach=.35, samples=64):
    """How open each point is (1 free, 0 shut in), into the colour's fourth number."""
    s = scene()
    w = bpy.data.worlds.new('w')
    s.world = w
    w.light_settings.distance = reach
    s.cycles.samples, s.cycles.use_denoising = samples, False
    s.render.bake.target = 'VERTEX_COLORS'
    o = put('p', mesh)
    o.data.color_attributes.new('AO', 'FLOAT_COLOR', 'POINT')
    o.data.color_attributes.active_color = o.data.color_attributes['AO']
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.bake(type='AO')
    a = np.empty(len(o.data.vertices) * 4, 'f4')
    o.data.color_attributes['AO'].data.foreach_get('color', a)
    a, k = np.clip(a.reshape(-1, 4)[:, 0], 0, 1), 0
    for c in mesh.c:
        c[:, 3] = a[k:k + len(c)]
        k += len(c)
