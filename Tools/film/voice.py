# Speaks the narration of film.json with a free English voice (Kokoro, Apache 2.0), sentence by sentence, and writes down where each one falls.
# usage: python voice.py <folder with lib and model> <work folder>
import sys, os, json, hashlib, wave, itertools
home, work = sys.argv[1], sys.argv[2]; sys.path.insert(0, os.path.join(home, 'lib')); sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np, cut
F = cut.load(work); V = F['voice']; to = os.path.join(work, 'voice'); os.makedirs(to, exist_ok=True); K = None

def up(x, a=24000, b=48000):
    n = len(x) + 2400; n += -n % 80; X = np.fft.rfft(x, n); m = n * b // a; Y = np.zeros(m // 2 + 1, complex); Y[:len(X)] = X[:len(Y)]; return np.fft.irfft(Y, m) * b / a

def raw(words, speed, take=None):   # 48 kHz, cached; a passage that lies ready in the folder spoken is used as it is
    global K
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spoken', f'{take}.wav')
    if take and os.path.exists(p):
        with wave.open(p) as w: assert w.getframerate() == 24000; return up(np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float) / 32768)
    who = V['who'] if isinstance(V['who'], dict) else {V['who']: 1}; p = os.path.join(to, 'raw_' + hashlib.md5(f"{words}|{sorted(who.items())}|{speed}|5".encode()).hexdigest()[:12] + '.npy')
    if os.path.exists(p): return np.load(p)
    if K is None:
        from kokoro_onnx import Kokoro
        K = Kokoro(os.path.join(home, 'model', 'kokoro-v1.0.onnx'), os.path.join(home, 'model', 'voices-v1.0.bin'))
    style = sum(K.get_voice_style(n) * w for n, w in who.items()) / sum(who.values()); x, sr = K.create(words, voice=style, speed=speed, lang='en-gb', trim=False); assert sr == 24000
    x = up(np.asarray(x, float)); np.save(p, x); return x

def quiet(x):                   # the pauses inside: (start, end) in samples
    e = np.sqrt(np.convolve(x * x, np.ones(960) / 960, 'same')); on = np.nonzero(e > e.max() * .02)[0]; g = np.nonzero(np.diff(on) > 48 * 45)[0]; return on[0], on[-1], [(on[i], on[i + 1]) for i in g]

def passage(say, speed, take=None):        # one piece of sound for each sentence, and the pause that follows it
    x = raw(' '.join(say), speed, take); a, b, q = quiet(x); n = len(say) - 1; long = [len(s) + 5 + 12 * sum(s[:-1].count(c) for c in '.!?') for s in say]; share = np.cumsum(long)[:-1] / sum(long); best = None
    for c in itertools.combinations(range(len(q)), n):
        miss = sum(((q[i][0] + q[i][1]) / 2 - a - share[k] * (b - a)) ** 2 for k, i in enumerate(c)) ** .5 / 48000; cost = miss * 1.2 - sum(min(q[i][1] - q[i][0], 24000) for i in c) / 48000
        if best is None or cost < best[0]: best = (cost, c)
    if best is None: print('no pauses found, spoken one by one:', say); return [(x[max(0, l - 700):r + 2400], .3) for x in (raw(s, speed) for s in say) for l, r, _ in (quiet(x),)]
    cut_ = [q[i] for i in best[1]]; edge = [a] + [r for _, r in cut_]; last = [l for l, _ in cut_] + [b]; gap = [(r - l) / 48000 for l, r in cut_] + [0]
    return [(x[max(0, l - 900):min(len(x), r + 1900)].copy(), g) for l, r, g in zip(edge, last, gap)]

def asis(G, take):              # a recorded passage keeps its own pauses: only the captions are told apart, and lines that fall in different shots
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'spoken', f'{take}.json'); n = sum(len(L['pairs']) for L in G)
    if not os.path.exists(p): return False
    c = json.load(open(p)); assert len(c) == n - 1, f'{take}: {len(c)} cuts for {n} captions; choose the takes again'
    x = raw('', 1, take); edge = [0] + [int(q * 48000) for q in c] + [len(x)]; k = 0
    for L in G:
        e = edge[k:k + len(L['pairs']) + 1]; k += len(L['pairs']); a, b, _ = quiet(x[e[0]:e[-1]]); e[0], e[-1] = e[0] + max(0, a - 900), min(e[-1], e[0] + b + 1900); L['bits'] = [(x[l:r].copy(), -1) for l, r in zip(e, e[1:])]
    return True

def keep(x, first=True, last=True):
    if first: x[:300] *= np.linspace(0, 1, 300)
    if last: x[-1200:] *= np.linspace(1, 0, 1200)
    name = hashlib.md5(x.tobytes()).hexdigest()[:12] + '.wav'; x = x * min(1, .9 / np.abs(x).max())
    with wave.open(os.path.join(to, name), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000); w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
    return name, len(x) / 48000

out, bad, flow = [], 0, {}
# Lines of one flow are spoken in one breath, although they fall in different shots.
for L in F['lines']: L['pairs'] = [(s, s) if isinstance(s, str) else s for s in L['say']]; flow.setdefault(L.get('flow', id(L)), []).append(L)
for G in flow.values():
    if asis(G, G[0].get('flow', G[0]['shot'])): continue
    bits = passage([s for L in G for _, s in L['pairs']], G[0].get('speed', V['speed']), G[0].get('flow', G[0]['shot']))
    for L in G: L['bits'], bits = bits[:len(L['pairs'])], bits[len(L['pairs']):]
for L in F['lines']:
    t = cut.when(F, L); first = t
    for i, ((words, spoken), (x, rest)) in enumerate(zip(L['pairs'], L['bits'])):
        name, d = keep(x, rest >= 0 or i == 0, rest >= 0 or i == len(L['bits']) - 1)
        if out and t < out[-1]['end'] - .01: print('OVERLAP:', words, 'starts at', round(t, 2), 'while the last sentence runs to', round(out[-1]['end'], 2)); bad = 1
        out.append({'text': words, 'spoken': spoken, 'file': name, 'at': t, 'end': t + d}); t += d + (rest >= 0) * max(0, L.get('gap', min(max(rest, V['gap']), .6)) - .055)
    print(f"{first:6.2f} to {out[-1]['end']:6.2f}  shot {L['shot']} ends {F['start'][L['shot']] + next(q['len'] for q in F['shots'] if q['id'] == L['shot']):6.2f}  {' '.join(o['text'] for o in out[-len(L['say']):])}")
json.dump(out, open(os.path.join(work, 'voice.json'), 'w', encoding='utf-8'), indent=1); print(f"film {F['length']:.1f} s, spoken {sum(o['end'] - o['at'] for o in out):.1f} s"); sys.exit(bad)