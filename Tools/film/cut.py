# What film.json says, worked out: where each shot, sentence and card falls in the film.
import json, os

def load(folder):
    here = os.path.dirname(os.path.abspath(__file__)); f = json.load(open(os.path.join(here, 'film.json'), encoding='utf-8')); t = 0.0; f['start'] = {}
    for s in f['shots']:
        n = round(s['len'] * f['fps']); s['frames'] = n; f['start'][s['id']] = t; t += n / f['fps']
    f['length'] = t; f['folder'] = folder
    v = os.path.join(folder, 'voice.json'); f['said'] = json.load(open(v, encoding='utf-8')) if os.path.exists(v) else []
    return f

def when(f, x): return f['start'][x['shot']] + x.get('t', 0)

def weigh(x):                     # loudness as broadcasters measure it (BS.1770), in LUFS
    import numpy as np; R = 48000; X = np.fft.rfft(x, axis=0); z = np.exp(-2j * np.pi * np.fft.rfftfreq(len(x), 1 / R) / R); H = (1.53512485958697 - 2.69169618940638 * z + 1.19839281085285 * z**2) / (1 - 1.69065929318241 * z + .73248077421585 * z**2) * (1 - 2 * z + z**2) / (1 - 1.99004745483398 * z + .99007225036621 * z**2)
    y = np.fft.irfft(X * H[:, None], len(x), axis=0); n = int(.4 * R); c = np.concatenate([[0], np.cumsum((y**2).sum(1))]); i = np.arange(0, len(x) - n, n // 4); p = (c[i + n] - c[i]) / n; L = -.691 + 10 * np.log10(p + 1e-12); p = p[L > -70]; g = -.691 + 10 * np.log10(p.mean()) - 10; return -.691 + 10 * np.log10(p[-.691 + 10 * np.log10(p) > g].mean())
