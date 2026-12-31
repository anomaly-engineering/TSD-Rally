# The buggies (Car40 to Car42): a tube frame, body panels hung on it, an engine in the open, arms and coil-over shocks.
# Drawn at real size, wheels at z -1.35 and 1.15. Arm and Shock run from x 0 to 1; the game turns and stretches them between their ends.
from hatch import *
import interior
import wheels
from fittings import lamp_pod, VINYL

B = NS_ = S.buggy
KIND = B['kind']                      # 0 sand rail, 1 side-by-side, 2 dune racer
AXF, AXR, HUBY = -1.35, 1.15, -.205   # wheels at rest
TX = 0.735                            # the frame beside the seats
W_, H_, B_ = spline(B['W']), spline(B['H']), spline(B['B'])
FRAME = dict(col=(.5, .5, .5), mat=(.30, 0, SECOND)) if B['frame'] == 'second' else dict(col=(.016, .016, .017), mat=(.36, .1, PLAIN))
BLACKTUBE = dict(col=(.018, .018, .019), mat=(.40, .1, PLAIN))
CAST = dict(col=(.36, .36, .37), mat=(.46, 1, METAL))
SHEET = dict(col=(.50, .51, .53), mat=(.34, 1, METAL))
TI = dict(col=(.42, .38, .34), mat=(.24, 1, METAL))
SATIN = dict(col=(.020, .020, .021), mat=(.45, .2, PLAIN))


def body(p):
    x, y, z = np.abs(p[..., 0]), p[..., 1], p[..., 2]
    cr, s0, s1 = B['crease']
    if KIND != 1:   # on the nose the crease comes down with the bonnet, so its edge can be seen from above
        cr = smin(0 * z + cr, H_(z) - .095, .06)
    w = W_(z)
    side = x - smin(w - s0 * (cr - y), w - s1 * (y - cr), .020)
    n0, n2, n1 = B['nose']
    nose = n0 + n2 * (x / .75) ** 2 + n1 * (y - .1) - z
    t0, t1 = B['tail']
    tail = z - (t0 - .03 * (x / .75) ** 4 - t1 * (y - .1))
    power = B['power'] * ease(.30, .25, x) * ease(-1.70, -1.2, z) * ease(-.55, -.80, z)
    top = (y - (H_(z) - B['crown'] * (x / .75) ** 2 + power)) * .95
    f = smax(side, nose, B['k'][0])
    f = smax(f, tail, .05)
    f = smax(f, top, B['k'][1])
    return smax(f, B_(z) - y, .05)


F = body
Z0 = -.70
NOSE = around_y(Z0, -1)
WRAP = around_z(.22, .02)
def lay(v, pts, smooth=True): return on(v, pts, smooth, F)
ZE, ZD = -.600, .735                    # front and back of the side panels


def edge(target, ze):
    """Line round the nose from the middle to the side at z = ze, at the height target(z)."""
    q = SIDE.hit(F, np.array([(ze, float(target(ze)))]))[0]
    a = np.linspace(0, float(NOSE.to(q)[0][0]), 110)
    y = np.full(110, float(target(-1.2)))
    n0 = B["nose"][0] + .03
    for _ in range(40):
        p = NOSE.hit(F, np.stack([a, y], -1))[0]
        y = .7 * y + .3 * target(np.maximum(p[:, 2], n0))
    k = np.ones(9) / 9
    y = np.convolve(np.concatenate([y[4:0:-1], y, np.full(4, y[-1])]), k, "valid")
    return NOSE.hit(F, np.stack([a, y], -1))[0]


def bolts(m, pts, r=.0085, n=None, **kw):
    """Quarter-turn fasteners on the surface."""
    for p in pts:
        g = grad(F, p[None])[0]
        t = unit(np.cross(g, A(0, 0, 1) if abs(g[2]) < .8 else A(0, 1, 0)))
        b = np.cross(g, t)
        o = Mesh()
        o.lathe([(-.001, r), (.0012, r), (.0022, r * .80), (.0018, r * .72), (.0016, .001)], 'x', (0, 0, 0), 18, split=40, **{**STEEL, **kw})
        o.box((.0019, 0, 0), (.0007, .0010, r * .62), .0004, seg=1, **BLACK)
        m.put(o, lambda v, q: (p + v[:, :1] * g + v[:, 1:2] * b + v[:, 2:] * t, q[:, :1] * g + q[:, 1:2] * b + q[:, 2:] * t))


def tubes(m, paths, r=.021, bend=.09, mirror=True, mat=None):
    o = Mesh()
    for p in paths:
        o.tube(p, r, seg=18, bend=bend, **(mat or FRAME))
    m.put(o, mirror=mirror)


def gusset(m, c, a, b, size=.070, mirror=True, mat=None):
    """Three-cornered plate welded into the corner c between two tubes going towards a and b."""
    c, a, b = map(lambda q: np.array(q, float), (c, a, b))
    u, v = unit(a - c), unit(b - c)
    n = unit(np.cross(u, v))
    pts = [c + u * .008 + v * .008, c + u * size + v * .010, c + u * size * .5 + v * size * .5, c + u * .010 + v * size]
    o = Mesh()
    o.loft([np.array(pts) + n * s for s in (-.0025, .0025)], **(mat or FRAME))
    m.put(o, mirror=mirror)


# ---- body panels

def nose_panels(paint, trim):
    """Bonnet and lower nose of the two long-nosed ones."""
    top = edge(lambda z: H_(z) - B['drop'], ZE)
    q = SIDE.hit(F, np.array([(ZE, float(B_(ZE)) + .062)]))[0]
    a = np.linspace(0, float(NOSE.to(q)[0][0]), 110)
    zs = NOSE.hit(F, np.stack([a, np.full(110, -.02)], -1))[0][:, 2]     # how far forward the side is there
    low = NOSE.hit(F, np.stack([a, B_(np.maximum(zs, B["nose"][0] + .03)) + .062], -1))[0]
    e0, e1 = top[-1], low[-1]
    aft = lay(SIDE, [(ZE, float(e0[1])), (ZE, float(e1[1]))], False)
    back = lay(TOP, [(x, ZE - .03 * (1 - (x / e0[0]) ** 2)) for x in np.linspace(float(e0[0]), 0, 16)])
    holes = []
    if KIND == 2:
        holes = [lay(FRONT, corners(B['band'], .016, .004), False)]
    panel(paint, F, NOSE, both([top, aft, low[::-1]], [.012, .012]), holes, spacing=.018, hole_depth=.03, back=.010, **BODY)
    vents = []
    for s in (1, -1):
        for k in range(B['vents']):
            z = -1.02 + k * .052
            vents.append(lay(TOP, corners([(s * .10, z), (s * .235, z + .012), (s * .235, z + .034), (s * .10, z + .022)], .008, .003), False))
    panel(paint, F, TOP, both([top, back], [.012]), vents, spacing=.018, hole_depth=.016, back=.010, **BODY)
    if vents:
        v = lay(TOP, corners([(-.28, -1.05), (.28, -1.05), (.28, -.82), (-.28, -.82)], .02), False)
        panel(trim, F, TOP, v, off=-.022, gap=0, under=0, spacing=.05, **SATIN)
    # rubber along the back edge of the bonnet, fasteners round it
    strip(trim, F, TOP, back, .016, off=0, closed=False, height=.007, **SEAL)
    strip(trim, F, TOP, back * A(-1, 1, 1), .016, off=0, closed=False, height=.007, **SEAL)
    pts = [top[int(k)] for k in np.linspace(14, 104, 6)]
    pts = [NOSE.hit(F, NOSE.to((q + A(0, -.030, 0))[None]))[0][0] for q in pts]
    bolts(trim, pts), bolts(trim, [q * A(-1, 1, 1) for q in pts])


def doors(paint, trim):
    """Side panels, screwed to the frame; on the side-by-side they are doors with a handle and hinges."""
    o, t = Mesh(), Mesh()
    d = B['door']
    top = lay(SIDE, [(ZE + (ZD - ZE) * k / (len(d) - 1), y) for k, y in enumerate(d)])
    base = -.205
    loop = join(lay(SIDE, [(ZE, base), (ZE, d[0])], False), top, lay(SIDE, [(ZD, d[-1]), (ZD, base)], False), lay(SIDE, [(ZD, base), (ZE, base)], False), r=[.03, .05, .05, .03])
    panel(o, F, SIDE, loop, spacing=.020, back=.010, roll=.003, **BODY)
    strip(t, F, SIDE, inset(F, SIDE, loop, .004)[: 0 + len(loop)], .006, off=.0002, height=.0012, **SEAL)
    if KIND == 1:
        z0, y0 = .590, .255
        cup = lay(SIDE, corners([(z0 - .075, y0 - .024), (z0 + .075, y0 - .024), (z0 + .075, y0 + .024), (z0 - .075, y0 + .024)], .022, .002), False)
        panel(t, F, SIDE, cup, off=.0008, gap=0, roll=.0005, depth=.001, under=0, spacing=.02, **GLOSSY)
        q = SIDE.hit(F, np.array([(z0, y0)]))[0][0]
        t.tube([q + A(-.004, 0, -.066), q + A(.017, 0, -.050), q + A(.017, 0, .050), q + A(-.004, 0, .066)], .0085, seg=12, bend=.02, **BLACKTUBE)
        for y in (-.10, .20):
            q = SIDE.hit(F, np.array([(ZE + .012, y)]))[0][0]
            t.tube([q + A(.006, -.035, 0), q + A(.006, .035, 0)], .010, seg=14, **BLACKTUBE)
            t.box(q + A(.002, 0, .035), (.003, .022, .035), .002, seg=1, **SATIN)
    else:
        pts = SIDE.hit(F, np.array([(ZE + .03, y) for y in (-.17, .05, d[0] - .05)] + [(ZD - .03, y) for y in (-.17, .05, d[-1] - .05)] + [(-.16, -.18), (.28, -.18)]))[0]
        bolts(t, list(pts))
    # inside of the panel: a plain card
    panel(t, F, SIDE, lay(SIDE, corners([(ZE + .02, -.20), (ZD - .02, -.20), (ZD - .02, min(d) - .02), (ZE + .02, min(d) - .02)], .03, .004), False), off=-.030, gap=0, roll=.004, depth=.02, under=0, spacing=.05, **{**interior.CARD, 'e': 1})
    paint.put(o, mirror=True), trim.put(t, mirror=True)


def clam(paint, trim, lamps, lens, front):
    """Side-by-side: bonnet, wings over the wheels, black band with the lamps, lower grille, bed at the back."""
    R, HY, yb_ = B['arch'], -.140, .100
    o, t = Mesh(), Mesh()
    hx = .47
    zf = lambda x: float(TOP.hit(F, np.array([(x, -1.0)]))[0][0][0]) * 0 + B['nose'][0] + .095 + .10 * (x / .75) ** 2
    hood_f = lay(TOP, [(x, zf(x)) for x in np.linspace(0, hx, 14)])
    hood_s = lay(TOP, [(hx, zf(hx)), (hx + .02, -1.2), (hx + .10, ZE - .02)])
    hood_b = lay(TOP, [(x, ZE - .02 - .03 * (1 - (x / (hx + .10)) ** 2)) for x in np.linspace(hx + .10, 0, 16)])
    scoop = [lay(TOP, corners([(s * .13, -.98), (s * .33, -.96), (s * .33, -.82), (s * .13, -.84)], .02, .003), False) for s in (1, -1)]
    panel(paint, F, TOP, both([hood_f, hood_s, hood_b], [.04, .02]), scoop, spacing=.018, hole_depth=.02, back=.010, **BODY)
    for s in (1, -1):
        for k in range(6):
            p = TOP.hit(F, np.stack([np.linspace(s * .135, s * .325, 20), np.full(20, -.965 + k * .024)], -1), -.006)[0]
            trim.grid(np.stack([p + A(0, -.010, .010), p + A(0, .003, -.004), p + A(0, .001, -.007), p + A(0, -.012, .007)], 1), closed_u=True, out=A(0, 1, 0), **PLASTIC)
    panel(trim, F, TOP, lay(TOP, corners([(-.36, -1.01), (.36, -1.01), (.36, -.79), (-.36, -.79)], .02), False), off=-.030, gap=0, under=0, spacing=.05, **SATIN)
    # wing
    ang = lambda y: math.asin((y - HY) / R)
    arc = lambda z0, a, b: lay(SIDE, np.stack([z0 + R * np.cos(np.linspace(a, b, 50)), HY + R * np.sin(np.linspace(a, b, 50))], -1), False)
    ylo, yf = -.200, .085
    a0, a1 = ang(ylo), math.pi - ang(yf)
    cx = .66
    q = lay(SIDE, [(AXF + R * math.cos(a1), yf)] * 3, False)
    corner = lay(FRONT, [(cx, yf), (cx, .20), (cx - .02, B['faceTop'])])
    lead = lay(TOP, [(cx - .02, zf(cx - .02)), (hx, zf(hx))])
    door = lay(SIDE, [(ZE, ylo), (ZE, B['door'][0] + .01)], False)
    over = lay(TOP, [(.755, ZE), (hx + .10, ZE - .02)], False)
    wing = join(door, over, hood_s[::-1], lead[::-1], corner[::-1], arc(AXF, a1, a0), lay(SIDE, [(AXF + R * math.cos(a0), ylo), (ZE, ylo)], False), r=[.015, .006, .03, .03, .03, .02, .02])
    panel(o, F, WRAP, wing, spacing=.018, back=.010, roll=.003, **BODY)
    # face: one black band from side to side, lamps and mesh in it
    face = both([lay(FRONT, [(0, yf), (cx, yf)], False), corner, lead * A(1, 1, 1), hood_f[::-1]], [.03, .02, .02])
    band = lay(FRONT, corners(B['band'], [.03, .03, .02, .02], .004), False)
    panel(paint, F, FRONT, face, [band], spacing=.016, hole_depth=.030, back=.010, **BODY)
    # rubber lip round the arch, liner over the wheel
    lip = arc(AXF, math.pi - ang(yf + .065), a0)
    strip(t, F, SIDE, lip, .030, off=.001, closed=False, height=.010, **PLASTIC)
    for z0, x0 in ((AXF, .40), (AXR, .42)):
        a = np.linspace(-.14, math.pi - ang(yf + .012), 44) if z0 < 0 else np.linspace(ang(yb_ + .012), math.pi + .14, 44)
        out_, ok = SIDE.hit(F, np.stack([z0 + R * np.cos(a), np.maximum(HY + R * np.sin(a), -.19)], -1))
        wide = np.where(ok, np.minimum(out_[:, 0] - .022, .765), .60)
        L = lambda x, r: np.stack([np.broadcast_to(x, 44), HY + r * np.sin(a), z0 + r * np.cos(a)], -1)
        t.grid(np.stack([L(wide, R + .006), L(x0, R + .006), L(x0 - .005, R - .05), L(x0 - .005, .05)]), out=lambda q, z0=z0: A(.9, HY, z0) - q, **SATIN)
    # bed: sides, gate, liner
    bx, zb, ze, yb = .600, .800, 1.560, .100
    side = [lay(SIDE, [(ZD + .012, ylo), (ZD + .012, B['door'][-1] + .02)], False), lay(TOP, [(.745, ZD + .012), (bx, ZD + .012)], False), lay(TOP, [(bx, ZD + .012), (bx, ze)], False),
            lay(TOP, [(bx, ze), (.655, ze)], False), lay(REAR, [(.665, float(H_(1.5)) - .03), (.665, yb)], False)]
    b0, b1 = math.pi - ang(ylo), ang(yb)
    side += [arc(AXR, b1, b0), lay(SIDE, [(AXR + R * math.cos(b0), ylo), (ZD + .012, ylo)], False)]
    panel(o, F, WRAP, join(*side, r=[.015, .006, .02, .012, .012, .02, .02]), spacing=.018, back=.010, roll=.003, **BODY)
    strip(t, F, SIDE, arc(AXR, b0, ang(yb + .065)), .030, off=.001, closed=False, height=.010, **PLASTIC)
    gate = both([lay(REAR, [(0, yb), (.655, yb)], False), lay(REAR, [(.655, yb), (.655, float(H_(1.5)) - .03)], False), lay(TOP, [(.645, ze + .004), (0, ze + .012)], False)], [.02, .02])
    panel(paint, F, REAR, gate, spacing=.018, back=.010, **BODY)
    y1, y2 = float(H_(1.2)), .20
    loop = np.array([(x, 0, z) for x, z in corners([(-bx, zb), (bx, zb), (bx, ze), (-bx, ze)], .03, .01)], float)
    rows = [loop + A(0, y, 0) for y in (y1 - .008, y2 + .03, y2)]
    c = A(0, 0, (zb + ze) / 2)
    trim.grid(np.array(rows), closed_u=True, out=lambda q: (c - q) * A(1, 0, 1), **PLASTIC)
    trim.box((0, y2 - .004, (zb + ze) / 2), (bx, .005, (ze - zb) / 2), .003, **PLASTIC)
    for k in np.linspace(-.48, .48, 9):
        trim.box((k, y2 + .003, (zb + ze) / 2), (.016, .004, (ze - zb) / 2 - .03), .003, seg=1, **PLASTIC)
    paint.put(o, mirror=True), trim.put(t, mirror=True)
    # lower front: black bar and mesh between the wheels
    front.box((0, -.03, -1.655), (.36, .115, .075), .035, **PLASTIC)
    front.box((0, -.03, -1.734), (.26, .060, .003), .002, seg=1, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    for k in range(6):
        front.box((0, -.080 + k * .020, -1.738), (.255, .0022, .004), .001, seg=1, **BLACK)
    for x in np.linspace(-.24, .24, 17):
        front.box((x, -.03, -1.7365), (.0018, .058, .003), .001, seg=1, **BLACK)


def face_band(front, trim, lamps, lens):
    """What sits in the black band of the nose: backing, mesh, round lamps with a bar of light."""
    b = np.array(B['band'])
    x1, y0, y1 = b[:, 0].max(), b[:, 1].min(), b[:, 1].max()
    lx, ly, scale = B['lamp']
    back = lay(FRONT, corners([(-x1 - .012, y0 - .012), (x1 + .012, y0 - .012), (x1 + .012, y1 + .012), (-x1 - .012, y1 + .012)], .02, .004), False)
    holes = [lay(FRONT, circle((s * lx, ly), LAMP_R * scale + .002, 60), False) for s in (1, -1)]
    panel(trim, F, FRONT, back, holes, off=-.020, gap=0, under=0, spacing=.025, hole_depth=.05, **GLOSSY)
    gx = lx - LAMP_R * scale - .035
    for k in range(int((y1 - y0 - .03) / .017)):
        p = FRONT.hit(F, np.stack([np.linspace(-gx, gx, 40), np.full(40, y0 + .022 + k * .017)], -1), -.012)[0]
        trim.tube(p, .0026, seg=6, **BLACK)
    for x in np.linspace(-gx, gx, 30):
        p = FRONT.hit(F, np.array([(x, y0 + .016), (x, (y0 + y1) / 2), (x, y1 - .016)]), -.013)[0]
        trim.tube(p, .0020, seg=6, **BLACK)
    fr = lay(FRONT, corners([(-gx - .012, y0 + .012), (gx + .012, y0 + .012), (gx + .012, y1 - .012), (-gx - .012, y1 - .012)], .012, .004), False)
    strip(trim, F, FRONT, fr, .010, off=-.010, height=.006, col=(.55, .56, .58), mat=(.28, 1, METAL))
    h, g = Mesh(), Mesh()
    headlamp(h, g, (lx, ly), scale, F)
    p = FRONT.hit(F, np.stack([np.linspace(lx - .085, min(lx + .070, x1 - .030), 24), np.full(24, y0 + .014)], -1), -.014)[0]
    h.tube(p, .0045, seg=8, col=(.34, .345, .36), mat=(.3, 0, LAMP))
    lamps.put(h.tag(20), mirror=True), lens.put(g.tag(20), mirror=True)


# ---- frame

def frame(t):
    f = FRAME
    k = KIND
    a0, a1, a2 = B['cage']                    # foot of the front post, its top, top of the main hoop
    hoop = (a2[0] + .012, .30, a2[2] + .10)
    zh = .700 if k == 1 else .762
    foot = (TX - .012, -.225, zh)
    M = lambda *q: tubes(t, q)
    waist = a0[1]
    M([a0, (a0[0] - .02, a0[1] + .10, a0[2] + .10), a1, (a2[0], a2[1], a1[2] + .20), a2])
    M([foot, (TX - .010, waist - .04, zh), (a2[0] + .03, a2[1] - .26, a2[2] + .03), a2])
    M([(TX + .002, -.228, -.590), (TX + .010, .150, -.590), a0])
    M([(.22, -.150, -1.66 if k != 1 else -1.60), (.33, -.215, -1.05), (TX - .03, -.232, -.60), (TX - .012, -.232, .70), (.37, -.170, .98), (.34, -.100, 1.52)])
    for z in (-.58, .06, .70):
        tubes(t, [[(-TX + .015, -.232, z), (TX - .015, -.232, z)]], .019, mirror=False)
    # across
    w1, w2 = a1[0], a2[0]
    tubes(t, [[(-w1, a1[1], a1[2]), (0, a1[1] + .012, a1[2] - .012), (w1, a1[1], a1[2])], [(-w2, a2[1], a2[2]), (w2, a2[1], a2[2])], [(-TX + .02, waist - .02, .694), (TX - .02, waist - .02, .694)]], .021, mirror=False)
    tubes(t, [[(-w2 + .01, a2[1] - .02, a2[2] + .005), (.70, waist, .690)], [(w2 - .01, a2[1] - .02, a2[2] + .005), (-.70, waist, .690)]], .017, mirror=False)
    tubes(t, [[(-w1 + .01, a1[1] + .004, a1[2] + .02), (w2 - .01, a2[1], a2[2] - .02)], [(w1 - .01, a1[1] + .004, a1[2] + .02), (-w2 + .01, a2[1], a2[2] - .02)]], .015, mirror=False)
    # back stays and engine cradle
    e = B['stay']
    # One tube from the hoop over the engine, down behind the lamps and into the lower rail, so the frame closes on itself.
    end = [(.500, .215, 1.480)] if k == 1 else [(e[1][0] - .005, .10, e[1][2] + .035), (.34, -.100, 1.52)]
    M([a2, (a2[0] - .03, a2[1] - .05, a2[2] + .10), e[0], *e[1:], *end])
    if k == 1:
        for s in (-1, 1):   # foot plates on the bed
            t.box((s * .500, .208, 1.482), (.045, .005, .045), .003, seg=1, **SATIN)
    else:
        tubes(t, [[(-e[1][0], e[1][1], e[1][2]), (e[1][0], e[1][1], e[1][2])], [(-.34, -.100, 1.50), (.34, -.100, 1.50)]], .019, mirror=False)
        gusset(t, e[1], e[0], end[0]), gusset(t, end[1], (.35, -.17, .98), end[0])
    M([(TX - .02, waist - .02, .70), (.46, .33, 1.02), e[0]])
    tubes(t, [[(-e[0][0], e[0][1], e[0][2]), (e[0][0], e[0][1], e[0][2])]], .019, mirror=False)
    for c, p, q in ((a1, a0, a2), (a2, a1, foot), (a0, a1, (TX, -.2, a0[2]))):
        gusset(t, c, p, q)
    # shock towers: the shocks hang at x .40, y .34
    for z in (AXF, AXR):
        if k != 1 or z > 0:
            tubes(t, [[(.335, -.17, z - .10), (.375, .345, z - .035), (0, .375, z - .035), (-.375, .345, z - .035), (-.335, -.17, z - .10)], [(.335, -.17, z + .10), (.375, .345, z + .035), (0, .375, z + .035), (-.375, .345, z + .035), (-.335, -.17, z + .10)]], .017, .05, False)
        o = Mesh()
        for s in (-1, 1):
            o.box((.395, .335, z + s * .034), (.030, .036, .004), .003, seg=1, **SATIN)
        o.lathe([(-.048, .001), (-.048, .011), (.048, .011), (.048, .001)], 'z', (.40, .34, z), 6, split=20, **STEEL)
        for y in (-.10, .02):   # brackets of the arms
            for s in (-1, 1):
                o.box((.330, y, z + s * .15), (.030, .030, .022), .006, seg=2, **SATIN)
                o.lathe([(-.034, .001), (-.034, .010), (.034, .010), (.034, .001)], 'z', (.345, y, z + s * .15), 6, split=20, **STEEL)
        t.put(o, mirror=True)
    # wind deflector rail and grab handle for the co-driver
    tubes(t, [[(.50, .455, -.36), (.46, .52, -.30), (.27, .52, -.30), (.23, .455, -.36)]], .012, .04, False, BLACKTUBE)


# ---- machinery

def rod_end(m, at, r=.020):
    m.lathe([(-.012, r * .55), (-.012, r), (.012, r), (.012, r * .55)], 'z', at, 20, split=30, **STEEL)


def arm(m):
    """Upper and lower wishbone and the drive shaft, from the frame (0) to the hub (1)."""
    P = dict(BLACKTUBE)
    for y0, y1, r in ((0, -.055, .017), (.12, .075, .014)):
        for s in (-1, 1):
            m.tube([(.0, y0, s * .150), (.35, y0 + (y1 - y0) * .35, s * .105), (.93, y1, s * .018)], r, seg=14, bend=.12, **P)
            rod_end(m, (.0, y0, s * .150))
        m.tube([(.40, y0 + (y1 - y0) * .4, -.098), (.40, y0 + (y1 - y0) * .4, .098)], r * .85, seg=12, **P)
        m.lathe([(-.020, .001), (-.020, .022), (.012, .024), (.022, .016), (.024, .001)], 'y', (.955, y1, 0), 20, split=30, **STEEL)
    m.box((.60, -.030, 0), (.10, .004, .072), .003, seg=1, **SATIN)
    for s in (-1, 1):
        m.box((.74, .004, s * .030), (.055, .034, .004), .003, seg=1, **SATIN)
    m.tube([(-.05, .035, .030), (1.0, .010, .015)], .0125, seg=16, col=(.32, .32, .33), mat=(.30, 1, METAL))
    for a, b, q in ((-.02, .20, 1), (.98, .78, -1)):   # rubber boots
        n = 6
        prof = []
        for i in range(n):
            u = i / n
            r = .044 * (1 - u) + .018 * u
            prof += [(a + (b - a) * (u + .02), r), (a + (b - a) * (u + .09), r - .008)]
        prof = [(x, r) for x, r in prof] if q > 0 else [(x, r) for x, r in prof][::-1]
        m.lathe(prof, 'x', (0, .035 if q > 0 else .012, .028 if q > 0 else .016), 24, split=20, **SEAL)
    m.tube([(.03, .055, -.055), (.96, .030, -.060)], .0085, seg=12, **STEEL)      # track rod
    m.tube([(-.02, .10, .06), (.30, .13, .075), (.70, .06, .04), (.95, .05, .02)], .0045, seg=8, bend=.1, **SEAL)


def shock(m):
    """Coil-over from the tower (0) to the arm (1); real length about .55."""
    D = dict(col=(.60, .61, .63), mat=(.24, 1, METAL))
    k = 1 / .55
    X = lambda q: [(a * k, r) for a, r in q]
    m.lathe(X([(.025, .001), (.025, .030), (.035, .034), (.330, .034), (.338, .029), (.340, .010)]), 'x', (0, 0, 0), 32, split=30, **D)
    m.lathe(X([(.340, .010), (.530, .010)]), 'x', (0, 0, 0), 20, **CHROME)
    m.lathe(X([(.488, .012), (.488, .050), (.498, .052), (.504, .030), (.530, .018)]), 'x', (0, 0, 0), 32, split=30, **SATIN)
    for x in (.060, .072):
        m.lathe(X([(x, .034), (x, .051), (x + .009, .051), (x + .009, .034)]), 'x', (0, 0, 0), 24, split=20, col=(.03, .03, .032), mat=(.30, .6, METAL))
    for x in (0, .55):
        m.lathe([(-.016, .010), (-.016, .021), (.016, .021), (.016, .010)], 'z', (x * k, 0, 0), 20, split=30, **STEEL)
    n = 7.5
    s = np.linspace(0, 1, 230)
    a = s * n * 2 * math.pi
    path = np.stack([(.084 + s * .402) * k, .0435 * np.cos(a), .0435 * np.sin(a)], -1)
    q = path * A(1 / k, 1, 1)
    o = Mesh()
    o.tube(q, .0062, seg=10, col=B['spring'], mat=(.32, 0, PLAIN))
    m.put(o, lambda v, n: (v * A(k, 1, 1), unit(n / A(k, 1, 1))))
    m.lathe(X([(.05, .001), (.05, .022), (.06, .025), (.24, .025), (.25, .020), (.252, .001)]), 'x', (0, .066, .012), 24, split=30, **D)
    for x in (.09, .20):
        m.box((x * k, .035, .006), (.010 * k, .032, .012), .003, seg=1, col=(.03, .03, .032), mat=(.3, .6, METAL))


def engine(t):
    """Flat four with a gearbox, belt, throttle bodies and a four-into-one exhaust."""
    c = A(0, .080, 1.10)
    t.box(c, (.150, .115, .200), .035, **CAST)
    t.box(c + A(0, -.125, 0), (.135, .030, .170), .02, **CAST)
    for z in np.linspace(-.16, .16, 6):
        t.box(c + A(0, -.150, z), (.115, .008, .004), .002, seg=1, **CAST)
    t.lathe([(-.20, .13), (-.14, .125), (.0, .095), (.10, .080), (.12, .060), (.12, .001)], 'z', c + A(0, -.02, -.24) * A(1, 1, 1), 40, split=30, **CAST)
    half, ch = Mesh(), Mesh()
    for z in (-.090, .090):
        prof = [(.145, .060)]
        for i in range(9):
            x = .150 + i * .0125
            prof += [(x, .060), (x, .084), (x + .0045, .084), (x + .0045, .060)]
        half.lathe(prof, 'x', c + A(0, 0, z), 40, split=20, **CAST)
        half.tube([c + A(.10, .165, z), c + A(.17, .150, z), c + A(.245, .075, z)], .024, seg=18, bend=.06, **SHEET)
        half.lathe([(0, .030), (.045, .030), (.050, .034), (.075, .040), (.092, .052), (.094, .050), (.076, .036), (.05, .028), (.02, .026), (.02, .001)], 'y', c + A(.10, .175, z), 32, split=40, **SHEET)
        half.lathe([(-.010, .042), (.012, .042)], 'y', c + A(.10, .170, z), 6, split=20, **SATIN)
        # exhaust
        ch.tube([c + A(.245, -.055, z), c + A(.262, -.125, z + .03), c + A(.215, -.165, .20), c + A(.090, -.120, .330), c + A(.035 if z < 0 else .060, -.075, .400)], .0195, seg=18, bend=.08, **TI)
    half.box(c + A(.280, 0, 0), (.030, .078, .175), .020, **CAST)
    half.box(c + A(.312, 0, 0), (.012, .060, .160), .010, col=B['spring'], mat=(.42, .0, GRAIN))
    for y in (-.045, .045):
        for z in (-.14, 0, .14):
            half.lathe([(.0, .007), (.006, .007), (.007, .001)], 'x', c + A(.323, y, z), 6, split=20, **STEEL)
    for z in (-.09, .09):
        half.tube([c + A(.318, .02, z), c + A(.345, .06, z), c + A(.25, .17, z * .6), c + A(.05, .215, -.10)], .0050, seg=8, bend=.05, col=(.40, .02, .015), mat=(.6, 0, RUBBER))
    half.tube([c + A(.10, .215, -.12), c + A(.10, .215, .12)], .008, seg=12, **SHEET)
    t.put(half, mirror=True), t.put(ch, mirror=True)
    # collector and silencer
    t.lathe([(.40, .055), (.46, .042), (.47, .040), (.48, .060), (.50, .064), (.70, .064), (.715, .055), (.725, .036), (.735, .034), (.730, .030), (.62, .029)], 'z', c + A(0, -.070, .0), 40, split=35, **TI)
    t.lathe([(.62, .029), (.62, .001)], 'z', c + A(0, -.070, 0), 30, col=(.004, .004, .004), mat=(.9, 0, PLAIN))
    # belt side: crank and alternator pulleys, belt, fan
    zb = .225
    for p, r in (((0, .0), .070), ((.0, .185), .042), ((-.115, .110), .034)):
        t.lathe([(zb - .012, r), (zb - .010, r + .006), (zb - .006, r - .004), (zb + .006, r - .004), (zb + .010, r + .006), (zb + .012, r), (zb + .012, r * .75), (zb + .004, r * .65), (zb + .004, .020), (zb + .014, .018), (zb + .014, .001)], 'z', c + A(p[0], p[1], 0), 36, split=25, **SHEET)
    belt = [(.066, .02), (.040, .19), (.0, .227), (-.03, .215), (-.140, .135), (-.146, .10), (-.068, -.02), (0, -.068), (.05, -.048)]
    t.tube([c + A(x, y, zb) for x, y in belt], .0055, closed=True, seg=8, bend=.05, **SEAL)
    t.lathe([(.08, .001), (.08, .050), (.10, .058), (.19, .058), (.205, .048), (.205, .001)], 'z', c + A(0, .185, 0), 32, split=30, **CAST)
    # tank for oil with its cap, hoses, coil
    t.lathe([(-.12, .001), (-.12, .050), (-.105, .060), (.105, .060), (.12, .045), (.12, .026), (.145, .026), (.147, .001)], 'y', c + A(-.255, .235, -.215), 32, split=30, **SHEET)
    t.tube([c + A(-.255, .110, -.215), c + A(-.25, .02, -.21), c + A(-.13, -.03, -.14)], .012, seg=12, bend=.05, **SEAL)
    t.box(c + A(.235, .250, -.215), (.055, .045, .035), .010, **SATIN)
    for k in range(4):
        t.lathe([(0, .009), (.018, .009), (.022, .006), (.022, .001)], 'y', c + A(.200 + k * .024, .295, -.215), 14, split=30, **SEAL)
    # oil cooler behind the hoop
    o = Mesh()
    for k in range(13):
        o.box((0, .46 + k * .0125, .835), (.17, .0035, .022), .001, seg=1, **SHEET)
    for e in (-1, 1):
        o.box((e * .180, .535, .835), (.012, .095, .026), .006, **SHEET)
        o.tube([(e * .180, .455, .835), (e * .185, .38, .90), (e * .13, .20, 1.0)], .010, seg=12, bend=.06, **SEAL)
    t.put(o)


# ---- wheels

def big_tyre(w, R=.3252, W=.112, rim=.172):
    """All-terrain tyre with tall walls and open blocks that reach over the shoulder."""
    TY = wheels.TY
    side = [(.078, rim + .001), (.088, rim + .005), (.094, rim + .016), (.099, rim + .030), (.0995, rim + .036), (.1045, rim + .055), (.1075, rim + .078), (.1075, rim + .081), (.1062, rim + .083), (.1062, rim + .086), (.1075, rim + .088), (.1060, R - .042), (.1010, R - .024), (.0960, R - .016)]
    for s in (1, -1):
        w.lathe([(s * a, b) for a, b in side], seg=120, split=50, flip=s > 0, **TY)
    N, K = 26, 32
    nu = N * K
    X, TH = np.meshgrid(np.linspace(-W, W, 91), np.arange(nu) / nu * 2 * math.pi)
    ax, sg, ph = np.abs(X), np.sign(X), TH / (2 * math.pi) * N
    crown = R - .010 * (ax / W) ** 2.6 - .030 * ease(.88, 1.0, ax / W)
    zones = [(.000, .030, 0, 5), (.036, .070, .5, 5), (.077, W + .01, .15, 2)]
    g = np.zeros_like(X)
    for a, b, shift, slant in zones:
        f = np.abs(((ph + shift + (sg > 0) * .5 + ax * slant * sg) % 1) - .5) * 2
        inside_ = ease(a - .0005 if a else -.01, a + .0025 if a else -.005, ax) * ease(b + .0005, b - .0025, ax)
        g = np.maximum(g, inside_ * (1 - ease(.66, .76, f)))
    sipe = np.abs(((ph * 2 + .5 + (sg > 0) * .5) % 1) - .5)
    g = g * (1 - .20 * (1 - ease(.02, .06, sipe)))
    r = crown - .0150 * (1 - g)
    w.grid(np.stack([X, r * np.sin(TH), r * np.cos(TH)], -1), closed_v=True, out=lambda q: q * A(0, 1, 1), col=np.repeat((.020 * (.30 + .70 * g))[..., None], 3, -1), mat=(.88, 0, TYRE))
    for q in range(N * 2):   # lugs on the wall
        a = q / (N * 2) * 2 * math.pi
        C, Sn = math.cos(a), math.sin(a)
        for s in (1, -1):
            w.box((0, 0, 0), (.0035, .016 if q % 2 else .010, .010), .002, seg=1, move=lambda v, C=C, Sn=Sn, s=s: np.stack([v[:, 0] + s * .1060, (v[:, 1] + R - .040) * C - v[:, 2] * Sn, (v[:, 1] + R - .040) * Sn + v[:, 2] * C], -1), **TY)


def make_wheels(P):
    w = P['Wheel']
    col, ringc, spokes = B['rim']
    big_tyre(w)
    wheels.rim_multi(w, col, rim=.172, spokes=spokes)
    # beadlock ring with its bolts
    w.lathe([(.094, .178), (.1085, .1775), (.1115, .174), (.1115, .158), (.109, .155), (.098, .155)], seg=110, split=28, col=ringc, mat=(.30, .9, METAL))
    for k in range(20):
        a = k / 20 * 2 * math.pi
        w.lathe([(.111, .0056), (.1155, .0056), (.1165, .0046), (.1165, .001)], at=(0, .1662 * math.sin(a), .1662 * math.cos(a)), seg=6, split=20, **STEEL)
    small = Mesh()
    wheels.disc(small)
    w.put(small, lambda v, n: (v * A(1, .93, .93), n))
    c = Mesh()
    wheels.caliper(c, strut=False)
    P['Caliper'].put(c, lambda v, n: (v * A(1, .92, .92), n))
    P['Caliper'].box((-.085, 0, 0), (.030, .070, .040), .02, col=(.05, .05, .05), mat=(.6, .5, METAL))


# ---- what hangs on it

def tail_lamps(t, lamps, lens, at):
    o, h, g = Mesh(), Mesh(), Mesh()
    x, y, z = at
    o.box((x, y, z), (.066, .034, .022), .010, **BLACK)
    for i in range(5):
        for j in range(2):
            kind, c = (AMBER, (.80, .30, .02)) if i == 4 else (TAIL, (.75, .012, .008))
            h.box((x - .044 + i * .022, y - .012 + j * .024, z + .0225), (.0085, .0090, .0020), .0015, seg=1, col=c, mat=(.25, 0, kind))
    g.box((x, y, z + .027), (.058, .027, .0015), .001, seg=1, col=(.5, .02, .02), mat=(.03, 0, REDLENS))
    t.put(o, mirror=True), lamps.put(h.tag(22), mirror=True), lens.put(g.tag(22), mirror=True)


def pods(P, places, r, k0=24):
    a, b = Mesh(), Mesh()
    for c in places:
        lamp_pod(a, b, c, r)
    P['Lamps'].put(a.tag(k0), mirror=True), P['Lens'].put(b.tag(k0), mirror=True)


def side_mirrors(t):
    m = Mesh()
    a0 = B['cage'][0]
    c = A(.845, .545, a0[2] + .10)
    m.box(c, (.072, .048, .022), .020, move=lambda q: q + A(0, 0, 1) * q[:, :1] * .22, col=(.5, .5, .5), mat=(.34, 0, 10))
    m.box(c + A(0, 0, .0225), (.062, .038, .001), .0008, seg=1, move=lambda q: q + A(0, 0, 1) * q[:, :1] * .22, col=(.75, .77, .80), mat=(.02, 1, PLAIN))
    m.tube([(a0[0] - .035, .535, a0[2] + .12), (.780, .548, a0[2] + .085)], .009, seg=12, **BLACKTUBE)
    m.lathe([(-.018, .027), (.018, .027)], 'y', (a0[0] - .037, .530, a0[2] + .12), 20, **SATIN)
    t.put(m, mirror=True)


def plate(m, c, face):
    from fittings import plate as pl
    pl(m, c, 0, face, F, FRONT)


def roof(paint, trim):
    a1, a2 = B['cage'][1], B['cage'][2]
    z0, z1, w = a1[2] - .03, a2[2] + .04, a2[0] - .005
    R = lambda p: p[..., 1] - (a2[1] + .030 + .022 * (1 - (p[..., 0] / w) ** 2) + .012 * np.cos((p[..., 2] - .3) * 2) - .006 * ease(.06, .03, np.abs(np.abs(p[..., 0]) - .30)) - .10 * np.maximum(0, .10 - (p[..., 2] - z0)) ** 1.5)
    loop = TOP.hit(R, corners([(-w, z0), (w, z0), (w, z1), (-w, z1)], .05, .004))[0]
    panel(paint, R, TOP, loop, gap=0, depth=.020, under=0, spacing=.022, back=.006, **BODY)
    for e in (-1, 1):
        for z in (z0 + .09, z1 - .09):
            trim.box((e * (w - .02), a2[1] + .020, z), (.018, .012, .020), .004, seg=1, **SATIN)


def screen(P):
    """Side-by-side: full windscreen clipped to the front posts."""
    a0, a1 = map(np.array, B['cage'][:2])
    p0, p1 = np.array([a0[0] - .045, a0[1] + .030, a0[2] + .010]), np.array([a1[0] - .040, a1[1] - .035, a1[2] - .030])
    v, u = np.meshgrid(np.linspace(0, 1, 24), np.linspace(-1, 1, 40), indexing='ij')
    w = p0[0] + (p1[0] - p0[0]) * v
    G = np.stack([w * u, p0[1] + (p1[1] - p0[1]) * v, p0[2] + (p1[2] - p0[2]) * v - .050 * (1 - u ** 2)], -1)
    n = unit(A(0, .55, -.8))
    o = Mesh()
    o.grid(G, out=n, **PANE), o.grid(G - n * .004, out=-n, **PANE)
    P['Glass'].put(o.tag(10))
    rim = np.concatenate([G[0], G[1:, -1], G[-1, ::-1][1:], G[::-1, 0][1:-1]])
    P['Trim'].tube(rim, .0065, closed=True, seg=10, **SEAL)
    for e in (0, -1):
        for k in (6, 17):
            P['Trim'].box(G[k, e] + n * .004, (.022, .014, .010), .004, seg=1, **SATIN)


def light_bar(P, y, z, w=.46):
    o, h, g = Mesh(), Mesh(), Mesh()
    P['Trim'].box((0, y, z + .016), (w, .032, .014), .004, **BLACK)
    for e in (-1, 1):
        P['Trim'].box((0, y + e * .032, z), (w, .003, .028), .002, seg=1, **BLACK)
        P['Trim'].box((e * w, y, z), (.004, .035, .029), .003, seg=1, **BLACK)
    for k in range(9):
        P['Trim'].box((0, y - .026 + k * .0065, z + .030), (w - .02, .0014, .010), .001, seg=1, **BLACK)
    n = 9
    for k in range(n):
        x = (k + .5) * (w - .015) / n
        h.lathe([(-.027, .0205), (-.012, .012), (-.006, .005), (-.006, .001)], 'z', (x, y, z), 24, split=60, **CHROME)
        h.lathe([(-.016, .0055), (-.018, .0045), (-.018, .001)], 'z', (x, y, z), 14, split=60, col=(.34, .345, .36), mat=(.3, 0, LAMP))
    g.box((w / 2, y, z - .0275), (w / 2 - .004, .027, .0012), .001, seg=1, col=(.9, .92, .95), mat=(.02, 0, CLEAR))
    P['Lamps'].put(h.tag(24), mirror=True), P['Lens'].put(g.tag(24), mirror=True)
    for e in (-1, 1):
        P['Trim'].box((e * (w - .05), y - .045, z + .012), (.012, .030, .016), .004, seg=1, **SATIN)


def spare(t, c, lean):
    m = Mesh()
    big_tyre(m)
    wheels.rim_multi(m, B['rim'][0], rim=.172, spokes=B['rim'][2])
    for k in m.m:
        k[:, 2] = np.where(k[:, 2] == TYRE, RUBBER, k[:, 2])
    ca, sa = math.cos(lean), math.sin(lean)
    turn = lambda v: np.stack([v[:, 1], v[:, 0] * ca - v[:, 2] * sa, v[:, 0] * sa + v[:, 2] * ca], -1)
    t.put(m, lambda v, n: (A(*c) + turn(v) * S.ride[0], turn(n)))
    for e in (-1, 1):   # straps over it
        q = [A(*c) + turn(np.array([[x, e * .11, z]]))[0] for x, z in ((-.10, -.350), (.115, -.345), (.126, 0), (.115, .345), (-.10, .350))]
        interior.ribbon(t, dense(q, .02, False), np.repeat(turn(np.array([[1., 0, 0]])), len(dense(q, .02, False)), 0), .018, **interior.BELT)


def rear_wing_(t):
    """Wing on two plates over the engine."""
    y, z, w = 1.075, 1.02, .62
    s = np.linspace(0, 1, 40)
    c = .30
    th = .13 * c * (2.969 * np.sqrt(s) - 1.26 * s - 3.516 * s ** 2 + 2.843 * s ** 3 - 1.036 * s ** 4) / 2 * 5 * .4
    cam = -.05 * c * np.sin(s * math.pi) * 1.0
    up, lo = np.stack([s * c, cam + th], -1), np.stack([s * c, cam - th], -1)
    prof = np.vstack([up, lo[::-1][1:-1]])
    a = math.radians(10)
    prof = np.stack([prof[:, 0] * math.cos(a) - prof[:, 1] * math.sin(a), prof[:, 0] * math.sin(a) + prof[:, 1] * math.cos(a)], -1)
    t.loft([np.stack([np.full(len(prof), x), y + prof[:, 1], z - .12 + prof[:, 0]], -1) for x in np.linspace(-w, w, 24)], col=(.5, .5, .5), mat=(.34, 0, 10))
    o = Mesh()
    pl = corners([(-.17, -.10), (.23, -.06), (.23, .13), (.05, .12), (-.17, .05)], .03, .006)
    o.loft([np.stack([np.full(len(pl), w + d), y + pl[:, 1], z + pl[:, 0]], -1) for d in (0, .005)], col=(.02, .02, .022), mat=(.25, 0, CARBON))
    st = corners([(-.05, -.23), (.02, -.23), (.09, .015), (-.02, -.005)], .008, .004)
    o.loft([np.stack([np.full(len(st), .30 + d), y + st[:, 1], z - .10 + st[:, 0]], -1) for d in (-.003, .003)], **SHEET)
    o.tube([(.30, y - .19, z - .10), (.48, .932, .645)], .012, seg=12, **BLACKTUBE)      # braces to the hoop and to the tube over the engine
    o.tube([(.30, y - .19, z - .10), (.30, B['stay'][0][1], B['stay'][0][2])], .012, seg=12, **BLACKTUBE)
    t.put(o, mirror=True)


def floor_(P):
    c, t = P['Cabin'], P['Trim']
    c.box((0, -.215, .06), (.712, .005, .66), .003, **interior.FLOOR)
    for e in (-1, 1):
        for k in range(9):
            c.box((e * .38, -.207, -.42 + k * .055), (.19, .003, .008), .002, seg=1, **ALU)
    t.box((0, -.250, .06), (.70, .006, .66), .004, **SHEET)      # skid plate
    # bulkheads: feet and engine side, with pressed beads
    f = [np.stack([np.linspace(-w, w, 30), np.full(30, y), np.full(30, z)], -1) for y, z, w in ((-.21, -.50, .68), (-.05, -.57, .66), (.15, -.62, .62), (.33, -.64, .60), (.41, -.645, .60))]
    c.grid(np.stack(f), out=A(0, 0, 1), **interior.CARD)
    y, x = np.meshgrid(np.linspace(-.22, .46, 60), np.linspace(-.705, .705, 90), indexing='ij')
    bead = .008 * np.maximum(0, np.cos((np.abs(x) - .36) * 2 * math.pi / .24)) ** 6 * ease(-.18, -.14, y) * ease(.42, .38, y)
    for s in (-1, 1):
        G = np.stack([x, y, .752 + bead + s * .002], -1)
        (t if s > 0 else c).grid(G, out=A(0, 0, s), **(SHEET if s > 0 else interior.CARD))
    # extinguisher between the seats, tool roll
    t.lathe([(-.14, .001), (-.135, .035), (-.12, .048), (.12, .048), (.135, .030), (.15, .014), (.165, .014)], 'y', (0, .05, .69), 32, split=50, col=(.55, .014, .010), mat=(.25, 0, PLAIN))


def front_bar(m):
    T = lambda *q, r=.019, mat=None: tubes(m, q, r, .06, mat=mat)
    if KIND == 0:
        z = -1.79
        T([(.19, -.09, -1.62), (.20, -.06, z), (.20, .115, z + .03), (.17, .175, -1.42)])
        tubes(m, [[(-.20, .11, z + .028), (.20, .11, z + .028)], [(-.20, -.05, z), (.20, -.05, z)]], .017, mirror=False)
        plate(m, (0, .032, z + .010), -1)
    elif KIND == 1:
        z = -1.800
        T([(.33, -.10, -1.62), (.36, -.09, z + .02), (.40, .02, z), (.30, .055, z)])
        tubes(m, [[(-.40, .02, z), (.40, .02, z)], [(-.33, -.105, z + .02), (.33, -.105, z + .02)]], .018, mirror=False)
        plate(m, (0, -.043, z + .012), -1)
        # winch hook
        m.box((0, -.125, -1.70), (.10, .020, .050), .008, **SATIN)
    else:
        z = -1.93
        T([(.24, -.13, -1.66), (.27, -.12, z + .03), (.30, .0, z), (.27, .185, z + .10), (.23, .20, -1.70)], [(.30, .0, z), (.46, .02, z + .10), (.40, .05, -1.62)])
        tubes(m, [[(-.30, .0, z), (.30, .0, z)], [(-.27, .183, z + .098), (.27, .183, z + .098)]], .018, mirror=False)
        G = np.stack([np.stack([np.linspace(-w, w, 14), np.full(14, y), np.full(14, zz)], -1) for y, zz, w in ((.0, z - .004, .25), (-.10, z + .06, .24), (-.17, -1.62, .22), (-.215, -1.30, .24))])
        m.grid(G, out=A(0, -1, -.6), **SHEET), m.grid(G + A(0, .004, .003), out=A(0, 1, .6), **SHEET)
        plate(m, (0, -.078, z + .018), -1)


def rear_bar(m):
    if KIND == 1:
        z = 1.690
        tubes(m, [[(.34, -.10, 1.50), (.42, -.09, z - .03), (.44, .02, z), (.36, .03, z)]], .019, .06)
        tubes(m, [[(-.44, .02, z), (.44, .02, z)], [(-.42, -.09, z - .03), (.42, -.09, z - .03)]], .018, mirror=False)
        plate(m, (0, -.035, z + .004), 1)
    else:
        z = 1.84 if KIND == 0 else 1.90
        e1 = B['stay'][1]
        tubes(m, [[(.34, -.10, 1.51), (.36, -.09, z - .06), (.36, .06, z), (e1[0], e1[1] - .03, e1[2] + .06), (e1[0], e1[1] - .005, e1[2] + .005)]], .019, .06)
        tubes(m, [[(-.36, .06, z), (.36, .06, z)]], .019, mirror=False)
        plate(m, (.0, .125, z - .012), 1)


def build():
    P = {k: Mesh() for k in ('Steer', 'Wheel', 'Caliper', 'Crew', 'Cabin', 'Paint', 'Trim', 'Lamps', 'FrontBumper', 'RearBumper', 'Lens', 'Glass', 'Arm', 'Shock')}
    t = P['Trim']
    make_wheels(P), arm(P['Arm']), shock(P['Shock'])
    c = P['Cabin']
    d = Mesh()
    interior.dashboard(d)
    c.put(d, lambda v, n: (np.stack([np.sign(v[:, 0]) * np.where(np.abs(v[:, 0]) > .56, .56 + (np.abs(v[:, 0]) - .56) * .66, np.abs(v[:, 0])), v[:, 1], v[:, 2]], -1), n))   # narrower than a car's
    for x in (-.36, .36):
        interior.seat(c, x)
    interior.steering(P['Steer'])
    import crew
    crew.build(P['Crew'])
    floor_(P)
    for k in ('Cabin', 'Steer', 'Crew'):
        P[k].tag(1)
    frame(t), doors(P['Paint'], t), side_mirrors(t)
    front_bar(P['FrontBumper']), rear_bar(P['RearBumper'])
    a1, a2 = B['cage'][1], B['cage'][2]
    if KIND == 1:
        clam(P['Paint'], t, P['Lamps'], P['Lens'], P['FrontBumper'])
        face_band(P['Paint'], t, P['Lamps'], P['Lens'])
        roof(P['Paint'], t), screen(P)
        light_bar(P, a1[1] + .075, a1[2] - .035, .40)
        tail_lamps(t, P['Lamps'], P['Lens'], (.555, .300, float(REAR.hit(F, np.array([(.555, .300)]))[0][0][2]) + .004))
        for x in (.30,):
            t.lathe([(1.50, .030), (1.66, .030), (1.665, .034), (1.70, .034), (1.70, .028), (1.60, .027), (1.60, .001)], 'z', (x, -.12, 0), 32, split=35, **TI)
        t.box((0, .02, 1.10), (.30, .17, .34), .04, **SATIN)
        t.box((0, .02, -1.32), (.325, .17, .27), .03, **SATIN)
    else:
        nose_panels(P['Paint'], t)
        engine(t)
        e = B['stay'][0]
        tail_lamps(t, P['Lamps'], P['Lens'], (B['stay'][1][0] - .02, B['stay'][1][1] + .055, B['stay'][1][2] - .02))
    if KIND == 0:
        rear_wing_(t)
        q = TOP.hit(F, np.array([(.150, -1.36)]))[0][0]
        pods(P, [(.150, float(q[1]) + .175, -1.40)], .088, 20)
        t.tube([(-.24, float(q[1]) + .055, -1.37), (.24, float(q[1]) + .055, -1.37)], .013, seg=14, **BLACKTUBE)
    if KIND == 2:
        face_band(P['Paint'], t, P['Lamps'], P['Lens'])
        roof(P['Paint'], t)
        light_bar(P, a1[1] + .085, a1[2] - .030, .47)
        spare(t, (0, .615, 1.17), -.16)
        tubes(t, [[(.40, B['cage'][0][1] - .02, .694), (.37, .500, .86), (.30, .505, 1.10), (.22, .46, 1.45), (.22, B['stay'][1][1], B['stay'][1][2])]], .017)
        tubes(t, [[(-.30, .505, 1.10), (.30, .505, 1.10)]], .017, mirror=False)
    # aerial
    q = A(a2[0] - .06, a2[1] + (.05 if KIND else .02), a2[2] - .03)
    t.lathe([(-.02, .010), (.010, .010), (.022, .004)], 'y', q, 16, split=50, **BLACK)
    t.tube([q + A(0, .018, 0), q + A(0, .42, .16)], [.0022, .0010], seg=6, **BLACK)
    return P


def standing(P):
    """Arms and shocks where the game puts them with the car at rest: for the pictures only."""
    o = Mesh()
    Mx, My = .34, -.10
    d = A(.800 - .06 - Mx, HUBY - My)
    b = A(Mx, My) + d * .74 + A(0, .03)
    for z in (AXF, AXR):
        for part, s, v in (('Arm', A(Mx, My), d), ('Shock', A(.40, .34), b - A(.40, .34))):
            L, an = math.hypot(*v), math.atan2(v[1], v[0])
            c, q = math.cos(an), math.sin(an)
            turn = lambda p, c=c, q=q: np.stack([p[:, 0] * c - p[:, 1] * q, p[:, 0] * q + p[:, 1] * c, p[:, 2]], -1)
            o.put(P[part], lambda p, n, s=s, L=L, turn=turn, z=z: (turn(p * A(L, 1, 1)) + A(s[0], s[1], z), turn(n / A(L, 1, 1))), mirror=True)
    return o
