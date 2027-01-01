# Speaks the narration of film.json with Chatterbox, in the voice of the how-to-play film, several takes of each passage, and judges them.
#   python speak.py take <folder> <part> <of> <takes> <seed> [passages]   speaks; run several parts at once, each with THREADS set
#   python speak.py keep <folder> hook=3 title=0 ...                      puts the chosen takes into the folder spoken, with the moment each sentence begins
# voice/sample.npy is the voice, voice/manner.npy the relaxed way of talking that every passage carries on from.
import sys, os, json, time, wave; HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); from talk import *; from kokoro_onnx import Kokoro
LEAD = "So the thing about the last corner is that it's harder than it looks, and if you start too fast, well, you won't be parking the car where you wanted to. But don't worry about that, because it's half the fun."
h = os.path.join(HOME, 'voice', 'model') + os.sep; K = Kokoro(h + 'kokoro-v1.0.onnx', h + 'voices-v1.0.bin'); ST = K.get_voice_style('bm_george') * .5 + K.get_voice_style('bm_fable') * .5
F = json.load(open(os.path.join(HERE, 'film.json'), encoding='utf-8')); G = {L['take']: L['say'] for L in F['lines']}; what, to = sys.argv[1], sys.argv[2]; os.makedirs(to, exist_ok=True)
_two = {}
def two(w):
    if w not in _two: _two[w] = [K.create(w, voice=v, speed=.98, lang=l)[0] for v in (ST, 'am_michael') for l in ('en-gb', 'en-us')]
    return _two[w]
def british(x, w): d = [match(x, y)[0] for y in two(w)]; return ((d[1] - d[0]) + (d[3] - d[2])) / 2 * 100, d[0]      # closer to British than to American sounds; and how far from a plain reading of the words at all
def pitch(x):                    # how lively: semitones between the low and the high end
    f = []
    for i in range(0, len(x) - 1200, 240):
        w = x[i:i + 1200] * np.hanning(1200)
        if np.sqrt((w ** 2).mean()) < .01: continue
        a = np.fft.irfft(np.abs(np.fft.rfft(w, 4096)) ** 2)[:480]; k = 60 + np.argmax(a[60:400])
        if a[k] > .5 * a[0]: f.append(24000 / k)
    s = 12 * np.log2(np.array(f) / np.median(f)); return np.median(f), np.percentile(s, 95) - np.percentile(s, 5)
def write(p, x, rate):
    with wave.open(p, 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate); w.writeframes((np.clip(x, -1, 1) * 32767).astype('<i2').tobytes())
if what == 'take':
    part, of, takes, seed = map(int, sys.argv[3:7]); only = sys.argv[7].split(',') if len(sys.argv) > 7 else list(G); W = Talker(np.load(os.path.join(HERE, 'voice', 'sample.npy'))); TOK = np.load(os.path.join(HERE, 'voice', 'manner.npy'))
    for i, k in enumerate(sorted(only, key=lambda q: -len(' '.join(G[q])))):
        if i % of != part: continue
        w = ' '.join(G[k]); t0 = time.time()
        for n, x in enumerate(W.say(w, takes=takes, lively=.65, heat=.8, seed=seed * 100 + i, lead=LEAD, sound=TOK)):
            if x is None: print(k, n, 'never ended', flush=True); continue
            name = f'{k}.{seed * 10 + n}'; np.save(os.path.join(to, name + '.npy'), x); y = np.interp(np.arange(0, len(x), 1.5), np.arange(len(x)), np.convolve(x, np.ones(2) / 2, 'same')); write(os.path.join(to, name + '.wav'), y / np.abs(y).max() * .7, 16000)
            e = np.sqrt(np.convolve(x * x, np.ones(480) / 480, 'same')); on = np.nonzero(e > e.max() * .03)[0]; g = np.diff(on); g = g[g > 1900] / 24000; b, far = british(x, w); mid, wide = pitch(x)
            print(f'{name:12s} {len(x) / 24000:5.1f} s  British {b:5.1f}  off {far:.2f}  pitch {mid:.0f} Hz, range {wide:.0f}  pauses {np.round(g, 2).tolist()}', flush=True)
else:
    for q in sys.argv[3:]:
        k, n = q.split('='); x = np.load(os.path.join(to, f'{k}.{n}.npy')).astype(float); e = np.sqrt(np.convolve(x * x, np.ones(1200) / 1200, 'same')); x *= .11 / np.sqrt(np.mean(e[e > e.max() * .2] ** 2)); x *= min(1, .95 / np.abs(x).max())
        say = [K.create(s, voice=ST, speed=.98, lang='en-gb')[0] for s in G[k]]; at = np.cumsum([len(s) for s in say])[:-1] / 240; _, way = match(x.astype(np.float32), np.concatenate(say)); way = np.array(way); cuts = []; soft = np.sqrt(np.convolve(x * x, np.ones(720) / 720, 'same'))
        for a in at:              # the same moment in this reading, moved to the quietest spot nearby
            c = int(np.median(way[np.abs(way[:, 1] - a) <= 3, 0]) * 240); lo, hi = max(0, c - 6000), min(len(x), c + 6000); near = soft[lo:hi]; low = np.nonzero(near < near.min() * 1.5 + 1e-4)[0]; cuts.append(round((lo + int(low[len(low) // 2])) / 24000, 4))
        write(os.path.join(HERE, 'spoken', k + '.wav'), x, 24000); json.dump(cuts, open(os.path.join(HERE, 'spoken', k + '.json'), 'w')); print(k, round(len(x) / 24000, 2), 's, cuts', cuts, 'loudness there', [round(float(soft[int(c * 24000)] / soft.max()), 3) for c in cuts])
