// Real bumpers, headlights, tail lights and grilles, fitted to the surface of a car body from models.js.
// The openings (S.open, in garage.js) are cut into the shell by the same numbers.
// Ids in the material: 8 bumper paint, 9 lens, 11 lamp that is always lit, 12 tail and brake light, 13 indicator.
import { Solid } from './models.js';
const lerp = (a, b, t) => a + (b - a) * t, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), sm = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const BLK = [.014, .014, .015], GLOSS = [.25, 0, 0], PLA = [.6, 0, 0], CHR = [.80, .81, .83], MIR = [.09, 1, 0];

/** Nearest or farthest hit of a level ray (one that stays at its height) with a mesh, looking only at triangles within a range of z. */
function caster(solids, z0, z1) {
  const STEP = .02, bins = new Map(); for (const s of solids) for (let k = 0; k < s.i.length; k += 3) { const p = [0, 1, 2].map(j => { const o = s.i[k + j] * 12; return [s.v[o], s.v[o + 1], s.v[o + 2]]; }); if (Math.max(p[0][2], p[1][2], p[2][2]) < z0 || Math.min(p[0][2], p[1][2], p[2][2]) > z1) continue; const T = [...p[0], p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2], p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]]; for (let b = Math.floor(Math.min(p[0][1], p[1][1], p[2][1]) / STEP); b <= Math.floor(Math.max(p[0][1], p[1][1], p[2][1]) / STEP); b++) { if (!bins.has(b)) bins.set(b, []); bins.get(b).push(...T); } }
  return (ox, oy, oz, dx, dy, dz, far = false) => {
    const A = bins.get(Math.floor(oy / STEP)) || []; let best = far ? -1 : 1e9; for (let k = 0; k < A.length; k += 9) {
      const ax = A[k + 3], ay = A[k + 4], az = A[k + 5], bx = A[k + 6], by = A[k + 7], bz = A[k + 8], px = -dz * by, py = dz * bx - dx * bz, pz = dx * by, det = ax * px + ay * py + az * pz; if (Math.abs(det) < 1e-12) continue;
      const sx = ox - A[k], sy = oy - A[k + 1], sz = oz - A[k + 2], u = (sx * px + sy * py + sz * pz) / det; if (u < -1e-6 || u > 1.000001) continue; const qx = sy * az - sz * ay, qy = sz * ax - sx * az, qz = sx * ay - sy * ax, v = (dx * qx + dz * qz) / det; if (v < -1e-6 || u + v > 1.000001) continue; const t = (bx * qx + by * qy + bz * qz) / det; if (t > 0 && (far ? t > best : t < best)) best = t;
    } return best > 0 && best < 1e8 ? best : null;
  };
}
/** Points round a box with round corners, closed, none further apart than 2 cm. */
function rim([cx, cy, hx, hy, r, slope = 0]) {
  const c = []; for (let q = 0; q < 4; q++) { const sx = q === 0 || q === 3 ? 1 : -1, sy = q < 2 ? 1 : -1; for (let k = 0; k <= 7; k++) { const a = (q + k / 7) * Math.PI / 2; c.push([sx * (hx - r) + r * Math.cos(a), sy * (hy - r) + r * Math.sin(a)]); } } c.push(c[0]);
  const out = []; for (let k = 0; k < c.length - 1; k++) { const [a, b] = [c[k], c[k + 1]], n = Math.max(1, Math.ceil(Math.hypot(b[0] - a[0], b[1] - a[1]) / .02)); for (let j = 0; j < n; j++) out.push([lerp(a[0], b[0], j / n), lerp(a[1], b[1], j / n)]); } out.push(out[0]);
  return out.map(([x, y]) => [cx + x, cy + y + slope * (cx + x - .6)]);
}

/** Round spotlights with a housing, a reflector and a clear glass, facing forward. at: middle of each glass. */
export function buildPods(s, lens, at, r) {
  for (const [x, y, z] of at) {
    s.grid((u, v) => { const a = u * 2 * Math.PI, [d, k] = [[.85, .001], [.80, .45], [.55, .80], [.12, 1], [0, 1.0], [.02, .93]][Math.round(v * 5)]; return [x + r * k * Math.cos(a), y + r * k * Math.sin(a), z + r * d]; }, 32, 5, BLK, [.35, 0, 0], [x, y, z + r * .3], true);
    s.grid((u, v) => { const a = u * 2 * Math.PI; return [x + r * .93 * v * Math.cos(a), y + r * .93 * v * Math.sin(a), z + r * (.03 + .50 * (1 - v * v))]; }, 32, 10, CHR, MIR, [x, y, z + 4], true); s.ellipsoid([x, y, z + r * .30], [r * .17, r * .17, r * .14], [1, .96, .88], [.2, 0, 11], 14); s.tube([[x - r * .9, y, z + r * .16], [x + r * .9, y, z + r * .16]], r * .03, BLK, GLOSS, 6);
    lens.grid((u, v) => { const a = u * 2 * Math.PI; return [x + r * .95 * v * Math.cos(a), y + r * .95 * v * Math.sin(a), z - r * .10 * (1 - v * v)]; }, 32, 8, [.9, .92, .95], [.05, 0, 9], [x, y, z + 4], true);
  }
}

export function buildParts(shell, S) {
  const Q = S.open, front = new Solid(), rear = new Solid(), lens = new Solid();
  const noseCast = caster([shell], -9, -1.35), tailCast = caster([shell], 1.4, 9);
  // Depth of a surface seen from straight ahead (side -1) or straight behind (+1); outside its edge, the nearest point towards the middle.
  const seen = (cast, side) => { const memo = new Map(); return (x, y) => { const key = Math.round(x * 5000) + ',' + Math.round(y * 5000); if (memo.has(key)) return memo.get(key); let z = null; for (let k = 0; k < 24 && z === null; k++) { const f = 1 - k * .012, t = cast(x * f, lerp(.08, y, f), side * 4, 0, 0, -side); if (t !== null) z = side * (4 - t); } if (z === null) z = side * 1.95; memo.set(key, z); return z; }; };
  const nose = seen(noseCast, -1), tail = seen(tailCast, 1);

  // ---- bumpers: a skin of their own, standing 4 cm off the body and wrapped round to the wheel arches
  const skin = (s, cast, side) => {
    const oz = side < 0 ? -1.35 : 1.45, end = side < 0 ? 1.345 : 1.17, prof = [[0, -.075], [.05, -.012], [.13, .030], [.30, .046], [.62, .044], [.84, .037], [.95, .026], [1, -.014]], lo = -.272, hi = .020;
    const off = v => { let i = 0; while (i < prof.length - 2 && v > prof[i + 1][0]) i++; const t = sm(prof[i][0], prof[i + 1][0], v); return lerp(prof[i][1], prof[i + 1][1], t); }, NU = 200, NV = 40, memo = [];
    s.grid((u, v) => { const t = u * 2 - 1, a = t * end, y = lerp(lo, hi, v), sx = Math.sin(a), cz = side * Math.cos(a), i = Math.round(u * NU), yy = Math.max(y, -.07), key = i + ',' + Math.round(yy * 1e4); memo[key] ??= cast(0, yy, oz, sx, 0, cz, true) ?? .8; const r = memo[key] + off(v) * lerp(1, .3, sm(.80, 1, Math.abs(t))); return [sx * r, y, oz + cz * r]; }, NU, NV, [.5, .5, .5], [.4, .3, 8], [0, -.12, oz]);
  };
  skin(front, noseCast, -1); skin(rear, tailCast, 1);
  const chin = seen(caster([front], -9, -1.5), -1), sill = seen(caster([rear], 1.5, 9), 1);

  // ---- building blocks; side is -1 at the front, where "in" means +z
  const mid = c => { let x = 0, y = 0; for (let k = 0; k < c.length - 1; k++) { x += c[k][0]; y += c[k][1]; } return [x / (c.length - 1), y / (c.length - 1)]; };
  const flip = (c, m) => m < 0 ? c.map(([x, y]) => [-x, y]) : c;
  const bowl = (s, c, surf, side, deep, col, mat) => { const [mx, my] = mid(c), n = c.length - 1, L = [[1, 0], [.985, .45], [.93, 1], [.5, 1.04], [0, 1.05]]; s.grid((u, v) => { const [x, y] = c[Math.round(u * n)], [k, d] = L[Math.round(v * 4)], px = lerp(mx, x, k), py = lerp(my, y, k); return [px, py, surf(px, py) - side * (d * deep + .0005)]; }, n, 4, col, mat, [mx, my, 0], true); };
  const cover = (c, surf, side, col, lift = .002) => { const [mx, my] = mid(c), n = c.length - 1; lens.grid((u, v) => { const [x, y] = c[Math.round(u * n)], k = v * .985, px = lerp(mx, x, k), py = lerp(my, y, k); return [px, py, surf(px, py) + side * (lift + .006 * (1 - v ** 4))]; }, n, 10, col, [.05, 0, 9], [mx, my, 0], true); };
  const trimRing = (s, c, surf, side, r, col, mat, lift = 0) => s.tube(c.map(([x, y]) => [x, y, surf(x, y) + side * lift]), r, col, mat, 8, true);
  const dish = (s, x, y, z, side, r, col = CHR, mat = MIR) => { s.grid((u, v) => { const a = u * 2 * Math.PI; return [x + r * v * Math.cos(a), y + r * v * Math.sin(a), z - side * r * .75 * (1 - v * v)]; }, 32, 10, col, mat, [x, y, 0], true); const ring = []; for (let k = 0; k <= 32; k++) { const a = k / 32 * 2 * Math.PI; ring.push([x + r * Math.cos(a), y + r * Math.sin(a), z]); } s.tube(ring, .0035, CHR, [.2, 1, 0], 8, true); };
  const glow = (s, x, y, z, r, id, col) => s.ellipsoid([x, y, z], [r, r, r * .8], col, [.2, 0, id], 16);
  const inset = (surf, side, x, y, r) => { const z = [surf(x - r, y), surf(x + r, y), surf(x, y - r), surf(x, y + r)]; return side < 0 ? Math.max(...z) + .010 : Math.min(...z) - .010; };

  // ---- headlights
  for (const m of [-1, 1]) {
    const c = flip(rim(Q.head), m), [hx, hy, hw, hh, , sl] = Q.head, Y = ax => hy + sl * (ax - .6);
    bowl(front, c, nose, -1, .095, [.030, .031, .034], [.3, .2, 0]); trimRing(front, c, nose, -1, .0055, BLK, PLA); cover(c, nose, -1, [.9, .92, .95]);
    const put = (ax, r) => { const z = inset(nose, -1, m * ax, Y(ax), r); dish(front, m * ax, Y(ax), z, -1, r); glow(front, m * ax, Y(ax), z + r * .42, r * .30, 11, [1, .95, .86]); return z; }, amber = ax => front.rbox([m * ax, Y(ax), nose(m * ax, Y(ax)) + .028], [.011, hh * .6, .008], .006, [.9, .32, .02], [.25, 0, 13]);
    if (S.lamp === 'round') { const r = hh * .84, z = put(hx, r); front.tube([[m * hx - r * .9, Y(hx), z - .004], [m * hx + r * .9, Y(hx), z - .004]], .003, BLK, GLOSS, 6); }
    else if (S.lamp === 'twin') { put(hx - hw * .47, hh * .80); put(hx + hw * .47, hh * .80); }
    else if (S.lamp === 'dual') { put(hx + hw * .33, Math.min(hh * .85, .050)); put(hx - hw * .47, Math.min(hh * .68, .040)); amber(hx + hw * .84); }
    else { // narrow lamps: two lenses, with a bright daytime line along the lower edge
      const r = hh * .62; for (const t of [-.42, .02, .44]) put(hx + hw * t, r); amber(hx + hw * .86); const p = []; for (let k = 0; k <= 14; k++) { const ax = lerp(hx - hw * .86, hx + hw * .88, k / 14), y = Y(ax) - hh * .80; p.push([m * ax, y, nose(m * ax, y) + .014]); } front.tube(p, .0045, [1, .97, .92], [.2, 0, 11], 8);
    }
  }
  // ---- grille and air intakes: a dark duct with a woven mesh or bars set into it
  const vent = (s, q, surf, side, bars, frame) => {
    for (const m of q[0] ? [-1, 1] : [1]) {
      const c = flip(rim(q), m), [cx, cy, hx, hy] = q; bowl(s, c, surf, side, .085, [.006, .006, .007], [.9, 0, 0]); trimRing(s, c, surf, side, frame ? .0075 : .006, frame ? CHR : BLK, frame ? [.16, 1, 0] : PLA, frame ? .002 : 0); const X = t => m * (cx + t * hx), D = side * -.022;
      if (bars === 2) for (let k = 0; k < 9; k++) { const x = X(lerp(-.84, .84, k / 8)); s.rbox([x, cy, surf(x, cy) - side * .012], [.018, hy * .90, .014], .010, [.5, .5, .5], [.4, .3, 10]); }
      else if (bars) for (let k = 1; k <= 3; k++) { const y = lerp(cy - hy, cy + hy, k / 4), p = []; for (let j = 0; j <= 24; j++) { const x = X(lerp(-.985, .985, j / 24)); p.push([x, y, surf(x, y) + D]); } s.tube(p, .006, [.10, .10, .105], [.28, .8, 0], 8); }
      else { const step = .024, W = hx * 2, H = hy * 2, n = Math.ceil((W + H) / step); for (const dir of [-1, 1]) for (let k = 1; k < n; k++) { const p = []; for (let j = 0; j <= 6; j++) { const y = lerp(-hy, hy, j / 6), x = -hx - hy + k * step + dir * y; p.push([x, y]); } const inIt = p.filter(([x]) => Math.abs(x) < hx * .995); if (inIt.length < 2) continue; s.tube(inIt.map(([x, y]) => { const px = m * (cx + x), py = cy + y; return [px, py, surf(px, py) + D]; }), .0021, [.035, .035, .037], [.45, .5, 0], 5); } }
    }
  };
  vent(front, Q.grille, nose, -1, S.slots ? 2 : S.bars ? 1 : 0, !S.box); for (const q of Q.intake) vent(front, q, chin, -1, false, false);

  // ---- tail lights
  for (const m of [-1, 1]) {
    const c = flip(rim(Q.tail), m), [tx, ty, tw, th, , sl] = Q.tail, Y = ax => ty + sl * (ax - .6), RED = [.75, .012, .008];
    bowl(rear, c, tail, 1, .060, [.10, .008, .008], [.3, 0, 0]); trimRing(rear, c, tail, 1, .0055, BLK, PLA); cover(c, tail, 1, [.42, .012, .010]);
    const bar = (x0, x1, y0, y1, r, id, col) => { const p = []; for (let k = 0; k <= 16; k++) { const ax = lerp(x0, x1, k / 16), y = lerp(y0, y1, k / 16) + sl * (ax - .6); p.push([m * ax, y, tail(m * ax, y) - .022]); } rear.tube(p, r, col, [.25, 0, id], 10); };
    const lamp = (x, y, r, id, col, red = true) => { const z = inset(tail, 1, m * x, y, r); dish(rear, m * x, y, z, 1, r, red ? [.55, .02, .015] : CHR, red ? [.15, .8, 0] : MIR); glow(rear, m * x, y, z - .010, r * .48, id, col); };
    if (S.tails === 'bars') { for (const d of [-.38, .30]) bar(tx - tw * .84, tx + tw * .82, ty + th * d, ty + th * d, Math.min(.0085, th * .20), 12, RED); }
    else if (S.tails === 'upright') { const n = tw > .055 ? [-.4, 0, .4] : [-.3, .3]; for (const x of n) bar(tx + tw * x, tx + tw * x, ty - th * .30, ty + th * .78, Math.min(.0085, tw * .17), 12, RED); lamp(tx, ty - th * .66, Math.min(tw * .55, .026), 13, [.9, .32, .02], false); }
    else if (S.tails === 'round1') { lamp(tx - tw * .05, ty + th * .22, th * .58, 12, RED); lamp(tx - tw * .05, ty - th * .66, th * .22, 13, [.9, .32, .02], false); }
    else { lamp(tx + tw * .53, ty, th * .55, 12, RED); lamp(tx + tw * .02, ty, th * .55, 12, RED); lamp(tx - tw * .55, ty, th * .48, 13, [.9, .32, .02], false); }
  }
  // ---- number plate, diffuser fins, exhaust surrounds
  { const px = S.plate || 0, z = tail(px, .13); rear.rbox([px, .125, z + .010], [.268, .062, .012], .008, BLK, PLA); rear.rbox([px, .125, z + .020], [.255, .050, .006], .004, [.70, .70, .68], [.4, 0, 0]); }
  for (const x of [-.24, -.08, .08, .24]) rear.rbox([x, -.235, sill(x, -.17) - .035], [.006, .045, .070], .005, BLK, PLA);
  for (const [x, y, r] of Q.pipe) { const m = 1; const p = []; for (let k = 0; k <= 28; k++) { const a = k / 28 * 2 * Math.PI, px = m * x + r * Math.cos(a), py = y + r * Math.sin(a); p.push([px, py, sill(px, py)]); } rear.tube(p, .006, BLK, PLA, 8, true); }
  // ---- lip under the front bumper
  { const p = []; for (let k = 0; k <= 40; k++) { const x = lerp(-.74, .74, k / 40); p.push([x, -.262, chin(x, -.20) - .012]); } front.tube(p, .010, BLK, PLA, 10); }
  return { front, rear, lens };
}
