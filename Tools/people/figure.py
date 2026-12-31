# A person: skeleton, body shape and clothes. Clothes are real sheets of cloth: cut to the body in a straight pose, then the body moves into its pose
# and a small cloth solver lets them hang, so the folds at elbows, knees and hems come from the pose and not from a pattern.
# Axes as in cars/auto/lib.py: metres, x right (the person's right hand), y up, z back; everybody faces -z.
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cars', 'auto'))
from lib import *

TALL = 1.78     # the measures below are for this height


# ---- implicit shapes

def ell(p, c, r):
    """Distance to an ellipsoid, near enough."""
    q = (p - np.asarray(c, float)) / np.asarray(r, float)
    k0 = np.linalg.norm(q, axis=1)
    k1 = np.linalg.norm(q / np.asarray(r, float), axis=1)
    return np.where(k1 < 1e-6, -min(r), k0 * (k0 - 1) / np.maximum(k1, 1e-6))


def stick(p, a, b, ra, rb):
    """Distance to a tapered round stick; also how far along it."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = b - a
    t = np.clip(((p - a) @ d) / max(d @ d, 1e-12), 0, 1)
    return np.linalg.norm(p - a - t[:, None] * d, axis=1) - (ra + (rb - ra) * t), t


def chain(p, pts, rad, k=0):
    d = stick(p, pts[0], pts[1], rad[0], rad[1])[0]
    for i in range(1, len(pts) - 1):
        q = stick(p, pts[i], pts[i + 1], rad[i], rad[i + 1])[0]
        d = smin(d, q, k) if k else np.minimum(d, q)
    return d


def nets(f, lo, hi, h, block=8):
    """Surface of f = 0 (naive surface nets). Works out f only in blocks near the surface."""
    lo = np.asarray(lo, float)
    n = (np.ceil((np.asarray(hi, float) - lo) / h / block).astype(int)) * block + 1
    F = np.empty(n, 'f4')
    nb = (n - 1) // block
    B = np.stack(np.meshgrid(*[np.arange(k) for k in nb], indexing='ij'), -1).reshape(-1, 3)
    mid = f(lo + (B * block + block / 2) * h)
    near = np.abs(mid) < block * h * .866 * 1.35 + h
    big = np.repeat(np.repeat(np.repeat(mid.reshape(nb), block, 0), block, 1), block, 2)
    F[:-1, :-1, :-1] = big
    F[-1], F[:, -1], F[:, :, -1] = 9, 9, 9
    o = np.stack(np.meshgrid(*[np.arange(block + 1)] * 3, indexing='ij'), -1).reshape(-1, 3)
    B = B[near]
    for s in range(0, len(B), 512):
        q = (B[s:s + 512, None] * block + o).reshape(-1, 3)
        F[tuple(q.T)] = f(lo + q * h)
    I = F < 0
    c = [(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]
    m = n - 1
    cutout = lambda a, q: a[q[0]:q[0] + m[0], q[1]:q[1] + m[1], q[2]:q[2] + m[2]]
    s = sum(cutout(I, q).astype(np.int8) for q in c)
    act = np.argwhere((s > 0) & (s < 8))
    val = np.stack([F[act[:, 0] + q[0], act[:, 1] + q[1], act[:, 2] + q[2]] for q in c], 1)
    P, W = np.zeros((len(act), 3)), np.zeros(len(act))
    for a in range(8):
        for b in range(a + 1, 8):
            if sum(x != y for x, y in zip(c[a], c[b])) == 1:
                k = (val[:, a] < 0) != (val[:, b] < 0)
                t = val[k, a] / (val[k, a] - val[k, b])
                P[k] += np.array(c[a]) + (np.array(c[b]) - np.array(c[a])) * t[:, None]
                W[k] += 1
    V = lo + (act + P / W[:, None]) * h
    ids = np.full(m, -1)
    ids[tuple(act.T)] = np.arange(len(act))
    T = []
    for d in range(3):
        u, v = [(1, 2), (2, 0), (0, 1)][d]
        A0, B0 = np.take(I, np.arange(I.shape[d] - 1), d), np.take(I, np.arange(1, I.shape[d]), d)
        e = np.argwhere(A0 != B0)
        e = e[(e[:, u] > 0) & (e[:, v] > 0) & (e[:, u] < m[u]) & (e[:, v] < m[v])]
        turn = A0[tuple(e.T)]

        def cell(du, dv):
            q = e.copy()
            q[:, u] -= du
            q[:, v] -= dv
            return ids[tuple(q.T)]
        a, b, g, z = cell(1, 1), cell(0, 1), cell(0, 0), cell(1, 0)
        b, z = np.where(turn, b, z), np.where(turn, z, b)
        # the shorter way across, so that no direction is preferred
        ok = (a >= 0) & (b >= 0) & (g >= 0) & (z >= 0)
        a, b, g, z = a[ok], b[ok], g[ok], z[ok]
        one = np.linalg.norm(V[a] - V[g], axis=1) < np.linalg.norm(V[b] - V[z], axis=1)
        T += [np.where(one[:, None], np.stack([a, b, g], -1), np.stack([a, b, z], -1)), np.where(one[:, None], np.stack([a, g, z], -1), np.stack([b, g, z], -1))]
    return V, np.concatenate(T)


def edges(T):
    e = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1)
    return np.unique(e, axis=0, return_inverse=True, return_counts=True)


def normals(V, T):
    f = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
    n = np.zeros_like(V)
    for i in range(3):
        for k in range(3):
            n[:, k] += np.bincount(T[:, i], f[:, k], len(V))
    return unit(n)


def even(f, V, T, times=6, fixed=None):
    """Spreads the points of a surface evenly over it."""
    e, _, _ = edges(T)
    deg = np.bincount(e.ravel(), minlength=len(V))[:, None]
    for _ in range(times):
        s = np.stack([np.bincount(e[:, 0], V[e[:, 1], k], len(V)) + np.bincount(e[:, 1], V[e[:, 0], k], len(V)) for k in range(3)], -1) / np.maximum(deg, 1)
        q = V + (s - V) * .6
        if fixed is not None:
            q[fixed] = V[fixed]
        g = grad(f, q, 2e-3)
        V = q - g * f(q)[:, None]
    return V


def tidy(V, T, *more):
    u, i = np.unique(T, return_inverse=True)
    return (V[u], i.reshape(-1, 3), *[m[u] for m in more])


# ---- turning

def rot(yaw=0, pitch=0, roll=0):
    """yaw: to the person's left is positive; pitch: forward and down is positive; roll: head to the right is positive."""
    cy, sy, cp, sp, cr, sr = math.cos(yaw), math.sin(yaw), math.cos(-pitch), math.sin(-pitch), math.cos(-roll), math.sin(-roll)
    return np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]) @ np.array([[1, 0, 0], [0, cp, -sp], [0, sp, cp]]) @ np.array([[cr, -sr, 0], [sr, cr, 0], [0, 0, 1]])


def swing(a, b):
    """The shortest turn from direction a to b."""
    a, b = unit(np.asarray(a, float)), unit(np.asarray(b, float))
    v, c = np.cross(a, b), a @ b
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + k + k @ k / max(1 + c, 1e-4)


def joint(a, b, l1, l2, way):
    """Middle joint between a and b for two bones, bent towards `way`."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = b - a
    L = np.linalg.norm(d)
    k = max(1.0, L / (l1 + l2) * 1.004)
    l1, l2 = l1 * k, l2 * k
    x = (l1 * l1 - l2 * l2 + L * L) / (2 * L)
    w = np.asarray(way, float)
    w = unit(w - d / L * (w @ d / L))
    return a + d / L * x + w * math.sqrt(max(l1 * l1 - x * x, 0))


# ---- the body

# Along the spine from the hip joints (0) up: half width, depth to the front, depth to the back.
TRUNK = np.array([(-.17, .130, .080, .085), (-.12, .160, .098, .115), (-.05, .173, .108, .128), (.02, .168, .112, .118), (.10, .152, .112, .096), (.17, .144, .110, .088), (.25, .150, .114, .096),
                  (.33, .163, .122, .108), (.40, .168, .116, .116), (.47, .150, .092, .108), (.52, .105, .066, .090), (.56, .062, .054, .066), (.62, .056, .054, .060)])
SPINE = np.linspace(-.17, .62, 14)


class Body:
    """tall: metres; wide: shoulders; stout: girth; belly: metres added in front; woman: 0..1.
    pose: see STAND; at(k) moves everything k of the way from the tailor's pose (0) to the pose (1)."""
    def __init__(self, tall=1.78, wide=1.0, stout=1.0, belly=0.0, woman=0.0, pose=None, head=(0, 0, 0)):
        self.s, self.tall, self.woman, self.stout = tall / TALL, tall, woman, stout
        s = self.s
        t = TRUNK.copy()
        t[:, 1:] *= stout ** .8
        y = t[:, 0]
        t[:, 1] *= 1 + woman * (.055 * np.exp(-((y + .05) / .10) ** 2) - .10 * np.exp(-((y - .17) / .10) ** 2) - .08 * np.exp(-((y - .42) / .12) ** 2))
        t[:, 2] += belly * np.exp(-((y - .10) / .13) ** 2)
        t[:, 1] += belly * .35 * np.exp(-((y - .10) / .13) ** 2)
        t[:, 3] += woman * .008 * np.exp(-((y + .07) / .07) ** 2)
        t[:, :] *= s
        self.trunk = t
        self.sh = .176 * s * wide * (1 - .075 * woman)
        self.up, self.fore, self.thigh, self.shin = .295 * s, .255 * s, .425 * s, .412 * s
        self.hipw, self.ankle = .088 * s, .088 * s
        g = stout ** .9 * s * (1 - .10 * woman)
        self.ra = np.array([.056, .052, .045, .041]) * g          # shoulder, middle, above elbow, elbow
        self.rf = np.array([.041, .043, .035, .0275]) * g         # elbow, forearm, lower, wrist
        g2 = stout ** .8 * s
        self.rt = np.array([.086 * (1 + .05 * woman), .079, .066, .057]) * g2
        self.rs = np.array([.057, .058, .047, .038]) * g2
        self.pose, self.headturn = {**STAND, **(pose or {})}, head
        self.at(0)
        self.zero = {k: getattr(self, k) for k in ('S', 'R', 'uarm', 'farm', 'uleg', 'lleg', 'elbow', 'knee', 'J')}
        self.zero = {k: [q.copy() for q in v] if isinstance(v, list) else v.copy() for k, v in self.zero.items()}

    def at(self, k):
        s, q, z = self.s, self.pose, STAND
        mix = lambda a, b: np.asarray(a, float) + (np.asarray(b, float) - np.asarray(a, float)) * k
        e = k * k * (3 - 2 * k)
        pel, che = mix((0, 0, 0), q['pelvis']), mix((0, 0, 0), q['chest'])
        hx, hy, hz = q['hip']
        if hy is None:       # standing: as high as the straighter leg allows
            hy = min(self.ankle / s + q['feet'][i][3] + math.sqrt((.837 * .9985) ** 2 - ((i * 2 - 1) * (.088 - q['feet'][i][0]) + hx) ** 2 - (hz - q['feet'][i][1]) ** 2) for i in range(2))
        base = mix((0, .925 * s, 0), A(hx, hy, hz) * s)
        t = SPINE * s
        R = [rot(*(pel + (che - pel) * float(ease(.02 * s, .40 * s, x)))) for x in t]
        i0 = int(np.argmin(np.abs(SPINE)))
        P = np.zeros((len(t), 3))
        for i in range(i0 + 1, len(t)):
            P[i] = P[i - 1] + (R[i - 1] + R[i]) @ A(0, 1, 0) / 2 * (t[i] - t[i - 1])
        for i in range(i0 - 1, -1, -1):
            P[i] = P[i + 1] - (R[i] + R[i + 1]) @ A(0, 1, 0) / 2 * (t[i + 1] - t[i])
        P = P - (P[i0] + R[i0] @ A(0, -t[i0], 0)) + base
        self.S, self.R, self.t = P, np.array(R), t
        self.Rp, self.Rc = rot(*pel), rot(*che)
        neck = self.on(.47 * s)
        shr = mix((0, 0), q['shrug'])
        self.J = [neck + self.Rc @ A(e_ * self.sh, -.012 * s + shr[i] * s, .012 * s) for i, e_ in enumerate((-1, 1))]
        self.hands, self.elbow, self.uarm, self.farm = [], [], [], []
        down = [unit(A(e_ * .58, -.80, -.02)) for e_ in (-1, 1)]
        for i, e_ in enumerate((-1, 1)):
            a0 = self.J[i] + self.Rc @ down[i] * (self.up + self.fore) * .985
            tgt = q['hands'][i]
            goal = neck + self.Rc @ (A(e_ * tgt[0], tgt[1], tgt[2]) * s) if len(tgt) == 3 else np.asarray(tgt[:3], float) * s
            via = self.J[i] + self.Rc @ A(e_ * .16, -.30, -.40) * s      # out in front, so that nothing goes through the chest
            w = (1 - e) ** 2 * a0 + 2 * e * (1 - e) * via + e * e * goal if q['round'] else a0 + (goal - a0) * e
            way = mix((e_ * .3, -.2, 1), A(e_, 1, 1) * A(*q['elbows'][i]))
            el = joint(self.J[i], w, self.up, self.fore, self.Rc @ way)
            self.hands.append(w), self.elbow.append(el)
            d1 = unit(el - self.J[i])
            U = self.Rc @ swing(down[i], self.Rc.T @ d1)
            F = U @ swing(down[i], U.T @ unit(w - el))
            self.uarm.append(U), self.farm.append(F)
        self.hip = [base + self.Rp @ A(e_ * self.hipw, 0, 0) for e_ in (-1, 1)]
        self.feet, self.knee, self.uleg, self.lleg, self.footyaw = [], [], [], [], []
        rest = [unit(A(e_ * .075, -.835, 0)) for e_ in (-1, 1)]
        for i, e_ in enumerate((-1, 1)):
            x, z_, yaw, lift = q['feet'][i]
            a1 = A(e_ * x * s, self.ankle + lift * s, z_ * s)
            a0 = self.hip[i] + A(e_ * .075, -.835, 0) * s
            f = mix(a0, a1)
            y = yaw * e_ * -1 * k
            kn = joint(self.hip[i], f, self.thigh, self.shin, mix((0, 0, -1), A(e_, 1, 1) * A(*q['knees'][i])))
            U = self.Rp @ swing(rest[i], self.Rp.T @ unit(kn - self.hip[i]))
            F = U @ swing(rest[i], U.T @ unit(f - kn))
            self.feet.append(f), self.knee.append(kn), self.uleg.append(U), self.lleg.append(F), self.footyaw.append(y)
        self.neck = self.on(.56 * s)
        return self

    def on(self, t):
        return np.array([np.interp(t, self.t, self.S[:, k]) for k in range(3)])

    def along(self, p):
        """For points: place on the spine, and x, z beside it, and how far past its ends."""
        best, t, ax = np.full(len(p), 9.), np.zeros(len(p)), np.zeros(len(p))
        for i in range(len(self.t) - 1):
            a, d = self.S[i], self.S[i + 1] - self.S[i]
            L = np.linalg.norm(d)
            u = ((p - a) @ d) / (L * L)
            v = np.clip(u, 0, 1)
            r = np.linalg.norm(p - a - v[:, None] * d, axis=1)
            k = r < best
            best[k], t[k] = r[k], (self.t[i] + v * L)[k]
            if i == 0:
                ax = np.maximum(ax, -u * L)
            if i == len(self.t) - 2:
                ax = np.where((ax > 0), ax, np.maximum((u - 1) * L, 0))
        c = np.stack([np.interp(t, self.t, self.S[:, k]) for k in range(3)], -1)
        X = unit(np.stack([np.interp(t, self.t, self.R[:, k, 0]) for k in range(3)], -1))
        Z = unit(np.stack([np.interp(t, self.t, self.R[:, k, 2]) for k in range(3)], -1))
        q = p - c
        return t, (q * X).sum(1), (q * Z).sum(1), ax

    def tube(self, p, prof, got=None):
        """Distance to a trunk with the given profile, rows as TRUNK."""
        t, x, z, ax = got or self.along(p)
        a, f, b = (np.interp(t, prof[:, 0], prof[:, k]) for k in (1, 2, 3))
        r = np.where(z < 0, f, b)
        k0 = np.sqrt((x / a) ** 2 + (z / r) ** 2)
        k1 = np.sqrt((x / a ** 2) ** 2 + (z / r ** 2) ** 2)
        d = np.where(k1 < 1e-6, -r, k0 * (k0 - 1) / np.maximum(k1, 1e-6))
        return np.where(ax > 0, np.hypot(np.maximum(d, 0), ax) + np.minimum(d, 0) * 0, d)

    def torso(self, p):
        s = self.s
        got = self.along(p)
        d = self.tube(p, self.trunk, got)
        n = self.on(.545 * s)
        for i in range(2):
            d = smin(d, stick(p, n + self.Rc @ A((i * 2 - 1) * .03, .0, .012) * s, self.J[i] + self.Rc @ A(0, .008, .004) * s, .046 * s, .046 * s)[0], .04 * s)
            if self.woman:
                d = smin(d, ell(p, self.on(.325 * s) + self.Rc @ A((i * 2 - 1) * .078, 0, -.098) * s, np.array((.062, .062, .052)) * s * self.woman ** .3 * self.stout), .03)
        return d

    def arm(self, i, p, extra=0.0):
        a, b, c = self.J[i], self.elbow[i], self.hands[i]
        m = lambda q, r, t: q + (r - q) * t
        return chain(p, [a, m(a, b, .45), m(a, b, .85), b, m(b, c, .25), m(b, c, .7), c], np.concatenate([self.ra, self.rf[1:]]) + extra)

    def leg(self, i, p, extra=0.0):
        a, b, c = self.hip[i], self.knee[i], self.feet[i]
        m = lambda q, r, t: q + (r - q) * t
        return chain(p, [a, m(a, b, .4), m(a, b, .8), b, m(b, c, .3), m(b, c, .7), c], np.concatenate([self.rt, self.rs[1:]]) + extra)


# hip: middle between the hip joints. pelvis, chest: yaw, pitch, roll. hands: from the neck in the chest's own axes (x outwards). feet: x outwards, z, toes out, lift.
STAND = dict(hip=(0, .925, 0), pelvis=(0, 0, 0), chest=(0, .02, 0), hands=[(.24, -.56, -.06)] * 2, elbows=[(.35, -.2, 1)] * 2, shrug=(0, 0), feet=[(.11, .02, .15, 0)] * 2, knees=[(.10, 0, -1)] * 2, round=False)


# ---- cloth

def colour(e, n):
    """Sorts pairs into groups in which no point comes twice."""
    used, out = [set() for _ in range(n)], np.zeros(len(e), int)
    for k, (a, b) in enumerate(e.tolist()):
        c, ua, ub = 0, used[a], used[b]
        while c in ua or c in ub:
            c += 1
        ua.add(c), ub.add(c)
        out[k] = c
    return [np.nonzero(out == c)[0] for c in range(out.max() + 1)]


def patchy(p, size, seed=0):
    """Slow random waves, about -1..1, to make no two sleeves alike."""
    r = np.random.default_rng(seed)
    return sum(np.sin(p @ (unit(r.normal(size=3)) * 2 * math.pi / (size * r.uniform(.7, 1.5))) + r.uniform(0, 6.28)) for _ in range(5)) / 2.4


class Cloth:
    def __init__(self, V, T, rest=None, soft=.35, bend=.12, seed=0):
        """rest: function(points a, points b) -> rest length; bend: how much it resists folding."""
        self.T, self.x0 = T, V.copy()
        e, inv, _ = edges(T)
        inv = inv.ravel().reshape(3, -1)
        L = rest(V[e[:, 0]], V[e[:, 1]]) if rest else np.linalg.norm(V[e[:, 0]] - V[e[:, 1]], axis=1)
        # the two corners across from each edge hold the sheet flat
        far = np.full((len(e), 2), -1)
        for k, c in ((0, 2), (1, 0), (2, 1)):
            i = inv[k]
            first = far[i, 0] < 0
            # two triangles may meet the same edge in the same pass: never the same direction, so passes over sorted edges are safe enough
            u, j = np.unique(i, return_index=True)
            pick = np.zeros(len(i), bool)
            pick[j] = True
            for sel in (pick, ~pick):
                ii, cc = i[sel], T[sel, c]
                f0 = far[ii, 0] < 0
                far[ii[f0], 0] = cc[f0]
                far[ii[~f0], 1] = cc[~f0]
        k = (far >= 0).all(1)
        b = far[k]
        Lb = rest(V[b[:, 0]], V[b[:, 1]]) if rest else np.linalg.norm(V[b[:, 0]] - V[b[:, 1]], axis=1)
        self.groups = [(e[g, 0], e[g, 1], L[g], 1.0) for g in colour(e, len(V))] + [(b[g, 0], b[g, 1], Lb[g], bend) for g in colour(b, len(V))]
        self.soft = soft

    def run(self, follow, hit, w, steps, pinned, turns=10, settle=60, g=.0007, damp=.94, slip=.35, stay=None):
        """follow(k): where the points would be if they were painted on the body, k of the way into the pose. hit(x, k): corrects points that are inside something.
        w: free (1) or held (0) for each point. stay: how strongly each point is drawn to its place on the body, 0..1."""
        x = follow(0.0)
        x = x + normals(x, self.T) * (.0035 * sum(np.sin(x @ q + a) for q, a in ((A(61, 83, 47), 0), (A(-53, 107, 71), 2), (A(37, -139, 59), 4))))[:, None]      # never quite even, so that it can fold
        was, on = x.copy(), x.copy()
        inv = w.astype(float)
        for n in range(steps + settle):
            k = min(1.0, (n + 1) / steps)
            now = follow(k)
            v = (x - was) * damp if n else np.zeros_like(x)
            lim = np.linalg.norm(v, axis=1, keepdims=True)
            v *= np.minimum(1, .012 / np.maximum(lim, 1e-9))
            step = now - on
            was = x + step
            x = x + step + v
            x[:, 1] -= g * .5
            on = now
            held = inv == 0
            x[held] = now[held]
            if stay is not None:
                x += (now - x) * stay[:, None]
            for r in range(turns):
                for a, b, L, st in self.groups:
                    d = x[b] - x[a]
                    l = np.sqrt((d * d).sum(1))
                    wa, wb = inv[a], inv[b]
                    c = (l - L) / np.maximum(l * (wa + wb), 1e-9) * st
                    if st == 1.0:
                        c = np.where(l < L, c * self.soft, c)      # cloth gives way when pushed together
                    c = c[:, None] * d
                    x[a] += c * wa[:, None]
                    x[b] -= c * wb[:, None]
                if r % 4 == 3 or r == turns - 1:
                    y, touched = hit(x, k)
                    y[held] = x[held]
                    if r == turns - 1:       # where it rests on something it does not slide freely
                        was[touched] = y[touched] + (was[touched] - y[touched]) * slip
                    x = y
        return x


def loop(V, T, *more):
    """One step of smooth subdivision; extra values are carried along."""
    e, inv, cnt = edges(T)
    inv = inv.ravel().reshape(3, -1).T        # edge ids of 01, 12, 20
    n = len(V)
    X = np.concatenate([V] + [m.reshape(n, -1) for m in more], 1)
    dims = [3] + [m.reshape(n, -1).shape[1] for m in more]
    rim = cnt == 1
    opp = np.zeros((len(e), X.shape[1]))
    for k, c in ((0, 2), (1, 0), (2, 1)):
        for q in range(X.shape[1]):
            opp[:, q] += np.bincount(inv[:, k], X[T[:, c], q], len(e))
    E = (X[e[:, 0]] + X[e[:, 1]]) / 2
    E[~rim] = .375 * (X[e[~rim, 0]] + X[e[~rim, 1]]) + .25 * opp[~rim] / cnt[~rim][:, None]
    deg = np.bincount(e.ravel(), minlength=n)
    s = np.stack([np.bincount(e[:, 0], X[e[:, 1], q], n) + np.bincount(e[:, 1], X[e[:, 0], q], n) for q in range(X.shape[1])], -1)
    b = np.where(deg == 3, .1875, .375 / np.maximum(deg, 1))[:, None]
    P = X * (1 - deg[:, None] * b) + b * s
    r = e[rim]
    on = np.zeros(n, bool)
    on[r] = True
    sr = np.stack([np.bincount(r[:, 0], X[r[:, 1], q], n) + np.bincount(r[:, 1], X[r[:, 0], q], n) for q in range(X.shape[1])], -1)
    P[on] = .75 * X[on] + .25 * sr[on] / np.bincount(r.ravel(), minlength=n)[on][:, None]      # two neighbours, or four where two openings touch
    Y = np.concatenate([P, E])
    a, b2, c = T.T
    ab, bc, ca = (n + inv[:, k] for k in range(3))
    T2 = np.concatenate([np.stack(q, 1) for q in ((a, ab, ca), (b2, bc, ab), (c, ca, bc), (ab, bc, ca))])
    out, at = [], 0
    for d, m in zip(dims, [V, *more]):
        q = Y[:, at:at + d]
        out.append(q if m.ndim > 1 else q[:, 0])
        at += d
    return (out[0], T2, *out[1:])


def loops(T):
    """The open edges of a sheet as ordered rings of points."""
    d = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]])
    key = lambda q: q[:, 0].astype(np.int64) * (T.max() + 1) + q[:, 1]
    one = d[~np.isin(key(d), key(d[:, ::-1]))]
    nxt = dict(one.tolist())
    out = []
    while nxt:
        a = next(iter(nxt))
        ring = [a]
        while ring[-1] in nxt:
            b = nxt.pop(ring[-1])
            if b == a:
                break
            ring.append(b)
        out.append(np.array(ring))
    return [r for r in out if len(r) > 5]


def split(V, T, fields, *more):
    """Splits the triangles along the zero lines of values given per point (functions of the carried values), so that colours meet in clean edges."""
    X = np.concatenate([V] + [m.reshape(len(V), -1) for m in more], 1)
    dims = [3] + [m.reshape(len(V), -1).shape[1] for m in more]

    def parts(X):
        out, at = [], 0
        for d, m in zip(dims, [V, *more]):
            q = X[:, at:at + d]
            out.append(q if m.ndim > 1 else q[:, 0])
            at += d
        return out
    for g in fields:
        v = g(*parts(X))
        v = np.where(np.abs(v) < 1e-7, 1e-7, v)
        neg = (v < 0)[T]
        k = neg.sum(1)
        mix = (k == 1) | (k == 2)
        if not mix.any():
            continue
        t, o = T[mix], neg[mix]
        lone = np.where((o.sum(1) == 1)[:, None], o, ~o).argmax(1)
        i = np.arange(len(t))
        a, b, c = t[i, lone], t[i, (lone + 1) % 3], t[i, (lone + 2) % 3]
        e = np.sort(np.concatenate([np.stack([a, b], 1), np.stack([a, c], 1)]), 1)
        u, back = np.unique(e, axis=0, return_inverse=True)
        back = back.ravel()
        w = v[u[:, 0]] / (v[u[:, 0]] - v[u[:, 1]])
        new = X[u[:, 0]] + (X[u[:, 1]] - X[u[:, 0]]) * w[:, None]
        ab, ac = len(X) + back[:len(t)], len(X) + back[len(t):]
        X = np.vstack([X, new])
        T = np.concatenate([T[~mix], np.stack([a, ab, ac], 1), np.stack([ab, b, c], 1), np.stack([ab, c, ac], 1)])
    out = parts(X)
    return (out[0], T, *out[1:])


# ---- tailoring

def smooth(x, a, b):
    return ease(a, b, x)


class Top:
    """Jacket, fleece or hoodie. ease: air under it; length: hem below the hip joints (negative is lower); hem: air at the hem; cuff, waist: how far elastic pulls them in."""
    def __init__(self, B, ease_=.026, length=-.10, hem=.035, sleeve=.020, cuffr=.046, grow=.075, long=.05, bend=.10, cuff=1.0, waist=1.0, soft=.8, cell=.0145, layer=.012, bulge=(), steps=46, settle=60, neck=.522, hold=.10, rest_on=.022, seed=1, tucked=(False, False)):
        s, self.B = B.s, B
        self.layer, self.tucked = layer, tucked
        prof = np.array([(t * s, *[np.interp(t * s, B.trunk[:, 0], B.trunk[:, k]) for k in (1, 2, 3)]) for t in np.linspace(-.30, .62, 47)])
        t = prof[:, 0] / s
        chest = [np.interp(.36 * s, B.trunk[:, 0], B.trunk[:, k]) for k in (1, 2, 3)]
        bust = .018 * B.woman
        for k in (1, 2, 3):       # falls straight from the chest and the shoulder blades, or over the belly
            fall = np.maximum.accumulate(prof[::-1, k] * (t[::-1] < .40))[::-1]
            body = prof[:, k]
            prof[:, k] = np.where(t < .36, body + (np.maximum(fall, body) - body) * .62, body)
            prof[:, k] += (hem + (ease_ - hem) * ease(length, .34, t)) * s * (1 - .75 * ease(.44, .56, t))
        prof[:, 2] += bust * np.exp(-((t - .30) / .09) ** 2)
        self.prof = prof
        B.at(0)
        m = lambda q, r, u: q + (r - q) * u
        rad = [B.ra[0] + sleeve * 1.15, B.ra[1] + sleeve * 1.25, B.ra[2] + sleeve * 1.2, B.ra[3] + sleeve * 1.25, B.rf[1] + sleeve * 1.05, cuffr * s, cuffr * s * .96]

        def f(p):
            d = smax(B.tube(p, prof), -9 + 0 * p[:, 0], .01)
            for i in range(2):
                a, b, c = B.J[i], B.elbow[i], B.hands[i]
                d = smin(d, stick(p, B.on(.545 * s) + A((i * 2 - 1) * .035, -.004, .010) * s, a + A(0, .004, 0), .050 * s + ease_ * .55, B.ra[0] + sleeve * .75)[0], .05 * s)
                d = smin(d, chain(p, [a, m(a, b, .45), m(a, b, .85), b, m(b, c, .3), m(b, c, .85), c + (c - b) * .3], rad), .045 * s)
            return d
        self.f = f
        lo, hi = A(-.75, .60, -.36) * s, A(.75, 1.56, .36) * s
        hipy = B.on(0)[1]
        V, T = nets(f, lo, hi, cell)
        self.hem = hipy + length * s
        # three openings: hem, neck, wrists
        neckc = B.on(neck * s)
        nk = unit(A(0, 1, -.30))
        self.fields0 = [lambda p: self.hem - p[:, 1], lambda p: np.minimum((p - neckc) @ nk, .098 * s - np.abs(p[:, 0]))] + [lambda p, i=i: (p - B.hands[i] + unit(B.hands[i] - B.elbow[i]) * .006 * s) @ unit(B.hands[i] - B.elbow[i]) if True else 0 for i in range(2)]
        J0 = [q.copy() for q in B.elbow]
        H0 = [q.copy() for q in B.hands]
        self.fields0[2:] = [lambda p, i=i: np.where(p[:, 0] * (i * 2 - 1) > .25 * s, (p - H0[i]) @ unit(H0[i] - J0[i]) + .004 * s, -1) for i in range(2)]
        V, T, self.rims = open_up(V, T, self.fields0, cell)
        fixed = np.concatenate(self.rims)
        V = even(f, V, T, 5, fixed)
        self.V0, self.T = V, T
        # which bone carries what
        t0, x0, z0, _ = B.along(V)
        dt = B.tube(V, prof)
        self.w = np.zeros((len(V), 4))      # upper left, fore left, upper right, fore right
        self.lab = np.zeros(len(V), int)
        self.u = np.zeros(len(V))
        for i in range(2):
            a, b, c = B.J[i], B.elbow[i], B.hands[i]
            d1 = unit(b - a)
            u = (V - a) @ d1
            da = chain(V, [a, b, c], [rad[0], rad[3], rad[6]])
            up = ease(-.035 * s, .045 * s, dt - da) * ease(-.05 * s, .06 * s, u) * (V[:, 0] * (i * 2 - 1) > 0)
            fo = ease(-.05 * s, .05 * s, u - B.up) * up
            self.w[:, 2 * i], self.w[:, 2 * i + 1] = up - fo, fo
            self.lab[up > .5] = 1 + i
            self.u = np.where(up > .5, u, self.u)
        self.t0, self.xz0 = t0, np.stack([x0, z0], -1)
        arm = self.lab > 0
        ax = [unit(B.hands[i] - B.J[i]) for i in range(2)]
        t_at = lambda p: (p[:, 0] > 0).astype(int)
        elbow_u = [B.up, B.up]
        cufflen = .055 * s

        def rest(p, q):
            d = q - p
            L = np.linalg.norm(d, axis=1)
            mid = (p + q) / 2
            k = np.zeros(len(p))
            side = mid[:, 0] > 0
            isarm = np.zeros(len(p), bool)
            for i in range(2):
                here = side == (i == 1)
                u = (mid - B.zero['J'][i]) @ ax[i]
                da = chain(mid, [B.zero['J'][i], B.zero['elbow'][i], H0[i]], [rad[0], rad[3], rad[6]])
                on = here & (u > .08 * s) & (da < .02)
                isarm |= on
                c2 = ((d @ ax[i]) / np.maximum(L, 1e-9)) ** 2
                g_ = grow * (1 + 1.1 * np.exp(-((u - B.up) / (.09 * s)) ** 2) + .8 * np.exp(-((u - B.up - B.fore) / (.09 * s)) ** 2))
                end = B.up + B.fore - u
                k = np.where(on, c2 * g_ + (1 - c2) * ((cuff - 1) * (end < cufflen)), k)
            c2 = (d[:, 1] / np.maximum(L, 1e-9)) ** 2
            h = mid[:, 1] - self.hem
            k = np.where(isarm, k, c2 * long + (1 - c2) * (waist - 1) * (h < .045 * s) + c2 * (.05 if waist < 1 else 0) * (h < .16 * s))
            return L * (1 + k * np.where(k > 0, 1 + .6 * patchy(mid, .22 * s, seed), 1))
        self.cloth = Cloth(V, T, rest, soft, bend)
        nr = np.concatenate([r for r in self.rims_named['neck']])
        free = np.ones(len(V))
        free[np.linalg.norm(V[:, None] - V[nr][None], axis=2).min(1) < .016 * s] = 0
        self.free = free
        self.bulge = bulge
        stay = hold * ease(.05 * s, .015 * s, V[:, 1] - self.hem) * (self.lab == 0) + rest_on * (1 + .7 * patchy(V, .30 * s, seed + 5))
        stay = np.maximum(stay, .6 * (self.u > B.up + B.fore - .03 * s))
        self.x = self.cloth.run(self.follow, self.hit, free, steps, None, settle=settle, stay=stay)

    @property
    def rims_named(self):
        c = [self.V0[r].mean(0) for r in self.rims]
        out = dict(hem=[], neck=[], cuff=[])
        for r, q in zip(self.rims, c):
            out['cuff' if abs(q[0]) > .3 * self.B.s else 'hem' if q[1] < 1.15 * self.B.s else 'neck'].append(r)
        return out

    def carry(self, V0, w, t0, xz0):
        """Points of the straight pose, moved with the body as it stands now."""
        B = self.B
        c = np.stack([np.interp(t0, B.t, B.S[:, k]) for k in range(3)], -1)
        X = unit(np.stack([np.interp(t0, B.t, B.R[:, k, 0]) for k in range(3)], -1))
        Z = unit(np.stack([np.interp(t0, B.t, B.R[:, k, 2]) for k in range(3)], -1))
        Y = np.cross(Z, X)
        c0 = np.stack([np.interp(t0, B.t, B.zero['S'][:, k]) for k in range(3)], -1)
        q = V0 - c0
        out = (c + q[:, :1] * X + q[:, 1:2] * Y + q[:, 2:] * Z) * (1 - w.sum(1))[:, None]
        for i in range(2):
            out += (B.J[i] + (V0 - B.zero['J'][i]) @ B.uarm[i].T) * w[:, 2 * i, None]
            out += (B.elbow[i] + (V0 - B.zero['elbow'][i]) @ B.farm[i].T) * w[:, 2 * i + 1, None]
        return out

    def follow(self, k):
        self.B.at(k)
        return self.carry(self.V0, self.w, self.t0, self.xz0)

    def hit(self, x, k):
        B, s = self.B, self.B.s
        out, touched = x.copy(), np.zeros(len(x), bool)
        for lab in range(3):
            i = np.nonzero(self.lab == lab)[0]
            p = x[i]

            def f(q, u=None):
                if lab == 0:
                    d = B.torso(q) - self.layer
                    for j in range(2):
                        d = np.minimum(d, B.leg(j, q, .020))
                        # the arm presses the jacket in, but not at the shoulder where the two are one piece
                        free = np.linalg.norm(q - B.J[j], axis=1)
                        d = np.minimum(d, B.arm(j, q, .011) + .30 * ease(.20 * s, .10 * s, free))
                    for c, r in self.bulge:
                        d = np.minimum(d, np.linalg.norm(q - B.on(c[1] * s) - B.Rp @ (A(c[0], 0, c[2]) * s), axis=1) - r * s * k)
                    return d
                own = lab - 1
                d = B.arm(own, q, .007)
                near = np.linalg.norm(q - B.J[own], axis=1)
                near = .30 * ease(.22 * s, .10 * s, near)
                if self.tucked[own]:        # a hand in a pocket goes under the cloth
                    near = near + .30 * ease(.10 * s, .05 * s, np.linalg.norm(q - B.hands[own], axis=1))
                d = np.minimum(d, B.torso(q) - .020 + near)
                far = np.linalg.norm(q - B.J[1 - own], axis=1)
                d = np.minimum(d, B.arm(1 - own, q, .022))
                for j in range(2):
                    d = np.minimum(d, B.leg(j, q, .020))
                return d
            d = f(p)
            bad = d < 0
            if bad.any():
                q = p[bad]
                g = grad(f, q, 3e-3)
                out[i[bad]] = q - g * d[bad][:, None]
                touched[i[bad]] = True
        out[:, 1] = np.maximum(out[:, 1], .012)
        return out, touched


def open_up(V, T, fields, cell):
    """Cuts openings: drops what lies past each field's zero line and draws the new rim onto the line."""
    for g in fields:
        keep = g(V[T].mean(1)) < 0
        T = T[keep]
        V, T = tidy(V, T)
        # drop teeth: triangles that hang on by a single edge
        for _ in range(2):
            e, inv, cnt = edges(T)
            on = (cnt[inv.ravel().reshape(3, -1)] == 1).sum(0)
            if not (on >= 2).any():
                break
            T = T[on < 2]
            V, T = tidy(V, T)
        r = np.concatenate(loops(T))
        q = V[r]
        v = g(q)
        near = np.abs(v) < cell * 1.6
        if near.any():
            a = q[near]
            d = grad(g, a, 1e-4)
            for _ in range(2):
                a = a - d * g(a)[:, None]
            V[r[near]] = a
    return V, T, loops(T)


class Trousers:
    """fit: air round the thigh; hemr: radius at the ankle; grow: extra length that folds up over the shoes."""
    def __init__(self, B, fit=.016, kneefit=.022, hemr=.074, grow=.07, bend=.09, soft=.8, cell=.0145, boots=None, end=.055, steps=40, settle=60, waist=.115, rest_on=.022, seed=1):
        s, self.B, self.boots = B.s, B, boots
        prof = np.array([(t * s, *[np.interp(t * s, B.trunk[:, 0], B.trunk[:, k]) for k in (1, 2, 3)]) for t in np.linspace(-.17, .30, 24)])
        prof[:, 1:] += .010 * s
        B.at(0)
        m = lambda q, r, u: q + (r - q) * u
        rad = [B.rt[0] + fit * .8, B.rt[1] + fit, B.rt[2] + kneefit, B.rt[3] + kneefit, max(B.rs[1] + kneefit * .8, hemr * s), hemr * s, hemr * s]

        def f(p):
            d = np.full(len(p), 9.)
            for i in range(2):
                a, b, c = B.hip[i], B.knee[i], B.feet[i]
                d = smin(d, chain(p, [a, m(a, b, .4), m(a, b, .8), b, m(b, c, .35), m(b, c, .8), c + (c - b) * .3], rad), .02 * s) if i else chain(p, [a, m(a, b, .4), m(a, b, .8), b, m(b, c, .35), m(b, c, .8), c + (c - b) * .3], rad)
            return smin(B.tube(p, prof), d, .05 * s)
        V, T = nets(f, A(-.36, -.04, -.26) * s, A(.36, 1.12, .26) * s, cell)
        top = B.on(waist * s)[1]
        F0 = [q.copy() for q in B.feet]
        K0 = [q.copy() for q in B.knee]
        V, T, self.rims = open_up(V, T, [lambda p: p[:, 1] - top] + [lambda p, i=i: np.where(p[:, 0] * (i * 2 - 1) > 0, end * s - p[:, 1], -1) for i in range(2)], cell)
        V = even(f, V, T, 5, np.concatenate(self.rims))
        self.V0, self.T = V, T
        self.t0 = B.along(V)[0]
        side = ease(-.022 * s, .022 * s, V[:, 0])
        thigh = ease(.055 * s, -.075 * s, V[:, 1] - B.hip[0][1])
        shin = ease(.05 * s, -.05 * s, V[:, 1] - B.knee[0][1])
        self.w = np.stack([thigh * (1 - shin) * (1 - side), shin * (1 - side), thigh * (1 - shin) * side, shin * side], -1)
        self.lab = (V[:, 0] > 0).astype(int)

        def rest(p, q):
            d = q - p
            L = np.linalg.norm(d, axis=1)
            y = (p + q)[:, 1] / 2
            c2 = (d[:, 1] / np.maximum(L, 1e-9)) ** 2
            k = np.where(y < B.hip[0][1] * 1.02, grow * (.55 + .9 * np.exp(-((y - .52 * s) / (.10 * s)) ** 2) + 1.7 * ease(.34 * s, .10 * s, y)), 0)
            return L * (1 + k * c2 * (1 + .6 * patchy((p + q) / 2, .22 * s, seed)))
        k0 = B.knee[0][1]
        self.cloth = Cloth(V, T, rest, soft, bend)
        free = (V[:, 1] < top - .02 * s).astype(float)
        self.free = free
        stay = .5 * (V[:, 1] < (end + .012) * s) + rest_on * (1 + .7 * patchy(V, .30 * s, seed + 5))
        self.x = self.cloth.run(self.follow, self.hit, free, steps, None, settle=settle, stay=stay)

    def carry(self, V0, w, t0):
        B = self.B
        out = (B.on(0) + (V0 - (B.zero['S'][0] + (B.zero['S'][-1] - B.zero['S'][0]) * (0 - B.t[0]) / (B.t[-1] - B.t[0]))) @ B.Rp.T) * (1 - w.sum(1))[:, None]
        for i in range(2):
            out += (B.hip[i] + (V0 - self.hip0[i]) @ B.uleg[i].T) * w[:, 2 * i, None]
            out += (B.knee[i] + (V0 - B.zero['knee'][i]) @ B.lleg[i].T) * w[:, 2 * i + 1, None]
        return out

    @property
    def hip0(self):
        return [A(e * self.B.hipw, .925 * self.B.s, 0) for e in (-1, 1)]

    def follow(self, k):
        self.B.at(k)
        return self.carry(self.V0, self.w, self.t0)

    def hit(self, x, k):
        B = self.B
        out, touched = x.copy(), np.zeros(len(x), bool)
        for lab in range(2):
            i = np.nonzero(self.lab == lab)[0]
            p = x[i]

            def f(q):
                d = np.minimum(B.leg(lab, q, .005), B.torso(q) - .004)
                if self.boots:
                    d = np.minimum(d, self.boots(lab, q) - .004)
                return np.minimum(d, B.leg(1 - lab, q, .018) + .3 * ease(.70 * B.s, .85 * B.s, q[:, 1]))
            d = f(p)
            bad = d < 0
            if bad.any():
                g = grad(f, p[bad], 3e-3)
                out[i[bad]] = p[bad] - g * d[bad][:, None]
                touched[i[bad]] = True
        out[:, 1] = np.maximum(out[:, 1], .010)
        return out, touched
