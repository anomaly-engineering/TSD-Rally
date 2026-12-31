# Car body toolkit, run with headless Blender (bpy). Axes as in garage.js: metres, x right, y up, z back (nose at -z).
# A body is one implicit function (negative inside) made of crowned surfaces with rounded blends. Panels are cut out of it:
# an outline on the surface becomes a sheet with rolled edges and a flange, so shut lines are real gaps of constant width.
import json
import math
import struct

import bpy  # first: it brings mathutils along
import numpy as np
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt

EPS = 1e-9
# Material ids; the first ones are shared with cars.py.
PAINT, SECOND, LAMP, TAIL, AMBER, SCREEN, TYRE, CLOTH = 1, 14, 11, 12, 13, 4, 5, 6
PLAIN, GLASS, CLEAR, REDLENS, RUBBER, GRAIN, METAL, CARBON, BUMPER, DISC, SEATBELT, FROST = 0, 20, 21, 22, 23, 24, 25, 26, 8, 27, 28, 29


def A(*v):
    return np.array(v, float)


def smax(a, b, k):
    h = np.maximum(k - np.abs(a - b), 0) / k
    return np.maximum(a, b) + h * h * h * k / 6


def smin(a, b, k):
    return -smax(-a, -b, k)


def ease(a, b, x):
    x = np.clip((x - a) / (b - a), 0, 1)
    return x * x * x * (x * (x * 6 - 15) + 10)


def spline(pts):
    """Natural cubic spline through (x, y): no kinks and no jumps in curvature."""
    p = np.array(pts, float)
    x, y = p[:, 0], p[:, 1]
    n = len(x)
    h = np.diff(x)
    M, r = np.zeros((n, n)), np.zeros(n)
    M[0, 0] = M[-1, -1] = 1
    for i in range(1, n - 1):
        M[i, i - 1:i + 2] = h[i - 1], 2 * (h[i - 1] + h[i]), h[i]
        r[i] = 6 * ((y[i + 1] - y[i]) / h[i] - (y[i] - y[i - 1]) / h[i - 1])
    m = np.linalg.solve(M, r)

    def f(q):
        q = np.asarray(q, float)
        i = np.clip(np.searchsorted(x, q) - 1, 0, n - 2)
        a, b = x[i + 1] - q, q - x[i]
        s = m[i] * a ** 3 / (6 * h[i]) + m[i + 1] * b ** 3 / (6 * h[i]) + (y[i] / h[i] - m[i] * h[i] / 6) * a + (y[i + 1] / h[i] - m[i + 1] * h[i] / 6) * b
        lo = y[0] + (q - x[0]) * ((y[1] - y[0]) / h[0] - h[0] * (2 * m[0] + m[1]) / 6)
        hi = y[-1] + (q - x[-1]) * ((y[-1] - y[-2]) / h[-1] + h[-1] * (2 * m[-1] + m[-2]) / 6)
        return np.where(q < x[0], lo, np.where(q > x[-1], hi, s))
    return f


def grad(F, p, e=4e-4):
    g = np.stack([F(p + d) - F(p - d) for d in np.eye(3) * e], -1)
    return g / np.maximum(np.linalg.norm(g, axis=-1, keepdims=True), EPS)


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), EPS)


# ---- views and charts: a pair of numbers -> a ray (start, direction) that meets the surface once

class Ray:
    """to(p) gives the pair for points in space; ray(uv) the ray; far: search range; outward: the ray starts inside."""
    def __init__(self, to, ray, far, outward):
        self.to, self.ray, self.far, self.outward = to, ray, far, outward

    def hit(self, F, uv, off=0.0):
        o, d = self.ray(np.asarray(uv, float))
        t = np.linspace(0, self.far, 120)
        s = 1 if self.outward else -1
        prev, lo, hi, done = None, np.zeros(len(o)), np.full(len(o), self.far), np.zeros(len(o), bool)
        for k, q in enumerate(t):
            f = s * (F(o + d * q) - off)
            if k:
                new = (~done) & (prev < 0) & (f >= 0)
                lo[new], hi[new] = t[k - 1], q
                done |= new
            prev = f
        for _ in range(26):
            m = (lo + hi) / 2
            f = s * (F(o + d * m[:, None]) - off)
            hi, lo = np.where(f >= 0, m, hi), np.where(f >= 0, lo, m)
        return o + d * hi[:, None], done


def _c(*c):
    return np.stack(np.broadcast_arrays(*c), -1).astype(float)


def view(kind, sx=1):
    if kind == 'side':   # (z, y), looking in from the side
        return Ray(lambda p: p[:, [2, 1]], lambda q: (_c(sx * 1.3, q[:, 1], q[:, 0]), _c(-sx + 0 * q[:, 0], 0, 0)), 1.25, False)
    if kind == 'top':    # (x, z), looking down
        return Ray(lambda p: p[:, [0, 2]], lambda q: (_c(q[:, 0], 1.3, q[:, 1]), _c(0 * q[:, 0], -1, 0)), 1.5, False)
    if kind == 'front':  # (x, y)
        return Ray(lambda p: p[:, [0, 1]], lambda q: (_c(q[:, 0], q[:, 1], -2.6), _c(0 * q[:, 0], 0, 1)), 3.4, False)
    if kind == 'rear':
        return Ray(lambda p: p[:, [0, 1]], lambda q: (_c(q[:, 0], q[:, 1], 2.7), _c(0 * q[:, 0], 0, -1)), 2.4, False)
    raise ValueError(kind)


def around_z(x0, y0, sx=1, k=.7):
    """Rays from a line along the car, turning from sideways to upwards."""
    def to(p):
        return np.stack([p[:, 2], np.arctan2(p[:, 1] - y0, p[:, 0] * sx - x0) * k], -1)

    def ray(q):
        a = q[:, 1] / k
        return _c(sx * x0, y0, q[:, 0]), _c(sx * np.cos(a), np.sin(a), 0)
    return Ray(to, ray, 1.6, True)


def around_y(z0, side, k=.8):
    """Rays from an upright line inside the nose (side -1) or the tail (+1)."""
    def to(p):
        return np.stack([np.arctan2(p[:, 0], (p[:, 2] - z0) * side) * k, p[:, 1]], -1)

    def ray(q):
        a = q[:, 0] / k
        return _c(0, q[:, 1], z0), _c(np.sin(a), 0, np.cos(a) * side)
    return Ray(to, ray, 1.6, True)


# ---- outlines

def dense(pts, step=.008, smooth=True):
    p = np.array(pts, float)
    if smooth and len(p) > 2:
        t = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
        q = np.linspace(0, t[-1], max(8, int(t[-1] / step) + 1))
        return np.stack([spline(np.stack([t, p[:, i]], -1))(q) for i in range(p.shape[1])], -1)
    out = [p[:1]]
    for a, b in zip(p[:-1], p[1:]):
        n = max(1, int(np.linalg.norm(b - a) / step))
        out.append(a + (b - a) * (np.arange(1, n + 1) / n)[:, None])
    return np.concatenate(out)


def corners(pts, r, step=.004):
    """Closed polygon with round corners; r one radius or one for each corner."""
    p = np.array(pts, float)
    n = len(p)
    r = np.broadcast_to(r, n)
    out = []
    for i in range(n):
        a, b, c = p[i - 1], p[i], p[(i + 1) % n]
        u, v = unit(a - b), unit(c - b)
        ang = math.acos(np.clip(u @ v, -1, 1))
        if r[i] <= 0 or ang > 3.1:
            out.append(b[None])
            continue
        cut = min(r[i] / math.tan(ang / 2), .48 * np.linalg.norm(a - b), .48 * np.linalg.norm(c - b))
        rr = cut * math.tan(ang / 2)
        m = unit(u + v)
        o = b + m * rr / math.sin(ang / 2)
        s, e = b + u * cut - o, b + v * cut - o
        a0, sweep = math.atan2(s[1], s[0]), math.pi - ang
        if s[0] * e[1] - s[1] * e[0] < 0:
            sweep = -sweep
        k = max(4, int(abs(sweep) * rr / step) + 2)
        t = a0 + sweep * np.linspace(0, 1, k)
        out.append(o + rr * np.stack([np.cos(t), np.sin(t)], -1))
    q = np.concatenate(out)
    return dense(np.vstack([q, q[:1]]), .008, False)[:-1]


def circle(c, r, n=72, a0=0, a1=2 * math.pi):
    t = np.linspace(a0, a1, n, endpoint=abs(a1 - a0) < 6.28)
    return np.stack([c[0] + r * np.cos(t), c[1] + r * np.sin(t)], -1)


def resample(p, step, closed=True):
    q = np.vstack([p, p[:1]]) if closed else p
    d = np.linalg.norm(np.diff(q, axis=0), axis=1)
    keep = np.concatenate([[True], d > 1e-7])
    q = q[keep]
    t = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    n = max(8, int(round(t[-1] / step)))
    s = np.linspace(0, t[-1], n + 1)
    r = np.stack([np.interp(s, t, q[:, i]) for i in range(q.shape[1])], -1)
    return r[:-1] if closed else r


def join(*curves, r=.012, step=.006):
    """Curves in space, one after the other, into a closed outline with round corners where they meet."""
    pts, marks = [], []
    for c in curves:
        c = np.asarray(c, float)
        if pts and np.linalg.norm(pts[-1][-1] - c[0]) < 1e-3:
            c = c[1:]
        marks.append(sum(map(len, pts)))
        pts.append(c)
    p = np.concatenate(pts)
    if np.linalg.norm(p[0] - p[-1]) < 1e-3:
        p = p[:-1]
    r = np.broadcast_to(r, len(marks))
    q = np.vstack([p, p[:1]])
    t = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))])
    L = t[-1]
    at = lambda s: np.array([np.interp(s % L, t, q[:, i]) for i in range(3)])
    n = int(L / .002)
    s = np.arange(n) * L / n
    out = np.stack([np.interp(s, t, q[:, i]) for i in range(3)], -1)
    for m, rr in zip(marks, r):
        if rr <= 0:
            continue
        c = t[m]
        d = (s - c + L / 2) % L - L / 2
        k = np.abs(d) < rr
        w = (d[k] / rr + 1) / 2
        a, b, e = at(c - rr), at(c), at(c + rr)
        out[k] = ((1 - w) ** 2)[:, None] * a + (2 * w * (1 - w))[:, None] * b + (w ** 2)[:, None] * e
    return resample(out, step)


def inside(poly, q):
    x, y = q[:, 0], q[:, 1]
    r = np.zeros(len(q), bool)
    a, b = poly, np.roll(poly, -1, 0)
    for (x0, y0), (x1, y1) in zip(a, b):
        if y0 == y1:
            continue
        k = (y0 > y) != (y1 > y)
        r ^= k & (x < (x1 - x0) * (y - y0) / (y1 - y0) + x0)
    return r


def gap_to(poly, q):
    a, b = poly, np.roll(poly, -1, 0)
    best = np.full(len(q), 1e9)
    for s, e in zip(a, b):
        d = e - s
        t = np.clip(((q - s) @ d) / max(d @ d, EPS), 0, 1)
        best = np.minimum(best, np.hypot(*(q - s - t[:, None] * d).T))
    return best


# ---- meshes

class Mesh:
    def __init__(self):
        self.v, self.n, self.c, self.m, self.e, self.t, self.count = [], [], [], [], [], [], 0

    def add(self, v, n, t, col=(.5, .5, .5), mat=(.4, 0, PLAIN), ao=1.0, e=.1):
        v, n, t = np.asarray(v, float).reshape(-1, 3), np.asarray(n, float).reshape(-1, 3), np.asarray(t, int).reshape(-1, 3)
        if not len(t):
            return self
        n = unit(n)
        f = np.cross(v[t[:, 1]] - v[t[:, 0]], v[t[:, 2]] - v[t[:, 0]])
        flip = (f * n[t].sum(1)).sum(1) < 0
        t = t.copy()
        t[flip] = t[flip][:, [0, 2, 1]]
        k = len(v)
        c = np.empty((k, 4))
        c[:, :3], c[:, 3] = col, ao
        self.v.append(v), self.n.append(n), self.c.append(c), self.m.append(np.broadcast_to(np.array(mat, float), (k, 3)).copy())
        self.e.append(np.broadcast_to(np.array(e, float), (k,)).copy()), self.t.append(t + self.count)
        self.count += k
        return self

    def data(self):
        return [np.concatenate(q) for q in (self.v, self.n, self.c, self.m, self.e, self.t)]

    def tag(self, k):
        """Marks all of it (UV1.y): 1 inside the cabin; or one breakable piece: 10 windscreen, 11 rear window, 12/13 door glass, 14/15 rear side glass,
        20/21 headlamps, 22/23 tail lamps, 24/25 driving lamps; the first of a pair is on the right (+x)."""
        for q in self.e:
            q[:] = k
        return self

    def put(self, o, move=None, mirror=False):
        """Adds another mesh; move: function (points, normals) -> same."""
        if not o.count:
            return self
        v, n, c, m, e, t = o.data()
        if move:
            v, n = move(v, n)
        self.v.append(v), self.n.append(unit(n)), self.c.append(c), self.m.append(m), self.e.append(e), self.t.append(t + self.count)
        self.count += len(v)
        if mirror:
            s = A(-1, 1, 1)
            self.v.append(v * s), self.n.append(unit(n) * s), self.c.append(c), self.m.append(m), self.e.append(np.where(e >= 10, e + 1, e)), self.t.append(t[:, [0, 2, 1]] + self.count)
            self.count += len(v)
        return self

    def grid(self, P, closed_u=False, closed_v=False, sharp=False, **kw):
        """P: (nv, nu, 3) points. Smooth normals from the grid itself."""
        P = np.asarray(P, float)
        nv, nu = P.shape[:2]
        du = (np.roll(P, -1, 1) - np.roll(P, 1, 1)) if closed_u else np.gradient(P, axis=1)
        dv = (np.roll(P, -1, 0) - np.roll(P, 1, 0)) if closed_v else np.gradient(P, axis=0)
        n = np.cross(du, dv)
        bad = np.linalg.norm(n, axis=-1) < 1e-12
        if bad.any():  # poles: take the neighbour's
            for i, j in zip(*np.nonzero(bad)):
                i2 = 1 if i == 0 else i - 1
                n[i, j] = n[i2].sum(0) if nu > 2 else n[i2, j]
        i, j = np.meshgrid(np.arange(nv if closed_v else nv - 1), np.arange(nu if closed_u else nu - 1), indexing='ij')
        a, b = i * nu + j, i * nu + (j + 1) % nu
        c, d = ((i + 1) % nv) * nu + (j + 1) % nu, ((i + 1) % nv) * nu + j
        t = np.concatenate([np.stack([a, b, c], -1).reshape(-1, 3), np.stack([a, c, d], -1).reshape(-1, 3)])
        out = kw.pop('out', None)
        if out is not None:
            o = np.asarray(out(P.reshape(-1, 3)) if callable(out) else out, float)
            s = (n.reshape(-1, 3) * o).sum(-1).sum()
            n = n if s >= 0 else -n
        for q in ('col', 'ao', 'e'):
            if q in kw and np.ndim(kw[q]) > (1 if q == 'col' else 0) and np.shape(kw[q])[:2] == (nv, nu):
                kw[q] = np.asarray(kw[q]).reshape((-1, 3) if q == 'col' else -1)
        return self.add(P.reshape(-1, 3), n.reshape(-1, 3), t, **kw)

    def tube(self, path, r, closed=False, seg=14, step=.03, bend=0, caps=True, **kw):
        """Round tube; bend: radius of the corners."""
        p = np.array(path, float)
        if bend and len(p) > 2:
            q = [p[:1]] if not closed else []
            idx = range(len(p)) if closed else range(1, len(p) - 1)
            for i in idx:
                a, b, c = p[i - 1], p[i], p[(i + 1) % len(p)]
                k = min(bend, .45 * np.linalg.norm(a - b), .45 * np.linalg.norm(c - b))
                w = np.linspace(0, 1, 9)[:, None]
                q.append((1 - w) ** 2 * (b + unit(a - b) * k) + 2 * w * (1 - w) * b + w * w * (b + unit(c - b) * k))
            if not closed:
                q.append(p[-1:])
            p = np.concatenate(q)
        k = len(p)
        d = unit(np.roll(p, -1, 0) - np.roll(p, 1, 0)) if closed else unit(np.gradient(p, axis=0))
        ref = A(0, 1, 0) if abs(d[0][1]) < .9 else A(1, 0, 0)
        u = unit(np.cross(d[0], ref))
        rows = []
        rr = np.broadcast_to(r, k)
        a = np.arange(seg) / seg * 2 * math.pi
        for i in range(k):
            u = unit(u - d[i] * (u @ d[i]))
            w = np.cross(d[i], u)
            rows.append(p[i] + rr[i] * (np.cos(a)[:, None] * u + np.sin(a)[:, None] * w))
        P = np.array(rows)
        mid = np.repeat(p[:, None], seg, 1)
        nn = unit(P - mid).reshape(-1, 3)
        i, j = np.meshgrid(np.arange(k if closed else k - 1), np.arange(seg), indexing='ij')
        q, b2 = i * seg + j, i * seg + (j + 1) % seg
        c, e = ((i + 1) % k) * seg + (j + 1) % seg, ((i + 1) % k) * seg + j
        self.add(P.reshape(-1, 3), nn, np.concatenate([np.stack([q, b2, c], -1).reshape(-1, 3), np.stack([q, c, e], -1).reshape(-1, 3)]), **kw)
        if caps and not closed:
            for end, s in ((0, -1), (k - 1, 1)):
                self.add(np.vstack([P[end], p[end]]), np.repeat((s * d[end])[None], seg + 1, 0), [[z, (z + 1) % seg, seg] for z in range(seg)], **kw)
        return self

    def lathe(self, prof, axis='x', at=(0, 0, 0), seg=96, split=32, **kw):
        """Profile of (along, radius), turned round an axis. Corners sharper than `split` degrees stay sharp."""
        p = np.array(prof, float)
        parts, s = [], 0
        for i in range(1, len(p) - 1):
            a, b = unit(p[i] - p[i - 1]), unit(p[i + 1] - p[i])
            if a @ b < math.cos(math.radians(split)):
                parts.append(p[s:i + 1])
                s = i
        parts.append(p[s:])
        t = np.arange(seg) / seg * 2 * math.pi
        for q in parts:
            d = np.gradient(q, axis=0) if len(q) > 1 else q
            nr = np.stack([-d[:, 1], d[:, 0]], -1)
            C, S = np.cos(t), np.sin(t)
            P = np.stack([np.repeat(q[:, :1], seg, 1), q[:, 1:] * C, q[:, 1:] * S], -1)
            N = np.stack([np.repeat(nr[:, :1], seg, 1), nr[:, 1:] * C, nr[:, 1:] * S], -1)
            if kw.get('flip'):
                N = -N
            o = {'x': [0, 1, 2], 'y': [2, 0, 1], 'z': [1, 2, 0]}[axis]
            P, N = P[..., o], N[..., o]
            i, j = np.meshgrid(np.arange(len(q) - 1), np.arange(seg), indexing='ij')
            a, b = i * seg + j, i * seg + (j + 1) % seg
            T = np.concatenate([np.stack([a, b, b + seg], -1).reshape(-1, 3), np.stack([a, b + seg, a + seg], -1).reshape(-1, 3)])
            self.add(P.reshape(-1, 3) + np.array(at), N.reshape(-1, 3), T, **{k: v for k, v in kw.items() if k != 'flip'})
        return self

    def box(self, c, h, r=.006, move=None, seg=4, **kw):
        """Box with round edges: middle, half sizes, edge radius."""
        c, h = np.array(c, float), np.array(h, float)
        r = min(r, h.min() * .98)
        L = lambda q: np.concatenate([-(q - r) - r * np.cos(np.linspace(0, math.pi / 2, seg + 1)), (q - r) + r * np.sin(np.linspace(0, math.pi / 2, seg + 1))]) if q > r else np.linspace(-q, q, 2 * seg + 2)
        for ax in range(3):
            for s in (-1, 1):
                u, v = [i for i in range(3) if i != ax]
                U, V = np.meshgrid(np.linspace(-1, 1, 2 * seg + 2), np.linspace(-1, 1, 2 * seg + 2))
                g = lambda T, q: np.sign(T) * np.where(np.abs(T) > 1 / (2 * seg + 1) * 1.01, (q - r) + r * np.tan((np.abs(T) - 1 / (2 * seg + 1)) / (1 - 1 / (2 * seg + 1)) * math.pi / 4), (q - r))
                p = np.zeros(U.shape + (3,))
                p[..., u], p[..., v], p[..., ax] = g(U, h[u]), g(V, h[v]), s * h[ax]
                core = np.clip(p, -(h - r), h - r)
                n = unit(p - core)
                q = core + n * r
                i, j = np.meshgrid(np.arange(U.shape[0] - 1), np.arange(U.shape[1] - 1), indexing='ij')
                k = U.shape[1]
                a = i * k + j
                T = np.concatenate([np.stack([a, a + 1, a + k + 1], -1).reshape(-1, 3), np.stack([a, a + k + 1, a + k], -1).reshape(-1, 3)])
                q, n = q.reshape(-1, 3), n.reshape(-1, 3)
                if move:
                    e = 1e-4
                    J = np.stack([(move(q + d) - move(q - d)) / (2 * e) for d in np.eye(3) * e], -1)
                    n = np.einsum('nij,nj->ni', np.linalg.inv(J).transpose(0, 2, 1), n)
                    q = move(q)
                self.add(q + c, n, T, **kw)
        return self

    def loft(self, sections, closed=True, caps=True, **kw):
        """Skin over sections (k, n, 3) of the same count."""
        P = np.asarray(sections, float)
        mid = P.mean(1, keepdims=True)
        self.grid(P, closed_u=closed, out=(P - mid).reshape(-1, 3), **kw)
        if caps:
            for i, j in ((0, 1), (-1, -2)):
                m = P[i].mean(0)
                n = unit(m - P[j].mean(0))
                k = P.shape[1]
                self.add(np.vstack([P[i], m]), np.repeat(n[None], k + 1, 0), [[a, (a + 1) % k, k] for a in range(k)], **kw)
        return self


def rounded(w, h, r, n=8):
    """Points round a rectangle with round corners, middle at 0."""
    return resample(corners([(-w, -h), (w, -h), (w, h), (-w, h)], r, .002), (4 * (w + h)) / (n * 8))


def fan(poly, spacing, holes=(), pts=None):
    """Triangles filling an outline in the plane; returns points and triangles. The outline's own points come first."""
    loops = [np.asarray(poly)] + [np.asarray(h) for h in holes]
    allp = np.concatenate(loops)
    lo, hi = loops[0].min(0), loops[0].max(0)
    if pts is None:
        gx, gy = np.arange(lo[0], hi[0], spacing), np.arange(lo[1], hi[1], spacing * .866)
        X, Y = np.meshgrid(gx, gy)
        X = X + (np.arange(len(gy)) % 2)[:, None] * spacing / 2
        pts = np.stack([X.ravel(), Y.ravel()], -1)
    ok = inside(loops[0], pts)
    for h in loops[1:]:
        ok &= ~inside(h, pts)
    pts = pts[ok]
    if len(pts):
        d = np.min([gap_to(l, pts) for l in loops], 0)
        pts = pts[d > spacing * .45]
    V = np.vstack([allp, pts])
    E, s = [], 0
    for l in loops:
        E += [(s + i, s + (i + 1) % len(l)) for i in range(len(l))]
        s += len(l)
    v, _, f, ov, _, _ = delaunay_2d_cdt([Vector(q) for q in V], E, [], 0, 1e-7)
    P = np.array([q[:] for q in v])
    back = np.array([o[0] if o else -1 for o in ov])
    T = np.array(f)
    c = P[T].mean(1)
    ok = inside(loops[0], c)
    for h in loops[1:]:
        ok &= ~inside(h, c)
    return P, T[ok], back, len(allp)


def edge_rings(p, n, b, roll, depth, under):
    """Rolled edge: from the sheet over the edge, down the flange and out underneath the neighbour."""
    R = [(p + b * roll, n), (p + b * roll * .29 - n * roll * .29, unit(n - b)), (p - n * roll, -b), (p - n * depth, -b)]
    if under:
        R += [(p - n * depth, n), (p - n * depth - b * under, n)]
    return R


def panel(out, F, chart, loop, holes=(), off=0.0, gap=.0036, depth=.012, roll=.0022, under=.012, spacing=.016, hole_gap=0.0, hole_depth=None, hole_under=0.0, back=None, bend=7, **kw):
    """A sheet of the body inside an outline (points in space near the surface). gap: width of the shut line round it."""
    loops, res = [loop, *holes], []
    G = lambda q: F(q) - off
    for i, L in enumerate(loops):
        L = np.asarray(L, float)
        p, _ = chart.hit(F, chart.to(L), off)
        n = grad(G, p)
        t = unit(np.roll(p, -1, 0) - np.roll(p, 1, 0))
        b = np.cross(n, t)
        uv = chart.to(p)
        area = np.sum(uv[:, 0] * np.roll(uv[:, 1], -1) - np.roll(uv[:, 0], -1) * uv[:, 1])
        ip = chart.to(p + b * .002)
        grown = np.sum(ip[:, 0] * np.roll(ip[:, 1], -1) - np.roll(ip[:, 0], -1) * ip[:, 1])
        smaller = abs(grown) < abs(area)
        if smaller != (i == 0):
            b = -b
        g = (gap if i == 0 else hole_gap) / 2
        p = p + b * g
        inner, _ = chart.hit(F, chart.to(p + b * roll), off)
        edge, _ = chart.hit(F, chart.to(p), off)
        res.append((edge, grad(G, edge), b, inner))
    outer, inner_loops = chart.to(res[0][3]), [chart.to(r[3]) for r in res[1:]]
    P, T, src, nb = fan(outer, spacing, inner_loops)
    S, _ = chart.hit(F, P, off)
    N = grad(G, S)
    for turn in range(3):  # more points where the surface bends
        ed = np.unique(np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1), axis=0)
        L = np.linalg.norm(S[ed[:, 0]] - S[ed[:, 1]], axis=1)
        bent = (N[ed[:, 0]] * N[ed[:, 1]]).sum(1) < math.cos(math.radians(bend))
        ed = ed[bent & (L > .0045)]
        if not len(ed):
            break
        more = np.vstack([P[nb:], (P[ed[:, 0]] + P[ed[:, 1]]) / 2])
        P, T, src, nb = fan(outer, .0022, inner_loops, more)
        S, _ = chart.hit(F, P, off)
        N = grad(G, S)
    out.add(S, N, T, **kw)
    if back is not None:  # the inside of the sheet
        out.add(S - N * back, -N, T, **{**kw, 'mat': (.5, 0, PLAIN), 'col': (.13, .133, .14), 'e': 1})
    for i, (e, n, b, inner) in enumerate(res):
        d, u = (depth, under) if i == 0 else (hole_depth or depth, hole_under)
        rings = edge_rings(e, n, b, roll, d, u)
        rings[0] = (inner, grad(G, inner))
        k = len(e)
        for a, c in zip(rings[:-1], rings[1:]):
            V, M = np.vstack([a[0], c[0]]), np.vstack([a[1], c[1]])
            if np.allclose(a[0], c[0]):
                continue
            j = np.arange(k)
            j2 = (j + 1) % k
            dark = {} if a is not rings[-2] or not u else {'mat': (.9, 0, PLAIN), 'col': (.012, .012, .012)}
            out.add(V, M, np.concatenate([np.stack([j, j2, k + j2], -1), np.stack([j, k + j2, k + j], -1)]), **{**kw, **dark})
    return res


def strip(out, F, chart, loop, width, off=0.0, closed=True, height=.002, **kw):
    """A flat band with round shoulders lying on the surface along a line: seals, trims."""
    p, _ = chart.hit(F, chart.to(np.asarray(loop, float)), 0)
    n = grad(F, p)
    t = unit(np.roll(p, -1, 0) - np.roll(p, 1, 0)) if closed else unit(np.gradient(p, axis=0))
    b = unit(np.cross(n, t))
    w, h = width / 2, height
    prof = [(-w, -h * 1.5), (-w, 0), (-w * .8, h * .75), (-w * .45, h), (w * .45, h), (w * .8, h * .75), (w, 0), (w, -h * 1.5)]
    rows = np.stack([p + b * a + n * (c + off) for a, c in prof], 1)
    out.grid(rows, closed_v=closed, out=np.repeat(n[:, None], len(prof), 1).reshape(-1, 3), **kw)
    return out


# ---- export, same layout as export.html

def write_glb(path, parts):
    bin_, views, acc, meshes, nodes, mats = bytearray(), [], [], [], [], []

    def push(a, target):
        while len(bin_) % 4:
            bin_.append(0)
        views.append(dict(buffer=0, byteOffset=len(bin_), byteLength=a.nbytes, target=target))
        bin_.extend(a.tobytes())
        return len(views) - 1
    for name, mesh in parts.items():
        v, n, c, m, e, t = mesh.data()
        turn = lambda q: np.stack([-q[:, 2], q[:, 1], q[:, 0]], -1).astype('<f4')
        P, N = turn(v), turn(unit(n))
        assert np.isfinite(P).all() and np.isfinite(N).all(), name
        f = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]])
        flip = (f * N[t].sum(1)).sum(1) < 0
        t = t.copy()
        t[flip] = t[flip][:, [0, 2, 1]]
        at = {}

        def add(key, a, kind, **x):
            acc.append(dict(bufferView=push(a, 34963 if key == 'I' else 34962), componentType=5125 if key == 'I' else 5126, count=a.size if kind == 'SCALAR' else len(a), type=kind, **x))
            if key != 'I':
                at[key] = len(acc) - 1
            return len(acc) - 1
        add('POSITION', P, 'VEC3', min=P.min(0).tolist(), max=P.max(0).tolist())
        add('NORMAL', N, 'VEC3')
        add('COLOR_0', c.astype('<f4'), 'VEC4')
        add('TEXCOORD_0', m[:, :2].astype('<f4').copy(), 'VEC2')
        add('TEXCOORD_1', np.stack([m[:, 2] + .5, e], -1).astype('<f4'), 'VEC2')
        ix = add('I', t.astype('<u4').ravel(), 'SCALAR')
        mats.append(dict(name='Slot_' + name, pbrMetallicRoughness={}))
        meshes.append(dict(name=name, primitives=[dict(attributes=at, indices=ix, material=len(mats) - 1)]))
        nodes.append(dict(name=name, mesh=len(meshes) - 1))
    while len(bin_) % 4:
        bin_.append(0)
    js = json.dumps(dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=meshes, materials=mats, accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(bin_))])).encode()
    js += b' ' * (-len(js) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<5I', 0x46546C67, 2, 28 + len(js) + len(bin_), len(js), 0x4E4F534A) + js + struct.pack('<2I', len(bin_), 0x004E4942) + bytes(bin_))
