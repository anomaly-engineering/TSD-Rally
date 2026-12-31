# Quick look at a model without the game: Cycles pictures, tiled into one. Also bakes how much sky each point sees.
import math
import os

import bpy
import numpy as np

import lib

OUT = __import__("os").path.expanduser('~/RallyTools/out/').replace("\\", "/")
WHEELS = [(-.781, -1.15), (.781, -1.15), (-.781, 1.40), (.781, 1.40)]
BLUE = (.008, .045, .24)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    s.cycles.device = 'CPU'
    s.cycles.use_denoising = True
    s.view_settings.view_transform = 'AgX'
    return s


def to_blender(name, mesh, mats):
    v, n, c, m, e, t = mesh.data()
    q = np.stack([v[:, 0], -v[:, 2], v[:, 1]], -1)     # x right, y forward, z up
    k = np.stack([n[:, 0], -n[:, 2], n[:, 1]], -1)
    me = bpy.data.meshes.new(name)
    f = np.cross(q[t[:, 1]] - q[t[:, 0]], q[t[:, 2]] - q[t[:, 0]])
    flip = (f * k[t].sum(1)).sum(1) < 0
    t = t.copy()
    t[flip] = t[flip][:, [0, 2, 1]]
    me.from_pydata(q.tolist(), [], t.tolist())
    at = me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT')
    ids = m[:, 2].round().astype(int)
    col = c.copy()
    col[np.isin(ids, (1, 8, 10)), :3] = BLUE
    col[ids == 14, :3] = (.7, .71, .72)
    at.data.foreach_set('color', col.astype('f4').ravel())
    for a, x in (('Rough', m[:, 0]), ('Metal', m[:, 1])):
        b = me.attributes.new(a, 'FLOAT', 'POINT')
        b.data.foreach_set('value', x.astype('f4'))
    kinds = ids[t[:, 0]]
    use = sorted(set(kinds.tolist()))
    slot = {}
    for i in use:
        slot[i] = len(me.materials)
        me.materials.append(mats(i))
    me.polygons.foreach_set('material_index', np.array([slot[i] for i in kinds.tolist()], 'i4'))
    me.polygons.foreach_set('use_smooth', np.ones(len(t), bool))
    me.normals_split_custom_set_from_vertices(k.tolist())
    me.update()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


_cache = {}


def material(i):
    if i in _cache:
        return _cache[i]
    m = bpy.data.materials.new(f'id{i}')
    m.use_nodes = True
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    a = nt.nodes.new('ShaderNodeVertexColor')
    a.layer_name = 'Col'
    nt.links.new(a.outputs[0], b.inputs['Base Color'])
    for n, s in (('Rough', 'Roughness'), ('Metal', 'Metallic')):
        q = nt.nodes.new('ShaderNodeAttribute')
        q.attribute_name = n
        nt.links.new(q.outputs['Fac'], b.inputs[s])
    if i in (1, 8, 10, 14):
        b.inputs['Coat Weight'].default_value, b.inputs['Coat Roughness'].default_value = 1, .03
    if i in (lib.GLASS, lib.CLEAR, lib.REDLENS):
        for l in list(b.inputs['Roughness'].links) + list(b.inputs['Metallic'].links):
            nt.links.remove(l)
        b.inputs['Roughness'].default_value, b.inputs['Metallic'].default_value = .02, 0
        # thin glass: see through it without bending
        t, g, mx, fr, o = nt.nodes.new('ShaderNodeBsdfTransparent'), nt.nodes.new('ShaderNodeBsdfGlossy'), nt.nodes.new('ShaderNodeMixShader'), nt.nodes.new('ShaderNodeMath'), nt.nodes['Material Output']
        t.inputs[0].default_value = {lib.GLASS: (.62, .68, .66, 1), lib.CLEAR: (.95, .95, .95, 1), lib.REDLENS: (.7, .03, .02, 1)}[i]
        g.inputs['Roughness'].default_value = .01
        lw = nt.nodes.new('ShaderNodeLayerWeight')
        lw.inputs[0].default_value = .5
        fr.operation, fr.use_clamp = 'MULTIPLY_ADD', True  # the same from both sides
        pw = nt.nodes.new('ShaderNodeMath')
        pw.operation = 'POWER'
        pw.inputs[1].default_value = 5
        nt.links.new(lw.outputs['Facing'], pw.inputs[0]), nt.links.new(pw.outputs[0], fr.inputs[0])
        fr.inputs[1].default_value, fr.inputs[2].default_value = .92, .05
        nt.links.new(fr.outputs[0], mx.inputs[0]), nt.links.new(t.outputs[0], mx.inputs[1]), nt.links.new(g.outputs[0], mx.inputs[2]), nt.links.new(mx.outputs[0], o.inputs[0])
    if i in (lib.LAMP, lib.TAIL):
        b.inputs['Emission Color'].default_value, b.inputs['Emission Strength'].default_value = ((1, .95, .85, 1), 3) if i == lib.LAMP else ((1, .03, .01, 1), .5)
    _cache[i] = m
    return m


def place(parts):
    from styles import S
    objs, big = [], S.sc and S.ride[0]
    _cache.clear()
    if S.buggy:
        import buggy
        parts = {**{k: v for k, v in parts.items() if k not in ('Arm', 'Shock')}, 'Standing': buggy.standing(parts)}
    for n, p in parts.items():
        if not p.count:
            continue
        if n in ('Wheel', 'Caliper'):
            for x, z in WHEELS:
                o = to_blender(n, p, material)
                o.location = (x, -z, -.155)
                o.scale = (-1 if x < 0 else 1, 1, 1)
                if big:
                    o.location, o.scale = (x * S.ride[1], -z * S.sc[2], -.155 * S.sc[1]), (-big if x < 0 else big, big, big)
                if S.buggy:
                    o.location = (.8 if x > 0 else -.8, 1.35 if z < 0 else -1.15, -.205)
                objs.append(o)
        elif n == 'Steer':
            o = to_blender(n, p, material)
            k = S.sc or (1, 1, 1)
            o.location, o.rotation_euler, o.scale = (-.36 * k[0], .02 * k[2], .272 * k[1]), (-.36, 0, 0), (k[0],) * 3
            objs.append(o)
        else:
            objs.append(to_blender(n, p, material))
            if big:
                objs[-1].scale = (S.sc[0], S.sc[2], S.sc[0] if n == 'Crew' else S.sc[1])      # people are not stretched upwards
                if n == 'Crew':
                    objs[-1].location.z = .665 * (S.sc[1] - S.sc[0])
    return objs


VIEWS = {  # angle from the nose to the right in degrees, distance, height, aim (x, y, z), lens
    'front34': (-38, 6.4, .55, (0, .18, -.1), 60), 'side': (-90, 8.2, .35, (0, .2, 0), 60), 'rear34': (-142, 6.4, .75, (0, .18, .1), 60),
    'bed': (-150, 4.2, 2.0, (0, .45, 1.6), 60), 'front': (0, 7, .35, (0, .2, 0), 60), 'rear': (180, 7, .45, (0, .2, 0), 60), 'high': (-35, 6.5, 2.6, (0, .1, 0), 60),
    'cowl': (-60, 1.6, .7, (-.68, .42, -.6), 60), 'nose': (-12, 3.2, .3, (0, .05, -1.9), 60), 'seam': (-168, 1.2, .3, (-.4, .09, 1.9), 60), 'lamp': (-28, 2.0, .35, (-.5, .12, -1.75), 60), 'wheel': (-75, 1.9, .1, (-.85, -.13, -1.15), 60), 'tail': (-155, 2.0, .45, (-.5, .2, 1.8), 60), 'quarter': (-125, 2.3, .55, (-.85, .22, 1.25), 60), 'door': (-80, 2.4, .7, (-.7, .35, .1), 60),
}


def show(parts, name, views=('front34', 'side', 'rear34', 'high'), res=(960, 600), samples=40, eye=False):
    s = reset()
    place(parts)
    from styles import S
    low = S.ride[2] if S.sc else -.48
    w = bpy.data.worlds.new('w')
    s.world = w
    w.use_nodes = True
    nt = w.node_tree
    sky = nt.nodes.new('ShaderNodeTexGradient')
    co, ramp = nt.nodes.new('ShaderNodeTexCoord'), nt.nodes.new('ShaderNodeValToRGB')
    sep, mul = nt.nodes.new('ShaderNodeSeparateXYZ'), nt.nodes.new('ShaderNodeMapRange')
    nt.nodes.remove(sky)
    mul.inputs[1].default_value, mul.inputs[2].default_value = -.15, 1
    nt.links.new(co.outputs['Generated'], sep.inputs[0]), nt.links.new(sep.outputs[2], mul.inputs[0]), nt.links.new(mul.outputs[0], ramp.inputs[0]), nt.links.new(ramp.outputs[0], nt.nodes['Background'].inputs[0])
    el = ramp.color_ramp.elements
    el[0].position, el[0].color = .10, (.10, .09, .07, 1)
    el[1].position, el[1].color = 1, (.25, .45, .85, 1)
    for p, c in ((.13, (.12, .13, .09, 1)), (.16, (.75, .82, .9, 1)), (.40, (.45, .62, .9, 1))):
        q = el.new(p)
        q.color = c
    nt.nodes['Background'].inputs[1].default_value = .9
    sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))
    sun.data.energy, sun.data.angle, sun.rotation_euler = 3.2, .01, (math.radians(48), 0, math.radians(150))
    s.collection.objects.link(sun)
    g = bpy.data.meshes.new('ground')
    g.from_pydata([(-30, -30, low), (30, -30, low), (30, 30, low), (-30, 30, low)], [], [(0, 1, 2, 3)])
    gm = bpy.data.materials.new('g')
    gm.use_nodes = True
    gm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.16, .15, .14, 1)
    gm.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .85
    g.materials.append(gm)
    s.collection.objects.link(bpy.data.objects.new('ground', g))
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
    s.collection.objects.link(cam)
    s.camera = cam
    s.cycles.samples = samples
    s.render.resolution_x, s.render.resolution_y = res
    from mathutils import Vector
    files = []
    for v in views:
        for o in s.objects:
            if o.name.startswith('Crew'):
                o.hide_render = v == 'eye'
        if v == 'eye':
            cam.location, cam.rotation_euler, cam.data.angle = (-.36, -.56, .635), (math.radians(90 - 7), 0, 0), math.radians(88)
            cam.data.clip_start = .02
        else:
            a, d, h, (ax, ay, az), lens = VIEWS[v]
            a = math.radians(a)
            d = d * (1.25 if S.bed else 1.1) if S.sc else d
            aim = Vector((ax, -az, ay))
            cam.location = aim + Vector((math.sin(a) * d, math.cos(a) * d, h))
            cam.rotation_euler = (aim - cam.location).to_track_quat('-Z', 'Y').to_euler()
            cam.data.lens = lens
        f = f'{OUT}{name}_{v}.png'
        s.render.filepath = f
        bpy.ops.render.render(write_still=True)
        files.append(f)
    tile(files, f'{OUT}{name}.png', res)


def tile(files, out, res):
    c = 2 if len(files) > 1 else 1
    r = (len(files) + c - 1) // c
    W, H = res
    img = np.ones((H * r, W * c, 4), 'f4')
    for i, f in enumerate(files):
        im = bpy.data.images.load(f)
        a = np.empty(W * H * 4, 'f4')
        im.pixels.foreach_get(a)
        y = r - 1 - i // c
        img[y * H:(y + 1) * H, (i % c) * W:(i % c + 1) * W] = a.reshape(H, W, 4)
    o = bpy.data.images.new('tile', W * c, H * r)
    o.pixels.foreach_set(img.ravel())
    o.filepath_raw, o.file_format = out, 'PNG'
    o.save()
    print('PICTURE', out)


def bake(parts, reach=.30, samples=96):
    """Writes how open each point is (1 free, 0 shut in) into the colour's fourth number."""
    s = reset()
    w = bpy.data.worlds.new('w')
    s.world = w
    w.light_settings.distance = reach
    s.cycles.samples, s.cycles.use_denoising = samples, False
    s.render.bake.target = 'VERTEX_COLORS'
    objs = {}
    for n, p in parts.items():
        if p.count and n not in ('Glass', 'Lens'):
            o = to_blender(n, p, material)
            me = o.data
            me.color_attributes.new('AO', 'FLOAT_COLOR', 'POINT')
            me.color_attributes.active_color = me.color_attributes['AO']
            if n in ('Wheel', 'Caliper'):
                o.location = (.781, 1.15, -.155)
            if n == 'Steer':
                o.location, o.rotation_euler = (-.36, .02, .272), (-.36, 0, 0)
            objs[n] = o
    for n, o in objs.items():
        for k, q in objs.items():  # people only shade themselves; wheels turn, so the body does not shade them
            q.hide_render = k != n and (k == 'Crew' or (n in ('Wheel', 'Caliper', 'Arm', 'Shock')) or k in ('Wheel', 'Caliper', 'Arm', 'Shock'))
            q.select_set(k == n)
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.bake(type='AO')
        a = np.empty(len(o.data.vertices) * 4, 'f4')
        o.data.color_attributes['AO'].data.foreach_get('color', a)
        a, k = np.clip(a.reshape(-1, 4)[:, 0], 0, 1), 0
        for c in parts[n].c:
            c[:, 3] = a[k:k + len(c)]
            k += len(c)
        print('shade', n, round(float(a.mean()), 2))
