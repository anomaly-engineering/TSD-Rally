# Makes the spectators and their things and writes them to Import/People for people_import.py.
#   python make.py            all of them, four at a time (about five minutes)
#   python make.py Ann Bob    only these, in this process; add "show" for pictures, "only" for pictures without files
import json
import os
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', 'Import', 'People')
sys.path.insert(0, HERE)


def write(path, name, mesh, w):
    """glTF with colour + openness, uv0 roughness and whose colour, uv1 chest and head, uv2 left and right arm."""
    import numpy as np
    from lib import unit
    v, n, c, m, e, t = mesh.data()
    turn = lambda q: np.stack([-q[:, 2], q[:, 1], q[:, 0]], -1).astype('<f4')
    P, N = turn(v), turn(unit(n))
    assert np.isfinite(P).all() and np.isfinite(N).all(), name
    f = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]])
    good = np.linalg.norm(f, axis=1) > 1e-12
    t, f = t[good].copy(), f[good]
    flip = (f * N[t].sum(1)).sum(1) < 0
    t[flip] = t[flip][:, [0, 2, 1]]
    bin_, views, acc, at = bytearray(), [], [], {}

    def add(key, a, kind, target=34962, **x):
        while len(bin_) % 4:
            bin_.append(0)
        views.append(dict(buffer=0, byteOffset=len(bin_), byteLength=a.nbytes, target=target))
        bin_.extend(a.tobytes())
        acc.append(dict(bufferView=len(views) - 1, componentType=5125 if key == 'I' else 5126, count=a.size if kind == 'SCALAR' else len(a), type=kind, **x))
        if key != 'I':
            at[key] = len(acc) - 1
        return len(acc) - 1
    add('POSITION', P, 'VEC3', min=P.min(0).tolist(), max=P.max(0).tolist())
    add('NORMAL', N, 'VEC3')
    add('COLOR_0', np.clip(c, 0, 1).astype('<f4'), 'VEC4')
    add('TEXCOORD_0', np.stack([m[:, 0], m[:, 1] + .5], -1).astype('<f4'), 'VEC2')
    add('TEXCOORD_1', w[:, :2].astype('<f4').copy(), 'VEC2')
    add('TEXCOORD_2', w[:, 2:].astype('<f4').copy(), 'VEC2')
    ix = add('I', t.astype('<u4').ravel(), 'SCALAR', 34963)
    while len(bin_) % 4:
        bin_.append(0)
    js = json.dumps(dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=name, mesh=0)], meshes=[dict(name=name, primitives=[dict(attributes=at, indices=ix, material=0)])],
                         materials=[dict(name='People', pbrMetallicRoughness={})], accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(bin_))])).encode()
    js += b' ' * (-len(js) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<5I', 0x46546C67, 2, 28 + len(js) + len(bin_), len(js), 0x4E4F534A) + js + struct.pack('<2I', len(bin_), 0x004E4942) + bytes(bin_))


def one(name, how):
    import look
    import who
    mesh, w, move, tint = who.make(name)
    if how:
        far = 85 if how == 'near' else 50
        who_h = float(max(v[:, 1].max() for v in mesh.v))
        views = [(-20, 4.5, 1.5, (0, .5 * who_h, 0), 50), (55, 4.5, 1.5, (0, .5 * who_h, 0), 50), (170, 4.5, 1.5, (0, .5 * who_h, 0), 50), (-10, 3, 1.6, (0, who_h - .33, 0), 85)]
        look.show([(mesh, tint, 0, 0, 0)], name, views, res=(480, 800), samples=20)
    if how != 'only':
        look.shade(mesh)
        write(os.path.join(OUT, name + '.glb'), name, mesh, w)
        json.dump(move, open(os.path.join(OUT, name + '.json'), 'w'))
    print('MADE', name, sum(map(len, mesh.t)), 'triangles')


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    names = [a for a in sys.argv[1:] if a not in ('show', 'only', 'near')]
    how = next((a for a in sys.argv[1:] if a in ('show', 'only', 'near')), '')
    if len(names) == 1:
        one(names[0], how)
    else:
        import who
        todo, busy = names or list(who.ALL), []
        while todo or busy:
            while todo and len(busy) < 4:
                busy.append(subprocess.Popen([sys.executable, os.path.abspath(__file__), todo.pop(0)] + ([how] if how else []), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, creationflags=0x4000 if os.name == 'nt' else 0))
            p = busy.pop(0)
            out = p.communicate()[0]
            print('\n'.join(l for l in out.splitlines() if l.startswith(('MADE', 'PICTURE'))) if p.returncode == 0 else out[-1500:], flush=True)
