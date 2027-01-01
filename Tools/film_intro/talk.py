# Speaks passages with Chatterbox (MIT), in the voice of a short sample, several takes at once. HOME is the folder with chatterbox and voice in it.
import sys, os, json, time; HOME = os.environ.get('RALLYTOOLS', os.path.join(os.path.expanduser('~'), 'RallyTools')); sys.path.insert(0, os.path.join(HOME, 'voice', 'lib'))
import numpy as np, onnxruntime as ort
D = os.path.join(HOME, 'chatterbox') + os.sep
T = json.load(open(D + 'tokenizer.json', encoding='utf-8')); V = T['model']['vocab']; RANK = {tuple(m.split(' ')) if isinstance(m, str) else tuple(m): i for i, m in enumerate(T['model']['merges'])}
def ids(s):
    w = list(s)
    while True:
        p = [(RANK.get((a, b), 1e9), i) for i, (a, b) in enumerate(zip(w, w[1:]))]
        if not p or min(p)[0] == 1e9: break
        i = min(p)[1]; w[i:i + 2] = [w[i] + w[i + 1]]
    return [V.get(q, 1) for q in w]
so = ort.SessionOptions(); so.intra_op_num_threads = int(os.environ.get('THREADS', 10)); S = lambda n: ort.InferenceSession(D + os.path.join('onnx', f'{n}.onnx'), so, providers=['CPUExecutionProvider'])
class Talker:
    def __init__(s, sample): s.emb = S('embed_tokens'); s.lm = S('language_model_fp16'); e = S('speech_encoder'); s.cond, s.tok, s.who, s.feat = e.run(None, {'audio_values': sample[None].astype(np.float32)}); s.dec = S('conditional_decoder'); s.out = [o.name for o in s.lm.get_outputs()]
    def say(s, words, takes=5, lively=.6, heat=.75, seed=1, longest=700, lead='', sound=None):
        rng = np.random.default_rng(seed); x = np.array([[6563, 255] + ids((lead + ' ' + words).strip()) + [0, 6561, 6561]] * takes, np.int64); pos = np.where(x >= 6561, 0, np.arange(x.shape[1])[None] - 1); ex = np.full(takes, lively, np.float32)
        h = np.concatenate([np.repeat(s.cond, takes, 0), s.emb.run(None, {'input_ids': x, 'position_ids': pos, 'exaggeration': ex})[0]], 1)
        if lead:
            q = np.asarray(s.tok if sound is None else sound).reshape(-1, 1).astype(np.int64); P = len(q); y = s.emb.run(None, {'input_ids': q, 'position_ids': np.arange(1, P + 1, dtype=np.int64)[:, None], 'exaggeration': np.full(P, lively, np.float32)})[0].reshape(1, P, -1); h = np.concatenate([h, np.repeat(y, takes, 0)], 1)
        else: P = 0
        past = {n.replace('present', 'past_key_values'): ort.OrtValue.ortvalue_from_numpy(np.zeros((takes, 16, 0, 64), np.float16)) for n in s.out[1:]}
        got = [[] for _ in range(takes)]; live = np.ones(takes, bool); seen = np.zeros((takes, 8194), bool); seen[:, 6561] = True; n = h.shape[1]; O = ort.OrtValue.ortvalue_from_numpy
        for i in range(longest):
            r = s.lm.run_with_ort_values(s.out, {'inputs_embeds': O(h), 'attention_mask': O(np.ones((takes, n), np.int64)), **past}); z = r[0].numpy()[:, -1].astype(np.float64); past = {a.replace('present', 'past_key_values'): v for a, v in zip(s.out[1:], r[1:])}
            z = np.where(seen, np.where(z < 0, z * 1.2, z / 1.2), z) / heat; z[:, 6563:] = -1e9; z[:, 6561] = -1e9; p = np.exp(z - z.max(1, keepdims=True)); p[p < .05] = 0; p /= p.sum(1, keepdims=True); t = np.array([rng.choice(8194, p=q) for q in p])
            for k in range(takes):
                if live[k]:
                    if t[k] == 6562: live[k] = False
                    else: got[k].append(int(t[k]))
            if not live.any(): break
            seen[np.arange(takes), t] = True; h = s.emb.run(None, {'input_ids': t[:, None].astype(np.int64), 'position_ids': np.full((takes, 1), P + i + 1, np.int64), 'exaggeration': ex})[0]; n += 1
        s.got = got
        return [(None if live[k] or len(got[k]) < 5 else s.dec.run(None, {'speech_tokens': np.concatenate([s.tok, np.array([got[k]], np.int64)], 1), 'speaker_embeddings': s.who, 'speaker_features': s.feat})[0].reshape(-1)) for k in range(takes)]
def mel(x, R=24000):
    f = np.lib.stride_tricks.sliding_window_view(np.pad(x, 300), 600)[::240] * np.hanning(600); P = np.abs(np.fft.rfft(f, 1024)) ** 2; m = lambda q: 2595 * np.log10(1 + q / 700); e = np.linspace(m(80), m(7600), 34); h = m(np.fft.rfftfreq(1024, 1 / R))
    B = np.array([np.clip(np.minimum((h - e[i]) / (e[i + 1] - e[i]), (e[i + 2] - h) / (e[i + 2] - e[i + 1])), 0, None) for i in range(32)]); L = np.log(P @ B.T + 1e-4); C = L @ np.cos(np.pi * np.outer(np.arange(32) + .5, np.arange(1, 14)) / 32); return (C - C.mean(0)) / C.std(0)
def match(x, y):                 # how far two readings of the same words are apart, and which moment belongs to which (10 ms steps)
    a, b = mel(x), mel(y); C = np.sqrt(((a[:, None] - b[None]) ** 2).mean(2)); n, m = C.shape; A = np.full((n + 1, m + 1), 1e9); A[0, 0] = 0
    for i in range(1, n + 1):
        u = np.minimum(A[i - 1, :-1], A[i - 1, 1:] + .15); row = A[i]; c = C[i - 1]
        for j in range(1, m + 1): v = row[j - 1] + .15; w = u[j - 1]; row[j] = c[j - 1] + (w if w < v else v)
    i, j, way = n, m, []
    while i and j: way.append((i - 1, j - 1)); k = np.argmin([A[i - 1, j - 1], A[i - 1, j] + .15, A[i, j - 1] + .15]); i, j = (i - 1, j - 1) if k == 0 else (i - 1, j) if k == 1 else (i, j - 1)
    return A[n, m] / len(way), way[::-1]
