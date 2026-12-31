# Heads, hair, hats and hands. Head axes: middle between the ears, y up, face to -z, in metres.
from figure import *

X = lambda x: (np.abs(x) if isinstance(x, np.ndarray) else abs(x))


def mirror(p):
    q = p.copy()
    q[:, 0] = np.abs(q[:, 0])
    return q


class Face:
    """All about 0 for an average face: jaw (width), long (chin), nose, brow, cheek, lips, age 0..1, full (fat); woman 0..1."""
    def __init__(self, jaw=0., long=0., nose=0., nosew=0., brow=0., cheek=0., lips=0., age=.3, full=0., woman=0., skin=(.46, .27, .18), eye=(.10, .06, .03), hair=(.05, .03, .018), beard=0., stubble=0., browk=1.):
        self.__dict__.update({k: v for k, v in locals().items() if k != 'self'})

    def skull(self, p):
        """The face without eyes and ears; p already mirrored."""
        s = self
        w, j, lo = s.woman, s.jaw - .9 * s.woman, s.long - .5 * s.woman
        d = ell(p, (0, .030, .010), (.0755, .088, .098))
        d = smin(d, ell(p, (0, .004, -.030), (.0615 + .003 * s.full, .083, .064)), .03)
        d = smin(d, ell(p, (0, -.062 - lo * .004, -.036), (.0520 + .0065 * j + .006 * s.full, .046 + .004 * lo, .050)), .034)
        d = smin(d, stick(p, (.047 + .006 * j + .005 * s.full, -.058, .000), (.020 + .004 * j, -.099 - .006 * lo, -.066), .013 + .003 * s.full, .0125)[0], .026)       # jaw bone
        d = smin(d, ell(p, (0, -.101 - .007 * lo, -.0775), (.0195 + .004 * j, .0145, .0135)), .020)                                                    # chin
        d = smin(d, ell(p, (.0440, -.018, -.0640), (.0205 + .002 * s.cheek, .0175, .0180 + .002 * s.cheek)), .022)                                       # cheekbone
        d = smin(d, ell(p, (.030, -.036, -.0730), (.0190, .0190, .0150 + .003 * s.full)), .020)                                                       # cheek beside the nose
        if w:                                                                                                                                              # softer, no hollow under the cheekbone
            d = smin(d, ell(p, (.0330, -.0480, -.0500), (.0260, .0340, .0310 + .002 * s.full)), .022)
        d = smin(d, stick(p, (.011, .0225, -.0915), (.046, .0245, -.0760), .0085 + .0022 * (s.brow - w), .0075)[0], .016)                              # brow
        d = smin(d, ell(p, (0, .055, -.062), (.050, .038, .031)), .030)                                                                                # forehead
        d = smax(d, -ell(p, (.0325, .0025, -.1000), (.0185, .0118, .0165)), .014)                                                                         # eye socket
        d = smin(d, ell(p, (0, -.062, -.0775), (.0285, .0230, .0225)), .018)                                                                           # round the mouth
        n, nw = s.nose - .3 * w, s.nosew - .25 * w
        d = smin(d, chain(p, [(0, .020, -.0915), (0, -.004, -.1015 - .003 * n), (0, -.0275, -.1130 - .005 * n)], [.0062, .0068, .0088]), .010)
        d = smin(d, ell(p, (0, -.0310, -.1125 - .005 * n), (.0098 + .0012 * nw, .0085, .0092)), .006)
        d = smin(d, ell(p, (.0122 + .0025 * nw, -.0335, -.1005), (.0068 + .001 * nw, .0068, .0098)), .006)
        d = smax(d, -ell(p, (.0066 + .001 * nw, -.0400, -.1045), (.0036, .0030, .0052)), .003)                                                             # nostril
        l = .9 + .32 * s.lips + .15 * w
        arc = p.copy()
        arc[:, 2] -= 9.0 * p[:, 0] ** 2                                                                                                                 # lips follow the teeth
        arc[:, 1] += .0016 * np.sin(np.minimum(p[:, 0], .026) * 118) - .0018 * (p[:, 0] / .024) ** 2 * -.6
        d = smin(d, stick(arc, (0, -.0585, -.0985), (.0205, -.0605, -.0960), .0042 * l, .0012)[0], .005)
        d = smin(d, stick(arc, (0, -.0672, -.0970), (.0175, -.0650, -.0955), .0050 * l, .0012)[0], .005)
        d = smax(d, -stick(arc, (0, -.0625, -.1050), (.0235, -.0628, -.1030), .0009, .0007)[0], .0035)
        d = d + .0020 * np.exp(-(np.hypot(p[:, 0], (p[:, 1] + .0470) * .55) / .0042) ** 2) * (p[:, 2] < -.07)                                              # groove under the nose
        fold = stick(p, (.0165, -.036, -.0960), (.0295, -.0640, -.0800), .001, .001)[0]
        d = d + (.0011 + .0022 * s.age + .001 * s.full) * (1 - .6 * w) * np.exp(-(fold / .0040) ** 2)
        if s.age > .35:
            a = (s.age - .35) * (1 - .3 * w)
            f = (p[:, 2] < -.05) * ease(.050, .02, p[:, 0])
            for y in (.050, .061, .072):
                d = d + .0012 * a * np.exp(-((p[:, 1] - y - .0035 * np.sin(p[:, 0] * 60)) / .0020) ** 2) * f
            d = d + .0022 * a * np.exp(-(stick(p, (.020, -.0135, -.088), (.042, -.0115, -.078), .001, .001)[0] / .0036) ** 2)                               # under the eyes
            d = d + .0018 * a * np.exp(-(stick(p, (.0065, .016, -.100), (.0075, .030, -.099), .001, .001)[0] / .0022) ** 2)
        return d

    def lids(self, p):
        """Eyelids over the ball, open in the shape of an almond."""
        x, y = p[:, 0] - .0318, p[:, 1] - .0020
        top, low = .0052 - 26 * x * x + .05 * x, -.0042 + 22 * x * x + .05 * x
        opening = np.maximum(y - top, low - y)
        ball = np.linalg.norm(p - A(.0318, .0015, -.0780), axis=1)
        self.open_ = opening
        return smax(ball - .0142, -np.maximum(opening, ball - .02) * 1.0, .0012)

    def ear(self, p):
        q = p - A(.0745, -.006, .012)
        a = .32
        x, z = q[:, 0] * math.cos(a) - q[:, 2] * math.sin(a), q[:, 0] * math.sin(a) + q[:, 2] * math.cos(a)
        y = q[:, 1] - .18 * z
        r = np.hypot(z / .0168, y / (.0300 + .003 * self.age))
        d = np.maximum(np.abs(x - .0035) - .0028, (r - 1) * .017) - .0018
        rim = np.hypot((r - .90) * .017, x - .0060) - .0030
        d = smin(d, rim, .003)
        d = smin(d, np.linalg.norm(q - A(.001, -.0270, -.006), axis=1) - .0062, .006)
        return smax(d, -ell(np.stack([x, y, z], -1), (.0085, -.003, -.002), (.0070, .0120, .0070)), .003)

    def neck(self, p):
        w = .0525 - .0095 * self.woman + .005 * self.full + .0025 * self.jaw
        d = stick(p, (0, -.055, .018), (0, -.205, .050), w * .95, w * 1.05)[0]
        d = smin(d, stick(p, (.052, -.045, .014), (.012, -.200, -.012), .0090, .0080)[0], .016)
        if self.woman < .5:
            d = smin(d, ell(p, (0, -.135, -.026), (.010, .012, .011)), .012)
        return d

    def solid(self, p):
        p = mirror(p)
        d = smin(self.skull(p), self.neck(p), .024)
        d = smin(d, self.lids(p), .004)
        return smin(d, self.ear(p), .006)


def head(m, F, put, step=.0024):
    """The bare head with painted skin, eyes and brows. put: function that moves points and normals from head axes into place."""
    lo, hi = A(-.096, -.215, -.130), A(.096, .125, .125)
    V, T = nets(F.solid, lo, hi, step)
    V = even(F.solid, V, T, 2)
    keep = V[T].mean(1)[:, 1] > -.205
    V, T = tidy(V, T[keep])
    N = grad(F.solid, V, .0010)
    p = mirror(V)
    skin = np.array(F.skin)
    lum = skin @ A(.3, .6, .1)
    c = np.repeat(skin[None], len(V), 0)
    red = np.zeros(len(V))
    red += .55 * np.exp(-(np.linalg.norm((p - A(.042, -.026, -.075)) / A(1, .9, 1), axis=1) / .021) ** 2)
    red += .60 * np.exp(-(np.linalg.norm(p - A(0, -.032, -.114), axis=1) / .013) ** 2)
    red += .55 * ease(.070, .080, p[:, 0]) * (p[:, 1] < .035)
    red += .25 * np.exp(-(np.linalg.norm(p - A(0, -.103, -.09), axis=1) / .014) ** 2)
    c *= 1 + red[:, None] * (A(.13, -.13, -.16) * (1.25 if lum > .2 else .6))
    c *= (1 + .05 * patchy(V, .030, 3) + .03 * patchy(V, .012, 4))[:, None]
    sock = np.exp(-(np.linalg.norm((p - A(.031, .003, -.084)) / A(1.35, 1, 1), axis=1) / .0135) ** 2)
    c *= 1 - sock[:, None] * (A(.10, .15, .13) * (.8 + .5 * F.age))
    y, x, z = V[:, 1], p[:, 0], V[:, 2]
    # lips
    arcy = y + .0016 * np.sin(np.minimum(x, .026) * 118)
    lip = ease(1.25, .85, np.hypot(x / .0235, (arcy + .0630) / (.0085 * (1 + .25 * F.lips + .1 * F.woman)))) * (z < -.085)
    tone = skin * (A(.86, .56, .54) if lum > .13 else A(.95, .66, .68)) * (1 - .1 * F.woman)
    c += (tone - c) * (lip * (.62 + .25 * F.woman))[:, None]
    c *= 1 - .55 * (np.exp(-((arcy + .0627) / .0013) ** 2) * (x < .0235) * (z < -.085))[:, None]
    # brows and the shade of a shaved chin
    hair = np.array(F.hair)
    by = .0268 + .10 * np.minimum(x - .012, .018) - .25 * np.maximum(x - .034, 0)
    brow = ease(1.15, .55, np.abs(y - by) / (.0043 * (1 - .35 * F.woman) * (1 - .4 * ease(.030, .050, x)))) * ease(.0075, .0125, x) * ease(.0530, .0465, x) * (z < -.055)
    c += (hair * .9 + skin * .10 - c) * (brow * .82 * F.browk)[:, None]
    zone = ease(-.018, -.050, y + .55 * (z + .03) * (z > -.06)) * ease(.015, -.012, z) * ease(-.128, -.112, y)
    mouth = np.hypot(x / .027, (y + .063) / .0125)
    zone = zone * ease(.92, 1.12, mouth) * (1 - ease(.030, .012, x) * ease(-.050, -.042, y)) * (1 - np.exp(-(np.linalg.norm(p - A(.040, -.028, -.074), axis=1) / .020) ** 2))
    if F.stubble:
        c += (hair * .55 + skin * .35 - c) * (zone * F.stubble)[:, None]
    F.beardzone = lambda q: beard_mask(q)
    rough = np.where(lip > .4, .42, .56) - .06 * np.exp(-(np.linalg.norm(p - A(0, 0, -.10), axis=1) / .03) ** 2)
    # opening of the eye: the lid's edge is dark, lashes
    op = F.lids(p) * 0 + F.open_
    near = np.linalg.norm(p - A(.0318, .0015, -.0780), axis=1) < .019
    lash = near & (op > -.0004) & (op < .0013) & (p[:, 1] > -.0005)
    c[lash] *= .38 if F.woman < .5 else .22
    m.add(*put(V, N), T, col=c, mat=np.stack([rough, 0 * rough + SKIN, 0 * rough], -1))
    # eyeballs
    look_ = unit(A(0, -.02, -1))
    for e in (-1, 1):
        o = A(e * .0318, .0015, -.0780)
        a, b = np.meshgrid(np.linspace(0, math.pi * .62, 26), np.linspace(0, 2 * math.pi, 33)[:-1], indexing='ij')
        P = np.stack([np.sin(a) * np.cos(b), np.sin(a) * np.sin(b), -np.cos(a)], -1)
        P = P @ swing((0, 0, -1), look_).T
        ang = a
        col = np.where((ang < .19)[..., None], A(.004, .004, .004), np.where((ang < .50)[..., None], np.array(F.eye), A(.40, .36, .33)))
        col = np.where(((ang > .44) & (ang < .52))[..., None], np.array(F.eye) * .3, col)
        s = Mesh()
        s.grid(P * .0127, closed_u=True, out=P.reshape(-1, 3), col=col, mat=(.10, SKIN, 0))
        v, n, cc, mm, ee, tt = s.data()
        m.add(*put(v + o, n), tt, col=cc[:, :3], mat=(.10, SKIN, 0))


SKIN, SHELL, TRIM, LEGS, HAT, STILL, TAPE = 1, 2, 3, 4, 5, 0, 6       # whose colour it is: own skin, jacket, its second colour, trousers, hat; still: as painted


def beard_mask(p):
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    zone = ease(-.012, -.034, y + .50 * (z + .02) * (z > -.07)) * ease(.012, -.004, z) * ease(-.134, -.114, y - .30 * np.maximum(z + .06, 0))
    mouth = np.hypot(x / .0265, (y + .0635) / .0105)
    return zone * ease(.92, 1.10, mouth) * (1 - ease(.024, .010, x) * ease(-.040, -.034, y)) * (1 - np.exp(-(np.linalg.norm((np.stack([x, y, z], -1) - A(.040, -.022, -.074)) / A(1, 1.1, 1), axis=1) / .021) ** 2))


def hairline(p, back=0., side=0.):
    """Above 0 where hair grows. back: how far the forehead has moved up."""
    x, y, z = np.abs(p[:, 0]), p[:, 1], p[:, 2]
    # forehead, temple, a short piece before the ear, round the ear, down to the nape
    line = np.interp(z, [-.12, -.075, -.052, -.036, -.022, -.012, -.004, .006, .020, .034, .046, .060, .12],
                     [.068 + back * .034, .064 + back * .040, .056 + back * .030, .036 + back * .02, .010, -.018 + side, -.014 + side, .012, .024, .012, -.030, -.070 + side, -.092 + side])
    line = line + .006 * np.cos(np.minimum(x, .05) * 90) * (.6 if back > .2 else .15) * (z < -.05)
    return y - line + .0016 * np.sin(p[:, 0] * 420 + 5 * np.sin(p[:, 2] * 110)) + .0010 * np.sin(p[:, 2] * 500)


def strands(p, flow, fine=1.):
    """Grooves that run along the direction the hair is combed in."""
    a = flow
    return .5 * np.sin(a * 520 * fine + 3 * np.sin(a * 60)) + .3 * np.sin(a * 1130 * fine + 1.3) + .5 * np.sin(a * 170 * fine + .7)


def hair(m, F, put, style, col, thick=.010, back=0., step=.0026, under=None):
    """style: crop, short, side, bob, long, tail, bun, curls, bald (a ring of hair)."""
    base = F.solid
    x_ = lambda p: np.abs(p[:, 0])

    def flow(p):
        if style in ('long', 'bob', 'tail', 'bun'):
            part = p[:, 0] + .012
            if style in ('tail', 'bun'):
                return np.arctan2(p[:, 1] - .02, np.abs(p[:, 0]) + .001) * .06
            return np.arctan2(p[:, 2] - .01, np.abs(part) + .03) * .08
        if style == 'side':
            return (p[:, 2] + p[:, 0] * .35) * 1.0
        return p[:, 0] * .8 + .2 * p[:, 1]

    def shape(p):
        d = base(p)
        line = hairline(p, back, .022 if style in ('crop', 'short') else 0)
        top = ease(-.02, .09, p[:, 1])
        t = {'crop': .0040, 'short': .0035 + thick * .85 * top ** 1.3, 'side': thick * (.45 + 1.0 * top), 'bald': .006, 'curls': thick * 1.9}.get(style, thick * (.7 + .45 * top))
        if style == 'side':
            t = t + .006 * np.exp(-((p[:, 0] - .02) / .035) ** 2) * ease(-.02, -.08, p[:, 2])
        if style == 'bald':
            line = np.minimum(line, .035 - p[:, 1] + .02 * ease(.02, .08, p[:, 2]))
        on = ease(-.0008, .010 if style == 'crop' else .034, line) ** .8
        d = d - t * on - (np.where(on > 0, 0, -.004))
        g = strands(p, flow(p))
        amp = {'crop': .0003, 'curls': 0}.get(style, .0011)
        d = d - amp * g * ease(.002, .016, line)
        if style == 'curls':
            q = p * 95
            d = d - .0040 * on * (np.sin(q[:, 0] + 2 * np.sin(q[:, 1])) * np.sin(q[:, 1] + 2 * np.sin(q[:, 2])) * np.sin(q[:, 2] + 2 * np.sin(q[:, 0])))
        if style in ('long', 'bob'):
            # one curtain round the head from cheek to cheek, open in front; long hair spreads over the shoulders
            end = -.112 if style == 'bob' else -.215
            y = p[:, 1]
            low = np.clip(-(y - .02) / .22, 0, 1)
            wide = .0815 + (.012 * np.sin(np.clip(low * 2.2, 0, 1.4)) if style == 'bob' else .010 * np.sin(low * 3) + .012 * low)
            deep = .092 + (0 if style == 'bob' else -.006 * low)
            a = np.arctan2(p[:, 0], p[:, 2] - .008)
            wave = .0035 * np.sin(a * 5 + y * 22) * low
            r = np.hypot(p[:, 0] / wide, (p[:, 2] - .008) / deep)
            c = (r - 1) * .082 - wave
            c = np.maximum(c, -c - .020)
            c = np.maximum(np.maximum(c, y - .055), end + .012 * np.sin(a * 9) + .02 * np.abs(p[:, 0]) / .08 - y)
            open_ = -.020 - .010 * low - p[:, 2]                    # the edge beside the face
            c = smax(c, open_ + .004 * np.sin(y * 60), .010)
            d = smin(d, c - .0014 * strands(p, a * .075 + .004 * np.sin(y * 30)), .014)
        if style == 'tail':
            c = chain(p, [(0, .030, .098), (0, .018, .135), (0, -.045, .148), (0, -.125, .128)], [.012, .022, .021, .009], .01)
            d = smin(d, c - .0013 * strands(p, np.arctan2(p[:, 0], p[:, 2] - .11) * .03), .004)
        if style == 'bun':
            c = ell(p, (0, .062, .108), (.031, .029, .027))
            d = smin(d, c - .0015 * np.sin(np.arctan2(p[:, 0], p[:, 1] - .062) * 3 + np.linalg.norm(p - A(0, .062, .108), axis=1) * 500), .005)
        return d
    lo, hi = A(-.115, -.265, -.135), A(.115, .150, .175)
    V, T = nets(shape, lo, hi, step)
    M_ = V[T].mean(1)
    keep = shape(M_) < base(M_) - .0012
    if under is not None:        # what a hat covers is left out
        keep &= under(M_)
    V, T = tidy(V, T[keep])
    if not len(T):
        return
    N = grad(shape, V, .0011)
    c = np.repeat(np.array(col)[None], len(V), 0) * (1 + .30 * strands(V, flow(V), 1.3) + .12 * patchy(V, .05, 8))[:, None].clip(.35, 1.9)
    if style == 'crop':
        c = c * .75 + np.array(F.skin) * .10
    if style != 'curls':         # thin at the edge, where the skin shows between the hairs
        thin = ease(.013, .001, hairline(V, back, .022 if style in ('crop', 'short') else 0)) * (V[:, 1] > -.03)
        if style == 'short':       # cut close at the sides
            thin = np.maximum(thin, .62 * ease(.052, .018, V[:, 1]) * ease(.03, .06, np.abs(V[:, 0])))
        c = c + (np.array(F.skin) * .6 - c) * (.55 * thin)[:, None]
    m.add(*put(V, N), T, col=c, mat=(.66, SKIN, 0))


def beard(m, F, put, col, thick=.010, step=.0026):
    base = F.solid

    def shape(p):
        on = beard_mask(p)
        a = np.arctan2(p[:, 0], -p[:, 2] + .02)
        g = np.sin(a * 62 + 1.5 * np.sin(p[:, 1] * 90 + a * 9)) + .7 * np.sin(a * 117 + 2 * np.sin(p[:, 1] * 130))
        return base(p) - thick * on ** 1.4 * (.55 + .9 * ease(-.060, -.108, p[:, 1]) * ease(.06, .02, np.abs(p[:, 0]))) - .0006 * g * on + np.where(on > 0, 0, .004)
    V, T = nets(shape, A(-.09, -.150, -.125), A(.09, .0, .02), step)
    M_ = V[T].mean(1)
    V, T = tidy(V, T[shape(M_) < base(M_) - .0011])
    N = grad(shape, V, .0012)
    m.add(*put(V, N), T, col=np.repeat(np.array(col)[None], len(V), 0) * (1 + .14 * patchy(V, .035, 5))[:, None].clip(.5, 1.6), mat=(.75, SKIN, 0))


def beanie(m, F, put, thick=.0075, low=.030, cuff=.040, pom=False, slouch=.012):
    base = F.solid
    lean = lambda p: p[:, 1] - low - .16 * p[:, 2] * -1 + 0 * p[:, 0]
    plane = lambda p: p[:, 1] + .30 * (p[:, 2] + .02) - low + .010 * ease(.05, .08, np.abs(p[:, 0]))

    def shape(p):
        a = np.arctan2(p[:, 0], p[:, 2] - .008)
        c = ell(p, (0, .036 + slouch * .5, .010 + slouch), (.0790, .0890 + slouch, .1010 + slouch * .3))
        d = np.minimum(base(np.stack([p[:, 0], p[:, 1], p[:, 2]], -1) * A(1, 1, 1)) - .003, c) - thick * .6
        h = plane(p)
        d = d - .0042 * ease(cuff + .002, cuff - .002, h) - .0008 * np.cos(a * 58) * ease(.125, .06, p[:, 1])
        d = d - .0022 * np.exp(-((h - cuff - .012) / .010) ** 2) * np.sin(a * 5 + 1) - .0025 * ease(.06, .10, p[:, 1]) * np.sin(a * 7 + 3 * np.sin(a * 2))
        return smax(d, -h, .004)
    V, T = nets(shape, A(-.105, -.06, -.13), A(.105, .165, .14), .0028)
    T = T[(plane(V[T].mean(1)) > .0008) | (shape(V[T].mean(1)) < 9)]
    N = grad(shape, V, .0012)
    m.add(*put(V, N), T, col=(.9, .9, .9), mat=(.95, HAT, 0))
    if pom:
        ball = lambda p: np.linalg.norm(p - A(0, .150, .022), axis=1) - .026 - .003 * np.sin(p[:, 0] * 400) * np.sin(p[:, 1] * 380 + 1) * np.sin(p[:, 2] * 410)
        V, T = nets(ball, A(-.04, .11, -.02), A(.04, .19, .06), .003)
        m.add(*put(V, grad(ball, V, .001)), T, col=(.9, .9, .9), mat=(.95, HAT, 0))
    return lambda q: plane(q) < .004


def cap(m, F, put, low=.040, bill=.070, turn=0.):
    plane = lambda p: p[:, 1] + .10 * (p[:, 2] + .02) - low

    def dome(p):
        a = np.arctan2(p[:, 0], p[:, 2] - .010)
        d = ell(p, (0, .036, .008), (.0815, .0935, .1045)) - .0022
        d = np.where(p[:, 2] < 0, smin(d, ell(p, (0, .052, -.045), (.060, .055, .052)), .02), d)
        seam = np.abs(np.sin(a * 3)) * np.hypot(p[:, 0], p[:, 2] - .010) / 3
        d = d + .0007 * np.exp(-(seam / .0014) ** 2)
        d = np.maximum(d, -d - .006)
        return smax(d, -plane(p), .002)
    V, T = nets(dome, A(-.10, .01, -.13), A(.10, .150, .14), .0026)
    m.add(*put(V, grad(dome, V, .001)), T, col=(.9, .9, .9), mat=(.86, HAT, 0))
    # the peak: curved from side to side, falling a little
    u, v = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(0, 1, 14))
    an = u * 1.02
    rx, rz = .0800, .0985
    ex, ez = np.sin(an) * rx, -np.cos(an) * rz + .005
    out = bill * np.sqrt(np.maximum(1 - (np.abs(u)) ** 2.6, 0))
    P = np.stack([ex + np.sin(an) * out * v * .12, low + .0105 - .10 * (ez + .02) - .13 * out * v - 3.2 * ex ** 2 * (.35 + v * .65) + .004, ez - out * v], -1)
    for off, c in ((.0016, .9), (-.0016, .55)):
        s = Mesh()
        s.grid(P + A(0, off, 0), out=A(0, 1 if off > 0 else -1, 0), col=(c, c, c), mat=(.86, HAT, 0))
        q = s.data()
        m.add(*put(q[0], q[1]), q[5], col=(c, c, c), mat=(.86, HAT, 0))
    s = Mesh()
    s.tube(P[-1][::1], .0021, seg=8, col=(.85, .85, .85), mat=(.86, HAT, 0))
    s.lathe([(-.002, .0058), (.0015, .0052), (.0030, .003), (.0033, .0003)], 'y', (0, .1295, .008), 16, col=(.8, .8, .8), mat=(.8, HAT, 0))
    q = s.data()
    m.add(*put(q[0], q[1]), q[5], col=q[2][:, :3], mat=(.86, HAT, 0))
    return lambda q: plane(q) < .003


def glasses(m, F, put, dark=True):
    s = Mesh()
    for e in (-1, 1):
        t = np.linspace(0, 2 * math.pi, 33)[:-1]
        ring = np.stack([e * .0325 + .0235 * np.cos(t) * (1 + .06 * np.cos(2 * t)), .0005 + .0175 * np.sin(t), -.1010 + 6.5 * (.0325 + .0235 * np.cos(t) * e * e) ** 2 * 1.0], -1)
        ring[:, 2] = -.1035 + 6.0 * ring[:, 0] ** 2
        s.tube(ring, .0016, closed=True, seg=8, col=(.010, .010, .011), mat=(.35, STILL, 0))
        if dark:
            mid = ring.mean(0) + A(0, 0, -.001)
            n = np.repeat(unit(A(e * .35, 0, -1))[None], 33, 0) + np.vstack([(ring - mid) * 9, [[0, 0, 0]]])
            s.add(np.vstack([ring, mid]), n, [[i, (i + 1) % 32, 32] for i in range(32)], col=(.008, .009, .010), mat=(.08, STILL, 0))
        s.tube([(e * .0555, .006, -.0850), (e * .0720, .007, -.045), (e * .0775, .006, .004), (e * .0765, -.012, .020)], .0015, seg=6, col=(.010, .010, .011), mat=(.35, STILL, 0))
    s.tube([(-.010, .003, -.1040), (0, .005, -.1055), (.010, .003, -.1040)], .0015, seg=6, col=(.010, .010, .011), mat=(.35, STILL, 0))
    q = s.data()
    m.add(*put(q[0], q[1]), q[5], col=q[2][:, :3], mat=q[3])


# ---- hands: right hand, wrist at 0, fingers along +y, back of the hand to +z, thumb at -x

GRIPS = dict(  # bend of the three joints for index..little finger, thumb: (points towards, bend), spread
    rest=([(.35, .45, .25), (.42, .55, .30), (.50, .60, .32), (.58, .62, .35)], ((-.55, .72, -.42), .35), .05),
    flat=([(.08, .10, .05), (.05, .08, .05), (.06, .10, .06), (.10, .14, .08)], ((-.62, .75, -.12), .15), .05),
    point=([(.02, .06, .03), (1.35, 1.5, .8), (1.45, 1.5, .8), (1.5, 1.5, .8)], ((.05, .72, -.70), .70), .02),
    fist=([(1.40, 1.55, .85), (1.45, 1.55, .85), (1.45, 1.55, .85), (1.45, 1.5, .8)], ((.15, .60, -.78), .9), .0),
    hold=([(.75, .95, .50), (.80, .95, .50), (.85, .95, .50), (.90, .95, .5)], ((-.05, .55, -.85), .45), .02),
    phone=([(.55, .75, .55), (.60, .80, .55), (.65, .80, .55), (.75, .85, .55)], ((-.25, .85, -.50), .20), .03),
    tuck=([(.30, .40, .2), (.30, .40, .2), (.32, .42, .2), (.36, .45, .2)], ((-.45, .80, -.25), .3), .02))


def hand(m, put, grip, skin, big=1.0, left=False, glove=None, step=.0026, sleeve=.05):
    curls, (tdir, tbend), spread = GRIPS[grip]
    k = big
    base = [A(-.0290, .0900, .0), A(-.0095, .0945, .0025), A(.0105, .0905, .0015), A(.0285, .0820, -.0020)]
    lens = [(.041, .025, .021), (.045, .028, .022), (.041, .027, .021), (.032, .020, .019)]
    rad = [.0088, .0090, .0085, .0076]
    fat = .0016 if glove else 0
    fingers = []
    for i in range(4):
        q, a, pts = base[i].copy(), 0.0, [base[i].copy()]
        side = (i - 1.4) * spread
        for L, c in zip(lens[i], curls[i]):
            a += c
            q = q + A(math.sin(side) * math.cos(a), math.cos(a) * math.cos(side), -math.sin(a)) * L
            pts.append(q.copy())
        fingers.append((pts, rad[i] + fat))
    t0 = A(-.022, .020, -.010)
    d = unit(np.array(tdir, float))
    in_ = unit(np.cross(np.cross(d, A(.6, .3, -.75)), d))
    t1 = t0 + d * .044
    t2 = t1 + unit(d * math.cos(tbend) + in_ * math.sin(tbend)) * .033
    t3 = t2 + unit(d * math.cos(tbend * 1.9) + in_ * math.sin(tbend * 1.9)) * .026

    def f(p):
        d = np.full(len(p), 9.)
        for pts, r in fingers:
            q = chain(p, pts, [r, r * .96, r * .88, r * .78])
            for j in (1, 2):
                q = q - .0008 * np.exp(-(np.linalg.norm(p - pts[j] - A(0, 0, .004), axis=1) / .006) ** 2)
            d = smin(d, q, .0022)
        palm = np.full(len(p), 9.)
        for (pts, r), w in zip(fingers, (-.018, -.006, .007, .019)):
            palm = smin(palm, stick(p, A(w, .012, -.001), pts[0], .0125 + fat, .0108 + fat)[0], .012)
        d = smin(d, palm, .006)
        th = chain(p, [t0, t1, t2, t3], [.0150 + fat, .0108 + fat, .0098 + fat, .0080 + fat])
        d = smin(d, th, .010)
        q = p * A(.78, 1, 1)
        d = smin(d, stick(q, (0, .014, 0), (0, -sleeve, 0), .0200 + fat, .0225 + fat)[0], .014)
        return d
    lo, hi = A(-.110, -sleeve - .01, -.125), A(.060, .210, .040)
    V, T = nets(f, lo, hi, step)
    keep = V[T].mean(1)[:, 1] > -sleeve
    V, T = tidy(V, T[keep])
    N = grad(f, V, .0009)
    col = np.array(glove if glove else skin)
    c = np.repeat(col[None], len(V), 0)
    if not glove:
        for (pts, r) in fingers:
            for j in (0, 1, 2):
                w = np.exp(-(np.linalg.norm(V - pts[j], axis=1) / .009) ** 2)
                c *= 1 + w[:, None] * A(.10, -.12, -.14)
            tip = pts[3] + A(0, 0, 0)
            c *= 1 + np.exp(-(np.linalg.norm(V - tip, axis=1) / .010) ** 2)[:, None] * A(.08, -.12, -.12)
        c *= (1 + .05 * patchy(V, .02, 6))[:, None]
    flip = A(-1, 1, 1) if left else A(1, 1, 1)
    m.add(*put(V * flip * k, N * flip), T, col=c, mat=(.92 if glove else .58, STILL if glove else SKIN, 0))
    grip_at = np.mean([q[0][2] for q in fingers[:3]], 0) * .5 + t2 * .5
    return grip_at * flip * k
