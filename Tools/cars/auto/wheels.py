# Wheel with a real tread, brake disc and caliper. Outer face towards +x, radius .3252, as before.
from lib import *

TY = dict(col=(.020, .020, .021), mat=(.86, 0, RUBBER))


def text_mesh(s, size, depth, step=.0009, bold=0):
    """Letters as flat outlines from Blender's own font: points and triangles, and the outlines."""
    c = bpy.data.curves.new('t', 'FONT')
    c.body, c.size, c.align_x, c.align_y, c.resolution_u = s, size, 'CENTER', 'CENTER', 3
    c.offset, c.space_character = bold * size, 1 + bold * 2.4
    o = bpy.data.objects.new('t', c)
    bpy.context.scene.collection.objects.link(o)
    me = o.to_mesh()
    me.calc_loop_triangles()
    v = np.array([q.co[:] for q in me.vertices])
    t = np.array([q.vertices[:] for q in me.loop_triangles])
    bpy.data.objects.remove(o)
    return v[:, :2], t


def tyre(w, R=.3252, W=.105, rim=.206):
    # sidewall and shoulder
    side = [(.080, rim + .001), (.088, rim + .004), (.0925, rim + .012), (.0965, rim + .024), (.0985, rim + .026), (.0985, rim + .031), (.0975, rim + .033), (.1035, rim + .050), (.1065, rim + .066), (.1070, rim + .078), (.1062, rim + .079), (.1062, rim + .0815), (.1068, rim + .083), (.1055, R - .026), (.1025, R - .015), (.0985, R - .0085)]
    for s in (1, -1):
        w.lathe([(s * a, b) for a, b in side], seg=120, split=50, flip=s > 0, **TY)
    # tread: blocks from a pattern of grooves; 60 repeats round the wheel
    N, K = 60, 14
    nu = N * K
    xs = np.linspace(-.0985, .0985, 75)
    th = np.arange(nu) / nu * 2 * math.pi
    X, TH = np.meshgrid(xs, th)
    crown = R - .0085 * np.abs(X / .0985) ** 3.2
    ph = TH / (2 * math.pi) * N
    sg = np.sign(X)
    ax = np.abs(X)
    # two rings of centre blocks and one of shoulder blocks, cut on the slant
    g = np.ones_like(X)
    soft = lambda d, half: ease(half, half + .10, d)
    lines = [(.000, .0052), (.044, .0050)]
    for c, h in lines:
        d = np.abs(ax - c)
        g = np.minimum(g, ease(h, h + .0022, d))
    centre = ax < .044
    slant = np.where(centre, ph + ax * 9 * sg + (sg > 0) * .5, ph + .30 + ax * 4 + (sg > 0) * .5)
    frac = np.abs((slant % 1) - .5) * 2
    g = np.minimum(g, 1 - ease(.74, .84, frac))
    sipe = np.abs(((slant * 1 + .5) % 1) - .5)
    g = np.minimum(g, 1 - .35 * (1 - ease(.02, .07, sipe)) * (ax < .09))
    r = crown - .0085 * (1 - g)
    P = np.stack([X, r * np.sin(TH), r * np.cos(TH)], -1)
    w.grid(P, closed_v=True, out=lambda q: q * A(0, 1, 1), col=np.repeat((.020 * (.35 + .65 * g))[..., None], 3, -1), mat=(.88, 0, TYRE))


def rim_multi(w, col, rim=.206, spokes=10):
    """Forged-looking rim: twin spokes with a chamfer, stepped lip, five nuts, centre cap, valve."""
    M = dict(col=col, mat=(.27, 1, METAL))
    lip = [(.0985, rim + .0065), (.1025, rim + .0055), (.1035, rim + .002), (.1025, rim - .002), (.0985, rim - .004), (.088, rim - .0055), (.080, rim - .009), (.070, rim - .016), (.040, rim - .019), (-.050, rim - .020), (-.082, rim - .012), (-.092, rim - .002), (-.098, rim + .0065)]
    w.lathe(lip, seg=120, split=28, flip=False, **M)
    w.lathe([(.082, rim + .002), (.0985, rim + .0065)], seg=120, flip=False, **M)
    hubx = .052
    for k in range(spokes):
        a = (k // 2) * 2 * math.pi / (spokes // 2) + (1 if k % 2 else -1) * .175
        secs = []
        for t in np.linspace(0, 1, 26):
            r = .040 + t * (rim - .0045 - .040)
            half = .0135 - .0042 * math.sin(t * math.pi) ** .8 + .010 * ease(.80, 1, t) + .006 * ease(.25, 0, t)
            x = hubx + .036 * ease(0, .95, t) - .010 * math.sin(t * math.pi)
            th = .022 - .007 * t
            ch = .0032
            # section: a face with chamfers, sides leaning in, hollow back
            sec = [(x, -half + ch), (x, half - ch), (x - ch, half), (x - th, half * .72), (x - th, -half * .72), (x - ch, -half)]
            s = resample(np.array(corners(sec, [.0008, .0008, .0008, .003, .003, .0008], .0006)), .0022)
            s = resample(np.array(corners(sec, [.0009, .0009, .0009, .003, .003, .0009], .0006)), 1e9) if False else s
            q = np.linspace(0, 1, 40, endpoint=False)
            d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.vstack([s, s[:1]]), axis=0), axis=1))])
            S2 = np.stack([np.interp(q * d[-1], d, np.append(s[:, i], s[0, i])) for i in (0, 1)], -1)
            aa = a * (1 - .30 * (1 - t) * 0) + (0 if k % 2 else 0)
            lean = (1 if k % 2 else -1) * -.060 * (1 - t)
            ca, sa = math.cos(aa + lean), math.sin(aa + lean)
            secs.append(np.stack([S2[:, 0], r * ca - S2[:, 1] * sa, r * sa + S2[:, 1] * ca], -1))
        w.loft(secs, caps=False, **M)
    # hub
    w.lathe([(hubx - .024, .066), (hubx - .006, .064), (hubx + .001, .060), (hubx + .0015, .056), (hubx - .002, .052), (hubx - .003, .034), (hubx + .004, .0325), (hubx + .006, .030)], seg=80, split=35, flip=False, **M)
    w.lathe([(hubx + .006, .030), (hubx + .009, .028), (hubx + .0105, .020), (hubx + .011, .001)], seg=48, split=40, flip=False, col=(.012, .012, .013), mat=(.25, 0, PLAIN))
    w.lathe([(hubx + .0113, .016), (hubx + .0115, .013)], seg=40, col=(.6, .6, .62), mat=(.2, 1, METAL))
    for k in range(5):
        a = (k + .5) * 2 * math.pi / 5
        c = (0, .0435 * math.sin(a), .0435 * math.cos(a))
        w.lathe([(hubx - .010, .0125), (hubx - .0025, .0120), (hubx - .0030, .0098)], at=c, seg=20, col=(.01, .01, .01), mat=(.5, 0, PLAIN))
        w.lathe([(hubx - .006, .0092), (hubx + .008, .0092), (hubx + .0105, .0072), (hubx + .011, .001)], at=c, seg=6, split=20, col=(.42, .43, .45), mat=(.25, 1, METAL))
    v = .185
    w.tube([(.086, v, .012), (.106, v - .006, .012)], .0032, seg=10, col=(.02, .02, .02), mat=(.6, 0, RUBBER))
    for z in range(4):  # balance weights
        w.box((.055, -(rim - .0215) * math.cos(z * .04), (rim - .0215) * math.sin(z * .04 + .3)), (.006, .0016, .0034), .001, seg=1, col=(.35, .35, .36), mat=(.4, 1, METAL))


def disc(w):
    D = dict(col=(.40, .39, .38), mat=(.30, 1, DISC))
    w.lathe([(-.028, .075), (-.028, .146), (-.0265, .148), (-.020, .148), (-.0195, .146), (-.0195, .143), (-.0135, .143), (-.0135, .146), (-.0130, .148), (-.0065, .148), (-.005, .146), (-.005, .075), (-.005, .070), (.018, .066), (.022, .062), (.022, .03)], seg=90, split=30, **D)
    for k in range(36):  # vent vanes
        a = k / 36 * 2 * math.pi
        C, S = math.cos(a), math.sin(a)
        w.box((0, 0, 0), (.004, .012, .0016), .0005, seg=1, move=lambda q: np.stack([q[:, 0] - .0165, (q[:, 1] + .134) * C - q[:, 2] * S, (q[:, 1] + .134) * S + q[:, 2] * C], -1), col=(.2, .2, .2), mat=(.6, .6, PLAIN))
    for k in range(40):  # drilled holes, in pairs
        a = k / 40 * 2 * math.pi
        r = .092 + .018 * (k % 3) + .004
        t = np.arange(12) / 12 * 2 * math.pi
        c = A(-.0048, r * math.sin(a), r * math.cos(a))
        w.add(np.vstack([c + np.stack([0 * t, .0032 * np.cos(t), .0032 * np.sin(t)], -1), c]), np.repeat([[1., 0, 0]], 13, 0), [[i, (i + 1) % 12, 12] for i in range(12)], col=(.01, .01, .01), mat=(.9, 0, PLAIN))


def caliper(m, col=(.45, .012, .010), strut=True):
    """Four-piston caliper behind the axle, with bridge, bolts and hose."""
    K = dict(col=col, mat=(.30, 0, SECONDARY))
    a0 = math.pi
    secs = []
    prof = corners([(-.052, -.020), (.022, -.020), (.030, -.010), (.030, .016), (.020, .026), (-.052, .026)], .006, .002)
    for t in np.linspace(-.42, .42, 24):
        e = 1 - .28 * abs(t / .42) ** 6
        r = .128 + prof[:, 1] * e
        a = a0 + t
        x = (prof[:, 0] + .011) * (1 - .10 * abs(t / .42) ** 6) - .011
        secs.append(np.stack([x, r * np.sin(a), r * np.cos(a)], -1))
    m.loft(secs, **K)
    for t in (-.24, .24):
        a = a0 + t
        m.lathe([(.027, .0165), (.0325, .0160), (.0335, .0140), (.0335, .001)], at=(0, .128 * math.sin(a), .128 * math.cos(a)), seg=28, split=30, **K)
    for t in (-.36, 0, .36):
        a = a0 + t
        m.lathe([(.029, .0052), (.0335, .0052), (.0340, .001)], at=(0, .134 * math.sin(a), .134 * math.cos(a)), seg=6, split=20, col=(.5, .5, .52), mat=(.3, 1, METAL))
    m.box((-.016, 0, -.158), (.010, .030, .004), .002, col=(.02, .02, .02), mat=(.6, 0, PLAIN))
    m.tube([(-.05, .01, -.140), (-.08, .05, -.14), (-.10, .12, -.09), (-.11, .20, -.05)], .0055, seg=8, bend=.03, col=(.02, .02, .02), mat=(.6, 0, RUBBER))
    if not strut:
        return
    # upright and lower arm, seen past the spokes
    m.box((-.055, 0, 0), (.022, .085, .045), .02, col=(.05, .05, .05), mat=(.6, .5, METAL))
    m.tube([(-.07, -.07, 0), (-.30, -.06, .05)], .017, seg=12, col=(.03, .03, .03), mat=(.6, .3, PLAIN))
    m.tube([(-.07, .06, 0), (-.13, .30, 0)], .026, seg=16, col=(.03, .03, .03), mat=(.5, .3, PLAIN))
    s = np.linspace(0, 6.5 * 2 * math.pi, 150)
    m.tube(np.stack([-.075 - .055 * s / s[-1] + .040 * np.cos(s) * .9, .09 + .19 * s / s[-1], .046 * np.sin(s)], -1), .0062, seg=8, col=(.55, .10, .02), mat=(.35, 0, PLAIN))


SECONDARY = PLAIN


def build(P):
    tyre(P['Wheel'])
    from styles import S
    rim_multi(P['Wheel'], S.rim[0], spokes=S.rim[1])
    disc(P['Wheel'])
    caliper(P['Caliper'])


if __name__ == '__main__':
    import preview
    P = {'Wheel': Mesh(), 'Caliper': Mesh()}
    build(P)
    print({k: sum(len(t) for t in v.t) for k, v in P.items()})
    preview.show(P, 'wheel', ('wheel', 'front34'))
