# Puts one person together: body in a pose, clothes with seams and hems, shoes, hands, head, and what they carry.
# Every point also gets how much it follows the movements of the game: chest, head, left and right forearm (or whole arm).
from head import *
import props

GREY = (.9, .9, .9)
SIDE, BEND = math.radians(18), math.radians(40)


class Person:
    def __init__(self, **k):
        self.k = k
        self.B = Body(k.get('tall', 1.78), k.get('wide', 1.), k.get('stout', 1.), k.get('belly', 0.), k.get('woman', 0.), k['pose'])
        self.s = self.B.s
        self.B.at(1)
        self.m, self.w = Mesh(), []
        self.face = k['face']
        self.seed = k.get('seed', 1)

    # ---- adding things

    def weigh(self, w):
        """Weights for everything added since the last call: one row for all, or one for each point."""
        n = self.m.count - sum(map(len, self.w))
        self.w.append(np.broadcast_to(np.asarray(w, float), (n, 4)).copy())

    def spine(self, V):
        """How much points on the trunk follow a turn of the chest."""
        t = self.B.along(V)[0] / self.s
        return ease(.02, .36, t)

    def arms(self, V, i, sit):
        """Weights on arm i: the chest carries it, but a hand that rests on something stays."""
        B = self.B
        d1, t1 = stick(V, B.J[i], B.elbow[i], .05, .05)
        d2, t2 = stick(V, B.elbow[i], B.hands[i], .05, .05)
        up = t1 * .5 * (d1 < d2) + (.5 + t2 * .5) * (d2 <= d1)
        fore = (d2 <= d1) * ease(-.03, .10, t2 * B.fore) + (d1 < d2) * 0
        return 1 - sit * ease(.15, 1.0, up), fore

    # ---- clothes

    def finish(self, q, zones, thick=.0030, fold=.028):
        """Smooth sheet, coloured by zone, with turned-in edges. zones(V0, u, lab, V) -> list of (field, ...), painter."""
        e, _, _ = edges(q.T)
        deg = np.maximum(np.bincount(e.ravel(), minlength=len(q.x)), 1)[:, None]
        for _ in range(6):                            # a point that the solver could not free from between arm and body
            s = np.stack([np.bincount(e[:, 0], q.x[e[:, 1], k], len(q.x)) + np.bincount(e[:, 1], q.x[e[:, 0], k], len(q.x)) for k in range(3)], -1) / deg
            q.x = np.where((np.linalg.norm(q.x - s, axis=1) > .016)[:, None], s, q.x)
        V, T, V0, w, u, lab = loop(q.x, q.T, q.V0, q.w, getattr(q, 'u', q.t0 * 0), q.lab.astype(float))
        for _ in range(1):                            # one more pass of smoothing where the solver left ripples of one cell
            e, _, cnt = edges(T)
            deg = np.bincount(e.ravel(), minlength=len(V))[:, None]
            s = np.stack([np.bincount(e[:, 0], V[e[:, 1], k], len(V)) + np.bincount(e[:, 1], V[e[:, 0], k], len(V)) for k in range(3)], -1) / deg
            rim = np.zeros(len(V), bool)
            rim[e[cnt == 1]] = True
            V = np.where(rim[:, None], V, V + (s - V) * .35)
        if isinstance(q, Trousers) and hasattr(self, 'q'):       # nothing under the jacket that could poke through it
            T = T[V0[T].mean(1)[:, 1] < self.q.hem + .055 * self.s]
            V, T, V0, w, u, lab = tidy(V, T, V0, w, u, lab)
            V = self.under(V, T)
        fields, painter = zones
        V, T, V0, w, u, lab = split(V, T, fields, V0, w, u, lab)
        N = normals(V, T)
        zone, looks, lift = painter(V0, u, lab, V, T)
        V = V + N * lift[:, None]
        N = normals(V, T)
        for z in np.unique(zone):
            t = T[zone == z]
            i, j = np.unique(t, return_inverse=True)
            self.m.add(V[i], N[i], j.reshape(-1, 3), **looks[int(z)])
            self.weigh(self.clothweights(q, V[i], V0[i], w[i], lab[i]))
        rims = loops(T)
        for r in rims:      # the edge has thickness and turns inside
            a = V[r]
            t = unit(np.roll(a, -1, 0) - np.roll(a, 1, 0))
            n = N[r]
            b = np.cross(t, n)
            mid = a.mean(0)
            inside = np.zeros_like(a)
            # towards the cloth: mean of neighbours that are not on the rim
            nb = np.zeros((len(V), 3))
            c = np.zeros(len(V))
            for x, y in ((0, 1), (1, 2), (2, 0), (1, 0), (2, 1), (0, 2)):
                np.add.at(nb, T[:, x], V[T[:, y]])
                np.add.at(c, T[:, x], 1)
            inside = nb[r] / c[r][:, None] - a
            b *= np.sign((b * inside).sum(1).mean())
            fold_ = .008 if isinstance(q, Top) and V0[r][:, 1].mean() > 1.25 * self.s and np.abs(V0[r][:, 0].mean()) < .1 else fold       # the neck curves too much for a wide one
            rows = [a, a - n * thick * .4 - b * .0012, a - n * thick, a - n * thick + b * fold_]
            z0 = zone[np.isin(T, r).any(1)]
            look = looks[int(np.bincount(z0).argmax())]
            self.m.grid(np.stack(rows), closed_u=True, out=np.stack([-b, -b - n, -n - b, -n]).reshape(-1, 3), **look)
            k = np.tile(np.arange(len(r)), 4)
            self.weigh(self.clothweights(q, V[r][k], V0[r][k], w[r][k], lab[r][k]))
        q.final = (V, T, N, V0, u, lab)
        return rims

    def under(self, V, T, gap=.010):
        """Presses the top of the trousers in until it lies inside the jacket."""
        J, _, N, J0, _, lab = self.q.final
        k = (lab < .5) & (J0[:, 1] < self.q.hem + .16 * self.s)
        J, N = J[k], N[k]
        i = np.nonzero(V[:, 1] > J[:, 1].min() - .02)[0]
        e, _, _ = edges(T)
        deg = np.bincount(e.ravel(), minlength=len(V))[:, None]
        for _ in range(3):
            move = np.zeros_like(V)
            for a in range(0, len(i), 400):
                q = V[i[a:a + 400]]
                d = ((q[:, None] - J[None]) ** 2).sum(2)
                j = d.argmin(1)
                h = ((q - J[j]) * N[j]).sum(1)
                on = (d.min(1) < .07 ** 2) * ease(J[j, 1] * 0 - .02, .0, q[:, 1] - J[j, 1])
                move[i[a:a + 400]] = -N[j] * (np.maximum(h + gap, 0) * on)[:, None]
            for _ in range(2):          # neighbours come along, so that no step shows
                s = np.stack([np.bincount(e[:, 0], move[e[:, 1], k_], len(V)) + np.bincount(e[:, 1], move[e[:, 0], k_], len(V)) for k_ in range(3)], -1) / np.maximum(deg, 1)
                move = np.where((np.linalg.norm(move, axis=1) < np.linalg.norm(s, axis=1))[:, None], s, move)
            V = V + move
        return V

    def clothweights(self, q, V, V0, w, lab):
        if isinstance(q, Trousers):
            return np.zeros((len(V), 4))
        out = np.zeros((len(V), 4))
        hip = self.B.zero['S'][0][1] + .17 * self.s
        chest = ease(hip + .02 * self.s, hip + .36 * self.s, V0[:, 1])
        arm = w.sum(1)
        for i in range(2):
            on = ease(0, 1, (w[:, 2 * i] + w[:, 2 * i + 1]))
            a, f = self.arms(V, i, self.k['pose'].get('sit', (0, 0))[i])
            chest = chest + (a - chest) * on
            out[:, 2 + i] = f * on
        out[:, 0] = chest
        return out

    def top(self, kind='rain', trim='plain', pockets=True, **fit):
        B, s = self.B, self.s
        q = self.q = Top(B, seed=self.seed, tucked=[g is None for g in self.k['pose'].get('grip', (1, 1))], **fit)
        H, yoke = q.hem, B.zero['S'][0][1] + (.17 + .375) * s
        zipw = .0045 if kind != 'sweat' else 0
        front = lambda V0: V0[:, 2] < 0
        far = lambda V0, d: np.where(front(V0), d, .05)
        fields = []
        band = {'fleece': .022, 'sweat': .055, 'puff': .012}.get(kind, .020) * s
        fields.append(lambda V, V0, w, u, lab: V0[:, 1] - H - band)
        cuffu = B.up + B.fore - (.050 if kind == 'sweat' else .040) * s
        fields.append(lambda V, V0, w, u, lab: np.where(lab > .5, u - cuffu, -1))
        if zipw:
            fields += [lambda V, V0, w, u, lab, e=e: far(V0, V0[:, 0] + e) for e in (-zipw, zipw, -.021, .021)]
        px0, py0, px1, py1 = .105 * s, H + .17 * s, .150 * s, H + .045 * s
        if kind == 'sweat':
            px0, py0, px1, py1 = .080 * s, H + .20 * s, .140 * s, H + .10 * s

        def pocket(V0):
            a, b, p = A(px0, py0), A(px1, py1), np.stack([np.abs(V0[:, 0]), V0[:, 1]], -1)
            d = b - a
            t = np.clip((p - a) @ d / (d @ d), 0, 1)
            return np.where(front(V0), np.linalg.norm(p - a - t[:, None] * d, axis=1), .05)
        if pockets:
            fields.append(lambda V, V0, w, u, lab: pocket(V0) - .0035)
            fields.append(lambda V, V0, w, u, lab: pocket(V0) - .0110)
        slope = lambda V0: V0[:, 1] - yoke + (.035 * s if trim == 'yoke' else 0) - .12 * np.abs(V0[:, 0])
        if trim == 'yoke':
            fields += [lambda V, V0, w, u, lab: np.where(lab < .5, slope(V0), .10 * s - u)]
        if trim == 'sides':
            fields += [lambda V, V0, w, u, lab: np.where(lab < .5, np.abs(V0[:, 0]) - .118 * s + .10 * (V0[:, 1] - H) * 0, -.05)]
        if trim == 'sleeves':
            fields += [lambda V, V0, w, u, lab: np.where(lab > .5, u - .015 * s, -.05)]

        def painter(V0, u, lab, V, T):
            c = V0[T].mean(1)
            uu, ll = u[T].mean(1), lab[T].mean(1)
            z = np.zeros(len(T), int)
            torso = ll < .5
            if trim == 'yoke':
                z[torso & (slope(c) > 0)] = 1
                z[~torso & (uu < .10 * s)] = 1
            if trim == 'sides':
                z[torso & (np.abs(c[:, 0]) > .118 * s)] = 1
            if trim == 'sleeves':
                z[~torso & (uu > .015 * s)] = 1
            if zipw:
                z[torso & front(c) & (np.abs(c[:, 0]) < zipw)] = 2
            if pockets:
                z[torso & (pocket(c) < .0035)] = 2
            if kind == 'sweat':
                z[(torso & (c[:, 1] < H + band)) | (~torso & (uu > cuffu))] = 3
            lift = np.zeros(len(V))
            tor = lab < .5
            groove = lambda d, wd, dp: dp * np.exp(-(d / wd) ** 2)
            h = V0[:, 1] - H
            lift -= np.where(tor, groove(h - band, .0035, .0022), 0)
            lift += np.where(tor, .0010 * ease(band, band * .8, h), 0)
            lift -= np.where(lab > .5, groove(u - cuffu, .0035, .0022), 0)
            lift -= np.where(lab > .5, groove(u - .022 * s, .0045, .0024), 0)          # armhole seam
            lift -= np.where(tor, groove(slope(V0), .0040, .0018), 0) * (kind != 'sweat')
            if zipw:
                x = np.abs(V0[:, 0])
                lift += far(V0, .05 * 0 + ease(.024, .018, x) * .0022 - ease(.0060, .0030, x) * .0020) * (V0[:, 2] < 0) * tor
            if pockets:
                p = pocket(V0)
                lift += tor * (.0026 * ease(.0125, .0095, p) - .0040 * ease(.0045, .0020, p))
            if kind == 'puff':        # quilted in bands
                r = np.where(tor, V0[:, 1] - H, u + .02) / (.062 * s)
                q_ = np.abs(np.sin(math.pi * r))
                lift += (.0125 * q_ ** .55 - .004) * np.where(tor, 1, ease(cuffu, cuffu - .03, u)) * ease(0, .02, h + (lab > .5))
            if kind == 'fleece':
                lift += .0009 * patchy(V0, .011, 9)
            shade = 1
            rough = {'rain': .55, 'fleece': .97, 'sweat': .93, 'puff': .50, 'soft': .85}[kind]
            looks = {0: dict(col=GREY, mat=(rough, SHELL, 0)), 1: dict(col=GREY, mat=(rough, TRIM, 0)), 2: dict(col=(.012, .012, .013), mat=(.6, STILL, 0)), 3: dict(col=(.80, .80, .80), mat=(rough, SHELL, 0))}
            return z, looks, lift
        rims = self.finish(q, (fields, painter), thick=.0035)
        self.neckrim(q, rims, kind)

    def neckrim(self, q, rims, kind):
        """Collar, hood, and what is worn underneath."""
        B, s = self.B, self.s
        V, T, N, V0, u, lab = q.final
        r = min(rims, key=lambda r: abs(V0[r][:, 1].mean() - B.zero['S'][-1][1]) + np.abs(V0[r][:, 0].mean()))
        a = V[r]
        up = unit(B.on(.60 * s) - B.on(.50 * s))
        c = B.on(.52 * s)
        X_, Z_ = B.Rc[:, 0], B.Rc[:, 2]
        ang = np.arctan2((a - c) @ X_, -(a - c) @ Z_)               # 0 in front
        o = np.argsort(ang)
        a, ang = a[o], ang[o]
        n = 88
        g = np.linspace(-math.pi, math.pi, n + 1)[:-1]
        a = np.stack([np.interp(g, np.r_[ang - 2 * math.pi, ang, ang + 2 * math.pi], np.tile(a[:, k], 3)) for k in range(3)], -1)
        rad = np.stack([np.sin(g) * .98, 0 * g, -np.cos(g) * 1.05], -1) @ np.stack([X_, up, Z_], 1).T
        look = lambda k, r_=.9, c_=GREY: dict(col=c_, mat=(r_, k, 0))
        base = (a - c) @ up
        nr = B.trunk[-2, 1] / s
        ringpt = lambda rr, h: c + rad * (rr * s if np.ndim(rr) == 0 else rr[:, None] * s) + up * (h[:, None] if np.ndim(h) else h)
        front = np.exp(-(g / .55) ** 2)
        style = self.k.get('collar', {'rain': 'stand', 'puff': 'stand', 'soft': 'stand', 'fleece': 'stand', 'sweat': 'crew'}[kind])
        open_ = self.k.get('open', .5)
        rough = {'rain': .55, 'fleece': .97, 'sweat': .93, 'puff': .5, 'soft': .85}[kind]
        if style == 'stand':
            tall = .058 * s * (1 - .30 * open_ * front) * self.k.get('collarh', 1)
            top = ringpt(nr + .024 + .030 * open_ * front, base * .30 + tall + .024 * s)
            low = a
            th = .0035 if kind != 'puff' else .012
            ripple = .0022 * np.sin(g * 9 + self.seed) + .0016 * np.sin(g * 17)
            rows = []
            for k in (0, .12, .3, .5, .7, .88, 1.0):
                p = low + (top - low) * k + rad * (.010 * math.sin(k * math.pi) * s + ripple[:, None] * k)
                if kind == 'puff':
                    p = p + rad * .010 * abs(math.sin(k * 2 * math.pi)) ** .6
                rows.append(p)
            rows += [rows[-1] - rad * th * .5 + up * th * .5, rows[-1] - rad * th, rows[4] - rad * (th + .003), rows[2] - rad * (th + .004), rows[0] - rad * .012 - up * .02]
            self.m.grid(np.stack(rows), closed_u=True, out=np.concatenate([np.repeat(rad[None], 7, 0), rad[None] * 0 + up, *[-rad[None]] * 4]).reshape(-1, 3), **look(self.k.get('collarid', SHELL), rough))
            self.weigh((1, 0, 0, 0))
            # zip up the middle of the collar
            j = np.argmin(np.abs(g))
            z = np.array([q_[j] for q_ in rows[:7]])
            t = B.Rc[:, 0] * .0045
            self.m.grid(np.stack([z - t + rad[j] * .0016, z + rad[j] * .0022, z + t + rad[j] * .0016]), out=rad[j], **look(STILL, .6, (.012, .012, .013)))
            self.weigh((1, 0, 0, 0))
        else:
            rows = [a, a + up * .006 + rad * .003, a + up * .014 - rad * .002, a + up * .020 - rad * .010, a + up * .014 - rad * .014, a - rad * .016 - up * .01]
            self.m.grid(np.stack(rows), closed_u=True, out=np.stack([rad, rad, rad + up, rad * 0 + up, -rad, -rad]).reshape(-1, 3), **look(SHELL, .95, (.78, .78, .78)))
            self.weigh((1, 0, 0, 0))
        # shirt or jumper underneath: closes the gap to the neck
        inner = self.k.get('inner', (.10, .10, .11))
        hi = .034 * s if style == 'stand' else .020 * s
        rows = [ringpt(nr + .012, base * .5 + hi * .9), ringpt(nr + .0145, base * .5 + hi), ringpt(nr + .0175, base * .5 + hi * .8), ringpt(nr + .024, base * .7 - .002), a - rad * .012 - up * .012, a - rad * .018 - up * .025]
        self.m.grid(np.stack(rows), closed_u=True, out=np.stack([-rad, rad * 0 + up, rad, rad + up, rad + up, rad]).reshape(-1, 3), col=inner, mat=(.93, STILL, 0))
        self.weigh((.95, 0, 0, 0))
        if self.k.get('hood', kind in ('rain', 'sweat')):
            self.hood(rough, .030 if kind != 'sweat' else .026)

    def hood(self, rough, off):
        """A hood hanging down behind the neck."""
        B, s = self.B, self.s
        o, R = B.on(.50 * s), B.Rc
        rnd = self.seed

        def f(p):
            q = p / s
            x = np.abs(q[:, 0])
            m_ = np.stack([x, q[:, 1], q[:, 2]], -1)
            d = chain(m_ * A(1, 1, 1), [(.040, -.052, -.128), (.082, -.004, -.075), (.106, .030, -.005), (.086, .030, .070), (.0, .010, .118)], [.010, .017, .022, .028, .034], .03)
            d = smin(d, ell(m_, (0, -.060, .132), (.122, .100, .040)), .05)
            d = smin(d, ell(m_, (0, -.150, .138), (.060, .060, .024)), .06)
            d = smax(d, -ell(m_, (0, .066, .092), (.060, .062, .034)), .020)
            # folds hang like a cowl from side to side
            fold = np.sin((q[:, 1] - 4.5 * x * x) * 82 + .9 * patchy(q, .16, rnd + 3))
            d = d - .0050 * fold * ease(.02, .09, q[:, 2]) * ease(-.20, -.10, q[:, 1]) - .0015 * patchy(q, .05, rnd)
            return d * s
        V, T = nets(f, A(-.17, -.21, -.17) * s, A(.17, .10, .24) * s, .0062)
        V = even(f, V, T, 2)
        N = grad(f, V, .003)
        self.m.add(V @ R.T + o, N @ R.T, T, col=(.86, .86, .86), mat=(rough, self.k.get('hoodid', SHELL), 0))
        self.weigh((1, 0, 0, 0))
        if self.k.get('cords', True):
            for e in (-1, 1):
                V_, T_, *_ = self.q.final
                p = np.array([o + R @ (A(e * .034, -.065 - .018 * k, -.135) * s) for k in range(8)])
                p = self.lay(p, .004)
                p += np.stack([.004 * np.sin(np.arange(8) * .9 + e), 0 * p[:, 0], 0 * p[:, 0]], -1)
                self.m.tube(p, .0022, seg=6, col=(.55, .55, .54), mat=(.8, STILL, 0))
                self.weigh((1, 0, 0, 0))

    def lay(self, p, off, reach=.03, dirs=None):
        """Moves points straight out until they lie on the clothes."""
        V, T, N, *_ = self.q.final
        out = []
        for a in p:
            _, x, z, _ = self.B.along(a[None])
            d = unit(self.B.Rc @ A(float(x[0]) / .17, 0, float(z[0]) / .11)) if dirs is None else unit(dirs)
            v = V - a
            h = v @ d
            r = np.linalg.norm(v - h[:, None] * d, axis=1)
            k = (r < reach * .5) & (np.abs(h) < .16) & (N @ d > .0)
            out.append(a + d * ((h[k].max() if k.any() else 0) + off))
        out = np.array(out)
        for _ in range(2):
            if len(out) > 2:
                out[1:-1] = out[1:-1] * .5 + (out[:-2] + out[2:]) * .25
        return out

    def trousers(self, kind='jeans', **fit):
        B, s = self.B, self.s
        q = self.legs = Trousers(B, boots=self.bootshape, seed=self.seed + 20, **fit)
        end = q.V0[:, 1].min()
        side = lambda V0: np.where(V0[:, 1] > .84 * s, .05, np.abs(V0[:, 2] + .004))
        px = lambda V0: np.linalg.norm(np.stack([(np.abs(V0[:, 0]) - .125 * s) * .9, V0[:, 1] - .60 * s], -1), axis=1)

        def painter(V0, u, lab, V, T):
            lift = np.zeros(len(V))
            h = V0[:, 1] - end
            lift -= .0020 * np.exp(-((h - .025) / .003) ** 2)
            out_ = np.abs(V0[:, 0]) > .09 * s
            lift -= .0016 * np.exp(-(side(V0) / .0030) ** 2) * out_ * (V0[:, 1] < .84 * s)
            lift -= .0016 * np.exp(-(V0[:, 0] / .003) ** 2) * (V0[:, 1] > .80 * s)
            if kind == 'cargo':
                box = np.maximum(np.abs(V0[:, 2] + .005) - .075 * s, np.abs(V0[:, 1] - .66 * s) - .085 * s)
                lift += .0055 * ease(.004, -.004, box) * out_ - .003 * np.exp(-((V0[:, 1] - .705 * s) / .003) ** 2) * (box < 0) * out_
            if kind == 'jeans':
                hip = V0[:, 1] > .80 * s
                pocketl = np.abs((V0[:, 1] - .955 * s) + .55 * (np.abs(V0[:, 0]) - .13 * s))
                lift -= .0022 * np.exp(-(pocketl / .003) ** 2) * (V0[:, 2] < 0) * (np.abs(V0[:, 0]) > .08 * s) * hip
                bp = np.maximum(np.abs(np.abs(V0[:, 0]) - .082 * s) - .058 * s, np.abs(V0[:, 1] - .90 * s) - .065 * s)
                lift += .0022 * ease(.003, -.003, bp) * (V0[:, 2] > 0)
            c = np.ones(len(V)) * .9
            if kind == 'jeans':       # worn pale on the thighs and knees, darker at the seams
                worn = np.exp(-((V0[:, 1] - .68 * s) / (.17 * s)) ** 2) * ease(.02, -.09, V0[:, 2]) + .5 * np.exp(-((V0[:, 1] - .88 * s) / (.10 * s)) ** 2) * ease(.03, .11, V0[:, 2])
                c = .78 + .75 * worn + .09 * patchy(V0, .05, 4)
            col = np.repeat(c[:, None], 3, 1)
            rough = {'jeans': .93, 'cargo': .88, 'tights': .8}[kind]
            self.legcol = col
            return np.zeros(len(T), int), {0: dict(col=GREY, mat=(rough, LEGS, 0))}, lift
        n = len(self.m.c)
        self.finish(q, ([], painter), thick=.0030)
        for i in range(n, len(self.m.c)):         # colours for each point
            v = self.m.v[i]
            if len(v) == len(self.legcol):
                self.m.c[i][:, :3] = self.legcol

    # ---- shoes

    def foot(self, i, p):
        """World to shoe axes: ankle at 0, toes to -z."""
        c, s_ = math.cos(self.B.footyaw[i]), math.sin(self.B.footyaw[i])
        q = (p - self.B.feet[i]) / self.s
        return np.stack([q[:, 0] * c - q[:, 2] * s_, q[:, 1], q[:, 0] * s_ + q[:, 2] * c], -1)

    def shoe(self, q, i):
        e = i * 2 - 1
        x = q[:, 0] * e                       # outer side positive
        y, z = q[:, 1], q[:, 2]
        high = self.k.get('shoes', 'boot') == 'boot'
        bend = .012 * np.sin(np.clip((z + .19) / .26, 0, 1) * math.pi)          # the sole curves inwards
        x = x + bend - .004
        w = np.interp(z, [-.200, -.175, -.13, -.06, .0, .06, .085], [.026, .043, .050, .046, .036, .036, .022])
        w = np.where((z < -.205) | (z > .09), .004, w)
        slab = np.hypot(np.maximum(np.abs(x) - w + .010, 0), np.maximum(np.maximum(-.200 - z, z - .078), 0) * .8) - .012
        lift = .012 * ease(-.12, -.21, z)
        sole = np.maximum(slab, np.abs(y + .076 - lift) - .0125)
        hgt = np.interp(z, [-.20, -.165, -.12, -.06, -.02], [-.040, -.026, -.012, .018, .050])
        up_ = smax(slab + .0035, y - hgt - .010, .030)
        up_ = np.maximum(up_, -.080 - y)
        shaft = stick(np.stack([x, y, z], -1) * A(1.12, 1, 1), (0, -.045, .022), (0, .075 if high else -.005, .018), .044, .049 if high else .043)[0]
        shaft = smax(shaft, y - (.088 if high else .012), .010)
        shaft = np.maximum(shaft, -.080 - y)
        d = smin(up_, shaft, .030)
        d = smin(d, stick(np.stack([x, y, z], -1), (0, .055 if high else .0, -.022), (0, -.022, -.105), .024, .020)[0], .025)      # tongue
        return sole, d

    def bootshape(self, i, p):
        a, b = self.shoe(self.foot(i, p), i)
        return np.minimum(a, b) * self.s

    def shoes(self, col=(.075, .045, .025), sole=(.02, .02, .02), cap_=None):
        for i in range(2):
            f = lambda p: self.bootshape(i, p) + self.s * .0007 * patchy(p, .02, 7)
            o = self.B.feet[i]
            V, T = nets(f, o + A(-.24, -.10, -.24) * self.s, o + A(.24, .11, .24) * self.s, .0052)
            def zone(V):
                a, b = self.shoe(self.foot(i, V), i)
                return a - b
            V, T = split(V, T, [zone])
            q = self.foot(i, V)
            N = grad(f, V, .0018)
            c = np.repeat(np.array(col)[None], len(V), 0) * (1 + .18 * patchy(V, .05, 3))[:, None]
            seam = np.minimum(np.abs(q[:, 2] + .135 - .1 * q[:, 1]), np.abs(q[:, 2] - .040 + .25 * q[:, 1]))
            c *= (1 - .45 * np.exp(-(seam / .0035) ** 2))[:, None]
            if cap_ is not None:
                c = np.where((q[:, 2] < -.150)[:, None], np.array(cap_), c)
            on = zone(V[T].mean(1)) < 0
            for k, cc, r in ((on, np.repeat(np.array(sole)[None], len(V), 0), .85), (~on, c, .72)):
                u, j = np.unique(T[k], return_inverse=True)
                self.m.add(V[u], N[u], j.reshape(-1, 3), col=cc[u], mat=(r, STILL, 0))
            c_, s_ = math.cos(self.B.footyaw[i]), math.sin(self.B.footyaw[i])
            back = lambda v: np.stack([v[:, 0] * c_ + v[:, 2] * s_, v[:, 1], -v[:, 0] * s_ + v[:, 2] * c_], -1) * self.s + o
            fr = lambda v: np.minimum(*self.shoe(v, i))
            for k in range(6):         # laces
                z = -.030 - .014 * k
                xs = np.linspace(-.024, .024, 9)
                ys = np.full(9, .12)
                for _ in range(40):
                    dd = fr(np.stack([xs, ys, np.full(9, z) + .006 * np.sin(xs * 90) * (-1) ** k], -1))
                    ys = ys - np.maximum(dd, 0) * .8
                self.m.tube(back(np.stack([xs, ys + .0016, np.full(9, z) + .006 * np.sin(xs * 90) * (-1) ** k], -1)), .0022 * self.s, seg=6, col=np.array(sole) * .5 + .03, mat=(.9, STILL, 0))
            self.weigh((0, 0, 0, 0))

    # ---- hands and head

    def handframe(self, i):
        B, p, e = self.B, self.k['pose'], i * 2 - 1
        d = B.Rc @ (A(e, 1, 1) * A(*p['fingers'][i])) if p.get('fingers') and p['fingers'][i] else unit(B.hands[i] - B.elbow[i])
        n = B.Rc @ (A(e, 1, 1) * A(*(p['palm'][i] if p.get('palm') else (-1, 0, .2))))
        y = unit(d)
        z = -unit(n - y * (n @ y))
        R = np.stack([np.cross(y, z), y, z], 1)
        # A wrist bends some 40 degrees to and fro and hardly 18 to the side. Whatever a pose asks beyond that, the hand turns back towards the forearm.
        f = unit(B.hands[i] - B.elbow[i])
        side, bend = math.asin(np.clip(f @ R[:, 0], -1, 1)), math.atan2(f @ R[:, 2], f @ R[:, 1])
        a, b = np.clip(side, -SIDE, SIDE), np.clip(bend, -BEND, BEND)
        g = A(math.sin(a), math.cos(a) * math.cos(b), math.cos(a) * math.sin(b))       # where the forearm may lie, seen from the hand
        return swing(R @ g, f) @ R

    def hands(self):
        p = self.k['pose']
        self.grips = []
        for i in range(2):
            grip = p.get('grip', ('rest', 'rest'))[i]
            R, o = self.handframe(i), self.B.hands[i]
            if grip:
                at = hand(self.m, lambda v, n: (v @ R.T + o, n @ R.T), grip, self.face.skin, self.s * (1 - .09 * self.B.woman), left=i == 0, glove=self.k.get('gloves'))
                sit = p.get('sit', (0, 0))[i]
                w = np.zeros(4)
                w[0], w[2 + i] = 1 - sit, 1
                self.weigh(w)
                self.grips.append(R @ at + o)
            else:
                self.grips.append(o)

    def headplace(self):
        B, s = self.B, self.s
        k = s ** .45 * self.k.get('headsize', 1.03)
        base = B.on(.545 * s)
        o = base + B.Rc @ (A(0, .181, -.028) * s)
        turn = rot(*self.k['pose'].get('head', (0, 0, 0)))
        piv = A(0, -.115, .022)

        def put(v, n):
            w = ease(-.185, -.085, v[:, 1])[:, None]
            v2 = v + ((v - piv) @ turn.T + piv - v) * w
            n2 = n + (n @ turn.T - n) * w
            return v2 * k @ B.Rc.T + o, unit(n2) @ B.Rc.T
        self.headc, self.headk, self.headR = o, k, B.Rc @ turn
        self.headpt = lambda q: put(np.atleast_2d(np.asarray(q, float)), np.atleast_2d(A(0, 0, -1.)))[0]
        return put

    def heads(self, dress):
        put = self.headplace()
        head(self.m, self.face, put)
        dress(self.m, self.face, put)
        n = sum(map(len, self.w))
        v = np.concatenate(self.m.v)[n:]
        y = ((v - self.headc) @ self.headR)[:, 1] / self.headk
        w = np.zeros((len(v), 4))
        w[:, 0], w[:, 1] = 1, ease(-.19, -.09, y)
        self.w.append(w)

    def data(self):
        w = np.concatenate(self.w)
        assert len(w) == self.m.count
        return self.m, w
