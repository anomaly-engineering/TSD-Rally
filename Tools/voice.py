# Records the co-driver: every phrase the game can ask for, spoken by a free English voice (Kokoro, Apache 2.0) and packed into Content/Rally/Voice/codriver.bin.
# usage: python voice.py <folder with lib and model> [voice]
import sys, os, struct, wave
import numpy as np
home = sys.argv[1]; sys.path.insert(0, os.path.join(home, 'lib'))
from kokoro_onnx import Kokoro
who = sys.argv[2] if len(sys.argv) > 2 else 'bm_daniel'
K = Kokoro(os.path.join(home, 'model', 'kokoro-v1.0.onnx'), os.path.join(home, 'model', 'voices-v1.0.bin'))
ONES = 'one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split()
TENS = 'x x twenty thirty forty fifty sixty seventy eighty ninety'.split()
def say(n):
    if n < 20: return ONES[n - 1]
    if n < 100: return TENS[n // 10] + ('' if n % 10 == 0 else ' ' + ONES[n % 10 - 1])
    return ONES[n // 100 - 1] + ' hundred' + ('' if n % 100 == 0 else ' and ' + say(n % 100))
L = {}      # name in the game -> words spoken
def add(name, words=None, ends='.,'):
    for e in ends: L[name + e] = (words or name) + e
for side in ('left', 'right'):
    for sev in ONES[:6] + ['hairpin']:
        for more in ('', ' long'):
            t = f'{side} {sev}{more}'; add(t); add('into ' + t)
for t in ('jump', 'ice', 'ice on the left', 'ice on the right', 'sand', 'sand on the left', 'sand on the right'): add(t)
road = ('gravel', 'tarmac', 'snow')
for a in road:
    add('onto ' + a)
    for b in road:
        if a != b: add(f'mixed {a} and {b}')
for v in range(30, 165, 5): add(f'average {v}', 'average ' + say(v))
for v in range(20, 101):      # the same in miles an hour
    if f'average {v}.' not in L: add(f'average {v}', 'average ' + say(v))
for t in ('fifty', 'one hundred', 'one fifty', 'two hundred', 'two fifty'): add(t, ends='.')
for h in range(3, 41): add(f'{h} hundred', (ONES[h // 10 - 1] + ' thousand' if h % 10 == 0 else say(h) + ' hundred'), '.')
add('finish', ends='.'); add('control, zero', ends='.')
for t in ('five', 'four', 'three', 'two', 'one', 'go', 'good luck', 'stop at the red board', 'well done'): add(t, ends='.')
for w in ('early', 'late'):
    add(f'control, just {w}', ends='.'); add(f'control, very {w}', ends='.')
    for n in range(1, 11): add(f'control, {n} {w}', f'control, {say(n)} {w}', '.')

def up(x, a=24000, b=44100):      # whole-clip resampling through the spectrum
    n = len(x) + 2400; n += -n % 80; X = np.fft.rfft(x, n); m = n * b // a
    Y = np.zeros(m // 2 + 1, complex); Y[:len(X)] = X[:len(Y)]; return np.fft.irfft(Y, m) * b / a
to = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Content', 'Rally', 'Voice'); os.makedirs(to, exist_ok=True); old = {}
if os.path.exists(os.path.join(to, 'codriver.bin')):      # what is recorded already stays as it is; delete the file to say everything afresh
    b = open(os.path.join(to, 'codriver.bin'), 'rb').read(); p = 4
    while p < len(b):
        n, = struct.unpack_from('<I', b, p); name = b[p + 4:p + 4 + n].decode(); p += 4 + n; n, = struct.unpack_from('<I', b, p); old[name] = np.frombuffer(b, '<i2', n, p + 4); p += 4 + 2 * n
out = {}
for i, (name, words) in enumerate(L.items()):
    if name in old: out[name] = old[name]; continue
    x, sr = K.create(words[0].upper() + words[1:], voice=who, speed=1.28, lang='en-gb', trim=False); assert sr == 24000
    x = up(np.asarray(x, float)); f = 220; e = np.sqrt(np.convolve(x * x, np.ones(f) / f, 'same')); on = np.nonzero(e > e.max() * .008)[0]
    x = x[max(0, on[0] - 330):on[-1] + 700]; r = 90; x[:r] *= np.linspace(0, 1, r); x[-500:] *= np.linspace(1, 0, 500)
    e = np.sqrt(np.convolve(x * x, np.ones(1100) / 1100, 'same')); x = x * (.16 / np.sqrt(np.mean(e[e > e.max() * .25] ** 2)))      # equally loud, whatever the words
    out[name] = np.clip(np.tanh(x * 1.0) * 32000, -32767, 32767).astype('<i2')
    if i % 60 == 0: print(i, len(L), name, round(len(x) / 44100, 2), flush=True)
with open(os.path.join(to, 'codriver.bin'), 'wb') as f:
    f.write(b'TSDV')
    for n, x in out.items(): b = n.encode(); f.write(struct.pack('<I', len(b)) + b + struct.pack('<I', len(x)) + x.tobytes())
d = {n: len(x) / 44100 for n, x in out.items()}; s = sorted(d, key=d.get)
print(len(out), 'phrases', round(sum(d.values())), 's; shortest', [(n, round(d[n], 2)) for n in s[:6]], 'longest', [(n, round(d[n], 2)) for n in s[-6:]])
