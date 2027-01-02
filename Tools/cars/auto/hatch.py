# The bodies of the hatchbacks (Car20 to Car22, numbers in styles.py): original designs. Shape first, then the panels cut from it.
from lib import *
from styles import S, CAR

WF, WR, HUB = -1.15, 1.40, -.155          # wheel middles and their height
ARCH = S.arch
AY = S.sc[1] / S.sc[2] if S.sc else 1.0   # the body is stretched in the game: how much more upwards than lengthwise
RND = A(1, S.sc[0] / S.sc[1], S.sc[0] / S.sc[2]) if S.sc else A(1, 1, 1)


def ring(c, r, n=72, a0=0, a1=2 * math.pi, k=None):
    """A circle that is round in the game; seen from the side unless k gives the flattening."""
    q = circle((0, 0), r, n, a0, a1)
    return np.stack([c[0] + q[:, 0], c[1] + q[:, 1] * (1 / AY if k is None else k)], -1)
BODY = dict(col=(.5, .5, .5), mat=(.34, 0, PAINT))

_W, _H, _R, _T = spline(S.W), spline(S.H), spline(S.R), spline(S.T)


def half_width(z, y):
    """Side of the body: crowned door skin, a crisp shoulder crease, and the blisters over the wheels."""
    crease = S.crease(z)
    low = _W(z) - S.side[0] * (crease - y) - S.side[1] * (y - .11) ** 2 - .5 * np.maximum(0, -.10 - y) ** 2.0
    high = _W(z) - .005 - S.high[0] * (y - crease) - S.high[1] * np.maximum(0, y - crease) ** 2
    low = low - S.swage * ease(-.052, -.066, y) * (1 if CAR == "22" else ease(-1.12, -.92, z) * ease(1.38, 1.18, z))
    w = smin(low, high, S.k_crease)
    s1, r1, k1, s2, y2, k2, k3 = S.flare
    for wz, out in ((WF, S.out[0]), (WR, S.out[1])):
        r = np.hypot(z - wz, (y - HUB) * AY)
        b = out - .030 * (y - .05) - .13 * (y - .02) ** 2 - .035 * (z - wz) ** 2 + smin(0 * r, r1 - r, k1) * s1 + smin(0 * r, y2 - y, k2) * s2  # arch: crowned face, folded edge, rounded shoulder
        w = smax(w, b, k3)
        if S.shoulder:  # the shoulder of the blister runs on along the side and fades out
            d = (z - wz) * (1 if wz < 0 else -1)
            w = smax(w, _W(z) + S.shoulder * ease(.80, .30, d) * ease(-.62, -.30, d) + (smin(-.80 * (y - .235), .34 * (y - .235), .050) if S.bed else -1.1 * np.maximum(0, y - .235) - .42 * np.maximum(0, .235 - y)), .034 if S.bed else .024 if S.boot else .012)
    return w


def lower(p):
    x, y, z = np.abs(p[..., 0]), p[..., 1], p[..., 2]
    side = x - half_width(z, y)
    q = x / .75
    n0, n2, n6, n1, nc, ny = S.nose
    nose = (n0 + n2 * q ** 2 + n6 * q ** 6 + n1 * np.maximum(0, y - ny) + nc * np.maximum(0, y - ny) ** 2 - z)
    t0, t2, t6, t1, tc = S.tail
    tail = (z - (t0 - t2 * q ** 2 - t6 * q ** 6 - t1 * (y - .10) - tc * (y - .10) ** 2))
    bulge = S.bulge * ease(.475, .425, x + .10 * (z + .7) * -1) * ease(-1.88, -1.35, z) * ease(-.62, -.84, z)
    top = (y - (_H(z) - (S.crown[0] + S.crown[1] * ease(-1.9, -1.2, z)) * q ** 2 - S.crown[2] * q ** 4 + bulge)) * .97
    f = smax(side, nose, S.k_low[0])
    f = smax(f, tail, S.k_low[1])
    f = smax(f, top, S.k_low[2])
    return smax(f, -.300 - y, .06)


def cabin(p):
    x, y, z = np.abs(p[..., 0]), p[..., 1], p[..., 2]
    side = (x - (_T(z) - S.tumble[0] * (y - .44) + S.tumble[1] * np.maximum(0, y - .44) * np.maximum(0, .92 - y))) * .965
    bow = S.bow * x ** 2 / .49
    d = (y - .43)
    screen = (d * 1.53 - .16 * d * (.45 - d) - (z + .665 - bow)) / 1.83
    b0, b1, b2, bb = S.back
    back = (z - (b0 - b1 * d - b2 * d * d - bb * x ** 2 / .36)) / 1.08
    back = smax(back, z - (S.back_low[0] + S.back_low[1] * d - bb * x ** 2 / .36), S.back_low[2])  # below the belt it leaves the tail to the lower body
    roof = y - (_R(z) - S.roof * (x / .6) ** 2)
    f = smax(side, screen, S.k_cab[0])
    f = smax(f, back, S.k_cab[1])
    return smax(f, roof, S.k_cab[2])


def shell(p):
    return smin(lower(p), cabin(p), S.k_join)


SIDE, TOP, FRONT, REAR = view('side'), view('top'), view('front'), view('rear')
WRAP = around_z(.22, .02)
NOSE, TAILC = around_y(-1.18, -1), around_y(1.15, 1)
ROOFC = view('top')


def on(v, pts, smooth=True, F=shell, step=.008):
    """A line drawn in a view, laid on the surface."""
    p, ok = v.hit(F, dense(pts, step, smooth))
    return p[ok]


def mirrored(c):
    return np.asarray(c)[::-1] * A(-1, 1, 1)


def arch(wz, r, a0, a1, n=60):
    return on(SIDE, ring((wz, HUB), r, n, a0, a1), False)


def inset(F, chart, loop, w):
    """The same outline, w further in along the surface (negative: out)."""
    p, _ = chart.hit(F, chart.to(np.asarray(loop, float)))
    n = grad(F, p)
    b = np.cross(n, unit(np.roll(p, -1, 0) - np.roll(p, 1, 0)))
    uv, iv = chart.to(p), chart.to(p + b * .002)
    ar = lambda q: abs(np.sum(q[:, 0] * np.roll(q[:, 1], -1) - np.roll(q[:, 0], -1) * q[:, 1]))
    if ar(iv) > ar(uv):
        b = -b
    return chart.hit(F, chart.to(p + b * w))[0]


# ---- bumpers stand a little proud of the body, with a chin and a valance of their own
def front_skin(p):
    y = p[..., 1]
    q = p.copy()
    q[..., 2] = q[..., 2] + S.skin[0] + S.skin[1] * ease(-.03, -.17, y)
    q[..., 0] = q[..., 0] * .990
    return smax(lower(q), -.262 - y, .05)


def rear_skin(p):
    y = p[..., 1]
    q = p.copy()
    q[..., 2] = q[..., 2] - S.skin[2] - S.skin[3] * ease(.02, -.12, y)
    q[..., 0] = q[..., 0] * .990
    return smax(lower(q), -.262 - y, .05)


# ---- shut lines, each used by both neighbours
SILL_Y, DOOR_Z, HOOD_X, YF, YR = -.215, .735, .688, .036, .085
BLACK = dict(col=(.013, .013, .014), mat=(.42, 0, PLAIN))
PLASTIC = dict(col=(.022, .022, .023), mat=(.62, 0, GRAIN))
SEAL = dict(col=(.010, .010, .010), mat=(.70, 0, RUBBER))
GLOSSY = dict(col=(.006, .006, .007), mat=(.08, 0, PLAIN))
CHROME = dict(col=(.86, .87, .88), mat=(.07, 1, METAL))
ALU = dict(col=(.62, .63, .65), mat=(.30, 1, METAL))
STEEL = dict(col=(.30, .30, .31), mat=(.42, 1, METAL))
PANE = dict(col=(.02, .03, .028), mat=(.02, 0, GLASS))

FD = on(SIDE, [(-.585, SILL_Y), (-.585, .05), (-.577, .25), (-.563, .392)])
FT = on(TOP, [(.756, -.580), (.728, -.640), (HOOD_X + .002, -.700)])
PILLAR = on(SIDE, [(-.505, .447), (-.20, .640), (.105, .800)])
RAIL = on(SIDE, [(.105, .800), (.25, .826), (.50, .832), (DOOR_Z - .012, .826)])
DR = on(SIDE, [(DOOR_Z, SILL_Y), (DOOR_Z, .30), (DOOR_Z, .60), (DOOR_Z - .012, .826)])
SCREEN_EDGE = on(FRONT, [(.684, .449), (.650, .640), (.602, S.screen_top[0])])
SCREEN_TOP = on(FRONT, [(.602, S.screen_top[0]), (.30, S.screen_top[1]), (0, S.screen_top[2])])
SCREEN_BASE = on(FRONT, [(0, .434), (.35, .438), (.684, .449)])
DITCH_X = S.ditch


def zhatch(x):
    return S.zhatch[0] - S.zhatch[1] * (np.asarray(x) / .55) ** 2


DITCH = on(TOP, [(DITCH_X, float(SCREEN_EDGE[-1][2]) + .012), (DITCH_X + .006, .5), (DITCH_X + .004, 1.1), (DITCH_X - .012, float(zhatch(.55)))])
if S.bed:
    DITCH = on(TOP, [(DITCH_X, float(SCREEN_EDGE[-1][2]) + .012), (DITCH_X + .006, .5), (DITCH_X - .008, float(zhatch(.55)))])
HATCH_TOP = on(TOP, [(x, zhatch(x)) for x in np.linspace(DITCH_X - .012, 0, 14)])
HATCH_SIDE = on(REAR, S.hatch_side if S.bed else [*S.hatch_side, (.600, YR)])
GX = .600
if S.bed:  # the back of the cab, a painted sill, the opening of the bed, the tailgate
    _b, _c = S.bed, HATCH_SIDE[-1]
    GX, BED_Z0, BED_Z1 = _b["gate"][1], float(_c[2]) + .060, _b["z1"][0]
    BED_EDGE = on(TOP, [(float(_c[0]) + .012, float(_c[2]) + .014), (_b["x"], BED_Z0), (_b["x"], BED_Z1 - .012), (_b["gate"][0], BED_Z1)], False)
    GATE_TOP = on(TOP, [(x, _b["z1"][1] - (_b["z1"][1] - _b["z1"][0]) * (x / _b["gate"][0]) ** 2) for x in np.linspace(_b["gate"][0], 0, 14)])
    GATE_SIDE = on(REAR, [(_b["gate"][0], float(GATE_TOP[0][1]) - .003), (GX, .30), (GX, YR)])
if S.boot:  # rear window in the roof panel, then the lid of the boot, then the panel between the lamps
    _b = S.boot
    DITCH = on(TOP, [(DITCH_X, float(SCREEN_EDGE[-1][2]) + .012), (DITCH_X + .006, .5), (DITCH_X + .004, _b["roof"]), (_b["x"][0], _b["z"][0]), (_b["x"][1], _b["z1"][0])])
    _k = int(np.argmin(np.abs(DITCH[:, 2] - _b["z"][0])))
    DITCH_ROOF, DITCH_LID = DITCH[:_k + 1], DITCH[_k:]
    _across = lambda x0, z: on(TOP, [(x, z[1] - (z[1] - z[0]) * (x / x0) ** 2) for x in np.linspace(x0, 0, 14)])
    LID_FRONT, LID_REAR = _across(float(DITCH[_k][0]), (float(DITCH[_k][2]), _b["z"][1])), _across(_b["x"][1], _b["z1"])
    _e = DITCH[-1]
    HATCH_SIDE = on(REAR, [(float(_e[0]), float(_e[1]) - .003), (.612, float(_e[1]) - .06), (.600, .26), (.600, YR)])


CABV = around_y(.35, 1)


def zhood(x):
    return S.zhood[0] + S.zhood[1] * (np.asarray(x) / .69) ** 2


def zcowl(x):
    return -.800 + .092 * (np.asarray(x) / .69) ** 2


HOOD_FRONT = on(TOP, [(x, zhood(x)) for x in np.linspace(0, HOOD_X, 16)])
HOOD_SIDE = on(TOP, [(HOOD_X, float(zhood(HOOD_X))), (HOOD_X + .006, -1.4), (HOOD_X + .006, -1.0), (HOOD_X, float(zcowl(HOOD_X)))])
HOOD_BACK = on(TOP, [(x, zcowl(x)) for x in np.linspace(HOOD_X, 0, 16)])


def arch(wz, a0, a1, n=70):
    return on(SIDE, ring((wz, HUB), ARCH, n, a0, a1), False)


def arch_z(wz, y, s):
    return wz + s * math.sqrt(ARCH ** 2 - ((y - HUB) * AY) ** 2)


def arch_a(y):
    return math.asin((y - HUB) * AY / ARCH)


def full(*half, F=shell):
    """Outline over both sides from the right half: starts and ends on the middle line."""
    h = np.concatenate([half[0], *[c[1:] if np.linalg.norm(c[0] - half[i][-1]) < 2e-3 else c for i, c in enumerate(half[1:])]])
    return h


def both(half_curves, r):
    """Right half curves from the middle line round to the middle line, with corner radii at the joins; closed over both sides."""
    left = [mirrored(c) for c in half_curves[::-1]]
    n = len(half_curves)
    rr = [0, *r, 0, *r[::-1]]
    return join(*half_curves, *left, r=rr, step=.006)


BAND = dict(x=.668, y0=.056, y1=.232)
LAMP_AT, LAMP_R, LAMP_IN, LAMP_K, SUNK = (.578, .144), .0745, (.420, .144), .84, S.sunk  # outer and inner pair; how far they and the grille sit back from the nose


def face_hole(s):
    """Opening for a lamp in the nose, right (1) or left (-1)."""
    return on(FRONT, corners([(s * x, y) for x, y in S.lamp], S.lamp_r, .003), False)


def painted(out):
    half = Mesh()
    # bonnet
    hood = both([HOOD_FRONT, HOOD_SIDE, HOOD_BACK], [.045, .03])
    panel(out, shell, TOP, hood, spacing=.018, back=.01, **BODY)
    # front panel round the grille and the lamps
    by = (BAND['y0'] + BAND['y1']) / 2
    band = on(FRONT, corners([(-BAND['x'], BAND['y0']), (BAND['x'], BAND['y0']), (BAND['x'], BAND['y1']), (-BAND['x'], BAND['y1'])], .014, .004), False)
    holes = [band] if S.face == 'quad' else [on(FRONT, corners(S.band, .016, .004), False)] if S.band else [face_hole(1), face_hole(-1), on(FRONT, corners(S.grille, S.grille_r, .004), False)]
    seam = on(FRONT, [(x, YF if y is None else y) for x, y in S.seam])
    corner = on(TOP, [(HOOD_X, float(zhood(HOOD_X))), (HOOD_X + .001, float(zhood(HOOD_X)) - .03)], False)
    mask = both([HOOD_FRONT, seam, on(FRONT, [(x, YF) for x in np.linspace(S.seam[-1][0], 0, 24)])], [.012, .006])
    panel(out, shell, NOSE, mask, holes, spacing=.014, hole_depth=.030 + SUNK, **BODY)
    # front wing
    a = arch_a(YF)
    wing = join(FD, FT, HOOD_SIDE[::-1], seam, on(SIDE, [(float(seam[-1][2]) + .004, YF), (arch_z(WF, YF, -1), YF)], False),
                arch(WF, math.pi - a, arch_a(SILL_Y)), on(SIDE, [(arch_z(WF, SILL_Y, 1), SILL_Y), (-.585, SILL_Y)], False),
                r=[.006, .010, .008, .014, .006, .005, .010], step=.006)
    panel(half, shell, WRAP, wing, spacing=.015, depth=.016, **BODY)
    # door with its window opening
    door = join(FD, PILLAR, RAIL, DR[::-1], on(SIDE, [(DOOR_Z, SILL_Y), (-.585, SILL_Y)], False), r=[.012, .035, .03, .035, .012], step=.006)
    panel(half, shell, WRAP, door, [DLO], spacing=.016, hole_depth=.010, depth=.022, back=.012, **BODY)
    # the rest of the side: windscreen pillar, roof rail, rear quarter
    b = arch_a(YR)
    lamp_edge = float(HATCH_SIDE[-1][0])
    side = join(DR, RAIL[::-1], PILLAR[::-1], on(TOP, [(.756, -.580), (.728, -.640), (HOOD_X + .002, -.700)]), SCREEN_EDGE, DITCH, HATCH_SIDE, *([BED_EDGE, GATE_SIDE] if S.bed else []),
                on(REAR, [(x, YR) for x in np.linspace(GX, S.quarter, 10)]), on(SIDE, [(S.corner_z, YR), (arch_z(WR, YR, 1), YR)], False),
                arch(WR, arch_a(YR), math.pi - arch_a(SILL_Y)), on(SIDE, [(arch_z(WR, SILL_Y, -1), SILL_Y), (DOOR_Z, SILL_Y)], False),
                r=[.012, .03, .035, .012, .010, .02, .02, *([.012, .008] if S.bed else []), .006, .0, .005, .010], step=.006)
    panel(half, shell, WRAP, side, [*([QLO] if S.qlo else []), TAIL_HOLE], spacing=.016, hole_depth=.012, depth=.016, back=.012, **BODY)
    # roof and tailgate
    head = np.vstack([SCREEN_TOP[::-1]])
    low = on(REAR, [(.600, YR), (0, YR)], False)
    if S.boot:
        panel(out, shell, TOP, both([head, DITCH_ROOF, LID_FRONT], [.03, .02]), [BLO], spacing=.018, gap=.005, hole_depth=.012, back=.012, **BODY)
        panel(out, shell, TOP, both([LID_FRONT[::-1], DITCH_LID, LID_REAR], [.02, .022]), spacing=.018, back=.012, **BODY)
        panel(out, shell, TAILV, both([LID_REAR[::-1], HATCH_SIDE, low], [.018, .012]), spacing=.016, depth=.020, back=.012, **BODY)
        out.put(half, mirror=True)
        return
    roof = both([head, DITCH, HATCH_TOP], [.03, .03])
    panel(out, shell, TOP, roof, spacing=.022, gap=.006, back=.012, **BODY)
    if S.bed:
        foot = on(REAR, [(float(HATCH_SIDE[-1][0]), float(HATCH_SIDE[-1][1])), (0, float(HATCH_SIDE[-1][1]))], False)
        panel(out, shell, CABV, both([HATCH_TOP[::-1], HATCH_SIDE, foot], [.02, .012]), [BLO], spacing=.016, hole_depth=.012, back=.012, **BODY)
        x, z = float(HATCH_SIDE[-1][0]), float(HATCH_SIDE[-1][2])
        panel(out, lower, TOP, on(TOP, corners([(-x - .004, z + .022), (x + .004, z + .022), (x + .014, BED_Z0), (-x - .014, BED_Z0)], .006, .004), False, lower), spacing=.018, **BODY)
        panel(out, shell, around_y(1.5, 1), both([GATE_TOP[::-1], GATE_SIDE, on(REAR, [(GX, YR), (0, YR)], False)], [.018, .012]), spacing=.016, depth=.020, back=.012, **BODY)
        out.put(half, mirror=True)
        return
    gate = both([HATCH_TOP[::-1], HATCH_SIDE, low], [.02, .012])
    panel(out, shell, TAILV, gate, [BLO], spacing=.016, depth=.020, hole_depth=.012, back=.012, **BODY)
    out.put(half, mirror=True)


# window openings
DLO = join(on(SIDE, [(-.355, .470), (.02, .713)]), on(SIDE, [(.02, .713), (.115, .773)]), on(SIDE, [(.115, .773), (.35, .795), (.690, .796)]), on(SIDE, [(.690, .796), (.698, .470)]), on(SIDE, [(.698, .470), (.2, .466), (-.355, .470)]), r=S.dlo_r)
QLO = join(*[on(SIDE, q) for q in S.qlo], r=S.qlo_r) if S.qlo else None
TAILV = CABV if S.bed else around_y(1.0, 1)
_x1, _y1, _ym1, _x0, _y0, _ym0 = S.blo
BLO = join(*[on(TOP if S.boot else REAR, q) for q in ([(-_x1, _y1), (0, _ym1), (_x1, _y1)], [(_x1, _y1), (_x0, _y0)], [(_x0, _y0), (0, _ym0), (-_x0, _y0)], [(-_x0, _y0), (-_x1, _y1)])], r=[S.blo_r] * 4)
_tx = TAILC.to(REAR.hit(shell, np.array([(S.tails["x"], .2)]))[0])[0][0]
_tz = [TAILC.to(SIDE.hit(shell, np.array([(z, y)]))[0])[0][0] for z, y in zip(S.tails["z"], (.14, .29))]
_t0, _t1 = S.tails["y"]
TAIL_HOLE = TAILC.hit(shell, corners([(_tx, _t0), (_tz[0], _t0), (_tz[1], _t1), (_tx, _t1)], S.tails["r"], .003))[0]


def glazing(out, trim):
    """Panes with a dark ceramic edge, and the rubber round them."""
    def pane(o, t, F, chart, loop, band, seal, off=-.0045, **kw):
        edge = inset(F, chart, loop, .0012)
        inner = inset(F, chart, edge, band)
        panel(o, F, chart, edge, off=off, gap=0, roll=.0012, depth=.0045, under=0, spacing=.03, **PANE)
        panel(t, F, chart, edge, [inner], off=off - .0006, gap=0, hole_gap=0, roll=.0006, depth=.004, under=0, hole_depth=.002, spacing=.02, **GLOSSY)
        if seal:
            strip(t, F, chart, inset(F, chart, loop, .0035), .011, off=-.0018, height=.0030, **SEAL)
    t = Mesh()
    for k, loop, w in ((12, DLO, .016), (14, QLO, .020)):
        if loop is None:
            continue
        o = Mesh()
        pane(o, t, shell, WRAP, loop, w, True)
        out.put(o.tag(k), mirror=True)
    trim.put(t, mirror=True)
    o = Mesh()
    pane(o, trim, shell, TOP if S.boot else TAILV, BLO, .032, True)
    out.put(o.tag(11))
    ws = both([SCREEN_BASE, SCREEN_EDGE, SCREEN_TOP], [.03, .045])
    o = Mesh()
    pane(o, trim, shell, FRONT, ws, .034, False, off=-.003)
    out.put(o.tag(10))
    # gutters beside the roof
    g = Mesh()
    strip(g, shell, TOP, (DITCH_ROOF if S.boot else DITCH)[2:-2], .0075, off=-.0035, closed=False, height=.0025, **SEAL)
    trim.put(g, mirror=True)
    # cowl: black, slotted, under the wipers
    cowl = both([HOOD_BACK[::-1], np.vstack([FT[::-1][:1], SCREEN_EDGE[:1]]), SCREEN_BASE[::-1]], [.01, .01])
    panel(trim, shell, TOP, cowl * A(.975, 1, 1), off=-.006, spacing=.02, roll=.001, depth=.003, under=0, **PLASTIC)
    for k in range(-13, 14):
        x = k * .043
        z = float(zcowl(x)) + .036
        p, _ = TOP.hit(shell, np.array([(x, z - .016), (x, z + .016)]), -.006)
        trim.tube(p + A(0, .0008, 0), .0045, seg=8, **SEAL)


def nose_twin(trim, lens, lamps):
    """Lamps under clear covers let into the wings, and a grille between them."""
    y0, y1 = min(p[1] for p in S.lamp), max(p[1] for p in S.lamp)
    half, hl, extra = Mesh(), Mesh(), Mesh()
    hole = face_hole(1)
    panel(half, shell, NOSE, inset(shell, NOSE, hole, -.004), off=-.044 - SUNK * 1.2, gap=0, under=0, spacing=.02, **{**PLASTIC, "mat": (.35, 0, PLAIN)})
    panel(hl, shell, NOSE, inset(shell, NOSE, hole, .0015), off=.0005, gap=0, roll=.003, depth=.010, under=0, spacing=.016, col=(.9, .92, .95), mat=(.02, 0, CLEAR))
    for i, (at, k) in enumerate(S.bowls):
        headlamp(half if i == 0 else extra, hl, at, k)
        q, _ = FRONT.hit(shell, np.array([at]))
        c, o = A(at[0], at[1], float(q[0][2]) + .012 + SUNK), Mesh()
        o.lathe([(-.006, LAMP_R * k + .001), (-.010, LAMP_R * k + .004), (-.004, LAMP_R * k + .008), (.030, LAMP_R * k + .010)], "z", tuple(c), 64, **GLOSSY)
        (half if len(S.bowls) > 1 else extra).put(o, lambda v, n, c=c: (c + (v - c) * RND, n))
    if S.drl:
        strip(half, shell, NOSE, on(FRONT, S.drl, False), .0075, off=-.012, closed=False, height=.004, col=(.34, .345, .36), mat=(.3, 0, LAMP))
    trim.put(half.tag(20), mirror=True), lens.put(hl.tag(20), mirror=True), lamps.put(extra.tag(24), mirror=True)
    gx, g0, g1 = max(p[0] for p in S.grille), min(p[1] for p in S.grille), max(p[1] for p in S.grille)
    loop = on(FRONT, corners(S.grille, S.grille_r, .004), False)
    panel(trim, shell, NOSE, inset(shell, NOSE, loop, -.004), off=-.050, gap=0, under=0, spacing=.03, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    strip(trim, shell, NOSE, inset(shell, NOSE, loop, .003), .006, off=-.004, height=.004, **GLOSSY)
    if S.frame:  # satin frame round the grille
        strip(trim, shell, NOSE, inset(shell, NOSE, loop, -.004), .013, off=-.002, height=.006, **ALU)
    if S.band:  # one black panel across the nose; the lamps and the grille are let into it
        panel(trim, shell, NOSE, inset(shell, NOSE, on(FRONT, corners(S.band, .016, .004), False), -.003), [face_hole(1), face_hole(-1), loop], off=-.012, gap=0, under=0, spacing=.014, roll=.0015, hole_depth=.012, depth=.03, **GLOSSY)
    if S.mesh:  # woven bars behind a frame, and one bright line through the middle
        for y in np.arange(g0 + .010, g1 - .004, .0145):
            row, _ = FRONT.hit(shell, np.stack([np.linspace(-gx, gx, 50), np.full(50, y)], -1), 0)
            trim.tube(row + A(0, 0, .028), .0022, seg=6, **BLACK)
        for x in np.arange(-gx + .010, gx, .0180):
            row, _ = FRONT.hit(shell, np.stack([np.full(8, x), np.linspace(g0, g1, 8)], -1), 0)
            trim.tube(row + A(0, 0, .031), .0020, seg=6, **BLACK)
    for k in range(S.slots):  # painted bars between upright slots
        x = -gx + 2 * gx * (k + .5) / S.slots + gx / S.slots
        if k < S.slots - 1:
            q, _ = FRONT.hit(shell, np.array([(x, (g0 + g1) / 2)]))
            trim.box(q[0] + A(0, 0, .010), (.026, (g1 - g0) / 2 + .004, .010), .006, col=(.5, .5, .5), mat=(.34, 0, 10))
    for k in range(S.blades):
        row, _ = FRONT.hit(shell, np.stack([np.linspace(-gx, gx, 50), np.full(50, g0 + (g1 - g0) * (k + .75) / (S.blades + .5))], -1), 0)
        row = row + A(0, 0, .018)
        prof = [(-.0035, .000), (.0, -.0045), (.0035, 0), (.0030, .022), (-.0030, .022)]
        trim.grid(np.stack([row + A(0, a, b) for a, b in prof], 1), closed_u=True, out=np.stack([A(0, a, b - .01) * np.ones((50, 3)) for a, b in prof], 1).reshape(-1, 3), **BLACK)


def nose_bits(out, trim, lens, lamps):
    if S.face == "twin":
        nose_twin(trim, lens, lamps)
        return louvres(trim)
    # grille: a dark well behind, thin blades across it between the lamp plates, a bright frame round it
    depth = -.052 - SUNK
    ring = on(FRONT, corners([(-.70, .042), (.70, .042), (.70, .244), (-.70, .244)], .02, .004), False)
    panel(trim, shell, NOSE, ring, off=depth, gap=0, under=0, spacing=.03, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    edge = on(FRONT, corners([(-.668, .056), (.668, .056), (.668, .232), (-.668, .232)], .014, .004), False)
    strip(trim, shell, NOSE, inset(shell, NOSE, edge, .004), .006, off=-.004 - SUNK, height=.004, **GLOSSY)
    w = .336
    for k in range(9):
        y = .072 + k * .018
        row, _ = FRONT.hit(shell, np.stack([np.linspace(-w, w, 50), np.full(50, y)], -1), 0)
        row = row + A(0, 0, .014 + SUNK)
        prof = [(-.0020, .000), (.0, -.0035), (.0020, 0), (.0024, .022), (-.0024, .022)]
        trim.grid(np.stack([row + A(0, a, b) for a, b in prof], 1), closed_u=True, out=np.stack([A(0, a, b - .01) * np.ones((50, 3)) for a, b in prof], 1).reshape(-1, 3), **BLACK)
    for x in np.linspace(-.30, .30, 9):
        q, _ = FRONT.hit(shell, np.array([(x, .144)]), 0)
        trim.box(q[0] + A(0, 0, .034 + SUNK), (.0016, .080, .010), .001, seg=1, **BLACK)
    frame = on(FRONT, corners([(-.338, .064), (.338, .064), (.338, .224), (-.338, .224)], .010, .004), False)
    strip(trim, shell, NOSE, frame, .009, off=-.004 - SUNK, height=.005, **ALU)
    # two round lamps a side in a flat black plate
    for s in (1, -1):
        plate = on(FRONT, corners([(s * .346, .060), (s * .664, .060), (s * .664, .228), (s * .346, .228)], .010, .004), False)
        holes = [on(FRONT, circle(c * A(s, 1), r, 60), False) for c, r in ((A(*LAMP_AT), LAMP_R), (A(*LAMP_IN), LAMP_R * LAMP_K))]
        panel(trim, shell, NOSE, plate, holes, off=-.010 - SUNK, gap=0, under=0, spacing=.014, roll=.0015, hole_depth=.012, depth=.03, **{**PLASTIC, 'mat': (.42, 0, PLAIN)})
    louvres(trim)
    # slats on the rear pillar
    m = Mesh()
    for k in range(4 if S.slats else 0):
        q = on(SIDE, [(1.500 + k * .024, .545), (1.420 + k * .024, .690)])
        strip(m, shell, SIDE, q, .0075, off=-.0010, closed=False, height=.0016, **SEAL)
    if m.count:
        trim.put(m, mirror=True)
    half, hl = Mesh(), Mesh()
    headlamp(half, hl, LAMP_AT, 1)
    trim.put(half.tag(20), mirror=True), lens.put(hl.tag(20), mirror=True)
    half, hl = Mesh(), Mesh()
    headlamp(half, hl, LAMP_IN, LAMP_K)
    lamps.put(half.tag(24), mirror=True), lens.put(hl.tag(24), mirror=True)

def louvres(trim):
    """Louvres in the bonnet."""
    for x0, x1, z0, z1 in ((.075, .335, -1.215, -1.085),) if S.louvres else ():
        for s in (1, -1):
            box = on(TOP, corners([(s * x0, z0), (s * x1, z0 + .012), (s * x1, z1 + .012), (s * x0, z1)], .012, .003), False)
            panel(trim, shell, TOP, box, off=.0012, gap=0, roll=.0008, depth=.002, under=0, spacing=.02, col=(.006, .006, .006), mat=(.8, 0, PLAIN))
            strip(trim, shell, TOP, box, .006, off=.0005, height=.0028, **PLASTIC)
            for k in range(6):
                z = z0 + .017 + k * .021
                p, _ = TOP.hit(shell, np.stack([np.linspace(s * (x0 + .008), s * (x1 - .008), 24), np.linspace(z, z + .012, 24)], -1))
                prof = [(.001, -.007), (.0065, .004), (.0060, .0065), (.001, .001)]
                trim.grid(np.stack([p + A(0, a, b) for a, b in prof], 1), closed_u=True, out=np.stack([A(0, a - .002, b * .4) * np.ones((24, 3)) for a, b in prof], 1).reshape(-1, 3), **PLASTIC)


def headlamp(m0, clear0, where, scale, F=None):
    """Round lamp: bezel, bright bowl, daylight ring of light, projector, clear domed glass in front."""
    (x, y), R = where, LAMP_R
    m, clear = Mesh(), Mesh()
    q, _ = FRONT.hit(F or shell, np.array([(x, y)]))
    z = float(q[0][2]) + .012 + SUNK
    at = (x, y, z)
    L = lambda prof, **k: m.lathe(prof, 'z', at, 72, **k)
    L([(-.010, R - .001), (-.014, R - .004), (-.013, R - .009), (.004, R - .012), (.012, R - .013)], **BLACK)
    L([(.012, R - .012), (.020, R - .020), (.022, R - .024)], **CHROME)
    L([(.010, R - .0235), (.0065, R - .026), (.0065, R - .031), (.010, R - .0335)], col=(.34, .345, .36), mat=(.3, 0, LAMP))
    L([(.022, R - .024), (.020, R - .034), (.040, .036), (.046, .033)], **CHROME)
    L([(.018, .034), (.012, .0335), (.010, .0300), (.016, .0280), (.030, .0275)], **ALU)
    L([(.016 - .012 * math.cos(t), .0278 * math.sin(t)) for t in np.linspace(1.45, 0.001, 12)], col=(.05, .055, .06), mat=(.03, .2, PLAIN))
    L([(.05, .034), (.05, .001)], **BLACK)
    for a in range(24):  # facets of the bowl
        t = a / 24 * 2 * math.pi
        m.box((x + math.cos(t) * (R - .018), y + math.sin(t) * (R - .018), z + .019), (.0035, .0035, .002), .001, seg=1, **CHROME)
    clear.lathe([(-.010 - .014 * math.cos(t), (R - .004) * math.sin(t) / math.sin(1.35)) for t in np.linspace(1.35, .001, 16)], 'z', at, 72, col=(.9, .92, .95), mat=(.02, 0, CLEAR))
    size = lambda v, n: (A(*at) + (v - A(*at)) * scale * RND, n)
    m0.put(m, size), clear0.put(clear, size)


def tail_lights(m):
    glow = dict(col=(.75, .012, .008), mat=(.25, 0, TAIL))
    y0, y1 = S.tails['y']
    if S.tails['kind'] == 'round':  # one above the other: brake, and the indicator below
        for y, r, kw in ((y1 - .046, .036, glow), (y0 + .044, .033, dict(col=(.80, .30, .02), mat=(.18, 0, AMBER)))):
            p, _ = REAR.hit(shell, np.array([(S.tails['x'] + (.052 if S.boot else .060), y)]), -.024 if S.boot else -.030)
            at = tuple(p[0])
            m.lathe([(-.010, .001), (-.008, r * .5), (0, r - .004)], 'z', at, 48, **{**kw, 'mat': (.2, 0, kw['mat'][2])})
            m.lathe([(.010, r - .004), (.014, r), (.012, r + .004), (-.010, r + .006)], 'z', at, 48, **CHROME)
        return
    u0, u1 = _tx + .012, _tz[1] - .012  # two bars of light running round the corner, joined at the inner end
    for y in (y0 + .022, y1 - .022):
        strip(m, shell, WRAP_T, TAILC.hit(shell, np.stack([np.linspace(u0, u1, 40), np.full(40, y)], -1))[0], .012, off=-.012, closed=False, height=.004, **glow)
    strip(m, shell, WRAP_T, TAILC.hit(shell, np.stack([np.full(12, u0 + .004), np.linspace(y0 + .022, y1 - .022, 12)], -1))[0], .012, off=-.012, closed=False, height=.004, **glow)


def tail_lamps(trim, lens):
    m, l = Mesh(), Mesh()
    T = dict(spacing=.012, gap=0)
    loop = inset(shell, WRAP_T, TAIL_HOLE, .0015)
    panel(l, shell, WRAP_T, loop, off=.0015, roll=.003, depth=.012, under=0, col=(.55, .01, .008), mat=(.02, 0, REDLENS), **T)
    panel(m, shell, WRAP_T, inset(shell, WRAP_T, TAIL_HOLE, -.006), off=-.042, under=0, col=(.10, .10, .11), mat=(.25, .7, PLAIN), **T)
    # light guides: a glowing frame, brake cells, indicator, reversing lamp
    if S.tails['kind'] != 'grid':
        tail_lights(m)
        trim.put(m.tag(22), mirror=True), lens.put(l.tag(22), mirror=True)
        return
    frame = inset(shell, WRAP_T, TAIL_HOLE, .012)
    strip(m, shell, WRAP_T, frame, .008, off=-.012, height=.004, col=(.75, .012, .008), mat=(.25, 0, TAIL))
    u0, cols, rows = S.tails.get("cells", (.640, 5, 4))
    for i, y in enumerate((.172, .199, .226, .253) if rows == 4 else np.linspace(S.tails["y"][0] + .034, S.tails["y"][1] - .034, rows)):
        kind = AMBER if i == rows - 1 else TAIL
        c = (.80, .30, .02) if i == rows - 1 else (.75, .012, .008)
        if i == 0:
            kind, c = PLAIN, (.8, .8, .82)
        for s in range(cols):
            u = u0 + s * .026
            p, ok = REAR.hit(shell, np.array([(u, y)]), -.026)
            n = grad(shell, p)[0]
            if ok[0]:
                m.box(p[0], (.0105, .0105, .004), .003, seg=2, col=c, mat=(.18, 0, kind))
    trim.put(m.tag(22), mirror=True), lens.put(l.tag(22), mirror=True)


WRAP_T = around_y(1.35, 1)


def closed_end(trim, chart, face, loop, s):
    """What shows when a bumper is gone: the painted-over end of the body with its crash beam on two brackets."""
    panel(trim, shell, chart, loop, off=-.060, gap=.004, roll=.003, depth=.02, under=0, spacing=.03, col=(.035, .036, .038), mat=(.55, 0, GRAIN))
    p, _ = face.hit(shell, np.stack([np.linspace(-.60, .60, 40), np.full(40, -.115)], -1), -.060)
    trim.tube(p - A(0, 0, .008 * s), .020, seg=12, col=(.16, .16, .17), mat=(.45, 1, METAL))
    for x in (-.42, .42):
        q, _ = face.hit(shell, np.array([(x, -.115)]), -.060)
        trim.box(q[0], (.030, .045, .010), .004, seg=2, col=(.16, .16, .17), mat=(.45, 1, METAL))


def bumpers(front, rear, trim):
    # front: from wheel arch to wheel arch
    a = arch_a(YF + .002)
    F = front_skin
    aft = on(SIDE, ring((WF, HUB), ARCH + .001, 40, math.pi - a, math.pi - arch_a(-.232)), False, F)
    s0, s1 = NOSE.to(aft[:1])[0], NOSE.to(aft[-1:])[0]
    line = lambda C, F, a, b, y, y2=None: C.hit(F, np.stack([np.linspace(a, b, 90), np.linspace(y, y2 if y2 is not None else y, 90)], -1))[0]
    top = line(NOSE, F, 0, s0[0], YF, s0[1])
    bot = line(NOSE, F, s1[0], 0, s1[1], -.236)
    loop = both([top, aft, bot], [.006, .012])
    mouth = on(FRONT, corners(S.mouth, S.mouth_r, .003), False, F)
    duct = lambda s: on(FRONT, ring((s * S.duct[0], S.duct[1]), S.duct[2], 60, k=RND[1]) if S.fog else corners([(s * x, y) for x, y in S.duct], S.duct_r, .003), False, F)
    kw = dict(col=(.60, .61, .62), mat=(.17, 1, METAL)) if S.metal else PLASTIC if S.black else {**BODY, 'mat': (.36, 0, BUMPER)}
    panel(front, F, NOSE, loop, [mouth, duct(1), duct(-1)], spacing=.016, roll=.004, depth=.034, hole_depth=.035, **kw)
    closed_end(trim, NOSE, FRONT, loop, 1)
    # openings: mesh and backing
    big = on(FRONT, corners([(-.75, -.19), (.75, -.19), (.75, -.05), (-.75, -.05)] if CAR == "22" else [(-.72, -.215), (.72, -.215), (.72, -.015), (-.72, -.015)], .02), False, F)
    panel(front, F, NOSE, big, off=-.045, gap=0, under=0, spacing=.05, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    m0, m1 = S.mouth[0][1], S.mouth[2][1]
    for k in range(4 if CAR == "22" else int((m1 - m0) / .021)):
        y = (-.150 if CAR == "22" else m0 + .016) + k * .021
        p, _ = FRONT.hit(F, np.stack([np.linspace(-.47, .47, 50) if CAR == "22" else np.linspace(*[s * np.interp(y, [m0, m1], [S.mouth[1][0], S.mouth[2][0]]) for s in (-1, 1)], 50), np.full(50, y)], -1))
        front.tube(p + A(0, 0, .024), .0032, seg=6, caps=False, **BLACK)
    for x in np.linspace(-.44, .44, 34):
        p, _ = FRONT.hit(F, np.array([(x, m0 + .002), (x, -.12), (x, m1 - .004 if CAR != "22" else -.07)]))
        front.tube(p + A(0, 0, .025), .0022, seg=6, caps=False, **BLACK)
    if S.fog:
        lens_, body_ = Mesh(), Mesh()
        headlamp(body_, lens_, S.duct[:2], (S.duct[2] - .006) / LAMP_R, F)
        front.put(body_, mirror=True), front.put(lens_, mirror=True)
    for s in (1, -1) if not S.fog else ():
        for k in range(4):
            y = -.150 + k * .023
            p, _ = FRONT.hit(F, np.array([(s * u, y) for u in np.linspace(.53, .70, 9)]))
            front.tube(p + A(0, 0, .022), .004, seg=6, caps=False, **BLACK)
    # rubber strip across, indicators under it
    m = Mesh()
    if S.strips:
        strip(m, F, NOSE, line(NOSE, F, s0[0] * .965, -s0[0] * .965, .004), .034, closed=False, height=.009, **PLASTIC)
    for s in (1, -1) if S.indicator else ():
        p, _ = FRONT.hit(F, np.array([(s * S.indicator[0], S.indicator[1])]))
        m.box(p[0] + A(0, 0, -.001), (.078, .016, .005), .003, move=lambda q, s=s: q + A(0, 0, 1) * (q[:, :1] * s) * .10, col=(.80, .22, .01), mat=(.10, 0, AMBER))
    if m.count:
        front.put(m)
    # splitter
    sp = both([line(NOSE, F, 0, s1[0] * .97, -.222), line(NOSE, F, s1[0] * .97, 0, -.259)], [.01])
    panel(front, F, NOSE, sp, off=.010, gap=0, roll=.004, under=0, spacing=.02, depth=.02, **PLASTIC)
    # rear
    F = rear_skin
    a = arch_a(YR + .002)
    aft = on(SIDE, ring((WR, HUB), ARCH + .001, 40, a, arch_a(-.232)), False, F)
    s0, s1 = TAILC.to(aft[:1])[0], TAILC.to(aft[-1:])[0]
    top, bot = line(TAILC, F, 0, s0[0], YR, s0[1]), line(TAILC, F, s1[0], 0, s1[1], -.236)
    loop = both([top, aft, bot], [.006, .012])
    lowhole = on(REAR, corners([(-.50, -.226), (.50, -.226), (.50, -.130), (-.50, -.130)], .008, .003), False, F)
    panel(rear, F, TAILC, loop, [lowhole], spacing=.016, roll=.004, depth=.036, hole_depth=.036, **kw)
    closed_end(trim, TAILC, REAR, loop, -1)
    ins = inset(F, TAILC, lowhole, .002)
    pipes = [on(REAR, circle((x, -.182), .043, 40), False, F) for x in S.pipes]
    panel(rear, F, TAILC, ins, pipes, off=-.010, gap=0, under=0, spacing=.02, hole_depth=.03, **PLASTIC)
    for x in (-.30, -.15, 0, .15):
        p, _ = REAR.hit(F, np.array([(x, -.215), (x, -.170), (x, -.130)]))
        rear.box(p[1] + A(0, 0, -.004), (.004, .040, .020), .003, seg=2, **PLASTIC)
    if S.strips:
        strip(rear, F, TAILC, line(TAILC, F, s0[0] * .965, -s0[0] * .965, .052), .034, closed=False, height=.009, **PLASTIC)
    if CAR != "22":
        for s in (1, -1):
            strip(rear, F, TAILC, line(REAR, F, s * .54, s * .65, -.055), .022, closed=False, height=.004, col=(.5, .01, .008), mat=(.12, 0, PLAIN))
    for s in (1, -1) if CAR == "22" else ():  # reflectors
        p, _ = REAR.hit(F, np.array([(s * .60, -.055)]))
        rear.box(p[0], (.055, .011, .004), .003, move=lambda q, s=s: q - A(0, 0, 1) * (np.abs(q[:, :1] * s + .60) - .60) * .30, col=(.5, .01, .008), mat=(.12, 0, PLAIN))


def sills(trim):
    m = Mesh()
    y0, y1 = SILL_Y, -.278
    z0, z1 = arch_z(WF, y0, 1), arch_z(WR, y0, -1)
    s = join(on(SIDE, [(z0, y0), (z1, y0)], False), on(SIDE, [(z1, y0), (z1 - .02, y1)], False), on(SIDE, [(z1 - .02, y1), (z0 + .02, y1)], False), on(SIDE, [(z0 + .02, y1), (z0, y0)], False), r=[.004, .01, .01, .004])
    panel(m, shell, SIDE, s, off=S.skirt, gap=.002, roll=.004, spacing=.025, under=0, **({} if S.skirt < .02 else dict(depth=S.skirt + .015)), **PLASTIC)
    # wheel arch liners, seen past the tyres, with the lip folded in
    for wz in (WF, WR):
        a = np.linspace(-.42, math.pi + .42, 60)
        lip = np.stack([np.full(60, .0), HUB + ARCH * np.sin(a) / AY, wz + ARCH * np.cos(a)], -1)
        xo = half_width(lip[:, 2], np.maximum(lip[:, 1], -.24)) - .014
        rows = []
        for x, r in ((0, .001), (-.02, .006), (-.05, .012), (-.15, .014), (-.27, .010), (-.40, -.02)):
            rows.append(np.stack([np.maximum(xo + x, .46), HUB + (ARCH + r) * np.sin(a) / AY, wz + (ARCH + r) * np.cos(a)], -1))
        m.grid(np.array(rows), out=lambda q, wz=wz: A(0, HUB, wz) - q * A(0, 1, 1), col=(.014, .014, .014), mat=(.9, 0, GRAIN))
        th = np.linspace(-.42, math.pi + .42, 40)
        disc = np.stack([np.stack([np.full(40, .47), HUB + r * np.sin(th) / AY, wz + r * np.cos(th)], -1) for r in (.02, .15, .28, ARCH)])
        m.grid(disc, out=A(1, 0, 0), col=(.010, .010, .010), mat=(.95, 0, PLAIN))
    trim.put(m, mirror=True)
    # underbody: flat floor, engine guard, tunnel and silencer
    trim.box((0, -.272, .12), (.70, .008, .88), .006, col=(.02, .02, .02), mat=(.8, 0, GRAIN))
    trim.box((0, -.262, -1.32 if S.bed else -1.48), (.43, .008, .36), .006, move=lambda q: q + A(0, 1, 0) * np.maximum(0, -q[:, 2:3]) * .12, **ALU)
    trim.box((0, -.245, 1.45), (.44, .012, .40), .01, col=(.02, .02, .02), mat=(.8, 0, GRAIN))


def cladding(front, rear, trim):
    """Black mouldings round the wheel arches and along the foot of the doors; shut line and glass bar of the rear doors."""
    m = Mesh()
    R, W = ARCH + .023, .046
    for wz, F, chart, bump, y, side in ((WF, front_skin, NOSE, front, YF, -1), (WR, rear_skin, TAILC, rear, YR, 1)):
        a, lo, b = math.asin((y - HUB) * AY / R), math.asin((SILL_Y - .010 - HUB) * AY / R), math.asin((-.236 - HUB) * AY / R)
        if side < 0:
            body, end = (lo, math.pi - a), (math.pi - a, math.pi - b)
        else:
            body, end = (a, math.pi - lo), (b, a)
        strip(m, shell, SIDE, on(SIDE, ring((wz, HUB), R, 90, *body), False), W, closed=False, height=.010, **PLASTIC)
        o = Mesh()
        strip(o, F, SIDE, on(SIDE, ring((wz, HUB), R, 40, *end), False, F), W, closed=False, height=.010, **PLASTIC)
        bump.put(o, mirror=True)
    y1 = -.140
    z = lambda wz, y, s: wz + s * math.sqrt((R + .022) ** 2 - ((y - HUB) * AY) ** 2)
    ys = np.linspace(SILL_Y + .001, y1, 12)
    foot = corners([(z(WF, ys[0], 1), ys[0]), (z(WR, ys[0], -1), ys[0]), (z(WR, y1, -1), y1), (z(WF, y1, 1), y1)], [.004, .004, .012, .012], .004)
    panel(m, shell, SIDE, on(SIDE, foot, False), off=.010, gap=0, roll=.005, depth=.016, under=0, spacing=.025, **PLASTIC)
    if S.five:
        zd, top = S.five
        y0 = HUB + math.sqrt(R ** 2 - (zd - WR) ** 2) / AY
        strip(m, shell, SIDE, on(SIDE, [(zd - .004, y0), (zd, .32), (zd, .466)] if top else [(zd - .002, y0), (zd, .32), (zd, .47), (zd - .018, .64), (zd - .046, .800)]), .0042, off=-.0006 if top else .0012, closed=False, height=.0009, **SEAL)
    if S.five and S.five[1]:
        strip(m, shell, SIDE, on(SIDE, [(zd, .468), (zd - .012, top)], False), .034, off=-.0035, closed=False, height=.0035, **GLOSSY)
    trim.put(m, mirror=True)


def build():
    parts = {k: Mesh() for k in ('Steer', 'Wheel', 'Caliper', 'Crew', 'Cabin', 'Paint', 'Trim', 'Lamps', 'FrontBumper', 'RearBumper', 'Lens', 'Glass')}
    painted(parts['Paint'])
    glazing(parts['Glass'], parts['Trim'])
    nose_bits(parts['Trim'], parts['Trim'], parts['Lens'], parts['Lamps'])
    tail_lamps(parts['Trim'], parts['Lens'])
    bumpers(parts['FrontBumper'], parts['RearBumper'], parts['Trim'])
    sills(parts['Trim'])
    if S.clad:
        cladding(parts['FrontBumper'], parts['RearBumper'], parts['Trim'])
    return parts


