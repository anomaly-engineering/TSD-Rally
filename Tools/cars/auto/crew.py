# The two people in the car. Bodies, gloves and helmets are sculpted as one implicit shape (joined softly, with folds in the cloth) and skinned.
# They are made at their size in the game and then divided by the stretch the game gives the crew (RallyGame.cpp, Shell[4]).
from hatch import *

SX, SY, SZ = S.sc or (1., 1., 1.)
ACCENT = {'2': (.50, .020, .014), '0': (.50, .020, .014), '1': (.55, .17, .020), '3': (.55, .17, .020), '4': (.55, .17, .020)}[CAR[0]]
NAVY, WHITE, INK = (.016, .026, .064), (.47, .47, .46), (.014, .014, .015)
WHEEL_AT, WHEEL_LEAN, WHEEL_R = (-.36 * SX, .272 * SY, -.02 * SZ), -.36, .170 * SX


def nets(f, lo, hi, h):
    """Surface of f = 0 as points and triangles (naive surface nets)."""
    ax = [np.arange(a, b + h, h) for a, b in zip(lo, hi)]
    G = np.stack(np.meshgrid(*ax, indexing='ij'), -1)
    F = f(G.reshape(-1, 3)).reshape(G.shape[:3])
    I = F < 0
    n = np.array(F.shape) - 1
    c = [(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]
    cut = lambda A_, q: A_[q[0]:q[0] + n[0], q[1]:q[1] + n[1], q[2]:q[2] + n[2]]
    s = sum(cut(I, q).astype(np.int8) for q in c)
    act = np.argwhere((s > 0) & (s < 8))
    val = np.stack([F[act[:, 0] + q[0], act[:, 1] + q[1], act[:, 2] + q[2]] for q in c], 1)
    P, W = np.zeros((len(act), 3)), np.zeros(len(act))
    for a in range(8):
        for b in range(a + 1, 8):
            if sum(x != y for x, y in zip(c[a], c[b])) == 1:
                m = (val[:, a] < 0) != (val[:, b] < 0)
                t = val[m, a] / (val[m, a] - val[m, b])
                P[m] += np.array(c[a]) + (np.array(c[b]) - np.array(c[a])) * t[:, None]
                W[m] += 1
    V = np.array(lo) + (act + P / W[:, None]) * h
    ids = np.full(n, -1)
    ids[tuple(act.T)] = np.arange(len(act))
    T = []
    for d in range(3):
        u, v = [(1, 2), (2, 0), (0, 1)][d]
        A0 = np.take(I, np.arange(I.shape[d] - 1), d)
        B0 = np.take(I, np.arange(1, I.shape[d]), d)
        e = np.argwhere(A0 != B0)
        e = e[(e[:, u] > 0) & (e[:, v] > 0) & (e[:, u] < n[u]) & (e[:, v] < n[v])]
        def cell(du, dv):
            q = e.copy()
            q[:, u] -= du
            q[:, v] -= dv
            return ids[tuple(q.T)]
        a, b, g, h_ = cell(1, 1), cell(0, 1), cell(0, 0), cell(1, 0)
        T += [np.stack([a, b, g], -1), np.stack([a, g, h_], -1)]
    T = np.concatenate(T)
    return V, T[(T >= 0).all(1)]


def bone(p, a, b, ra, rb):
    """Distance to a tapered rounded stick; also how far along it is."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = b - a
    t = np.clip(((p - a) @ d) / (d @ d), 0, 1)
    return np.linalg.norm(p - a - t[:, None] * d, axis=1) - (ra + (rb - ra) * t), t


def union(a, b, k):
    return smin(a, b, k)


def cut(V, T, fields):
    """Splits the triangles along the zero lines of the fields, so colours meet in clean edges."""
    for g in fields:
        v = g(V)
        v = np.where(np.abs(v) < 1e-7, 1e-7, v)
        neg = (v < 0)[T]
        k = neg.sum(1)
        mix = (k == 1) | (k == 2)
        if not mix.any():
            continue
        t, o = T[mix], neg[mix]
        lone = np.where((o.sum(1) == 1)[:, None], o, ~o).argmax(1)      # the corner on its own side
        i = np.arange(len(t))
        a, b, c = t[i, lone], t[i, (lone + 1) % 3], t[i, (lone + 2) % 3]
        e = np.sort(np.concatenate([np.stack([a, b], 1), np.stack([a, c], 1)]), 1)
        u, back = np.unique(e, axis=0, return_inverse=True)
        back = back.ravel()
        w = v[u[:, 0]] / (v[u[:, 0]] - v[u[:, 1]])
        new = V[u[:, 0]] + (V[u[:, 1]] - V[u[:, 0]]) * w[:, None]
        ab, ac = len(V) + back[:len(t)], len(V) + back[len(t):]
        V = np.vstack([V, new])
        T = np.concatenate([T[~mix], np.stack([a, ab, ac], 1), np.stack([ab, b, c], 1), np.stack([ab, c, ac], 1)])
    return V, T


def paint(m, V, T, N, zone, looks):
    """Adds the skin piece by piece: zone gives a number per triangle, looks its colour and material."""
    for k in np.unique(zone):
        t = T[zone == k]
        u, i = np.unique(t, return_inverse=True)
        m.add(V[u], N[u], i.reshape(-1, 3), **looks[int(k)])


def to_model(x0):
    return lambda v, n: ((v + A(x0 * SX, 0, 0) - A(0, .665 * (SY - SX), 0)) / A(SX, SX, SZ), n * A(SX, SX, SZ))


def knee(a, b, l1, l2, way):
    """Middle joint between a and b for two bones, bent towards `way`."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    d = b - a
    L = np.linalg.norm(d)
    k = max(1.0, L / (l1 + l2) * 1.012)
    l1, l2 = l1 * k, l2 * k
    x = (l1 * l1 - l2 * l2 + L * L) / (2 * L)
    w = np.asarray(way, float)
    w = unit(w - d / L * (w @ d / L))
    return a + d / L * x + w * math.sqrt(max(l1 * l1 - x * x, 0))


def hand(rim, thumb_in):
    """Right hand round a bar along y; x points out from the wheel, z to the driver."""
    R = rim + .0088
    ring = lambda a, r=R: A(math.cos(a) * r, 0, math.sin(a) * r)
    F = []
    for i, y in enumerate((.034, .0115, -.011, -.032)):
        far = (3.75, 3.95, 3.85, 3.55)[i]
        a = -np.linspace(-.55, far - .55 if not thumb_in else 2.9, 6)
        q = [ring(x) + A(0, y * (1 - .10 * j / 5), 0) for j, x in enumerate(a)]
        if thumb_in:     # flat under a book
            q = [A(.026, y, .002), A(.018, y, -.012), A(-.004, y, -.0145), A(-.028, y * .95, -.0135), A(-.050, y * .9, -.0125)]
        F.append((q, (.0098, .0100, .0097, .0086)[i]))
    base = A(R * .85 + .006, 0, R * .55)
    wrist = A(.034, -.026, .082) if not thumb_in else A(.050, -.074, .016)
    th = [base + A(.002, -.012, .010), A(R * .62, .022, R * .95), A(R * .10, .058, R * 1.05)] if not thumb_in else [A(.026, -.010, .010), A(.004, .010, .0145), A(-.026, .022, .0130)]

    def f(p):
        d = np.full(len(p), 9.)
        for q, r in F:
            one = np.full(len(p), 9.)
            for j, (a, b) in enumerate(zip(q, q[1:])):
                one = np.minimum(one, bone(p, a, b, r * (1 - .035 * j), r * (1 - .035 * (j + 1)))[0])
            d = union(d, one, .0035)
        palm = np.full(len(p), 9.)
        for y in (.030, .010, -.010, -.028):
            palm = union(palm, bone(p, F[0][0][0] * A(1, 0, 1) + A(0, y, 0), wrist + (A(0, 0, -.022) if not thumb_in else A(0, .024, 0)) + A(y * .15, y * .45, 0), .0120, .0165)[0], .012)
        d = union(d, palm, .008)
        d = union(d, bone(p, wrist + (base - wrist) * .25, th[0], .0195, .0155)[0], .012)
        d = union(d, np.minimum(bone(p, th[0], th[1], .0145, .0115)[0], bone(p, th[1], th[2], .0115, .0095)[0]), .007)
        d = union(d, bone(p, wrist, wrist + unit(wrist - base) * .035, .0250, .0305)[0], .010)
        crease = np.sin(p[:, 0] * 260 + p[:, 2] * 210 + 2 * np.sin(p[:, 1] * 90)) * .0004
        return d + crease
    return f, wrist, wrist + unit(wrist - base) * .035


def helmet(m, H, base, accent, second):
    """Full-face rally helmet: eye port with a rubber edge, dark visor on pivots, chin vents, a lip at the back, painted stripes."""
    k = SX * .95
    def outer(p):
        x, y, z = p[:, 0], p[:, 1], p[:, 2]
        zz = np.where(z > 0, z / .150, z / .138)
        yy = np.where(y > 0, y / .140, y / .150)
        egg = ((np.abs(x) / .124) ** 2.35 + np.abs(yy) ** 2.35 + np.abs(zz) ** 2.35 + 1e-9) ** (1 / 2.35)
        d = (egg - 1) * .128
        bar = np.hypot(np.hypot(x / 1.0, (z + .020) * .98) - .098, (y + .085) * .82) - .036     # chin bar, a ring round the jaw
        d = smin(d, np.where(z < .06, bar, bar + (z - .06) * 1.2), .040)
        lip = np.hypot(np.hypot(x, z - .012) - .134, (y - .012 + .10 * (z - .14)) * 1.6) - .010                     # lip at the back
        d = smin(d, lip + ease(.10, .02, z) * .05, .022)
        return smax(d, -(y + .128 + .10 * (z + .02)), .016)
    def port(p):
        a = np.arctan2(np.abs(p[:, 0]), -p[:, 2])
        mid, tall = .006 - .012 * (a / 1.4) ** 2, .047 - .013 * ease(.75, 1.45, a)
        return np.maximum(np.abs(p[:, 1] - mid) - tall, (a - 1.42) * .11)
    def vents(p):
        x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
        chin = np.maximum(np.maximum(np.abs(np.abs(y + .083) - .0085) - .0045, np.maximum(x - .036, .010 - x)), z + .06)
        top = np.maximum(np.maximum(np.abs(x - .040) - .0055, np.abs(z + .045) - .016), .06 - y)
        return np.minimum(chin, top)
    def f(p):
        E, q = port(p), vents(p)
        return outer(p) + .0042 * ease(.0012, -.0012, E) + .0022 * np.exp(-((E - .0050) / .0015) ** 2) * -.5 + .0065 * ease(.0010, -.0016, q)
    V, T = nets(f, (-.155, -.150, -.175), (.155, .160, .175), .0030)
    swp = lambda p: p[:, 1] + .055 - .55 * np.clip(p[:, 2] + .01, -.2, .2) - .06 * np.sin(p[:, 2] * 14)
    rim = lambda p: p[:, 1] + .116 + .10 * (p[:, 2] + .02)
    V, T = cut(V, T, [port, lambda p: port(p) - .0065, lambda p: vents(p) - .0004, swp, lambda p: np.abs(swp(p) - .006) - .0045, lambda p: np.abs(p[:, 0]) - .022, lambda p: np.abs(np.abs(p[:, 0]) - .0285) - .0025, lambda p: p[:, 1] - .035, rim])
    N = grad(f, V, .0010)
    M_ = V[T].mean(1)
    E, q, x, y, z, sweep = port(M_), vents(M_), M_[:, 0], M_[:, 1], M_[:, 2], swp(M_)
    zone = np.zeros(len(T), int)
    zone[sweep < 0], zone[np.abs(sweep - .006) < .0045] = 1, 2
    zone[(np.abs(x) < .022) & (y > .035)], zone[(np.abs(np.abs(x) - .0285) < .0025) & (y > .035)] = 2, 1
    zone[(E > 0) & (E < .0065)] = 3
    zone[q < .0004] = 3
    zone[E <= 0] = 4
    zone[(E <= 0) & (y > .035)] = 5
    zone[rim(M_) < 0] = 3
    paintw = lambda c: dict(col=c, mat=(.16, 0, PLAIN))
    s = Mesh()
    paint(s, V, T, N, zone, {0: paintw(base), 1: paintw(second), 2: paintw(accent), 3: dict(col=INK, mat=(.65, 0, RUBBER)), 4: dict(col=(.010, .012, .016), mat=(.045, .35, PLAIN)), 5: paintw((.012, .012, .013))})
    for e in (-1, 1):       # visor pivots, strap ends, posts for the neck restraint
        c = A(e * .1225, .003, -.010)
        o = Mesh()
        o.lathe([(-.010, .0205), (.001, .0200), (.0025, .0180), (.0020, .0125), (.0035, .0110), (.0035, .0005)], 'x', (0, 0, 0), 36, split=45, **dict(col=(.020, .020, .021), mat=(.35, 0, PLAIN)))
        o.box((.0040, 0, 0), (.0006, .0075, .0012), .0005, seg=1, col=(.5, .5, .5), mat=(.3, 1, METAL))
        s.put(o, lambda v, n, e=e, c=c: (v * A(e, 1, 1) + c, n * A(e, 1, 1)))
        s.lathe([(-.006, .0075), (.002, .0070), (.003, .0045), (.003, .0005)], 'x', (e * .121, -.052, .062), 20, split=45, flip=e < 0, col=(.5, .5, .52), mat=(.3, 1, METAL))
    from wheels import text_mesh
    a, t = text_mesh('TSD RALLY', .0125, 0)          # on the dark strip over the visor
    an = -a[:, 0] / .134
    pts = np.stack([np.sin(an) * .2, a[:, 1] + .0445, -np.cos(an) * .2], -1)
    lo, hi = np.full(len(pts), .3), np.full(len(pts), 1.)
    for _ in range(26):
        mid = (lo + hi) / 2
        ins = f(pts * np.stack([mid, 0 * mid + 1, mid], -1)) < 0
        lo, hi = np.where(ins, mid, lo), np.where(ins, hi, mid)
    q = pts * np.stack([hi, 0 * hi + 1, hi], -1)
    n = grad(f, q)
    s.add(q + n * .0007, n, t, col=(.62, .62, .62), mat=(.35, 0, PLAIN))
    m.put(s, lambda v, n: (v * k + H, n))


def body(m, x0, driver):
    c = lambda x, y, z: A(x * SX, y * SY, z * SZ)
    r = SX
    fwd = -.22 * (SZ - SX)
    hip, waist, chest, neck = c(0, .075, .505), c(0, .200, .535) + A(0, 0, fwd * .5), c(0, .355, .572) + A(0, 0, fwd), c(0, .505, .585) + A(0, 0, fwd)
    H = neck + A(0, .150 * r, -.037)
    sh = [chest + A(e * .172 * r, .088 * r, .018) for e in (-1, 1)]
    ct, sn = math.cos(WHEEL_LEAN), math.sin(WHEEL_LEAN)
    hands = []
    for i, e in enumerate((-1, 1)):
        if driver:      # quarter to three, on the leaning rim
            f, w0, w1 = hand(.0165 * r, False)
            a = .20
            o, T_, N_ = A(math.cos(a) * WHEEL_R, math.sin(a) * WHEEL_R, 0), A(-math.sin(a), math.cos(a), 0), A(math.cos(a), math.sin(a), 0)
            lean = lambda v: np.stack([v[..., 0], v[..., 1] * ct - v[..., 2] * sn, v[..., 1] * sn + v[..., 2] * ct], -1)
            M = np.stack([N_, T_, A(0, 0, 1)], 1)
            pos = lambda v, e=e, o=o, M=M: lean(v @ M.T + o) * A(e, 1, 1) + A(0, WHEEL_AT[1], WHEEL_AT[2])
            back = lambda v, e=e, o=o, M=M: (np.stack([v[..., 0] * e, (v[..., 1] - WHEEL_AT[1]) * ct + (v[..., 2] - WHEEL_AT[2]) * sn, -(v[..., 1] - WHEEL_AT[1]) * sn + (v[..., 2] - WHEEL_AT[2]) * ct], -1) - o) @ M
        else:           # both hands on the note book
            f, w0, w1 = hand(.004, True)
            bk = c(0, .262, .205) + A(0, 0, fwd)
            tb = .55
            ty, tz = A(0, math.sin(tb), -math.cos(tb)), A(0, math.cos(tb), math.sin(tb))
            M = np.stack([A(1, 0, 0), ty, tz], 1)
            o = A(.108, -.020, 0)
            pos = lambda v, e=e, o=o, M=M: ((v + o) @ M.T) * A(e, 1, 1) + bk
            back = lambda v, e=e, o=o, M=M: ((v - bk) * A(e, 1, 1)) @ M - o
        hands.append((f, pos, back, pos(w0), pos(w1)))
    elbow = [knee(sh[i], hands[i][3], .295 * r, .275 * r, (e * .55, -.80, .25)) for i, e in enumerate((-1, 1))]
    hj = [hip + A(e * .082 * r, -.012, -.02) for e in (-1, 1)]
    kn = [c(e * (.128 if driver else .105), .122 if driver else .135, .085) for e in (-1, 1)]
    an = [c(e * .096, -.095, -.285) for e in (-1, 1)]
    toe = [c(e * .100, -.108, -.415) for e in (-1, 1)]
    heel = [c(e * .096, -.160, -.300) for e in (-1, 1)]
    wide = A(.70, 1, 1)
    wob = lambda p: np.sin(p[:, 0] * 31 + p[:, 1] * 17) + np.sin(p[:, 1] * 27 - p[:, 2] * 23 + 1.3) + np.sin(p[:, 2] * 35 + p[:, 0] * 21 + 2.1)

    def limbs(p):
        arm, leg = np.full(len(p), 9.), np.full(len(p), 9.)
        w = wob(p)
        for i, e in enumerate((-1, 1)):
            a, ta = bone(p, sh[i], elbow[i], .061 * r, .048 * r)
            b, tb_ = bone(p, elbow[i], hands[i][4], .0475 * r, .0335 * r)
            # cloth gathers at the elbow, twists down the sleeve and bunches over the cuff
            s1 = np.linalg.norm(p - elbow[i], axis=1)
            fold = lambda s, q, amp: amp * (np.abs(np.sin(s * q + w * 1.1)) ** .7 - .45)
            a = a - fold(s1, 78, .0062 * r) * np.exp(-(s1 / .13) ** 2) - fold(np.linalg.norm(p - sh[i], axis=1), 60, .0045 * r) * np.exp(-(np.linalg.norm(p - sh[i], axis=1) / .13) ** 2)
            s2 = np.linalg.norm(p - hands[i][4], axis=1)
            b = b - fold(s1, 78, .0062 * r) * np.exp(-(s1 / .12) ** 2) - fold(s2, 105, .0050 * r) * np.exp(-(s2 / .10) ** 2)
            arm = np.minimum(arm, union(a, b, .030))
            a, ta = bone(p, hj[i], kn[i], .086 * r, .064 * r)
            b, tb_ = bone(p, kn[i], an[i], .060 * r, .046 * r)
            s1, s0, s2 = np.linalg.norm(p - kn[i], axis=1), np.linalg.norm(p - hj[i], axis=1), np.linalg.norm(p - an[i], axis=1)
            a = a - fold(s1, 62, .0060 * r) * np.exp(-(s1 / .15) ** 2) - fold(s0, 52, .0080 * r) * np.exp(-(s0 / .15) ** 2)
            b = b - fold(s1, 62, .0055 * r) * np.exp(-(s1 / .14) ** 2) - fold(s2, 85, .0060 * r) * np.exp(-(s2 / .11) ** 2)
            leg = np.minimum(leg, union(a, b, .035))
        return arm, leg

    def boots(p):
        d = np.full(len(p), 9.)
        for i in range(2):
            f1 = bone(p, heel[i] + A(0, .022, 0), toe[i], .034 * r, .029 * r)[0]
            f2 = bone(p, an[i] + A(0, .020, .004), heel[i] + A(0, .030, 0), .041 * r, .036 * r)[0]
            d = np.minimum(d, union(f1, f2, .030))
        return d

    def torso(p):
        q = p * wide
        d = bone(q, hip * wide, waist * wide, .112 * r, .100 * r)[0]
        d = union(d, bone(q, waist * wide, chest * wide, .100 * r, .118 * r)[0], .05)
        d = union(d, bone(p, sh[0] - A(-.02, .004, 0), sh[1] - A(.02, .004, 0), .058 * r, .058 * r)[0], .07)
        d = union(d, bone(p, chest + A(0, .09, .01), neck + A(0, .010, -.006), .060 * r, .051 * r)[0], .05)
        y = p[:, 1]
        fold = np.abs(np.sin(y * 74 / SY + np.abs(p[:, 0]) * 26 + wob(p) * .9)) ** .7 - .45
        d = d - fold * .0060 * r * np.exp(-((y - .165 * SY) / (.085 * SY)) ** 2)
        d = d - (np.abs(np.sin((y + np.abs(p[:, 0]) * 1.1) * 46 + wob(p) * .8)) ** .8 - .5) * .0032 * r * ease(.24 * SY, .33 * SY, y)
        return d + .0035 * np.exp(-(p[:, 0] / .0035) ** 2) * (p[:, 2] < chest[2])       # zip

    def f(p):
        arm, leg = limbs(p)
        d = union(torso(p), arm, .038)
        d = union(d, leg, .045)
        return np.minimum(d, smax(boots(p), -9 + 0 * d, .01))
    lo, hi = A(-.32, -.225, -.47) * A(r, SY, SZ), A(.32, .545, .745) * A(r, SY, SZ)
    V, T = nets(f, lo, hi, .0068 * r)
    up_ = lambda i: unit(A(0, -(toe[i] - heel[i])[2], (toe[i] - heel[i])[1]))
    F1 = [lambda p: p[:, 1] / SY - .3255 - .10 * np.abs(p[:, 0]) / r, lambda p: p[:, 1] / SY - .3145 - .10 * np.abs(p[:, 0]) / r, lambda p: np.abs(p[:, 1] / SY - .118) - .013, lambda p: p[:, 1] / SY - .480, lambda p: np.abs(p[:, 0]) / r - .09,
          lambda p: (lambda q: q[0] - np.minimum(torso(p), q[1]) + .002)(limbs(p)), lambda p: boots(p) - np.minimum(limbs(p)[1], torso(p)) - .0005,
          lambda p: np.abs(np.abs(p[:, 0]) / r - (.150 if driver else .130)) - .008]
    for i in range(2):
        F1 += [lambda p, i=i, k=k: bone(p, sh[i], elbow[i], 1, 1)[1] - k for k in (.442, .498)] + [lambda p, i=i: bone(p, elbow[i], hands[i][4], 1, 1)[1] - .93, lambda p, i=i: (p - heel[i] - A(0, .022, 0)) @ up_(i) + .020 * r]
    V, T = cut(V, T, F1)
    N = grad(f, V, .0022)
    skin, V = V, V[T].mean(1)
    arm, leg = limbs(V)
    tor, bt = torso(V), boots(V)
    zone = np.zeros(len(V), int)
    x, y = np.abs(V[:, 0]) / r, V[:, 1] / SY
    isarm = arm < np.minimum(tor, leg) - .002
    zone[(~isarm) & (tor <= leg) & (y > .325 + .10 * x)] = 1                    # light yoke
    zone[(~isarm) & (np.abs(y - .320 - .10 * x) < .0055) & (tor <= leg)] = 2
    for i in range(2):
        d1, t1 = bone(V, sh[i], elbow[i], .061 * r, .048 * r)
        d2, t2 = bone(V, elbow[i], hands[i][4], .0475 * r, .0335 * r)
        up, low = isarm & (d1 < d2) & (V[:, 0] * (i * 2 - 1) > 0), isarm & (d2 <= d1) & (V[:, 0] * (i * 2 - 1) > 0)
        zone[up & (t1 < .47)] = 1
        zone[up & (np.abs(t1 - .47) < .028)] = 2
        zone[low & (t2 > .93)] = 3
        a = np.arctan2(V[:, 0] - hj[i][0], V[:, 1] - hj[i][1])
        onleg = (leg < tor) & (V[:, 0] * (i * 2 - 1) > 0) & ~isarm
        zone[onleg & (np.abs(V[:, 0] * (i * 2 - 1) / r - (.150 if driver else .130)) < .008) & (V[:, 1] > an[i][1] + .03)] = 2     # stripe down the outside
    zone[(np.abs(y - .118) < .013) & (tor < leg) & ~isarm] = 3                  # belt of the overall
    zone[(y > .480) & ~isarm & (x < .09)] = 3                                    # collar
    zone[bt < np.minimum(leg, tor) + .0005] = 4
    sole = np.zeros(len(V), bool)
    for i in range(2):
        d = toe[i] - heel[i]
        up = unit(A(0, -d[2], d[1]))
        sole |= ((V - heel[i] - A(0, .022, 0)) @ up < -.020 * r) & (np.abs(V[:, 0] - toe[i][0]) < .06)
    zone[sole & (zone == 4)] = 5
    cloth = lambda q: dict(col=q, mat=(.93, 0, CLOTH))
    s = Mesh()
    paint(s, skin, T, N, zone, {0: cloth(NAVY), 1: cloth(WHITE), 2: cloth(ACCENT), 3: cloth(INK), 4: dict(col=(.016, .016, .017), mat=(.60, 0, GRAIN)), 5: dict(col=(.05, .05, .05), mat=(.8, 0, RUBBER))})
    # gloves
    for hf, pos, back, w0, w1 in hands:
        V, T = nets(hf, (-.075, -.125, -.062), (.105, .090, .135), .0029)
        V, T = cut(V, T, [lambda p: p[:, 0] + p[:, 2] - .060, lambda p: np.abs(p[:, 1]) - .035, lambda p: p[:, 2] - .070, lambda p: p[:, 2] - .094] if driver else [lambda p: p[:, 0] - .031, lambda p: p[:, 1] + .045, lambda p: p[:, 1] + .088])
        N = grad(hf, V, .0009)
        q = V[T].mean(1)
        zone = np.zeros(len(T), int)
        if driver:
            zone[(q[:, 0] + q[:, 2] > .060) & (np.abs(q[:, 1]) < .035) & (q[:, 2] < .070)] = 1
            zone[(q[:, 2] > .094)] = 2
        else:
            zone[(q[:, 0] > .031) & (q[:, 1] > -.045)] = 1
            zone[q[:, 1] < -.088] = 2
        W = pos(V)
        paint(s, W, T, unit(pos(V + N * 1e-3) - W), zone, {0: dict(col=(.018, .018, .019), mat=(.85, 0, CLOTH)), 1: cloth(ACCENT), 2: cloth(WHITE)})
    if not driver:
        # note book: cover, rings, pages with lines of notes, pencil
        o = Mesh()
        o.box((0, 0, -.0045), (.112, .080, .0016), .0014, seg=2, col=(.020, .022, .030), mat=(.5, 0, GRAIN))
        for k, w in enumerate((.1085, .1080, .1075)):
            o.box((0, 0, -.0020 + k * .0014), (w, .0765, .0007), .0004, seg=1, col=(.62, .61, .57), mat=(.85, 0, PLAIN))
        rng = np.random.default_rng(7)
        for side in (-1, 1):
            for row in range(8):
                xx = side * .055 - .042
                for _ in range(4):
                    w = rng.uniform(.004, .010)
                    if xx + w > side * .055 + .044:
                        break
                    o.box((xx + w, .058 - row * .0165, .00165), (w, .0022 if row % 3 else .0032, .0002), .0001, seg=1, col=(.03, .035, .08) if row % 3 else (.35, .03, .02), mat=(.9, 0, PLAIN))
                    xx += 2 * w + .005
        for k in range(9):
            o.tube([(0 + .006 * math.cos(a), -.066 + k * .0165, .0035 + .006 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 13)], .0008, seg=5, col=(.5, .5, .5), mat=(.3, 1, METAL))
        s.put(o, lambda v, n: (v @ M.T + bk, n @ M.T))
    # belts over the chest, neck restraint, helmet with its lead
    def front(px, py):
        a, b = np.full(len(px), -.10), np.full(len(px), chest[2])
        zs = np.linspace(0, 1, 60)
        hit = np.full(len(px), np.nan)
        prev = None
        for t in zs:
            z = (hip[2] - .24) + t * .30
            v = f(np.stack([px, py, np.full(len(px), z)], -1))
            new = np.isnan(hit) & (v < 0)
            hit[new] = z
        b = np.where(np.isnan(hit), chest[2] - .1, hit)
        a = b - .006
        for _ in range(12):
            z = (a + b) / 2
            i = f(np.stack([px, py, z], -1)) < 0
            a, b = np.where(i, a, z), np.where(i, z, b)
        return b
    import interior
    buckle = float(front(A(0.), A(.165 * SY))[0]) - .010
    top = chest[1] + .118 * r
    for e in (-1, 1):
        py = np.linspace(.172 * SY, top - .020, 26)
        px = e * np.interp(py, [.172 * SY, .27 * SY, top], [.020, .056, .078]) * r
        p = np.stack([px, py, np.min([front(px + w, py) for w in (-.024, -.012, 0, .012, .024)], 0) - .004], -1)
        over = [p[-1] + A(0, .026, .026), p[-1] + A(0, .036, .075), c(e * .082, .528, .755)]
        p = np.vstack([p, dense(over, .02)])
        for _ in range(3):
            p[1:-1] = p[1:-1] * .4 + (p[:-2] + p[2:]) * .3
        g = np.gradient(p, axis=0)
        n = unit(np.cross(g, A(-1, 0, 0) * np.ones_like(g)))
        n = np.where((n @ A(0, .5, -1))[:, None] < 0, -n, n)
        interior.ribbon(s, p, n, .025, **interior.BELTS)
        s.box(p[15] + n[15] * .003, (.029, .010, .003), .002, seg=1, col=(.5, .5, .52), mat=(.3, 1, METAL))
        # lap
        an_ = np.linspace(.12, 1.25, 14)
        lap = np.stack([e * np.sin(an_) * .172 * r, .162 * SY - .045 * np.sin(an_) ** 2, np.where(an_ < .45, buckle + .004 + (an_ - .12) * .02, waist[2] - np.cos(an_) * .128 * r - .004)], -1)
        interior.ribbon(s, lap, np.stack([e * np.sin(an_), 0 * an_ + .25, -np.cos(an_)], -1), .024, **interior.BELTS)
    z = buckle - .006
    s.lathe([(-.026, .029), (-.024, .031), (-.004, .031), (.0, .001)], 'z', (0, .165 * SY, z), 36, split=40, flip=True, col=(.5, .5, .52), mat=(.28, 1, METAL))
    # neck restraint: carbon collar behind the neck, two legs under the belts
    t = np.linspace(-1.9, 1.9, 40)
    col = np.stack([np.sin(t) * .098 * r, neck[1] - .030 + .050 * np.cos(t / 1.9 * 1.4) - .012, neck[2] + .004 + np.cos(t) * .085 * r], -1)
    rad = unit(np.stack([np.sin(t), 0 * t, np.cos(t)], -1))
    hgt = .012 + .030 * np.cos(t / 1.9 * math.pi / 2)
    s.loft([np.stack([q + rd * a + A(0, b * h_, 0) for a, b in ((-.004, -1), (.004, -1), (.0055, 0), (.004, 1), (-.004, 1), (-.0055, 0))]) for q, rd, h_ in zip(col, rad, hgt)], col=(.020, .020, .022), mat=(.22, 0, CARBON))
    for e in (-1, 1):
        s.tube(dense([H + A(e * .122, -.052, .062) * r, col[20 + e * 9] + A(0, .018, 0)], .01), .0032, seg=8, col=INK, mat=(.8, 0, CLOTH))
    lead = dense([H + A(-.105, -.100, -.030) * r, H + A(-.120, -.165, -.050) * r, chest + A(-.120 * r, .050, -.120), chest + A(-.135 * r, -.080, -.115)], .01)
    kk = np.arange(len(lead))
    s.tube(lead + np.stack([np.cos(kk * 1.9), 0 * kk, np.sin(kk * 1.9)], -1) * .0035, .0022, seg=6, col=INK, mat=(.6, 0, PLAIN))
    helmet(s, H, *((WHITE, ACCENT, NAVY) if driver else ((.055, .058, .064), ACCENT, WHITE)))
    m.put(s, to_model(x0))


def build(m):
    body(m, -.36, True), body(m, .36, False)
