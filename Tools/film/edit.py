# Cuts the film: mixes the sound, lays the pictures, captions and cards on one another with Blender's sequencer and writes an ordinary mp4.
# usage: python edit.py <work folder> <film.mp4> [every]      every: only each n-th picture was taken (a rough cut)
import bpy, sys, os, glob, wave
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import cut
work, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]); every = int(sys.argv[3]) if len(sys.argv) > 3 else 1
F = cut.load(work); fps = F['fps']; total = sum(s['frames'] for s in F['shots']); R = 48000; shots = os.path.join(work, 'rough' if every > 1 else 'shots'); here = os.path.dirname(os.path.abspath(__file__)); N = int(F['length'] * R)

# ---- sound
def read(p):
    with wave.open(p) as w: x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float) / 32768; c = w.getnchannels(); assert w.getframerate() == R; return x.reshape(-1, c) if c == 2 else np.stack([x, x], 1)
def put(to, x, at): a = int(round(at * R)); b = max(0, -a); e = min(len(x), len(to) - a); to[a + b:a + e] += x[b:e]
def ends(x, a, b): x = x.copy(); n, m = int(a * R), int(b * R); x[:n] *= np.linspace(0, 1, n)[:, None] ** .5; x[-m:] *= np.linspace(1, 0, m)[:, None] ** .5; return x
def smooth(g, up, down):          # follows quickly one way and slowly the other, on a grid of 10 ms
    o = np.empty_like(g); v = g[0]
    for i, q in enumerate(g): v += (q - v) * (1 - np.exp(-.01 / (down if q < v else up))); o[i] = v
    return o
def curve(points): t = np.arange(0, F['length'] + .02, .01); return np.interp(t, *zip(*points)) if points else np.ones(len(t))
def spread(g): return np.interp(np.arange(N) / R, np.arange(len(g)) * .01, g)[:, None]

voice, car, music = np.zeros((N, 2)), np.zeros((N, 2)), np.zeros((N, 2)); talk = np.zeros(int(F['length'] * 100) + 2)
for s in F['said']: put(voice, read(os.path.join(work, 'voice', s['file'])), s['at']); talk[max(0, int(s['at'] * 100) - 12):int(s['end'] * 100) + 8] = 1
level = F['mix']
for s in F['shots']:
    p = os.path.join(shots, s['id'] + '.wav')
    if os.path.exists(p): put(car, ends(read(p)[:int(s['frames'] / fps * R)], .06, .06) * s.get('car_level', 1), F['start'][s['id']])
if F['music']:
    import aud
    raw = aud.Sound(os.path.join(here, '..', '..', F['track'])).resample(R, 2).data()[:, :2].astype(float)
    for m in F['music']:
        at = cut.when(F, m); a = int(m['from'] * R); x = raw[a:a + int(min(m['len'], F['length'] - at) * R)]; put(music, ends(x, m.get('in', .02), m.get('out', .02)) * m.get('level', 1), at)
# ---- a small mixing desk. Levels are followed every 2 ms.
H = R // 500; fq = np.fft.rfftfreq(N, 1 / R)
def level_of(x): n = -(-len(x) // H); y = np.zeros(n * H); y[:len(x)] = (x ** 2).mean(1); return np.sqrt(np.convolve(y.reshape(n, H).mean(1), np.ones(5) / 5, 'same')) + 1e-6
def ride(want, fast, slow):       # want: dB to take away; quickly down, slowly back
    o = np.empty_like(want); v = 0.0; a, b = np.exp(-.002 / fast), np.exp(-.002 / slow)
    for i, q in enumerate(want): k = a if q > v else b; v = q + (v - q) * k; o[i] = v
    return o
def fine(db_): return np.interp(np.arange(N), np.arange(len(db_)) * H + H / 2, 10 ** (-db_ / 20))[:, None]
def press(x, above, ratio, fast, slow, knee=6):      # a compressor; above: dB over which it works, counted from the loud parts of this very sound
    e = 20 * np.log10(level_of(x)); top = np.percentile(e[e > e.max() - 30], 90); d = e - (top + above); over_ = np.where(d < -knee / 2, 0, np.where(d > knee / 2, d, (d + knee / 2) ** 2 / (2 * knee))) * (1 - 1 / ratio); g = ride(over_, fast, slow); return x * fine(g), g
def tone(x, *bands):              # each: middle in Hz, width in octaves, dB
    g = np.zeros(len(fq))
    for f0, wide, d in bands: g += d * np.exp(-.5 * (np.log2(np.maximum(fq, 1) / f0) / wide) ** 2)
    return np.fft.irfft(np.fft.rfft(x, axis=0) * (10 ** (g / 20))[:, None], N, axis=0)
def band(x, lo, hi): return np.fft.irfft(np.fft.rfft(x, axis=0) * (1 / np.sqrt(1 + (lo / np.maximum(fq, 1)) ** 6) / np.sqrt(1 + (fq / hi) ** 6))[:, None], N, axis=0)
rms = lambda x, on: 20 * np.log10(np.sqrt((x[on] ** 2).mean()) + 1e-9)
said = np.interp(np.arange(N) / R, np.arange(len(talk)) * .01, talk) > .5

# The narrator: rumble out, a little chest, less box, clearer consonants; sharp s sounds held back; evened out; then a small room so that it does not sound glued onto the film.
voice = band(voice, 72, 20000); voice = tone(voice, (170, .7, 2.0), (420, .6, -2.5), (3000, .8, 2.0), (10500, .6, 1.5))
hiss = band(voice, 5200, 9500); e, h = level_of(voice), level_of(hiss); voice = voice - hiss * (1 - fine(ride(np.clip(20 * np.log10(h / e) + 11, 0, 7) * (e > .01), .002, .05)))
voice, g1 = press(voice, -9, 2.0, .012, .18); voice, g2 = press(voice, -2, 3.0, .003, .07); voice = np.tanh(voice / np.abs(voice).max() * 1.5) / 1.5
dice = np.random.default_rng(4); n = int(.32 * R); t = np.arange(n) / R; tail = dice.standard_normal((n, 2)) * np.exp(-t / .055)[:, None] * (t > .009)[:, None]
for d, q in ((.011, 5), (.017, -4), (.023, 3.4), (.031, -2.6)): tail[int(d * R), 0] += q * 3; tail[int((d + .0023) * R), 1] += q * 3
tail /= np.sqrt((tail ** 2).sum(0)); m = N + n; room = np.fft.irfft(np.fft.rfft(voice, m, axis=0) * np.fft.rfft(tail, m, axis=0), m, axis=0)[:N]; voice = voice + band(room, 220, 6500) * 10 ** (level.get('room', -17) / 20)
voice *= 10 ** ((-20 - rms(voice, said)) / 20)

# Music and car: evened out by themselves, then the voice pushes them down. It opens the way just before a word, holds between sentences and lets them back slowly, so nothing pumps.
music, g3 = press(music, -9, 2.0, .025, .30); car, g4 = press(car, -12, 2.5, .010, .20)
e = 20 * np.log10(level_of(voice)); key = np.clip((e + 42) / 14, 0, 1); ahead, hold = int(.14 * 500), int(.55 * 500); key = np.lib.stride_tricks.sliding_window_view(np.pad(key, (hold, ahead)), hold + ahead + 1).max(1); duck = ride(key, .07, .55)
loudest = np.abs(music).max(1) > 1e-4; free = ~said & loudest; music *= 10 ** ((level['music_db'] - 20 - rms(music, free)) / 20); car *= 10 ** ((level['car_db'] - 20 - rms(car, ~said & (np.abs(car).max(1) > 1e-4))) / 20)
hush = np.ones(N)
for h in F.get('hush', []):       # places where the music steps back for something else, such as the co-driver
    t = np.arange(N) / R; a = cut.when(F, h); b = a + h['len']; hush = np.minimum(hush, 1 - (1 - h['level']) * np.clip(np.minimum((t - a) / .35, (b - t) / .5) + 1, 0, 1) * ((t > a - .35) & (t < b + .5)))
music = (music - band(music, 900, 4500) * (1 - fine(duck * level['music_clear']))) * fine(duck * level['music_duck']) * hush[:, None]; car = car * fine(duck * level['car_duck'])
mix = voice + music + car; mix, g5 = press(mix, -6, 1.6, .030, .25); gain = 10 ** ((level['loudness'] - cut.weigh(mix)) / 20); mix *= gain
# A limiter that sees 5 ms ahead keeps the peaks below full scale without a trace of clipping.
top = .80; pk = np.abs(mix).max(1); need = np.minimum(1, top / np.maximum(pk, 1e-9)); b = 48; m = np.pad(need, (0, -N % b), constant_values=1).reshape(-1, b).min(1); m = np.minimum.reduce([np.roll(m, k) for k in range(-6, 7)]); m = np.convolve(np.pad(m, 6, mode='edge'), np.ones(13) / 13, 'valid'); w = np.interp(np.arange(N), np.arange(len(m)) * b + b / 2, m)
mix *= w[:, None]; mix *= np.minimum(1, np.minimum(np.arange(N) / (.05 * R), (N - np.arange(N)) / (.25 * R)))[:, None]
print(f"sound: {cut.weigh(mix):.1f} LUFS, peak {20 * np.log10(np.abs(mix).max()):.1f} dB, limiter at most {20 * np.log10(w.min()):.1f} dB, compressors at most: voice {g1.max() + g2.max():.1f}, music {g3.max():.1f}, car {g4.max():.1f}, all {g5.max():.1f} dB")
print(f"while the narrator speaks: voice {rms(voice, said):.1f} dB, music {rms(music, said):.1f}, car {rms(car, said):.1f}; in between: music {rms(music, free):.1f}, car {rms(car, ~said):.1f}")
e = 20 * np.log10(level_of(mix)); s_ = lambda x: 20 * np.log10(np.sqrt(np.convolve(level_of(x) ** 2, np.ones(1500) / 1500, 'same')) + 1e-6); L3 = s_(mix)[500:-1000]; print(f"loudness of 3 s stretches: from {np.percentile(L3, 5):.1f} to {np.percentile(L3, 95):.1f} dB")
for q in F['said']: a, b = int(q['at'] * R), int(q['end'] * R); d = rms(voice[a:b], slice(None)) - 10 * np.log10(10 ** (rms(music[a:b], slice(None)) / 10) + 10 ** (rms(car[a:b], slice(None)) / 10)); print(f"   {d:5.1f} dB clear of the rest: {q['text']}") if d < 11 else None
sound = os.path.join(work, 'mix.wav')
with wave.open(sound, 'wb') as q: q.setnchannels(2); q.setsampwidth(2); q.setframerate(R); q.writeframes((np.clip(mix, -1, 1) * 32767).astype('<i2').tobytes())

if os.environ.get('SOUND_ONLY'): sys.exit(0)

# ---- picture
S = bpy.context.scene; S.render.fps = fps; S.render.resolution_x, S.render.resolution_y = F['size']; S.render.resolution_percentage = 100; S.frame_start, S.frame_end = 1, total
S.view_settings.view_transform = 'Standard'; S.view_settings.look = 'None'; S.display_settings.display_device = 'sRGB'; S.sequencer_colorspace_settings.name = 'sRGB'; S.render.use_sequencer = True; S.render.use_compositing = False; S.render.film_transparent = False; S.render.dither_intensity = 0
E = S.sequence_editor_create(); T = E.strips
def fade(x, a, b, up, down, top=1.0):
    for t, v in ((a, 0 if up else top), (a + up, top), (b - down, top), (b, 0 if down else top)): x.blend_alpha = v; x.keyframe_insert('blend_alpha', frame=t)
at = 1
for k, s in enumerate(F['shots']):
    fs = sorted(glob.glob(os.path.join(shots, s['id'], '*.png'))); need = -(-s['frames'] // every); assert len(fs) >= need, f"{s['id']}: {len(fs)} pictures of {need}; film it again"
    if every == 1:
        x = T.new_image(name=s['id'], filepath=fs[0], channel=1, frame_start=at, fit_method='FIT')
        for p in fs[1:need]: x.elements.append(os.path.basename(p))
    else:
        for i in range(need): x = T.new_image(name=f"{s['id']}{i}", filepath=fs[i], channel=1, frame_start=at + i * every, fit_method='FIT'); x.right_handle = min(at + (i + 1) * every, at + s['frames'])
    at += s['frames']
over = os.path.join(work, 'over')
def lay(p, a, b, ch, up, down): x = T.new_image(name=os.path.basename(p), filepath=p, channel=ch, frame_start=a, fit_method='ORIGINAL'); x.right_handle = b; x.blend_type = 'ALPHA_OVER'; fade(x, a, b, up, down); return x
fr = lambda t: int(round(t * fps)) + 1
for i, c in enumerate(F['cards']):
    a = fr(cut.when(F, c)); b = min(fr(cut.when(F, c) + c['len']), total + 1); x = lay(os.path.join(over, f'card{i:02d}.png'), a, b, 3 + i % 2, c.get('up', 12), c.get('down', 12))
    if c['kind'] in ('title', 'word'):      # slides in the way the letters lean and settles
        for t, v in ((a, -70), (a + 9, -14), (a + 26, 0)): x.transform.offset_x = v * F['size'][0] / 1920; x.transform.keyframe_insert('offset_x', frame=t)
for i, s in enumerate(F['said']):
    if s['text'] in F.get('no_caption', []): continue
    follow = F['said'][i + 1]['at'] if i + 1 < len(F['said']) else 1e9; e = min(max(s['end'] + .35, s['at'] + 1.0), follow); lay(os.path.join(over, f'cap{i:02d}.png'), fr(s['at'] - .05), min(fr(e - .05), total + 1), 5 + i % 2, 5, 5 if follow > s['end'] + .5 else 0)
b = T.new_effect(name='dark', type='COLOR', channel=8, frame_start=1, length=total); b.color = (0, 0, 0); b.blend_type = 'ALPHA_OVER'
for t, v in ((1, 1), (1 + int(.45 * fps), 0), (total - int(.9 * fps), 0), (total - 6, 1)): b.blend_alpha = v; b.keyframe_insert('blend_alpha', frame=t)
T.new_sound(name='mix', filepath=sound, channel=9, frame_start=1)
r = S.render; r.image_settings.media_type = 'VIDEO'; r.image_settings.file_format = 'FFMPEG'; q = r.ffmpeg; q.format = 'MPEG4'; q.codec = 'H264'; q.constant_rate_factor = 'NONE'; rate = F['megabits'] * 1000; q.video_bitrate = int(rate); q.maxrate = int(rate * 1.6); q.minrate = 0; q.buffersize = int(rate * 2); q.gopsize = fps; q.use_max_b_frames = True; q.max_b_frames = 2; q.ffmpeg_preset = 'GOOD' if every > 1 else 'BEST'; q.audio_codec = 'AAC'; q.audio_bitrate = 256; q.audio_mixrate = R; q.audio_channels = 'STEREO'
r.use_file_extension = False; r.filepath = out; S.render.threads_mode = 'AUTO'; os.makedirs(os.path.dirname(out), exist_ok=True)
import time; t0 = time.time(); bpy.ops.render.render(animation=True); print(f"{out}: {total} frames, {total / fps:.1f} s, {os.path.getsize(out) / 1e6:.1f} MB, encoded in {(time.time() - t0) / 60:.1f} min")