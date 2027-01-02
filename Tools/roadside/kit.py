# Modelling kit for things beside the road. Axes: metres, x right, y up, z towards whoever looks at the front; the ground is y = 0.
# Every face belongs to one of a few materials (see MATS in import.py). Vertex data:
#   colour  a tint; alpha = how open the place is (ambient occlusion)
#   UV0     metres on the surface, v along the grain; on the printed sheet (print) the place on it; on glass metres from the pane's lower left corner
#   UV1     textured: how much of the scan's own colour stays (0: painted in the tint), 1 if the colour is chosen for each house; plain: roughness, metal; glass: a number for the window, its width in metres
import json
import math
import struct

import numpy as np

rng = np.random.default_rng(7)


def A(*v):
    return np.array(v, float)


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)


PLAIN = ('plain', 'leaf', 'print', 'glass', 'glow', 'snow')


class Fr:
    """A place with axes of its own: o + x ex + y ey + z ez."""
    def __init__(self, o=(0, 0, 0), ex=(1, 0, 0), ey=(0, 1, 0), ez=None):
        self.o = A(*o)
        self.ex, self.ey = unit(A(*ex)), unit(A(*ey))
        self.ez = np.cross(self.ex, self.ey) if ez is None else unit(A(*ez))
        self.M = np.stack([self.ex, self.ey, self.ez], 0)

    def p(self, q):
        return np.asarray(q, float) @ self.M + self.o

    def n(self, q):
        return np.asarray(q, float) @ self.M

    def at(self, x, y, z):
        return Fr(self.p(A(x, y, z)), self.ex, self.ey, self.ez)


def turned(o=(0, 0, 0), yaw=0.0, pitch=0.0, roll=0.0):
    """yaw about y, then pitch about x, then roll about z, in degrees."""
    a, b, c = (math.radians(q) for q in (yaw, pitch, roll))
    Y = np.array([[math.cos(a), 0, -math.sin(a)], [0, 1, 0], [math.sin(a), 0, math.cos(a)]])
    X = np.array([[1, 0, 0], [0, math.cos(b), math.sin(b)], [0, -math.sin(b), math.cos(b)]])
    Z = np.array([[math.cos(c), math.sin(c), 0], [-math.sin(c), math.cos(c), 0], [0, 0, 1]])
    M = Z @ X @ Y
    return Fr(o, M[0], M[1], M[2])


WORLD = Fr()


class Geo:
    def __init__(self):
        self.q = {}

    def add(self, mat, P, N, UV, T, col=(1, 1, 1), ao=1.0, u1=(1, 0)):
        P, N, UV, T = np.asarray(P, float).reshape(-1, 3), np.asarray(N, float).reshape(-1, 3), np.asarray(UV, float).reshape(-1, 2), np.asarray(T, int).reshape(-1, 3)
        if not len(T):
            return self
        f = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]])
        flip = (f * N[T].sum(1)).sum(1) < 0
        T = T.copy()
        T[flip] = T[flip][:, [0, 2, 1]]
        k = len(P)
        c = np.empty((k, 4))
        c[:, :3], c[:, 3] = col, ao
        part = self.q.setdefault(mat, [[], 0])
        part[0].append((P, unit(N), c, UV, np.broadcast_to(np.asarray(u1, float), (k, 2)).copy(), T + part[1]))
        part[1] += k
        return self

    def put(self, o, fr=WORLD):
        """Adds another model at a place."""
        for mat, (L, _) in o.q.items():
            part = self.q.setdefault(mat, [[], 0])
            base = 0
            for P, N, c, UV, u1, T in L:
                part[0].append((fr.p(P), fr.n(N), c, UV, u1, T - 0 + part[1]))
            part[1] += sum(len(x[0]) for x in L)
        return self

    def data(self, mat):
        return [np.concatenate([x[i] for x in self.q[mat][0]]) for i in range(6)]

    def count(self):
        return sum(len(x[5]) for L, _ in self.q.values() for x in L)

    # ---- shapes

    def poly(self, mat, pts, n, uv=None, fr=WORLD, **kw):
        """A flat convex polygon."""
        P = np.asarray(pts, float)
        if uv is None:
            n_ = A(*n)
            u = unit(np.cross(A(0, 1, 0), n_)) if abs(n_[1]) < .95 else A(1, 0, 0)
            v = np.cross(n_, u)
            uv = np.stack([P @ u, P @ v], -1)
        T = [[0, i, i + 1] for i in range(1, len(P) - 1)]
        return self.add(mat, fr.p(P), np.repeat(fr.n(A(*n))[None], len(P), 0), uv, T, **kw)

    def box(self, mat, c, h, bevel=.008, grain=None, fr=WORLD, shift=True, skip=(), **kw):
        """Box with its middle and half sizes. The flat faces meet in narrow slanted strips that are shaded round. grain: the axis the boards run along, otherwise the longest."""
        c, h = A(*c), A(*h)
        g = int(np.argmax(h)) if grain is None else grain
        b = min(bevel, h.min() * .45)
        off = rng.uniform(0, 3, 2) if shift else A(0, 0)
        P, N, UV, T = [], [], [], []
        ix = {}
        for ax in range(3):
            o = [i for i in range(3) if i != ax]
            v_ = g if g != ax else (1 if ax != 1 else 2)
            u_ = [i for i in o if i != v_][0]
            for s in (-1, 1):
                k = len(P)
                for su in (-1, 1):
                    for sv in (-1, 1):
                        p = np.zeros(3)
                        p[ax], p[u_], p[v_] = s * h[ax], su * (h[u_] - b), sv * (h[v_] - b)
                        P.append(c + p)
                        n = np.zeros(3)
                        n[ax] = s
                        N.append(n)
                        UV.append((c[u_] + p[u_] + off[0], c[v_] + p[v_] + off[1]))
                        sg = [0, 0, 0]
                        sg[ax], sg[u_], sg[v_] = s, su, sv
                        ix[(ax, *sg)] = len(P) - 1
                if (ax, s) not in skip:
                    T += [[k, k + 1, k + 3], [k, k + 3, k + 2]]
        for a in range(3):      # the strips along axis a, between faces of the other two
            o1, o2 = [i for i in range(3) if i != a]
            for s1 in (-1, 1):
                for s2 in (-1, 1):
                    sg = [0, 0, 0]
                    sg[o1], sg[o2] = s1, s2
                    q = []
                    for face in (o1, o2):
                        for e in (-1, 1):
                            w = list(sg)
                            w[a] = e
                            q.append(ix[(face, *w)])
                    T += [[q[0], q[1], q[3]], [q[0], q[3], q[2]]]
        for s in np.ndindex(2, 2, 2):
            sg = tuple(2 * i - 1 for i in s)
            T.append([ix[(a, *sg)] for a in range(3)])
        return self.add(mat, fr.p(P), fr.n(N), UV, T, **kw)

    def grid(self, mat, P, uv=None, closed=False, out=None, fr=WORLD, **kw):
        """P: (nv, nu, 3). Smooth normals; uv in metres from the lengths of the first row and column."""
        P = np.asarray(P, float)
        nv, nu = P.shape[:2]
        du = np.gradient(P, axis=1) if not closed else np.concatenate([P[:, 1:2] - P[:, -2:-1], P[:, 2:] - P[:, :-2], P[:, 1:2] - P[:, -2:-1]], 1)
        dv = np.gradient(P, axis=0)
        n = np.cross(du, dv)
        bad = np.linalg.norm(n, axis=-1) < 1e-10
        for i, j in zip(*np.nonzero(bad)):
            n[i, j] = n[1 if i == 0 else i - 1].sum(0)
        if out is not None:
            o = np.asarray(out(P.reshape(-1, 3)) if callable(out) else np.broadcast_to(A(*out), (nu * nv, 3)))
            if (n.reshape(-1, 3) * o).sum() < 0:
                n = -n
        if uv is None:
            L = lambda q: np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
            m = int(np.argmax([np.linalg.norm(np.diff(r, axis=0), axis=1).sum() for r in P]))
            uv = np.stack(np.meshgrid(L(P[m]), L(P[:, nu // 2])), -1)
        i, j = np.meshgrid(np.arange(nv - 1), np.arange(nu - 1), indexing='ij')
        a = i * nu + j
        T = np.concatenate([np.stack([a, a + 1, a + nu + 1], -1).reshape(-1, 3), np.stack([a, a + nu + 1, a + nu], -1).reshape(-1, 3)])
        for k in ('col', 'ao'):
            if k in kw and np.ndim(kw[k]) > (1 if k == 'col' else 0):
                kw[k] = np.asarray(kw[k]).reshape((-1, 3) if k == 'col' else -1)
        return self.add(mat, fr.p(P.reshape(-1, 3)), fr.n(n.reshape(-1, 3)), uv, T, **kw)

    def tube(self, mat, path, r, seg=10, bend=0, caps=True, fr=WORLD, **kw):
        """Round bar along a path; r one radius or one for each point; bend rounds the corners."""
        p = np.array(path, float)
        r = np.broadcast_to(np.asarray(r, float), len(p))
        if bend and len(p) > 2:
            q = [p[:1]]
            for i in range(1, len(p) - 1):
                a, b, c = p[i - 1], p[i], p[i + 1]
                k = min(bend, .45 * np.linalg.norm(a - b), .45 * np.linalg.norm(c - b))
                w = np.linspace(0, 1, 6)[:, None]
                q.append((1 - w) ** 2 * (b + unit(a - b) * k) + 2 * w * (1 - w) * b + w * w * (b + unit(c - b) * k))
            q.append(p[-1:])
            p = np.concatenate(q)
            r = np.full(len(p), r[0])
        d = unit(np.gradient(p, axis=0))
        ref = A(0, 1, 0) if abs(d[0][1]) < .9 else A(1, 0, 0)
        u = unit(np.cross(d[0], ref))
        a = np.linspace(0, 2 * math.pi, seg + 1)
        rows, nn = [], []
        for i in range(len(p)):
            u = unit(u - d[i] * (u @ d[i]))
            w = np.cross(d[i], u)
            n = np.cos(a)[:, None] * u + np.sin(a)[:, None] * w
            rows.append(p[i] + r[i] * n)
            nn.append(n)
        t = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]) + rng.uniform(0, 2)
        uv = np.stack(np.meshgrid(a * r.max() + rng.uniform(0, 2), t), -1)
        i, j = np.meshgrid(np.arange(len(p) - 1), np.arange(seg), indexing='ij')
        b = i * (seg + 1) + j
        T = np.concatenate([np.stack([b, b + 1, b + seg + 2], -1).reshape(-1, 3), np.stack([b, b + seg + 2, b + seg + 1], -1).reshape(-1, 3)])
        self.add(mat, fr.p(np.array(rows).reshape(-1, 3)), fr.n(np.array(nn).reshape(-1, 3)), uv, T, **kw)
        if caps:
            for e, s in ((0, -1), (-1, 1)):
                if r[e] > 1e-4:
                    self.add(caps if isinstance(caps, str) else mat, fr.p(np.vstack([rows[e], p[e]])), np.repeat(fr.n(s * d[e])[None], seg + 2, 0), np.vstack([np.stack([np.cos(a), np.sin(a)], -1) * r[e], [[0, 0]]]), [[k, k + 1, seg + 1] for k in range(seg)], **(kw if not isinstance(caps, str) else {**kw, 'u1': (1, 0), 'col': (1, 1, 1)}))
        return self

    def lathe(self, mat, prof, at=(0, 0, 0), axis='y', seg=28, split=35, fr=WORLD, **kw):
        """Profile of (along, radius) from one end to the other, turned round an axis; sharp corners stay sharp."""
        p = np.array(prof, float)
        parts, s = [], 0
        for i in range(1, len(p) - 1):
            if unit(p[i] - p[i - 1]) @ unit(p[i + 1] - p[i]) < math.cos(math.radians(split)):
                parts.append(p[s:i + 1])
                s = i
        parts.append(p[s:])
        a = np.linspace(0, 2 * math.pi, seg + 1)
        o = {'x': [0, 1, 2], 'y': [2, 0, 1], 'z': [1, 2, 0]}[axis]
        R = max(p[:, 1].max(), .01)
        for q in parts:
            d = np.gradient(q, axis=0)
            nr = np.stack([-d[:, 1], d[:, 0]], -1)
            P = np.stack([np.repeat(q[:, :1], seg + 1, 1), q[:, 1:] * np.cos(a), q[:, 1:] * np.sin(a)], -1)[..., o]
            N = np.stack([np.repeat(nr[:, :1], seg + 1, 1), nr[:, 1:] * np.cos(a), nr[:, 1:] * np.sin(a)], -1)[..., o]
            L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]) + q[0, 0]
            uv = np.stack(np.meshgrid(a * R, L), -1)
            i, j = np.meshgrid(np.arange(len(q) - 1), np.arange(seg), indexing='ij')
            b = i * (seg + 1) + j
            T = np.concatenate([np.stack([b, b + 1, b + seg + 2], -1).reshape(-1, 3), np.stack([b, b + seg + 2, b + seg + 1], -1).reshape(-1, 3)])
            self.add(mat, fr.p(P.reshape(-1, 3) + A(*at)), fr.n(N.reshape(-1, 3)), uv, T, **kw)
        return self


def write(path, parts):
    """One mesh for each model, one primitive for each material."""
    bin_, views, acc, meshes, nodes, mats, tris = bytearray(), [], [], [], [], [], {}

    def push(a, kind, ctype, target, **x):
        while len(bin_) % 4:
            bin_.append(0)
        views.append(dict(buffer=0, byteOffset=len(bin_), byteLength=a.nbytes, target=target))
        bin_.extend(a.tobytes())
        acc.append(dict(bufferView=len(views) - 1, componentType=ctype, count=a.size if kind == 'SCALAR' else len(a), type=kind, **x))
        return len(acc) - 1
    names = sorted({m for g in parts.values() for m in g.q})
    mats = [dict(name=n, pbrMetallicRoughness={}) for n in names]
    for name, g in parts.items():
        prims = []
        for m in names:
            if m not in g.q:
                continue
            v, n, c, uv, u1, t = g.data(m)
            turn = lambda q: np.stack([-q[:, 2], q[:, 1], q[:, 0]], -1).astype('<f4')
            P, N = turn(v), turn(unit(n))
            assert np.isfinite(P).all() and np.isfinite(N).all() and np.isfinite(uv).all(), (name, m)
            f = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]])
            flip = (f * N[t].sum(1)).sum(1) < 0
            t = t.copy()
            t[flip] = t[flip][:, [0, 2, 1]]
            if m not in PLAIN:
                c = np.column_stack([c[:, :3] * .5, c[:, 3]])       # colours over 1 must fit in a byte; the material doubles them
            # glTF counts v downwards
            uv = np.stack([uv[:, 0], uv[:, 1] if m == 'print' else -uv[:, 1]], -1)
            at = dict(POSITION=push(P, 'VEC3', 5126, 34962, min=P.min(0).tolist(), max=P.max(0).tolist()), NORMAL=push(N, 'VEC3', 5126, 34962), COLOR_0=push(c.astype('<f4'), 'VEC4', 5126, 34962), TEXCOORD_0=push(uv.astype('<f4'), 'VEC2', 5126, 34962), TEXCOORD_1=push(u1.astype('<f4'), 'VEC2', 5126, 34962))
            prims.append(dict(attributes=at, indices=push(t.astype('<u4').ravel(), 'SCALAR', 5125, 34963), material=names.index(m)))
        tris[name] = g.count()
        meshes.append(dict(name=name, primitives=prims))
        nodes.append(dict(name=name, mesh=len(meshes) - 1))
    while len(bin_) % 4:
        bin_.append(0)
    js = json.dumps(dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=meshes, materials=mats, accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(bin_))])).encode()
    js += b' ' * (-len(js) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<5I', 0x46546C67, 2, 28 + len(js) + len(bin_), len(js), 0x4E4F534A) + js + struct.pack('<2I', len(bin_), 0x004E4942) + bytes(bin_))
    return tris
