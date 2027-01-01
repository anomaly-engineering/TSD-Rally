# Lays out the narration: cuts the recordings in the folder spoken into their sentences and writes down where each one falls in the film. speak.py makes the recordings.
# usage: python voice.py <work folder>
import sys, os, json, hashlib, wave; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import numpy as np, cut
work = sys.argv[1]; F = cut.load(work); to = os.path.join(work, 'voice'); os.makedirs(to, exist_ok=True); out, bad = [], 0
def up(x, a=24000, b=48000): n = len(x) + 2400; n += -n % 80; X = np.fft.rfft(x, n); m = n * b // a; Y = np.zeros(m // 2 + 1, complex); Y[:len(X)] = X[:len(Y)]; return np.fft.irfft(Y, m) * b / a
def ends(x): e = np.sqrt(np.convolve(x * x, np.ones(960) / 960, 'same')); on = np.nonzero(e > e.max() * .02)[0]; return max(0, on[0] - 900), min(len(x), on[-1] + 1900)
for L in F['lines']:
    p = os.path.join(HERE, 'spoken', L['take'])
    with wave.open(p + '.wav') as w: x = up(np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float) / 32768)
    c = [int(q * 48000) for q in json.load(open(p + '.json'))]; assert len(c) == len(L['say']) - 1, f"{L['take']}: {len(c)} cuts for {len(L['say'])} sentences; choose the takes again"
    a, b = ends(x); edge = [a] + c + [b]; t = first = cut.when(F, L)
    if out and t < out[-1]['end'] + .15: print('OVERLAP:', L['take'], 'starts at', round(t, 2), 'while the last passage runs to', round(out[-1]['end'], 2)); bad = 1
    for i, words in enumerate(L['say']):      # a passage keeps its own pauses; it is only cut so that pictures and cards can follow the words
        y = x[edge[i]:edge[i + 1]].copy(); d = len(y) / 48000
        if i == 0: y[:300] *= np.linspace(0, 1, 300)
        if i == len(L['say']) - 1: y[-1200:] *= np.linspace(1, 0, 1200)
        name = hashlib.md5(y.tobytes()).hexdigest()[:12] + '.wav'
        with wave.open(os.path.join(to, name), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(48000); w.writeframes((np.clip(y, -1, 1) * 32767).astype('<i2').tobytes())
        out.append({'take': L['take'], 'text': words, 'file': name, 'at': t, 'end': t + d}); print(f"{t:7.2f} to {t + d:6.2f}  {words}"); t += d
if out[-1]['end'] > F['length'] - .5: print('the last sentence is cut off'); bad = 1
json.dump(out, open(os.path.join(work, 'voice.json'), 'w', encoding='utf-8'), indent=1); print(f"film {F['length']:.1f} s, spoken {sum(o['end'] - o['at'] for o in out):.1f} s"); sys.exit(bad)
