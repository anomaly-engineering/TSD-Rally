# Inside of the car: dashboard, bucket seats, cage, trims, steering wheel and crew. Lighter than a road car's, as stripped rally cabins are.
from hatch import *

FABRIC = dict(col=(.040, .040, .043), mat=(.95, 0, CLOTH))
SUEDE = dict(col=(.030, .030, .032), mat=(.92, 0, CLOTH))
DASH = dict(col=(.032, .032, .034), mat=(.70, 0, GRAIN))
CARD = dict(col=(.045, .045, .048), mat=(.66, 0, GRAIN))
SHELL = dict(col=(.020, .020, .022), mat=(.22, 0, CARBON))
CAGE = dict(col=(.42, .43, .45), mat=(.32, .1, PLAIN))
FLOOR = dict(col=(.13, .133, .14), mat=(.55, .2, PLAIN))
LINER = dict(col=(.20, .20, .20), mat=(.95, 0, PLAIN))
BELT = dict(col=(.42, .014, .012), mat=(.75, 0, SEATBELT))


def ribbon(m, p, n, w, h=.0014, **kw):
    p, n = np.asarray(p, float), unit(np.asarray(n, float))
    t = unit(np.gradient(p, axis=0))
    b = unit(np.cross(n, t))
    prof = [(-w, -h), (-w, h), (w, h), (w, -h)]
    m.grid(np.stack([p + b * a + n * c for a, c in prof], 1), closed_u=True, out=np.stack([b * a * .02 + n * c for a, c in prof], 1).reshape(-1, 3), **kw)


def seat(m, x0):
    """Bucket seat: a padded skin over a hard shell, winged at the thighs, ribs, shoulders and head."""
    sp = np.array([(.10, .050), (.22, .038), (.38, .000), (.50, -.018), (.585, .010), (.635, .10), (.672, .24), (.705, .38), (.735, .52), (.765, .65), (.790, .765)])
    d = dense(sp, .008)
    V = len(d)
    s = np.linspace(0, 1, V)
    tan = unit(np.gradient(d, axis=0))
    nor = np.stack([-tan[:, 1], tan[:, 0]], -1)          # (z, y), towards the sitter
    nor = np.where((nor[:, :1] * -1 + nor[:, 1:]) < 0, -nor, nor)
    wid = spline([(0, .205), (.2, .225), (.42, .205), (.55, .215), (.70, .235), (.82, .200), (.90, .165), (1, .150)])(s)
    bol = spline([(0, .040), (.15, .075), (.35, .085), (.45, .060), (.58, .125), (.72, .135), (.80, .060), (.90, .095), (1, .070)])(s)
    U = np.linspace(-1, 1, 61)

    def skin(off, grow, pad):
        P = np.zeros((V, 61, 3))
        for j, u in enumerate(U):
            k = ease(.50, .93, abs(u))
            lift = bol * k - .020 * ease(.90, 1.0, abs(u)) * bol / .1
            rib = pad * (1 - k) * .0050 * np.abs(np.sin(s * 46)) ** .55 * ease(.03, .10, s) * ease(.80, .74, s)
            seam = pad * .0035 * (np.exp(-((abs(u) - .52) / .018) ** 2) + np.exp(-((s - .47) / .006) ** 2))
            q = d + nor * (lift + rib - seam + off)[:, None]
            P[:, j] = np.stack([x0 + (wid + grow) * u * (1 - .10 * k * bol / .13), q[:, 1], q[:, 0]], -1)
        return P
    front, back = skin(.0, 0, 1), skin(-.030, .010, 0)
    toward = np.repeat(np.stack([0 * s, nor[:, 1], nor[:, 0]], -1)[:, None], 61, 1).reshape(-1, 3)
    m.grid(front, out=toward, **FABRIC)
    m.grid(back, out=-toward, **SHELL)
    for a, b in ((front[:, 0], back[:, 0]), (front[:, -1], back[:, -1]), (front[0], back[0]), (front[-1], back[-1])):
        mid = (a + b) / 2
        c = P0 = np.array([x0, .25, .55])
        o = unit(mid - c)
        m.grid(np.stack([a, mid + unit(a - b) * 0 + o * .008, b]), out=np.concatenate([o, o, o]), **SUEDE)
    Zb, yb = (.98, 1.42) if not S.cab else (.88, .96), .33
    if S.buggy:  # to the bar behind the seats
        Zb, yb = (.715, .745), .47
    # belts: two over the shoulders through the shell, two at the hips
    f = lambda u, v: front[int(np.clip(v, 0, 1) * (V - 1)), int(np.clip((u + 1) / 2, 0, 1) * 60)]
    fn = lambda v: np.array([0, nor[int(v * (V - 1)), 1], nor[int(v * (V - 1)), 0]])
    for e in (-1, 1):
        vs = np.linspace(.80, .40, 24)
        body = np.array([f(e * (.40 - .22 * (1 - (v - .40) / .40)), v) + fn(v) * (.006 + .0) for v in vs])
        ribbon(m, body, [fn(v) for v in vs], .026, **BELT)
        ribbon(m, dense([body[0], body[0] + A(0, .012, .03), (x0 + e * .08, .52, Zb[0]), (x0 + e * .10, yb, Zb[1])], .03), np.repeat([[0., 1, .3]], len(dense([body[0], body[0] + A(0, .012, .03), (x0 + e * .08, .52, Zb[0]), (x0 + e * .10, yb, Zb[1])], .03)), 0), .026, **BELT)
        p = body[6]
        m.box(p + fn(.7) * .004, (.030, .012, .004), .002, seg=1, col=(.5, .5, .52), mat=(.3, 1, METAL))
        ribbon(m, [f(e * .85, .40) + A(0, .005, 0), f(e * .5, .37) + A(0, .012, 0), f(e * .15, .36) + A(0, .008, 0)], [[0, 1, -.3]] * 3, .026, **BELT)
    m.lathe([(.0, .030), (.012, .030), (.016, .026), (.017, .001)], 'y', f(0, .37) + A(0, .004, 0), 28, split=40, col=(.55, .55, .57), mat=(.25, 1, METAL))
    # slots for the belts with their rims, runners and brackets
    for e in (-1, 1):
        m.box((x0 + e * .20, -.115, .40), (.006, .075, .20), .003, seg=1, col=(.05, .05, .05), mat=(.4, .8, METAL))
        m.box((x0 + e * .17, -.198, .38), (.018, .012, .26), .004, seg=1, col=(.3, .3, .31), mat=(.4, 1, METAL))


def round_vent(m, c, r, tilt=.12):
    c = np.array(c, float)
    M = dict(axis='z', at=c, seg=40)
    m.lathe([(.006, r + .006), (-.002, r + .005), (-.005, r), (-.002, r - .004), (.012, r - .005)], split=60, col=(.35, .35, .36), mat=(.28, 1, METAL), flip=True, **M)
    m.lathe([(.016, r - .003), (.016, .001)], col=(.004, .004, .004), mat=(.9, 0, PLAIN), flip=True, **M)
    for k in range(5):
        y = (k - 2) * r * .36
        w = math.sqrt(max(1e-6, (r - .005) ** 2 - y * y))
        m.box(c + A(0, y, .006), (w, .0012, .007), .0008, seg=1, move=lambda q: q + A(0, 1, 0) * q[:, 2:3] * .5, **BLACK)


def gauge(m, c, r, needle):
    c = np.array(c, float)
    M = dict(axis='z', at=c, seg=48)
    # dial faces the driver: +z
    m.lathe([(-.012, r + .001), (.006, r + .001), (.008, r - .002), (.004, r - .004), (-.006, r - .006)], split=60, **BLACK, **M)
    m.lathe([(-.006, .001), (-.006, r - .005)], col=(.008, .008, .009), mat=(.5, 0, PLAIN), **M)
    for k in range(25):
        a = math.radians(-130 + k * 260 / 24)
        L = .10 if k % 4 else .20
        p, q = c + A(math.sin(a), math.cos(a), 0) * r * (.86 - L) + A(0, 0, -.0052), c + A(math.sin(a), math.cos(a), 0) * r * .86 + A(0, 0, -.0052)
        m.tube([p, q], .0006, seg=4, col=(.75, .75, .72), mat=(.6, 0, PLAIN))
    a = math.radians(needle)
    m.tube([c + A(0, 0, -.003), c + A(math.sin(a), math.cos(a), 0) * r * .74 + A(0, 0, -.003)], .0011, seg=6, col=(.8, .06, .01), mat=(.5, 0, PLAIN))
    m.lathe([(-.005, .005), (-.001, .005), (0, .001)], col=(.02, .02, .02), mat=(.4, 0, PLAIN), **M)


def dashboard(m):
    prof = [(-.655, .398), (-.56, .412), (-.45, .420), (-.36, .418), (-.305, .404), (-.283, .380), (-.276, .345), (-.280, .30), (-.292, .245), (-.312, .19), (-.35, .13), (-.40, .05)]
    p = dense(prof, .010)
    xs = np.linspace(-.735, .735, 90)
    rows = np.stack([np.stack([x * (1 - .14 * ease(-.34, -.58, p[:, 0])), p[:, 1] - .010 * (x / .7) ** 4, p[:, 0] + .040 * (x / .7) ** 4 * (p[:, 0] > -.45)], -1) for x in xs], 1)
    m.grid(rows, out=lambda q: q - A(0, .15, -.62), **DASH)
    # hood over the instruments: open towards the driver
    c = -.36
    secs = []
    for z, w, h in ((-.52, .150, .008), (-.44, .160, .055), (-.36, .166, .082), (-.27, .168, .092), (-.225, .168, .094)):
        t = np.linspace(-.10, math.pi + .10, 40)
        q = np.stack([c + w * np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .55, .408 + h * np.maximum(-.2, np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .6), np.full(40, z)], -1)
        secs.append(q)
    top = np.array(secs)
    m.grid(top, out=lambda q: q - A(c, .36, -.35) * A(1, 1, 0) - q * A(0, 0, 1), **SUEDE)
    lo = top.copy()
    lo[..., 0] = c + (lo[..., 0] - c) * .955
    lo[..., 1] -= .007
    m.grid(lo[2:], out=lambda q: A(c, .36, 0) - q * A(1, 1, 0), **BLACK)
    m.grid(np.stack([top[-1], (top[-1] + lo[-1]) / 2 + A(0, 0, .004), lo[-1]]), out=A(0, 0, 1), **SUEDE)
    # the display: the game shows the rev lights on it
    m.box((c, .457, -.262), (.118, .043, .012), .006, **BLACK)
    v = [(-.465, .422, -.2492), (-.255, .422, -.2492), (-.255, .496, -.2492), (-.465, .496, -.2492)]
    m.add(v, [[0, 0, 1]] * 4, [[0, 1, 2], [0, 2, 3]], col=(0, 0, 0), mat=(.12, 0, SCREEN))
    for y0, y1, xx in ((.430, .4305, 0),):
        pass
    for i, (s, x, y, k) in enumerate((('3', c, .446, .036), ('OIL 96', c - .075, .452, .010), ('H2O 88', c - .075, .436, .010), ('5.2 BAR', c + .072, .452, .010), ('13.8 V', c + .072, .436, .010))):
        a, t = wheels_text(s, k)
        if i == 0:
            continue
        m.add(np.stack([a[:, 0] + x, a[:, 1] + y, np.full(len(a), -.2486)], -1), np.repeat([[0, 0, 1.]], len(a), 0), t, col=(.030, .11, .13), mat=(.4, 0, LAMP))
    # centre panel: three dials, a row of guarded switches, knobs
    m.box((0, .262, -.268), (.150, .128, .018), .010, move=lambda q: q + A(0, 0, 1) * (q[:, 1:2] * .10), col=(.018, .018, .020), mat=(.25, 0, CARBON))
    for i, x in enumerate((-.092, 0, .092)):
        gauge(m, (x, .336, -.236), .036, (-40, 20, -75)[i])
    for k in range(7):
        x = -.114 + k * .038
        m.box((x, .262, -.246), (.012, .017, .003), .002, seg=1, col=(.05, .05, .052), mat=(.5, 0, PLAIN))
        up = k % 3 != 1
        m.tube([(x, .262, -.243), (x, .262 + (.009 if up else -.009), -.226)], [.0024, .0036], seg=8, col=(.75, .75, .77), mat=(.18, 1, METAL))
        m.box((x, .240, -.2445), (.010, .003, .001), .0008, seg=1, col=(.65, .65, .62) if k else (.7, .04, .02), mat=(.6, 0, PLAIN))
    for x, col in ((-.105, (.55, .02, .015)), (-.035, (.02, .02, .022)), (.035, (.02, .02, .022)), (.105, (.02, .22, .06))):
        m.lathe([(0, .017), (.003, .0165), (.004, .0135), (.012, .0130), (.0145, .0105), (.015, .001)], 'z', (x, .192, -.254), 30, split=35, col=col, mat=(.38, 0, PLAIN))
        m.lathe([(0, .020), (.002, .020), (.0025, .017)], 'z', (x, .192, -.2545), 30, col=(.5, .5, .5), mat=(.3, 1, METAL))
    for x in (-.605, .605):
        round_vent_out(m, (x, .338, -.244))
    for x in (-.075, .075):
        pass
    # co-driver's side: trip computer, map light, foot rest, glove shelf
    m.box((.40, .325, -.262), (.095, .040, .020), .008, col=(.02, .02, .022), mat=(.35, .2, PLAIN))
    m.box((.40, .333, -.2415), (.074, .020, .0008), .0006, seg=1, col=(.014, .030, .026), mat=(.10, 0, PLAIN))
    a, t = wheels_text('12.47', .026)
    m.add(np.stack([a[:, 0] + .40, a[:, 1] + .331, np.full(len(a), -.2404)], -1), np.repeat([[0, 0, 1.]], len(a), 0), t, col=(.03, .085, .06), mat=(.4, 0, LAMP))
    for k in range(5):
        m.lathe([(0, .005), (.003, .0045), (.0035, .001)], 'z', (.345 + k * .0275, .300, -.242), 14, split=35, col=(.25, .25, .26), mat=(.4, 0, PLAIN))
    m.tube([(.62, .40, -.36), (.60, .50, -.30), (.52, .54, -.22), (.47, .50, -.20)], .0045, seg=8, bend=.06, **BLACK)
    m.lathe([(0, .014), (.03, .010), (.034, .001)], 'y', (.468, .478, -.2), 20, split=40, **BLACK)
    m.box((.36, -.05, -.42), (.17, .13, .006), .004, move=lambda q: q + A(0, 0, 1) * (-q[:, 1:2] * .7), **ALU)
    # steering column, stalks, pedals
    m.tube([(-.36, .212, -.30), (-.36, .262, -.05)], .026, seg=20, **BLACK)
    m.box((-.36, .250, -.10), (.042, .040, .055), .016, col=(.03, .03, .032), mat=(.6, 0, GRAIN))
    for e in (-1, 1):
        m.tube([(-.36 + e * .035, .258, -.075), (-.36 + e * .135, .275, -.068)], [.0045, .0065], seg=10, **BLACK)
    for x, w in ((-.46, .028), (-.36, .032), (-.265, .024)):
        m.box((x, -.075, -.47), (w, .040, .004), .003, move=lambda q: q + A(0, 0, 1) * (-q[:, 1:2] * .5), **ALU)
        m.tube([(x, -.05, -.475), (x, .12, -.52)], .007, seg=8, **BLACK)
        for r in range(3):
            m.box((x, -.095 + r * .020, -.463 - (-.02 + r * .02) * .5), (w * .7, .0035, .0022), .0015, seg=1, **BLACK)
    # gear lever on its tower, handbrake, tunnel
    tun = [np.stack([np.linspace(-.13, .13, 24), -.20 + .15 * np.exp(-(np.linspace(-.13, .13, 24) / .085) ** 6), np.full(24, z)], -1) for z in np.linspace(-.62, 1.0, 12)]
    m.grid(np.array(tun), out=A(0, 1, 0), **FLOOR)
    m.box((.02, .03, .02), (.050, .095, .085), .018, col=(.03, .03, .032), mat=(.35, 0, CARBON))
    m.lathe([(0, .034), (.018, .026), (.030, .014), (.040, .009)], 'y', (.03, .125, .02), 24, split=60, **SUEDE)
    m.tube([(.03, .15, .02), (.02, .29, .045)], .0065, seg=12, **ALU)
    m.lathe([(-.026, .006), (-.020, .015), (-.004, .0215), (.012, .0205), (.022, .013), (.0255, .001)], 'y', (.018, .310, .048), 28, split=70, col=(.55, .55, .57), mat=(.22, 1, METAL))
    m.tube([(.115, -.05, .16), (.115, .10, .11), (.115, .26, .095)], .010, seg=12, bend=.05, **ALU)
    m.tube([(.115, .17, .103), (.115, .285, .0935)], .0165, seg=16, **SUEDE)


def round_vent_out(m, c):
    """Air outlet facing the driver (+z)."""
    r = .040
    M = dict(axis='z', at=c, seg=40)
    m.lathe([(-.006, r + .007), (.004, r + .006), (.007, r + .001), (.004, r - .004), (-.014, r - .005)], split=60, **BLACK, **M)
    m.lathe([(-.06, r + .007), (-.006, r + .007)], split=60, **DASH, **M)
    m.lathe([(-.012, .001), (-.012, r - .004)], col=(.004, .004, .004), mat=(.9, 0, PLAIN), **M)
    for k in range(5):
        y = (k - 2) * r * .36
        w = math.sqrt((r - .005) ** 2 - y * y)
        m.box(A(*c) + A(0, y, -.004), (w, .0012, .007), .0008, seg=1, move=lambda q: q - A(0, 1, 0) * q[:, 2:3] * .4, **BLACK)


def wheels_text(s, size):
    from wheels import text_mesh
    return text_mesh(s, size, 0)


def trims(m):
    h = Mesh()
    F = shell
    # door skins: a plain lower card, a padded top roll, pull handle, strap and window switch
    lo = lambda a, b, y0, y1, r: on(SIDE, corners([(a, y0), (b, y0), (b, y1), (a, y1)], r, .004), False)
    panel(h, F, SIDE, lo(-.50, .700, -.19, .425, .03), off=-.085, gap=0, roll=.006, depth=.03, under=0, spacing=.04, **{**CARD, 'mat': (.66, 0, GRAIN)})
    panel(h, F, SIDE, lo(-.46, .670, -.10, .23, .05), off=-.092, gap=0, roll=.006, depth=.012, under=0, spacing=.04, **SUEDE)
    Z = S.cab or 1.62
    panel(h, F, SIDE, lo(.725, min(Z, 1.00), -.19, .435, .02), off=-.090, gap=0, roll=.004, depth=.03, under=0, spacing=.05, **FLOOR)
    if Z > 1.1:
        panel(h, F, SIDE, lo(.99, Z, .262, .435, .02), off=-.090, gap=0, roll=.004, depth=.03, under=0, spacing=.05, **FLOOR)
    q, _ = SIDE.hit(F, np.array([(.05, .30), (.12, .312), (.30, .312), (.37, .30)]), -.082)
    q[1:3, 0] -= .042
    h.tube(q, .0095, seg=12, bend=.03, **BLACK)
    # window sills: rubber-topped, joining trim and glass
    s0, _ = SIDE.hit(F, np.stack([np.linspace(-.40, min(Z, 1.40), 60), np.full(60, .468)], -1), -.009)
    s1, _ = SIDE.hit(F, np.stack([np.linspace(-.40, min(Z, 1.40), 60), np.full(60, .420)], -1), -.088)
    h.grid(np.stack([s0, (s0 + s1) / 2 + A(0, .016, 0), s1 + A(-.004, .004, 0), s1 + A(0, -.03, 0)]), out=A(-1, 1, 0), **DASH)
    # pillars and roof lining, a little inside the sheet metal
    m.put(h, mirror=True)
    r = on(TOP, corners([(-.53, .10), (.53, .10), (.52, S.lining), (-.52, S.lining)], .06), False)
    panel(m, F, TOP, r, off=-.030, gap=0, roll=.004, under=0, spacing=.05, **LINER)
    n = len(m.n) - 1
    if S.boot:  # shelf under the rear window
        z = np.linspace(1.10, S.boot["z"][0] + .02, 12)
        m.grid(np.stack([np.stack([np.linspace(-.60, .60, 16), np.full(16, .405), np.full(16, k)], -1) for k in z]), out=A(0, 1, 0), **FLOOR)
    # floor and bulkheads
    m.box((0, -.215, .15), (.72, .006, .85), .004, **FLOOR)
    for e in (-1, 1):
        for k in range(9):
            m.box((e * .38, -.208, -.42 + k * .055), (.19, .003, .008), .002, seg=1, **ALU)
    f = np.stack([np.stack([np.linspace(-w, w, 20), np.full(20, y), np.full(20, z)], -1) for y, z, w in ((-.21, -.52, .80), (-.05, -.60, .80), (.15, -.66, .78), (.33, -.67, .70), (.40, -.67, .62))])
    m.grid(f, out=A(0, 0, 1), col=(.09, .09, .095), mat=(.9, 0, CLOTH))
    mirror_in(m)
    if S.cab:  # back wall of the cab
        k = np.stack([np.stack([np.linspace(-w, w, 20), np.full(20, y), np.full(20, z)], -1) for y, z, w in ((-.21, S.cab - .03, .72), (.20, S.cab, .72), (.42, S.cab + .015, .66), (.50, S.cab + .030, .60))])
        m.grid(k, out=A(0, 0, -1), **CARD)
        return
    # boot floor with the spare, strut brace, extinguisher
    b = np.stack([np.stack([np.linspace(-.455, .455, 20), np.full(20, y), np.full(20, z)], -1) for y, z in ((-.21, .98), (-.02, 1.02), (.0, 1.08), (.0, 1.72), (.34, 1.76))])
    m.grid(b, out=A(0, 1, -.4), **FLOOR)
    for e in (-1, 1):
        t = np.linspace(0, math.pi, 24)
        w = np.stack([np.stack([np.full(24, e * x), HUB + r * np.sin(t) / AY, WR + r * np.cos(t)], -1) for x, r in ((.76, .400), (.47, .400), (.445, .385), (.44, .30))])
        m.grid(w, out=lambda q: q - A(e * .9, HUB, WR), **FLOOR)
        m.lathe([(0, .055), (.012, .055), (.016, .045), (.018, .001)], 'y', (e * .50, .262, 1.36), 30, split=30, **STEEL)
    m.tube([(-.50, .285, 1.36), (.50, .285, 1.36)], .016, seg=16, **CAGE)
    m.lathe([(-.14, .001), (-.135, .035), (-.12, .048), (.12, .048), (.135, .030), (.15, .014), (.165, .014)], 'x', (0, -.13, .90), 32, split=50, col=(.55, .014, .010), mat=(.25, 0, PLAIN))


def mirror_in(m):
    # mirror under the roof
    m.box((0, .782, .075), (.118, .030, .010), .010, **BLACK)
    m.box((0, .782, .0855), (.112, .025, .0006), .0004, seg=1, col=(.72, .74, .76), mat=(.03, 1, PLAIN))
    m.tube([(0, .80, .068), (0, .852, .045)], .006, seg=10, **BLACK)


def cage(m):
    T = lambda p, r=.0195, bend=.10, **k: m.tube(p, r, seg=16, bend=bend, **CAGE)
    for e in (-1, 1):
        T([(e * .665, -.20, -.40), (e * .665, .36, -.385), (e * .578, .785, .115), (e * .553, .838, .24), (e * .553, .846, .62)])
        T([(e * .665, .10, .60), (e * .670, .285, -.385)], .016)
        T([(e * .665, .30, .60), (e * .665, -.02, -.392)], .016)
        T([(e * .53, .82, .66), (e * .52, .30, S.cab - .04 if S.cab else 1.38)], .0185)
        for p in ((.665, -.205, -.40), (.665, -.205, .63)):
            m.box((e * p[0], p[1] + .004, p[2]), (.045, .004, .045), .002, seg=1, **CAGE)
        # foam where helmets could touch
        m.tube([(e * .553, .842, .30), (e * .553, .846, .58)], .031, seg=16, col=(.02, .02, .022), mat=(.95, 0, CLOTH))
    T([(-.665, -.20, .63), (-.668, .40, .635), (-.560, .846, .625), (.560, .846, .625), (.668, .40, .635), (.665, -.20, .63)], .021, .12)
    T([(-.563, .815, .075), (0, .838, .060), (.563, .815, .075)], .0185, .3)
    T([(-.55, .80, .64), (.655, .02, .645)], .0175)
    T([(.55, .80, .64), (-.655, .02, .645)], .0175)
    T([(-.66, .345, .64), (.66, .345, .64)], .0175)
    T([(-.655, .33, -.385), (.655, .33, -.385)], .0165)
    T([(-.55, .845, .25), (.55, .848, .60)], .0165)


def steering(m):
    t = np.linspace(0, 2 * math.pi, 96, endpoint=False)
    flat = lambda a: np.where(np.cos(a) < -.80, -.80 - (np.cos(a) + .80) * -.12, np.cos(a))
    ring = np.stack([.168 * np.sin(t), .168 * flat(t), 0 * t], -1)
    r = .0150 + .0022 * (np.exp(-((np.abs(((t + math.pi) % (2 * math.pi)) - math.pi) - 1.05) / .16) ** 2))
    m.tube(ring, r, closed=True, seg=20, **SUEDE)
    k = np.abs(((t + math.pi) % (2 * math.pi)) - math.pi) < .09
    m.tube(ring[np.argsort(((t[k.nonzero()[0]] + math.pi) % (2 * math.pi)))] if 0 else np.stack([.168 * np.sin(np.linspace(-.075, .075, 8)), .168 * np.cos(np.linspace(-.075, .075, 8)), np.zeros(8)], -1), .0158, seg=20, caps=False, col=(.75, .50, .02), mat=(.9, 0, CLOTH))
    for q in range(120):  # stitching on the inside of the rim
        a = q / 120 * 2 * math.pi
        if math.cos(a) < -.80:
            continue
        c = A(.1535 * math.sin(a), .1535 * math.cos(a), 0)
        m.tube([c + A(0, 0, -.003), c + A(.0035 * math.cos(a), -.0035 * math.sin(a), .003)], .0006, seg=4, caps=False, col=(.5, .5, .5), mat=(.8, 0, PLAIN))
    for a in (math.pi / 2, -math.pi / 2, math.pi):
        d, n = A(math.sin(a), math.cos(a), 0), A(math.cos(a), -math.sin(a), 0)
        w = .021 if a != math.pi else .017
        secs = []
        for s in np.linspace(0, 1, 12):
            c = d * (.026 + s * .128) + A(0, 0, -.020 + .018 * s)
            h = w * (1.15 - .35 * math.sin(s * math.pi))
            secs.append(np.stack([c + n * x + A(0, 0, z) for x, z in [(-h, -.002), (-h, .0012), (-h + .001, .002), (h - .001, .002), (h, .0012), (h, -.002)]]))
        m.loft(secs, col=(.03, .03, .032), mat=(.35, .8, METAL))
        for s in (.42, .62):
            c = d * (.026 + s * .128) + A(0, 0, -.020 + .018 * s + .0021)
            if a != math.pi:
                m.lathe([(0, .0095), (.002, .009), (.0045, .0080), (.0050, .001)], 'z', c, 24, split=40, col=((.55, .02, .015), (.02, .30, .08), (.6, .42, .02), (.05, .12, .45))[int(s > .5) * 2 + int(a < 0)], mat=(.35, 0, PLAIN))
    m.lathe([(-.034, .036), (-.012, .040), (-.004, .038), (.004, .030), (.007, .024), (.008, .001)], 'z', (0, 0, 0), 48, split=50, col=(.02, .02, .022), mat=(.45, 0, GRAIN))
    for q in range(6):
        a = q * math.pi / 3
        m.lathe([(0, .0042), (.003, .0040), (.0035, .001)], 'z', (.032 * math.sin(a), .032 * math.cos(a), -.001), 6, split=20, col=(.6, .6, .62), mat=(.2, 1, METAL))
    for e in (-1, 1):  # shift paddles
        p = [(e * .060, .010), (e * .135, .030), (e * .138, .085), (e * .100, .092), (e * .060, .045)]
        s = resample(corners(p, .010, .002), .004)
        m.loft([np.stack([s[:, 0], s[:, 1], np.full(len(s), z)], -1) for z in (-.038, -.0352)], col=(.02, .02, .022), mat=(.22, 0, CARBON))


def person(m, x, suit, helmet, driver):
    H = A(x, .660, .545)
    th, ph = np.meshgrid(np.linspace(0, 2 * math.pi, 72, endpoint=False), np.linspace(.02, 2.62, 44))
    # helmet: egg with a chin bar, cut away where the visor sits
    X = .122 * np.sin(ph) * np.sin(th)
    Y = .138 * np.cos(ph) + .004
    Z = -.150 * np.sin(ph) * np.cos(th) * (1 + .05 * np.cos(th) * (Y < 0))
    front = np.cos(th) > .30
    hole = (Y < .040) & (Y > -.050) & (np.cos(th) > .28)
    P = np.stack([X, Y, Z], -1)
    n = unit(P / A(.122, .138, .150) ** 2)
    P = P - n * (.006 * hole)[..., None]
    c = np.where(hole[..., None], (.006, .006, .008), helmet)
    m.grid(P + H, closed_u=True, out=n.reshape(-1, 3), col=c, mat=(.16, 0, PLAIN))
    m.box(H + A(0, .062, -.150), (.075, .004, .040), .003, move=lambda q: q + A(0, 0, 1) * (q[:, :1] ** 2) * 9 + A(0, -1, 0) * (q[:, :1] ** 2) * 1.0, col=(.02, .02, .022), mat=(.35, 0, PLAIN))
    m.tube([H + A(-.055, -.135, .02), H + A(-.035, -.145, -.05), H + A(.035, -.145, -.05), H + A(.055, -.135, .02)], .010, seg=10, bend=.03, col=(.03, .03, .03), mat=(.8, 0, CLOTH))
    # head and neck restraint
    m.box((x, .500, .625), (.120, .045, .020), .015, move=lambda q: q + A(0, 0, -1) * (q[:, :1] ** 2) * 5, col=(.02, .02, .022), mat=(.25, 0, CARBON))
    S = dict(col=suit, mat=(.95, 0, CLOTH))
    t = np.linspace(0, 2 * math.pi, 40, endpoint=False)
    ring = lambda y, z, w, d: np.stack([x + w * np.sign(np.sin(t)) * np.abs(np.sin(t)) ** .8, y + 0 * t, z - d * np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .8], -1)
    m.loft([ring(*q) for q in ((-.01, .50, .165, .115), (.08, .53, .165, .115), (.20, .575, .175, .110), (.32, .60, .190, .108), (.42, .615, .190, .098), (.475, .62, .150, .080), (.505, .615, .085, .065), (.55, .60, .058, .055))], **S)
    for e in (-1, 1):
        if driver:
            arm = [(x + e * .180, .445, .60), (x + e * .235, .30, .42), (x + e * .185, .29, .16), (x + e * .162, .30, -.005)]
        else:
            arm = [(x + e * .180, .445, .60), (x + e * .235, .25, .46), (x + e * .13, .15, .22), (x + e * .07, .16, .14)]
        d = dense(arm, .02)
        k = np.linspace(0, 1, len(d))
        m.tube(d, .056 - .022 * k + .004 * np.sin(k * 40) * (1 - k), seg=16, **S)
        m.box(d[-1] + A(0, .004, -.012), (.030, .036, .034), .016, col=(.02, .02, .022), mat=(.85, 0, CLOTH))
        leg = dense([(x + e * .085, .045, .48), (x + e * .095, .13, .14), (x + e * .075, -.08, -.30)], .03)
        m.tube(leg, np.linspace(.082, .052, len(leg)), seg=16, **S)
        m.box(leg[-1] + A(0, -.04, -.06), (.040, .045, .10), .025, col=(.03, .03, .03), mat=(.8, 0, CLOTH))
    if not driver:  # the pace notes
        m.box((x, .185, .13), (.090, .004, .070), .002, seg=1, move=lambda q: q + A(0, 1, 0) * (-q[:, 2:3] * .5), col=(.72, .71, .66), mat=(.8, 0, PLAIN))


def build(P):
    c = P['Cabin']
    dashboard(c), trims(c), cage(c)
    for x in (-.36, .36):
        seat(c, x)
    steering(P['Steer'])
    person(P['Crew'], -.36, (.035, .040, .055), (.72, .72, .70), True)
    person(P['Crew'], .36, (.035, .040, .055), (.55, .07, .02), False)
    for k in ('Cabin', 'Steer', 'Crew'):  # UV1.y = 1: inside the cabin
        P[k].tag(1)
