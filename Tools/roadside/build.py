# Parts of houses: walls with real openings, windows with frames and sills, doors, roofs with eaves, gutters and ridge, chimneys, stairs. Used by models.py.
from kit import *

STEEL = dict(col=(.42, .43, .44), u1=(.45, 1))
DARK = dict(col=(.03, .032, .035), u1=(.5, 0))
WHITE = dict(col=(.62, .61, .57), u1=(.55, 0))
GALV = dict(col=(.50, .52, .53), u1=(.42, 1))
PAINTED = dict(u1=(0, 1))       # a textured face in the colour chosen for the house
OWN = dict(u1=(1, 0))           # the scan as it is


def tint(*c, keep=0.0):
    return dict(col=c, u1=(keep, 0))


def sides(W, D, y=0.0):
    """The four walls of a box as places: front, right, back, left. x runs to the right seen from outside."""
    return [Fr((-W / 2, y, D / 2), (1, 0, 0)), Fr((W / 2, y, D / 2), (0, 0, -1)), Fr((W / 2, y, -D / 2), (-1, 0, 0)), Fr((-W / 2, y, -D / 2), (0, 0, 1))]


def hole(x, y, w, h, kind='win', **k):
    return dict(x=x, y=y, w=w, h=h, kind=kind, **k)


def wall(g, fr, L, H, mat, holes=(), rise=0.0, base=-.9, inset=.13, **kw):
    """A wall L long and H high, with a gable above it if rise; holes by their middle, lower edge and size."""
    top = lambda x: H + rise * (1 - abs(x - L / 2) / (L / 2))
    xs = sorted({0.0, L, *([L / 2] if rise else []), *[q for h in holes for q in (h['x'] - h['w'] / 2, h['x'] + h['w'] / 2)]})
    ys = sorted({base, H, *[q for h in holes for q in (h['y'], h['y'] + h['h'])], *([0.0] if base < 0 else [])})
    off = rng.uniform(0, 4, 2)
    for a, b in zip(xs[:-1], xs[1:]):
        if b - a < 1e-6:
            continue
        m = (a + b) / 2
        lv = [y for y in ys if y < min(top(a), top(b)) - 1e-6] + [None]
        for i, y0 in enumerate(lv[:-1]):
            y1 = lv[i + 1]
            ya, yb = (top(a), top(b)) if y1 is None else (y1, y1)
            mid = (y0 + min(ya, yb)) / 2
            if any(abs(m - h['x']) < h['w'] / 2 and h['y'] < mid < h['y'] + h['h'] for h in holes):
                continue
            P = A((a, y0, 0), (b, y0, 0), (b, yb, 0), (a, ya, 0)).reshape(4, 3)
            edge = [.72 if p[1] > top(p[0]) - .05 else .80 if p[1] < .02 else 1 for p in P]
            g.poly(mat, P, (0, 0, 1), P[:, :2] + off, fr, ao=np.array(edge), **kw)
    for h in holes:
        d = h.get('inset', inset)
        x0, x1, y0, y1 = h['x'] - h['w'] / 2, h['x'] + h['w'] / 2, h['y'], h['y'] + h['h']
        for P, n in ((((x0, y0), (x0, y1)), (1, 0, 0)), (((x1, y0), (x1, y1)), (-1, 0, 0)), (((x0, y0), (x1, y0)), (0, 1, 0)), (((x0, y1), (x1, y1)), (0, -1, 0))):
            (ax, ay), (bx, by) = P
            q = A((ax, ay, 0), (bx, by, 0), (bx, by, -d), (ax, ay, -d)).reshape(4, 3)
            uv = np.stack([q[:, 2] + off[0], q[:, 1] + off[1]], -1) if n[0] else np.stack([q[:, 0] + off[0], q[:, 2] + off[1]], -1)
            g.poly(mat, q, n, uv, fr, ao=np.array([.8, .8, .45, .45]), **kw)
        fill(g, fr, h, d)


def pane(g, fr, x0, y0, x1, y1, z, num=None):
    num = float(rng.uniform(0, .999)) if num is None else num
    g.poly('glass', A((x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)).reshape(4, 3), (0, 0, 1), A((0, 0), (x1 - x0, 0), (x1 - x0, y1 - y0), (0, y1 - y0)).reshape(4, 2), fr, u1=(num, x1 - x0))


def bars(g, fr, x0, y0, x1, y1, z, nx, ny, t, **m):
    """Frame of a window with its bars."""
    w, h, cx, cy = x1 - x0, y1 - y0, (x0 + x1) / 2, (y0 + y1) / 2
    for s in (-1, 1):
        g.box('plain', (cx + s * (w / 2 - t / 2), cy, z), (t / 2, h / 2, .030), .005, fr=fr, **m)
        g.box('plain', (cx, cy + s * (h / 2 - t / 2), z), (w / 2 - t, t / 2, .028), .005, fr=fr, **m)
    for i in range(1, nx):
        g.box('plain', (x0 + w * i / nx, cy, z), ((t if i * 2 == nx else t * .45) / 2, h / 2 - t, .022), .004, fr=fr, **m)
    for i in range(1, ny):
        g.box('plain', (cx, y0 + h * i / ny, z), (w / 2 - t, t * .22, .020), .004, fr=fr, **m)


def fill(g, fr, h, d):
    """What sits in an opening: window, door, barn door, shop front, or nothing."""
    k = h['kind']
    x0, x1, y0, y1 = h['x'] - h['w'] / 2, h['x'] + h['w'] / 2, h['y'], h['y'] + h['h']
    fc = h.get('frame', WHITE)
    w, H, cx, cy = h['w'], h['h'], h['x'], h['y'] + h['h'] / 2
    if k in ('win', 'shop', 'glassdoor'):
        nx, ny = h.get('nx', 2), h.get('ny', 2)
        bars(g, fr, x0, y0, x1, y1, -d + .035, nx, ny, h.get('t', .055), **fc)
        pane(g, fr, x0, y0, x1, y1, -d + .030, h.get('num'))
        if k == 'glassdoor':
            g.tube('plain', [(x1 - .12, y0 + .8, -d + .10), (x1 - .12, y0 + 1.35, -d + .10)], .014, 8, fr=fr, **STEEL)
    elif k == 'door':
        leaf = h.get('leaf', dict(mat='plain', col=(.10, .055, .03), u1=(.6, 0)))
        m = leaf['mat']
        look = {q: v for q, v in leaf.items() if q != 'mat'}
        for s in (-1, 1):
            g.box('plain', (cx + s * (w / 2 - .035), cy, -d + .03), (.035, H / 2, .035), .006, fr=fr, **fc)
        g.box('plain', (cx, y1 - .035, -d + .03), (w / 2 - .07, .035, .034), .006, fr=fr, **fc)
        a, b, c, e = x0 + .07, x1 - .07, y0 + .02, y1 - .07
        g.box(m, ((a + b) / 2, (c + e) / 2, -d + .005), ((b - a) / 2, (e - c) / 2, .020), .004, grain=1, fr=fr, **look)
        if h.get('pane', True) and w < 1.3:
            bars(g, fr, a + .14, c + (e - c) * .56, b - .14, e - .14, -d + .035, 2, 2, .035, **look if m == 'plain' else fc)
            pane(g, fr, a + .14, c + (e - c) * .56, b - .14, e - .14, -d + .0275)
            for q in (0, 1):
                g.box(m, ((a + b) / 2 + (q - .5) * (b - a) * .42, c + (e - c) * .29, -d + .028), ((b - a) * .165, (e - c) * .19, .008), .006, grain=1, fr=fr, **look)
        g.lathe('plain', [(0, .0), (0, .025), (.02, .012), (.045, .012), (.05, .026), (.075, .024), (.08, 0)], (b - .09, c + 1.02, -d + .025), 'z', 14, fr=fr, **STEEL)
        g.box('concrete', (cx, y0 - .04, .10), (w / 2 + .12, .05, .22), .012, fr=fr, ao=.8, **OWN)
    elif k == 'barn':       # two leaves of boards with a frame and a cross on them
        m = h.get('mat', 'plank')
        look = h.get('look', OWN)
        edge = h.get('edge', dict(mat='greyplank', col=(.55, .53, .48), u1=(0, 0)))
        em = {q: v for q, v in edge.items() if q != 'mat'}
        for s in (-1, 1):
            a, b = sorted((cx, cx + s * w / 2))
            a, b = a + .012, b - .012
            z = -d + .05 if not h.get('ajar') or s < 0 else -d + .05
            g.box(m, ((a + b) / 2, cy, z), ((b - a) / 2, H / 2 - .02, .025), .004, grain=1, fr=fr, **look)
            f = fr.at((a + b) / 2, cy, z + .038)
            hw, hh = (b - a) / 2, H / 2 - .02
            for q in (-1, 1):
                g.box(edge['mat'], (q * (hw - .07), 0, 0), (.07, hh, .014), .004, fr=f, **em)
                g.box(edge['mat'], (0, q * (hh - .07), 0), (hw - .14, .07, .013), .004, grain=0, fr=f, **em)
            g.box(edge['mat'], (0, 0, 0), (hw - .14, .06, .013), .004, grain=0, fr=f, **em)
            for q in (0, 1):
                lo, hi = (-hh + .14, -.06) if q == 0 else (.06, hh - .14)
                L = math.hypot(2 * hw - .28, hi - lo)
                an = math.atan2(hi - lo, (2 * hw - .28) * s)
                g.box(edge['mat'], (0, 0, 0), (L / 2 - .05, .055, .010), .004, grain=0, fr=Fr(f.p(A(0, (lo + hi) / 2, -.002)), f.n(A(math.cos(an), math.sin(an), 0)), f.n(A(-math.sin(an), math.cos(an), 0))), **em)
            for q in (-1, 1):
                g.box('plain', (s * (hw - .30), q * hh * .7, .018), (.30, .025, .005), .002, fr=f, **DARK)
    elif k == 'dark':
        g.poly('plain', A((x0, y0, -d), (x1, y0, -d), (x1, y1, -d), (x0, y1, -d)).reshape(4, 3), (0, 0, 1), fr=fr, col=(.004, .004, .004), u1=(.95, 0))
    if h.get('sill'):
        m = h['sill']
        g.box(m, (cx, y0 - .035, .045), (w / 2 + .07, .035, .085), .010, grain=0, fr=fr, ao=.9, **(OWN if m in ('concrete', 'stone') else fc))
    if h.get('trim'):       # boards round the opening
        t, tc = h['trim'], h.get('trimcol', WHITE)
        for s in (-1, 1):
            g.box('plain', (cx + s * (w / 2 + t / 2), cy, .018), (t / 2, H / 2 + (t if not h.get('sill') else 0), .018), .005, fr=fr, **tc)
        g.box('plain', (cx, y1 + t / 2 + .005, .022), (w / 2 + t + .03, t / 2 + .005, .024), .005, fr=fr, **tc)
        if k != 'door' and not h.get('sill'):
            g.box('plain', (cx, y0 - t / 2, .024), (w / 2 + t + .03, t / 2, .030), .005, fr=fr, **tc)
    if h.get('lintel'):
        m = h['lintel']
        g.box(m, (cx, y1 + .11, .012), (w / 2 + .18, .11, .03), .015, grain=0, fr=fr, **OWN)
    if h.get('shutters') is not None:
        sc = h['shutters']
        sw = w / 2 * .98
        for s in (-1, 1):
            tilt = h.get('open', 6) + float(rng.uniform(-3, 3))
            c, q = math.cos(math.radians(tilt)), math.sin(math.radians(tilt))
            f = Fr(fr.p(A(cx + s * (w / 2 + .02), cy, .035)), fr.n(A(s * c, 0, q)), fr.n(A(0, 1, 0)), fr.n(A(-s * q, 0, c)) if s > 0 else fr.n(A(q, 0, c)))
            for e in (.035, sw - .035):
                g.box('greyplank', (e, 0, 0), (.035, H / 2, .018), .004, grain=1, fr=f, **sc)
            for e in (-H / 2 + .05, 0, H / 2 - .05):
                g.box('greyplank', (sw / 2, e, 0), (sw / 2 - .07, .05, .016), .004, grain=0, fr=f, **sc)
            n = int((H - .3) / .055)
            for i in range(n):
                y = -H / 2 + .12 + (H - .24) * (i + .5) / n
                if abs(y) < .07:
                    continue
                g.poly('greyplank', A((.07, y - .024, .012), (sw - .07, y - .024, .012), (sw - .07, y + .022, -.008), (.07, y + .022, -.008)).reshape(4, 3), (0, .35, .93), fr=f, **sc)
    if h.get('hood'):
        g.box('greyplank', (cx, y1 + .32, .32), (w / 2 + .25, .025, .36), .006, grain=0, fr=Fr(fr.p(A(0, 0, 0)), fr.ex, fr.ey, fr.ez), **h['hood'])


def roof(g, W, D, H, rise, mat, over=.45, gab=.35, t=.14, fr=WORLD, edge=None, gutter=True, ridge=True, rafters=True, sag=.012, snow=None, depth=.28, under='greyplank', only=(-1, 1), pipes=((-1, 1), (1, 1)), cap=None, **kw):
    """Two slopes with the ridge along x. Eaves stand out by over, gable ends by gab."""
    edge = edge or dict(mat='plain', **WHITE)
    em = {q: v for q, v in edge.items() if q != 'mat'}
    s = rise / (D / 2)
    c = 1 / math.hypot(1, s)
    hw = W / 2 + gab
    nu, nv = max(3, int(W / 1.1)), 6
    x = np.linspace(-hw, hw, nu)
    zmax = D / 2 + over
    r = np.random.default_rng(int(W * 100 + D * 10))
    bump = lambda X, Z: sag * (np.sin(X * 1.7 + 1) * np.sin(Z * 1.9 + .4) - .8 * np.cos(X / hw * 1.4) * (1 - np.abs(Z) / zmax))
    for q in only:
        z = np.linspace(zmax, 0, nv)
        X, Z = np.meshgrid(x, z)
        Y = H + s * (D / 2 - Z) + t / c + bump(X, Z * q)
        P = np.stack([X, Y, Z * q], -1)
        uv = np.stack([X * q + 20, (zmax - Z) / c], -1)
        g.grid(mat, P, uv.reshape(-1, 2), out=(0, 1, 0), fr=fr, **kw)
        B = np.stack([X, H + s * (D / 2 - Z), Z * q], -1)
        g.grid(under, B, np.stack([(zmax - Z) / c, X], -1).reshape(-1, 2), out=(0, -1, 0), fr=fr, ao=.55, **tint(.25, .2, .15))
        # boards along the eave and up the gables
        e = math.atan2(s, 1)
        ye = H - s * over
        g.box(edge['mat'], (0, ye + t / c / 2 - .01, q * (zmax + .008)), (hw - .01, t / c / 2 + .025, .012), .004, fr=fr, **em)
        for k in (-1, 1):
            L = zmax / c
            m = Fr(fr.p(A(k * (hw + .010), H + s * (D / 2) / 2 - s * over / 2 + t / c / 2, q * zmax / 2)), fr.n(A(0, -math.sin(e), q * math.cos(e))), fr.n(A(0, math.cos(e), q * math.sin(e))))
            g.box(edge['mat'], (0, -.015, 0), (L / 2 + .01, t / 2 + .03, .014), .004, fr=m, **em)
        if rafters:
            for xr in np.arange(-W / 2 + .1, W / 2, .62):
                m = Fr(fr.p(A(xr, ye + s * over / 2 - .055, q * (D / 2 + over / 2))), fr.n(A(1, 0, 0)), fr.n(A(0, math.cos(e), q * math.sin(e))))
                g.box('timber', (0, 0, 0), (.035, .05, over / 2 / c), .006, grain=2, fr=m, ao=.6, **OWN)
        if gutter:
            a = np.linspace(math.pi, 2 * math.pi, 9)
            prof = np.concatenate([np.stack([np.cos(a) * .065, np.sin(a) * .065], -1), np.stack([np.cos(a[::-1]) * .058, np.sin(a[::-1]) * .058], -1)])
            prof = np.vstack([prof, prof[:1]])
            gx = np.array([-hw, hw])
            zc, yc = q * (zmax + .085), ye + t / c * .55
            P = np.stack([np.stack([np.full(len(prof), v), yc + prof[:, 1], zc + prof[:, 0]], -1) for v in gx])
            g.grid('plain', P, out=lambda p: p - A(0, yc, zc) * 1, fr=fr, **GALV)
            for v in np.arange(-hw + .3, hw, .9):
                g.box('plain', (v, yc + .01, zc), (.010, .006, .07), .002, fr=fr, **GALV)
            for k, qq in pipes:
                if qq == q:
                    xp = k * (W / 2 - .12)
                    g.tube('plain', [(xp, yc - .05, zc), (xp, yc - .16, zc), (xp, yc - .16 - max(.2, over * .8), q * (D / 2 + .07)), (xp, .25, q * (D / 2 + .07)), (xp, .12, q * (D / 2 + .18))], .040, 10, bend=.06, fr=fr, **GALV)
                    for y in np.arange(.8, H - .6, 1.4):
                        g.lathe('plain', [(-.02, .046), (.02, .046)], (xp, y, q * (D / 2 + .07)), 'y', 12, fr=fr, **STEEL)
    top = H + rise + t / c
    if ridge:
        cm = cap or dict(mat='plain', col=(.16, .16, .165), u1=(.6, 0))
        m = {q: v for q, v in cm.items() if q != 'mat'}
        a = np.linspace(-.15, math.pi + .15, 9)
        R = .12
        xx = np.arange(-hw, hw + .01, .4)
        for i, (p, q) in enumerate(zip(xx[:-1], xx[1:])):
            P = np.stack([np.stack([np.full(9, v), top - .05 - sag * .6 * math.cos(v / hw * 1.4) + np.sin(a) * rr, np.cos(a) * rr * 1.15], -1) for v, rr in ((p, R), (q + .03, R - .012))])
            g.grid(cm['mat'], P, out=lambda w: w - A(0, top - .1, 0), fr=fr, **m)
    if snow is not None:    # a soft blanket, a little drawn back from the edges and hanging over the eaves
        n, k = max(10, int(W * 2)), 26
        X, Z = np.meshgrid(np.linspace(-hw - .03, hw + .03, n), np.linspace(-zmax - .10, zmax + .10, k))
        ed = np.minimum((hw + .03 - np.abs(X)), (zmax + .10 - np.abs(Z)))
        rr = r.uniform(0, 6, 6)
        lumps = .5 + .5 * np.sin(X * .9 + rr[0] + np.sin(Z * 1.1 + rr[1])) * np.sin(Z * 1.3 + rr[2])
        th = depth * (.75 + .4 * lumps) * np.clip(1 - (1 - np.clip(ed / .30, 0, 1)) ** 2.5, 0, 1)
        Y0 = H + s * (D / 2 - np.sqrt(Z ** 2 + .05)) + t / c
        snow.grid('snow', np.stack([X, Y0 + th - .035, Z], -1), out=(0, 1, 0), fr=fr, u1=(1, 0))
    return top


def chimney(g, x, z, y0, y1, w=.55, d=.45, mat='brick', pots=2, fr=WORLD, **kw):
    kw = kw or OWN
    g.box(mat, (x, (y0 + y1) / 2, z), (w / 2, (y1 - y0) / 2, d / 2), .012, grain=1, fr=fr, **kw)
    g.box('concrete', (x, y1 + .04, z), (w / 2 + .06, .045, d / 2 + .06), .012, fr=fr, **OWN)
    g.box(mat, (x, y1 - .22, z), (w / 2 + .03, .05, d / 2 + .03), .012, grain=1, fr=fr, **kw)
    for i in range(pots):
        g.lathe('plain', [(0, .11), (.05, .12), (.28, .095), (.34, .11), (.36, .10), (.34, .075), (.05, .07)], (x + (i - (pots - 1) / 2) * .26, y1 + .07, z), 'y', 18, fr=fr, col=(.30, .12, .06), u1=(.8, 0))


def steps(g, x, z, w, n, h=.17, d=.30, mat='concrete', fr=WORLD, **kw):
    """Steps in front of a door that go down towards +z; z is the back edge."""
    for i in range(n):
        y = h * (n - i)
        g.box(mat, (x, y / 2 - .2, z + d * (i + .5)), (w / 2, y / 2 + .2, d / 2 + .01), .015, grain=0, fr=fr, **(kw or OWN))


def rail(g, a, b, h=.95, post=1.6, mat='greyplank', r=.04, balusters=.14, **kw):
    """A railing from a to b."""
    a, b = A(*a), A(*b)
    L = np.linalg.norm(b - a)
    n = max(1, int(round(L / post)))
    f = Fr(a, unit(b - a), (0, 1, 0))
    for i in range(n + 1):
        g.box(mat, (L * i / n, h / 2, 0), (r, h / 2, r), .006, fr=f, **kw)
    for y in (h, .14):
        g.box(mat, (L / 2, y, 0), (L / 2, .025, .035), .006, grain=0, fr=f, **kw)
    if balusters:
        for x in np.arange(balusters, L - .05, balusters):
            g.box(mat, (x, h / 2 + .06, 0), (.014, h / 2 - .09, .014), .003, fr=f, **kw)


def lamp(g, x, y, z, fr=WORLD):
    """A small outside lamp on a wall, its light downwards."""
    g.tube('plain', [(x, y, z), (x, y + .12, z + .05), (x, y + .12, z + .22)], .012, 8, bend=.05, fr=fr, **DARK)
    g.lathe('plain', [(.0, .02), (-.03, .05), (-.10, .13), (-.105, .13), (-.04, .045)], (x, y + .12, z + .22), 'y', 18, fr=fr, **DARK)
    g.lathe('glow', [(-.10, .0), (-.09, .035), (-.05, .035)], (x, y + .11, z + .22), 'y', 10, fr=fr, u1=(.4, 1))


def sheet(g, cell, c, w, h, fr=WORLD, **kw):
    """A printed panel, flat, facing +z."""
    x, y, a, b = (q / 4096 for q in cell)
    P = A((c[0] - w / 2, c[1] - h / 2, c[2]), (c[0] + w / 2, c[1] - h / 2, c[2]), (c[0] + w / 2, c[1] + h / 2, c[2]), (c[0] - w / 2, c[1] + h / 2, c[2])).reshape(4, 3)
    g.poly('print', P, (0, 0, 1), A((x, y + b), (x + a, y + b), (x + a, y), (x, y)).reshape(4, 2), fr, u1=(kw.pop('rough', .5), kw.pop('glow', 0)), **kw)
