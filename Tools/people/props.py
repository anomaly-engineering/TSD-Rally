# Things people bring. Each function adds to a Person; what is held follows the hand that holds it.
from head import *

INK = (.013, .013, .014)
STEEL = (.35, .35, .36)


def placed(P, s, o, R, w):
    """Adds a mesh made round 0 at place o with axes R (columns)."""
    v, n, c, m, e, t = s.data()
    P.m.add(v @ R.T + o, n @ R.T, t, col=c[:, :3], mat=m)
    P.weigh(w)


def axes(y, z):
    """Right-handed axes with y along the first direction and z as near as can be to the second."""
    y = unit(np.asarray(y, float))
    z = np.asarray(z, float)
    z = unit(z - y * (y @ z))
    return np.stack([np.cross(y, z), y, z], 1)


def band(m, p, n, wide, thick, **k):
    """A flat strap along points p, lying with its face along n."""
    p, n = np.asarray(p, float), unit(np.asarray(n, float))
    t = unit(np.gradient(p, axis=0))
    b = unit(np.cross(t, n))
    n = np.cross(b, t)
    w, h = wide / 2, thick
    prof = [(-w, .15 * h), (-w * .92, h * .85), (-w * .6, h), (w * .6, h), (w * .92, h * .85), (w, .15 * h), (w * .9, -.1 * h), (-w * .9, -.1 * h)]
    m.loft(np.stack([p + b * a + n * c for a, c in prof], 1), **k)


def phone(P):
    """Held sideways between both hands, screen to the face."""
    a, b = P.grips
    mid, R = (a + b) / 2 + A(0, .018, 0), P.B.Rc
    s = Mesh()
    s.box((0, 0, 0), (.078, .037, .0045), .004, seg=2, col=(.018, .018, .020), mat=(.35, STILL, 0))
    s.box((0, 0, .0044), (.072, .033, .0006), .0004, seg=1, col=(.16, .20, .22), mat=(.12, STILL, 0))
    s.box((-.058, .018, -.0052), (.012, .012, .0012), .001, seg=1, col=INK, mat=(.2, STILL, 0))
    placed(P, s, mid, R, (1, 0, .5, .5))


def camera(P, long=.15):
    """At the right eye, long lens on the left hand."""
    R = P.headR
    eye = P.headpt((.0318, .002, -.098))[0]
    o = eye + R @ A(-.012, -.036, -.040)
    s = Mesh()
    s.box((0, 0, 0), (.066, .043, .026), .009, seg=3, col=INK, mat=(.7, STILL, 0))
    s.box((0, .048, -.004), (.024, .015, .024), .008, seg=2, col=INK, mat=(.7, STILL, 0))
    s.box((.056, -.004, -.020), (.014, .036, .024), .010, seg=2, col=(.018, .018, .018), mat=(.85, STILL, 0))
    s.lathe([(-.026, .030), (-.050, .033), (-.052, .036), (-.085, .036), (-.087, .034), (-.026 - long * .75, .036), (-.028 - long * .75, .040), (-.026 - long, .041), (-.027 - long, .036), (-.015 - long, .034), (-.013 - long, .0005)], 'z', (-.008, 0, 0), 40, split=25, flip=True, col=INK, mat=(.45, STILL, 0))
    s.lathe([(-.0275 - long, .0425), (-.068 - long, .047), (-.068 - long, .044), (-.030 - long, .039)], 'z', (-.008, 0, 0), 40, split=25, flip=True, col=INK, mat=(.6, STILL, 0))
    placed(P, s, o, R, (1, 1, 0, 0))
    return o, R


def umbrella(P, hand_, open_, colour):
    i = hand_
    o = P.grips[i] if P.grips[i] is not None else P.B.hands[i]
    s = Mesh()
    if open_:
        R = axes(unit(A(.05, 1, -.10)), (0, 0, 1))
        top = .76
        s.tube([(0, -.10, 0), (0, top, 0)], .0062, seg=10, col=STEEL, mat=(.4, STILL, 0))
        s.tube([(0, -.13, 0), (0, -.02, 0)], .0125, seg=12, col=INK, mat=(.6, STILL, 0))
        s.tube([(0, top, 0), (0, top + .035, 0)], .0045, seg=8, col=INK, mat=(.4, STILL, 0))
        # eight panels, tight along the ribs and a little hollow between them
        a, r = np.linspace(0, 2 * math.pi, 129)[:-1], np.linspace(0, 1, 18)
        rib = np.abs(np.sin(a * 4))
        q = r[:, None] * .54 * (1 - .055 * rib[None])
        y = top - .22 * (r[:, None] ** 2.1) + .000 * rib - .030 * r[:, None] ** 2 * rib[None] * (r[:, None] < .99) - .012 * rib[None] * r[:, None] ** 6
        G = np.stack([q * np.sin(a), y, q * np.cos(a)], -1)
        for f, g in ((1, .9), (-1, .6)):
            s.grid(G + A(0, .0012 * f, 0), closed_u=True, out=A(0, f, 0), col=np.array(colour) * g, mat=(.6, STILL, 0))
        for k in range(8):
            b = k * math.pi / 4
            e = A(math.sin(b), 0, math.cos(b))
            rr = np.linspace(0, 1, 12)
            s.tube(np.stack([e[0] * rr * .54, top - .22 * rr ** 2.1 - .004, e[2] * rr * .54], -1), .0016, seg=5, col=STEEL, mat=(.4, STILL, 0))
            s.tube([(0, top - .26, 0), e * .54 * .48 + A(0, top - .22 * .48 ** 2.1 - .004, 0)], .0014, seg=5, col=STEEL, mat=(.4, STILL, 0))
        placed(P, s, o, R, tuple(1 if j == 0 or j == 2 + i else 0 for j in range(4)))
        return
    # closed: crook in the hand, tip on the ground
    foot = A(o[0] + .06 * (i * 2 - 1), .0, o[2] - .10)
    d = unit(foot - o)
    R = axes(-d, (0, 0, 1))
    L = np.linalg.norm(foot - o)
    t = np.linspace(0, math.pi * 1.05, 14)
    s.tube(np.concatenate([[(0, -.05, 0)], np.stack([0 * t, .0 + .042 * np.sin(t), -.042 + .042 * np.cos(t)], -1)[:, [0, 1, 2]]]), .0105, seg=12, col=(.09, .045, .02), mat=(.4, STILL, 0))
    s.tube([(0, -.05, 0), (0, -L, 0)], .005, seg=8, col=STEEL, mat=(.4, STILL, 0))
    a, r = np.linspace(0, 2 * math.pi, 65)[:-1], np.linspace(0, 1, 30)
    w = .034 * np.interp(r, [0, .06, .5, .93, 1], [.35, 1.0, .85, .50, .25])[:, None] * (1 + .20 * np.sin(a * 8 + r[:, None] * 5))
    G = np.stack([w * np.sin(a), -.12 - (L - .20) * r[:, None] + 0 * a, w * np.cos(a)], -1)
    s.grid(G, closed_u=True, out=np.stack([np.sin(a) + 0 * w, 0 * w * a, np.cos(a) + 0 * w], -1).reshape(-1, 3), col=np.array(colour) * .8, mat=(.6, STILL, 0))
    placed(P, s, o, R, (0, 0, 0, 0))


def rucksack(P, colour, dark=(.016, .016, .018), big=1.0):
    B, s = P.B, P.s
    R, o = B.Rc, B.on(.335 * s) + B.Rc @ A(0, 0, .215 * s)
    h, w = .245 * big * s, .145 * s

    def f(p):
        q = p.copy()
        q[:, 0] = np.abs(q[:, 0])
        bow = .020 * (1 - (q[:, 1] / h) ** 2) * (q[:, 2] > 0)
        def box(c, hs, r):
            d = np.abs(q - np.array(c)) - (np.array(hs) - r)
            return np.linalg.norm(np.maximum(d, 0), axis=1) + np.minimum(d.max(1), 0) - r
        d = box((0, -.02, 0), (w, h * .92, .078), .050) - bow
        d = smin(d, box((0, h * .82, -.005), (w * 1.02, .048, .085), .035), .010)            # lid
        d = smin(d, box((0, -h * .32, .088), (w * .74, h * .42, .030), .025), .008)          # front pocket
        d = smin(d, box((w, -h * .50, .0), (.026, h * .34, .045), .022), .008)               # side pocket
        d = d + .0030 * np.exp(-((q[:, 1] - h * .60) / .004) ** 2)
        return d - .0032 * patchy(p, .06, P.seed) - .0016 * patchy(p, .022, P.seed + 1)
    V, T = nets(f, A(-.21, -.31, -.12), A(.21, .33, .17), .0065)
    N = grad(f, V, .002)
    c = np.repeat(np.array(colour)[None], len(V), 0)
    c = np.where(((V[:, 1] < -h * .80) | (np.abs(V[:, 1] - h * .60) < .005))[:, None], np.array(dark), c)
    P.m.add(V @ R.T + o, N @ R.T, T, col=c, mat=(.82, STILL, 0))
    P.weigh((1, 0, 0, 0))
    for e in (-1, 1):
        g = [(.060, .500, .150), (.072, .545, .075), (.083, .545, .010), (.096, .500, -.060), (.104, .430, -.110), (.108, .350, -.130), (.118, .270, -.130), (.140, .200, -.105), (.170, .150, -.030), (.165, .130, .060), (.135, .120, .150)]
        p = dense([B.on(t * s) + R @ (A(e * x, 0, z) * s) for x, t, z in g], .012)
        n = grad(lambda q: B.torso(q), p, .004)
        k = slice(len(p) // 6, -len(p) // 9)
        q = np.array([P.lay(a[None], .001, dirs=b)[0] for a, b in zip(p[k], n[k])])
        p[k] = q
        for _ in range(6):
            p[1:-1] = p[1:-1] * .4 + (p[:-2] + p[2:]) * .3
        cut_ = int(len(p) * .62)
        s2 = Mesh()
        band(s2, p[:cut_], n[:cut_], .058 * s, .011, col=dark, mat=(.85, STILL, 0))
        band(s2, p[cut_ - 2:], n[cut_ - 2:], .024 * s, .003, col=dark, mat=(.8, STILL, 0))
        v, nn, c, m, _, t = s2.data()
        P.m.add(v, nn, t, col=c[:, :3], mat=m)
        P.weigh((1, 0, 0, 0))


def chair(P, colour, seat=.43):
    """Folding camp chair: crossed tubes and a hammock of cloth. Stands under and behind the hips."""
    x, z = P.B.on(0)[0], P.B.on(0)[2]
    s = Mesh()
    tube = dict(col=(.030, .031, .033), mat=(.4, STILL, 0))
    fx, bx, fz, bz = .29, .27, z - .30, z + .24
    arm = seat + .20
    for e in (-1, 1):
        s.tube([(x + e * fx, .01, fz), (x + e * fx, arm, fz + .02)], .0095, seg=10, **tube)
        s.tube([(x + e * bx, .01, bz), (x + e * (bx + .01), seat + .50, bz + .13)], .0095, seg=10, **tube)
        s.tube([(x - e * fx, .03, fz), (x + e * bx, seat + .02, bz)], .008, seg=8, **tube)
        s.tube([(x - e * fx, .03, fz + .014), (x + e * fx, seat - .01, fz + .014)], .008, seg=8, **tube)
        s.tube([(x - e * bx, .03, bz), (x + e * bx, seat - .01, bz + .01)], .008, seg=8, **tube)
        for q in ((fx, fz), (bx, bz)):
            s.lathe([(0, .022), (.012, .022), (.020, .012)], 'y', (x + e * q[0], 0, q[1]), 14, split=30, flip=True, col=INK, mat=(.8, STILL, 0))
        u, v = np.meshgrid(np.linspace(-1, 1, 8), np.linspace(0, 1, 14))     # arm rests
        s.grid(np.stack([x + e * (fx - .005 + .035 * u), arm + .012 - .02 * np.sin(v * math.pi) - .012 * u * u, fz + .0 + (bz - fz + .10) * v], -1), out=A(0, 1, 0), col=np.array(colour) * .9, mat=(.9, STILL, 0))
    # seat and back in one hanging sheet; the body presses it down
    pts = np.array([(fz - .01, seat), (fz + .12, seat - .035), (z + .02, seat - .060), (bz - .02, seat - .035), (bz + .035, seat + .06), (bz + .085, seat + .25), (bz + .125, seat + .49)])
    q = dense(pts, .02)
    v = np.linspace(-1, 1, 25)
    G = np.stack([np.stack([x + v * (.265 + .0 * a), b + .055 * v ** 2 * (1 if a < bz else .15) + .004 * np.sin(v * 9 + a * 30), a - .045 * v ** 2 * (1 if a >= bz else 0)], -1) for a, b in q])
    for o_, k in ((.002, 1), (-.002, .6)):
        s.grid(G + A(0, o_, -o_), out=A(0, 1 if o_ > 0 else -1, -.6 if o_ > 0 else .6), col=np.array(colour) * k, mat=(.92, STILL, 0))
    P.m.put(s)
    P.weigh((0, 0, 0, 0))


def coolbox(P, at, yaw=.3, colour=(.035, .10, .21)):
    s = Mesh()
    s.box((0, .150, 0), (.200, .135, .130), .025, seg=4, col=colour, mat=(.45, STILL, 0))
    s.box((0, .305, 0), (.210, .025, .140), .018, seg=3, col=(.55, .55, .53), mat=(.5, STILL, 0))
    s.box((0, .010, 0), (.190, .012, .120), .008, seg=2, col=(.03, .03, .03), mat=(.7, STILL, 0))
    s.tube([(-.215, .20, 0), (-.218, .335, 0), (-.20, .350, 0), (.20, .350, 0), (.218, .335, 0), (.215, .20, 0)], .0085, bend=.03, seg=10, col=(.5, .5, .49), mat=(.5, STILL, 0))
    placed(P, s, np.asarray(at, float), rot(yaw), (0, 0, 0, 0))


def mug(P):
    o = (P.grips[0] + P.grips[1]) / 2 + A(0, .012, -.004)
    s = Mesh()
    s.lathe([(-.045, .001), (-.045, .033), (-.040, .036), (.045, .038), (.048, .036), (.044, .034), (.030, .033), (.029, .001)], 'y', (0, 0, 0), 32, split=40, flip=True, col=(.16, .035, .025), mat=(.35, STILL, 0))
    s.lathe([(.0305, .033), (.0306, .0005)], 'y', (0, 0, 0), 24, flip=True, col=(.02, .010, .005), mat=(.1, STILL, 0))
    placed(P, s, o, np.eye(3), (.4, 0, .5, .5))


def scarf(P, colour):
    B, s = P.B, P.s
    o, R = B.on(.535 * s), B.Rc

    def f(p):
        a = np.arctan2(p[:, 0], -p[:, 2])
        d = 9.
        for k, (h, r, t) in enumerate(((-.004, .082, .021), (.020, .078, .019))):
            q = np.stack([np.hypot(p[:, 0], (p[:, 2] + .004) * .95) - r - .006 * np.cos(a), (p[:, 1] - h - .010 * np.sin(a + k * 2) + .024 * np.exp(-(a / .8) ** 2)) * .8], -1)
            d = smin(d, np.linalg.norm(q, axis=1) - t, .006)
        return d - .0030 * np.sin(p[:, 1] * 260 + 3 * np.sin(a * 2 + 1) + 1.4 * np.sin(a * 5)) - .0015 * patchy(p, .03, P.seed)
    V, T = nets(f, A(-.13, -.07, -.14), A(.13, .08, .13), .0045)
    P.m.add(V @ R.T + o, grad(f, V, .002) @ R.T, T, col=colour, mat=(.96, STILL, 0))
    P.weigh((1, .3, 0, 0))


def held(P, i):
    return tuple(1 if j == 0 or j == 2 + i else 0 for j in range(4))


def cup(P, i):
    """Paper cup with a lid, tipped towards the mouth."""
    s = Mesh()
    s.lathe([(-.055, .001), (-.055, .028), (.048, .038), (.049, .040), (.055, .040), (.058, .036), (.058, .001)], 'y', (0, 0, 0), 32, split=40, flip=True, col=(.50, .47, .42), mat=(.55, STILL, 0))
    s.lathe([(-.030, .0320), (-.030, .0335), (.022, .0385), (.022, .0370)], 'y', (0, 0, 0), 32, split=40, flip=True, col=(.16, .075, .035), mat=(.85, STILL, 0))
    R = P.B.Rc @ axes(A(0, .86, .50), (0, 0, 1))
    placed(P, s, P.grips[i] + R @ A(0, .012, 0), R, held(P, i))


def flag(P, i, size=(.46, .30)):
    """Small flag on a stick, waved about: a check of amber and dark green, nobody's in particular."""
    s, (w, h), top = Mesh(), size, .62
    s.tube([(0, -.14, 0), (0, top, 0)], .0055, seg=10, col=(.30, .20, .11), mat=(.6, STILL, 0))
    u, v = np.meshgrid(np.linspace(0, 1, 40), np.linspace(0, 1, 28))
    G = np.stack([.005 + w * u - .03 * u * u, top - .01 - h * v - .05 * u ** 1.6, .035 * np.sin(u * 7.5 + v * 1.3) * u ** .7], -1)
    c = np.where((((u * 4).astype(int) + (v * 2.99).astype(int)) % 2 == 0)[..., None], A(.60, .27, .012), A(.014, .050, .060))
    for e in (1, -1):
        s.grid(G + A(0, 0, .0008 * e), out=A(0, 0, e), col=c.reshape(-1, 3), mat=(.75, STILL, 0))
    placed(P, s, P.grips[i], P.B.Rc @ axes(A(.10, 1, -.22), (.2, 0, 1)), held(P, i))


def binoculars(P):
    R = P.headR
    eye = P.headpt((0, .002, -.098))[0]
    s = Mesh()
    for e in (-1, 1):
        s.lathe([(-.012, .0005), (-.012, .016), (-.040, .017), (-.046, .015), (-.060, .019), (-.095, .024), (-.135, .025), (-.137, .022), (-.128, .020), (-.126, .0005)], 'z', (e * .0325, 0, 0), 28, split=30, flip=True, col=INK, mat=(.6, STILL, 0))
    s.box((0, .004, -.072), (.020, .010, .022), .005, seg=2, col=INK, mat=(.6, STILL, 0))
    s.lathe([(-.050, .0005), (-.050, .009), (-.066, .009), (-.066, .0005)], 'z', (0, .012, 0), 20, split=30, flip=True, col=(.03, .03, .032), mat=(.5, STILL, 0))
    placed(P, s, eye, R, (1, 1, 0, 0))
