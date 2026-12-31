# Models the desert plants: saguaros, barrel cactus, prickly pear and agave, coloured by vertex. Run with Blender's Python: python plants.py <folder for the .glb files>
import os
import sys
import bpy
import numpy as np

OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)


class Mesh:
    def __init__(self):
        self.v, self.f, self.c, self.n = [], [], [], 0

    def grid(self, p, col, close=True):
        """p: rows x around x 3"""
        h, w = p.shape[:2]
        i = np.arange(h * w).reshape(h, w) + self.n
        j = np.roll(i, -1, 1) if close else None
        a, b = (i, j) if close else (i[:, :-1], i[:, 1:])
        self.f.append(np.stack([a[:-1], b[:-1], b[1:], a[1:]], -1).reshape(-1, 4))
        self.v.append(p.reshape(-1, 3)); self.c.append(col.reshape(-1, 3)); self.n += h * w

    def save(self, name):
        v, f, c = np.concatenate(self.v), np.concatenate(self.f), np.clip(np.concatenate(self.c), 0, 1)
        bpy.ops.wm.read_factory_settings(use_empty=True)
        m = bpy.data.meshes.new(name); m.from_pydata(v.tolist(), [], f.tolist()); m.validate(); m.update()
        a = m.color_attributes.new("Col", 'FLOAT_COLOR', 'POINT'); a.data.foreach_set("color", np.c_[c, np.ones(len(c))].ravel().astype('f4'))
        m.color_attributes.active_color = a; m.uv_layers.new(name="UV")
        for q in m.polygons: q.use_smooth = True
        o = bpy.data.objects.new(name, m); bpy.context.collection.objects.link(o); mat = bpy.data.materials.new("Plant"); m.materials.append(mat)
        bpy.ops.export_scene.gltf(filepath=f"{OUT}/{name}.glb", export_format='GLB', export_yup=True, export_vertex_color='ACTIVE', export_all_vertex_colors=True)
        print("PLANT", name, len(f) * 2, "triangles", np.round(v.min(0), 2), np.round(v.max(0), 2))


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


def frames(path):
    t = np.gradient(path, axis=0); t /= np.linalg.norm(t, axis=1, keepdims=True)
    n = np.zeros_like(t); a = np.array([1., 0, 0]) if abs(t[0][0]) < .9 else np.array([0, 1., 0])
    for i in range(len(t)):
        a = a - t[i] * a.dot(t[i]); a /= np.linalg.norm(a); n[i] = a
    return t, n, np.cross(t, n)


def column(M, path, radius, ribs, r, per=8, depth=.17, old=0.):
    """A ribbed, spiny trunk along a path. old: how far up it is corky."""
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))]; L = d[-1]; w = ribs * per; ang = np.arange(w) / w * 2 * np.pi
    t, n, b = frames(path); phase = r.uniform(0, 6); wave = np.cos(ang * ribs + phase); crest = np.abs(np.cos((ang * ribs + phase) / 2)) ** .75      # sharp valleys, round crests
    end = np.sqrt(np.clip(1 - (np.clip(d - (L - radius.max() * 1.1), 0, None) / (radius.max() * 1.1)) ** 2, 0.0004, 1))
    R = (radius * end)[:, None] * (1 - depth + depth * crest[None]) * (1 + .012 * r.standard_normal((len(d), 1)))
    p = path[:, None] + n[:, None] * (np.cos(ang)[None, :, None] * R[..., None]) + b[:, None] * (np.sin(ang)[None, :, None] * R[..., None])
    dark, light = np.array([.030, .055, .022]), np.array([.125, .185, .075]); c = dark + (light - dark) * crest[None, :, None] ** 1.6 * np.ones((len(d), 1, 1))
    c = c * (1 + .16 * np.sin(d / .31 + r.uniform(0, 6)) * r.uniform(.5, 1))[:, None, None]
    spine = (crest > .97)[None] & ((np.floor(d / .034).astype(int) % 2 == 0)[:, None]); c = np.where(spine[..., None], np.array([.46, .40, .28]), c)
    cork = (1 - smooth(old * .5, old, d + .25 * r.standard_normal(len(d)))) if old else np.zeros(len(d)); c = c + (np.array([.19, .145, .10]) * (.6 + .5 * crest[None, :, None]) - c) * (cork * .8)[:, None, None]
    M.grid(p, c)


def saguaro(name, seed, tall, thick, arms):
    r = np.random.default_rng(seed); M = Mesh(); z = np.arange(-.25, tall, .034); lean = r.uniform(-.03, .03, 2)
    path = np.c_[lean[0] * z + .03 * np.sin(z / 1.3 + seed), lean[1] * z + .03 * np.sin(z / 1.7), z]
    column(M, path, thick * (.80 + .28 * smooth(0, tall * .55, z) - .16 * smooth(tall * .6, tall, z)), 19, r, old=tall * .22)
    turn = r.uniform(0, 6)
    for i, (at, out, up) in enumerate(arms):
        a = turn + i * 2.4 + r.uniform(-.3, .3); u = np.linspace(0, np.pi / 2, 24); bend = out - thick * .4; o = np.array([np.cos(a), np.sin(a), 0]); q = path[int((at + .25) / .034)]
        s = np.linspace(0, thick * .5, 6)[:-1]; first = q + o * s[:, None]; curve = q + o * (thick * .5 + bend * np.sin(u))[:, None] + np.array([0, 0, 1]) * (bend * .8 * (1 - np.cos(u)))[:, None]
        h = np.arange(.034, up, .034); rest = curve[-1] + np.array([0, 0, 1]) * h[:, None] + o * (.05 * np.sin(h / .8))[:, None]; way = np.concatenate([first, curve, rest]); l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(way, axis=0), axis=1))]
        column(M, way, thick * .70 * (.72 + .3 * smooth(0, .9, l) - .12 * smooth(l[-1] * .7, l[-1], l)), 13, r, per=8)
    M.save(name)


def barrel():
    r = np.random.default_rng(5); M = Mesh()
    for x, y, h, w in ((0, 0, .62, .26), (.46, .18, .40, .20), (.12, -.43, .30, .17)):
        z = np.arange(-.06, h, .014); column(M, np.c_[np.full(len(z), x), np.full(len(z), y), z], w * np.sqrt(np.clip(1 - ((z - h * .42) / (h * .72)) ** 2, .1, 1)), 21, r, depth=.24)
        a = r.uniform(0, 6.3, 16)      # a ring of yellow flowers on top
        for q in a:
            u, k = np.meshgrid(np.linspace(0, 2 * np.pi, 8, endpoint=False), np.linspace(0, 1, 5)); rr = .030 * np.sin(k * np.pi * .8 + .3); M.grid(np.stack([x + np.cos(q) * w * .42 + rr * np.cos(u), y + np.sin(q) * w * .42 + rr * np.sin(u), h - .035 + k * .07], -1), np.ones(u.shape + (3,)) * np.array([.62, .30, .03]))
    M.save("Barrel")


def pear(name, seed, many):
    r = np.random.default_rng(seed); M = Mesh(); pads = []
    def pad(at, up, face, size, deep):
        pads.append((at, up, face, size));
        if deep == 0 or len(pads) > many: return
        for _ in range(r.integers(1, 4)):
            a = r.uniform(-1.1, 1.1); side = np.cross(up, face); d = up * np.cos(a) + side * np.sin(a); d[2] = max(d[2], .1); d /= np.linalg.norm(d); f = face + .6 * r.standard_normal(3); f -= d * f.dot(d); f /= np.linalg.norm(f)
            pad(at + up * size * (1 + .92 * np.cos(a)) * .95 + side * size * .74 * np.sin(a), d, f, size * r.uniform(.72, 1.0), deep - 1)
    for _ in range(max(3, many // 7)):
        a = r.uniform(0, 6.3); d = np.array([np.cos(a) * .5, np.sin(a) * .5, 1]); d /= np.linalg.norm(d); f = r.standard_normal(3); f -= d * f.dot(d); pad(np.array([np.cos(a), np.sin(a), 0]) * r.uniform(.05, .45) - d * .03, d, f / np.linalg.norm(f), r.uniform(.13, .19), 4)
    for at, up, face, size in pads:
        side = np.cross(up, face); u, k = np.meshgrid(np.linspace(0, 2 * np.pi, 36, endpoint=False), np.linspace(0.02, np.pi - .02, 30)); x, y, z = np.sin(k) * np.cos(u) * .74, np.sin(k) * np.sin(u) * .13, -np.cos(k)
        x = x * (.80 + .22 * z); p = at + size * (up * (1 + z)[..., None] + side * x[..., None] + face * y[..., None]); c = np.array([.105, .155, .060]) * (.75 + .5 * (1 - np.abs(y)[..., None] / .13) * .5 + .2 * z[..., None]) * r.uniform(.8, 1.2)
        dots = (np.cos(x * 34) * np.cos(z * 30) > .80)[..., None]; M.grid(p, np.where(dots, np.array([.42, .34, .20]), c))
        if r.random() < .45:
            for _ in range(r.integers(1, 4)):
                a = r.uniform(-.8, .8); q = at + up * size * (1 + np.cos(a)) + side * size * .74 * np.sin(a); uu, kk = np.meshgrid(np.linspace(0, 2 * np.pi, 10, endpoint=False), np.linspace(.05, 3.0, 8)); M.grid(q + size * .16 * (up * (.6 - np.cos(kk) * 1.1)[..., None] + side * (np.sin(kk) * np.cos(uu) * .6)[..., None] + face * (np.sin(kk) * np.sin(uu) * .6)[..., None]), np.ones(uu.shape + (3,)) * np.array([.26, .030, .055]))
    M.save(name)


def agave():
    r = np.random.default_rng(9); M = Mesh(); n = 44
    for i in range(n):
        a = i * 2.39996; t = i / n; rise = .10 + 1.25 * t ** .8; L = .62 * (1 - .30 * t) * r.uniform(.9, 1.1); s = np.linspace(0, 1, 22); o = np.array([np.cos(a), np.sin(a), 0]); side = np.array([-np.sin(a), np.cos(a), 0])
        lift = rise + .35 * s; way = np.cumsum((o[None] * np.cos(lift)[:, None] + np.array([0, 0, 1]) * np.sin(lift)[:, None]) * L / 21, 0) + o * .03; w = .060 * np.sin(np.clip(s * .80 + .20, 0, 1) * np.pi) ** .7 * (1 - s ** 6) + .0008; k = np.linspace(-1, 1, 9)
        up = -o[None] * np.sin(lift)[:, None] + np.array([0, 0, 1]) * np.cos(lift)[:, None]; col = np.array([.125, .165, .120]) * r.uniform(.85, 1.15)
        c = np.where((np.abs(k) > .9)[None, :, None], np.array([.30, .22, .11]), col * (1 - .25 * np.abs(k))[None, :, None]) * np.ones((22, 1, 1)); c = c + (np.array([.10, .05, .03]) - c) * (smooth(.93, 1, s))[:, None, None]
        for sign in (1, -1): M.grid(way[:, None] + side * (k[None] * w[:, None])[..., None] + up[:, None] * ((k[None] ** 2 * .45 * w[:, None]) - (.010 * (1 - k[None] ** 2) * (1 - s[:, None]) if sign < 0 else 0))[..., None], c, close=False)
    M.save("Agave")


saguaro("SaguaroA", 1, 5.4, .21, ((2.1, .62, 1.9), (2.6, .55, 1.3)))
saguaro("SaguaroB", 2, 4.0, .19, ())
saguaro("SaguaroC", 3, 6.6, .24, ((2.3, .70, 2.6), (2.9, .62, 2.0), (3.5, .55, 1.2), (2.0, .6, .8)))
saguaro("SaguaroD", 4, 4.9, .20, ((2.2, .55, 1.0),))
barrel()
pear("PearA", 6, 30)
pear("PearB", 7, 46)
agave()
