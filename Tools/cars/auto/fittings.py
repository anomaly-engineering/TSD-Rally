# What is bolted on outside: mirrors, handles, wipers, plates, roof lip, exhaust, and the rally equipment.
from hatch import *
from wheels import text_mesh

VINYL = dict(col=(.72, .72, .70), mat=(.45, 0, PLAIN))


def mirrors(trim):
    m = Mesh()
    c = A(.905, .505, -.455)
    t, s = np.meshgrid(np.linspace(0, 2 * math.pi, 48, endpoint=False), np.linspace(0, 1, 22))
    f = lambda v, p: np.sign(v) * np.abs(v) ** (p * .6)
    k = np.sqrt(1 - (1 - s) ** 2.4)
    w, h = .098 * k * (1 + .06 * s), .062 * k
    X = c[0] + w * f(np.cos(t), .62) - .012 * f(np.sin(t), 1) * k
    Y = c[1] + h * f(np.sin(t), .62) + .010 * f(np.cos(t), 1) * k
    Z = c[2] - .055 + .085 * s + .10 * (X - c[0]) * .5
    P = np.stack([X, Y, Z], -1)
    m.grid(P, closed_u=True, out=lambda q: q - c - A(0, 0, .03), col=(.5, .5, .5), mat=(.34, 0, 10))
    e = P[-1]
    mid = e.mean(0)
    r1 = mid + (e - mid) * .94 + A(0, 0, .002)
    r2 = mid + (e - mid) * .92 - A(0, 0, .012)
    m.grid(np.stack([e, r1, r2]), closed_u=True, out=np.concatenate([np.repeat([[0, 0, 1.]], 48, 0), np.repeat([[0, 0, 1.]], 48, 0), mid - r2]), **BLACK)
    g = mid + (e - mid) * .915 - A(0, 0, .008)
    m.add(np.vstack([g, mid - A(0, 0, .0095)]), np.vstack([unit((g - mid) * .8 + A(0, 0, 1)), [[0, 0, 1.]]]), [[i, (i + 1) % 48, 48] for i in range(48)], col=(.75, .77, .80), mat=(.02, 1, PLAIN))
    # foot on the corner of the door
    q, _ = SIDE.hit(shell, np.array([(-.40, .470)]))
    b = q[0]
    secs = []
    for u in np.linspace(0, 1, 10):
        cc = b * (1 - u) + (c + A(-.060, -.020, -.010)) * u + A(0, -.010 * math.sin(u * math.pi), 0)
        a = np.arange(24) / 24 * 2 * math.pi
        secs.append(cc + np.stack([0 * a, (.024 - .008 * math.sin(u * math.pi)) * np.sin(a), (.050 - .018 * u) * np.cos(a)], -1))
    m.loft(secs, **{**PLASTIC, 'mat': (.5, 0, GRAIN)})
    trim.put(m, mirror=True)


def handles(trim):
    for z0 in (.605, S.five[0] - .120) if S.five else (.605,):
        handle(trim, z0)


def handle(trim, z0):
    m = Mesh()
    at = lambda z, y, off=0.0: SIDE.hit(shell, np.array([(z, y)]), off)[0][0]
    y0 = .262
    # cup pressed into the door, with the pull across it
    cup = on(SIDE, corners([(z0 - .080, y0 - .024), (z0 + .080, y0 - .024), (z0 + .080, y0 + .024), (z0 - .080, y0 + .024)], .022, .002), False)
    strip(m, shell, SIDE, cup, .005, height=.0016, **BLACK)
    panel(m, shell, SIDE, inset(shell, SIDE, cup, .001), off=.0006, gap=0, roll=.0005, depth=.001, under=0, spacing=.02, **GLOSSY)
    zs = np.linspace(-.072, .072, 22)
    sec = resample(corners([(0, -.012), (.013, -.012), (.013, .012), (0, .012)], [.002, .006, .006, .002], .001), .003)
    rows = []
    for z in zs:
        b = at(z0 + z, y0) + A(.006 + .008 * math.cos(z / .072 * math.pi / 2) ** .5 * 1.0, 0, 0)
        rows.append(np.stack([b[0] + sec[:, 0], b[1] + sec[:, 1], np.full(len(sec), b[2])], -1))
    m.loft(rows, col=(.5, .5, .5), mat=(.34, 0, 10))
    q = at(z0 + .098, y0)
    m.lathe([(0, .0105), (.002, .0100), (.0025, .007), (.0015, .006), (.0015, .001)], at=q, seg=28, split=40, **CHROME)
    trim.put(m, mirror=True)


def wipers(trim):
    def arm(o, pivot, tip, F, chart, blade, off=.010):
        n = grad(F, np.array([pivot]))[0]
        o.lathe([(-.004, .013), (.010, .012), (.013, .009), (.014, .001)], 'y', pivot, 24, split=40, **BLACK)
        mid = (np.array(tip) + np.array(blade[0]) + np.array(blade[1])) / 3
        a = np.linspace(0, 1, 14)[:, None]
        path = np.array(pivot) * (1 - a) + np.array(tip) * a + n * .016 * np.sin(a * math.pi) + n * .010
        o.tube(path, np.linspace(.0062, .0038, 14), seg=8, **BLACK)
        s, _ = chart.hit(F, chart.to(np.linspace(blade[0], blade[1], 30)))
        g = grad(F, s)
        o.tube(s + g * .0065, .0036, seg=8, **BLACK)
        o.tube(s + g * .002, .0018, seg=6, **SEAL)
    for px, bx0, bx1 in ((-.50, -.44, .06), (.03, .10, .57)):
        P0 = TOP.hit(shell, np.array([(px, float(zcowl(px)) + .035)]))[0][0]
        y0, y1 = .468, .492
        b0, b1 = FRONT.hit(shell, np.array([(bx0, y0), (bx1, y1)]))[0]
        tip = FRONT.hit(shell, np.array([((bx0 + bx1) / 2, (y0 + y1) / 2)]))[0][0] + A(0, .008, -.004)
        arm(trim, P0, tip, shell, FRONT, (b0, b1))
    if not S.boot and not S.spare and not S.bed:
        r = REAR.hit(shell, np.array([(0, .470), (.02, .53), (-.17, .545), (.21, .52)]))[0]
        arm(trim, r[0], r[1], shell, REAR, (r[2], r[3]))
    for e in (-1, 1):  # washer jets
        q = TOP.hit(shell, np.array([(e * .22, -.90)]))[0][0]
        trim.box(q + A(0, .003, 0), (.011, .005, .009), .004, seg=2, **BLACK)


def plate(m, c, tilt, face, F, chart):
    """Number plate on a holder; face -1 looks forward."""
    c = np.array(c, float)
    whole, m = m, Mesh()
    R = lambda q: q @ np.array([[1, 0, 0], [0, math.cos(tilt), math.sin(tilt)], [0, -math.sin(tilt), math.cos(tilt)]])
    m.box(c, (.235, .055, .006), .003, move=R, **BLACK)
    m.box(c + R(A(0, 0, face * .0065)[None])[0], (.228, .048, .0012), .001, move=R, **VINYL)
    v, t = text_mesh('TSD 041', .078, 0)
    p = np.stack([v[:, 0] * -face * -1 if face > 0 else -v[:, 0], v[:, 1], np.full(len(v), face * .0094)], -1)
    m.add(R(p) + c, np.repeat(R(A(0, 0, face)[None]), len(v), 0), t, col=(.012, .012, .014), mat=(.4, 0, PLAIN))
    for e in (-1, 1):
        m.lathe([(0, .004), (.0015, .003), (.0018, .001)], 'z', c + A(e * .205, 0, face * .0078 if face > 0 else -.0096), 14, **STEEL)
    whole.put(m, lambda v, n: (c + (v - c) * A(1, RND[1], 1), n))


def lamp_pod(m, clear, c, r):
    """Driving lamp: spun steel bowl, bright reflector, bulb shield, ribbed glass, on a stem."""
    c = tuple(c)
    k = dict(axis='z', at=c, seg=64)
    m.lathe([(-.010, r - .002), (-.014, r - .001), (-.014, r + .003), (-.004, r + .0045), (.004, r + .003), (.012, r + .001), (.030, r * .93), (.055, r * .66), (.070, r * .34), (.074, .001)], split=40, col=(.018, .018, .019), mat=(.28, 0, PLAIN), **k)
    m.lathe([(-.008, r - .004), (.006, r * .86), (.030, r * .55), (.044, r * .22), (.046, .012)], split=60, col=(.90, .91, .92), mat=(.05, 1, METAL), **k)
    m.lathe([(.006, .013), (.010, .0145), (.030, .0145)], split=60, **CHROME, **k)
    m.lathe([(.0058, .013), (.004, .001)], **CHROME, **k)
    clear.lathe([(-.012 - .010 * (1 - (q / (r - .002)) ** 2), q) for q in np.linspace(r - .002, .001, 12)], split=60, col=(.92, .93, .95), mat=(.03, 0, CLEAR), **k)
    m.tube([(c[0], c[1] - r - .002, c[2] + .018), (c[0], c[1] - r - .040, c[2] + .022)], .008, seg=12, **STEEL)


def rally(P):
    trim, lamps, lens = P['Trim'], P['Lamps'], P['Lens']
    # tow straps
    for x, zz, s, F, v in ((.50, -1.93, -1, front_skin, FRONT), (-.52, 1.95, 1, rear_skin, REAR)):
        q = v.hit(F, np.array([(x, -.205)]))[0][0]
        p = dense([q + A(0, 0, -s * .02), q + A(0, .004, s * .035), q + A(0, -.022, s * .062), q + A(0, -.045, s * .035), q + A(0, -.040, -s * .02)], .006)
        t = unit(np.gradient(p, axis=0))
        n = np.cross(t, A(1, 0, 0))
        prof = [(-.0165, -.0013), (-.0165, .0013), (.0165, .0013), (.0165, -.0013)]
        P['FrontBumper' if s < 0 else 'RearBumper'].grid(np.stack([p + A(a, 0, 0) + n * c for a, c in prof], 1), closed_u=True, out=np.stack([A(a * .1, 0, 0) + n * c for a, c in prof], 1).reshape(-1, 3), col=(.62, .02, .015), mat=(.8, 0, SEATBELT))
    # bonnet pins with their clips
    for e in (-1, 1):
        q = TOP.hit(shell, np.array([(e * .47, -1.48 if S.bed else -1.60)]))[0][0]
        trim.lathe([(0, .021), (.0015, .0205), (.002, .017)], 'y', q - A(0, .0005, 0), 32, **ALU)
        trim.lathe([(0, .0058), (.016, .0055), (.0195, .003), (.020, .001)], 'y', q, 20, split=40, **STEEL)
        trim.tube([q + A(-.012, .009, 0), q + A(.014, .009, 0), q + A(.020, .009, .008), q + A(.006, .009, .013), q + A(-.010, .009, .010)], .0012, seg=6, bend=.006, **STEEL)
    # mud flaps
    for e in (-1, 1):
        for zz, x0, x1, h in ((WF + ARCH, .62, .868, .125), (WR + ARCH, .62, .868, .135)):
            u, v = np.meshgrid(np.linspace(x0, x1, 12), np.linspace(0, 1, 8))
            g = np.stack([e * u, -.225 - v * h, zz - .010 + .022 * v + .004 * np.sin(u * 30) * v], -1)
            for off in (-.002, .002):
                trim.grid(g + A(0, 0, off), out=A(0, 0, off), col=(.026, .026, .027), mat=(.8, 0, RUBBER))
    # aerial, roof vent
    q = TOP.hit(shell, np.array([(0, S.aerial)]))[0][0]
    trim.lathe([(0, .017), (.006, .015), (.014, .007), (.022, .0045)], 'y', q, 24, split=60, **BLACK)
    trim.tube([q + A(0, .018, 0), q + A(0, .30, .13)], [.0022, .0010], seg=6, **BLACK)
    q = TOP.hit(shell, np.array([(0, .34)]))[0][0]
    u, s = np.meshgrid(np.linspace(-1, 1, 30), np.linspace(0, 1, 16))
    lift = .034 * ease(0, .75, s) * (1 - np.abs(u) ** 6)
    x, zz = u * .135 * (1 - .12 * (1 - s)), .52 - .26 * s
    base = TOP.hit(shell, np.stack([x.ravel(), zz.ravel()], -1))[0].reshape(16, 30, 3)
    top = base + A(0, 1, 0) * (lift[..., None] + .001)
    trim.grid(top, out=A(0, 1, 0), col=(.5, .5, .5), mat=(.34, 0, 10))
    trim.grid(np.stack([base[-1], top[-1]]) + A(0, 0, .004), out=A(0, 0, -1), col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    trim.grid(np.stack([top[-1], top[-1] + A(0, -.003, .012)]), out=A(0, -1, -1), **BLACK)


def roof_lip(trim):
    """Spoiler at the top of the tailgate, one piece, held off the glass."""
    xs = np.linspace(-.600, .600, 60)
    z1 = zhatch(xs) + .006
    b = TOP.hit(shell, np.stack([xs, z1], -1))[0]
    e = 1 - np.abs(xs / .600) ** 10
    rows = []
    for y, z in ((.0015, -.004), (.008, .020), (.011, .060), (.009, .105), (.0065, .124), (.001, .128), (-.006, .124), (-.012, .100), (-.020, .060), (-.030, .020), (-.036, -.004)):
        rows.append(b + np.stack([0 * xs, y * (.6 + .4 * e) + z * .02 - .06 * z * 0 + (z * .16), z * (.55 + .45 * e) + .0 * xs], -1))
    trim.grid(np.array(rows), out=lambda q: q - A(0, b[30][1] - .012, b[30][2] + .05), col=(.5, .5, .5), mat=(.34, 0, 10))
    for s in (0, -1):
        k = np.array(rows)[:, s]
        c = k.mean(0)
        trim.add(np.vstack([k, c]), np.repeat([[1. if s else -1., 0, 0]], len(k) + 1, 0), [[i, i + 1, len(k)] for i in range(len(k) - 1)], col=(.5, .5, .5), mat=(.34, 0, 10))
    q = np.array(rows)[5, 24:36] + A(0, .001, .0008)  # third brake light
    trim.tube(q, .0045, seg=8, col=(.7, .012, .008), mat=(.2, 0, TAIL))


def wing(trim):
    """Wing on two levels at the back of the roof, between end plates, on two stands."""
    P = dict(col=(.5, .5, .5), mat=(.34, 0, 10))
    top = TOP.hit(shell, np.array([(0, 1.36)]))[0][0][1]
    t = np.linspace(0, 1, 16)
    foil = np.concatenate([np.stack([t, .105 * np.sqrt(t) * (1 - t) ** .8 + .10 * t ** 2], -1), np.stack([t[::-1], -.050 * np.sqrt(t[::-1]) * (1 - t[::-1]) + .10 * t[::-1] ** 2 - .008], -1)[:-1]])
    for z0, y0, c in ((1.38, top + .045, .24), (1.56, top + .118, .15)):
        xs = np.linspace(-.655, .655, 40)
        trim.loft([np.stack([np.full(len(foil), x), y0 + foil[:, 1] * c * 1.6 - .012 * (x / .655) ** 2, z0 + foil[:, 0] * c], -1) for x in xs], **P)
    for e in (-1, 1):
        prof = corners([(1.345, top + .010), (1.66, top + .030), (1.735, top + .185), (1.60, top + .185), (1.345, top + .080)], .018, .006)
        sec = lambda x, g: np.stack([np.full(len(prof), x), top + .10 + (prof[:, 1] - top - .10) * g, 1.54 + (prof[:, 0] - 1.54) * g], -1)
        trim.loft([sec(e * .651, .985), sec(e * .654, 1), sec(e * .661, 1), sec(e * .664, .985)], **{**BLACK, "mat": (.3, 0, CARBON)})
        q = TOP.hit(shell, np.array([(e * .33, 1.40), (e * .33, 1.49)]))[0]
        trim.box((e * .33, (q[0][1] + top + .055) / 2, 1.45), (.006, (top + .075 - q[1][1]) / 2, .050), .004, move=lambda v: v + A(0, 0, .35) * v[:, 1:2], **BLACK)
    trim.tube([(x, top + .056, 1.622) for x in np.linspace(-.12, .12, 12)], .0045, seg=8, col=(.7, .012, .008), mat=(.2, 0, TAIL))


def boot_lip(trim, high, deep):
    """Lip along the back edge of the boot, grown out of the lid."""
    w = S.boot["x"][1] - .012
    xs = np.linspace(-w, w, 80)
    zc = S.boot["z1"][1] - (S.boot["z1"][1] - S.boot["z1"][0]) * (xs / S.boot["x"][1]) ** 2
    e = 1 - np.abs(xs / w) ** 7
    deck = lambda s: TOP.hit(shell, np.stack([xs, zc - deep + (deep - .012) * s], -1))[0]
    a, b = deck(0.0), deck(1.0)
    rows = [deck(s) + np.stack([0 * xs, .0012 + (high + a[:, 1] - b[:, 1]) * e * s ** 2.2, 0 * xs + .022 * s ** 3 * e], -1) for s in np.linspace(0, 1, 14)]
    tip = rows[-1]
    rows += [tip + A(0, -.001, .005), tip + A(0, -.006, .007), tip + A(0, -.011, .004), b + A(0, -.004, .006)]
    trim.grid(np.array(rows), out=lambda q: (q - a[40] * .5 - b[40] * .5 + A(0, .02, 0)) * A(0, 1, 1) + A(.3, 0, 0) * np.sign(q[:, :1]) * np.abs(q[:, :1] / w) ** 12, col=(.5, .5, .5), mat=(.34, 0, 10))
    trim.tube(tip[34:46] + A(0, -.006, .0065), .0035, seg=8, col=(.7, .012, .008), mat=(.2, 0, TAIL))


def window_louvres(trim):
    """Black slats over the rear window, each standing off the glass at its lower edge, on two rails with hinges at the top."""
    x1, y1, ym1, x0, y0, ym0 = S.blo
    K = {**BLACK, "mat": (.40, 0, PLAIN)}
    half = lambda t: x1 + (x0 - x1) * t - .022

    def at(x, t):  # t: 0 top edge of the glass, 1 bottom edge
        x = np.asarray(x, float)
        side, mid = y1 + (y0 - y1) * t, ym1 + (ym0 - ym1) * t
        p = TOP.hit(shell, np.stack([x, mid + (side - mid) * (x / half(t)) ** 2], -1))[0]
        return p, grad(shell, p)

    n = S.shade
    t0, t1 = .035, .955
    step = (t1 - t0) / n
    for k in range(n):
        a, b = t0 + k * step, t0 + (k + 1.10) * step
        w = min(half(a), half(b))
        xs = np.linspace(-w, w, 48)
        (p, m), (q, r) = at(xs, a), at(xs, min(b, .985))
        lo, hi = p + m * .010, q + r * .036
        flat = unit(np.cross(hi - lo, A(1, 0, 0)))
        flat = flat * np.sign((flat * m).sum(-1, keepdims=True))
        away = unit(hi - lo)
        g = .0024
        trim.loft(np.stack([lo - flat * g, lo - away * g, lo + flat * g, hi + flat * g, hi + away * g, hi - flat * g], 1), **K)
    for e in (-1, 1):
        for f in (.36, .93):
            ts = np.linspace(t0, .975, 26)
            row = np.array([(lambda h: h[0][0] + h[1][0] * .010)(at([e * f * half(u)], u)) for u in ts])
            trim.tube(row, .0065, seg=10, **K)
        p, m = at([e * .36 * half(0)], 0)
        trim.box(p[0] + m[0] * .006 - A(0, 0, .012), (.026, .006, .022), .004, **K)


def boot_wing(trim):
    """Tall wing across the boot on two stands, with end plates."""
    P = dict(col=(.5, .5, .5), mat=(.34, 0, 10))
    deck = float(TOP.hit(shell, np.array([(.42, 1.92)]))[0][0][1])
    y0, z0, c, w = deck + .155, 1.845, .235, .690
    t = np.linspace(0, 1, 18)
    foil = np.concatenate([np.stack([t, .20 * np.sqrt(t) * (1 - t) ** .8 + .13 * t ** 2], -1), np.stack([t[::-1], -.070 * np.sqrt(t[::-1]) * (1 - t[::-1]) + .13 * t[::-1] ** 2 - .012], -1)[:-1]])
    trim.loft([np.stack([np.full(len(foil), x), y0 + foil[:, 1] * c + .012 * (1 - (x / w) ** 2), z0 + foil[:, 0] * c], -1) for x in np.linspace(-w, w, 40)], **P)
    for e in (-1, 1):
        prof = corners([(z0 - .015, y0 - .030), (z0 + c + .010, y0 - .030), (z0 + c + .025, y0 + .060), (z0 + .030, y0 + .046)], .014, .006)
        mid = prof.mean(0)
        sec = lambda x, g: np.stack([np.full(len(prof), x), mid[1] + (prof[:, 1] - mid[1]) * g, mid[0] + (prof[:, 0] - mid[0]) * g], -1)
        trim.loft([sec(e * (w - .004), .97), sec(e * (w - .001), 1), sec(e * (w + .006), 1), sec(e * (w + .009), .97)], **P)
        q = TOP.hit(shell, np.array([(e * .42, 1.88), (e * .42, 1.96)]))[0]
        lo, hi = float(q[:, 1].min()) - .006, y0 + .018
        trim.box((e * .42, (lo + hi) / 2, 1.905), (.009, (hi - lo) / 2, .052), .006, move=lambda v: v + A(0, 0, .28) * v[:, 1:2], **P)
        trim.box((e * .42, lo + .010, 1.885), (.022, .004, .070), .003, **BLACK)
    trim.tube([(x, y0 + .13 * c + .010, z0 + c + .001) for x in np.linspace(-.12, .12, 12)], .0042, seg=8, col=(.7, .012, .008), mat=(.2, 0, TAIL))


def rear_wing(trim):
    if not S.wing:
        return
    if not S.boot:
        return (wing if S.wing == "double" else roof_lip)(trim)
    if S.wing == "high":
        return boot_wing(trim)
    boot_lip(trim, *((.050, .150) if S.wing == "duck" else (.026, .070)))


def bonnet_scoop(trim):
    """Raised intake in the middle of the bonnet, open to the front."""
    u, s = np.meshgrid(np.linspace(-1, 1, 40), np.linspace(0, 1, 24))
    lift = .046 * ease(0, .85, s) * (1 - np.abs(u) ** 8)
    x, zz = u * .235 * (1 - .10 * (1 - s)), -.93 - .36 * s
    base = TOP.hit(shell, np.stack([x.ravel(), zz.ravel()], -1))[0].reshape(24, 40, 3)
    top = base + A(0, 1, 0) * (lift[..., None] + .001)
    trim.grid(top, out=A(0, 1, 0), col=(.5, .5, .5), mat=(.34, 0, 10))
    trim.grid(np.stack([base[-1], top[-1]]) + A(0, 0, .010), out=A(0, 0, -1), col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    trim.grid(np.stack([top[-1], top[-1] + A(0, -.004, -.004), top[-1] + A(0, -.007, .012)]), out=A(0, -1, -1), **BLACK)


def exhaust(trim):
    F = rear_skin
    for x in S.pipes:
        pipe(trim, F, x)


def pipe(trim, F, x):
    q = REAR.hit(F, np.array([(x, -.182)]))[0][0]
    c = (x, -.182, float(q[2]))
    k = dict(axis='z', at=c, seg=48)
    trim.lathe([(-.35, .030), (-.10, .030), (-.09, .0345), (.018, .0345), (.021, .0335), (.021, .0315), (.018, .0305), (-.08, .0300)], split=40, col=(.50, .48, .45), mat=(.22, 1, METAL), **k)
    trim.lathe([(-.06, .0300), (-.06, .001)], col=(.004, .004, .004), mat=(.95, 0, PLAIN), **k)


def suv(P):
    """Roof rails or rack with lamps, bar in front of the grille, spare wheel."""
    trim = P["Trim"]
    roof = lambda x, z: TOP.hit(shell, np.array([(x, z)]))[0][0]
    if S.rails:
        for e in (-1, 1):
            z = np.linspace(.30, 1.42, 24)
            top = np.array([roof(e * (.545 - .010 * abs(k - .8)), k) for k in z]) + A(0, .034, 0)
            path = [roof(e * .545, .22) - A(0, .004, 0), *top, roof(e * .535, 1.50) - A(0, .004, 0)]
            trim.tube(path, .0115, seg=14, bend=.04, **{**BLACK, "mat": (.3, 0, PLAIN)})
            for k in (.62, 1.10):
                q = roof(e * .545, k)
                trim.box(q + A(0, .015, 0), (.011, .020, .045), .006, **BLACK)
    if S.rack:
        y = max(float(roof(0, k)[1]) for k in (.3, .8, 1.3)) + .050
        z0, z1, x = .16, 1.62, .555
        bar = lambda p, r=.012, **k: trim.tube(p, r, seg=12, **{**k, **BLACK})
        bar([(x, y, z0), (x, y, z1), (-x, y, z1), (-x, y, z0)], closed=True, bend=.06)
        bar([(x, y + .040, z0), (x, y + .040, z1), (-x, y + .040, z1), (-x, y + .040, z0)], .009, closed=True, bend=.06)
        for k in np.linspace(z0 + .14, z1 - .10, 8):
            bar([(-x, y, k), (x, y, k)], .008)
        for e in (-1, 1):
            for k in (.34, .92, 1.46):
                q = roof(e * .535, k)
                trim.box((e * .545, (q[1] + y) / 2, k), (.012, (y - q[1]) / 2 + .006, .024), .005, **BLACK)
            for k in np.linspace(z0 + .06, z1 - .06, 5):
                bar([(e * x, y, k), (e * x, y + .040, k)], .007)
        lamps, clear = Mesh(), Mesh()
        for px in (.150, .405):
            c = A(px, y + .052, z0 - .012)
            a, b = Mesh(), Mesh()
            lamp_pod(a, b, tuple(c), .068)
            mv = lambda v, n, c=c: (c + (v - c) * RND, n)
            lamps.put(a, mv), clear.put(b, mv)
        P["Lamps"].put(lamps.tag(24), mirror=True), P["Lens"].put(clear.tag(24), mirror=True)
    if S.lights:  # four lamps on a bar over the windscreen
        y, z0, lamps, clear = float(roof(0, .17)[1]) + .040, .170, Mesh(), Mesh()
        trim.tube([(-.50, float(roof(.50, z0)[1]) - .004, z0 + .02), (-.49, y, z0), (.49, y, z0), (.50, float(roof(.50, z0)[1]) - .004, z0 + .02)], .013, seg=14, bend=.04, **BLACK)
        for px in (.135, .375):
            c, a, b = A(px, y + .054, z0 - .012), Mesh(), Mesh()
            lamp_pod(a, b, tuple(c), .066)
            mv = lambda v, n, c=c: (c + (v - c) * RND, n)
            lamps.put(a, mv), clear.put(b, mv)
        P["Lamps"].put(lamps.tag(24), mirror=True), P["Lens"].put(clear.tag(24), mirror=True)
    if S.guard:
        m = Mesh()
        q = FRONT.hit(front_skin, np.array([(0, -.10)]))[0][0]
        z = float(q[2]) - .070
        T = lambda p, r=.019, bend=.07: m.tube(p, r, seg=16, bend=bend, **{**BLACK, "mat": (.36, 0, PLAIN)})
        T([(-.36, -.215, z + .10), (-.36, -.19, z), (-.36, .195, z + .012), (.36, .195, z + .012), (.36, -.19, z), (.36, -.215, z + .10)])
        T([(-.36, .040, z + .004), (.36, .040, z + .004)], .015)
        for e in (-1, 1):
            T([(e * .36, .030, z + .004), (e * .62, .020, z + .035), (e * .66, -.10, z + .075)], .015)
            m.box((e * .36, -.15, z + .055), (.010, .028, .060), .004, **BLACK)
        P["FrontBumper"].put(m)
    if S.spare:
        import wheels
        from styles import S as _s
        m = Mesh()
        wheels.tyre(m), wheels.rim_multi(m, _s.rim[0], spokes=_s.rim[1])
        for k in m.m:
            k[:, 2] = np.where(k[:, 2] == TYRE, RUBBER, k[:, 2])
        c = REAR.hit(shell, np.array([(0, .200)]))[0][0] + A(0, 0, .118)
        k = 1.07
        move = lambda v, n: (c + np.stack([-v[:, 2] * k / S.sc[0], v[:, 1] * k / S.sc[1], v[:, 0] / S.sc[2]], -1), np.stack([-n[:, 2], n[:, 1], n[:, 0]], -1))
        trim.put(m, move)
        trim.box(c - A(0, 0, .080), (.11, .10, .040), .01, **BLACK)


def truck_bed(trim):
    """Lined bed with wheel boxes and ribs, caps on its rails, hoops, and what lies in it."""
    x, y0, z0, z1 = S.bed["x"] + .003, S.bed["floor"], BED_Z0 - .003, BED_Z1 + .006
    loop = on(TOP, corners([(-x, z0), (x, z0), (x, z1), (-x, z1)], .022, .006), False, lower)
    mid = A(0, 0, (z0 + z1) / 2)
    rows = [loop - A(0, .003, 0)]
    for y, k in ((.36, .0), (.20, .004), (y0 + .03, .008), (y0, .030)):
        q = loop.copy()
        q[:, 1] = y
        rows.append(q + unit((mid - q) * A(1, 0, 1)) * k)
    trim.grid(np.array(rows), closed_u=True, out=lambda q: (mid - q) * A(1, 0, 1) + A(0, .02, 0), **PLASTIC)
    trim.box((0, y0 - .004, float(mid[2])), (x, .005, (z1 - z0) / 2), .003, **PLASTIC)
    for k in np.linspace(-.42, .42, 9):
        trim.box((k, y0 + .003, float(mid[2])), (.018, .005, (z1 - z0) / 2 - .03), .003, seg=2, **PLASTIC)
    r, t = ARCH + .026, np.linspace(0, math.pi, 48)
    for e in (-1, 1):
        arc = lambda xx, rr: np.stack([np.full(48, e * xx), np.maximum(HUB + rr * np.sin(t) / AY, y0 - .01), np.clip(WR + rr * np.cos(t), z0 + .001, z1)], -1)
        trim.grid(np.stack([arc(x, r), arc(.475, r), arc(.462, r - .004), arc(.455, r - .014), arc(.455, .05)]), out=lambda q: (q - A(e * .70, HUB, WR)) * A(.8, 1, 1), **PLASTIC)
        cap = on(TOP, [(e * (x + .024), z0 + .012), (e * (x + .024), z1 - .030)], False, lower)
        strip(trim, lower, TOP, cap, .044, closed=False, height=.007, **PLASTIC)
    if not S.hoop:
        return
    K = {**BLACK, "mat": (.34, 0, PLAIN)}
    T = lambda p, r=.021, bend=.09: trim.tube(p, r, seg=18, bend=bend, **K)
    za, xr = z0 + .075, x + .022
    deck = lambda z: float(TOP.hit(lower, np.array([(xr, z)]))[0][0][1])
    top, back = .925, min(za + (.80 if S.hoop == 2 else .52), z1 - .06)
    T([(-xr, deck(za), za), (-.600, top, za + .015), (.600, top, za + .015), (xr, deck(za), za)])
    for e in (-1, 1):
        T([(e * .615, top - .060, za + .015), (e * xr, deck(back), back)], .018)
        for k in (za, back):
            trim.box((e * xr, deck(k) + .010, k), (.030, .006, .036), .003, **K)
    if S.hoop == 2:
        zb = (za + back) / 2
        yb = (deck(back) + top - .060) / 2
        T([(-.640, yb, zb), (.640, yb, zb)], .017)
        T([(-.600, top - .07, za + .015), (.665, deck(za) + .05, za)], .016)
        T([(.600, top - .07, za + .015), (-.665, deck(za) + .05, za)], .016)
    else:
        T([(-.652, .66, za + .008), (.652, .66, za + .008)], .016)
    if S.load:
        import wheels
        m = Mesh()
        wheels.tyre(m), wheels.rim_multi(m, S.rim[0], spokes=S.rim[1])
        for k in m.m:
            k[:, 2] = np.where(k[:, 2] == TYRE, RUBBER, k[:, 2])
        a, s = -.30, S.ride[0]
        c = A(0, y0 + .225, min(za + .52, z1 - .36))
        turn = lambda v: np.stack([-v[:, 1], v[:, 0] * math.cos(a) - v[:, 2] * math.sin(a), v[:, 0] * math.sin(a) + v[:, 2] * math.cos(a)], -1)
        trim.put(m, lambda v, n: (c + turn(v) * s / A(*S.sc), turn(n)))
        trim.box(c - A(0, .11, 0), (.10, .10, .12), .01, **BLACK)


def build(P):
    t = P['Trim']
    if S.scoop:
        bonnet_scoop(t)
    if S.shade:
        window_louvres(t)
    mirrors(t), handles(t), wipers(t), rear_wing(t), exhaust(t), rally(P), suv(P)
    if S.bed:
        truck_bed(t)
    q = FRONT.hit(front_skin, np.array([(0, -.018)]))[0][0]
    plate(P['FrontBumper'], q + A(0, -.056, -.012), .05, -1, front_skin, FRONT)
    q = REAR.hit(rear_skin, np.array([(0, .0)]))[0][0]
    plate(P['RearBumper'], q + A(-.43 if S.spare else 0, -.018, -.010 if S.spare else .006), -.05, 1, rear_skin, REAR)
    # handle over the lock on the tailgate
    q = REAR.hit(shell, np.array([(0, .150)]))[0][0]
    t.box(q + A(0, 0, .006), (.150, .014, .012), .006, **PLASTIC)
    for e in (-1, 1):
        t.box(q + A(e * .10, -.0145, .006), (.016, .003, .007), .002, seg=1, col=(.8, .8, .8), mat=(.2, 0, PLAIN))
