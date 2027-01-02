# Inside of the car: a road car's cabin (moulded, stitched dash with working instruments, console, door cards) with rally seats, belts and a slim cage.
from hatch import *

CARD = dict(col=(.045, .045, .048), mat=(.66, 0, GRAIN))      # CARD, FLOOR and BELT are also used on the outside of the buggies
FLOOR = dict(col=(.13, .133, .14), mat=(.55, .2, PLAIN))
BELT = dict(col=(.42, .014, .012), mat=(.75, 0, SEATBELT))

SUEDE = dict(col=(.026, .026, .028), mat=(.92, 0, CLOTH))
SHELL = dict(col=(.020, .020, .022), mat=(.22, 0, CARBON))
CAGE = dict(col=(.060, .062, .066), mat=(.36, .25, PLAIN))
LINER = dict(col=(.20, .195, .185), mat=(.95, 0, CLOTH))
CARPET = dict(col=(.030, .030, .032), mat=(.97, 0, CLOTH))
PIANO = dict(col=(.007, .007, .008), mat=(.12, 0, PLAIN))
SOFT = dict(col=(.020, .020, .021), mat=(.60, 0, PLAIN))
SATINALU = dict(col=(.42, .425, .435), mat=(.34, 1, METAL))
GLOW = lambda *c: dict(col=c, mat=(.4, 0, LAMP))

ALU = lambda *c, r=.35: dict(col=c, mat=(r, 1, METAL))
CARBONS = dict(col=(.02, .02, .022), mat=(.2, 0, CARBON))
# Every body has a cabin of its own. The first figure of the car picks the shape of the dash, console, doors and seats; the rest is listed here.
# cluster: twin, mono, glass, square, race. screen: tablet, gauges, portrait, panel, radio, none. vents: box, round, blade, tall, none. lever: gaiter, ball, seq, dial, tbar. wheel: flat, round, luxe, truck, quick.
# Colours: top of the dash, lower dash and doors, decorative strip, seat middles, stitching, belts.
def look(cluster, screen, vents, lever, wheel, top, low, strip, insert, stitch, belt):
    return dict(cluster=cluster, screen=screen, vents=vents, lever=lever, wheel=wheel, top=top, low=low, strip=strip, insert=insert, stitch=stitch, belt=belt)
RED, BLACK, ORANGE, BLUE = (.42, .014, .012), (.030, .030, .032), (.55, .16, .02), (.020, .085, .33)
LOOKS = {
    '20': look('twin', 'tablet', 'box', 'gaiter', 'flat', (.021, .021, .023), (.040, .040, .043), ALU(.115, .118, .125), (.105, .105, .112), (.52, .020, .014), RED),
    '21': look('race', 'gauges', 'round', 'seq', 'round', (.022, .023, .026), (.050, .060, .080), CARBONS, (.030, .085, .240), (.10, .26, .60), BLUE),
    '22': look('square', 'radio', 'box', 'ball', 'round', (.030, .026, .023), (.120, .088, .060), ALU(.30, .29, .27), (.200, .170, .130), (.46, .38, .28), BLACK),
    '00': look('mono', 'gauges', 'round', 'ball', 'flat', (.020, .020, .022), (.150, .014, .012), CARBONS, (.150, .014, .012), (.40, .39, .37), BLACK),
    '01': look('glass', 'portrait', 'round', 'seq', 'quick', (.020, .021, .023), (.200, .200, .205), ALU(.05, .052, .056), (.170, .172, .180), (.05, .30, .42), BLACK),
    '02': look('twin', 'gauges', 'box', 'gaiter', 'round', (.026, .022, .020), (.100, .046, .024), ALU(.36, .355, .345), (.100, .046, .024), (.50, .33, .18), BLACK),
    '10': look('glass', 'panel', 'blade', 'dial', 'luxe', (.024, .022, .021), (.210, .100, .046), ALU(.36, .355, .345), (.210, .100, .046), (.50, .33, .18), BLACK),
    '11': look('glass', 'portrait', 'blade', 'dial', 'luxe', (.022, .023, .027), (.330, .310, .280), ALU(.10, .102, .108), (.330, .310, .280), (.20, .21, .24), BLACK),
    '12': look('mono', 'tablet', 'blade', 'gaiter', 'flat', (.021, .023, .021), (.036, .052, .040), ALU(.24, .20, .13), (.050, .075, .056), (.40, .33, .16), BLACK),
    '30': look('square', 'portrait', 'tall', 'tbar', 'truck', (.024, .024, .024), (.145, .136, .120), ALU(.045, .046, .048), (.145, .136, .120), (.62, .22, .03), ORANGE),
    '31': look('square', 'radio', 'tall', 'gaiter', 'truck', (.026, .024, .020), (.070, .074, .046), ALU(.10, .10, .092), (.120, .112, .080), (.40, .36, .22), BLACK),
    '32': look('race', 'tablet', 'tall', 'seq', 'round', (.022, .022, .023), (.048, .049, .052), ALU(.42, .13, .02), (.048, .049, .052), (.62, .22, .03), RED),
    '40': look('race', 'none', 'none', 'seq', 'quick', (.022, .022, .023), (.042, .043, .046), ALU(.36, .365, .375), (.050, .052, .056), (.62, .22, .03), ORANGE),
    '41': look('mono', 'none', 'none', 'ball', 'round', (.024, .023, .022), (.060, .058, .054), ALU(.10, .102, .108), (.130, .105, .070), (.46, .38, .28), BLACK),
    '42': look('race', 'tablet', 'none', 'seq', 'quick', (.020, .021, .023), (.030, .031, .034), CARBONS, (.034, .090, .200), (.10, .26, .60), BLUE),
}
KIND = CAR[0]
LOOK = LOOKS[CAR]
PADDED = dict(col=LOOK['top'], mat=(.68, 0, GRAIN))
LOW = dict(col=LOOK['low'], mat=(.62, 0, GRAIN))
STRIP = LOOK['strip']
HIDE = dict(col=LOOK['top'], mat=(.52, 0, GRAIN))
INSERT = dict(col=LOOK['insert'], mat=(.92, 0, CLOTH))
THREAD = dict(col=LOOK['stitch'], mat=(.75, 0, PLAIN))
BELTS = dict(col=LOOK['belt'], mat=(.75, 0, SEATBELT))
K = S.sc[0] / S.sc[1] if S.sc else 1.0        # the cabin is stretched upwards in the game: round things are made this much flatter


def text(m, s, size, at, col, k=None):
    from wheels import text_mesh
    a, t = text_mesh(s, size, 0, bold=.030)
    m.add(np.stack([a[:, 0] + at[0], a[:, 1] * (K if k is None else k) + at[1], np.full(len(a), at[2])], -1), np.repeat([[0, 0, 1.]], len(a), 0), t, **GLOW(*col))


def ribbon(m, p, n, w, h=.0014, **kw):
    p, n = np.asarray(p, float), unit(np.asarray(n, float))
    t = unit(np.gradient(p, axis=0))
    b = unit(np.cross(n, t))
    prof = [(-w, -h), (-w, h), (w, h), (w, -h)]
    m.grid(np.stack([p + b * a + n * c for a, c in prof], 1), closed_u=True, out=np.stack([b * a * .02 + n * c for a, c in prof], 1).reshape(-1, 3), **kw)


def stitch(m, p, n, L=.0062, gap=.0036, r=.0009, **kw):
    """A row of sewn stitches along p, standing out of the surface with normal n."""
    p = np.asarray(p, float)
    n = np.broadcast_to(np.asarray(n, float), p.shape)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
    k = int(s[-1] / (L + gap))
    if k < 1:
        return
    a = np.arange(k) * (L + gap) + gap / 2
    at = lambda q, v: np.stack([np.interp(q, s, v[:, i]) for i in range(3)], -1)
    A0, B0, N0 = at(a, p), at(a + L, p), unit(at(a + L / 2, n))
    d = unit(B0 - A0)
    b = np.cross(d, N0)
    V, N, T = [], [], []
    for u, (base, lift) in enumerate(((A0, -.2), (A0 + d * L * .3, .9), (B0 - d * L * .3, .9), (B0, -.2))):
        for x, y in ((-1, -.3), (0, .8), (1, -.3)):
            V.append(base + b * x * r + N0 * (y + lift * .5) * r), N.append(b * x + N0 * (.9 if y > 0 else .3))
    for u in range(3):
        for w in range(2):
            i = u * 3 + w
            T += [(i, i + 1, i + 4), (i, i + 4, i + 3)]
    V, N, T = np.stack(V, 1).reshape(-1, 3), np.stack(N, 1).reshape(-1, 3), np.array(T)
    m.add(V, N, (T[None] + np.arange(k)[:, None, None] * 12).reshape(-1, 3), **{**THREAD, **kw})


def limb(m, pts, r, **kw):
    """A smooth arm of changing thickness through the points."""
    d = dense(pts, .006)
    m.tube(d, np.interp(np.linspace(0, 1, len(d)), np.linspace(0, 1, len(r)), r), **kw)


def rect(w, h, r, n=6):
    """Rounded rectangle, half sizes w and h, always the same number of points."""
    r = min(r, w * .99, h * .99)
    t = np.linspace(0, math.pi / 2, n)
    q = [np.stack([sx * (w - r) + r * np.cos(t + a), sy * (h - r) + r * np.sin(t + a)], -1) for sx, sy, a in ((1, 1, 0), (-1, 1, math.pi / 2), (-1, -1, math.pi), (1, -1, 1.5 * math.pi))]
    return np.concatenate(q)


def frame(m, w, h, r, prof, **kw):
    """Rings on a rounded rectangle facing +z; prof: (inset, z), from the outside in."""
    rows = [np.concatenate([rect(w - i, h - i, max(r - i, .0008)), np.full((24, 1), z)], 1) for i, z in prof]
    for (a, b), (p, q) in zip(zip(rows, rows[1:]), zip(prof, prof[1:])):
        c = unit(np.concatenate([(a[:, :2] + b[:, :2]) / 2, np.zeros((24, 1))], 1))
        o = c * (q[1] - p[1]) + A(0, 0, 1) * (q[0] - p[0])
        m.grid(np.stack([a, b]), closed_u=True, out=np.concatenate([o, o]), **kw)


def plate(m, w, h, r, z, **kw):
    q = rect(w, h, r)
    m.add(np.concatenate([np.concatenate([q, np.full((24, 1), z)], 1), [[0, 0, z]]]), np.repeat([[0, 0, 1.]], 25, 0), [[a, (a + 1) % 24, 24] for a in range(24)], **kw)


def button(m, x, y, w, h, z=0, r=.003, up=.004, **kw):
    s = Mesh()
    kw = kw or SOFT
    frame(s, w, h, r, [(0, 0), (0, up - .001), (.001, up)], **kw), plate(s, w - .001, h - .001, r - .001, up, **kw)
    m.put(s, lambda v, n: (v + A(x, y, z), n))


def put_at(m, s, at, tilt=0.0, yaw=0.0):
    """Places a part made at 0 facing +z: tilt leans its face upwards, yaw turns it to the driver's side."""
    c, q, e, g = math.cos(tilt), math.sin(tilt), math.cos(yaw), math.sin(yaw)
    def turn(v):
        y, z = v[:, 1] * c + v[:, 2] * q, -v[:, 1] * q + v[:, 2] * c
        return np.stack([v[:, 0] * e - z * g, y, v[:, 0] * g + z * e], -1)
    m.put(s, lambda v, n: (turn(v) + A(*at), turn(n)))


def seat(m, x0):
    """Sports seat: leather bolsters sewn to a cloth middle, over a hard shell; winged at the thighs, ribs, shoulders and head."""
    sp = np.array([(.10, .050), (.22, .038), (.38, .000), (.50, -.018), (.585, .010), (.635, .10), (.672, .24), (.705, .38), (.735, .52), (.765, .65), (.790, .765)])
    d = dense(sp, .006)
    V = len(d)
    s = np.linspace(0, 1, V)
    tan = unit(np.gradient(d, axis=0))
    nor = np.stack([-tan[:, 1], tan[:, 0]], -1)          # (z, y), towards the sitter
    nor = np.where((nor[:, :1] * -1 + nor[:, 1:]) < 0, -nor, nor)
    wid = spline([(0, .205), (.2, .225), (.42, .205), (.55, .215), (.70, .235), (.82, .200), (.90, .165), (1, .150)])(s)
    bol = spline([(0, .040), (.15, .075), (.35, .085), (.45, .060), (.58, .125), (.72, .135), (.80, .060), (.90, .095), (1, .070)])(s)
    U = np.linspace(-1, 1, 81)

    def skin(off, grow, pad):
        P = np.zeros((V, 81, 3))
        for j, u in enumerate(U):
            k = ease(.50, .93, abs(u))
            lift = bol * k - .020 * ease(.90, 1.0, abs(u)) * bol / .1
            sew = {'2': s * 40, '0': 0 * s + u * 19, '1': None, '3': s * 17, '4': 0 * s}[KIND]      # cross ribs, flutes, quilting, broad blocks, plain
            sew = np.minimum(np.abs(np.sin(s * 26 + u * 7)), np.abs(np.sin(s * 26 - u * 7))) if sew is None else np.abs(np.sin(sew))
            rib = pad * (1 - k) * .0075 * sew ** .45 * ease(.03, .10, s) * ease(.80, .74, s)
            seam = pad * .0055 * (np.exp(-((abs(u) - .55) / .016) ** 2) + np.exp(-((s - .47) / .005) ** 2) + np.exp(-((s - .815) / .005) ** 2))
            q = d + nor * (lift + rib - seam + off)[:, None]
            P[:, j] = np.stack([x0 + (wid + grow) * u * (1 - .10 * k * bol / .13), q[:, 1], q[:, 0]], -1)
        return P
    front, back = skin(.0, 0, 1), skin(-.030, .010, 0)
    toward = np.stack([0 * s, nor[:, 1], nor[:, 0]], -1)
    side = lambda n: np.repeat(toward[:, None], n, 1).reshape(-1, 3)
    for a, b, kw in ((0, 19, HIDE), (18, 63, INSERT), (62, 81, HIDE)):
        m.grid(front[:, a:b], out=side(b - a), **kw)
    m.grid(back, out=-side(81), **SHELL)
    for e in (15, 65):  # sewn along both sides of the middle
        stitch(m, front[4:-4, e] + toward[4:-4] * .0006, toward[4:-4])
    for a, b in ((front[:, 0], back[:, 0]), (front[:, -1], back[:, -1]), (front[0], back[0]), (front[-1], back[-1])):
        mid = (a + b) / 2
        o = unit(mid - np.array([x0, .25, .55]))
        m.grid(np.stack([a, mid + o * .008, b]), out=np.concatenate([o, o, o]), **SUEDE)
        m.tube(a[::4] + o[::4] * .002, .0028, seg=8, caps=False, **THREAD)       # piping
    Zb, yb = (.82, .886), .512
    if S.cab:
        Zb = (.800, .856)
    if S.buggy:  # to the bar behind the seats
        Zb, yb = (.715, .745), .47
    # belts: two over the shoulders through the shell, two at the hips
    f = lambda u, v: front[int(np.clip(v, 0, 1) * (V - 1)), int(np.clip((u + 1) / 2, 0, 1) * 80)]
    fn = lambda v: toward[int(v * (V - 1))]
    for e in (-1, 1):
        for z0 in (-.028, .028):    # rim of the slot in the shell
            m.box(f(0, .80) + A(e * .082 + z0, 0, 0) + fn(.8) * .002, (.004, .013, .004), .003, seg=2, **PIANO)
        vs = np.linspace(.80, .40, 24)
        body = np.array([f(0, v) + A(e * (.082 - .046 * (1 - (v - .40) / .40)), 0, 0) + fn(v) * .009 for v in vs])
        for _ in range(12):     # lies taut over the ribs of the cushion
            body[1:-1] = body[1:-1] * .4 + (body[:-2] + body[2:]) * .3
        ribbon(m, body, [fn(v) for v in vs], .024, **BELTS)
        far = dense([body[0], body[0] + A(0, .012, .03), (x0 + e * .082, .525, Zb[0]), (x0 + e * .085, yb, Zb[1])], .03)
        ribbon(m, far, np.repeat([[0., 1, .3]], len(far), 0), .024, **BELTS)
        m.box(body[6] + fn(.7) * .004, (.030, .012, .004), .002, seg=1, col=(.5, .5, .52), mat=(.3, 1, METAL))
        m.box(body[12] + fn(.6) * .003, (.026, .040, .003), .002, seg=1, move=lambda q, c=body[12]: q + A(0, 0, 1) * (q[:, 1:2] - c[1]) * .22, **SUEDE)
        ribbon(m, [f(e * .85, .40) + A(0, .005, 0), f(e * .5, .37) + A(0, .012, 0), f(e * .15, .36) + A(0, .008, 0)], [[0, 1, -.3]] * 3, .026, **BELTS)
    m.lathe([(.0, .030), (.012, .030), (.016, .026), (.017, .001)], 'y', f(0, .37) + A(0, .004, 0), 28, split=40, col=(.55, .55, .57), mat=(.25, 1, METAL))
    for e in (-1, 1):  # runners and brackets
        m.box((x0 + e * .20, -.115, .40), (.006, .075, .20), .003, seg=1, col=(.05, .05, .05), mat=(.4, .8, METAL))
        m.box((x0 + e * .17, -.198, .38), (.018, .012, .26), .004, seg=1, col=(.3, .3, .31), mat=(.4, 1, METAL))


# ---- the dash is built straight and then wrapped round the people in front of it
UPPER = {      # (z, y) from the windscreen to the lip
    '2': [(-.655, .398), (-.56, .410), (-.45, .4155), (-.37, .4140), (-.325, .4070), (-.303, .396), (-.294, .383), (-.295, .372), (-.304, .365), (-.316, .364)],
    '0': [(-.655, .398), (-.56, .408), (-.45, .4075), (-.38, .4000), (-.335, .388), (-.310, .377), (-.300, .369), (-.302, .363), (-.316, .361)],
    '1': [(-.655, .400), (-.50, .4115), (-.36, .4125), (-.290, .4095), (-.268, .403), (-.264, .394), (-.272, .387), (-.316, .386)],
    '3': [(-.655, .398), (-.50, .413), (-.36, .4165), (-.305, .4155), (-.286, .409), (-.280, .396), (-.280, .378), (-.288, .368), (-.316, .366)],
    '4': [(-.655, .398), (-.56, .404), (-.42, .4050), (-.345, .4010), (-.322, .394), (-.314, .382), (-.314, .372), (-.316, .366)]}[KIND]
LOWER = {
    '2': [(-.316, .298), (-.296, .295), (-.283, .286), (-.276, .268), (-.275, .245), (-.283, .205), (-.303, .155), (-.338, .108), (-.40, .055), (-.55, .030)],
    '0': [(-.316, .298), (-.284, .291), (-.262, .277), (-.257, .252), (-.268, .218), (-.298, .172), (-.345, .125), (-.41, .075), (-.55, .040)],
    '1': [(-.316, .300), (-.280, .298), (-.262, .288), (-.254, .265), (-.257, .235), (-.274, .195), (-.302, .150), (-.342, .108), (-.40, .060), (-.55, .030)],
    '3': [(-.316, .298), (-.290, .296), (-.276, .288), (-.272, .270), (-.274, .215), (-.282, .165), (-.302, .125), (-.345, .100), (-.40, .085), (-.55, .060)],
    '4': [(-.316, .300), (-.312, .280), (-.311, .240), (-.314, .212), (-.322, .202), (-.345, .198), (-.55, .190)]}[KIND]
LOWP = dense(LOWER, .004)
STACK = {
    '2': [(-.330, .297), (-.268, .293), (-.254, .284), (-.248, .268), (-.240, .235), (-.224, .190), (-.196, .148), (-.150, .118), (-.085, .102), (.00, .094), (.14, .092), (.30, .096), (.43, .098), (.462, .088), (.474, .060), (.476, -.10)],
    '0': [(-.330, .297), (-.252, .293), (-.238, .284), (-.231, .268), (-.216, .238), (-.190, .204), (-.145, .176), (-.085, .160), (.00, .150), (.14, .141), (.30, .136), (.43, .131), (.462, .120), (.474, .090), (.476, -.10)],
    '1': [(-.330, .297), (-.246, .294), (-.234, .286), (-.230, .270), (-.231, .235), (-.234, .195), (-.226, .160), (-.192, .131), (-.120, .113), (.00, .106), (.14, .105), (.30, .110), (.43, .110), (.462, .100), (.474, .070), (.476, -.10)],
    '3': [(-.330, .297), (-.262, .295), (-.250, .288), (-.246, .272), (-.243, .205), (-.236, .145), (-.212, .108), (-.155, .091), (-.05, .085), (.13, .085), (.205, .089), (.228, .118), (.250, .142), (.30, .149), (.44, .149), (.470, .138), (.480, .108), (.482, -.10)],
    '4': [(-.330, .297), (-.268, .293), (-.254, .284), (-.248, .268), (-.240, .235), (-.15, .070), (.43, .070), (.476, -.10)]}[KIND]
STACKP = dense(STACK, .005)
CX, CY, DIAL, DX = -.36, .440, .046, .080      # instruments: middle, radius of a dial, half the distance between the two; the same numbers are in cars_auto.py


def wrap(v, n):
    t = np.maximum(0, np.abs(v[:, 0]) - .40) / .30
    narrow = 1 - .14 * ease(-.34, -.58, v[:, 2])
    return np.stack([v[:, 0] * narrow, v[:, 1] - .012 * t ** 2, v[:, 2] + .050 * t ** 2 * ease(-.55, -.36, v[:, 2])], -1), n


def low_at(y):
    """Place (z) and lean of the lower dash's face at a height."""
    i = LOWP[:, 1] < .275
    y0, z0 = LOWP[i][::-1, 1], LOWP[i][::-1, 0]
    z = lambda q: float(np.interp(q, y0, z0))
    return z(y), math.atan2(z(y - .004) - z(y + .004), .008)


def stack_at(y):
    i = (STACKP[:, 1] < .280) & (STACKP[:, 0] < -.10)
    y0, z0 = STACKP[i][::-1, 1], STACKP[i][::-1, 0]
    z = lambda q: float(np.interp(q, y0, z0))
    return z(y), math.atan2(z(y - .004) - z(y + .004), .008)


def vent(m, at, w, h):
    """Air outlet: satin frame, slats across, fins behind them, a tab to aim it."""
    s = Mesh()
    frame(s, w, h, .009, [(0, -.012), (0, .0045), (.0012, .0058)], **SATINALU)
    frame(s, w - .0012, h - .0012, .008, [(0, .0058), (.0022, .0052)], **SATINALU)
    frame(s, w - .0034, h - .0034, .006, [(0, .0052), (.004, .001), (.0045, -.010)], **PIANO)
    plate(s, w - .004, h - .004, .005, -.009, col=(.003, .003, .003), mat=(.9, 0, PLAIN))
    for k in range(7):
        s.box((-w + 2 * w * (k + 1) / 8, 0, -.006), (.0008, h - .005, .003), .0004, seg=1, **SOFT)
    for k in range(3):
        y = (k - 1) * h * .56
        s.box((0, y, 0), (w - .0045, .0013, .0055), .0011, seg=2, move=lambda q: q - A(0, 1, 0) * q[:, 2:3] * .30, **SOFT)
    s.box((0, 0, .0052), (.0065, .0040, .0022), .0015, seg=2, **SATINALU)
    put_at(m, s, at)


def round_vent(m, at, r=.0295):
    """Turbine outlet: knurled ring, blades like an aircraft engine's, a satin hub."""
    s, q = Mesh(), Mesh()
    s.lathe([(-.012, r), (.004, r), (.0085, r - .0012), (.0100, r - .0030), (.0085, r - .0050), (-.004, r - .0062)], 'z', (0, 0, 0), 56, split=45, **SATINALU)
    s.lathe([(-.010, r - .0060), (-.010, .0005)], 'z', (0, 0, 0), 40, split=45, col=(.003, .003, .003), mat=(.9, 0, PLAIN))
    for k in range(9):
        a = k / 9 * 2 * math.pi
        d, n = A(math.cos(a), math.sin(a), 0), A(-math.sin(a), math.cos(a), 0)
        s.grid(np.stack([np.stack([d * t + n * (-.0035 - t * .10) + A(0, 0, -.006), d * t + n * (.0035 + t * .10) + A(0, 0, .0045)]) for t in (.006, r - .0062)]), out=A(0, 0, 1), **PIANO)
    s.lathe([(-.002, .0090), (.0055, .0086), (.0075, .0066), (.0080, .0005)], 'z', (0, 0, 0), 32, split=45, **SATINALU)
    q.put(s, lambda v, n: (v * A(1, K, 1), n / A(1, K, 1)))
    put_at(m, q, at)


def blade_vent(m, x0, x1, y, z):
    """One thin outlet running along the dash."""
    xs = np.linspace(x0, x1, max(8, int((x1 - x0) / .012)))      # in short pieces, so that it follows the bend of the dash
    row = lambda dy, dz: np.stack([xs, np.full(len(xs), y + dy), np.full(len(xs), z + dz)], -1)
    loop = resample(corners([(x0, y - .0125), (x1, y - .0125), (x1, y + .0125), (x0, y + .0125)], .006, .002), .010)
    m.tube(np.column_stack([loop[:, 0], loop[:, 1], np.full(len(loop), z + .0015)]), .0024, closed=True, seg=10, **SATINALU)
    m.grid(np.stack([row(-.0115, -.001), row(.0115, -.001)]), out=A(0, 0, 1), col=(.003, .003, .003), mat=(.9, 0, PLAIN))
    for x in xs[1:-1:2]:
        m.box((x, y, z + .0005), (.0008, .0105, .0015), .0004, seg=1, **SOFT)
    m.tube(row(0, .0022), .0014, seg=8, **SATINALU)


def toggle(m, x, y, up=True, guard=False):
    """Metal switch with its nut; guarded ones sit under a red flap."""
    m.lathe([(0, .0072), (.0024, .0070), (.0030, .0056), (.0052, .0048), (.0054, .0010)], 'z', (x, y, 0), 6 if guard else 20, split=30, **SATINALU)
    e = 1 if up else -1
    m.tube([(x, y, .004), (x, y + e * .0065, .017)], .0021, seg=10, **SATINALU)
    m.lathe([(-.003, .0010), (-.002, .0028), (.0015, .0030), (.003, .0008)], 'z', (x, y + e * .0068, .0175), 14, split=60, **SATINALU)
    if guard:
        for q in (-1, 1):
            m.box((x + q * .0085, y + .003, .010), (.0009, .0140, .0100), .0008, seg=1, col=(.40, .012, .010), mat=(.35, 0, PLAIN))
        m.box((x, y + .0165, .012), (.0090, .0010, .0115), .0008, seg=1, col=(.40, .012, .010), mat=(.35, 0, PLAIN))


def knob(m, at, r, tilt, label=None, ring=SATINALU):
    s = Mesh()
    q = Mesh()
    s.lathe([(0, r + .004), (.0015, r + .004), (.002, r + .001)], 'z', (0, 0, 0), 48, split=40, **PIANO)
    s.lathe([(0, r), (.014, r - .0008), (.0158, r - .0022), (.0160, r - .0040)], 'z', (0, 0, 0), 48, split=45, **ring)
    s.lathe([(.0160, r - .0038), (.0150, r - .0048), (.0150, .0005)], 'z', (0, 0, 0), 48, split=40, **PIANO)
    for k in range(32):  # knurling
        a = k / 32 * 2 * math.pi
        s.tube([(r * math.cos(a), r * math.sin(a), .003), ((r - .0006) * math.cos(a), (r - .0006) * math.sin(a), .013)], .0009, seg=4, **ring)
    if label:
        text(s, label, r * .72, (0, 0, .0153), (.075, .080, .085), 1)
    else:
        s.box((0, r * .58, .0153), (.0009, r * .22, .0004), .0003, seg=1, col=(.7, .7, .7), mat=(.5, 0, PLAIN))
    q.put(s, lambda v, n: (v * A(1, K, 1), n / A(1, K, 1)))
    put_at(m, q, at, tilt)


def dial(m, x, y, k, kind, bezel=True, hub=True):
    """Figures and rim of one instrument; x, y from the middle of the cluster, k its size. The needle and marks are drawn by the game."""
    s, D = Mesh(), DIAL * k
    if bezel:
        s.lathe([(-.001, D + .0045), (.0045, D + .0040), (.0060, D + .0026), (.0050, D + .0012), (.0008, D)], 'z', (0, 0, 0), 72, split=70, **SATINALU)
    if hub:
        s.lathe([(.001, .0085 * k), (.0050, .0078 * k), (.0062, .0062 * k), (.0062, .0005)], 'z', (0, 0, 0), 32, split=40, **PIANO)
        s.lathe([(.0061, .0062 * k), (.0066, .0058 * k), (.0061, .0053 * k)], 'z', (0, 0, 0), 32, split=80, **SATINALU)
    small = k < .8
    for i in range(0, 9 if kind == 0 else 7, 2 if small else 1):
        t = -2.2 + 4.4 * i / (8 if kind == 0 else 6)
        text(s, str(i if kind == 0 else i * 40), (.0125 * k + .001 if small else .0118 * k) if kind == 0 else .0098 * k + (.0012 if small else 0), (math.sin(t) * D * (.64 if kind == 0 else .61), math.cos(t) * D * .64, .0006), (.17, .175, .18) if kind or i < 7 else (.22, .02, .012), 1)
    text(s, 'x1000' if kind == 0 else 'km/h', .0072, (0, -D * (.40 if kind == 0 else .46), .0006), (.10, .105, .11), 1)
    m.put(s, lambda v, n: (v * A(1, K, 1) + A(CX + x, CY + y * K, -.2985), n / A(1, K, 1)))


def face(m, x, y, w, h, r, style, z=-.2985):
    s = Mesh()
    plate(s, w, h, r, 0, col=(0, 0, 0), mat=(K, style, SCREEN))
    m.put(s, lambda v, n: (v + A(CX + x, CY + y, z), n))


def label(m, t, size, x, y, z=-.2979, c=(.10, .105, .11)):
    text(m, t, size, (CX + x, CY + y * K, z), c)


def pods(m):
    """Three round instruments in barrels of their own: revs in the middle, speed to the left, gear to the right."""
    for x, y, r in ((0, 0, .0560), (-.104, -.006, .0345), (.104, -.006, .0345)):
        s = Mesh()
        s.lathe([(-.115, r * .45), (-.095, r * .80), (-.055, r + .003), (.020, r + .0060), (.0440, r + .0066), (.0475, r + .0050), (.0480, r + .0030), (.0455, r + .0012), (.000, r)], 'z', (0, 0, 0), 72, split=50, **HIDE)
        s.lathe([(.0462, r + .0050), (.0492, r + .0040), (.0490, r + .0020), (.0462, r + .0012)], 'z', (0, 0, 0), 72, split=70, **SATINALU)
        k = np.linspace(0, 2 * math.pi, 48, endpoint=False)
        s.add(np.concatenate([np.stack([r * np.cos(k), r * np.sin(k), 0 * k], -1), [[0, 0, 0]]]), np.repeat([[0, 0, 1.]], 49, 0), [[i, (i + 1) % 48, 48] for i in range(48)], col=(0, 0, 0), mat=(K, 1, SCREEN))
        m.put(s, lambda v, n: (v * A(1, K, 1) + A(CX + x, CY + y * K, -.2985), n / A(1, K, 1)))
        m.box((CX + x, .396, -.325), (r * .55, .022, .050), .006, **SOFT)
    dial(m, 0, 0, 1.13, 0, False), dial(m, -.104, -.006, .66, 1, False)
    label(m, 'GEAR', .0068, .104, -.028)


def slab(out):
    """Flat glass screen standing free on the dash; with 'panel' it runs on to the middle and carries the map too."""
    m = Mesh()
    x0, x1 = -.155, (.495 if LOOK['screen'] == 'panel' else .155)
    s, w = Mesh(), (x1 - x0) / 2
    s.box((0, 0, -.0085), (w, .0530, .0065), .006, **SOFT)
    frame(s, w, .0530, .010, [(0, -.004), (0, .0006), (.0010, .0015)], **SATINALU)
    plate(s, w - .001, .0520, .009, .0013, **PIANO)
    m.put(s, lambda v, n: (v + A(CX + (x0 + x1) / 2, CY, -.3000), n))
    face(m, 0, 0, .148, .0500, .008, 2)
    for i in range(9):
        label(m, str(i), .0078, -.130 + .260 * i / 8, .0165, c=(.17, .175, .18) if i < 7 else (.22, .02, .012))
    label(m, 'km/h', .0082, -.082, -.0375), label(m, 'GEAR', .0082, .098, -.0375), label(m, 'x1000 r/min', .0064, 0, .0395)
    for x in ((-.08, .08) if x1 < .2 else (-.08, .16, .40)):
        m.box((CX + x, .394, -.318), (.030, .020, .010), .005, **SATINALU)
    if x1 > .2:
        q = Mesh()
        map_face(q)
        m.put(q, lambda v, n: (v + A(.022, CY, -.2992), n))
    out.put(m, lambda v, n: (v + A(0, 0, .044), n))       # in front of the lip, so all of it can be seen


def boxy(m):
    """Square-cut housing with a deep rim: big speedometer, revs as a column beside it, gear on the other side."""
    lo = .384
    ring = lambda w, hi, r, z: np.concatenate([rect(w, (hi - lo) / 2, r) + A(CX, (hi + lo) / 2), np.full((24, 1), z)], 1)
    rows = [ring(w, hi, r, z) for z, w, hi, r in ((-.56, .125, .405, .008), (-.50, .145, .432, .012), (-.43, .157, .466, .012), (-.36, .163, .491, .012), (-.29, .165, .5020, .012), (-.240, .166, .5045, .012), (-.2365, .164, .5025, .011), (-.2375, .159, .4975, .009), (-.2990, .153, .4955, .006))]
    m.grid(np.stack(rows[:7]), closed_u=True, out=lambda q: q - A(CX, .44, 0) - q * A(0, 0, 1), **PADDED)
    m.grid(np.stack(rows[6:]), closed_u=True, out=lambda q: A(CX, .44, 0) - q * A(1, 1, 0) + A(0, 0, .02), **SOFT)
    m.box((CX, .378, -.275), (.160, .012, .034), .006, **HIDE)
    face(m, 0, .001, .1535, .0560, .006, 3)
    dial(m, 0, 0, 1.10, 1)
    label(m, 'RPM', .0082, -.108, -.0440), label(m, 'GEAR', .0082, .108, -.0300)
    for i in range(0, 9, 2):
        label(m, str(i), .0080, -.126, -.034 + .070 * i / 8, c=(.17, .175, .18) if i < 7 else (.22, .02, .012))
    for x in (-.1, .1):
        stitch(m, [(CX + x - .055, .5026, -.262), (CX + x + .055, .5026, -.262)], A(0, 1, 0))


def racer(m):
    """Competition display: a small machined box on brackets with coloured keys down its sides."""
    s = Mesh()
    s.box((0, 0, -.016), (.104, .050, .015), .006, **SHELL)
    frame(s, .080, .0455, .006, [(0, -.002), (0, .0032), (.0012, .0044), (.0030, .0032), (.0032, .000)], **SATINALU)
    for i, c in enumerate(((.40, .012, .010), (.02, .26, .05), (.42, .20, .01), (.03, .11, .42), (.34, .34, .35), (.40, .012, .010))):
        x, y = (-1 if i < 3 else 1) * .0915, (1 - i % 3) * .028
        s.lathe([(-.002, .0088), (.0012, .0086), (.0016, .0070)], 'z', (x, y, 0), 24, split=40, **SATINALU)
        s.lathe([(.0010, .0068), (.0042, .0062), (.0050, .0045), (.0050, .0005)], 'z', (x, y, 0), 24, split=50, col=c, mat=(.35, 0, PLAIN))
    for x in (-.099, .099):
        for y in (-.045, .045):
            s.lathe([(-.002, .0032), (.0010, .0030), (.0012, .0005)], 'z', (x, y, 0), 6, split=30, **SATINALU)
    m.put(s, lambda v, n: (v + A(CX, CY, -.2985), n))
    face(m, 0, 0, .0785, .0440, .004, 4, -.2982)
    label(m, 'km/h', .0062, .052, -.0290), label(m, 'GEAR', .0062, -.052, -.0290), label(m, 'TSD', .0100, -.052, -.008, c=(.13, .050, .008))
    for e in (-1, 1):
        m.box((CX + e * .060, .400, -.322), (.007, .040, .007), .002, seg=1, **SATINALU)


def cluster(m):
    """Instruments. Needles, bars, revs, speed and gear are drawn by the game on the face (material SCREEN); the second number of its material says which set."""
    if LOOK['cluster'] != 'twin':
        return {'mono': pods, 'square': boxy, 'race': racer, 'glass': slab}[LOOK['cluster']](m)
    def arch(w, h, z, lo, n=48):
        t = np.linspace(0, math.pi, n)
        return np.stack([CX + w * np.sign(np.cos(t)) * np.abs(np.cos(t)) ** .50, lo + (h - lo) * np.abs(np.sin(t)) ** .55, np.full(n, z)], -1)
    secs = np.array([arch(w, h, z, lo) for z, w, h, lo in ((-.56, .120, .404, .385), (-.50, .142, .432, .385), (-.43, .156, .466, .385), (-.36, .163, .491, .385), (-.29, .166, .5030, .384), (-.243, .167, .5065, .384))])
    m.grid(secs, out=lambda q: q - A(CX, .36, 0) * A(1, 1, 0) - q * A(0, 0, 1), **PADDED)
    a, b = arch(.167, .5065, -.243, .384), arch(.1585, .4990, -.243, .386)
    o = unit(a - A(CX, .42, -.243))
    m.grid(np.stack([a, a + A(0, 0, .0045) - o * .001, (a + b) / 2 + A(0, 0, .0068), b + A(0, 0, .0045) + o * .001, b]), out=A(0, 0, 1), **HIDE)
    m.grid(np.stack([b, arch(.1575, .4985, -.27, .386), arch(.150, .4975, -.2995, .388)]), out=lambda q: A(CX, .42, 0) - q * A(1, 1, 0), **SOFT)
    c = arch(.167, .5055, -.262, .384)[3:-3]
    stitch(m, c + unit(c - A(CX, .40, -.262)) * .0004, unit(c - A(CX, .40, -.262)))
    # face
    e = arch(.150, .4975, -.2985, .388)
    foot = e * A(1, 0, 1) + A(0, .388, 0)
    m.grid(np.stack([foot, e]), out=A(0, 0, 1), col=(0, 0, 0), mat=(K, 0, SCREEN))
    # apron joining it to the dash
    x = np.linspace(-.167, .167, 40)
    m.grid(np.stack([np.stack([CX + x, np.full(40, y), np.full(40, z)], -1) for y, z in ((.389, -.299), (.3885, -.262), (.386, -.2475), (.380, -.243), (.372, -.248), (.366, -.262), (.364, -.300))]), out=A(0, 0, 1), **HIDE)
    dial(m, -DX, 0, 1, 0), dial(m, DX, 0, 1, 1)
    text(m, 'km/h', .0072, (CX, CY - .031 * K, -.2979), (.10, .105, .11))


def flat_at(s, z):
    return lambda x0, y0, x1, y1, c: s.add([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], [[0, 0, 1]] * 4, [[0, 1, 2], [0, 2, 3]], **GLOW(*c))


def tall_face(s):
    """Upright screen: the route above, four readings below."""
    z = .0020
    flat = flat_at(s, z)
    flat(-.062, -.014, .062, .068, (.0040, .0085, .0060))
    text(s, 'STAGE MAP', .0092, (-.024, .0765, z), (.11, .115, .12)), text(s, 'TSD', .0100, (.049, .0765, z), (.13, .050, .008))
    for q, r, c in (([(-.060, .010), (-.030, .022), (.010, .004), (.060, .016)], .0007, (.012, .022, .016)), ([(-.040, .066), (-.022, .036), (-.034, -.012)], .0007, (.012, .022, .016)), ([(.010, -.012), (.004, .012), (-.014, .026), (.004, .042), (.030, .046), (.038, .066)], .0017, (.16, .062, .008))):
        d = dense([(x, y, z) for x, y in q], .003)
        t = unit(np.gradient(d, axis=0))
        b = np.stack([-t[:, 1], t[:, 0], 0 * t[:, 0]], -1) * r
        s.grid(np.stack([d - b, d + b]) + A(0, 0, .0003), out=A(0, 0, 1), **GLOW(*c))
    s.add([A(.0045 + p[0], .008 + p[1], z + .0006) for p in ((0, 0), (-.0060, -.0030), (-.0010, .0120), (.0055, -.0020))], [[0, 0, 1]] * 4, [[0, 1, 2], [0, 2, 3]], **GLOW(.05, .13, .20))
    for i, (a, b) in enumerate((('OIL', '96°'), ('WATER', '88°'), ('BOOST', '1.4'), ('VOLT', '13.8'))):
        x, y = -.0318 + (i % 2) * .0636, -.036 - (i // 2) * .033
        flat(x - .0300, y - .0145, x + .0300, y + .0155, (.0055, .0062, .0072))
        text(s, a, .0078, (x - .014, y, z + .0003), (.10, .105, .11)), text(s, b, .0150, (x + .012, y - .0005, z + .0003), (.17, .175, .18))


def display(m):
    kind = LOOK['screen']
    if kind == 'tablet':
        s, w, h = Mesh(), .108, .050
        s.box((0, 0, -.009), (w, h, .007), .006, **SOFT)
        frame(s, w, h, .008, [(0, -.004), (0, .0008), (.0010, .0018)], **SATINALU)
        plate(s, w - .001, h - .001, .007, .0016, col=(.004, .005, .006), mat=(.10, 0, PLAIN))
        map_face(s), put_at(m, s, (0, .418 if KIND not in '13' else .422, -.288 if KIND not in '13' else -.246), .10, -.10)
    elif kind == 'portrait':
        s, w, h = Mesh(), .070, .090
        s.box((0, 0, -.010), (w, h, .008), .007, **SOFT)
        frame(s, w, h, .009, [(0, -.004), (0, .0008), (.0010, .0018)], **SATINALU)
        plate(s, w - .001, h - .001, .008, .0016, col=(.004, .005, .006), mat=(.10, 0, PLAIN))
        tall_face(s), put_at(m, s, (0, .355, -.236), .16, -.12)
    elif kind == 'gauges':      # three clocks on the pad, turned to the driver
        for i, (a, b, v) in enumerate((('OIL', '°C', -.3), ('WATER', '°C', .1), ('BOOST', 'BAR', -.9))):
            s, q, r = Mesh(), Mesh(), .0285
            s.lathe([(-.060, r * .5), (-.045, r * .85), (-.020, r + .003), (.010, r + .0038), (.0125, r + .0026), (.0125, r + .0006), (.001, r - .0004)], 'z', (0, 0, 0), 56, split=50, **HIDE)
            s.lathe([(.0118, r + .0024), (.0138, r + .0014), (.0122, r)], 'z', (0, 0, 0), 56, split=70, **SATINALU)
            s.lathe([(.0010, r), (.0010, .0005)], 'z', (0, 0, 0), 56, split=50, col=(.005, .005, .006), mat=(.35, 0, PLAIN))
            for k in range(11):
                t = -2.2 + .44 * k
                d = A(math.sin(t), math.cos(t), 0)
                s.tube([d * r * (.76 if k % 5 else .68) + A(0, 0, .0016), d * r * .92 + A(0, 0, .0016)], .0005 if k % 5 else .0008, seg=4, **GLOW(*((.17, .175, .18) if k < 9 else (.24, .02, .012))))
            text(s, a, .0075, (0, -r * .42, .0014), (.14, .145, .15), 1), text(s, b, .0058, (0, -r * .72, .0014), (.08, .084, .09), 1)
            d = A(math.sin(v), math.cos(v), 0)
            s.tube([d * -.005 + A(0, 0, .0030), d * r * .80 + A(0, 0, .0030)], [.0011, .0005], seg=6, **GLOW(.42, .05, .01))
            s.lathe([(.0015, .0045), (.0045, .0040), (.0050, .0005)], 'z', (0, 0, 0), 20, split=50, **PIANO)
            q.put(s, lambda v_, n: (v_ * A(1, K, 1), n / A(1, K, 1)))
            put_at(m, q, ((i - 1) * .068, .4375, -.336), .10, -.16)
        m.box((0, .408, -.350), (.100, .010, .030), .007, **HIDE)
    elif kind == 'radio':       # plain set in the strip
        s = Mesh()
        s.box((0, 0, -.010), (.106, .0300, .012), .004, **SOFT)
        frame(s, .106, .0300, .005, [(0, 0), (0, .0026), (.0014, .0034), (.0030, .0024)], **SATINALU)
        plate(s, .046, .0125, .002, .0030, col=(.010, .0055, .002), mat=(.15, 0, PLAIN))
        text(s, '98.4', .0190, (-.010, -.0005, .0034), (.30, .115, .012)), text(s, 'FM', .0085, (.030, .003, .0034), (.18, .07, .008))
        for i in range(6):
            button(s, -.0375 + i * .0150, -.0205, .0062, .0040, .0022, .0015, .003)
        s.box((0, .0205, .0030), (.040, .0014, .0006), .0004, seg=1, **PIANO)
        put_at(m, s, (0, .331, -.302))
        for e in (-1, 1):
            knob(m, (e * .076, .331, -.2990), .0165, 0)


def map_face(s):
    """What the wide screen shows: route on the left, the engine's health on the right."""
    z = .0020
    flat = flat_at(s, z)
    flat(-.100, -.042, .006, .030, (.0040, .0085, .0060))
    text(s, 'STAGE MAP', .0084, (-.072, .0385, z), (.11, .115, .12))
    text(s, 'TSD', .0096, (.086, .0365, z), (.13, .050, .008))
    flat(-.100, .0318, .100, .0323, (.02, .021, .023))
    for q, r, c in (([(-.098, -.020), (-.07, -.012), (-.035, -.030), (.004, -.022)], .0006, (.012, .022, .016)), ([(-.075, .028), (-.060, .004), (-.066, -.040)], .0006, (.012, .022, .016)),
                    ([(-.030, -.040), (-.034, -.018), (-.050, -.004), (-.040, .010), (-.018, .014), (-.010, .027)], .0014, (.16, .062, .008))):
        d = dense([(x, y, z) for x, y in q], .003)
        t = unit(np.gradient(d, axis=0))
        b = np.stack([-t[:, 1], t[:, 0], 0 * t[:, 0]], -1) * r
        s.grid(np.stack([d - b, d + b]) + A(0, 0, .0003), out=A(0, 0, 1), **GLOW(*c))
    s.add([(-.0335, -.022, z + .0006), (-.0385, -.0245, z + .0006), (-.0340, -.012, z + .0006), (-.0295, -.0245, z + .0006)], [[0, 0, 1]] * 4, [[0, 1, 2], [0, 2, 3]], **GLOW(.05, .13, .20))
    for i, (a, b) in enumerate((('OIL', '96°'), ('WATER', '88°'), ('BOOST', '1.4'), ('VOLT', '13.8'))):
        x, y = .032 + (i % 2) * .046, .010 - (i // 2) * .037
        flat(x - .0205, y - .015, x + .0205, y + .018, (.0055, .0062, .0072))
        text(s, a, .0078, (x, y + .0105, z + .0003), (.10, .105, .11)), text(s, b, .0150, (x, y - .0050, z + .0003), (.17, .175, .18))


def lever(m, at, lean=0.0):
    """Gear selector by kind, standing on the console at a point."""
    kind, (x, y0, z) = LOOK['lever'], at
    if kind == 'gaiter':
        m.lathe([(0, .056), (.0035, .055), (.0045, .052)], 'y', (x, y0 + .001, z), 48, split=40, **SATINALU)
        folds = [(.003 + .006 * i, .052 - .0068 * i + (.0022 if i % 2 else -.0012)) for i in range(7)] + [(.050, .0085)]
        m.lathe(folds, 'y', (x, y0 + .001, z), 48, split=120, **HIDE)
        m.tube([(x, y0 + .04, z), (x - .004, y0 + .150, z + .016)], .0062, seg=14, **SATINALU)
        c = (x - .005, y0 + .172, z + .018)
        m.lathe([(-.034, .0085), (-.028, .0130), (-.010, .0205), (.006, .0235), (.018, .0205), (.0245, .0130), (.0262, .0110)], 'y', c, 36, split=70, **HIDE)
        m.lathe([(.0258, .0125), (.0272, .0110), (.0268, .0005)], 'y', c, 36, split=50, **SATINALU)
        m.lathe([(-.036, .0095), (-.030, .0110), (-.026, .0140)], 'y', c, 32, split=50, **SATINALU)
    elif kind == 'ball':        # open metal gate, thin stick, polished ball
        m.box((x, y0 + .001, z), (.044, .003, .052), .003, **SATINALU)
        for e in (-1, 0, 1):
            m.box((x + e * .021, y0 + .0036, z), (.0040, .0012, .036), .0008, seg=1, **PIANO)
        m.box((x, y0 + .0036, z), (.025, .0012, .0040), .0008, seg=1, **PIANO)
        m.tube([(x, y0, z), (x - .003, y0 + .125, z + .012)], .0052, seg=14, **SATINALU)
        t = np.linspace(-1.35, 1.57, 14)
        m.lathe([(.0225 * math.sin(a), max(.0225 * math.cos(a), .0004)) for a in t], 'y', (x - .004, y0 + .142, z + .014), 40, split=60, **SATINALU)
        m.lathe([(.0200, .0125), (.0215, .0110), (.0227, .0060), (.0231, .0005)], 'y', (x - .004, y0 + .1425, z + .014), 30, split=60, col=(.36, .012, .010), mat=(.28, 0, PLAIN))
    elif kind == 'seq':         # tall sequential stick with a pistol grip, beside the wheel
        m.box((x, y0 + .012, z), (.024, .016, .050), .005, **SATINALU)
        for e in (-1, 1):
            m.lathe([(0, .0060), (.0030, .0058), (.0034, .0005)], 'x', (x + e * .0238, y0 + .014, z), 16, split=40, flip=e < 0, **PIANO)
        limb(m, [(x, y0 + .010, z), (x - .006, y0 + .130, z + .004), (x - .012, y0 + .215, z - .012)], [.0105, .0085, .0080], seg=16, **SHELL)
        limb(m, [(x - .0115, y0 + .205, z - .011), (x - .015, y0 + .245, z - .017), (x - .018, y0 + .292, z - .026)], [.0130, .0172, .0150], seg=20, **HIDE)
        m.lathe([(0, .0155), (.004, .0150), (.008, .0110), (.009, .0005)], 'y', (x - .0182, y0 + .290, z - .0262), 28, split=50, col=(.36, .012, .010), mat=(.28, 0, PLAIN))
    elif kind == 'dial':        # turning selector, knurled, with its letters beside it
        m.lathe([(0, .046), (.003, .0455), (.0042, .043)], 'y', (x, y0, z), 56, split=40, **SATINALU)
        m.lathe([(.003, .0360), (.028, .0345), (.0315, .0325), (.0325, .0290)], 'y', (x, y0, z), 56, split=40, **SATINALU)
        m.lathe([(.0322, .0292), (.0310, .0270), (.0305, .0005)], 'y', (x, y0, z), 48, split=40, **PIANO)
        for k in range(44):
            a = k / 44 * 2 * math.pi
            m.tube([(x + .0358 * math.cos(a), y0 + .006, z + .0358 * math.sin(a)), (x + .0347 * math.cos(a), y0 + .026, z + .0347 * math.sin(a))], .0010, seg=4, **SATINALU)
        for k, t in enumerate('PRND'):
            q = Mesh()
            text(q, t, .0105, (0, 0, 0), (.42, .05, .01) if t == 'D' else (.10, .105, .11), 1)
            m.put(q, lambda v, n, k=k: (np.stack([v[:, 0] + x - .024 + k * .016, 0 * v[:, 1] + y0 + .0022, z + .062 - v[:, 1]], -1), n[:, [0, 2, 1]]))
    else:                       # truck: thick bent lever with a T grip
        m.box((x, y0 + .004, z), (.040, .006, .075), .005, **PIANO)
        frame_ = [(x - .036, y0 + .010, z - .070), (x + .036, y0 + .010, z - .070), (x + .036, y0 + .010, z + .070), (x - .036, y0 + .010, z + .070)]
        m.tube(resample(corners([(a, c) for a, b, c in frame_], .006, .002), .004)[:, [0, 0, 1]] * A(1, 0, 1) + A(0, y0 + .010, 0), .0018, closed=True, seg=8, **SATINALU)
        limb(m, [(x, y0 + .006, z - .01), (x, y0 + .085, z - .006), (x - .006, y0 + .150, z + .012)], [.0125, .0098, .0098], seg=18, **SATINALU)
        limb(m, [(x - .052, y0 + .158, z + .012), (x - .008, y0 + .163, z + .014), (x + .042, y0 + .158, z + .012)], [.0135, .0172, .0145], seg=20, **HIDE)
        m.lathe([(0, .0132), (.003, .0128), (.005, .0090), (.0055, .0005)], 'x', (x + .041, y0 + .158, z + .012), 24, split=50, **SATINALU)


def handbrake(m, x, y, z):
    p = [(x, y - .01, z), (x, y + .055, z - .045), (x, y + .200, z - .065)]
    m.tube(p, .0085, seg=14, bend=.05, **SATINALU)
    m.tube([A(*p[2]) * .55 + A(*p[1]) * .45, A(*p[2]) + A(0, .022, -.003)], .0155, seg=18, **HIDE)
    m.lathe([(0, .0150), (.003, .0148), (.006, .010), (.007, .0005)], 'y', A(*p[2]) + A(0, .020, -.003), 24, split=50, **SATINALU)
    m.box((x, y + .001, z - .010), (.020, .004, .040), .003, **SOFT)


def tunnel_box(m):
    """Buggy: nothing but a riveted sheet-metal box between the seats with the levers and switches on it."""
    m.box((0, -.010, .10), (.082, .080, .360), .010, **STRIP)
    m.box((0, .0705, .10), (.070, .0015, .345), .001, seg=1, **SHELL)
    for e in (-1, 1):
        for k in range(12):
            m.lathe([(-.001, .0042), (.0012, .0036), (.0022, .0005)], 'y', (e * .0755, .0700, -.225 + k * .059), 12, split=60, **SATINALU)
    lever(m, (-.022, .072, -.12)), handbrake(m, .040, .072, .03)
    s, q = Mesh(), Mesh()
    for i in range(4):
        toggle(s, -.045 + i * .030, 0, i % 2 == 0)
    q.put(s, lambda v, n: (np.stack([v[:, 0], v[:, 2] + .0722, .165 - v[:, 1]], -1), n[:, [0, 2, 1]] * A(1, 1, -1)))
    m.put(q)
    m.lathe([(0, .024), (.006, .023), (.018, .020), (.022, .016), (.023, .0005)], 'y', (0, .072, .245), 10, split=30, col=(.42, .20, .01), mat=(.4, 0, PLAIN))      # brake balance


def climate(m):
    """Heating controls down the face of the console: each kind of car has its own."""
    if KIND == '2':
        z, a = stack_at(.254)
        for x, lab in ((-.084, '21'), (0, None), (.084, '21')):
            knob(m, (x, .254, z + .002), .0215, a, lab)
    elif KIND == '0':       # row of metal switches, one guarded, over two large dials
        z, a = stack_at(.258)
        s = Mesh()
        for i in range(5):
            toggle(s, (i - 2) * .036, 0, i % 2 == 0, i == 2)
        put_at(m, s, (0, .256, z + .002), a)
        z, a = stack_at(.214)
        for e in (-1, 1):
            knob(m, (e * .054, .213, z + .002), .0225, a, '21')
        return
    elif KIND == '1':       # touch glass: temperatures and fan, a slim row of keys under it
        z, a = stack_at(.246)
        s = Mesh()
        frame(s, .112, .0165, .006, [(0, -.003), (0, .0012), (.0010, .0020)], **SATINALU), plate(s, .111, .0155, .005, .0018, **PIANO)
        for t, x, c, q in (('21.5', -.080, (.17, .175, .18), .0165), ('21.5', .080, (.17, .175, .18), .0165), ('AUTO', 0, (.30, .115, .012), .0105)):
            text(s, t, q, (x, 0, .0022), c)
        for i in range(5):
            s.box(((i - 2) * .007, -.0105, .0022), (.0024, .0010, .0002), .0001, seg=1, **GLOW(*((.17, .175, .18) if i < 3 else (.03, .031, .033))))
        put_at(m, s, (0, .246, z + .003), a)
    elif KIND == '3':       # three big rubber knobs to be turned with gloves on
        z, a = stack_at(.226)
        for x, lab in ((-.098, 'HOT'), (0, 'FAN'), (.098, '4x4')):
            knob(m, (x, .222, z + .002), .0290, a, None, SOFT)
            s = Mesh()
            text(s, lab, .0098, (0, 0, 0), (.14, .145, .15)), put_at(m, s, (x, .2600, stack_at(.2600)[0] + .0030), stack_at(.26)[1])
    y = {'2': .204, '1': .204, '3': .166}[KIND]
    z, a = stack_at(y)
    s_ = Mesh()
    for i in range(7):
        x = (i - 3) * .0290
        if i == 3:
            button(s_, x, 0, .0125, .0085 * K, col=(.25, .010, .008), mat=(.35, 0, PLAIN))
            tri = [A(math.sin(q), math.cos(q)) * .0055 for q in (0, 2.094, 4.189)]
            for p, q in zip(tri, tri[1:] + tri[:1]):
                s_.tube([(x + p[0], p[1] * K - .001, .0042), (x + q[0], q[1] * K - .001, .0042)], .0005, seg=4, **GLOW(.16, .02, .012))
        else:
            button(s_, x, 0, .0125, .0085 * K)
            s_.box((x, .0010, .0042), (.0045, .0006, .0003), .0002, seg=1, col=(.55, .55, .55), mat=(.6, 0, PLAIN))
            if i in (1, 5):
                s_.box((x, -.0045 * K, .0042), (.0035, .0007, .0003), .0002, seg=1, **GLOW(.18, .07, .01))
    put_at(m, s_, (0, y, z + .0018), a)


def console(m):
    if KIND == '4':
        return tunnel_box(m)
    """Centre stack and console: one sweep down the dash and back between the seats, with a glossy inlay."""
    n = len(STACKP)
    t = unit(np.gradient(STACKP, axis=0))
    nn = np.stack([-t[:, 1], t[:, 0]], -1)
    nn = np.where((nn[:, :1] + nn[:, 1:]) < 0, -nn, nn)
    s = np.linspace(0, 1, n)
    W0, W1 = {'2': (.132, .096), '0': (.122, .100), '1': (.140, .108), '3': (.158, .116)}[KIND]
    w = W0 - (W0 - W1) * ease(.10, .48, s)

    def slab(i0, i1, grow, off, deep, r, **kw):
        a = np.linspace(0, math.pi / 2, 7)
        prof = [(-1, 0, -deep)] + [(-1, r * (1 - math.cos(q)), -r * (1 - math.sin(q))) for q in a] + [(0, 0, 0)] + [(1, r * (1 - math.cos(q)), -r * (1 - math.sin(q))) for q in a[::-1]] + [(1, 0, -deep)]
        P = np.stack([np.stack([e * (w[i0:i1] + grow - i) if e else 0 * w[i0:i1], STACKP[i0:i1, 1] + nn[i0:i1, 1] * (off + d), STACKP[i0:i1, 0] + nn[i0:i1, 0] * (off + d)], -1) for e, i, d in prof], 1)
        out = np.stack([np.stack([np.full(i1 - i0, e * (1. if i < r * .5 else .2)), nn[i0:i1, 1], nn[i0:i1, 0]], -1) for e, i, d in prof], 1).reshape(-1, 3)
        m.grid(P, out=out, **kw)
    slab(0, n, 0, 0, .16, .014, **LOW)
    k = lambda z, y=None: int(np.argmin(np.abs(STACKP[:, 0] - z) + (0 if y is None else np.abs(STACKP[:, 1] - y))))
    zt, yt = float(STACKP[int(np.argmin(np.abs(STACKP[:, 1] - .272)))][0]), .272
    back = {'2': .235, '0': .215, '1': .250, '3': .190}[KIND]        # where the arm rest begins
    ib = int(np.argmin(np.abs(STACKP[:, 0] - back) + (STACKP[:, 1] < .06) * 9))
    it = k(zt, yt)
    slab(it, ib, -.012, .0016, .006, .003, **({'2': STRIP if STRIP['mat'][2] == CARBON else PIANO, '0': CARBONS, '1': STRIP, '3': SOFT}[KIND]))
    for e in (-1, 1):   # bright line round the inlay
        i = slice(it, ib, 2)
        m.tube(np.stack([e * (w[i] - .0110), STACKP[i, 1] + nn[i, 1] * .0012, STACKP[i, 0] + nn[i, 0] * .0012], -1), .0013, seg=8, **SATINALU)
        i = slice(ib + 3, int(np.argmin(np.abs(STACKP[:, 0] - .455) + (STACKP[:, 1] < .06) * 9)))
        stitch(m, np.stack([e * (w[i] - .022), STACKP[i, 1] + nn[i, 1] * .0128, STACKP[i, 0]], -1), A(0, 1, 0))
    slab(ib, k(.468, .08), .002, .012, .03, .014, **HIDE)          # arm rest
    climate(m)
    # start button, gear lever in its gaiter, handbrake
    top = lambda z: float(np.interp(z, STACKP[STACKP[:, 0] > -.15][:, 0], STACKP[STACKP[:, 0] > -.15][:, 1]))
    q = A(-.055, top(-.085) + .002, -.085)
    m.lathe([(0, .0175), (.0030, .0170), (.0038, .0150)], 'y', q, 40, split=40, **SATINALU)
    m.lathe([(.0034, .0148), (.0050, .0140), (.0044, .0005)], 'y', q, 40, split=40, col=(.36, .012, .010), mat=(.28, 0, PLAIN))
    lever(m, ({'0': -.012, '3': -.028}.get(KIND, .012), top(.02), .02))
    handbrake(m, .062 if KIND != '3' else .076, top(.17), .17 if KIND != '3' else .150)
    for z in {'2': (.205,), '0': (), '1': (.120, .205), '3': (.155,)}[KIND]:     # cup holders
        m.lathe([(.003, .034), (.0045, .0325), (.003, .0305), (-.03, .029), (-.03, .0005)], 'y', (-.040 if KIND != '3' else -.058, top(z), z), 40, split=60, flip=False, **PIANO)
    if KIND == '3':     # storage box: split down the middle, with a latch
        m.box((0, .1622, .345), (.0012, .0010, .105), .0006, seg=1, **PIANO)
        m.box((0, .155, .232), (.024, .008, .006), .003, **SATINALU)


def dashboard(m):
    d = Mesh()
    X = .735
    xs = np.linspace(-X, X, 110)

    def sweep(prof, out, x=xs, step=.006, **kw):
        p = dense(prof, step) if len(prof) > 2 else np.array(prof, float)
        d.grid(np.stack([np.stack([x, np.full(len(x), y), np.full(len(x), z)], -1) for z, y in p]), out=out, **kw)
        return p
    up = sweep(UPPER, lambda q: q - A(0, .30, -.48) * A(0, 1, 1) - q * A(1, 0, 0), **PADDED)
    lo = sweep(LOWER, lambda q: q - A(0, .20, -.60) * A(0, 1, 1) - q * A(1, 0, 0), **LOW)
    y1, y0 = UPPER[-1][1] + .002, LOWER[0][1] - .002
    sweep([(-.312, y1), (-.3075, y1 - .016), (-.3075, y0 + .016), (-.312, y0)], A(0, 0, 1), **STRIP)
    for y in ((y1 - .0035, y0 + .0035) if KIND != '1' else (.3440, y0 + .0035)):
        d.tube(np.stack([xs, np.full(110, y), np.full(110, -.3065)], -1), .0014, seg=8, **SATINALU)
    for e in (-1, 1):   # closed ends (seen on the open cars)
        p = np.concatenate([up, lo])
        v = np.concatenate([np.stack([np.full(len(p), e * X), p[:, 1], p[:, 0]], -1), [[e * X, .25, -.50]]])
        k = len(p)
        d.add(v, np.repeat([[e, 0, 0.]], k + 1, 0), [[i, (i + 1) % k, k] for i in range(k)], **LOW)
    # sewn seams: a double row along the front of the pad, one on the lower half
    n = 260
    X2 = np.linspace(-X + .01, X - .01, n)
    zy = lambda z: float(np.interp(z, up[:, 0][:np.argmax(up[:, 0])], up[:, 1][:np.argmax(up[:, 0])]))
    own = LOOK['cluster'] in ('twin', 'square')      # housings that grow out of the pad
    for keep in ((X2 < CX - .172, X2 > CX + .172) if own else (X2 < 9,)) if KIND != '4' else ():
        for z in (-.338, -.329):
            q = np.stack([X2[keep], np.full(keep.sum(), zy(z) + .0004), np.full(keep.sum(), z)], -1)
            stitch(d, q, A(0, .97, .22))
        q = np.stack([X2[keep], np.full(keep.sum(), zy(-.3335) - .0002), np.full(keep.sum(), -.3335)], -1)
        d.tube(q[::8], .0010, seg=6, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    # defroster slots
    for x in np.concatenate([np.linspace(-.52, -.10, 15), np.linspace(.10, .52, 15)]):
        d.box((x, zy(-.60) + .0002, -.60), (.0115, .0012, .010), .001, seg=1, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    mid = LOOK['screen'] not in ('radio', 'portrait')     # these take the place of the outlets in the middle
    if LOOK['vents'] == 'box':
        for x, w in ((-.592, .056), (-.058, .050), (.058, .050), (.592, .056)) if mid else ((-.592, .056), (.165, .042), (.592, .056)):
            vent(d, (x, .331, -.3045), w, .0245)
    elif LOOK['vents'] == 'round':
        for x in (-.610, -.070, 0, .070, .610) if mid else (-.610, .115, .610):
            round_vent(d, (x, .331, -.3030))
    elif LOOK['vents'] == 'blade':
        for a, b in ((-.700, -.545), (-.175, .700)):
            blade_vent(d, a, b, .3640, -.3035)
    elif LOOK['vents'] == 'tall':
        for x in (-.640, -.150, .150, .640):
            s = Mesh()
            frame(s, .034, .052, .008, [(0, -.014), (0, .004), (.0025, .0055)], **SOFT)
            put_at(d, s, (x, .338, -.2790)), vent(d, (x, .338, -.2790), .030, .048)
    if KIND == '4':     # bare panel: screws along its edges, switches in the middle, circuit breakers for the co-driver
        for x in np.linspace(-.68, .68, 15):
            for y in (.3585, .3075):
                d.lathe([(-.001, .0042), (.0010, .0040), (.0014, .0005)], 'z', (x, y, -.3072), 6, split=30, **SATINALU)
        s = Mesh()
        s.box((0, 0, -.001), (.135, .0225, .002), .001, seg=1, **SHELL)
        for i in range(5):
            toggle(s, -.108 + i * .036, -.002, i % 2 == 0, i == 0)
        s.lathe([(0, .0150), (.0030, .0146), (.0038, .0126)], 'z', (.092, 0, 0), 40, split=40, **SATINALU)
        s.lathe([(.0030, .0124), (.0052, .0116), (.0046, .0005)], 'z', (.092, 0, 0), 40, split=40, col=(.36, .012, .010), mat=(.28, 0, PLAIN))
        put_at(d, s, (0, .333, -.3060))
        s = Mesh()
        s.box((0, 0, -.001), (.175, .034, .002), .001, seg=1, **SHELL)
        for i in range(16):
            x, y = -.147 + (i % 8) * .042, .014 - (i // 8) * .030
            s.lathe([(0, .0078), (.0022, .0074), (.0026, .0052)], 'z', (x, y, 0), 6, split=30, **SATINALU)
            s.lathe([(.0020, .0050), (.0072, .0046), (.0078, .0005)], 'z', (x, y, 0), 16, split=40, col=(.010, .010, .011) if i not in (3, 12) else (.42, .20, .01), mat=(.4, 0, PLAIN))
        put_at(d, s, (.43, .250, -.3075))
        d.tube([(x, .196, -.330) for x in np.linspace(-.72, .72, 12)], .0140, seg=16, **CAGE)      # bar that carries the panel
    # lower half, driver: light switch, knee pad seam; passenger: glove box with its lock
    z, a = low_at(.250)
    if KIND != '4':
        knob(d, (-.618, .250, z), .0185, a, ring=SOFT)
    s = Mesh()
    for i in range(3):
        button(s, -.018 + i * .018, 0, .0075, .0065)
    put_at(d, s, (-.545, .250, z), a)
    g0, g1, g2, g3 = {'0': (.200, .100, .690, .262), '3': (.215, .130, .690, .262)}.get(KIND, (.180, .075, .680, .268))
    loop = resample(corners([(g0, g1), (g2, g1), (g2, g3), (g0, g3)], .022 if KIND != '3' else .008, .003), .006)
    zz = np.array([low_at(min(max(y, .062), .27))[0] for y in loop[:, 1]])
    g = np.stack([loop[:, 0], loop[:, 1], zz], -1)
    if KIND != '4':
        d.tube(g, .0014, closed=True, seg=6, col=(.003, .003, .003), mat=(.9, 0, PLAIN))
    z, a = low_at(.236)
    s = Mesh()
    frame(s, .032, .010, .004, [(0, -.002), (0, .003), (.0015, .004), (.003, .001)], **SATINALU), plate(s, .029, .007, .003, .001, **PIANO)
    if KIND != '4':
        put_at(d, s, (.43, .236, z), a)
    if KIND == '3':     # grab handle in front of the co-driver
        for x in (.290, .535):
            d.box((x, .332, -.292), (.015, .020, .016), .005, **SATINALU)
        limb(d, [(.285, .332, -.268), (.350, .333, -.256), (.475, .333, -.256), (.540, .332, -.268)], [.0125, .0150, .0150, .0125], seg=18, **HIDE)
    if KIND == '0':     # sewn ridge that shuts the driver's side off from the other
        p = dense([(-.170, .412, -.420), (-.140, .418, -.350), (-.128, .398, -.300), (-.132, .330, -.268), (-.140, .270, -.236), (-.138, .215, -.190)], .006)
        k = np.linspace(0, 1, len(p))
        d.tube(p, .013 + .008 * np.sin(k * math.pi), seg=22, **HIDE), d.tube(p * A(-1, 1, 1), .013 + .008 * np.sin(k * math.pi), seg=22, **HIDE)
        stitch(d, p[8:-8] + A(-.0135, .004, .012), A(-.7, .2, .7))
    # co-driver's trip meter on the pad, map lamp
    s = Mesh()
    s.box((0, 0, -.012), (.072, .027, .014), .007, **SOFT)
    frame(s, .068, .023, .005, [(0, 0), (0, .0026), (.001, .0032)], **SATINALU), plate(s, .067, .022, .004, .0030, **PIANO)
    text(s, '12.47', .024, (-.014, -.0005, .0034), (.10, .105, .09)), text(s, 'KM', .009, (.036, .006, .0034), (.05, .052, .056)), text(s, 'TRIP', .0080, (.036, -.008, .0034), (.13, .05, .008))
    put_at(d, s, (.40, .437, -.330), .30)
    d.box((.40, .413, -.345), (.030, .008, .022), .004, **SOFT)
    d.tube([(.575, .408, -.40), (.570, .47, -.36), (.54, .505, -.30), (.50, .490, -.27)], .0036, seg=10, bend=.05, **SOFT)
    d.lathe([(-.004, .006), (.004, .0095), (.022, .0110), (.024, .0100), (.022, .0005)], 'y', (.497, .470, -.268), 24, split=50, **SATINALU)
    console(d), display(d)
    if LOOK['cluster'] == 'twin':
        cluster(d)
    m.put(d, wrap)
    if LOOK['cluster'] != 'twin':       # flat faces stay flat
        q = Mesh()
        cluster(q)
        fwd = {'square': .026, 'race': .042}.get(LOOK['cluster'], 0) if KIND == '3' else 0       # the trucks' pad reaches further back
        m.put(q, lambda v, n: (v + A(0, 0, fwd), n))
    lean = lambda q: q + A(0, 0, 1) * (-(q[:, 1:2] + .10) * .7)
    m.box((.36, -.10, -.43), (.150, .080, .006), .004, move=lean, **SOFT)
    for k in range(6):
        m.box((.36, -.160 + k * .024, -.4235), (.138, .0045, .003), .002, seg=2, move=lean, **SATINALU)
    # steering column in its shroud, stalks, pedals
    t = np.linspace(0, 2 * math.pi, 40, endpoint=False)
    sq = lambda v, p=.65: np.sign(v) * np.abs(v) ** p
    m.loft([np.stack([CX + w * sq(np.cos(t)), y + h * sq(np.sin(t)), np.full(40, z) - .3 * h * sq(np.sin(t))], -1) for z, y, w, h in ((-.33, .188, .050, .044), (-.24, .207, .052, .046), (-.16, .228, .050, .043), (-.105, .243, .044, .038), (-.088, .248, .038, .032), (-.084, .249, .030, .026))], **SOFT)
    m.tube([(CX, .205, -.24), (CX, .262, -.05)], .020, seg=24, **SATINALU)
    for e in (-1, 1):
        a, b, c = A(CX + e * .040, .252, -.112), A(CX + e * .105, .268, -.106), A(CX + e * .158, .274, -.100)
        limb(m, [a, b, c], [.0050, .0052, .0075], seg=14, **SOFT)
        m.tube([b + (c - b) * .55, b + (c - b) * .62], [.0077, .0080], seg=14, **SATINALU)
    for x, w, h in ((-.46, .026, .034), (-.36, .034, .034), (-.262, .022, .060)):
        m.box((x, -.075, -.47), (w, h, .004), .003, move=lambda q: q + A(0, 0, 1) * (-q[:, 1:2] * .5), **SATINALU)
        m.tube([(x, -.05, -.475), (x, .12, -.52)], .007, seg=8, **SOFT)
        for r in range(4):
            y = -.075 + (r - 1.5) * h * .45
            m.box((x, y, -.4655 - (y + .075) * .5 + .0375), (w * .75, .0030, .0022), .0015, seg=1, **SEAL)
    # tunnel under the console
    u = np.linspace(-.13, .13, 24)
    m.grid(np.array([np.stack([u, -.20 + .15 * np.exp(-(u / .085) ** 6), np.full(24, z)], -1) for z in np.linspace(-.62, 1.0, 12)]), out=A(0, 1, 0), **CARPET)


def door_card(h):
    """Right-hand door: padded top, sewn insert, metal strip, arm rest with grip and window keys, handle, loudspeaker, pocket."""
    F = shell
    lo = lambda a, b, y0, y1, r: on(SIDE, corners([(a, y0), (b, y0), (b, y1), (a, y1)], r, .004), False)
    kw = dict(gap=0, under=0, spacing=.04)
    panel(h, F, SIDE, lo(-.50, .700, -.19, .425, .03), off=-.085, roll=.006, depth=.03, **kw, **PADDED)
    q = lambda *p: [(a, b) for a, b in p]
    low, ins, strip = {
        '2': (q((-.45, .045), (.665, .045), (.665, .285), (-.45, .285)), q((-.24, .105), (.600, .105), (.600, .262), (-.24, .262)), q((-.45, .298), (.665, .298), (.665, .322), (-.45, .322))),
        '0': (q((-.45, .030), (.665, .030), (.665, .335), (-.45, .175)), q((-.16, .070), (.600, .070), (.600, .290), (-.16, .182)), q((-.45, .192), (.665, .352), (.665, .374), (-.45, .222))),
        '1': (q((-.46, .000), (.675, .000), (.675, .238), (-.46, .238)), q((-.40, .125), (.630, .125), (.630, .222), (-.40, .222)), q((-.47, .250), (.680, .250), (.680, .296), (-.47, .296))),
        '3': (q((-.46, -.010), (.675, -.010), (.675, .325), (-.46, .325)), q((-.09, .205), (.610, .205), (.610, .305), (-.09, .305)), q((-.43, .090), (-.17, .090), (-.17, .305), (-.43, .305)))}[KIND]
    rr = {'2': (.035, .030, .010), '0': (.040, .035, .008), '1': (.030, .022, .012), '3': (.012, .010, .008)}[KIND]
    lq = lambda p, r: on(SIDE, corners(p, r, .004), False)
    panel(h, F, SIDE, lq(low, rr[0]), off=-.093, roll=.007, depth=.014, **kw, **LOW)
    panel(h, F, SIDE, lq(ins, rr[1]), off=-.098, roll=.006, depth=.012, **kw, **INSERT)
    panel(h, F, SIDE, lq(strip, rr[2]), off=-.093 if KIND != '3' else -.099, roll=.003, depth=.012, **kw, **STRIP)
    hit = lambda pts, off: SIDE.hit(F, np.array(pts, float), off)[0]
    into = A(-1, 0, 0)
    c = np.mean(ins, 0)
    loop = lq([tuple(c + (np.array(v) - c) - np.sign(np.array(v) - c) * .008) for v in ins], rr[1] - .004)
    p = SIDE.hit(F, SIDE.to(loop), -.0988)[0]
    stitch(h, np.vstack([p, p[:1]]), into)
    p = hit([(z, .398) for z in np.linspace(-.44, .66, 80)], -.0856)
    stitch(h, p, into)
    # arm rest: rises out of the card at the front, runs level, ends rounded
    t = np.linspace(0, 2 * math.pi, 28, endpoint=False)
    sq = lambda v, p=.6: np.sign(v) * np.abs(v) ** p
    secs = []
    for z in np.linspace(-.27, .50, 40):
        f = float(ease(-.28, -.12, z) * ease(.51, .42, z)) + .02
        c = hit([(z, .170 + .030 * float(ease(.30, -.26, z)))], -.090)[0]
        secs.append(np.stack([c[0] + .012 - (.050 * f) * (1 + sq(np.cos(t))) * .62, c[1] + (.012 + .018 * f) * sq(np.sin(t)), np.full(28, z)], -1))
    h.loft(secs, **HIDE)
    top = np.array([s[np.argmax(s[:, 1] - s[:, 0] * .2)] for s in secs])[5:-5]
    stitch(h, top + A(.012, .0006, 0), A(0, 1, 0))
    c = secs[14].mean(0)
    s = Mesh()
    s.box((0, 0, 0), (.021, .0025, .060), .002, **PIANO)
    for k in range(2):
        s.box((-.001, .0035, -.028 + k * .046), (.0085, .0028, .0145), .0022, **SOFT)
    h.put(s, lambda v, n: (v + A(c[0], secs[14][:, 1].max() + .0005, c[2]), n))
    if KIND in '03':    # pull handle: slanted on the coupes, upright and stout in the trucks
        a = hit([(-.02, .150), (.13, .245)] if KIND == '0' else [(-.235, .110), (-.235, .285)], -.100)
        o = A(-.040, 0, 0)
        limb(h, [a[0], a[0] * .8 + a[1] * .2 + o, a[0] * .2 + a[1] * .8 + o, a[1]], [.0110, .0125, .0125, .0110] if KIND == '3' else [.0085, .0095, .0095, .0085], seg=18, **(HIDE if KIND == '3' else SATINALU))
    # release handle in its cup
    c = hit([(-.300, .355)], -.087)[0]
    s = Mesh()
    frame(s, .044, .020, .012, [(0, -.004), (0, .003), (.002, .004), (.005, -.002)], **SATINALU), plate(s, .040, .016, .010, -.0015, **PIANO)
    s.box((-.004, 0, .007), (.030, .0075, .0035), .003, **SATINALU)
    side = lambda q: np.stack([-q[:, 2], q[:, 1], q[:, 0]], -1)
    h.put(s, lambda v, n: (side(v) + c, side(n)))
    # loudspeaker and pocket
    c = hit([(-.305, -.030)], -.086)[0]
    s = Mesh()
    s.lathe([(-.004, .066), (.003, .065), (.0045, .062), (.003, .059)], 'z', (0, 0, 0), 56, split=50, **SATINALU)
    s.lathe([(.002, .060), (.0050, .040), (.0065, .0005)], 'z', (0, 0, 0), 56, split=60, col=(.012, .012, .013), mat=(.55, .3, PLAIN))
    for r in range(1, 9):
        for k in range(r * 6):
            a = k / (r * 6) * 2 * math.pi
            q = r * .0068
            s.box((q * math.cos(a), q * math.sin(a), .0066 - (q / .06) ** 2 * .0042), (.0017, .0017, .0004), .0003, seg=1, col=(.002, .002, .002), mat=(.95, 0, PLAIN))
    h.put(s, lambda v, n: (side(v * A(1, K, 1)) + c, side(n)))
    panel(h, F, SIDE, lo(-.17, .600, -.165, -.030, .030), off=-.112, roll=.006, depth=.030, **kw, **PADDED)
    p = hit([(z, -.036) for z in np.linspace(-.14, .57, 40)], -.1125)
    h.tube(p, .0035, seg=10, **HIDE)


def pillars(m):
    """Cloth-covered trim over the windscreen pillars, along the roof and behind the doors, so no bare metal shows."""
    h = Mesh()
    F = shell
    def cover(a, b, off, n=40, swell=.008, **kw):
        k = lambda c: np.stack([np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(c)), c[:, i]) for i in range(3)], -1)
        a, b = k(np.asarray(a)), k(np.asarray(b))
        u = np.linspace(-.12, 1.12, 9)
        q = np.stack([a + (b - a) * t for t in u], 1)
        nn = grad(F, q.reshape(-1, 3))
        d = F(q.reshape(-1, 3))
        q = q.reshape(-1, 3) - nn * (d + off + np.repeat(swell * (1 - (np.linspace(-1, 1, 9)) ** 2)[None], n, 0).ravel())[:, None]
        h.grid(q.reshape(n, 9, 3), out=-nn, **{**LINER, **kw})
    edge = SCREEN_EDGE[SCREEN_EDGE[:, 1] > .46]
    cover(edge, PILLAR[PILLAR[:, 1] > .46], .020)
    r = np.asarray(RAIL)
    z = np.linspace(float(SCREEN_EDGE[-1][2]) + .01, DOOR_Z, 40)
    roof = on(TOP, np.stack([np.full(40, .505), z], -1), False)
    out = np.stack([np.interp(z, np.r_[PILLAR[-8:, 2], r[2:, 2]], np.r_[PILLAR[-8:, i], r[2:, i]]) for i in range(3)], -1)
    cover(roof, out, .022, swell=.004)
    m.put(h, mirror=True)
    # sun visors, folded up
    for x0 in (-.31, .31):
        z0 = float(np.interp(.31, [0, .6], [SCREEN_TOP[-1][2], SCREEN_TOP[0][2]])) + .045
        g = TOP.hit(F, np.stack(np.meshgrid(np.linspace(x0 - .16, x0 + .16, 14), np.linspace(z0, z0 + .125, 8)), -1).reshape(-1, 2), -.034)[0].reshape(8, 14, 3)
        m.grid(g, out=A(0, -1, 0), **{**LINER, 'col': (.16, .155, .147)})
        p = np.concatenate([g[0], g[1:, -1], g[-1, ::-1][1:], g[1:-1, 0][::-1]])
        m.tube(resample(p, .02), .0055, closed=True, seg=8, **{**LINER, 'col': (.16, .155, .147)})


def trims(m):
    h = Mesh()
    F = shell
    lo = lambda a, b, y0, y1, r: on(SIDE, corners([(a, y0), (b, y0), (b, y1), (a, y1)], r, .004), False)
    door_card(h)
    Z = S.cab or 1.62
    rear = dict(gap=0, roll=.004, depth=.03, under=0, spacing=.05)
    panel(h, F, SIDE, lo(.725, min(Z, 1.00), -.19, .435, .02), off=-.090, **rear, **PADDED)
    if min(Z, 1.0) > .80:
        panel(h, F, SIDE, lo(.750, min(Z, 1.0) - .03, .045, .285, .03), off=-.098, **{**rear, 'depth': .014}, **LOW)
    if Z > 1.1:
        panel(h, F, SIDE, lo(.99, Z, .262, .435, .02), off=-.090, **rear, **PADDED)
    # window sills: padded, joining trim and glass
    z = np.linspace(-.40, min(Z, 1.40), 60)
    s0, _ = SIDE.hit(F, np.stack([z, np.full(60, .468)], -1), -.009)
    s1, _ = SIDE.hit(F, np.stack([z, np.full(60, .420)], -1), -.088)
    h.grid(np.stack([s0, (s0 + s1) / 2 + A(0, .016, 0), s1 + A(.006, .010, 0), s1 + A(-.002, .002, 0), s1 + A(0, -.03, 0)]), out=A(-1, 1, 0), **PADDED)
    m.put(h, mirror=True)
    pillars(m)
    r = on(TOP, corners([(-.53, .10), (.53, .10), (.52, S.lining), (-.52, S.lining)], .06), False)
    panel(m, F, TOP, r, off=-.030, gap=0, roll=.004, under=0, spacing=.05, **LINER)
    q, _ = TOP.hit(F, np.array([(0, .19)]), -.034)       # reading lamp in the roof
    m.box(q[0], (.062, .008, .036), .007, **SOFT)
    for e in (-1, 1):
        m.box(q[0] + A(e * .030, -.0072, -.006), (.016, .0020, .012), .0016, seg=2, col=(.55, .55, .52), mat=(.25, 0, PLAIN))
    if S.boot:  # shelf under the rear window
        z = np.linspace(1.10, S.boot["z"][0] + .02, 12)
        m.grid(np.stack([np.stack([np.linspace(-.60, .60, 16), np.full(16, .405), np.full(16, k)], -1) for k in z]), out=A(0, 1, 0), **CARPET)
    z = np.linspace(-.62, 1.02, 60)
    a = SIDE.hit(F, np.stack([z, np.full(60, -.150)], -1), -.030)[0]
    b = SIDE.hit(F, np.stack([z, np.full(60, -.205)], -1), -.030)[0]
    g = np.stack([a, b, np.stack([np.full(60, .705), np.full(60, -.2085), z], -1), np.stack([np.full(60, .66), np.full(60, -.2088), z], -1)])
    for e in (-1, 1):
        m.grid(g * A(e, 1, 1), out=A(-e * .5, 1, 0), **CARPET)
    # carpet, rubber mats, foot plate, bulkhead
    m.box((0, -.215, .15), (.72, .006, .85), .004, **CARPET)
    for e in (-1, 1):
        m.box((e * .38, -.2075, -.14), (.20, .003, .27), .003, seg=2, **SEAL)
        for k in range(12):
            m.box((e * .38, -.2045, -.37 + k * .042), (.18, .0016, .007), .001, seg=1, **SEAL)
    f = np.stack([np.stack([np.linspace(-w, w, 20), np.full(20, y), np.full(20, z)], -1) for y, z, w in ((-.21, -.52, .80), (-.05, -.60, .80), (.15, -.66, .78), (.33, -.67, .70), (.40, -.67, .62))])
    m.grid(f, out=A(0, 0, 1), **CARPET)
    mirror_in(m)
    if S.cab:  # back wall of the cab
        k = np.stack([np.stack([np.linspace(-w, w, 20), np.full(20, y), np.full(20, z)], -1) for y, z, w in ((-.21, S.cab - .03, .72), (.20, S.cab, .72), (.42, S.cab + .015, .66), (.50, S.cab + .030, .60))])
        m.grid(k, out=A(0, 0, -1), **LOW)
        return
    # boot floor, strut brace, extinguisher
    b = np.stack([np.stack([np.linspace(-.455, .455, 20), np.full(20, y), np.full(20, z)], -1) for y, z in ((-.21, .98), (-.02, 1.02), (.0, 1.08), (.0, 1.72), (.34, 1.76))])
    m.grid(b, out=A(0, 1, -.4), **CARPET)
    for e in (-1, 1):
        t = np.linspace(0, math.pi, 24)
        w = np.stack([np.stack([np.full(24, e * x), HUB + r * np.sin(t) / AY, WR + r * np.cos(t)], -1) for x, r in ((.76, .400), (.47, .400), (.445, .385), (.44, .30))])
        m.grid(w, out=lambda q: q - A(e * .9, HUB, WR), **CARPET)
        m.lathe([(0, .055), (.012, .055), (.016, .045), (.018, .001)], 'y', (e * .50, .262, 1.36), 30, split=30, **STEEL)
    m.tube([(-.50, .285, 1.36), (.50, .285, 1.36)], .016, seg=16, **CAGE)
    m.lathe([(-.14, .001), (-.135, .035), (-.12, .048), (.12, .048), (.135, .030), (.15, .014), (.165, .014)], 'x', (0, -.13, .90), 32, split=50, col=(.55, .014, .010), mat=(.25, 0, PLAIN))


def mirror_in(m):
    """Rear-view mirror: rounded, frameless-looking, on a ball joint, turned a little to the driver."""
    s = Mesh()
    w, h = .116, .030
    t = rect(w, h, .026, 6)
    s.loft([np.concatenate([t * k, np.full((24, 1), z)], 1) for k, z in ((.55, -.026), (.80, -.022), (.94, -.014), (1.0, -.004), (1.0, .003), (.99, .005))], **SOFT)
    plate(s, w - .003, h - .003, .023, .0056, col=(.72, .74, .76), mat=(.03, 1, PLAIN))
    put_at(m, s, (0, .782, .075), -.06, -.16)
    m.lathe([(-.012, .001), (-.010, .008), (0, .012), (.010, .008), (.012, .001)], 'y', (0, .790, .050), 24, split=80, **SOFT)
    limb(m, [(0, .792, .050), (0, .815, .046), (0, .850, .022)], [.0065, .0070, .0110], seg=14, **SOFT)


def cage(m):
    T = lambda p, r=.0175, bend=.10, **k: m.tube(p, r, seg=18, bend=bend, **CAGE)
    # the front legs lie against the windscreen pillars, out of the driver's way
    e0 = SCREEN_EDGE[SCREEN_EDGE[:, 1] > .45]
    q = e0 - grad(shell, e0) * .058
    zh = .840 if S.cab else .870
    yh = min(.846, float(TOP.hit(shell, np.array([(.56, zh)]))[0][0][1]) - .040)      # the hoop stands behind the seats
    pick = lambda y: A(*[np.interp(y, q[:, 1], q[:, i]) for i in range(3)])
    y1 = float(q[-1][1]) - .02
    a, b, c = pick(.47), pick((.47 + y1) / 2), pick(y1)
    for e in (-1, 1):
        s = A(e, 1, 1)
        T([A(.655, -.20, -.44) * s, A(.655, .30, -.47) * s, a * s, b * s, c * s, A(.553, .838, .24) * s, A(.553, yh, zh) * s], bend=.05)
        m.lathe([(-.012, .030), (.004, .029), (.010, .022)], 'y', (e * float(a[0]) * .995, .418, float(np.interp(.418, [.30, a[1]], [-.47, a[2]]))), 28, split=50, **SEAL)
        T([(e * .650, -.115, zh), (e * .650, -.125, -.43)], .0155)
        T([(e * .53, yh - .025, zh + .03), (e * .52, .30, S.cab - .04 if S.cab else 1.42)], .0165)
        m.box((e * .665, -.201, zh), (.045, .004, .045), .002, seg=1, **CAGE)
        # foam where helmets could touch
        m.tube([(e * .553, .842, .34), (e * .553, yh * .6 + .842 * .4, .34 + (zh - .34) * .6)], .028, seg=16, col=(.02, .02, .022), mat=(.95, 0, CLOTH))
    T([(-.665, -.20, zh), (-.668, .40, zh), (-.560, yh, zh), (.560, yh, zh), (.668, .40, zh), (.665, -.20, zh)], .019, .12)
    T([(-.55, yh - .045, zh + .005), (.655, .02, zh + .005)], .0165)
    T([(.55, yh - .045, zh + .005), (-.655, .02, zh + .005)], .0165)
    T([(-.655, .494, zh + .015), (.655, .494, zh + .015)], .0165)       # the belts are fixed to this one


def paddles(m):
    from wheels import text_mesh
    for e in (-1, 1):  # shift paddles behind the spokes
        p = [(e * .055, .000), (e * .120, .004), (e * .132, .030), (e * .122, .082), (e * .100, .088), (e * .085, .040), (e * .055, .026)]
        s = resample(corners(p, .008, .002), .004)
        m.loft([np.stack([s[:, 0], s[:, 1], np.full(len(s), z)], -1) for z in (-.032, -.0290)], **(SATINALU if CAR[0] in '14' else SHELL))
        text_ = text_mesh('+' if e > 0 else '−', .020, 0)
        m.add(np.stack([text_[0][:, 0] + e * .112, text_[0][:, 1] + .066, np.full(len(text_[0]), -.0286)], -1), np.repeat([[0, 0, 1.]], len(text_[0]), 0), text_[1], col=(.6, .6, .6), mat=(.6, 0, PLAIN))


def bare_wheel(m, R, flat, kind):
    """Competition wheels: a thin plate bolted to a quick-release boss; round ones have three drilled spokes, the others a carbon plate with coloured keys."""
    if kind == 'round':
        for ang in (math.pi / 2, -math.pi / 2, math.pi):
            d, n = A(math.sin(ang), math.cos(ang), 0), A(math.cos(ang), -math.sin(ang), 0)
            secs = [d * (.028 + s * (R - .036)) + n * (rect(.0225 - .0065 * math.sin(s * math.pi * .8), .0022, .0010)[:, :1]) + A(0, 0, 1) * (rect(.02, .0022, .0010)[:, 1:2] - .012 * (1 - s)) for s in np.linspace(0, 1, 14)]
            m.loft(secs, **SATINALU)
            for i, r in enumerate((.0085, .0075, .0065)):      # holes, dark, with a bright edge
                q = d * (.066 + i * .029)
                z = -.012 * (1 - (.038 + i * .029) / (R - .036))
                m.lathe([(z + .0021, r), (z + .0030, r - .0006), (z + .0024, r - .0012)], 'z', (q[0], q[1], 0), 28, split=50, **SATINALU)
                m.lathe([(z + .0025, r - .0010), (z + .0025, .0005)], 'z', (q[0], q[1], 0), 28, split=50, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    else:
        o = [(-.150, .040), (-.060, .052), (.060, .052), (.150, .040), (.150, -.012), (.085, -.060), (.045, -.132), (-.045, -.132), (-.085, -.060), (-.150, -.012)]
        c = resample(corners(o, .014, .003), .004)
        m.loft([np.stack([c[:, 0], c[:, 1], np.full(len(c), z)], -1) for z in (-.0035, .0035)], **SHELL)
        for i, (x, y, q) in enumerate(((-.105, .024, (.40, .012, .010)), (-.072, .032, (.34, .34, .35)), (.105, .024, (.02, .26, .05)), (.072, .032, (.03, .11, .42)), (-.098, -.010, (.42, .20, .01)), (.098, -.010, (.40, .012, .010)))):
            m.lathe([(.0030, .0105), (.0052, .0102), (.0058, .0086)], 'z', (x, y, 0), 28, split=40, **SATINALU)
            m.lathe([(.0050, .0084), (.0090, .0076), (.0098, .0056), (.0098, .0005)], 'z', (x, y, 0), 28, split=50, col=q, mat=(.35, 0, PLAIN))
        for e in (-1, 1):       # turning switches
            m.lathe([(.0035, .0135), (.0060, .0132), (.0140, .0105), (.0150, .0090), (.0150, .0005)], 'z', (e * .034, -.088, 0), 12, split=30, **SOFT)
            m.box((e * .034, -.081, .0152), (.0009, .0040, .0004), .0003, seg=1, **GLOW(.17, .175, .18))
    # boss with six bolts, release ring, horn button
    m.lathe([(-.060, .030), (-.030, .032), (-.028, .040), (-.016, .040), (-.014, .034)], 'z', (0, 0, 0), 48, split=50, **SATINALU)
    m.lathe([(-.016, .0400), (.0048, .0400), (.0062, .0385), (.0066, .0230)], 'z', (0, 0, 0), 56, split=40, **SOFT)
    for k in range(6):
        a = (k + .5) / 6 * 2 * math.pi
        m.lathe([(.0060, .0042), (.0094, .0040), (.0098, .0032), (.0080, .0024), (.0080, .0003)], 'z', (.0315 * math.cos(a), .0315 * math.sin(a), 0), 14, split=40, **SATINALU)
    m.lathe([(.0060, .0232), (.0105, .0225), (.0125, .0195), (.0130, .0005)], 'z', (0, 0, 0), 48, split=50, col=LOOK['stitch'], mat=(.35, 0, PLAIN))
    text_ = Mesh()
    text(text_, 'TSD', .0125, (0, 0, .0133), (.2, .2, .2), 1), m.put(text_)
    paddles(m)


def steering(m):
    """Three-spoke sports wheel: sewn leather rim with thumb grips, padded hub, satin spokes with keys on them, paddles."""
    R = .170
    t = np.linspace(0, 2 * math.pi, 128, endpoint=False)
    kind = LOOK['wheel']
    flat = (lambda a: np.where(np.cos(a) < -.84, -.84 - (np.cos(a) + .84) * -.16, np.cos(a))) if kind == 'flat' else np.cos
    if kind == 'quick':     # cut flat at the top as well
        flat = lambda a: np.clip(np.cos(a), -.80, .80) + (np.cos(a) - np.clip(np.cos(a), -.80, .80)) * .16
    RIM = SUEDE if kind in ('round', 'quick') else HIDE
    ring = np.stack([R * np.sin(t), R * flat(t), 0 * t], -1)
    off = np.abs(((t + math.pi) % (2 * math.pi)) - math.pi)
    r = .0152 + .0026 * np.exp(-((off - 1.10) / .15) ** 2) + .0010 * np.exp(-((off - 2.2) / .25) ** 2)
    r = r + {'truck': .0030, 'luxe': .0010}.get(kind, 0)
    m.tube(ring, r, closed=True, seg=24, **RIM)
    a = np.linspace(-.050, .050, 8)
    if kind in ('flat', 'round', 'quick'):
        m.tube(np.stack([R * np.sin(a), R * flat(a), 0 * a], -1), .0157, seg=24, caps=False, **THREAD)       # marks straight ahead
    for z in (-1, 1):   # sewn all the way round on the inside
        c = np.stack([(R - .0142) * np.sin(t), R * flat(t) - np.cos(t) * .0142, np.full(128, z * .0032)], -1)
        c = np.vstack([c, c[:1]])
        stitch(m, c, unit(-c * A(1, 1, 0) + A(0, 0, z * .03)), L=.0050, gap=.0030, r=.0008)
    # spokes: broad ones to the sides, two narrow ones down
    if kind in ('round', 'quick'):
        return bare_wheel(m, R, flat, kind)
    for ang, w0, w1 in {'flat': ((1.63, .034, .021), (-1.63, .034, .021), (2.78, .013, .010), (-2.78, .013, .010)), 'luxe': ((1.60, .038, .026), (-1.60, .038, .026), (math.pi, .030, .022)),
                        'truck': ((1.45, .036, .026), (-1.45, .036, .026), (2.45, .019, .017), (-2.45, .019, .017))}[kind]:
        d, n = A(math.sin(ang), math.cos(ang), 0), A(math.cos(ang), -math.sin(ang), 0)
        L = R - .008 if abs(ang) < 2 or kind != 'flat' else R * .90 - .004
        for shrink, lift, kw in ((1, 0, SOFT), (.62 if abs(ang) < 2 else .70, .0034, SATINALU)):
            secs = []
            for s in np.linspace(0, 1, 14):
                c = d * (.030 + s * (L - .030)) + A(0, 0, .002 - .010 * math.sin(s * math.pi) - .002 * s + lift)
                h = (w0 + (w1 - w0) * s ** .7) * shrink
                q = rect(h, .0070 if shrink == 1 else .0022, .0018, 6)
                secs.append(c + n * q[:, :1] + A(0, 0, 1) * q[:, 1:2])
            if shrink == 1:
                m.loft(secs, **kw)
            elif abs(ang) > 2:
                m.loft(secs, **kw)
            else:   # a satin blade under the keys
                m.loft([q + n * .013 * (1 if ang > 0 else -1) * 1.0 for q in secs[2:]], **kw)
    for e in (-1, 1):  # keys
        s = Mesh()
        s.box((0, 0, 0), (.023, .0165, .0055), .0052, **PIANO)
        for i, (x, y) in enumerate(((-.011, 0), (.011, 0), (0, .0085), (0, -.0085))):
            s.box((x, y, .0055), (.0050, .0036, .0016), .0013, seg=2, **SOFT)
            s.box((x, y, .0072), (.0020, .0005, .0002), .0001, seg=1, col=(.6, .6, .6), mat=(.6, 0, PLAIN))
        s.lathe([(.004, .0036), (.0072, .0033), (.0076, .0005)], 'z', (0, 0, 0), 20, split=50, **SATINALU)
        m.put(s, lambda v, n: (v + A(e * .088, .006, .0045), n))
    # padded hub with the emblem
    k = np.linspace(0, 2 * math.pi, 64, endpoint=False)
    sq = lambda v, p: np.sign(v) * np.abs(v) ** p
    pad = lambda w, h, z: np.stack([w * sq(np.cos(k), .72) * (1 - .10 * np.sin(k) * -1 * (np.sin(k) < 0) * 1.5), h * sq(np.sin(k), .78) - .004, np.full(64, z)], -1)
    m.loft([pad(w, h, z) for w, h, z in ((.044, .040, -.034), (.056, .050, -.020), (.0605, .0535, -.004), (.0600, .0530, .005), (.0575, .0505, .0105), (.050, .044, .0138), (.036, .032, .0158), (.018, .016, .0166), (.004, .004, .0168))], **HIDE)
    seam = pad(.0515, .0455, .0138)
    stitch(m, np.vstack([seam, seam[:1]]), A(0, 0, 1), L=.0042, gap=.0028, r=.0007)
    m.lathe([(.0150, .0185), (.0180, .0180), (.0188, .0165), (.0182, .0150)], 'z', (0, 0, 0), 48, split=60, **SATINALU)
    m.lathe([(.0180, .0152), (.0184, .0005)], 'z', (0, 0, 0), 48, split=60, **PIANO)
    from wheels import text_mesh
    a, tr = text_mesh('TSD', .0125, 0)
    m.add(np.stack([a[:, 0], a[:, 1], np.full(len(a), .0187)], -1), np.repeat([[0, 0, 1.]], len(a), 0), tr, col=(.75, .76, .78), mat=(.2, 1, METAL))
    m.lathe([(-.060, .030), (-.034, .032), (-.030, .040)], 'z', (0, 0, 0), 48, split=60, **SOFT)
    paddles(m)


def build(P):
    c = P['Cabin']
    dashboard(c), trims(c), cage(c)
    for x in (-.36, .36):
        seat(c, x)
    steering(P['Steer'])
    import crew
    crew.build(P['Crew'])
    for k in ('Cabin', 'Steer', 'Crew'):  # UV1.y = 1: inside the cabin
        P[k].tag(1)
