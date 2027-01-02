# Everything that stands beside the road: houses, barns, filling stations, fences, poles, signs. Writes Import/Roadside/Roadside.glb. Run print.ps1 first if the signs changed, and import.py afterwards.
# Sizes must match the table of solids in Source/TSDRally/Rally/Private/Sites.inl.
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build import *

P = {}


def model(*names):
    """Registers a model; it may return (model, snow on top of it)."""
    def go(f):
        for i, n in enumerate(names):
            r = f(i) if len(names) > 1 else f()
            if isinstance(r, tuple):
                P[n], P[n + 'Snow'] = r
            else:
                P[n] = r
        return f
    return go


CREAM = dict(col=(.62, .57, .44), u1=(.55, 0))
OAK = tint(.30, .20, .11, keep=.3)
GREY = tint(.34, .33, .30, keep=.2)
DRY = tint(.36, .33, .27, keep=.35)
NEW = dict(col=(.55, .36, .17), u1=(0, 0))       # fresh sawn wood
RED = (.235, .032, .018)
BOX = dict(col=(.60, .58, .53), u1=(0, 0))


# ---- forest

@model('LogCabin')
def _():
    g, s = Geo(), Geo()
    W, D, H, rise = 8.4, 6.2, 2.75, 2.2
    R, st = .135, .245
    holes = [[hole(2.0, 1.0, 1.1, 1.1), hole(4.2, .30, 1.0, 2.05), hole(6.5, 1.0, 1.1, 1.1)], [hole(1.9, 1.1, .9, .9), hole(4.4, 1.1, .9, .9)], [hole(2.4, 1.1, 1, .9), hole(6, 1.1, 1, .9)], [hole(3.1, 1.1, 1.2, 1.0)]]
    for k, fr in enumerate(sides(W, D)):
        L = W if k % 2 == 0 else D
        y = .30 + (st / 2 if k % 2 else 0)
        while y < H + (rise if k % 2 else -.05):
            a, b = -.30, L + .30
            if y > H:
                e = (y - H) / rise * L / 2
                a, b = e + .05, L - e - .05
                if b - a < .5:
                    break
            cut = [(a, b)]
            for h in holes[k]:
                if h['y'] - .09 < y < h['y'] + h['h'] + .09:
                    cut = [q for c, d in cut for q in ((c, min(d, h['x'] - h['w'] / 2)), (max(c, h['x'] + h['w'] / 2), d)) if q[1] - q[0] > .05]
            for c, d in cut:
                n = max(2, int((d - c) / 1.5))
                x = np.linspace(c, d, n + 1)
                r = R * (1 + rng.uniform(-.06, .06)) * (1 + .03 * np.sin(x * 1.7 + rng.uniform(0, 6)))
                g.tube('timber', np.stack([x, y + .012 * np.sin(x * 1.1 + rng.uniform(0, 6)), 0 * x - .10], -1), r, 14, fr=fr, caps='timber', col=(1.35, .88, .55), ao=.92)
            y += st
        for h in holes[k]:
            h['trim'], h['trimcol'], h['nx'] = .11, dict(col=(.26, .17, .09), u1=(.7, 0)), 2
            fill(g, fr.at(0, 0, .03), {**h, 'kind': 'door' if h['w'] == 1.0 and h['h'] > 2 else 'win', 'frame': dict(col=(.05, .13, .09), u1=(.5, 0)), 'leaf': dict(mat='plain', col=(.05, .13, .09), u1=(.5, 0))}, .10)
        g.box('plain', (L / 2, H / 2 + .1, -.22), (L / 2 - .05, H / 2, .02), .002, fr=fr, col=(.03, .022, .015), u1=(.9, 0))      # dark behind the joints
    for x in np.linspace(-W / 2, W / 2, 5):
        for z in (-D / 2, D / 2):
            g.box('stone', (x, -.3, z * .97), (.28, .48, .28), .05, **OWN)
    g.box('stone', (0, -.35, 0), (W / 2 - .15, .5, D / 2 - .15), .02, **OWN)
    roof(g, W, D, H, rise, 'slate', over=.55, gab=.65, edge=dict(mat='greyplank', col=(.20, .13, .08), u1=(.2, 0)), snow=s, gutter=False, col=(.62, .50, .42))
    # porch: floor, posts, its own low roof
    g.box('greyplank', (0, .14, D / 2 + .95), (W / 2 - .3, .06, .95), .01, grain=2, **GREY)
    for x in np.linspace(-W / 2 + .4, W / 2 - .4, 4):
        g.tube('timber', [(x, -.3, D / 2 + 1.78), (x, 2.28, D / 2 + 1.78)], .085, 12, col=(1.2, .85, .55))
        g.box('stone', (x, -.1, D / 2 + 1.78), (.16, .25, .16), .03, **OWN)
    g.tube('timber', [(-W / 2 + .1, 2.34, D / 2 + 1.78), (W / 2 - .1, 2.34, D / 2 + 1.78)], .10, 12, col=(1.2, .85, .55))
    f = Fr((0, 2.42, D / 2 + 2.15), (1, 0, 0), unit(A(0, .36, -2.15)))
    g.box('slate', (0, 1.10, 0), (W / 2 + .1, 1.12, .05), .01, grain=1, fr=f, u1=(1, 0), col=(.62, .50, .42))
    s.box('snow', (0, 1.06, .12), (W / 2 + .12, 1.05, .10), .09, fr=f, u1=(1, 0))
    for a, b in ((-W / 2 + .4, -1.35), (-.0 + 1.15, W / 2 - .4)):
        rail(g, (a, .2, D / 2 + 1.78), (b, .2, D / 2 + 1.78), .85, 1.5, 'timber', .04, .17, col=(1.1, .8, .5))
    steps(g, 0, D / 2 + 1.86, 1.6, 1, .16, .32, 'timber')
    for i in range(3):      # boots, bucket, bench: somebody lives here
        g.lathe('plain', [(0, .10), (.24, .13), (.25, .125), (.02, .09)], (2.2 + i * .42, .2, D / 2 + .5), 'y', 16, col=[(.12, .12, .13), (.10, .02, .015), (.20, .20, .19)][i], u1=(.5, .6 if i == 2 else 0))
    g.box('greyplank', (-2.3, .62, D / 2 + .45), (.85, .03, .18), .01, grain=0, **OAK)
    for x in (-3, -1.6):
        g.box('greyplank', (x, .40, D / 2 + .45), (.03, .2, .15), .01, **OAK)
    chimney(g, -2.3, -.9, 1, H + rise + .75, .8, .6, 'stone', 1)
    lamp(g, .75, 2.0, D / 2)
    return g, s


@model('FarmHouse')
def _():
    g, s = Geo(), Geo()
    W, D, H, rise = 11.0, 8.0, 4.15, 3.1
    win = lambda x, y, w=1.05, h=1.35: hole(x, y, w, h, trim=.11, nx=2, ny=2, sill='plain')
    F = sides(W, D)
    wall(g, F[0], W, H, 'siding', [win(1.5, 1.25), win(3.7, 1.25), hole(5.5, .52, 1.05, 2.15, 'door', trim=.13, leaf=dict(mat='plain', col=(.07, .16, .12), u1=(.45, 0))), win(7.3, 1.25), win(9.5, 1.25)], **PAINTED)
    wall(g, F[1], D, H, 'siding', [win(2, 1.25), win(6, 1.25), win(2.9, 4.1, .95, 1.25), win(5.1, 4.1, .95, 1.25)], rise, **PAINTED)
    wall(g, F[2], W, H, 'siding', [win(2, 1.25), win(5, 1.25), hole(7.6, .52, .95, 2.1, 'door', trim=.12), win(9.4, 1.25, .8, .9)], **PAINTED)
    wall(g, F[3], D, H, 'siding', [win(2, 1.25), win(6, 1.25), win(2.9, 4.1, .95, 1.25), win(5.1, 4.1, .95, 1.25)], rise, **PAINTED)
    g.box('stone', (0, -.15, 0), (W / 2 + .05, .60, D / 2 + .05), .02, grain=1, **OWN)
    for x in (-1, 1):
        for z in (-1, 1):
            g.box('plain', (x * (W / 2 - .03), (H + .45) / 2, z * (D / 2 - .03)), (.065, (H - .45) / 2, .065), .006, **WHITE)
    roof(g, W, D, H, rise, 'slate', over=.5, gab=.4, snow=s, col=(.75, .76, .80))
    for x in (-2.6, 2.6):   # dormers
        f = Fr((x, H + .75, D / 2 - 1.15), (1, 0, 0))
        dw, dh = 1.5, 1.35
        wall(g, f.at(-dw / 2, 0, .2), dw, dh, 'siding', [hole(dw / 2, .25, .85, .95, trim=.09)], .5, base=-.3, **PAINTED)
        for q in (-1, 1):
            z = .2 if q > 0 else .2
            g.poly('siding', A((q * dw / 2, -.3, .2), (q * dw / 2, dh, .2), (q * dw / 2, dh, -1.6), (q * dw / 2, -.3, -.3)).reshape(4, 3), (q, 0, 0), fr=f, **PAINTED)
        roof(g, 2.2, dw, dh, .5, 'slate', .16, .0, .07, Fr(f.p(A(0, 0, -.72)), (0, 0, -1), (0, 1, 0)), rafters=False, gutter=False, col=(.75, .76, .80), sag=0, snow=s, depth=.2)
    # veranda
    w, d = 5.2, 1.9
    g.box('greyplank', (0, .42, D / 2 + d / 2), (w / 2, .05, d / 2), .01, grain=2, **tint(.33, .34, .33, keep=.1))
    g.box('greyplank', (0, .12, D / 2 + d - .06), (w / 2, .28, .02), .005, grain=1, **tint(.5, .5, .47))
    for x in (-w / 2 + .1, -.95, .95, w / 2 - .1):
        g.box('plain', (x, 1.50, D / 2 + d - .12), (.06, 1.05, .06), .012, **WHITE)
        g.box('plain', (x, .62, D / 2 + d - .12), (.09, .16, .09), .012, **WHITE)
        g.box('plain', (x, 2.48, D / 2 + d - .12), (.10, .06, .10), .012, **WHITE)
    for a, b in ((-w / 2 + .1, -.95), (.95, w / 2 - .1)):
        rail(g, (a, .47, D / 2 + d - .12), (b, .47, D / 2 + d - .12), .85, 3, 'plain', .03, .13, **WHITE)
    g.box('plain', (0, 2.62, D / 2 + d - .12), (w / 2 + .05, .09, .07), .01, **WHITE)
    f = Fr((0, 2.70, D / 2 + d + .15), (1, 0, 0), unit(A(0, .55, -2.05)))
    g.box('slate', (0, 1.06, 0), (w / 2 + .2, 1.08, .045), .01, grain=1, fr=f, u1=(1, 0), col=(.75, .76, .80))
    s.box('snow', (0, 1.04, .12), (w / 2 + .2, 1.02, .10), .09, fr=f, u1=(1, 0))
    steps(g, 0, D / 2 + d, 1.7, 2, .17, .30, 'greyplank', **tint(.33, .34, .33, keep=.1))
    for x, z in ((1.7, .7), (-1.75, .75)):      # chairs
        for q in (-.24, .24):
            g.box('plain', (x + q, .70, D / 2 + z), (.02, .24, .22), .006, **WHITE)
        g.box('plain', (x, .84, D / 2 + z), (.25, .02, .24), .008, **WHITE)
        g.box('plain', (x, 1.15, D / 2 + z - .24), (.25, .30, .018), .008, **WHITE)
    chimney(g, 3.6, -.6, H + 1, H + rise + .9, .62, .5)
    lamp(g, .78, 2.05, D / 2)
    return g, s


def barn(W, D, H, rise, mat, look, rmat, rlook, holes_front, holes_side, edge, s, loft=True, sag=.03):
    g = Geo()
    F = sides(W, D)
    wall(g, F[0], W, H, mat, holes_front, inset=.10, **look)
    for k in (1, 3):
        wall(g, F[k], D, H, mat, holes_side, rise, inset=.10, **look)
    wall(g, F[2], W, H, mat, [], **look)
    em = {q: v for q, v in edge.items() if q != 'mat'}
    for x in (-1, 1):
        for z in (-1, 1):
            g.box(edge['mat'], (x * (W / 2 - .05), H / 2, z * (D / 2 - .05)), (.09, H / 2, .09), .008, **em)
    g.box('stone', (0, -.28, 0), (W / 2 + .06, .55, D / 2 + .06), .03, grain=1, **OWN)
    roof(g, W, D, H, rise, rmat, over=.5, gab=.45, edge=edge, sag=sag, snow=s, pipes=((1, 1),), **rlook)
    return g


@model('Barn')
def _():
    s = Geo()
    e = dict(mat='greyplank', col=(.55, .54, .50), u1=(.05, 0))
    look = dict(u1=(.0, 1))
    bd = dict(mat='plank', look=look, edge=e)
    g = barn(18, 11, 4.3, 4.3, 'plank', look, 'corrugated', tint(.55, .57, .58, keep=.5), [hole(9, .02, 4.2, 3.7, 'barn', trim=.16, trimcol=dict(col=(.55, .54, .50), u1=(.7, 0)), **bd), hole(2.9, 1.5, 1.0, .9, trim=.1), hole(5.0, 1.5, 1.0, .9, trim=.1), hole(13.4, 1.5, 1.0, .9, trim=.1), hole(15.6, 1.5, 1.0, .9, trim=.1)],
             [hole(5.5, 4.6, 1.5, 1.7, 'barn', trim=.13, trimcol=dict(col=(.55, .54, .50), u1=(.7, 0)), **bd), hole(2.3, 1.3, .9, .9, trim=.1), hole(8.7, 1.3, .9, .9, trim=.1)], e, s)
    for q in (-1, 1):       # beam with a pulley over the loft doors, and vents on the ridge
        g.box('timber', (q * 9.9, 7.35, 0), (.95, .09, .07), .01, grain=0, **OWN)
        g.lathe('plain', [(-.03, .0), (-.03, .11), (-.015, .07), (.015, .07), (.03, .11), (.03, 0)], (q * 10.6, 7.1, 0), 'z', 18, **DARK)
    for x in (-5, 0, 5):
        g.lathe('plain', [(0, .30), (.35, .30), (.36, .42), (.48, .42), (.75, .05), (.80, 0)], (x, 8.65, 0), 'y', 22, **GALV)
    ramp = Fr((0, 0, 5.5), (1, 0, 0))
    g.poly('concrete', A((-2.4, .05, .1), (2.4, .05, .1), (2.6, -.25, 1.9), (-2.6, -.25, 1.9)).reshape(4, 3), (0, .98, .16), fr=ramp, **OWN)
    return g, s


@model('Silo')
def _():
    g = Geo()
    R, H = 2.05, 8.6
    y = np.arange(0, H + .001, .0355)
    g.lathe('plain', np.stack([y, R + .012 * np.sin(y / .142 * 2 * math.pi)], -1), (0, 0, 0), 'y', 72, 60, **GALV)
    for h in np.arange(1.15, H, 1.15):
        g.lathe('plain', [(h - .03, R + .005), (h - .025, R + .03), (h + .025, R + .03), (h + .03, R + .005)], (0, 0, 0), 'y', 72, **STEEL)
    for a in np.linspace(0, 2 * math.pi, 19)[:-1]:
        g.box('plain', (0, H / 2, 0), (.035, H / 2, .03), .004, fr=Fr((math.cos(a) * (R + .03), 0, math.sin(a) * (R + .03)), (-math.sin(a), 0, math.cos(a))), **GALV)
    g.lathe('plain', [(H - .02, R + .14), (H + .02, R + .15), (H + 1.5, .42), (H + 1.52, .42), (H + 1.55, .5), (H + 1.72, .46), (H + 1.8, .05), (H + 1.8, 0)], (0, 0, 0), 'y', 54, 20, **GALV)
    for a in np.linspace(0, 2 * math.pi, 28)[:-1]:
        g.tube('plain', [(math.cos(a) * (R + .13), H + .05, math.sin(a) * (R + .13)), (math.cos(a) * .43, H + 1.53, math.sin(a) * .43)], .018, 6, **GALV)
    g.lathe('concrete', [(-.7, 2.35), (.10, 2.35), (.12, 2.32), (.12, 0)], (0, 0, 0), 'y', 48, **OWN)
    for x in (-.21, .21):   # ladder in a cage
        g.tube('plain', [(x, .9, R + .22), (x, H + .3, R + .22)], .018, 8, **STEEL)
    for h in np.arange(1, H + .2, .3):
        g.tube('plain', [(-.21, h, R + .22), (.21, h, R + .22)], .011, 6, **STEEL)
    for h in np.arange(2.6, H + .3, .85):
        a = np.linspace(-.3, math.pi + .3, 12)
        g.tube('plain', np.stack([np.cos(a) * .38, 0 * a + h, R + .30 + np.sin(a) * .42], -1), .012, 6, **STEEL)
    for a in np.linspace(.2, math.pi - .2, 4):
        g.tube('plain', [(math.cos(a) * .38, 2.6, R + .30 + math.sin(a) * .42), (math.cos(a) * .38, H + .3, R + .30 + math.sin(a) * .42)], .010, 6, **STEEL)
    g.box('plain', (1.2, 1.1, 1.62), (.35, .5, .06), .02, fr=Fr((0, 0, 0), (.8, 0, -.6)), **STEEL)
    return g


@model('MillShed')
def _():
    g, s = Geo(), Geo()
    W, D, H, rise = 19.6, 8.6, 3.9, 1.5
    for x in np.linspace(-9.7, 9.7, 5):
        for z in (4.2, -4.2):
            g.box('timber', (x, H / 2 - .2, z), (.13, H / 2 + .2, .13), .015, **OWN)
            g.lathe('concrete', [(-.6, .30), (.10, .27), (.12, .24), (.12, 0)], (x, 0, z), 'y', 20, **OWN)
            for q in (-1, 1):
                if abs(x + q * .5) < 9.9:
                    a, b = A(x, H - 1.1, z), A(x + q * 1.0, H - .12, z)
                    f = Fr((a + b) / 2, unit(b - a), (0, 0, 1))
                    g.box('timber', (0, 0, 0), (.70, .05, .07), .01, fr=f, **OWN)
        g.box('timber', (x, H - .08, 0), (.08, .13, D / 2), .012, grain=2, **OWN)
        g.box('timber', (x, H + rise / 2, 0), (.07, rise / 2, .07), .012, **OWN)
    for z in (4.2, -4.2):
        g.box('timber', (0, H + .02, z), (W / 2 + .3, .11, .08), .012, grain=0, **OWN)
    for y in np.arange(.15, H - .2, .245):       # boarded back with gaps
        g.box('greyplank', (0, y, -4.34), (W / 2, .112, .014), .003, grain=0, **tint(.40, .33, .25, keep=.4))
    roof(g, W, D, H + .1, rise, 'rustsheet', over=.7, gab=.6, rafters=False, gutter=False, snow=s, edge=dict(mat='greyplank', col=(.3, .25, .2), u1=(.3, 0)), sag=.05, u1=(.9, 0), col=(1.3, 1.15, 1.05))
    # the saw: bed on rails, a log on its carriage, band wheel housing, motor, boards coming off
    for z in (-.42, .42):
        g.box('plain', (-2, .35, z), (4.5, .06, .05), .008, **STEEL)
        for x in np.arange(-6.2, 2.5, 1.45):
            g.box('plain', (x, .13, z), (.05, .20, .05), .006, **STEEL)
    x = np.linspace(-5.6, -.9, 7)
    g.tube('bark', np.stack([x, 0 * x + .78, 0 * x], -1), .36, 22, caps='ends', **OWN)
    g.box('plain', (.2, 1.15, .05), (.42, .95, .70), .06, col=(.16, .28, .10), u1=(.45, .2))
    g.box('plain', (.2, 2.2, .05), (.30, .12, .5), .03, col=(.16, .28, .10), u1=(.45, .2))
    g.lathe('plain', [(-.28, 0), (-.28, .2), (.28, .2), (.3, .08), (.3, 0)], (.95, .8, .05), 'x', 22, col=(.05, .09, .15), u1=(.5, .3))
    for i in range(6):
        g.box('greyplank', (2.0, .46 + i * .055, 0), (2.0, .022, .30 - i * .004), .003, grain=0, **NEW)
    for i in range(3):
        for j in range(4):
            g.box('greyplank', (6.8, .25 + j * .26, -2.6 + i * 1.1), (2.0, .11, .46), .006, grain=0, **NEW)
    return g, s


@model('LogStack')
def _():
    g, s = Geo(), Geo()
    R0, L = .20, 4.4
    r = np.random.default_rng(3)
    x = -4.9
    rows = []
    row = []
    while x < 4.9:
        q = R0 * r.uniform(.72, 1.28)
        row.append((x + q, q + .16, q))
        x += 2 * q + .008
    rows.append(row)
    for k in range(5):      # each log lies in the dip between two
        up = []
        for (ax, ay, ar), (bx, by, br) in zip(rows[-1][:-1], rows[-1][1:]):
            q = R0 * r.uniform(.75, 1.2)
            d = math.hypot(bx - ax, by - ay)
            a, b = ar + q, br + q
            if d >= a + b:
                continue
            t = (a * a - b * b + d * d) / (2 * d)
            h = math.sqrt(max(a * a - t * t, 0))
            ux, uy = (bx - ax) / d, (by - ay) / d
            px, py = ax + ux * t - uy * h, ay + uy * t + ux * h
            if up and math.hypot(px - up[-1][0], py - up[-1][1]) < (q + up[-1][2]) * .97:
                continue
            up.append((px, py, q))
        rows.append(up[1:-1] if k % 2 else up)
    for row in rows:
        for px, py, q in row:
            dz, tip = r.uniform(-.22, .22), r.uniform(.86, .97)
            f = r.choice([-1, 1])
            z = np.linspace(-L / 2, L / 2, 6)
            rr = q * np.linspace(1, tip, 6)[::f]
            g.tube('bark', np.stack([px + .012 * np.sin(z * 1.3 + px), py + .010 * np.sin(z * 1.7 + py), z + dz], -1), rr, 16, caps='ends', col=(.9 + r.uniform(-.2, .15),) * 3, u1=(1, 0), ao=.9 if row is rows[-1] else .7)
    for z in (-1.4, 1.4):
        g.tube('bark', [(-5.1, .08, z), (5.1, .08, z)], .09, 12, caps='ends', **OWN)
    for px in (-5.15, 5.15):
        for z in (-1.3, 1.3):
            g.tube('timber', [(px, -.5, z), (px * 1.01, 1.7, z)], .07, 10, **OWN)
    n, k = 60, 14
    X, Z = np.meshgrid(np.linspace(-5, 5, n), np.linspace(-2.2, 2.2, k))
    top = np.array([max(py + math.sqrt(max(q * q - (v - px) ** 2, 0)) for row in rows for px, py, q in row if abs(v - px) < q * .999) if any(abs(v - px) < q * .999 for row in rows for px, py, q in row) else .2 for v in X[0]])
    top = np.convolve(np.pad(top, 2, 'edge'), np.ones(5) / 5, 'valid')
    e = np.clip((2.2 - np.abs(Z)) / .2, 0, 1) ** .5 * np.clip((5 - np.abs(X)) / .3, 0, 1)
    s.grid('snow', np.stack([X, top[None] + .17 * e - .04, Z], -1), out=(0, 1, 0), u1=(1, 0))
    return g, s


@model(*[f'Lumber{i}' for i in range(2)])
def _(i):
    g = Geo()
    for x in (-1.5, 0, 1.5):
        g.box('timber', (x, .06, 0), (.06, .09, .6), .008, grain=2, **OWN)
    y = .15
    for k in range(3 if i == 0 else 2):
        for j in range(8 if i == 0 else 11):
            for q in range(5 if i == 0 else 4):
                w = .6 / (5 if i == 0 else 4)
                g.box('greyplank', (rng.uniform(-.03, .03), y + .022, -.6 + w * (2 * q + 1)), (2.05 + rng.uniform(-.05, .03), .020, w - .006), .003, grain=0, **(NEW if i == 0 else tint(.45, .36, .25, keep=.15)))
            y += .045
        for x in (-1.5, 0, 1.5):
            g.box('greyplank', (x, y + .02, 0), (.03, .018, .6), .003, grain=2, **NEW)
        y += .045
    return g


@model('Firewood')
def _():
    g, s = Geo(), Geo()
    r = np.random.default_rng(5)
    for x in (-1.5, 0, 1.5):
        for z in (-.33, .33):
            g.box('timber', (x, .78 + (.10 if z < 0 else 0), z), (.045, .95 + (.10 if z < 0 else 0), .045), .008, **OWN)
    for z in (-.25, .25):
        g.box('timber', (0, .10, z), (1.6, .05, .04), .008, **OWN)
    y = .16
    k = 0
    while y < 1.38:         # split logs, ends to the front
        x = -1.5 + r.uniform(.03, .12)
        hi = .12
        while x < 1.42:
            w = r.uniform(.09, .15)
            n = r.integers(3, 6)
            a = np.sort(r.uniform(0, 2 * math.pi, n)) if r.random() < .4 else np.linspace(0, 2 * math.pi, n, endpoint=False) + r.uniform(0, 6)
            R = w * .63
            p = np.stack([x + w / 2 + np.cos(a) * R, y + .055 + np.sin(a) * R * .95], -1)
            l = .24 + r.uniform(-.03, .02)
            dz = r.uniform(-.02, .03)
            for e in (-1, 1):
                g.poly('ends', np.stack([p[:, 0], p[:, 1], 0 * a + e * l + dz], -1), (0, 0, e), (p - [x + w / 2, y + .055]) * 1.3 + [.05, .03], col=(1, .95, .85), ao=.9)
            for i in range(n):
                q0, q1 = p[i], p[(i + 1) % n]
                nn = A(q1[1] - q0[1], q0[0] - q1[0], 0)
                if np.linalg.norm(nn) < 1e-4:
                    continue
                g.poly('bark' if i == 0 else 'greyplank', A((*q0, l + dz), (*q1, l + dz), (*q1, -l + dz), (*q0, -l + dz)).reshape(4, 3), unit(nn), **(OWN if i == 0 else NEW), ao=.6)
            x += w - .004
        y += .108
        k += 1
    f = Fr((0, 1.76, .62), (1, 0, 0), unit(A(0, .28, -1.2)))
    g.box('rustsheet', (0, .62, 0), (1.85, .64, .012), .004, grain=1, fr=f, u1=(.9, 0), col=(1.2, 1.1, 1))
    s.box('snow', (0, .62, .10), (1.84, .62, .09), .08, fr=f, u1=(1, 0))
    return g, s


# ---- filling station

def racks(g, x, z, n=3):
    g.box('plain', (x, .55, z), (.45, .55, .25), .02, col=(.45, .46, .45), u1=(.4, .6))
    for i in range(n):
        g.box('plain', (x, .25 + i * .32, z + .27), (.40, .11, .03), .01, col=[(.5, .06, .03), (.05, .13, .35), (.5, .36, .03)][i % 3], u1=(.4, 0))


@model('Shop')
def _():
    g, s = Geo(), Geo()
    W, D, H = 12.0, 7.0, 3.35
    al = dict(col=(.20, .21, .22), u1=(.35, .8))
    F = sides(W, D)
    wall(g, F[0], W, H, 'plaster', [hole(2.9, .45, 4.2, 2.2, 'shop', nx=3, ny=1, frame=al, num=.9, sill='concrete'), hole(6.5, .06, 1.9, 2.6, 'glassdoor', nx=2, ny=1, frame=al, num=.95), hole(9.6, .45, 3.0, 2.2, 'shop', nx=2, ny=1, frame=al, num=.97, sill='concrete')], u1=(.25, 1), col=(.95, .95, .95))
    wall(g, F[1], D, H, 'plaster', [hole(2.5, 1.4, 1.1, .8, frame=al, nx=1, ny=1), hole(5.2, .04, .95, 2.1, 'door', frame=al, leaf=dict(mat='plain', col=(.25, .27, .28), u1=(.45, .5)), pane=False)], u1=(.25, 1))
    wall(g, F[2], W, H, 'plaster', [hole(3, 1.7, .9, .6, frame=al, nx=1, ny=1), hole(9, .04, 1, 2.1, 'door', leaf=dict(mat='plain', col=(.25, .27, .28), u1=(.45, .5)), pane=False)], u1=(.25, 1))
    wall(g, F[3], D, H, 'plaster', [hole(3.5, 1.3, 2.0, 1.0, frame=al, nx=2, ny=1)], u1=(.25, 1))
    for k, fr in enumerate(F):
        L = W if k % 2 == 0 else D
        g.box('brick', (L / 2, -.10, .0), (L / 2 + .04, .48, .045), .008, grain=1, fr=fr, **OWN)
    # flat roof with a deep fascia
    g.box('plain', (0, H + .26, .25), (W / 2 + .35, .26, D / 2 + .55), .02, col=(.50, .49, .45), u1=(.5, .1))
    g.box('concrete', (0, H + .50, .25), (W / 2 + .28, .03, D / 2 + .48), .01, grain=0, **tint(.16, .16, .16, keep=.2))
    g.box('plain', (0, H + .56, .25), (W / 2 + .38, .025, D / 2 + .58), .008, **GALV)
    sheet(g, (0, 0, 2048, 256), (0, H + .26, D / 2 + .25 + .556), 4.0, .50, glow=1)
    s.box('snow', (0, H + .68, .25), (W / 2 + .30, .14, D / 2 + .50), .12, u1=(1, 0))
    for x in (-4.2, 0, 4.2):
        g.box('glow', (x, H - .012, D / 2 + .42), (.60, .012, .07), .004, u1=(.6, 1))
    for x, z in ((3.6, -1.2), (-3, -1.5)):
        g.box('plain', (x, H + .95, z), (.65, .38, .45), .03, **GALV)
        g.lathe('plain', [(0, .30), (.04, .30), (.05, .26)], (x, H + 1.33, z), 'y', 22, **DARK)
    racks(g, 1.55, D / 2 + .35)
    g.box('plain', (-5.45, .42, D / 2 + .42), (.42, .42, .32), .03, col=(.46, .48, .50), u1=(.35, .7))     # ice and gas bottles
    for i in range(5):
        g.lathe('plain', [(0, .12), (.03, .15), (.42, .15), (.50, .10), (.52, .06), (.62, .06), (.62, 0)], (5.0 + .34 * (i % 3), .02 + .0 * i, D / 2 + .30 + .33 * (i // 3)), 'y', 16, col=[(.45, .07, .03), (.08, .2, .35)][i % 2], u1=(.45, .3))
    sheet(g, (2816, 3904, 192, 192), (.55 - 6 + 5.05, 1.5, D / 2 + .012), .01, .01)
    g.tube('plain', [(W / 2 + .06, .2, -2.9), (W / 2 + .06, H, -2.9)], .045, 10, **GALV)
    return g, s


@model('Canopy')
def _():
    g, s = Geo(), Geo()
    W, D, y = 11.0, 6.6, 4.35
    for x in (-3.6, 3.6):
        g.box('plain', (x, y / 2 - .1, 0), (.15, y / 2 + .1, .15), .02, col=(.52, .52, .50), u1=(.4, .2))
        g.box('concrete', (x, .05, 0), (.30, .45, .30), .03, **OWN)
        g.box('plain', (x, 1.2, 0), (.155, .30, .155), .02, col=(.42, .06, .03), u1=(.45, 0))
    g.box('plain', (0, y + .28, 0), (W / 2, .30, D / 2), .03, col=(.055, .15, .10), u1=(.4, .1))
    g.box('plain', (0, y - .035, 0), (W / 2 - .05, .02, D / 2 - .05), .005, col=(.60, .60, .58), u1=(.5, .1))
    for x in np.arange(-W / 2 + .5, W / 2, .5):
        g.box('plain', (x, y - .056, 0), (.006, .003, D / 2 - .1), .001, **STEEL)
    for x in (-3.6, 0, 3.6):
        for z in (-1.7, 1.7):
            g.box('plain', (x, y - .07, z), (.75, .035, .16), .01, **STEEL)
            g.box('glow', (x, y - .108, z), (.70, .008, .13), .003, u1=(1, 1))
    for q in (-1, 1):
        f = Fr((0, y + .28, 0), (q, 0, 0))
        sheet(g, (0, 0, 2048, 256), (0, 0, D / 2 + .012), 4.8, .60, fr=f, glow=1)
        g.box('glow', (-4.1, -.20, D / 2 + .012), (1.25, .03, .010), .003, fr=f, u1=(.5, 1))
        g.box('glow', (4.1, -.20, D / 2 + .012), (1.25, .03, .010), .003, fr=f, u1=(.5, 1))
    g.tube('plain', [(3.42, .3, .2), (3.42, y, .2)], .04, 10, **GALV)
    s.box('snow', (0, y + .70, 0), (W / 2 - .03, .15, D / 2 - .03), .13, u1=(1, 0))
    return g, s


@model('Pumps')
def _():
    g = Geo()
    g.box('concrete', (0, -.07, 0), (2.4, .22, .60), .06, grain=0, **OWN)
    for x in (-2.15, 2.15):
        g.tube('plain', [(x, .1, -.42), (x, .85, -.42), (x, .85, .42), (x, .1, .42)], .04, 12, bend=.12, col=(.50, .36, .03), u1=(.45, .1))
    for x in (-1.1, 1.1):
        g.box('plain', (x, .92, 0), (.43, .78, .25), .04, col=(.52, .51, .47), u1=(.35, .1))
        g.box('plain', (x, .55, 0), (.435, .30, .255), .04, col=(.055, .15, .10), u1=(.35, .1))
        g.box('plain', (x, 1.78, 0), (.46, .10, .28), .03, col=(.055, .15, .10), u1=(.35, .1))
        for q in (-1, 1):
            f = Fr((x, 0, 0), (q, 0, 0))
            sheet(g, (2048, 3904, 192, 192), (0, 1.36, .262), .52, .46, fr=f, glow=.6, rough=.25)
            for k in range(3):       # nozzles in their holsters, hoses
                u = -.28 + k * .28
                c = [(.03, .22, .06), (.32, .03, .02), (.03, .03, .035)][k]
                g.box('plain', (u, .90, .27), (.05, .12, .04), .015, fr=f, **DARK)
                g.box('plain', (u, .98, .33), (.022, .09, .035), .012, fr=f, col=c, u1=(.45, 0))
                g.tube('plain', [(u, .93, .34), (u + .02, .42, .40), (u + .09, .30, .37), (u + .13, .55, .31), (u + .11, 1.05, .27)], .016, 8, bend=.2, fr=f, **DARK)
    g.lathe('plain', [(0, .16), (.55, .17), (.60, .15), (.60, .02), (.5, 0)], (0, .15, 0), 'y', 22, **STEEL)
    return g


@model('PriceSign0', 'PriceSign1')
def _(i):
    g = Geo()
    c = (.055, .15, .10) if i == 0 else (.30, .03, .02)
    for x in (-.72, .72):
        g.box('plain', (x, 2.2, 0), (.06, 2.7, .06), .01, **(GALV if i == 0 else dict(col=(.25, .19, .14), u1=(.8, .3))))
    g.box('plain', (0, 3.85, 0), (.95, 1.75, .14), .04, col=c, u1=(.4, .1))
    for q in (-1, 1):
        sheet(g, (i * 512, 512, 512, 1024), (0, 3.85, .143), 1.72, 3.40, fr=Fr((0, 0, 0), (q, 0, 0)), glow=1 if i == 0 else .5)
    g.box('concrete', (0, -.1, 0), (.95, .28, .25), .04, grain=0, **OWN)
    return g


@model('BusStop')
def _():
    g, s = Geo(), Geo()
    look = tint(.24, .18, .12, keep=.45)
    for x in np.arange(-1.6, 1.61, .148):
        g.box('greyplank', (x, 1.18, -.72), (.070, 1.15, .014), .004, **look)
    for q in (-1, 1):
        for z in np.arange(-.65, .50, .148):
            g.box('greyplank', (q * 1.62, 1.18 if z < .0 else .62, z), (.014, 1.15 if z < 0 else .60, .070), .004, grain=1, **look)
        for z in (-.68, .62):
            g.box('timber', (q * 1.58, 1.1, z), (.05, 1.35, .05), .008, **OWN)
    g.box('greyplank', (0, .48, -.45), (1.45, .025, .20), .008, grain=0, **OAK)
    for x in (-1.2, 0, 1.2):
        g.box('timber', (x, .22, -.45), (.04, .24, .16), .006, **OWN)
    g.box('concrete', (0, -.12, 0), (1.9, .17, 1.0), .02, grain=0, **OWN)
    f = Fr((0, 2.50, 1.0), (1, 0, 0), unit(A(0, -.16, -2.0)))
    g.box('rustsheet', (0, .98, .02), (1.9, 1.0, .015), .004, grain=1, fr=f, u1=(.1, 0), col=(.13, .16, .15))
    for x in (-1.58, 1.58):
        g.box('timber', (x, .98, -.05), (.04, .95, .05), .006, fr=f, **OWN)
    s.box('snow', (0, .98, .13), (1.88, .97, .11), .10, fr=f, u1=(1, 0))
    sheet(g, (2432, 3904, 192, 192), (.9, 1.55, -.70), .42, .42)
    g.tube('plain', [(2.05, -.4, .8), (2.05, 2.7, .8)], .03, 10, **GALV)
    sheet(g, (2624, 3904, 192, 192), (2.05, 2.5, .835), .44, .44)
    g.box('plain', (2.05, 2.5, .82), (.22, .22, .008), .003, **STEEL)
    return g, s


# ---- French hills

@model('StoneHouse')
def _():
    g = Geo()
    W, D, H, rise = 10.0, 7.8, 5.6, 2.1
    sh = dict(u1=(0, 1))
    win = lambda x, y, h=1.35: hole(x, y, .95, h, nx=2, ny=3, shutters=sh, lintel='concrete', sill='concrete', inset=.2, open=float(rng.choice([4, 6, 24])))
    F = sides(W, D)
    wall(g, F[0], W, H, 'stone', [win(1.9, .95), hole(5.0, .16, 1.1, 2.2, 'door', lintel='concrete', inset=.25, leaf=dict(mat='plain', u1=(.5, 0), col=(.10, .07, .045))), win(8.1, .95), win(1.9, 3.5), win(5.0, 3.5), win(8.1, 3.5)], **OWN)
    wall(g, F[1], D, H, 'stone', [win(2.2, .95), win(5.6, .95), win(3.9, 3.5)], rise, **OWN)
    wall(g, F[2], W, H, 'stone', [win(2.5, 3.5), win(7.5, 3.5), hole(5, .1, .95, 2.1, 'door', inset=.25, lintel='concrete')], **OWN)
    wall(g, F[3], D, H, 'stone', [win(3.9, 3.5), hole(5.5, 1.2, .6, .7, nx=1, ny=1, inset=.22, lintel='concrete')], rise, **OWN)
    for x in (-1, 1):
        for z in (-1, 1):       # big corner stones, long and short in turn
            for i, y in enumerate(np.arange(-.2, H - .15, .36)):
                a, b = (.30, .17) if i % 2 else (.17, .30)
                g.box('concrete', (x * (W / 2 + .02 - a), y + .18, z * (D / 2 + .02 - b)), (a, .172, b), .018, **tint(.42, .37, .29, keep=.35))
    roof(g, W, D, H, rise, 'tile', over=.38, gab=.12, sag=.035, edge=dict(mat='timber', col=(.9, .75, .6), u1=(1, 0)), cap=dict(mat='plain', col=(.25, .095, .045), u1=(.85, 0)), col=(1.15, 1.1, 1.05))
    chimney(g, -3.9, .3, H + .8, H + rise + .95, .75, .55, 'stone', 2)
    g.box('concrete', (0, .02, D / 2 + .55), (.95, .12, .5), .03, grain=0, **OWN)
    for x in (-1.35, 1.4):      # pots with plants
        g.lathe('plain', [(0, .13), (.02, .15), (.32, .20), (.36, .21), (.36, .18), (.30, .16)], (x, .0, D / 2 + .4), 'y', 20, col=(.30, .12, .06), u1=(.85, 0))
        r = np.random.default_rng(int(abs(x) * 100))
        for k in range(46):
            a, e, l = r.uniform(0, 6.28), r.uniform(.5, 1.4), r.uniform(.14, .34)
            d = A(math.cos(a) * math.cos(e), math.sin(e), math.sin(a) * math.cos(e))
            c, side = A(x, .33, D / 2 + .4), unit(np.cross(d, A(0, 1, .1))) * .028
            n = unit(np.cross(d, side))
            g.poly('plain', [c, c + d * l * .6 + side, c + d * l, c + d * l * .6 - side], n if n[1] > 0 else -n, col=(.05, .10, .025) if r.random() < .8 else (.42, .05, .04), u1=(.7, 0))
    lamp(g, .85, 2.35, D / 2)
    return g


@model('StoneBarn')
def _():
    g = Geo()
    W, D, H, rise = 12.0, 7.2, 3.9, 1.9
    F = sides(W, D)
    wd = dict(mat='plank', look=OWN, edge=dict(mat='plank', col=(.8, .8, .8), u1=(1, 0)))
    wall(g, F[0], W, H, 'stone', [hole(4, -.02, 3.0, 2.9, 'barn', inset=.3, lintel='timber', **wd), hole(8.2, .05, 1.1, 2.1, 'door', inset=.3, lintel='timber', pane=False, frame=dict(col=(.12, .08, .05), u1=(.7, 0)),  leaf=dict(mat='plank', u1=(1, 0))), hole(10.4, 1.4, .7, .7, 'win', nx=1, ny=1, inset=.3, lintel='timber')], **OWN)
    wall(g, F[1], D, H, 'stone', [hole(3.6, 3.1, 1.0, 1.2, 'barn', inset=.25, lintel='timber', **wd)], rise, **OWN)
    wall(g, F[2], W, H, 'stone', [hole(3, 2.2, .25, .8, 'dark'), hole(6, 2.2, .25, .8, 'dark'), hole(9, 2.2, .25, .8, 'dark')], **OWN)
    wall(g, F[3], D, H, 'stone', [hole(3.6, 1.2, .9, .9, 'win', nx=2, ny=2, inset=.3, lintel='timber')], rise, **OWN)
    roof(g, W, D, H, rise, 'tile', over=.42, gab=.14, sag=.07, gutter=False, edge=dict(mat='timber', col=(.8, .7, .6), u1=(1, 0)), cap=dict(mat='plain', col=(.22, .085, .04), u1=(.9, 0)), col=(.95, .95, .95))
    return g


@model('Cafe')
def _():
    g = Geo()
    W, D, H, rise = 11.0, 8.0, 5.3, 2.0
    sh = dict(u1=(0, 1))
    win = lambda x, y=3.35: hole(x, y, 1.0, 1.4, nx=2, ny=3, shutters=sh, sill='concrete', inset=.18)
    wood = dict(col=(.06, .10, .13), u1=(.45, 0))
    F = sides(W, D)
    wall(g, F[0], W, H, 'plaster', [hole(2.3, .55, 2.6, 1.95, 'shop', nx=3, ny=2, frame=wood, inset=.2, sill='plain'), hole(5.5, .10, 1.6, 2.4, 'glassdoor', nx=2, ny=2, frame=wood, inset=.2), hole(8.7, .55, 2.6, 1.95, 'shop', nx=3, ny=2, frame=wood, inset=.2, sill='plain'), win(1.9), win(5.5), win(9.1)], u1=(.35, 0), col=(.60, .48, .30))
    for k in (1, 3):
        wall(g, F[k], D, H, 'plaster', [win(2.3), win(5.7), hole(4, 1.2, .9, 1.1, sill='concrete', inset=.18)], rise, u1=(.35, 0), col=(.60, .48, .30))
    wall(g, F[2], W, H, 'plaster', [win(3), win(8), hole(5.5, .1, 1, 2.1, 'door')], u1=(.35, 0), col=(.60, .48, .30))
    for k, fr in enumerate(F):
        L = W if k % 2 == 0 else D
        g.box('stone', (L / 2, -.12, 0), (L / 2 + .035, .55, .035), .01, grain=1, fr=fr, **OWN)
        g.box('plaster', (L / 2, 2.95, .01), (L / 2 + .03, .07, .035), .01, grain=0, fr=fr, **tint(.58, .55, .48))
    roof(g, W, D, H, rise, 'tile', over=.42, gab=.14, sag=.025, edge=dict(mat='plain', col=(.45, .42, .36), u1=(.7, 0)), cap=dict(mat='plain', col=(.25, .095, .045), u1=(.85, 0)), col=(1.25, 1.15, 1.05))
    chimney(g, 3.8, .2, H + .7, H + rise + .9, .8, .5, 'brick', 3)
    g.box('plain', (0, 2.72, D / 2 + .06), (3.0, .22, .05), .015, **wood)
    sheet(g, (0, 256, 2048, 256), (0, 2.72, D / 2 + .113), 5.9, .41, rough=.45)
    for x in (-3.2, 3.2):       # striped awnings that hang a little
        n = 13
        u, v = np.linspace(-1.5, 1.5, 2 * n), np.linspace(0, 1, 7)
        for i in range(n):
            a, b = -1.5 + 3 * i / n, -1.5 + 3 * (i + 1) / n
            X, V = np.meshgrid([a, b], v)
            Y = 2.62 - .62 * V - .05 * np.sin(V * math.pi)
            c = (.34, .035, .025) if i % 2 else (.58, .54, .45)
            g.grid('plain', np.stack([x + X, Y, D / 2 + .10 + 1.35 * V], -1), out=(0, 1, .3), col=c, u1=(.8, 0))
            g.grid('plain', np.stack([x + X, Y - .006, D / 2 + .10 + 1.35 * V], -1), out=(0, -1, -.3), col=tuple(q * .5 for q in c), u1=(.8, 0))
            w = np.linspace(0, 1, 5)
            X, V = np.meshgrid(np.linspace(a, b, 6), w)
            drop = V * (.17 + .03 * np.sin((X - a) / (b - a) * math.pi))
            for q in (-1, 1):
                g.grid('plain', np.stack([x + X, 2.0 - drop, D / 2 + 1.45 + q * .002 + 0 * X], -1), out=(0, 0, q), col=c, u1=(.8, 0))
        for q in (-1.45, 1.45):
            g.tube('plain', [(x + q, 2.0, D / 2 + 1.44), (x + q, 1.75, D / 2 + .05)], .012, 8, **DARK)
    g.box('plain', (1.7, .55, D / 2 + .5), (.34, .55, .03), .01, fr=Fr((0, 0, 0), (1, 0, 0), unit(A(0, 1, -.06))), col=(.02, .025, .022), u1=(.8, 0))
    sheet(g, (2816, 3904, 192, 192), (1.7, .55, D / 2 + .535), .6, .95, fr=Fr((0, 0, 0), (1, 0, 0), unit(A(0, 1, -.06))))
    lamp(g, -1.05, 2.15, D / 2), lamp(g, 1.05, 2.15, D / 2)
    return g


@model('Chapel0', 'Chapel1')
def _(i):
    g, s = Geo(), Geo()
    W, D, H, rise = 6.0, 9.8, 4.2, 2.9
    mat, look = ('stone', OWN) if i == 0 else ('plaster', dict(u1=(.3, 0), col=(.62, .60, .55)))
    F = sides(W, D)
    arch = dict(inset=.28)
    slit = lambda x: hole(x, 1.7, .6, 1.5, nx=1, ny=4, sill='concrete', **arch)
    wall(g, F[0], W, H, mat, [hole(3, .16, 1.4, 2.4, 'door', pane=False, leaf=dict(mat='plank', u1=(1, 0)), lintel='concrete', frame=dict(col=(.12, .08, .05), u1=(.7, 0)), **arch), hole(3, 4.1, .8, .8, nx=2, ny=2, **arch)], rise, **look)
    wall(g, F[1], D, H, mat, [slit(2), slit(4.9), slit(7.8)], **look)
    wall(g, F[2], W, H, mat, [], rise, **look)
    wall(g, F[3], D, H, mat, [slit(2), slit(4.9), slit(7.8)], **look)
    for x in (-1, 1):
        for z in (-4.4, 0, 4.4):
            f = Fr((x * 3.0, 0, z), (0, 0, -x))
            g.box(mat, (0, .9, .18), (.30, 1.9, .32), .03, grain=1, fr=f, **look)
            g.box('concrete', (0, 2.85, .18), (.33, .06, .36), .02, grain=0, fr=f, **OWN)
    rm = 'tile' if i == 0 else 'slate'
    roof(g, D, W, H, rise, rm, over=.3, gab=.10 if i == 0 else .35, fr=Fr((0, 0, 0), (0, 0, -1)), sag=.02, gutter=False, rafters=i == 1, snow=s, edge=dict(mat='timber', col=(.8, .7, .6), u1=(1, 0)), cap=dict(mat='plain', col=(.25, .095, .045) if i == 0 else (.13, .13, .14), u1=(.85, 0)), **(dict(col=(1, 1, 1)) if i == 0 else dict(col=(.9, .9, .95))))
    if i == 0:      # a wall with a bell in it over the front
        z = D / 2 - .22
        for x in (-.62, .62):
            g.box('stone', (x, H + rise + .55, z), (.24, 1.05, .26), .03, grain=1, **OWN)
        g.box('stone', (0, H + rise - .35, z), (.92, .35, .27), .03, grain=1, **OWN)
        g.box('stone', (0, H + rise + 1.72, z), (.95, .16, .30), .03, grain=1, **OWN)
        g.poly('stone', A((-.9, H + rise + 1.86, z + .28), (.9, H + rise + 1.86, z + .28), (0, H + rise + 2.4, z + .28)).reshape(3, 3), (0, 0, 1), **OWN)
        g.poly('stone', A((-.9, H + rise + 1.86, z - .28), (.9, H + rise + 1.86, z - .28), (0, H + rise + 2.4, z - .28)).reshape(3, 3), (0, 0, -1), **OWN)
        for q in (-1, 1):
            g.poly('stone', A((q * .9, H + rise + 1.86, z + .28), (q * .9, H + rise + 1.86, z - .28), (0, H + rise + 2.4, z - .28), (0, H + rise + 2.4, z + .28)).reshape(4, 3), (q * .5, .8, 0), **OWN)
        top, by = (0, H + rise + 2.35, z), H + rise + .95
    else:           # a little turret of shingles
        z = D / 2 - 1.3
        g.box('siding', (0, H + rise + .5, z), (.62, 1.15, .62), .02, grain=1, **tint(.20, .13, .08, keep=.4))
        for k in range(4):
            a = k * math.pi / 2
            f = Fr((0, H + rise + .95, z), (math.cos(a), 0, math.sin(a)))
            g.poly('plain', A((-.3, -.35, .625), (.3, -.35, .625), (.3, .4, .625), (-.3, .4, .625)).reshape(4, 3), (0, 0, 1), fr=f, col=(.01, .01, .01), u1=(.9, 0))
            for y in np.arange(-.3, .4, .13):
                g.box('greyplank', (0, y, .64), (.30, .035, .012), .004, grain=0, fr=f, **tint(.2, .13, .08))
            g.poly('slate', A((-.85, .70, .85), (.85, .70, .85), (0, 2.9, 0)).reshape(3, 3), unit(A(0, .36, .93)), fr=f, u1=(1, 0))
            s.poly('snow', A((-.83, .76, .88), (.83, .76, .88), (.35, 1.9, .47), (-.35, 1.9, .47)).reshape(4, 3), unit(A(0, .36, .93)), fr=f, u1=(1, 0))
        top, by = (0, H + rise + 3.75, z), None
    g.tube('plain', [top, (top[0], top[1] + 1.0, top[2])], .022, 8, **DARK), g.tube('plain', [(-.25, top[1] + .68, top[2]), (.25, top[1] + .68, top[2])], .022, 8, **DARK)
    if by:
        g.lathe('plain', [(-.42, .30), (-.40, .30), (-.30, .23), (-.05, .18), (.03, .12), (.06, 0)], (0, by, z), 'y', 26, col=(.20, .13, .045), u1=(.4, 1))
        g.tube('timber', [(-.4, by + .08, z), (.4, by + .08, z)], .04, 10, **OWN)
    steps(g, 0, D / 2, 2.4, 2, .15, .34)
    return g, s


@model(*[f'VineWall{i}' for i in range(3)])
def _(i):
    """A dry stone wall, 3 m: a bumpy core with flat stones set on edge along its top."""
    g = Geo()
    r = np.random.default_rng(20 + i)
    n, k = 34, 16
    x = np.linspace(-1.52, 1.52, n)
    a = np.linspace(0, 1, k)
    prof = np.stack([.30 - .07 * a, -.45 + 1.33 * a], -1)
    h = r.normal(0, 1, (k, n))
    h = (h + np.roll(h, 1, 1) + np.roll(h, 1, 0)) / 3
    h[:, [0, -1]] = 0
    for q in (-1, 1):
        X, Z = np.meshgrid(x, prof[:, 0])
        Y = np.repeat(prof[:, 1:], n, 1)
        g.grid('drystone', np.stack([X, Y, q * (Z + .030 * h)], -1), np.stack([X + 4 * i + 2 * q, Y], -1).reshape(-1, 2), out=(0, 0, q), **DRY)
    u = -1.5
    while u < 1.46:
        w = r.uniform(.07, .17)
        f = turned((min(u + w / 2, 1.44), .90 + r.uniform(0, .05), r.uniform(-.02, .02)), r.uniform(-5, 5), 0, r.uniform(-9, 9))
        g.box('drystone', (0, 0, 0), (w / 2 - .004, .15 + r.uniform(-.03, .03), .25 + r.uniform(-.03, .03)), .03, fr=f, **DRY)
        u += w
    return g


@model('Vines0', 'Vines1')
def _(i):
    """Six metres of a row of vines on wires."""
    g = Geo()
    r = np.random.default_rng(40 + i)
    for x in (-3, 0):
        g.box('timber', (x, .55, 0), (.035, 1.0, .035), .008, **OWN)
    for y in (.65, 1.0, 1.35):
        g.tube('plain', [(-3, y, 0), (3, y, 0)], .004, 4, caps=False, **GALV)
    for x in np.arange(-2.6, 3, 1.05):
        p = [(x, -.05, 0), (x + r.uniform(-.06, .06), .30, r.uniform(-.05, .05)), (x + r.uniform(-.08, .08), .62, r.uniform(-.03, .03)), (x + .5 * r.choice([-1, 1]), .72, 0)]
        g.tube('bark', p, [.040, .030, .030, .014], 8, **OWN)
    for _ in range(950):    # leaves: a full hedge, wider at the top
        x, y = r.uniform(-3, 3), .55 + r.beta(1.6, 1.3) * 1.05
        z = r.normal(0, .13 + .05 * (y - .5))
        l = r.uniform(.055, .10)
        f = turned((x, y, z), r.uniform(0, 360), r.uniform(-65, 65), r.uniform(0, 360))
        pts = A((0, -.9, 0), (.75, -.55, .12), (1, .15, 0), (.45, .45, .1), (0, 1, 0), (-.45, .45, .1), (-1, .15, 0), (-.75, -.55, .12)).reshape(8, 3) * l
        c = np.array([.050, .105, .020]) * r.uniform(.6, 1.5) * (1, 1, 1)
        if r.random() < .08:
            c = np.array([.22, .15, .03])
        n = A(0, 0, 1)
        for q in (1, -1):
            g.poly('leaf', pts + n * q * .001, n * q, fr=f, col=c * (1 if q > 0 else .8), u1=(.6, 0), ao=.55 + .45 * min(1, abs(z) / .2 + max(0, y - 1.2)))
    return g


@model('Cross')
def _():
    g, s = Geo(), Geo()
    st = tint(.45, .43, .38, keep=.5)
    g.box('concrete', (0, .05, 0), (.55, .32, .55), .04, **st), g.box('concrete', (0, .50, 0), (.38, .15, .38), .03, **st), g.box('concrete', (0, 1.0, 0), (.22, .40, .22), .03, **st)
    g.box('concrete', (0, 2.25, 0), (.11, .90, .09), .025, **st), g.box('concrete', (0, 2.62, 0), (.50, .10, .088), .025, grain=0, **st)
    s.box('snow', (0, .70, 0), (.37, .07, .37), .06, u1=(1, 0)), s.box('snow', (0, 2.76, 0), (.49, .06, .085), .05, u1=(1, 0))
    return g, s


@model('GatePost')
def _():
    g, s = Geo(), Geo()
    g.box('stone', (0, .55, 0), (.26, 1.0, .26), .03, grain=1, **OWN)
    g.box('concrete', (0, 1.60, 0), (.33, .06, .33), .02, **OWN)
    g.lathe('concrete', [(0, .10), (.05, .12), (.10, .17), (.20, .19), (.30, .15), (.36, .05), (.37, 0)], (0, 1.64, 0), 'y', 24, 60, **OWN)
    s.box('snow', (0, 1.72, 0), (.32, .07, .32), .06, u1=(1, 0))
    return g, s


# ---- north

def northwin(x, y, w=.95, h=1.25, **k):
    return hole(x, y, w, h, trim=.12, nx=2, ny=3, sill='plain', **k)


@model('RedHouse')
def _():
    g, s = Geo(), Geo()
    W, D, H, rise = 9.8, 7.2, 3.9, 3.2
    F = sides(W, D)
    wall(g, F[0], W, H, 'plank', [northwin(1.5, 1.2), northwin(3.2, 1.2), hole(4.9, .50, 1.0, 2.1, 'door', trim=.14, leaf=dict(mat='plain', col=(.07, .12, .17), u1=(.45, 0))), northwin(6.6, 1.2), northwin(8.3, 1.2)], **PAINTED)
    for k in (1, 3):
        wall(g, F[k], D, H, 'plank', [northwin(1.9, 1.2), northwin(5.3, 1.2), northwin(2.75, 4.0, .9, 1.15), northwin(4.45, 4.0, .9, 1.15)], rise, **PAINTED)
    wall(g, F[2], W, H, 'plank', [northwin(2, 1.2), northwin(5, 1.2), northwin(8, 1.2)], **PAINTED)
    for x in (-1, 1):
        for z in (-1, 1):
            g.box('plain', (x * (W / 2 - .05), (H + .4) / 2, z * (D / 2 - .05)), (.095, (H - .4) / 2, .095), .006, **WHITE)
    g.box('stone', (0, -.20, 0), (W / 2 + .03, .62, D / 2 + .03), .03, grain=1, **OWN)
    for fr, L in zip(F, (W, D, W, D)):
        g.box('plain', (L / 2, .47, .02), (L / 2, .07, .03), .006, fr=fr, **WHITE)
    roof(g, W, D, H, rise, 'tile', over=.5, gab=.42, snow=s, depth=.36, sag=.015, cap=dict(mat='plain', col=(.14, .05, .03), u1=(.85, 0)), col=(.55, .45, .42))
    # porch with a small gable and carved posts
    w, d = 2.4, 1.5
    g.box('greyplank', (0, .40, D / 2 + d / 2), (w / 2, .05, d / 2), .01, grain=2, **GREY)
    for x in (-w / 2 + .09, w / 2 - .09):
        g.box('plain', (x, 1.45, D / 2 + d - .1), (.055, 1.05, .055), .014, **WHITE)
        rail(g, (x, .45, D / 2 + .1), (x, .45, D / 2 + d - .1), .8, 3, 'plain', .03, .12, **WHITE)
    for x in (-.85, .85):
        rail(g, (x - .25, .45, D / 2 + d - .1), (x + .25, .45, D / 2 + d - .1), .8, 3, 'plain', .02, .12, **WHITE)
    f = Fr((0, 0, D / 2 + d / 2 + .05), (0, 0, -1))
    roof(g, d + .1, w - .1, 2.5, .85, 'tile', .2, .12, .09, f, gutter=False, rafters=False, snow=s, depth=.25, sag=0, cap=dict(mat='plain', col=(.14, .05, .03), u1=(.85, 0)), col=(.55, .45, .42))
    wall(g, Fr((-w / 2 + .05, 0, D / 2 + d), (1, 0, 0)), w - .1, 2.5, 'plank', [], .85, base=2.35, **PAINTED)
    steps(g, 0, D / 2 + d, 1.2, 2, .17, .28, 'greyplank', **GREY)
    chimney(g, 1.2, -.5, H + 1.4, H + rise + .85, .7, .55, 'brick', 1)
    lamp(g, .75, 2.1, D / 2)
    return g, s


@model('RedBarn')
def _():
    s = Geo()
    e = dict(mat='plain', **WHITE)
    look = PAINTED
    bd = dict(mat='plank', look=dict(u1=(0, 1)), edge=dict(mat='greyplank', col=(.55, .54, .50), u1=(0, 0)))
    g = barn(14, 8, 3.9, 3.4, 'plank', look, 'rustsheet', dict(col=(.16, .17, .175), u1=(.1, 0)), [hole(7, .05, 3.4, 3.1, 'barn', trim=.14, **bd), hole(2.4, 1.3, .9, .9, trim=.11, nx=2), hole(11.6, 1.3, .9, .9, trim=.11, nx=2)], [hole(4, 4.1, 1.2, 1.4, 'barn', trim=.12, **bd), hole(1.8, 1.3, .8, .8, trim=.1), hole(6.2, 1.3, .8, .8, trim=.1)], e, s, sag=.02)
    g.box('timber', (0, .0, 5.1), (2.0, .10, 1.1), .02, grain=2, fr=Fr((0, 0, 0), (1, 0, 0), unit(A(0, 1, .10))), **OWN)
    return g, s


@model('BoatShed')
def _():
    g, s = Geo(), Geo()
    W, D, H, rise = 5.0, 7.0, 2.5, 1.6
    F = sides(W, D)
    bd = dict(mat='plank', look=dict(u1=(0, 1)), edge=dict(mat='greyplank', col=(.55, .54, .50), u1=(0, 0)))
    wall(g, F[0], W, H, 'plank', [hole(2.5, .05, 2.7, 2.25, 'barn', trim=.13, **bd), hole(2.5, 2.9, .6, .6, trim=.09)], rise, **PAINTED)
    wall(g, F[1], D, H, 'plank', [hole(3.5, 1.2, .8, .7, trim=.1)], **PAINTED), wall(g, F[3], D, H, 'plank', [hole(3.5, 1.2, .8, .7, trim=.1)], **PAINTED), wall(g, F[2], W, H, 'plank', [], rise, **PAINTED)
    for x in (-1, 1):
        for z in (-1, 1):
            g.box('plain', (x * (W / 2 - .04), H / 2, z * (D / 2 - .04)), (.08, H / 2, .08), .006, **WHITE)
            g.box('stone', (x * (W / 2 - .2), -.25, z * (D / 2 - .2)), (.3, .35, .3), .06, **OWN)
    roof(g, D, W, H, rise, 'corrugated', .38, .35, .10, Fr((0, 0, 0), (0, 0, -1)), gutter=False, snow=s, depth=.34, col=(.18, .19, .20), u1=(.2, 0))
    g.lathe('plain', [(-.05, .22), (-.05, .36), (.05, .36), (.05, .22)], (1.85, 1.55, D / 2 + .09), 'z', 30, col=(.50, .10, .03), u1=(.5, 0))
    return g, s


@model('Boat0', 'Boat1')
def _(i):
    """A clinker boat lying keel up on two trestles."""
    g, s = Geo(), Geo()
    L, B, H = 4.5, 1.5, .62
    n, k = 40, 8
    t = np.linspace(-1, 1, n)
    wide = (1 - np.abs(t) ** 2.4) ** .7 * np.where(t > 0, 1 - .15 * t, 1)
    for q in (-1, 1):
        for j in range(k):  # planks that overlap
            a0, a1 = j / k, (j + 1) / k + .03
            pts = []
            for v, out in ((a0, .016), (a1, .0)):
                ang = min(v, .999) * math.pi / 2
                keel = .10 * np.abs(t) ** 3
                y = H * np.sin(ang) ** .8 + .26 - .22 * np.abs(t) ** 2 * (1 - v)
                z = q * (np.cos(ang) ** .75 * B / 2 * wide + out)
                pts.append(np.stack([t * L / 2 * (1 - .05 * v), y + out + keel * v, z], -1))
            c = ((.50, .48, .42), (.10, .20, .27))[i] if j > 1 else (.30, .045, .03) if i == 0 else (.50, .48, .42)
            g.grid('greyplank', np.stack(pts), out=(0, .6, q), u1=(.08, 0), col=c)
    g.tube('timber', np.stack([t * L / 2 * .96, H + .27 + .10 * np.abs(t) ** 3, 0 * t], -1), .035, 8, **OWN)
    for x in (-1.2, 1.2):
        g.box('timber', (x, .20, 0), (.05, .05, .85), .008, grain=2, **OWN)
        for z in (-.7, .7):
            g.box('timber', (x, -.05, z), (.05, .28, .05), .008, **OWN)
    X, V = np.meshgrid(t * .96, np.linspace(-1, 1, 15))
    yy = H * np.cos(V * 1.1) ** .8 + .29 + .10 * np.abs(X) ** 3
    s.grid('snow', np.stack([X * L / 2, yy + .13 * (1 - np.abs(V) ** 3) * (1 - np.abs(X) ** 6) - .03, V * .52 * B * np.interp(X, t, wide)], -1), out=(0, 1, 0), u1=(1, 0))
    return g, s


# ---- desert

ADOBE = dict(u1=(.15, 1), col=(1, 1, 1))


@model('DesertShop')
def _():
    g = Geo()
    W, D, H = 10.4, 7.0, 3.5
    wd = dict(col=(.10, .22, .22), u1=(.7, 0))
    F = sides(W, D)
    wall(g, F[0], W, 4.25, 'plaster', [hole(2.6, .85, 2.9, 1.55, 'shop', nx=3, ny=1, frame=wd, sill='concrete'), hole(5.6, .08, 1.0, 2.15, 'door', leaf=dict(mat='plain', col=(.10, .22, .22), u1=(.7, 0)), trim=.1, trimcol=wd), hole(8.3, .0, 2.9, 2.7, 'barn', mat='corrugated', look=dict(col=(.35, .36, .36), u1=(.5, 0)))], **ADOBE)
    for k in (1, 2, 3):
        L = W if k == 2 else D
        wall(g, F[k], L, 3.9 if k != 2 else 3.4, 'plaster', [hole(L * .3, 1.4, 1.0, .9, frame=wd, sill='concrete', nx=2), hole(L * .7, 1.4, 1.0, .9, frame=wd, sill='concrete', nx=2)], **ADOBE)
    for (x, z, hx, hz, y) in ((0, D / 2 - .12, W / 2, .14, 4.25), (W / 2 - .12, 0, .14, D / 2, 3.9), (-W / 2 + .12, 0, .14, D / 2, 3.9), (0, -D / 2 + .12, W / 2, .14, 3.4)):
        g.box('plaster', (x, y + .0, z), (hx + .02, .09, hz + .03), .05, grain=0, **ADOBE)
        g.box('plaster', (x - .18 * np.sign(x), y - .5, z - .18 * np.sign(z)), (hx - .05 if hx > 1 else .03, .5, hz - .05 if hz > 1 else .03), .01, **ADOBE)
    g.box('concrete', (0, 3.25, 0), (W / 2 - .2, .05, D / 2 - .2), .01, grain=0, **tint(.20, .18, .16, keep=.3))
    for x in np.arange(-W / 2 + .7, W / 2, 1.15):    # roof beams that stick out
        g.tube('timber', [(x, 3.05, D / 2 - .3), (x + .02, 3.05, D / 2 + .42)], .075, 12, **OWN)
    g.box('plank', (-1.9, 3.72, D / 2 + .05), (2.45, .36, .03), .01, grain=0, **tint(.30, .03, .02))
    sheet(g, (2048, 0, 2048, 256), (-1.9, 3.72, D / 2 + .084), 4.8, .60, rough=.7)
    g.box('plain', (2.6, 3.72, -1.0), (.55, .40, .55), .03, **GALV)
    g.tube('plain', [(4.6, 3.2, -2.6), (4.6, 5.0, -2.6)], .07, 12, **STEEL)
    g.box('greyplank', (-2.6, .45, D / 2 + .45), (1.1, .03, .2), .01, grain=0, **OAK)
    for x in (-3.5, -1.7):
        g.box('greyplank', (x, .22, D / 2 + .45), (.03, .23, .17), .01, **OAK)
    g.box('plain', (.95, .85, D / 2 + .38), (.36, .85, .32), .04, col=(.30, .03, .02), u1=(.35, .2))    # a cold-drink machine
    sheet(g, (2240, 3904, 192, 192), (.95, 1.25, D / 2 + .705), .5, .5)
    lamp(g, .0, 2.5, D / 2), lamp(g, -4.7, 2.6, D / 2)
    return g


@model('OldCanopy')
def _():
    g = Geo()
    y = 3.35
    for x in (-2.7, 2.7):
        g.box('timber', (x, y / 2 - .2, 1.9), (.10, y / 2 + .2, .10), .015, **OWN)
        g.box('concrete', (x, .02, 1.9), (.24, .30, .24), .03, **OWN)
        for q in (-1, 1):
            a, b = A(x, y - .75, 1.9), A(x + q * .75, y, 1.9)
            g.box('timber', (0, 0, 0), (.52, .04, .05), .008, fr=Fr((a + b) / 2, unit(b - a), (0, 0, 1)), **OWN)
    for z in (1.9, -2.3):
        g.box('timber', (0, y + .08, z), (3.5, .10, .07), .012, grain=0, **OWN)
    for x in np.arange(-3.3, 3.4, .82):
        g.box('timber', (x, y + .24, -.15), (.035, .07, 2.75), .008, grain=2, **OWN)
    g.box('rustsheet', (0, y + .33, -.15), (3.65, .015, 2.95), .005, grain=2, u1=(1, 0), col=(1.5, 1.35, 1.25))
    g.box('plank', (0, y + .30, 2.82), (3.68, .19, .02), .008, grain=0, **tint(.30, .03, .02))
    sheet(g, (2048, 0, 2048, 256), (0, y + .30, 2.843), 3.0, .375, rough=.7)
    g.lathe('glow', [(-.12, 0), (-.11, .04), (-.02, .05)], (0, y + .1, .2), 'y', 12, u1=(.7, 1))
    return g


@model('OldPump0', 'OldPump1')
def _(i):
    g = Geo()
    c = ((.30, .03, .02), (.50, .40, .22))[i]
    g.box('concrete', (0, -.05, 0), (.8, .22, .5), .05, grain=0, **OWN)
    g.box('plain', (0, .82, 0), (.28, .66, .22), .06, col=c, u1=(.5, .2)), g.box('plain', (0, .22, 0), (.31, .07, .25), .02, **DARK)
    g.lathe('plain', [(-.24, 0), (-.24, .30), (-.20, .32), (.20, .32), (.24, .30), (.24, 0)], (0, 1.55, 0), 'z', 36, col=c, u1=(.5, .2))
    for q in (-1, 1):
        f = Fr((0, 0, 0), (q, 0, 0))
        g.lathe('plain', [(.242, .25), (.25, .25), (.25, 0)], (0, 1.55, 0), 'z', 30, fr=f, col=(.58, .56, .48), u1=(.3, 0))
        sheet(g, (2240, 3904, 192, 192), (0, 1.53, .253), .32, .32, fr=f)
    g.lathe('glow', [(0, .10), (.06, .17), (.18, .20), (.30, .16), (.36, .05), (.365, 0)], (0, 1.85, 0), 'y', 26, 60, u1=(.25, 1))
    g.tube('plain', [(.30, 1.30, 0), (.42, 1.20, .05), (.44, .55, .12), (.38, .30, .14), (.33, .55, .12), (.31, 1.0, .05)], .018, 8, bend=.2, **DARK)
    g.box('plain', (.33, 1.05, .05), (.03, .12, .03), .01, **STEEL)
    return g


@model('Motel')
def _():
    g = Geo()
    W, D, H = 24.0, 5.8, 2.9
    z0 = -.7
    F = [Fr((-W / 2, 0, z0 + D / 2), (1, 0, 0)), Fr((W / 2, 0, z0 + D / 2), (0, 0, -1)), Fr((W / 2, 0, z0 - D / 2), (-1, 0, 0)), Fr((-W / 2, 0, z0 - D / 2), (0, 0, 1))]
    hs = []
    for k in range(6):
        x = 2 + 4 * k
        hs += [hole(x - .95, .10, .95, 2.1, 'door', pane=False, trim=.09, trimcol=dict(col=(.45, .42, .34), u1=(.6, 0)), leaf=dict(mat='plain', col=((.05, .23, .24), (.42, .12, .05))[k % 2], u1=(.5, 0))), hole(x + .65, .95, 1.5, 1.15, nx=2, ny=1, trim=.07, trimcol=dict(col=(.45, .42, .34), u1=(.6, 0)))]
    wall(g, F[0], W, H, 'plaster', hs, u1=(.15, 0), col=(.60, .46, .33))
    for k in (1, 3):
        wall(g, F[k], D, H, 'plaster', [hole(D / 2, 1.3, .9, .7)], .0, u1=(.15, 0), col=(.60, .46, .33))
    wall(g, F[2], W, H, 'plaster', [hole(2 + 4 * k, 1.7, .6, .45, nx=1, ny=1) for k in range(6)], u1=(.15, 0), col=(.60, .46, .33))
    for fr, L in zip(F, (W, D, W, D)):
        g.box('plaster', (L / 2, .30, .006), (L / 2 + .01, .31, .016), .005, grain=0, fr=fr, **tint(.10, .25, .26, keep=.1))
    # low roof that reaches out over the walk
    g.box('plain', (0, H + .16, .15), (W / 2 + .5, .16, D / 2 + 1.15), .02, col=(.10, .25, .26), u1=(.6, 0))
    g.box('concrete', (0, H + .33, .15), (W / 2 + .45, .02, D / 2 + 1.10), .006, grain=0, **tint(.35, .31, .26, keep=.3))
    g.box('plain', (0, H - .01, 2.6), (W / 2 + .4, .012, .9), .004, col=(.50, .48, .42), u1=(.7, 0))
    for x in np.linspace(-W / 2 + .1, W / 2 - .1, 7):
        g.box('plain', (x, H / 2, 3.05), (.05, H / 2, .05), .01, col=(.50, .48, .42), u1=(.6, 0))
    g.box('concrete', (0, -.12, 2.72), (W / 2 + .3, .22, .55), .03, grain=0, **OWN)
    for k in range(6):
        x = -W / 2 + 2 + 4 * k
        g.lathe('glow', [(-.07, 0), (-.06, .07), (0, .08)], (x - .1, H - .02, 2.5), 'y', 14, u1=(.5 if k != 2 else 0, 1))
        g.box('plain', (x + .65, .62, 2.35), (.40, .22, .12), .03, **GALV)       # air conditioner
        for q in (0, 1):
            cx = x + 1.55 + q * 0
        g.box('plain', (x + 1.75, .42, 2.62), (.24, .02, .22), .01, col=(.50, .48, .42), u1=(.5, 0)), g.box('plain', (x + 1.75, .70, 2.42), (.24, .28, .02), .01, col=(.50, .48, .42), u1=(.5, 0))
        for a in (-.2, .2):
            g.tube('plain', [(x + 1.75 + a, .10, 2.82), (x + 1.75 + a, .42, 2.80)], .012, 6, **STEEL), g.tube('plain', [(x + 1.75 + a, .10, 2.42), (x + 1.75 + a, .42, 2.44)], .012, 6, **STEEL)
    for x in (-7, 2, 8):
        g.box('plain', (x, H + .75, -1.2), (.5, .4, .45), .03, **GALV)
    return g


@model('MotelSign')
def _():
    g = Geo()
    for x in (-1.05, 1.05):
        g.box('plain', (x, 3.4, 0), (.11, 4.0, .11), .015, col=(.50, .44, .30), u1=(.6, .2))
        g.box('concrete', (x, .0, 0), (.35, .30, .35), .04, **OWN)
    g.box('plain', (0, 5.55, 0), (1.65, 1.65, .16), .05, col=(.03, .10, .11), u1=(.5, .1))
    for q in (-1, 1):
        f = Fr((0, 0, 0), (q, 0, 0))
        sheet(g, (1024, 512, 1024, 1024), (0, 5.55, .163), 3.2, 3.2, fr=f, glow=1)
        for k in range(9):      # a big arrow with bulbs that points at the door
            a = k / 8 * math.pi
            g.lathe('glow', [(0, .035), (.03, .035), (.05, .015), (.052, 0)], (-1.55 + 3.1 * k / 8, 7.28 + .22 * math.sin(a), .10), 'z', 10, fr=f, u1=(1, 1))
    X = np.linspace(-1.7, 1.7, 20)
    g.tube('plain', np.stack([X, 7.28 + .22 * np.sin((X + 1.7) / 3.4 * math.pi), 0 * X], -1), .09, 10, col=(.42, .12, .05), u1=(.5, .2))
    return g


@model('Trailer')
def _():
    g = Geo()
    W, D, H = 12.2, 3.1, 2.55
    base = Fr((0, .62, 0))
    al = dict(col=(.42, .42, .41), u1=(.4, .8))
    F = [Fr(f.o + A(0, .62, 0), f.ex, f.ey, f.ez) for f in sides(W, D)]
    wall(g, F[0], W, H, 'corrugated', [hole(1.5, .95, 1.5, .95, nx=2, ny=1, frame=al), hole(4.3, .05, .9, 2.0, 'door', frame=al, leaf=dict(mat='plain', col=(.50, .48, .42), u1=(.5, .1))), hole(6.9, .95, 1.5, .95, nx=2, ny=1, frame=al), hole(10.4, .95, 1.5, .95, nx=2, ny=1, frame=al)], base=0, inset=.06, u1=(.1, 1))
    wall(g, F[2], W, H, 'corrugated', [hole(2, .95, 1.2, .8, nx=2, ny=1, frame=al), hole(7, .95, 1.2, .8, nx=2, ny=1, frame=al)], base=0, inset=.06, u1=(.1, 1))
    for k in (1, 3):
        wall(g, F[k], D, H, 'corrugated', [hole(D / 2, .95, 1.5, .9, nx=3, ny=1, frame=al)], base=0, inset=.06, u1=(.1, 1))
    for q in (-1, 1):
        g.box('plain', (0, 1.28, q * (D / 2 + .006)), (W / 2, .10, .012), .004, col=(.05, .20, .21), u1=(.5, .1))
    a = np.linspace(0, math.pi, 9)
    X = np.array([-W / 2 - .06, W / 2 + .06])
    prof = np.stack([np.cos(a) * (D / 2 + .08), .62 + H + np.sin(a) * .20], -1)
    g.grid('corrugated', np.stack([np.stack([0 * a + x, prof[:, 1], prof[:, 0]], -1) for x in X]), out=(0, 1, 0), u1=(.5, 0), col=(.5, .5, .5))
    for q in (-1, 1):
        g.poly('plain', np.stack([0 * a + q * (W / 2 + .055), prof[:, 1], prof[:, 0]], -1), (q, 0, 0), **GALV)
    g.box('plain', (0, .55, 0), (W / 2, .10, D / 2 - .1), .01, **DARK)
    for x in np.arange(-W / 2 + .5, W / 2, 1.86):
        for z in (-1.1, 1.1):
            g.box('concrete', (x, .1, z), (.20, .40, .20), .02, **OWN)
    for x in np.arange(-W / 2 + .1, W / 2, .205):
        g.box('greyplank', (x, .26, D / 2 - .03), (.096, .32, .012), .003, grain=1, **tint(.33, .29, .22, keep=.3))
    g.box('greyplank', (-1.8, .58, D / 2 + .75), (1.15, .035, .75), .01, grain=2, **OAK)
    for x in (-2.85, -.75):
        for z in (.1, 1.45):
            g.box('timber', (x, .72, D / 2 + z), (.045, .95, .045), .008, **OWN)
    g.box('timber', (-1.8, 1.62, D / 2 + 1.45), (1.1, .04, .04), .008, **OWN), g.box('timber', (-2.85, 1.62, D / 2 + .78), (.04, .04, .7), .008, grain=2, **OWN)
    steps(g, -1.8, D / 2 + 1.5, 1.1, 2, .22, .28, 'greyplank', **OAK)
    f = Fr((-1.8, 2.95, D / 2), (1, 0, 0), unit(A(0, -.14, 1)))
    g.box('corrugated', (0, .8, 0), (1.5, .85, .015), .004, grain=1, fr=f, u1=(.6, 0), col=(.55, .55, .55))
    for x in (-3.1, -.5):
        g.tube('plain', [(x, 0, D / 2 + 1.5), (x, 2.78, D / 2 + 1.5)], .025, 8, **GALV)
    g.tube('plain', [(4.5, 3.2, -.5), (4.5, 4.9, -.5)], .018, 8, **STEEL)
    for k in range(6):
        g.tube('plain', [(4.5 - .5 + .06 * k, 4.3 + .1 * k, -.5), (4.5 + .5 - .06 * k, 4.3 + .1 * k, -.5)], .007, 6, **STEEL)
    lamp(g, -1.2, 2.75, D / 2)
    return g


@model('WaterTower')
def _():
    g = Geo()
    H, R = 7.3, 2.1
    for sx in (-1, 1):
        for sz in (-1, 1):
            g.box('timber', (0, H / 2 - .1, 0), (.13, H / 2 + .35, .13), .015, fr=Fr((sx * 1.65, 0, sz * 1.65), (1, 0, 0), unit(A(-sx * .012, 1, -sz * .012))), **OWN)
            g.box('concrete', (sx * 1.66, .02, sz * 1.66), (.32, .30, .32), .04, **OWN)
    for y in (.5, 2.7, 4.9, 7.0):
        for q in (-1, 1):
            g.box('timber', (0, y, q * 1.60), (1.7, .07, .05), .01, grain=0, **OWN), g.box('timber', (q * 1.60, y, 0), (.05, .07, 1.7), .01, grain=2, **OWN)
    for y0, y1 in ((.55, 2.65), (2.75, 4.85), (4.95, 6.95)):
        for q in (-1, 1):
            for a, b in ((A(-1.6, y0, q * 1.66), A(1.6, y1, q * 1.66)), (A(1.6, y0, q * 1.66), A(-1.6, y1, q * 1.66)), (A(q * 1.66, y0, -1.6), A(q * 1.66, y1, 1.6)), (A(q * 1.66, y0, 1.6), A(q * 1.66, y1, -1.6))):
                g.tube('plain', [a, b], .012, 6, **STEEL)
    for x in np.arange(-2.3, 2.31, .30):
        g.box('timber', (x, H + .12, 0), (.14, .04, math.sqrt(max(2.55 ** 2 - x * x, .2))), .008, grain=2, **OWN)
    n = 44                  # staves and hoops
    for k in range(n):
        a = k / n * 2 * math.pi
        g.box('greyplank', (0, H + 1.75, R), (math.pi * R / n - .004, 1.60, .03), .010, fr=Fr((0, 0, 0), (math.cos(a), 0, math.sin(a))), **tint(.36, .27, .18, keep=.45))
    for y in (.35, .7, 1.1, 1.6, 2.2, 2.85):
        g.lathe('plain', [(-.022, R + .025), (-.022, R + .042), (.022, R + .042), (.022, R + .025)], (0, H + .15 + y, 0), 'y', 48, col=(.16, .08, .05), u1=(.8, .6))
    g.lathe('rustsheet', [(H + 3.28, R + .28), (H + 3.31, R + .30), (H + 4.35, .12), (H + 4.5, .04), (H + 4.52, 0)], (0, 0, 0), 'y', 20, 20, u1=(1, 0), col=(1.4, 1.3, 1.2))
    g.tube('plain', [(0, H + .1, 0), (0, 0, 0)], .07, 12, **GALV)
    for x in (-.2, .2):
        g.tube('plain', [(1.95, .3, x), (1.95, H + .2, x), (R + .22, H + .5, x), (R + .22, H + 3.3, x)], .02, 8, **STEEL)
    for y in np.arange(.5, H + 3.2, .32):
        xx = 1.95 if y < H + .2 else R + .22
        g.tube('plain', [(xx, y, -.2), (xx, y, .2)], .012, 6, **STEEL)
    return g


@model('WindPump')
def _():
    g = Geo()
    H = 9.0
    at = lambda sx, sz, y: A(sx * (1.1 - .95 * y / H), y, sz * (1.1 - .95 * y / H))
    for sx in (-1, 1):
        for sz in (-1, 1):
            g.tube('plain', [at(sx, sz, -.4), at(sx, sz, H)], .035, 8, **GALV)
    lv = [0.1, 1.9, 3.6, 5.1, 6.4, 7.6, 8.5]
    for i, y in enumerate(lv):
        for (a, b) in (((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))):
            g.tube('plain', [at(*a, y), at(*b, y)], .018, 6, **GALV)
            if i + 1 < len(lv):
                g.tube('plain', [at(*a, y), at(*b, lv[i + 1])], .010, 6, **GALV), g.tube('plain', [at(*b, y), at(*a, lv[i + 1])], .010, 6, **GALV)
    g.box('greyplank', (0, 7.9, 0), (.55, .03, .55), .008, **OAK)
    g.tube('plain', [(0, 0, 0), (0, H, 0)], .018, 8, **STEEL)
    c = A(0, H + .35, 0)
    g.box('plain', c, (.13, .17, .25), .04, **GALV)
    g.tube('plain', [c + A(0, 0, -.2), c + A(0, 0, .62)], .03, 10, **STEEL)
    hub = c + A(0, 0, .60)
    for k in range(18):     # blades, twisted and cupped
        a = k / 18 * 2 * math.pi
        u, v = np.linspace(.42, 1.35, 6), np.linspace(-1, 1, 5)
        U, V = np.meshgrid(u, v)
        w = .055 + .10 * (U - .42)
        x, y, z = U, V * w * .86, V * w * .62 + .03 * V ** 2
        q = np.stack([x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), z], -1) + hub
        g.grid('plain', q, out=(0, 0, 1), **GALV), g.grid('plain', q - A(0, 0, .003), out=(0, 0, -1), **GALV)
        g.tube('plain', [hub, hub + A(math.cos(a), math.sin(a), 0) * 1.25], .008, 5, **STEEL)
    for r in (.55, 1.12):
        a = np.linspace(0, 2 * math.pi, 41)
        g.tube('plain', np.stack([np.cos(a) * r, np.sin(a) * r, 0 * a - .02], -1) + hub, .010, 5, **STEEL)
    g.tube('plain', [c, c + A(0, 0, -1.9)], .02, 8, **STEEL)
    tail = A((0, -.12, -1.1), (0, .12, -1.1), (0, .42, -2.3), (0, -.42, -2.3)).reshape(4, 3) + c
    for q in (-1, 1):
        g.poly('plain', tail + A(q * .003, 0, 0), (q, 0, 0), col=(.42, .07, .04), u1=(.5, .5))
    return g


@model('RanchGate')
def _():
    g = Geo()
    for q in (-1, 1):
        x = np.linspace(-.6, 4.7, 7)
        g.tube('timber', np.stack([q * 3.5 + .02 * np.sin(x * 2 + q), x, 0 * x], -1), .17, 16, **OWN)
        g.box('stone', (q * 3.5, .15, 0), (.34, .50, .34), .06, **OWN)
    y = np.linspace(-4.2, 4.2, 9)
    g.tube('timber', np.stack([y, 4.55 + .03 * np.sin(y), 0 * y], -1), .15, 16, **OWN)
    g.box('plank', (0, 3.85, 0), (1.55, .34, .035), .012, grain=0, **OWN)
    for x in (-1.3, 1.3):
        g.tube('plain', [(x, 4.45, 0), (x, 4.15, 0)], .012, 6, **DARK)
    # a skull of a cow in the middle: two horns and a long face
    for q in (-1, 1):
        g.tube('plain', [(q * .08, 3.98, .07), (q * .32, 4.02, .09), (q * .46, 4.20, .10)], [.045, .035, .008], 10, col=(.50, .45, .36), u1=(.7, 0))
        g.lathe('plain', [(-.02, 0), (-.02, .035), (.0, .035)], (q * .065, 3.86, .085), 'z', 12, **DARK)
    g.lathe('plain', [(-.30, .0), (-.28, .055), (-.12, .075), (.06, .12), (.16, .10), (.20, 0)], (0, 3.82, .05), 'y', 18, 60, col=(.50, .45, .36), u1=(.7, 0))
    for q in (-1, 1):       # wagon wheels leaning on the posts
        f = turned((q * 4.35, .62, .12), 0, -12, 0)
        a = np.linspace(0, 2 * math.pi, 33)
        g.tube('timber', np.stack([np.cos(a) * .58, np.sin(a) * .58, 0 * a], -1), .04, 8, fr=f, **OWN)
        for k in range(10):
            b = k / 10 * 2 * math.pi
            g.tube('timber', [(math.cos(b) * .08, math.sin(b) * .08, 0), (math.cos(b) * .56, math.sin(b) * .56, 0)], .02, 7, fr=f, **OWN)
        g.lathe('timber', [(-.10, 0), (-.10, .08), (.10, .08), (.10, 0)], (0, 0, 0), 'z', 14, fr=f, **OWN)
    return g


@model('Adobe')
def _():
    g = Geo()
    W, D, H = 10.0, 7.6, 3.2
    wd = dict(col=(.05, .17, .22), u1=(.75, 0))
    F = sides(W, D)
    dr = dict(mat='plain', col=(.05, .17, .22), u1=(.75, 0))
    wall(g, F[0], W, 3.75, 'plaster', [hole(2.0, 1.1, 1.0, 1.0, frame=wd, inset=.28, nx=2), hole(4.6, .08, 1.0, 2.1, 'door', inset=.28, leaf=dr), hole(7.6, 1.1, 1.3, 1.0, frame=wd, inset=.28, nx=3)], **ADOBE)
    for k in (1, 2, 3):
        L = W if k == 2 else D
        wall(g, F[k], L, 3.45, 'plaster', [hole(L * .35, 1.2, .8, .8, frame=wd, inset=.28), hole(L * .72, 1.2, .8, .8, frame=wd, inset=.28)], **ADOBE)
    for (x, z, hx, hz, y) in ((0, D / 2 - .17, W / 2, .2, 3.75), (W / 2 - .17, 0, .2, D / 2, 3.45), (-W / 2 + .17, 0, .2, D / 2, 3.45), (0, -D / 2 + .17, W / 2, .2, 3.45)):      # soft tops of the walls
        L = np.linspace(-1, 1, 24)
        a = np.linspace(-.3, math.pi + .3, 10)
        ln, wd_ = (hx, hz) if hx > hz else (hz, hx)
        A_, B_ = np.meshgrid(a, L)
        u = np.cos(A_) * (wd_ + .03)
        v = y - .06 + np.sin(A_) * .17 + .02 * np.sin(B_ * 9 + x)
        pts = np.stack([x + B_ * ln, v, z + u], -1) if hx > hz else np.stack([x + u, v, z + B_ * ln], -1)
        g.grid('plaster', pts, out=lambda p, x=x, y=y, z=z, k=hx > hz: p - np.stack([p[:, 0] if k else 0 * p[:, 0] + x, 0 * p[:, 1] + y - .3, 0 * p[:, 2] + z if k else p[:, 2]], -1), **ADOBE)
    g.box('concrete', (0, 3.05, 0), (W / 2 - .2, .05, D / 2 - .2), .01, grain=0, **tint(.30, .22, .15, keep=.3))
    for x in np.arange(-W / 2 + .6, W / 2, 1.1):
        g.tube('timber', [(x, 2.85, D / 2 - .3), (x + .03, 2.85, D / 2 + .5)], .085, 12, **OWN)
    for x in (-4.4, -1.5, 1.5, 4.4):        # a shade of poles along the front
        g.tube('timber', [(x, -.4, D / 2 + 1.9), (x + .03, 2.45, D / 2 + 1.9)], .08, 12, **OWN)
    g.tube('timber', [(-4.8, 2.52, D / 2 + 1.9), (4.8, 2.52, D / 2 + 1.9)], .09, 12, **OWN)
    for x in np.arange(-4.6, 4.7, .24):
        g.tube('timber', [(x, 2.66, D / 2 - .05), (x + rng.uniform(-.04, .04), 2.62, D / 2 + 2.15 + rng.uniform(-.1, .1))], .033, 7, **OWN)
    for x, h in ((-3.2, .55), (-2.5, .38), (3.6, .5)):
        g.lathe('plain', [(0, h * .30), (h * .3, h * .52), (h * .7, h * .50), (h * .95, h * .28), (h, h * .33), (h, h * .28)], (x, 0, D / 2 + .7), 'y', 24, 60, col=(.32, .13, .06), u1=(.85, 0))
    g.box('plaster', (-4.0, 4.0, -1.4), (.35, .75, .35), .12, **ADOBE)
    lamp(g, .45, 2.35, D / 2)
    return g


@model(*[f'Billboard{i}' for i in range(4)])
def _(i):
    g = Geo()
    for x in (-2.9, 0, 2.9):
        g.box('timber', (x, 2.3, -.10), (.10, 2.9, .10), .012, **OWN)
        a, b = A(x, 2.9, -.2), A(x, -.1, -1.5)
        g.box('timber', (0, 0, 0), (np.linalg.norm(a - b) / 2, .05, .05), .008, fr=Fr((a + b) / 2, unit(b - a), (1, 0, 0)), **OWN)
    for y in (2.3, 3.5, 4.7):
        g.box('timber', (0, y, -.01), (3.7, .06, .04), .008, grain=0, **OWN)
    for k in range(13):
        y = 1.93 + k * .262
        g.box('greyplank', (rng.uniform(-.015, .015), y, .045), (3.8, .1305, .014), .004, grain=0, **tint(.45, .40, .31, keep=.2))
    for k in range(13):     # printed on the boards, so every joint shows
        y = 1.93 + k * .262
        v = 1 - (y - 1.80) / (13 * .262)
        sheet(g, ((i % 2) * 1024 + 2048, 512 + 512 * (i // 2) + 512 * (v - .5 / 13) + 2, 1024, 512 / 13 - 1), (0, y, .0605), 7.55, .246, rough=.8)
    for x in (-3.84, 3.84):
        g.box('timber', (x, 3.50, .045), (.05, 1.78, .04), .008, **OWN)
    g.box('timber', (0, 5.28, .045), (3.88, .05, .04), .008, grain=0, **OWN), g.box('timber', (0, 1.74, .045), (3.88, .05, .04), .008, grain=0, **OWN)
    return g


# ---- mountains

@model('AlpHut')
def _():
    g, s = Geo(), Geo()
    W, D, H0, H, rise = 10.4, 8.4, 2.6, 5.0, 2.0
    F = sides(W, D)
    dk = dict(u1=(1, 0), col=(1.25, 1.0, .85))
    sh = dict(col=(.10, .19, .09), u1=(0, 0))
    lw = lambda x: hole(x, .9, .9, 1.0, nx=2, ny=2, inset=.25, sill='concrete')
    uw = lambda x, y=3.45: hole(x, y, .9, 1.05, nx=2, ny=2, shutters=sh, sill='plain', trim=.07)
    # the gable looks at the road, as in the mountains
    wall(g, F[0], W, H0, 'stone', [lw(1.7), hole(4.2, .10, 1.15, 2.1, 'door', inset=.28, frame=dict(col=(.12, .08, .05), u1=(.7, 0)), leaf=dict(mat='plank', u1=(1, 0))), lw(6.7), lw(8.7)], **OWN)
    for k in (1, 3):
        wall(g, F[k], D, H0, 'stone', [lw(2.4), lw(6)], **OWN)
    wall(g, F[2], W, H0, 'stone', [lw(3)], **OWN)
    U = [Fr(f.p(A(0, 0, .06)) - f.ex * .06, f.ex, f.ey, f.ez) for f in F]
    wall(g, U[0], W + .12, H, 'siding', [uw(2), hole(4.6, 2.85, .95, 2.0, 'door', trim=.08), uw(7.2), uw(9), uw(5.2, 5.25)], rise, base=H0, **dk)
    wall(g, U[2], W + .12, H, 'siding', [uw(3), uw(7)], rise, base=H0, **dk)
    for k in (1, 3):
        wall(g, U[k], D + .12, H, 'siding', [uw(2.4), uw(6)], base=H0, **dk)
    for fr, L in zip(F, (W, D, W, D)):
        g.box('timber', (L / 2, H0, .06), (L / 2 + .12, .10, .08), .015, grain=0, fr=fr, **OWN)
    R = Fr((0, 0, 0), (0, 0, -1))
    roof(g, D, W + .1, H, rise, 'slate', 1.05, 1.15, .16, R, gutter=False, snow=s, depth=.42, edge=dict(mat='timber', col=(1, .8, .65), u1=(1, 0)), col=(.70, .62, .55), sag=.02)
    sl = rise / (W / 2)
    for q in (-1, 1):       # beams with stones on the roof
        for d in (1.5, 3.3, 5.0):
            y = H + rise - sl * d + .24
            g.tube('timber', [(q * d, y + .03, -D / 2 - 1.0), (q * d, y + .03, D / 2 + 1.0)], .05, 8, **OWN)
            for z in np.arange(-D / 2 - .7, D / 2 + .9, 1.15):
                g.lathe('drystone', [(-.10, 0), (-.06, .15), (.02, .18), (.09, .12), (.11, 0)], (q * (d - .17), y + .08, z + rng.uniform(-.2, .2)), 'y', 9, 80, **OWN)
    # balcony
    zb = D / 2 + .06
    g.box('greyplank', (0, H0 + .18, zb + .60), (W / 2 + .05, .035, .62), .01, grain=2, **OAK)
    for x in np.linspace(-W / 2 + .2, W / 2 - .2, 6):
        g.box('timber', (x, H0 + .07, zb + .55), (.07, .08, .66), .012, grain=2, **OWN)
    g.box('timber', (0, H0 + 1.14, zb + 1.16), (W / 2 + .05, .04, .06), .012, grain=0, **OWN), g.box('timber', (0, H0 + .36, zb + 1.16), (W / 2 + .05, .035, .035), .01, grain=0, **OWN)
    for x in np.arange(-W / 2 + .08, W / 2, .165):
        g.box('greyplank', (x, H0 + .74, zb + 1.16), (.070, .37, .012), .006, **tint(.22, .12, .06, keep=.5))
    for x in (-3.4, -1.9, 1.6, 3.2):       # flower boxes
        g.box('greyplank', (x, H0 + 1.02, zb + 1.32), (.50, .09, .10), .008, grain=0, **OAK)
        for _ in range(60):
            a, h = rng.uniform(0, 6.28), rng.uniform(.02, .17)
            c = A(x + rng.uniform(-.48, .48), H0 + 1.08 + h, zb + 1.32 + rng.uniform(-.12, .14))
            f = turned(c, rng.uniform(0, 360), rng.uniform(-60, 60))
            r_ = .035
            g.poly('leaf', A((-r_, 0, 0), (0, -r_, 0), (r_, 0, 0), (0, r_, 0)).reshape(4, 3), (0, 0, 1), fr=f, col=(.42, .03, .03) if h > .10 else (.05, .10, .02), u1=(.6, 0))
            g.poly('leaf', A((-r_, 0, 0), (0, -r_, 0), (r_, 0, 0), (0, r_, 0)).reshape(4, 3) - A(0, 0, .002), (0, 0, -1), fr=f, col=(.30, .02, .02) if h > .10 else (.04, .08, .02), u1=(.6, 0))
    chimney(g, 2.4, -1.5, H + .5, H + rise + .6, .8, .6, 'stone', 1)
    g.box('timber', (3.4, .45, D / 2 + .40), (1.1, .035, .2), .01, grain=0, **OWN)
    lamp(g, -.35, 2.15, D / 2)
    return g, s


@model('HayBarn0', 'HayBarn1', 'HayBarn2')
def _(i):
    """0 dark logs on stone feet, 1 stone hut, 2 boards and rusty sheet."""
    g, s = Geo(), Geo()
    W, D, H, rise = 5.6, 4.8, 2.5, 1.5
    F = sides(W, D)
    if i == 0:
        y0 = .55
        for k, fr in enumerate(F):
            L = W if k % 2 == 0 else D
            y = y0 + .12 + (.1 if k % 2 else 0)
            while y < H + (rise if k % 2 else 0):
                a, b = -.22, L + .22
                if y > H:
                    e = (y - H) / rise * L / 2 + .05
                    a, b = e, L - e
                    if b - a < .4:
                        break
                parts = [(a, b)]
                if k == 0 and .6 < y < 2.0:
                    parts = [(a, W / 2 - .6), (W / 2 + .6, b)]
                for c, d in parts:
                    g.box('timber', ((c + d) / 2, y, -.08), ((d - c) / 2, .094, .09), .02, grain=0, fr=fr, u1=(1, 0), col=(.62, .48, .38))
                y += .20
        g.box('plank', (0, 1.35, D / 2 - .10), (.60, .78, .03), .008, **OWN)
        g.box('timber', (0, y0, 0), (W / 2, .10, D / 2), .02, grain=0, **OWN)
        for x in (-1, 1):
            for z in (-1, 1):
                g.lathe('concrete', [(-.4, .24), (.28, .16), (.30, .16), (.32, .36), (.42, .38), (.45, .30), (.45, 0)], (x * (W / 2 - .35), 0, z * (D / 2 - .35)), 'y', 18, **OWN)
        for _ in range(0):
            pass
    else:
        m, look = ('stone', OWN) if i == 1 else ('greyplank', tint(.35, .28, .20, keep=.6))
        bd = dict(mat='plank', look=OWN, edge=dict(mat='plank', col=(.8, .8, .8), u1=(1, 0)))
        wall(g, F[0], W, H, m, [hole(2.8, .0, 1.9, 2.05, 'barn', inset=.2 if i == 1 else .06, **({'lintel': 'timber'} if i == 1 else {}), **bd)], **look)
        for k in (1, 3):
            wall(g, F[k], D, H, m, [hole(D / 2, 1.5, .5, .5, 'dark')], rise, **look)
        wall(g, F[2], W, H, m, [], **look)
    mat, look = (('slate', dict(col=(.62, .52, .45))), ('tile', dict(col=(1, 1, 1))), ('rustsheet', dict(col=(1.4, 1.25, 1.15))))[i]
    roof(g, W, D, H, rise, mat, .55, .45, .12, gutter=False, snow=s, depth=.36, sag=.05, edge=dict(mat='timber', col=(.8, .7, .6), u1=(1, 0)), cap=dict(mat='plain', col=(.14, .09, .06), u1=(.85, 0)), **look)
    return g, s


@model('Refuge')
def _():
    """A shelter against avalanches: thick concrete and stone, a slanting roof the snow slides over, a steel door."""
    g, s = Geo(), Geo()
    W, D = 6.4, 4.6
    c = tint(.36, .35, .32, keep=.5)
    wall(g, Fr((-W / 2, 0, D / 2), (1, 0, 0)), W, 2.75, 'concrete', [hole(2.1, .12, 1.0, 2.0, 'door', inset=.45, pane=False, leaf=dict(mat='plain', col=(.42, .07, .03), u1=(.45, .2))), hole(4.6, 1.25, 1.2, .55, nx=2, ny=1, inset=.45, frame=DARK)], **c)
    for q in (-1, 1):
        x = q * W / 2
        P_ = A((x, -.9, D / 2), (x, 2.75, D / 2), (x, 3.1, .6), (x, 1.2, -D / 2), (x, -.9, -D / 2)).reshape(5, 3)
        g.poly('stone', P_, (q, 0, 0), P_[:, [2, 1]], **OWN)
        g.box('concrete', (x - q * .18, 1.30, D / 2 + .25), (.22, 2.2, .45), .05, **c)
    a = np.linspace(0, 1, 14)
    prof = np.stack([D / 2 + .55 - (D + .75) * a, 2.80 + .42 * np.sin(np.clip(a * 1.7, 0, 1) * math.pi / 2) - 2.1 * np.clip((a - .42) / .58, 0, 1) ** 1.5], -1)
    X = np.linspace(-W / 2 - .2, W / 2 + .2, 12)
    for o, d in ((.20, (0, 1, 0)), (0, (0, -1, 0))):
        g.grid('concrete', np.stack([np.stack([X, 0 * X + p[1] + o, 0 * X + p[0]], -1) for p in prof]), out=d, **c)
    g.box('concrete', (0, prof[0, 1] + .10, prof[0, 0]), (W / 2 + .2, .11, .03), .01, grain=0, **c)
    for q in (-1, 1):
        g.poly('concrete', np.vstack([np.stack([0 * a + q * (W / 2 + .2), prof[:, 1] + .20, prof[:, 0]], -1)[:7], np.stack([0 * a + q * (W / 2 + .2), prof[:, 1], prof[:, 0]], -1)[:7][::-1]]), (q, 0, 0), **c)
        for j in range(6, 13):
            p0, p1 = prof[j], prof[j + 1]
            g.poly('concrete', A((q * (W / 2 + .2), p0[1] + .2, p0[0]), (q * (W / 2 + .2), p1[1] + .2, p1[0]), (q * (W / 2 + .2), p1[1], p1[0]), (q * (W / 2 + .2), p0[1], p0[0])).reshape(4, 3), (q, 0, 0), **c)
    g.poly('stone', A((-W / 2, -.9, -D / 2), (W / 2, -.9, -D / 2), (W / 2, 1.2, -D / 2), (-W / 2, 1.2, -D / 2)).reshape(4, 3), (0, 0, -1), **OWN)
    e = np.clip(np.minimum(a, 1 - a) / .06, 0, 1) ** .5
    s.grid('snow', np.stack([np.stack([X * .99, 0 * X + p[1] + .17 + .33 * q * (.8 + .2 * np.sin(X * 2)) * np.clip((W / 2 + .2 - np.abs(X)) / .25, 0, 1) ** .5, 0 * X + p[0]], -1) for p, q in zip(prof, e)]), out=(0, 1, 0), u1=(1, 0))
    g.tube('plain', [(1.9, 2.9, .4), (1.9, 4.2, .4)], .09, 14, **GALV), g.lathe('plain', [(0, .18), (.1, .06), (.11, 0)], (1.9, 4.25, .4), 'y', 16, **GALV)
    g.tube('plain', [(-2.7, 2.8, 1.6), (-2.7, 6.0, 1.6)], .03, 8, col=(.42, .10, .03), u1=(.5, .2))
    lamp(g, -.35, 2.2, D / 2)
    return g, s


@model('LiftStation')
def _():
    g, s = Geo(), Geo()
    W, D, H, rise = 8.0, 6.8, 3.3, 1.35
    z0 = -.6
    off = Fr((0, 0, z0))
    F = [Fr(f.o + A(0, 0, z0), f.ex, f.ey, f.ez) for f in sides(W, D)]
    al = dict(col=(.22, .23, .24), u1=(.4, .7))
    wall(g, F[0], W, 1.15, 'concrete', [hole(5.9, .08, 1.1, 1.07, 'dark')], **OWN)
    wall(g, F[0], W, H, 'siding', [hole(2.3, 1.35, 3.0, 1.3, 'shop', nx=3, ny=1, frame=al), hole(5.9, 1.15, 1.1, 1.1, 'glassdoor', nx=1, ny=1, frame=al)], rise, base=1.15, u1=(.5, 0), col=(.50, .30, .17))
    for k in (1, 3):
        wall(g, F[k], D, 1.15, 'concrete', [], **OWN), wall(g, F[k], D, H, 'siding', [hole(2, 1.5, 1.1, 1.0, frame=al), hole(4.6, 1.5, 1.1, 1.0, frame=al)], base=1.15, u1=(.5, 0), col=(.50, .30, .17))
    wall(g, F[2], W, 1.15, 'concrete', [hole(4, .0, 4.4, 1.15, 'dark')], **OWN), wall(g, F[2], W, H, 'siding', [hole(4, 1.15, 4.4, 1.9, 'dark')], rise, base=1.15, u1=(.5, 0), col=(.50, .30, .17))
    roof(g, D, W, H, rise, 'corrugated', .7, .9, .12, Fr((0, 0, z0), (0, 0, -1)), gutter=False, snow=s, depth=.36, col=(.22, .035, .03), u1=(.1, 0), edge=dict(mat='timber', col=(1, .8, .65), u1=(1, 0)))
    g.box('plain', (-1.7, 3.02, D / 2 + z0 + .07), (2.3, .26, .04), .012, **STEEL)
    sheet(g, (2048, 256, 2048, 256), (-1.7, 3.02, D / 2 + z0 + .113), 4.5, .50)
    steps(g, 1.9, D / 2 + z0, 1.5, 1, .12, .5)
    # the big wheel at the back, on its column
    g.box('concrete', (0, 1.6, -D / 2 + z0 - 2.6), (.40, 2.6, .40), .04, **OWN)
    f = Fr((0, 4.45, -D / 2 + z0 - 2.6), (1, 0, 0), (0, 0, 1))
    g.box('plain', (0, 4.25, -D / 2 + z0 - 2.6), (.3, .16, 1.2), .03, col=(.05, .13, .30), u1=(.45, .3))
    g.lathe('plain', [(-.07, 1.50), (-.07, 1.62), (-.02, 1.56), (.02, 1.56), (.07, 1.62), (.07, 1.50), (-.07, 1.50)], (0, 4.5, -D / 2 + z0 - 2.6), 'y', 48, col=(.45, .34, .03), u1=(.45, .3))
    for k in range(6):
        a = k / 6 * 2 * math.pi
        g.box('plain', (.78, 0, 0), (.76, .04, .05), .01, fr=Fr((0, 4.5, -D / 2 + z0 - 2.6), (math.cos(a), 0, math.sin(a))), col=(.45, .34, .03), u1=(.45, .3))
    lamp(g, 2.75, 2.45, D / 2 + z0)
    return g, s


@model('LiftPylon')
def _():
    g, s = Geo(), Geo()
    g.lathe('concrete', [(-1.5, .75), (.20, .70), (.24, .66), (.24, 0)], (0, 0, 0), 'y', 24, **OWN)
    g.lathe('plain', [(.2, .36), (.24, .36), (.25, .30), (9.0, .20), (9.0, 0)], (0, 0, 0), 'y', 24, **GALV)
    g.box('plain', (0, 9.1, 0), (1.95, .13, .11), .02, **GALV)
    for q in (-1, 1):
        g.box('plain', (q * 1.6, 9.12, 0), (.05, .07, .95), .015, col=(.05, .13, .30), u1=(.45, .3))
        for z in (-.8, -.45, -.1, .25, .6, .88):
            g.lathe('plain', [(-.035, 0), (-.035, .16), (-.015, .13), (.015, .13), (.035, .16), (.035, 0)], (q * 1.6, 9.02, z * .95), 'x', 20, **DARK)
    for y in np.arange(.6, 9, .32):
        g.tube('plain', [(-.17, y, .30 - .01 * y), (.17, y, .30 - .01 * y)], .012, 6, **STEEL)
    return g, s


@model('LiftCable')
def _():
    """One metre, drawn out to the span: two ropes that hang a little."""
    g = Geo()
    x = np.linspace(0, 1, 17)
    for z in (-1.6, 1.6):
        g.tube('plain', np.stack([x, -.75 * 4 * x * (1 - x), 0 * x + z], -1), .020, 6, caps=False, **DARK)
    return g


@model('LiftChair')
def _():
    g = Geo()
    g.tube('plain', [(0, .05, 0), (0, -.35, 0), (.32, -.60, -.30), (.32, -1.9, -.30), (0, -1.9, -.30)], .025, 10, bend=.15, **GALV)
    for x in (-.42, .42):
        g.tube('plain', [(x, -1.35, -.32), (x, -2.05, -.28), (x, -2.05, .25), (x, -1.80, .30), (x, -1.72, -.25)], .018, 8, bend=.08, **GALV)
    g.tube('plain', [(-.42, -1.9, -.30), (.42, -1.9, -.30)], .02, 8, **GALV)
    for k in range(5):
        g.box('greyplank', (0, -2.03, -.20 + k * .105), (.42, .012, .046), .004, grain=0, **OAK)
    for k in range(4):
        g.box('greyplank', (0, -1.88 + k * .13, -.315), (.42, .050, .012), .004, grain=0, **OAK)
    return g


@model('SnowPole')
def _():
    g = Geo()
    for k in range(7):
        g.tube('plain', [(0, -.3 if k == 0 else k * .32, 0), (0, (k + 1) * .32, 0)], .021, 8, caps=k == 6, col=(.50, .07, .02) if k % 2 == 0 else (.03, .03, .03), u1=(.6, 0))
    g.lathe('plain', [(1.95, .0225), (2.05, .0225)], (0, 0, 0), 'y', 10, col=(.65, .65, .62), u1=(.3, 0))
    return g


# ---- all over the place

@model('Pole0', 'Pole1')
def _(i):
    g = Geo()
    y = np.linspace(-.8, 8.35, 8)
    g.tube('timber', np.stack([.02 * np.sin(y * .6 + i), y, 0 * y], -1), np.linspace(.15, .105, 8), 14, u1=(.7, 0), col=(.55, .42, .30))
    for h, w in ((7.7, .85),) if i == 0 else ((7.7, .85), (7.0, .6)):
        g.box('timber', (0, h, .13), (w, .055, .045), .01, grain=0, **OWN)
        for q in (-1, 1):
            g.tube('plain', [(q * w * .75, h - .03, .13), (0, h - .45, .12)], .012, 6, **STEEL)
        for x in (-.72, -.30, .72) if h > 7.5 else (-.5, .5):
            g.lathe('plain', [(0, .012), (.05, .012), (.055, .045), (.09, .055), (.11, .035), (.13, .045), (.16, .03), (.17, 0)], (x, h + .05, .13), 'y', 14, col=(.10, .17, .15) if i == 0 else (.45, .43, .40), u1=(.15, 0))
    if i == 1:              # transformer
        g.lathe('plain', [(-.45, 0), (-.45, .22), (-.42, .24), (.36, .24), (.40, .22), (.42, 0)], (0, 5.9, .42), 'y', 24, **GALV)
        for q in (-.1, .1):
            g.lathe('plain', [(0, .03), (.05, .05), (.1, .03), (.15, .05), (.22, .02), (.22, 0)], (q, 6.3, .42), 'y', 12, col=(.16, .07, .04), u1=(.3, 0))
        g.box('plain', (0, 5.95, .2), (.05, .25, .1), .01, **STEEL)
    for h in np.arange(2.8, 6.8, .45):
        g.tube('plain', [(-.20 if int(h / .45) % 2 else 0, h, 0), (.20 if not int(h / .45) % 2 else 0, h, 0)], .010, 6, **STEEL)
    g.box('plain', (0, 1.9, .14), (.07, .10, .004), .002, col=(.50, .40, .05), u1=(.5, .2))
    return g


@model('Wire')
def _():
    g = Geo()
    x = np.linspace(0, 1, 17)
    for z in (-.72, -.30, .72):
        g.tube('plain', np.stack([x, .20 - .95 * 4 * x * (1 - x), 0 * x + z], -1), .011, 5, caps=False, **DARK)
    return g


@model('Mailbox0', 'Mailbox1', 'Mailbox2')
def _(i):
    g, s = Geo(), Geo()
    g.box('timber', (0, .35, 0), (.045, .75, .045), .008, u1=(1, 0), col=(.9, .9, .9))
    g.box('timber', (0, 1.08, .03), (.10, .02, .24), .006, grain=2, **OWN)
    c = ((.45, .46, .46), (.30, .04, .03), (.05, .12, .24))[i]
    a = np.linspace(0, math.pi, 12)
    prof = np.vstack([[(.085, 1.10)], np.stack([np.cos(a) * .085, 1.21 + np.sin(a) * .085], -1), [(-.085, 1.10), (.085, 1.10)]])
    g.grid('plain', np.stack([np.stack([prof[:, 0], prof[:, 1], 0 * prof[:, 0] + z], -1) for z in (-.20, .27)]), out=lambda p: p - A(0, 1.2, 0), col=c, u1=(.4, .7 if i == 0 else .1))
    for z, d in ((.27, 1), (-.20, -1)):
        g.poly('plain', np.stack([prof[:-1, 0], prof[:-1, 1], 0 * prof[:-1, 0] + z], -1), (0, 0, d), col=tuple(q * .85 for q in c), u1=(.4, .5 if i == 0 else .1))
    g.box('plain', (.095, 1.27, .0), (.004, .09, .012), .002, col=(.5, .05, .02), u1=(.5, 0)), g.box('plain', (.095, 1.34, .04), (.004, .025, .05), .002, col=(.5, .05, .02), u1=(.5, 0))
    s.box('snow', (0, 1.33, .03), (.08, .05, .23), .045, u1=(1, 0))
    return g, s


def arrow(g, cell, y, side, tilt, z=.045):
    """A board with a point, on the post at height y, to the right (1) or left."""
    w, h = 1.25, .195
    f = turned((0, y, 0), tilt)
    x0, x1 = (-.16, w - .16) if side > 0 else (-(w - .16), .16)
    tip = .12
    pts = [(x0, -h / 2), (x1 - tip, -h / 2), (x1, 0), (x1 - tip, h / 2), (x0, h / 2)] if side > 0 else [(x0 + tip, -h / 2), (x1, -h / 2), (x1, h / 2), (x0 + tip, h / 2), (x0, 0)]
    q = np.array(pts)
    cx, cy, cw, ch = cell
    uv = np.stack([(cx + (q[:, 0] - x0) / (x1 - x0) * cw) / 4096, (cy + (.5 - q[:, 1] / h) * ch) / 4096], -1)
    for d in (1, -1):
        u = uv.copy()
        if d < 0:
            u[:, 0] = (cx + (x1 - q[:, 0]) / (x1 - x0) * cw) / 4096
        g.poly('print', np.column_stack([q, np.full(5, z + d * .012)]), (0, 0, d), u, f, u1=(.5, 0))
    for (a, b) in zip(q, np.roll(q, -1, 0)):
        n = unit(A(b[1] - a[1], a[0] - b[0], 0))
        g.poly('plain', A((*a, z - .012), (*b, z - .012), (*b, z + .012), (*a, z + .012)).reshape(4, 3), n, fr=f, **GALV)


@model(*[f'SignPost{i}' for i in range(20)])
def _(i):
    """Two arrows on a post. Every country has four: two pairs of names, each pointing right or left first."""
    g = Geo()
    c, k, d = i // 4, (i // 2) % 2, 1 if i % 2 == 0 else -1
    if c in (3,):
        g.box('timber', (0, 1.2, 0), (.05, 1.7, .05), .01, **OWN)
    else:
        g.tube('plain', [(0, -.5, 0), (0, 2.85, 0)], .032, 12, **GALV)
    arrow(g, (k * 2048, 2048 + c * 160, 1024, 160), 2.60, d, 4 * d), arrow(g, (k * 2048 + 1024, 2048 + c * 160, 1024, 160), 2.33, -d if k else d, -9 * d)
    for y in (2.60, 2.33):
        g.box('plain', (0, y, .01), (.045, .05, .045), .006, **STEEL)
    return g


@model(*[f'RoadClosed{i}' for i in range(3)])
def _(i):
    g = Geo()
    for x in (-.62, .62):
        for q in (-1, 1):
            g.box('plain', (0, 0, 0), (.022, .60, .022), .005, fr=Fr((x, .56, q * .16), (1, 0, 0), unit(A(0, 1, -q * .24))), **GALV)
        g.box('plain', (x, .06, 0), (.03, .03, .36), .008, **DARK)
    f = Fr((0, 0, 0), (1, 0, 0), unit(A(0, 1, -.20)))
    for y, cell in ((.40, (0, 3968, 1024, 128)),):
        g.box('plain', (0, y, .31), (.75, .085, .010), .004, fr=f, **WHITE)
        sheet(g, cell, (0, y, .3215), 1.48, .165, fr=f, rough=.35)
    g.box('plain', (0, .84, .31), (.68, .33, .010), .006, fr=f, **WHITE)
    sheet(g, (i * 1024, 1536, 1024, 512), (0, .84, .3215), 1.32, .64, fr=f, rough=.35)
    for q in (-.5, .5):     # sand bags on the feet
        g.box('plain', (q, .10, .28), (.17, .07, .11), .065, col=(.16, .13, .085), u1=(.9, 0))
    g.lathe('glow', [(0, .045), (.02, .06), (.09, .06), (.12, .03), (.125, 0)], (.62, 1.16, 0), 'y', 14, 60, u1=(.35, 1))
    return g


@model('Cone')
def _():
    g = Geo()
    g.box('plain', (0, .018, 0), (.19, .018, .19), .012, col=(.48, .075, .01), u1=(.6, 0))
    for a, b, c in ((.03, .25, (.52, .085, .012)), (.25, .42, (.62, .62, .58)), (.42, .52, (.52, .085, .012)), (.52, .60, (.62, .62, .58)), (.60, .70, (.52, .085, .012))):
        r = lambda y: .145 - .165 * y
        g.lathe('plain', [(a, r(a)), (b, r(b))], (0, 0, 0), 'y', 22, col=c, u1=(.45, 0))
    g.lathe('plain', [(.69, r(.69)), (.70, r(.70)), (.70, .018), (.66, .016)], (0, 0, 0), 'y', 22, col=(.3, .05, .01), u1=(.6, 0))
    return g


@model('Tape0', 'Tape1')
def _(i):
    """Two and a half metres of tape from one post to the next; 1 has the last post as well."""
    g = Geo()
    for x in (-1.25, 1.25) if i else (-1.25,):
        g.tube('plain', [(x, -.35, 0), (x, 1.08, 0)], .016, 8, **GALV)
        g.lathe('plain', [(0, .028), (.05, .028), (.06, 0)], (x, 1.06, 0), 'y', 10, col=(.5, .08, .01), u1=(.6, 0))
    x = np.linspace(-1.25, 1.25, 26)
    t = (x + 1.25) / 2.5
    sag = -.07 * 4 * t * (1 - t)
    tw = .5 * np.sin(t * math.pi * 2 + i) * np.sin(t * math.pi)
    for y in (.94, .55):
        v = np.array([.0375, -.0375])
        q = np.stack([np.stack([x, y + sag + w * np.cos(tw), w * np.sin(tw) + .018 * np.sin(t * 9)], -1) for w in v])
        u = np.stack([np.stack([t * 2048 / 4096, 0 * t + (3904 + 64 * k) / 4096], -1) for k in (0, 1)]).reshape(-1, 2)
        g.grid('print', q, u, out=(0, 0, 1), u1=(.4, 0)), g.grid('print', q - A(0, 0, .002), u, out=(0, 0, -1), u1=(.4, 0))
    return g


@model('Bale')
def _():
    """A round bale on its side, wound in net."""
    g, s = Geo(), Geo()
    R, w = .72, .61
    a = np.linspace(0, 2 * math.pi, 49)
    X = np.linspace(-w, w, 13)
    rr = R * (1 + .012 * np.sin(a[None] * 7 + X[:, None] * 5) + .010 * np.sin(a[None] * 13 + 2)) * (1 - .05 * (np.abs(X) / w)[:, None] ** 6)
    low = np.clip((-np.sin(a) - .80) / .2, 0, 1)
    Y = R * .97 + rr * np.sin(a)[None] * (1 - .06 * low)
    g.grid('hay', np.stack([np.repeat(X[:, None], 49, 1) * 1, Y, rr * np.cos(a)[None]], -1)[:, :, [2, 1, 0]], np.stack([np.repeat(a[None] * R, 13, 0), np.repeat(X[:, None], 49, 1) + .8], -1).reshape(-1, 2), closed=True, out=lambda p: p - A(0, R, 0), **OWN)
    for q in (-1, 1):
        k = np.linspace(.02, .955, 12)
        K, B = np.meshgrid(k, a)
        z = q * (w + .012 * np.sin(K * 60) * (K > .1) - .02)
        g.grid('hay', np.stack([K * R * np.cos(B), R * .97 + K * R * np.sin(B), z], -1), np.stack([K * R * np.cos(B) + 1, K * R * np.sin(B) + .85], -1).reshape(-1, 2), out=(0, 0, q), u1=(1, 0), col=(1.1, 1.05, .95), ao=.9)
    b = np.linspace(.9, math.pi - .9, 12)
    Z = np.linspace(-w, w, 7)
    s.grid('snow', np.stack([np.stack([np.cos(b) * R, R * .97 + np.sin(b) * R + .10 * np.sin((b - .9) / (math.pi - 1.8) * math.pi), 0 * b + z], -1) for z in Z]), out=(0, 1, 0), u1=(1, 0))
    return g, s


@model(*[f'RailFence{i}' for i in range(3)])
def _(i):
    g, s = Geo(), Geo()
    r = np.random.default_rng(60 + i)
    look = dict(u1=(1, 0), col=(.95, .95, .95))
    g.box('timber', (-1.47, .32, 0), (.06, .86, .05), .014, fr=turned((0, 0, 0), 0, r.uniform(-1.5, 1.5), 0), **look)
    for y in (.38, .73, 1.06):
        x = np.linspace(-1.56, 1.56, 5)
        d = r.uniform(-.02, .02, 2)
        g.box('timber', (0, y, .065), (1.56, .055, .020), .010, grain=0, fr=Fr((0, 0, 0), unit(A(1, (d[1] - d[0]) / 3, 0))), **look)
        s.box('snow', (0, y + .072, .065), (1.50, .022, .028), .02, u1=(1, 0)) if y > 1 else None
    return g, s


@model(*[f'WireFence{i}' for i in range(2)])
def _(i):
    g = Geo()
    for x in (-1.47,):
        g.tube('timber', [(x, -.5, 0), (x + .03 * (1 if i else -1), 1.18, .02)], .050, 9, u1=(1, 0), col=(.8, .8, .8))
    for y in (.32, .62, .90, 1.10):
        x = np.linspace(-1.5, 1.5, 9)
        t = (x + 1.5) / 3
        g.tube('plain', np.stack([x, y - .025 * 4 * t * (1 - t), 0 * x + .05], -1), .0035, 4, caps=False, **STEEL)
        for u in np.arange(-1.4, 1.5, .28):
            g.tube('plain', [(u - .02, y + .01, .035), (u + .02, y - .03, .065)], .003, 3, caps=False, **STEEL)
    return g


@model('Table0', 'Table1')
def _(i):
    """A round table with chairs and, for one of them, a closed sunshade."""
    g = Geo()
    al = dict(col=(.40, .41, .41), u1=(.35, .9))
    g.lathe('plain', [(.70, 0), (.70, .34), (.715, .36), (.73, .35), (.735, 0)], (0, 0, 0), 'y', 30, **al)
    g.tube('plain', [(0, .04, 0), (0, .71, 0)], .025, 10, **DARK)
    for k in range(4):
        a = k * math.pi / 2 + .4
        g.tube('plain', [(0, .10, 0), (math.cos(a) * .27, .015, math.sin(a) * .27)], .018, 8, **DARK)
    for k in range(3):
        a = k * 2.1 + .3 + i
        f = Fr((math.cos(a) * .62, 0, math.sin(a) * .62), (math.sin(a), 0, -math.cos(a)))
        c = ((.33, .04, .03), (.05, .14, .12))[i]
        g.box('plain', (0, .45, 0), (.20, .012, .20), .010, fr=f, col=c, u1=(.5, 0))
        for x in (-.18, .18):
            g.tube('plain', [(x, 0, -.20), (x, .45, -.17)], .010, 7, fr=f, **al), g.tube('plain', [(x, 0, .22), (x, .45, .17), (x, .86, .23)], .010, 7, fr=f, **al)
        g.box('plain', (0, .76, .225), (.19, .08, .010), .008, fr=f, col=c, u1=(.5, 0))
    if i == 0:
        g.tube('plain', [(0, .7, 0), (0, 2.45, 0)], .018, 8, **DARK)
        t = np.linspace(0, 2 * math.pi, 33)
        y = np.linspace(1.05, 2.38, 9)
        w = np.interp(y, [1.05, 1.5, 2.38], [.10, .13, .03])
        P_ = np.stack([np.stack([np.cos(t) * q * (1 + .3 * np.cos(t * 8)), 0 * t + h, np.sin(t) * q * (1 + .3 * np.cos(t * 8))], -1) for q, h in zip(w, y)])
        g.grid('plain', P_, closed=True, out=lambda p: p * A(1, 0, 1), col=(.52, .47, .36), u1=(.85, 0))
    g.lathe('plain', [(0, .04), (.06, .045), (.09, .043), (.09, .038)], (.1, .735, .08), 'y', 16, **WHITE)
    return g


@model('PicnicTable')
def _():
    g, s = Geo(), Geo()
    w = dict(u1=(.5, 0), col=(.32, .25, .17))
    for k in range(5):
        g.box('greyplank', (0, .74, -.30 + k * .15), (.90, .02, .070), .006, grain=0, **w)
    for q in (-1, 1):
        for k in range(2):
            g.box('greyplank', (0, .44, q * (.62 + k * .15)), (.90, .02, .070), .006, grain=0, **w)
    for x in (-.62, .62):
        for q in (-1, 1):
            g.box('timber', (0, 0, 0), (.02, .40, .045), .006, fr=Fr((x, .36, q * .42), (1, 0, 0), unit(A(0, .74, -q * .42))), **OWN)
        g.box('timber', (x + .045, .40, 0), (.02, .045, .76), .006, grain=2, **OWN), g.box('timber', (x + .045, .70, 0), (.02, .035, .36), .006, grain=2, **OWN)
    s.box('snow', (0, .81, 0), (.89, .07, .36), .06, u1=(1, 0))
    for q in (-1, 1):
        s.box('snow', (0, .50, q * .70), (.89, .055, .13), .05, u1=(1, 0))
    return g, s


def tyre(g, c, R, w, fr=WORLD, rim=(.45, .33, .03), lug=0, axis='x'):
    """A tyre with its wheel; lug: how deep the tread of a tractor is."""
    r = R * .56
    g.lathe('plain', [(-w * .42, r), (-w / 2, r + .2 * (R - r)), (-w / 2, R - .25 * (R - r)), (-w * .40, R - .02), (-w * .2, R), (w * .2, R), (w * .40, R - .02), (w / 2, R - .25 * (R - r)), (w / 2, r + .2 * (R - r)), (w * .42, r)], c, axis, 40, 50, fr=fr, col=(.022, .022, .023), u1=(.85, 0))
    g.lathe('plain', [(-w * .42, r), (-w * .40, r - .02), (-w * .12, r - .05), (w * .10, r * .5), (w * .12, r * .32), (w * .2, r * .30), (w * .2, 0)], c, axis, 32, 30, fr=fr, col=rim, u1=(.5, .1))
    g.lathe('plain', [(w * .42, r), (w * .40, r - .02), (w * .1, r - .05), (w * .08, 0)], c, axis, 32, 30, fr=fr, col=rim, u1=(.5, .1))
    if lug:
        n = int(2 * math.pi * R / .19)
        for k in range(n):
            for q in (-1, 1):
                a = (k + (.5 if q > 0 else 0)) / n * 2 * math.pi
                f = Fr(fr.p(A(*c)), fr.n(A(1, 0, 0)), fr.n(A(0, math.cos(a), math.sin(a))))
                h = Fr(f.p(A(q * w * .24, R - .01, 0)), unit(f.ex + q * .75 * f.ez), f.ey)
                g.box('plain', (0, lug / 2, 0), (w * .30, lug / 2 + .01, .028), .008, fr=h, col=(.022, .022, .023), u1=(.85, 0))


@model('Tractor0', 'Tractor1', 'Tractor2')
def _(i):
    """An old tractor, its nose towards +z."""
    g, s = Geo(), Geo()
    c = ((.33, .035, .02), (.06, .17, .05), (.05, .13, .27))[i]
    body, grey = dict(col=c, u1=(.42, .1)), dict(col=(.10, .10, .105), u1=(.55, .3))
    for q in (-1, 1):
        tyre(g, (q * .74, .74, -.78), .74, .38, lug=.035, rim=(.48, .45, .36))
        tyre(g, (q * .66, .42, 1.12), .42, .20, lug=.02, rim=(.48, .45, .36))
    g.box('plain', (0, .72, -.5), (.24, .26, .62), .06, **grey), g.box('plain', (0, .74, .55), (.19, .22, .60), .05, **grey)
    g.tube('plain', [(-.60, .74, -.78), (.60, .74, -.78)], .11, 14, **grey), g.tube('plain', [(-.6, .45, 1.12), (0, .55, 1.12), (.6, .45, 1.12)], .05, 10, **grey)
    # bonnet: a rounded tunnel, grille in front
    a = np.linspace(-.25, math.pi + .25, 17)
    Z = np.linspace(.10, 1.36, 9)
    P_ = []
    for z in Z:
        k = 1 - .10 * ((z - .1) / 1.26) ** 2
        x, y = np.cos(a), np.sin(a)
        P_.append(np.stack([np.sign(x) * np.abs(x) ** .55 * .27 * k, 1.00 + np.sign(y) * np.abs(y) ** .6 * .30 * k, 0 * a + z], -1))
    g.grid('plain', np.stack(P_), out=lambda p: p - A(0, 1, 0) * 1 - A(0, 0, 1) * p[:, 2:], **body)
    g.poly('plain', P_[-1], (0, 0, 1), **body)
    g.box('plain', (0, 1.02, 1.365), (.19, .22, .012), .01, **DARK)
    for k in range(7):
        g.box('plain', (-.15 + k * .05, 1.02, 1.38), (.007, .21, .008), .003, **STEEL)
    for q in (-1, 1):
        g.lathe('plain', [(-.10, 0), (-.08, .05), (0, .085), (.01, .085), (.01, .075)], (q * .33, 1.05, 1.22), 'z', 20, **body), g.lathe('plain', [(.0, .075), (.015, .05), (.02, 0)], (q * .33, 1.05, 1.22), 'z', 20, col=(.55, .55, .52), u1=(.1, .3))
        for k in range(3):
            g.box('plain', (q * .272, .95 + k * .055, .55), (.004, .014, .30), .003, **DARK)
        # mudguards over the big wheels
        b = np.linspace(.15, math.pi - .35, 14)
        g.grid('plain', np.stack([np.stack([0 * b + q * x, .74 + np.sin(b) * .86, -.78 + np.cos(b) * .86], -1) for x in (.50, .98)]), out=lambda p: p - A(0, .74, -.78) * 1 - p * A(1, 0, 0), **body)
        g.grid('plain', np.stack([np.stack([0 * b + q * x, .74 + np.sin(b) * .852, -.78 + np.cos(b) * .852], -1) for x in (.50, .98)]), out=lambda p: -(p - A(0, .74, -.78)) * A(0, 1, 1), **grey)
    g.tube('plain', [(.16, 1.25, .75), (.16, 1.95, .75), (.16, 2.02, .70)], .03, 12, **DARK), g.tube('plain', [(.16, 1.38, .75), (.16, 1.72, .75)], .05, 12, **DARK)
    g.tube('plain', [(0, 1.15, .12), (0, 1.42, -.28)], .018, 8, **DARK)
    t = np.linspace(0, 2 * math.pi, 25)
    f = Fr((0, 1.43, -.29), (1, 0, 0), unit(A(0, .55, -.83)))
    g.tube('plain', np.stack([np.cos(t) * .20, np.sin(t) * .20, 0 * t], -1), .014, 8, fr=f, **DARK), g.tube('plain', [(-.2, 0, 0), (.2, 0, 0)], .010, 6, fr=f, **DARK)
    g.box('plain', (0, 1.08, -.80), (.22, .05, .20), .045, **DARK), g.box('plain', (0, 1.27, -1.0), (.22, .18, .04), .035, **DARK)
    for q in (-1, 1):       # roll bar with a little roof
        g.tube('plain', [(q * .44, .95, -1.05), (q * .44, 2.22, -1.05), (q * .44, 2.28, .05)], .028, 10, bend=.1, **grey), g.tube('plain', [(q * .44, 2.28, .0), (q * .36, 1.15, .18)], .022, 10, **grey)
    g.box('plain', (0, 2.34, -.45), (.62, .035, .82), .03, **body)
    for q in (-1, 1):       # the arms at the back
        g.tube('plain', [(q * .25, .50, -1.0), (q * .36, .42, -1.65)], .03, 8, **grey)
    s.box('snow', (0, 2.43, -.45), (.60, .07, .80), .06, u1=(1, 0)), s.box('snow', (0, 1.35, .72), (.20, .05, .55), .045, u1=(1, 0))
    return g, s


@model('Cart')
def _():
    """A flat farm trailer with sides of boards, a drawbar towards +z."""
    g = Geo()
    for q in (-1, 1):
        tyre(g, (q * .78, .38, -.35), .38, .20, rim=(.40, .06, .03))
    g.tube('plain', [(-.75, .38, -.35), (.75, .38, -.35)], .04, 10, **DARK)
    for x in (-.45, .45):
        g.box('plain', (x, .68, 0), (.04, .06, 1.75), .01, **DARK)
    for k in range(9):
        g.box('greyplank', (-.88 + k * .22, .76, -.05), (.105, .025, 1.75), .006, grain=2, **OAK)
    for q in (-1, 1):
        for k in range(2):
            g.box('greyplank', (q * .99, .92 + k * .24, -.05), (.016, .11, 1.75), .006, grain=2, **OAK)
        for z in (-1.7, -.6, .5, 1.6):
            g.box('plain', (q * 1.015, .98, z), (.014, .24, .03), .004, **DARK)
        g.box('greyplank', (0, .92, -.05 + q * 1.76), (.98, .11, .016), .006, grain=0, **OAK)
    g.tube('plain', [(-.42, .66, 1.6), (0, .55, 2.5)], .03, 8, **DARK), g.tube('plain', [(.42, .66, 1.6), (0, .55, 2.5)], .03, 8, **DARK), g.tube('plain', [(0, .6, 2.1), (0, -.02, 2.1)], .025, 8, **STEEL)
    for k in range(14):     # a load of firewood
        x, z, y = rng.uniform(-.7, .7), rng.uniform(-1.3, 1.2), rng.uniform(.86, 1.08)
        d = unit(A(rng.uniform(-1, 1), rng.uniform(-.2, .2), rng.uniform(-1, 1))) * .32
        g.tube('bark', [A(x, y, z) - d, A(x, y, z) + d], rng.uniform(.05, .10), 9, caps='ends', **OWN)
    return g


@model('Caravan0', 'Caravan1')
def _(i):
    g, s = Geo(), Geo()
    L, W = 4.4, 2.05
    pts = np.array([(-2.15, .55), (2.05, .55), (2.25, 1.2), (2.02, 2.22), (1.6, 2.42), (-1.75, 2.42), (-2.15, 2.15), (-2.28, 1.1)])
    q = np.vstack([pts, pts[:1]])
    out = []
    for a, b, c in zip(np.roll(pts, 1, 0), pts, np.roll(pts, -1, 0)):
        u, v = unit(a - b), unit(c - b)
        k = .22
        w = np.linspace(0, 1, 7)[:, None]
        out.append((1 - w) ** 2 * (b + u * k) + 2 * w * (1 - w) * b + w * w * (b + v * k))
    loop = np.concatenate(out)
    loop = np.vstack([loop, loop[:1]])
    c = (.60, .59, .55) if i == 0 else (.42, .43, .43)
    look = dict(col=c, u1=(.35, .05 if i == 0 else .85))
    rows = []
    for z, k in ((-W / 2, .965), (-W / 2 + .05, .99), (-W / 2 + .12, 1), (W / 2 - .12, 1), (W / 2 - .05, .99), (W / 2, .965)):
        m = A(0, 1.45)
        rows.append(np.column_stack([m + (loop - m) * k, np.full(len(loop), z)]))
    g.grid('plain', np.stack(rows), closed=True, out=lambda p: (p - A(0, 1.45, 0)) * A(1, 1, 0), **look)
    for z, d in ((W / 2, 1), (-W / 2, -1)):
        P_ = rows[-1 if d > 0 else 0][:-1]
        g.poly('plain', P_, (0, 0, d), **look)
        f = Fr((0, 0, d * W / 2), (d, 0, 0))
        g.box('plain', (0, 1.02, .004), (2.15, .055, .008), .003, fr=f, col=((.40, .20, .04), (.05, .20, .21))[i], u1=(.4, .1))
        for x, w in ((-1.35, .48), (1.25, .55)):
            bars(g, f, x - w, 1.35, x + w, 1.95, .012, 1, 1, .035, col=(.12, .12, .125), u1=(.5, .3)), pane(g, f, x - w, 1.35, x + w, 1.95, .008)
        if d > 0:
            g.box('plain', (.0, 1.35, .008), (.33, .75, .012), .008, fr=f, **look), g.box('plain', (.25, 1.3, .03), (.02, .05, .015), .006, fr=f, **DARK)
    tyre(g, (0, .33, W / 2 - .12), .33, .18, rim=(.5, .5, .48), axis='z'), tyre(g, (0, .33, -W / 2 + .12), .33, .18, rim=(.5, .5, .48), axis='z')
    g.tube('plain', [(2.1, .52, -.5), (3.2, .50, 0)], .03, 8, **STEEL), g.tube('plain', [(2.1, .52, .5), (3.2, .50, 0)], .03, 8, **STEEL), g.tube('plain', [(3.0, .55, 0), (3.0, .02, 0)], .03, 8, **STEEL)
    for x in (-1.9, 1.9):
        for z in (-.85, .85):
            g.tube('plain', [(x, .58, z), (x, .0, z)], .025, 8, **STEEL)
    g.box('plain', (.3, 2.45, .2), (.25, .04, .25), .03, **WHITE)
    s.box('snow', (-.05, 2.50, 0), (1.85, .10, W / 2 - .06), .09, u1=(1, 0))
    return g, s


@model('Tank0', 'Tank1')
def _(i):
    """0 a gas tank on feet, 1 a round trough of sheet metal."""
    g, s = Geo(), Geo()
    if i == 0:
        q = np.linspace(0, math.pi / 2, 9)
        g.lathe('plain', [(-1.15 - .35 * math.cos(v), .5 * math.sin(v)) for v in q] + [(1.15 + .35 * math.cos(v), .5 * math.sin(v)) for v in q[::-1]], (0, .88, 0), 'x', 34, 60, col=(.56, .55, .51), u1=(.45, .1))
        for x in (-.85, .85):
            g.box('concrete', (x, .10, 0), (.10, .38, .36), .02, **OWN)
        g.lathe('plain', [(0, .17), (.16, .17), (.22, .12), (.22, 0)], (0, 1.36, 0), 'y', 20, **STEEL)
        s.box('snow', (0, 1.41, 0), (1.15, .07, .24), .06, u1=(1, 0))
    else:
        g.lathe('plain', [(-.1, 1.0), (.56, 1.0), (.58, 1.03), (.60, 1.0), (.58, .975), (.1, .97)], (0, 0, 0), 'y', 44, **GALV)
        for y in (.18, .38):
            g.lathe('plain', [(y - .02, 1.0), (y, 1.015), (y + .02, 1.0)], (0, 0, 0), 'y', 44, **GALV)
        a = np.linspace(0, 2 * math.pi, 41)
        g.poly('plain', np.stack([np.cos(a[:-1]) * .98, 0 * a[:-1] + .47, np.sin(a[:-1]) * .98], -1), (0, 1, 0), col=(.012, .018, .012), u1=(.04, 0))
        g.tube('plain', [(1.05, -.2, 0), (1.05, .75, 0), (.75, .75, 0), (.75, .62, 0)], .025, 8, bend=.05, **GALV)
    return g, s


@model('HighSeat')
def _():
    """A hunter's hide on legs."""
    g, s = Geo(), Geo()
    look = dict(u1=(1, 0), col=(.85, .8, .7))
    for sx in (-1, 1):
        for sz in (-1, 1):
            g.tube('timber', [(sx * .80, -.3, sz * .85), (sx * .58, 2.7, sz * .55), (sx * .58, 4.4 if sz > 0 else 4.2, sz * .55)], .05, 9, **look)
    for y, k in ((.8, .76), (1.9, .66)):
        for q in (-1, 1):
            g.tube('timber', [(-k, y, q * k * 1.02), (k, y, q * k * 1.02)], .032, 8, **look), g.tube('timber', [(q * k, y, -k), (q * k, y, k)], .032, 8, **look)
    for q in (-1, 1):
        g.tube('timber', [(-.72, .9, q * .78), (.62, 2.5, q * .60)], .028, 8, **look)
    g.box('greyplank', (0, 2.72, 0), (.72, .025, .70), .008, grain=2, **OAK)
    for f, L in zip(sides(1.3, 1.24), (1.3, 1.24, 1.3, 1.24)):
        for x in np.arange(.065, L, .13):
            g.box('greyplank', (x, 3.20, .0), (.060, .46, .012), .004, fr=f, **OAK)
    f = Fr((0, 4.42, .90), (1, 0, 0), unit(A(0, -.14, -1.7)))
    g.box('rustsheet', (0, .88, 0), (.88, .92, .012), .004, grain=1, fr=f, u1=(.2, 0), col=(.10, .12, .09)), s.box('snow', (0, .88, .10), (.86, .90, .09), .08, fr=f, u1=(1, 0))
    for x in (-.22, .22):
        g.tube('timber', [(x, 0, -1.55), (x, 2.75, -.68)], .032, 8, **look)
    for t in np.linspace(.08, .95, 9):
        g.tube('timber', [(-.24, 2.75 * t, -1.55 + .87 * t), (.24, 2.75 * t, -1.55 + .87 * t)], .022, 7, **look)
    return g, s


@model('Drums')
def _():
    g, s = Geo(), Geo()
    for k, (x, z, c, m) in enumerate(((-.50, -.15, (.05, .12, .22), 'rust'), (.12, -.22, (.30, .05, .02), 'plain'), (-.15, .32, (.16, .17, .17), 'rust'))):
        R = .29
        g.lathe(m, [(0, R), (.02, R + .012), (.04, R), (.28, R), (.30, R + .014), (.32, R), (.57, R), (.59, R + .014), (.61, R), (.84, R), (.86, R + .012), (.88, R), (.865, R - .02), (.865, 0)], (x, 0, z), 'y', 32, 25, **(dict(u1=(.55, .2), col=c) if m == 'plain' else dict(u1=(.7, 0), col=(.8, .8, .8))))
        s.lathe('snow', [(.86, .27), (.93, .25), (.97, .17), (.985, 0)], (x, 0, z), 'y', 20, 80, u1=(1, 0))
    for k in range(2):
        g.box('plain', (.66, .17 + k * .0, -.2 + k * .36), (.17, .17, .09), .03, col=((.28, .03, .02), (.06, .13, .05))[k], u1=(.5, .1))
        g.tube('plain', [(.60, .33, -.2 + k * .36), (.60, .41, -.2 + k * .36), (.74, .41, -.2 + k * .36), (.74, .33, -.2 + k * .36)], .014, 7, bend=.03, **DARK)
    return g, s


@model('Tyres0', 'Tyres1')
def _(i):
    g, s = Geo(), Geo()
    R, w = .33, .20
    def one(c, fr=WORLD):
        g.lathe('plain', [(-.08, .20), (-.10, .24), (-.10, .28), (-.075, .32), (-.03, R), (.03, R), (.075, .32), (.10, .28), (.10, .24), (.08, .20), (.05, .19), (-.05, .19), (-.08, .20)], c, 'y', 32, 50, fr=fr, col=(.024, .024, .025), u1=(.85, 0))
    for k in range(4):
        one((-.40 + rng.uniform(-.03, .03), .10 + k * .20, rng.uniform(-.04, .04)))
    for k in range(3 if i else 2):
        one((.32 + rng.uniform(-.04, .04), .10 + k * .20, .08 + rng.uniform(-.04, .04)))
    one((0, 0, 0), Fr((-.02, .31, .50), (1, 0, 0), unit(A(0, .22, 1))))
    return g


@model('Pallets')
def _():
    g, s = Geo(), Geo()
    for k in range(6):
        y, d = k * .150, rng.uniform(-3, 3)
        f = turned((rng.uniform(-.02, .02), y, rng.uniform(-.02, .02)), d)
        for x in (-.55, 0, .55):
            g.box('greyplank', (x, .07, 0), (.045, .045, .50), .004, grain=2, fr=f, **tint(.42, .33, .22, keep=.35))
        for j in range(7):
            g.box('greyplank', (0, .125, -.45 + j * .15), (.60, .010, .05), .003, grain=0, fr=f, **tint(.42, .33, .22, keep=.35))
        for z in (-.45, 0, .45):
            g.box('greyplank', (0, .014, z), (.60, .010, .05), .003, grain=0, fr=f, **tint(.42, .33, .22, keep=.35))
    s.box('snow', (0, .96, 0), (.59, .07, .49), .06, u1=(1, 0))
    return g, s


@model(*[f'TownSign{i}' for i in range(8)])
def _(i):
    g = Geo()
    wood = i >= 6
    for x in (-.45, .45):
        if wood:
            g.box('timber', (x, .75, -.05), (.05, 1.2, .05), .01, **OWN)
        else:
            g.tube('plain', [(x, -.5, -.03), (x, 1.85, -.03)], .030, 12, **GALV)
    g.box('plain' if not wood else 'plank', (0, 1.55, .0), (.72, .36, .012 if not wood else .025), .006, grain=0, **(GALV if not wood else OWN))
    sheet(g, ((i % 4) * 1024, 2880 + 512 * (i // 4), 1024, 512), (0, 1.55, .014 if not wood else .027), 1.42, .71, rough=.45)
    return g


@model('Sawdust')
def _():
    g, s = Geo(), Geo()
    a, r = np.linspace(0, 2 * math.pi, 41), np.linspace(0, 1, 16)
    B, Q = np.meshgrid(a, r)
    h = .95 * (1 - Q) ** 1.15 * (1 + .10 * np.sin(B * 3 + 1)) - .12
    R = 1.9 * (1 + .06 * np.sin(B * 2) + .04 * np.sin(B * 5))
    p = np.stack([Q * R * np.cos(B), h + .02 * np.sin(B * 11 + Q * 20) * Q, Q * R * np.sin(B)], -1)
    g.grid('plaster', p, np.stack([p[..., 0], p[..., 2]], -1).reshape(-1, 2), closed=True, out=(0, 1, 0), u1=(.1, 0), col=(.50, .33, .16))
    s.grid('snow', p + A(0, .05, 0) * (1 - Q[..., None]), closed=True, out=(0, 1, 0), u1=(1, 0))
    return g, s


out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Import', 'Roadside')
os.makedirs(out, exist_ok=True)
P = {k: v for k, v in P.items() if v.q}
n = write(os.path.join(out, 'Roadside.glb'), P)
print(n, sum(n.values()), 'triangles in', len(n), 'models')
