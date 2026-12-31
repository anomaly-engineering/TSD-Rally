# Draws the tiling picture that the dirt on the cars is made of (run with the Python that has numpy: dirt_map.py <folder>); cars_auto.py imports it.
# Every channel is a field to be cut at a level: the more dirt, the lower the cut, so spots appear one by one and grow instead of fading in.
#   red: round spatter   green: specks dragged out along u   blue: caked dirt, cut at x it covers x of the area   alpha: density of the thin dust
import math, os, struct, sys, zlib
import numpy as np

N, SIZE = 2048, .9        # pixels, metres
MM = N / SIZE / 1000
R = np.random.default_rng(41)


def noise(beta, low, high=1e9, stretch=1.0, seed=0):
    """Tiling noise: spectrum falling with beta, between two frequencies in waves per tile; stretch > 1 draws it out along u."""
    g = np.random.default_rng(seed)
    fy, fx = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.rfftfreq(N) * N, indexing='ij')
    f = np.hypot(fx * stretch, fy)
    a = np.where((f >= low) & (f <= high), np.maximum(f, 1) ** (-beta / 2 - .5), 0)
    q = np.fft.irfft2(a * np.exp(2j * math.pi * g.random(a.shape)) * np.sqrt(-np.log(g.random(a.shape) + 1e-12)), (N, N))
    return q / q.std()


def even(q):
    """Same picture, but every level equally common."""
    o = np.empty(q.size)
    o[np.argsort(q, axis=None)] = np.linspace(0, 1, q.size)
    return o.reshape(q.shape)


def stamp(to, x, y, reach, field):
    k = int(math.ceil(reach)) + 1
    ix, iy = int(x), int(y)
    v, u = np.mgrid[-k:k + 1, -k:k + 1]
    rows, cols = (np.arange(iy - k, iy + k + 1) % N)[:, None], np.arange(ix - k, ix + k + 1) % N
    to[rows, cols] = np.maximum(to[rows, cols], field(u - (x - ix), v - (y - iy)))


def spots():
    o, thick = np.zeros((N, N)), noise(1.5, 2, 9, seed=5)     # spatter comes in bursts
    for count, r0, r1 in ((17000, .7, 1.9), (4200, 1.9, 4.2), (420, 4.2, 8.5), (45, 8.5, 13)):
        for _ in range(count):
            x, y = R.random(2) * N
            if R.random() > .55 + .3 * thick[int(y), int(x)]:
                continue
            r, t0, ph, am = R.uniform(r0, r1) * MM, R.random() ** .8 * .97, R.random(4) * 6.28, R.random(4) * (.05, .16, .11, .08)
            lean, sq = R.random() * 3.14, R.uniform(.72, 1)

            def f(u, v):
                a, b = u * math.cos(lean) + v * math.sin(lean), (v * math.cos(lean) - u * math.sin(lean)) / sq
                th = np.arctan2(b, a)
                rim = r * (1 + sum(am[k] * np.sin((k + 1) * th + ph[k]) for k in range(4)))
                return np.clip(1 - t0 - (1 - t0) * (np.hypot(a, b) / rim) ** 3, 0, 1)
            stamp(o, x, y, r * 1.5, f)
            if r > 3 * MM:                                    # what flew off when it hit
                for _ in range(R.integers(2, 8)):
                    a, d, q = R.random() * 6.28, r * R.uniform(1.3, 3), r * R.uniform(.08, .24)
                    stamp(o, x + d * math.cos(a), y + d * math.sin(a), q * 1.3, lambda u, v: np.clip(1 - t0 - (1 - t0) * (np.hypot(u, v) / q) ** 3, 0, 1))
    return o


def dragged():
    o = np.zeros((N, N))
    for count, w0, w1, l0, l1 in ((5200, .35, .8, 4, 16), (1500, .8, 1.7, 9, 42), (220, 1.7, 3.0, 18, 70)):
        for _ in range(count):
            x, y = R.random(2) * N
            w, l, t0, wob, ph = R.uniform(w0, w1) * MM, R.uniform(l0, l1) * MM, R.random() ** .8 * .97, R.uniform(0, .5), R.random() * 6.28

            def f(u, v):
                s = np.clip((u + w) / (l + w), 0, 1)
                half = w * np.where(u < 0, np.sqrt(np.clip(1 - (u / w) ** 2, 1e-6, 1)), (1 - s) ** .7 * (.75 + .25 * np.sin(s * 9 + ph)) + .02)
                d = np.abs(v - w * wob * np.sin(s * 5 + ph) * s) / half
                return np.where((u < -w) | (u > l), 0, np.clip(1 - t0 - (1 - t0) * np.maximum(d ** 3, .75 * s), 0, 1))
            stamp(o, x, y, l, f)
    return o


cake = even(noise(2.1, 9, seed=1) + .45 * np.abs(noise(1.6, 18, 160, seed=2)) + .05 * noise(.4, 150, 600, seed=3))      # nothing larger than a hand: where it lies is up to the material
dust = even(.60 * noise(1.5, 14, 400, stretch=14, seed=6) + .50 * noise(1.7, 9, 90, seed=7) + .40 * noise(.5, 150, 900, seed=8))
P = np.stack([spots(), dragged(), cake, dust], -1)
print('covered at full, half', [(round(float((P[..., k] > .02).mean()), 3), round(float((P[..., k] > .5).mean()), 3)) for k in range(4)])
P = (np.clip(P, 0, 1) * 255 + .5).astype(np.uint8)
raw = np.concatenate([np.zeros((N, 1), np.uint8), P.reshape(N, -1)], 1).tobytes()
chunk = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
to = os.path.join(sys.argv[1], 'CarDirt.png')
open(to, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', N, N, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 7)) + chunk(b'IEND', b''))
# each channel on its own, to look at: dirt_map.py <folder> look
if len(sys.argv) > 2:
    for k in range(4):
        g = P[:1024, :1024, k]
        raw = np.concatenate([np.zeros((1024, 1), np.uint8), g], 1).tobytes()
        open(os.path.join(sys.argv[2], f'dirt_{k}.png'), 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 1024, 1024, 8, 0, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))
