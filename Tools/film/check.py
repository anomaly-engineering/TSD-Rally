# Reads the finished film back from its file and says what is in it; saves pictures of it to look at.
# usage: python check.py <film.mp4> <folder for the pictures> [how many]
import bpy, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import cut, aud
import numpy as np
film, to = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2]); many = int(sys.argv[3]) if len(sys.argv) > 3 else 12; os.makedirs(to, exist_ok=True)
c = bpy.data.movieclips.load(film); n = c.frame_duration; fps = c.fps; print(f"picture: {c.size[0]} x {c.size[1]}, {fps:.2f} a second, {n} frames, {n / fps:.2f} s, {os.path.getsize(film) / 1e6:.1f} MB, {os.path.getsize(film) * 8 / (n / fps) / 1e6:.1f} Mbit/s")
s = aud.Sound(film); rate, ch = s.specs; x = s.resample(48000, 2).data()[:, :2].astype(float); print(f"sound: {rate:.0f} Hz, {ch} channels, {len(x) / 48000:.2f} s, {cut.weigh(x):.1f} LUFS, peak {20 * np.log10(np.abs(x).max()):.2f} dB, samples at full scale {int((np.abs(x) > .999).sum())}")
S = bpy.context.scene; S.render.resolution_x, S.render.resolution_y = c.size; S.render.resolution_percentage = 100; S.view_settings.view_transform = 'Standard'; S.render.use_sequencer = True; S.sequence_editor_create().strips.new_movie(name='film', filepath=film, channel=1, frame_start=1)
S.render.image_settings.file_format = 'JPEG'; S.render.image_settings.quality = 90
for i in range(many): f = int((i + .5) * n / many); S.frame_set(f + 1); S.render.filepath = os.path.join(to, f'film{i:02d}_{f / fps:05.1f}s.jpg'); bpy.ops.render.render(write_still=True)