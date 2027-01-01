# What film.json says, worked out: where each shot, sentence and card falls in the film. Shots are measured in beats of the music, so every cut falls on one.
#   python cut.py <list.json>     writes the shot list the game films from, with every shot exactly as many frames long as the film needs
import json, os, sys

def load(folder):
    here = os.path.dirname(os.path.abspath(__file__)); f = json.load(open(os.path.join(here, 'film.json'), encoding='utf-8')); beat = 60 / f['tempo']; at = 0.0; f['start'] = {}; f['first'] = {}; first = 0
    for s in f['shots']:
        at += s['beats']; end = round(at * beat * f['fps']); s['frames'] = end - first; s['len'] = s['frames'] / f['fps']; f['start'][s['id']] = first / f['fps']; f['first'][s['id']] = first; first = end
    f['length'] = first / f['fps']; f['folder'] = folder
    for c in f['cards']: c['len'] = c['beats'] * beat if 'beats' in c else c['len']
    v = os.path.join(folder, 'voice.json'); f['said'] = json.load(open(v, encoding='utf-8')) if os.path.exists(v) else []
    return f

def when(f, x): return f['start'][x['shot']] + x.get('t', 0) + x.get('beat', 0) * 60 / f['tempo']

def weigh(x):                     # loudness as broadcasters measure it (BS.1770), in LUFS
    import numpy as np; R = 48000; X = np.fft.rfft(x, axis=0); z = np.exp(-2j * np.pi * np.fft.rfftfreq(len(x), 1 / R) / R); H = (1.53512485958697 - 2.69169618940638 * z + 1.19839281085285 * z**2) / (1 - 1.69065929318241 * z + .73248077421585 * z**2) * (1 - 2 * z + z**2) / (1 - 1.99004745483398 * z + .99007225036621 * z**2)
    y = np.fft.irfft(X * H[:, None], len(x), axis=0); n = int(.4 * R); c = np.concatenate([[0], np.cumsum((y**2).sum(1))]); i = np.arange(0, len(x) - n, n // 4); p = (c[i + n] - c[i]) / n; L = -.691 + 10 * np.log10(p + 1e-12); p = p[L > -70]; g = -.691 + 10 * np.log10(p.mean()) - 10; return -.691 + 10 * np.log10(p[-.691 + 10 * np.log10(p) > g].mean())

if __name__ == '__main__': f = load(''); [s.update(len=s['len'] + s.get('tail', 0)) for s in f['shots']]; json.dump({'fps': f['fps'], 'size': f['size'], 'shots': f['shots']}, open(sys.argv[1], 'w', encoding='utf-8'), indent=1); print(f"{len(f['shots'])} shots, {f['length']:.2f} s")
