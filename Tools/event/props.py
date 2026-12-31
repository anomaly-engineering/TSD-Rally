# What stands at the start and the finish of a stage: inflatable arches, crowd barriers with banners, control boards, flags, timing tent, start lights.
# Writes Import/Event/Event.glb. Axes as for the cars: metres, x right, y up, z back; things face the cars that come (+z).
# Vertex data: colour + openness, UV0 = place on the printed sheet, or roughness and metal; UV1 = kind + .5, how far the wind moves it in metres.
import math
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cars', 'auto'))
from lib import *

CLOTH_, VINYL_, GLOW, SHOW, FLAG_ = 50, 51, 52, 53, 54      # printed cloth, printed board, lamp, glowing display, cloth that reads right from both sides; anything else is plain
rng = np.random.default_rng(4)
STEEL_ = dict(col=(.42, .43, .44), mat=(.42, 1, 0), e=0)
ALU_ = dict(col=(.62, .63, .64), mat=(.36, 1, 0), e=0)
BLACK_ = dict(col=(.018, .018, .020), mat=(.55, 0, 0), e=0)
ROPE = dict(col=(.55, .53, .47), mat=(.9, 0, 0), e=0)
WOOD = dict(col=(.30, .20, .11), mat=(.85, 0, 0), e=0)


def cloth(m, P, uv, wind=0.0, kind=CLOTH_, out=None, ao=1.0, col=(1, 1, 1)):
    """A printed sheet: uv per point as a share of the picture."""
    P = np.asarray(P, float)
    m.grid(P, col=col, mat=(0, 0, kind), e=wind, ao=ao, **({'out': out} if out is not None else {}))
    m.m[-1][:, :2] = np.asarray(uv, float).reshape(-1, 2)
    return m


def cell(x, y, w, h, nu, nv, size=4096):
    u, v = np.meshgrid(np.linspace(x, x + w, nu) / size, np.linspace(y, y + h, nv) / size)
    return np.stack([u, v], -1)


def wave(shape, k, seed):
    """Smooth random relief for creases, about -1 to 1."""
    r = np.random.default_rng(seed)
    y, x = np.meshgrid(np.linspace(0, 1, shape[0]), np.linspace(0, 1, shape[1]), indexing='ij')
    s = np.zeros(shape)
    for _ in range(14):
        a, b, p = r.normal(0, k[0]), r.normal(0, k[1]), r.uniform(0, 6.3)
        s += np.sin(a * y * 6.28 + b * x * 6.28 + p + .6 * np.sin(b * y * 9 + p))
    return s / 5


# ---- arch

R, HALF, TOP_, CUT = .55, 5.20 + .55, 5.45, 1.45


def arch():
    m = Mesh()
    pts = np.array([(-HALF, -1.0), (-HALF, TOP_ - CUT), (-HALF + CUT, TOP_), (HALF - CUT, TOP_), (HALF, TOP_ - CUT), (HALF, -1.0)])
    # path with short bends at the welded corners
    path, at = [], []
    seg = np.linalg.norm(np.diff(pts, axis=0), axis=1)
    total = seg.sum()
    s = np.arange(0, total, .022)
    edge = np.concatenate([[0], np.cumsum(seg)])
    P2 = np.stack([np.interp(s, edge, pts[:, k]) for k in (0, 1)], -1)
    k = np.hanning(25)
    k /= k.sum()
    pad = np.concatenate([P2[:1] - (P2[1] - P2[0]) * np.arange(12, 0, -1)[:, None], P2, P2[-1:] + (P2[-1] - P2[-2]) * np.arange(1, 13)[:, None]])
    C = np.stack([np.convolve(pad[:, k_], k, 'valid') for k_ in (0, 1)], -1)
    d = unit(np.gradient(C, axis=0))
    inner = np.stack([d[:, 1], -d[:, 0]], -1)           # to the opening
    n = 113
    th = np.linspace(0, 2 * math.pi, n)
    corner = np.min(np.abs(s[:, None] - edge[1:-1][None]), 1)
    # panels are welded every metre and a half: the air bulges between the seams and the cloth puckers at them
    seams = np.concatenate([np.linspace(a, b, max(2, int(round((b - a) / 1.45)) + 1)) for a, b in zip(edge[:-1], edge[1:])])
    near = np.min(np.abs(s[:, None] - seams[None]), 1)
    r = R * (1 - .030 * np.exp(-(near / .16) ** 2)) - .010 * np.exp(-(near / .014) ** 2)
    r = r[:, None] * np.ones(n)[None]
    puck = np.sin(th * 31 + 5 * np.sin(th * 3))[None] * .5 + np.sin(th * 19 + 2)[None] * .5
    r += .0075 * puck * np.exp(-near / .10)[:, None]
    fold = np.sin(th[None] * 9 + s[:, None] * 3) * np.maximum(0, np.cos(th))[None]
    r += .024 * fold * np.exp(-(corner / .26) ** 2)[:, None]
    soft = wave((len(s), n), (5, 1.2), 3)
    soft = soft * (1 - np.cos(th))[None] / 2 + soft[:, :1] * (1 + np.cos(th))[None] / 2
    r += .006 * soft
    X = C[:, None, 0] + r * np.cos(th)[None] * inner[:, None, 0]
    Y = C[:, None, 1] + r * np.cos(th)[None] * inner[:, None, 1]
    Z = r * np.sin(th)[None]
    G = np.stack([X, Y, Z], -1)
    uv = np.stack([np.repeat((s / total)[:, None], n, 1), np.repeat(1 - th[None] / (2 * math.pi), len(s), 0)], -1)
    mid = np.repeat(np.stack([C[:, 0], C[:, 1], 0 * s], -1)[:, None], n, 1)
    ao = 1 - .35 * np.exp(-near / .02)[:, None] * np.ones(n)[None]
    sway = np.repeat((np.clip(C[:, 1] / TOP_, 0, 1) ** 2 * .035)[:, None], n, 1)
    cloth(m, G, uv, sway, CLOTH_, out=(G - mid).reshape(-1, 3), ao=ao)
    # ropes to pegs, eyelets
    for sx in (-1, 1):
        for sz in (-1, 1):
            a, b = A(sx * (HALF - .2), TOP_ - .55, sz * .52), A(sx * (HALF + 1.1), -.05, sz * 2.7)
            q = np.linspace(0, 1, 14)[:, None]
            rope = a + (b - a) * q
            rope[:, 1] -= .10 * np.sin(q[:, 0] * math.pi)
            m.tube(rope, .006, seg=8, **ROPE)
            m.tube([b + A(-sx * .03, .12, -sz * .04), b + A(sx * .05, -.25, sz * .08)], .011, seg=8, **STEEL_)
            m.lathe([(-.004, .012), (-.004, .034), (.004, .034), (.004, .012)], 'z', a, 18, **STEEL_)
        # bags of sand on the skirt, and the blower that keeps it up
        for k in range(3):
            c = A(sx * (HALF + (.66 if k < 2 else .62)), .13 + (.17 if k == 2 else 0), (-.30, .30, .02)[k])
            t, p = np.meshgrid(np.linspace(-math.pi / 2, math.pi / 2, 18), np.linspace(0, 2 * math.pi, 30))
            f = lambda v, e: np.sign(v) * np.abs(v) ** e
            B = np.stack([f(np.cos(t), .6) * f(np.cos(p), .75) * .17, f(np.sin(t), .8) * .095, f(np.cos(t), .6) * f(np.sin(p), .75) * .27], -1) * (1 + .03 * wave(t.shape, (2, 2), k + 5))[..., None]
            m.grid(B + c, out=lambda q, c=c: q - c, col=(.055, .060, .045), mat=(.88, 0, 0), e=0)
    b = A(-HALF - .30, .30, -1.25)
    m.lathe([(-.17, .001), (-.17, .20), (-.15, .23), (.15, .23), (.17, .20), (.17, .001)], 'x', b, 44, col=(.60, .30, .02), mat=(.45, 0, 0), e=0)
    for r_ in np.linspace(.03, .18, 7):
        m.lathe([(-.176, r_ - .003), (-.180, r_), (-.176, r_ + .003)], 'x', b, 36, **BLACK_)
    m.tube([b + A(.05, .05, .15), b + A(.18, .02, .45), b + A(.28, .02, .80)], [.10, .10, .13][0], seg=24, bend=.2, col=(.06, .08, .13), mat=(.7, 0, 0), e=0)
    for z in (-.14, .14):
        m.tube([b + A(-.16, -.32, z), b + A(.16, -.32, z)], .013, seg=10, **BLACK_)
        for x in (-.12, .12):
            m.tube([b + A(x, -.32, z), b + A(x * .7, -.18, z)], .011, seg=8, **BLACK_)
    return m


# ---- barrier: runs along z, its banner faces -x

def barrier(k):
    m = Mesh()
    L, H = 1.12, 1.08
    frame = [(0, .16, -L), (0, H, -L), (0, H, L), (0, .16, L)]
    m.tube(frame, .0190, closed=True, seg=14, bend=.10, **STEEL_)
    for z in np.linspace(-L, L, 19)[1:-1]:
        m.tube([(0, .17, z), (0, H - .01, z)], .0065, seg=8, **STEEL_)
    for z in (-.72, .72):
        m.tube([(-.30, .012, z), (-.24, .055, z), (0, .150, z), (.24, .055, z), (.30, .012, z)], .0150, seg=10, bend=.08, **STEEL_)
    for y in (.32, .90):   # hooks to the next one
        m.tube([(0, y, L), (0, y, L + .045), (0, y - .06, L + .045)], .008, seg=8, bend=.02, **STEEL_)
        m.tube([(-.014, y - .03, -L - .012), (.014, y - .03, -L - .012), (.014, y - .03, -L - .040), (-.014, y - .03, -L - .040)], .006, closed=True, seg=8, **STEEL_)
    nu, nv = 90, 44
    z, y = np.linspace(-1.05, 1.05, nu), np.linspace(1.02, .235, nv)
    Zg, Yg = np.meshgrid(z, y)
    pull = np.minimum(1, np.minimum(1.05 - np.abs(Zg), np.minimum(1.02 - Yg, Yg - .235)) / .14)
    x = -.030 + pull * (.010 * wave((nv, nu), (.6, 2.2), k + 11) - .008) + .004 * np.sin(Zg * 47) * np.exp(-(1.02 - Yg) / .06)
    x0, y0 = ((24, 24), (2072, 24), (24, 824), (2072, 824))[k] if k < 4 else (24 + (k % 2) * 2048, 24 + (k - 4) // 2 * 812)     # from 4 on: the sheet of jokes
    P = np.stack([x, Yg - .010 * (1 - (Zg / 1.05) ** 2) * (Yg > .6), Zg], -1)
    cloth(m, P, cell(x0, y0, 2000, 760, nu, nv), pull * .010, CLOTH_, out=A(-1, 0, 0))
    for zt in np.linspace(-1.02, 1.02, 6):
        for yt in (1.0, .26):
            m.lathe([(-.003, .006), (-.003, .013), (.003, .013), (.003, .006)], 'x', (-.034, yt, zt), 14, **STEEL_)
            m.tube([(-.036, yt, zt), (-.02, H + .004 if yt > .5 else .15, zt + .004), (.022, H if yt > .5 else .155, zt + .006), (.012, yt, zt + .002)], .0016, closed=True, seg=6, **BLACK_)
    return m


# ---- control board on two posts

def board(k):
    m = Mesh()
    w, c = .36, 1.62
    n = 24
    for x in (-.24, .24):
        m.tube([(x, -.45, -.028), (x, c + .30, -.028)], .0210, seg=14, **ALU_)
        for y in (c - .2, c + .2):
            m.box((x, y, -.010), (.034, .012, .010), .003, seg=1, **ALU_)
            m.lathe([(0, .008), (.004, .008), (.006, .003), (.006, .001)], 'z', (x, y, .0035), 8, split=20, **STEEL_)
    loop = corners([(-w, c - w), (w, c - w), (w, c + w), (-w, c + w)], .045, .012)[::-1]
    mid = A(0, c)
    rings = np.stack([mid + (np.asarray(loop) - mid) * q for q in np.linspace(.02, 1, 10)])
    P = np.concatenate([rings, np.zeros(rings.shape[:2] + (1,)) + .003], -1)
    P = np.concatenate([P, P[:, :1]], 1)
    uv = np.stack([(16 + k * 512 + (P[..., 0] / w + 1) * 240) / 4096, (1648 + (1 - (P[..., 1] - c) / w) * 240) / 4096], -1)
    cloth(m, P, uv, 0, SHOW if k == 7 else VINYL_, out=A(0, 0, 1))
    B = P.copy()
    B[..., 2] = -.001
    m.grid(B, out=A(0, 0, -1), **ALU_)
    m.grid(np.stack([P[-1], B[-1]]), out=lambda q: q - A(0, c, 0), **ALU_)
    return m


# ---- feather flag

def flag(k):
    m = Mesh()
    t = np.linspace(0, 1, 60)
    y = .35 + 3.55 * t
    x = .62 * ease(.55, 1.12, t) * 1.0
    pole = np.stack([x, y, 0 * t], -1)
    m.tube(np.vstack([[(0, -.35, 0)], [(0, .30, 0)], pole]), .011, seg=10, col=(.10, .10, .11), mat=(.4, 0, 0), e=0)
    m.lathe([(-.02, .001), (-.02, .20), (.0, .20), (.012, .06), (.10, .030), (.10, .001)], 'y', (0, .02, 0), 30, **BLACK_)
    nu, nv = 34, 110
    a, b = np.linspace(0, 1, nu), np.linspace(0, 1, nv)
    T = 1 - b * .86                                      # down the pole
    px = np.interp(T, t, x)
    py = np.interp(T, t, y)
    wide = .74 * ease(-.02, .18, b) ** .5 * (1 - .10 * b) - px * .55 * (b < .5) * 0
    U, V = np.meshgrid(a, b)
    X = px[:, None] + (wide[:, None]) * U
    Y = py[:, None] - .05 * U - .16 * U * np.exp(-(b[:, None] / .12) ** 2)
    Z = U ** 1.2 * (.075 * np.sin(V * 8.5 + U * 2.8) + .030 * np.sin(V * 21 + U * 5) + .05 * U)
    cloth(m, np.stack([X, Y, Z], -1), cell(16 + k * 512, 2190, 480, 1880, nu, nv), U * .16, FLAG_, out=A(0, 0, 1))
    return m


# ---- tent of the marshals

def tent():
    m = Mesh()
    w, eave, peak = 1.5, 2.12, 3.02
    canopy = dict(col=(.020, .032, .066), mat=(.80, 0, 0), e=.004)
    for sx in (-1, 1):
        for sz in (-1, 1):
            m.box((sx * (w - .03), eave / 2 - .1, sz * (w - .03)), (.020, eave / 2 + .1, .020), .004, seg=1, **ALU_)
            m.box((sx * (w - .03), .006, sz * (w - .03)), (.06, .006, .06), .003, seg=1, **ALU_)
            m.tube([(sx * (w - .03), eave - .05, sz * (w - .03)), (0, peak - .12, 0)], .013, seg=8, **ALU_)
    for s in (-1, 1):   # scissor frame under the roof
        for q in (-1, 1):
            m.tube([(q * w * .97, eave - .06, s * w * .97), (0, eave - .36, s * w * .97)], .010, seg=8, **ALU_)
            m.tube([(s * w * .97, eave - .06, q * w * .97), (s * w * .97, eave - .36, 0)], .010, seg=8, **ALU_)
    n = 46
    a, b = np.linspace(-1, 1, n), np.linspace(0, 1, 34)
    for face in range(4):
        c, s = math.cos(face * math.pi / 2), math.sin(face * math.pi / 2)
        turn = lambda P: np.stack([P[..., 0] * c + P[..., 2] * s, P[..., 1], -P[..., 0] * s + P[..., 2] * c], -1)
        U, V = np.meshgrid(a, b)
        r = 1 - V
        sag = .10 * np.sin(V * math.pi) * (1 - .35 * U ** 2) + .035 * (1 - U ** 2) * r
        P = np.stack([U * r * w, eave + (peak - eave) * V ** 1.12 - sag, r * w], -1)
        m.grid(turn(P), out=A(0, 1, 0), **canopy)
        # valance with the lettering; it hangs in soft folds
        v = np.linspace(0, .27, 12)
        U, D = np.meshgrid(np.linspace(-1, 1, 120), v)
        Z = w + .006 + D * (.09 * np.sin(U * 19 + face) + .05 * np.sin(U * 43 + 2 * face))
        P = np.stack([U * w, eave - D - .010 * (1 - U ** 2), Z], -1)
        cloth(m, turn(P), cell(1040, 2190, 2960, 280, 120, 12), D * .10, CLOTH_, out=turn(A(0, 0, 1)[None])[0])
    # back wall
    U, V = np.meshgrid(np.linspace(-1, 1, 60), np.linspace(0, 1, 40))
    m.grid(np.stack([U * (w - .02), .05 + V * (eave - .05), -w + .02 + .05 * wave((40, 60), (.5, 2.5), 8) * np.sin(V * math.pi)], -1), out=A(0, 0, 1), **canopy)
    # table with a cloth over it, boxes, a screen, two folding chairs
    m.box((0, .735, .55), (.92, .014, .36), .008, col=(.55, .56, .57), mat=(.5, 0, 0), e=0)
    U, D = np.meshgrid(np.linspace(-1, 1, 110), np.linspace(0, .60, 26))
    m.grid(np.stack([U * .93, .752 - D, .915 + D * (.07 * np.sin(U * 21) + .05 * np.sin(U * 47 + 1))], -1), out=A(0, 0, 1), col=(.021, .034, .070), mat=(.85, 0, 0), e=0)
    for s in (-1, 1):
        for z in (.25, .85):
            m.tube([(s * .80, 0, z), (s * .80, .73, z)], .013, seg=10, **ALU_)
    m.box((-.35, .765, .55), (.17, .010, .12), .005, **BLACK_)
    m.box((-.35, .885, .44), (.17, .110, .006), .005, move=lambda q: np.stack([q[:, 0], q[:, 1], q[:, 2] - .25 * (q[:, 1] + .11)], -1), **BLACK_)
    m.box((.30, .85, .52), (.20, .10, .14), .02, col=(.045, .047, .05), mat=(.45, 0, 0), e=0)
    m.box((.68, .80, .60), (.11, .05, .15), .006, col=(.60, .58, .52), mat=(.8, 0, 0), e=0)
    for cx in (-.45, .42):
        fr = dict(col=(.05, .05, .055), mat=(.4, .8, 0), e=0)
        for s in (-1, 1):
            m.tube([(cx + s * .23, .01, .10), (cx + s * .23, .45, -.36), (cx + s * .23, .86, -.50)], .011, seg=10, bend=.08, **fr)
            m.tube([(cx + s * .21, .01, -.42), (cx + s * .21, .46, .02)], .011, seg=10, **fr)
        U, V = np.meshgrid(np.linspace(-1, 1, 20), np.linspace(0, 1, 16))
        m.grid(np.stack([cx + U * .215, .455 - .035 * np.sin(V * math.pi) - .02 * (1 - U ** 2), .03 - V * .38], -1), out=A(0, 1, 0), col=(.13, .04, .03), mat=(.85, 0, 0), e=0)
        m.grid(np.stack([cx + U * .215, .58 + V * .26, -.40 - .10 * V - .03 * (1 - U ** 2)], -1), out=A(0, 0, 1), col=(.13, .04, .03), mat=(.85, 0, 0), e=0)
    m.box((-1.05, .19, .2), (.28, .19, .20), .03, col=(.03, .09, .22), mat=(.45, 0, 0), e=0), m.box((-1.05, .40, .2), (.29, .030, .21), .02, col=(.62, .62, .60), mat=(.45, 0, 0), e=0)
    for sx in (-1, 1):   # weights on the front legs
        m.box((sx * (w - .03), .10, w - .03), (.13, .09, .13), .04, col=(.05, .05, .05), mat=(.8, 0, 0), e=0)
    return m


# ---- lights that count down to the start

def lights():
    m = Mesh()
    for a in (90, 210, 330):
        x, z = math.cos(math.radians(a)), math.sin(math.radians(a))
        m.tube([(x * .52, -.03, z * .52 - .06), (x * .03, .85, z * .03 - .06)], .014, seg=10, **BLACK_)
    m.tube([(0, .55, -.06), (0, 1.35, -.06)], .024, seg=16, **ALU_)
    m.box((0, 1.90, 0), (.155, .62, .055), .018, **BLACK_)
    for k in range(5):
        y = 2.40 - k * .245
        c = ((.95, .02, .01), (.95, .02, .01), (.95, .02, .01), (.95, .30, .01), (.03, .30, .10))[k]
        m.lathe([(.0, .100), (.075, .104), (.078, .100), (.02, .094)], 'z', (0, y, .050), 40, **BLACK_)
        on = k < 3
        for q in range(37):
            ring = 0 if q == 0 else 1 if q < 7 else 2 if q < 19 else 3
            i = q - (0, 1, 7, 19)[ring]
            an = i / max(1, ring * 6) * 2 * math.pi
            m.lathe([(0, .0088), (.004, .0088), (.007, .005), (.008, .001)], 'z', (math.cos(an) * ring * .026, y + math.sin(an) * ring * .026, .056), 10, col=c if on else tuple(np.array(c) * .10), mat=(.25, 0, GLOW if on else 0), e=0)
    m.box((0, 2.78, 0), (.34, .19, .045), .012, **BLACK_)
    U, V = np.meshgrid(np.linspace(-.30, .30, 6), np.linspace(.145, -.145, 4))
    cloth(m, np.stack([U, 2.78 + V, 0 * U + .0462], -1), cell(16 + 7 * 512 + 16, 1648 + 50, 448, 200, 6, 4), 0, SHOW, out=A(0, 0, 1))
    m.tube([(0, 2.50, -.02), (0, 2.62, -.02)], .02, seg=12, **ALU_)
    m.tube([(.0, .9, -.09), (.1, .4, -.2), (.3, .02, -.5), (1.4, .01, -1.2)], .006, seg=8, bend=.2, **BLACK_)
    return m


P = {'Arch': arch(), 'Tent': tent(), 'Lights': lights(), **{f'Barrier{k}': barrier(k) for k in range(14)}, **{f'Board{k}': board(k) for k in range(7)}, **{f'Flag{k}': flag(k) for k in range(2)}}
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Import', 'Event')
os.makedirs(out, exist_ok=True)
write_glb(os.path.join(out, 'Event.glb'), P)
print({k: sum(len(t) for t in v.t) for k, v in P.items()})
