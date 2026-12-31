// The garage: five vehicle types with three body styles each. Coordinates as in models.js (metres, +X right, +Y up, -Z forward) before the
// per-type scaling in RallyGame.cpp (Fits); wheels sit at z -1.15 and 1.40 there, except on the buggy, which is drawn at its real size.
// Material ids used here: 1 painted shell, 2 windows and pillars, 10 body colour, 14 second colour; 8 to 13 see parts.js.
import { Solid, buildCar } from './models.js';
import { buildParts, buildPods } from './parts.js';
const lerp = (a, b, t) => a + (b - a) * t, clamp = (x, a, b) => Math.min(b, Math.max(a, x)), sm = (a, b, x) => { x = clamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); };
const BLK = [.016, .016, .017], PLA = [.62, 0, 0], MET = [.32, 1, 0], ANY = [.5, .5, .5], MAIN = [.4, .3, 10], SECOND = [.4, .3, 14], STEEL = [.35, .5, 0];
const hermite = keys => { const n = keys.length, m = keys.map((k, i) => { const a = keys[Math.max(0, i - 1)], b = keys[Math.min(n - 1, i + 1)]; return k.map((_, d) => d ? (b[d] - a[d]) / (b[0] - a[0]) : 0); }); return z => { let i = 0; while (i < n - 2 && z > keys[i + 1][0]) i++; const a = keys[i], b = keys[i + 1], h = b[0] - a[0], t = clamp((z - a[0]) / h, 0, 1), t2 = t * t, t3 = t2 * t; return a.map((_, d) => d ? (2 * t3 - 3 * t2 + 1) * a[d] + (t3 - 2 * t2 + t) * h * m[i][d] + (-2 * t3 + 3 * t2) * b[d] + (t3 - t2) * h * m[i + 1][d] : z); }; };
const spline2 = (pts, u) => { const n = pts.length - 1, k = clamp(u, 0, 1) * n, i = Math.min(Math.floor(k), n - 1), t = k - i, g = q => pts[clamp(q, 0, n)], [a, b, c, d] = [g(i - 1), g(i), g(i + 1), g(i + 2)]; return [0, 1].map(e => b[e] + .5 * t * (c[e] - a[e] + t * (2 * a[e] - 5 * b[e] + 4 * c[e] - d[e] + t * (3 * (b[e] - c[e]) + d[e] - a[e])))); };

// ---- profiles. Body: z, half width, bottom, shoulder, top. Roof: z, height.
const COUPE = [[-2.07, .62, -.15, .015, .055], [-1.97, .755, -.215, .105, .150], [-1.80, .815, -.255, .175, .235], [-1.45, .848, -.27, .255, .315], [-1.0, .862, -.28, .318, .375], [-.62, .868, -.28, .360, .418], [0, .870, -.28, .385, .44], [.8, .874, -.28, .400, .452], [1.4, .872, -.27, .415, .458], [1.8, .850, -.24, .422, .460], [2.08, .802, -.17, .412, .448], [2.19, .745, -.09, .375, .405]];
const SUV = [[-1.99, .640, -.17, .130, .190], [-1.90, .765, -.225, .205, .262], [-1.74, .825, -.255, .262, .325], [-1.45, .858, -.27, .312, .372], [-1.0, .868, -.28, .350, .405], [-.62, .870, -.28, .376, .424], [0, .872, -.28, .395, .44], [.8, .876, -.28, .408, .455], [1.4, .876, -.27, .418, .470], [1.75, .858, -.24, .424, .475], [2.0, .815, -.18, .415, .462], [2.10, .765, -.11, .385, .425]];
const HATCH = [[-1.95, .635, -.15, .030, .078], [-1.86, .762, -.215, .125, .178], [-1.70, .820, -.255, .198, .262], [-1.42, .850, -.27, .272, .332], [-1.0, .864, -.28, .328, .385], [-.62, .868, -.28, .362, .420], [0, .870, -.28, .388, .442], [.8, .876, -.28, .406, .456], [1.4, .875, -.27, .422, .466], [1.65, .856, -.24, .426, .468], [1.83, .812, -.17, .415, .455], [1.93, .757, -.10, .385, .42]];
const RETRO = [[-2.10, .72, -.14, .130, .180], [-2.0, .79, -.20, .180, .235], [-1.80, .825, -.24, .220, .285], [-1.45, .840, -.26, .270, .335], [-1.0, .850, -.27, .320, .380], [-.62, .855, -.27, .360, .418], [0, .857, -.27, .385, .44], [.8, .857, -.27, .395, .45], [1.4, .855, -.26, .40, .452], [1.9, .850, -.22, .40, .450], [2.16, .820, -.16, .39, .435], [2.24, .770, -.10, .36, .400]];
const BOXHATCH = [[-1.93, .70, -.14, .140, .190], [-1.85, .79, -.20, .190, .245], [-1.70, .825, -.24, .235, .295], [-1.42, .845, -.26, .285, .345], [-1.0, .855, -.27, .330, .388], [-.62, .860, -.28, .362, .420], [0, .863, -.28, .388, .442], [.8, .865, -.28, .402, .454], [1.4, .862, -.27, .410, .458], [1.72, .850, -.24, .410, .455], [1.88, .820, -.18, .400, .445], [1.95, .770, -.11, .375, .410]];
const BOXSUV = [[-1.99, .72, -.15, .200, .262], [-1.90, .81, -.22, .260, .322], [-1.74, .845, -.25, .300, .362], [-1.45, .862, -.27, .330, .392], [-1.0, .870, -.28, .355, .412], [-.62, .870, -.28, .378, .426], [0, .872, -.28, .395, .44], [.8, .874, -.28, .405, .452], [1.4, .874, -.27, .412, .460], [1.75, .866, -.24, .415, .462], [2.0, .840, -.18, .410, .455], [2.10, .790, -.11, .385, .425]];
const TRUCK = [[-1.98, .70, -.15, .150, .205], [-1.90, .80, -.21, .225, .280], [-1.72, .845, -.24, .280, .338], [-1.40, .868, -.26, .315, .368], [-1.0, .872, -.27, .345, .395], [-.62, .872, -.27, .372, .418], [0, .874, -.27, .395, .44], [.9, .874, -.27, .405, .445], [1.5, .874, -.26, .410, .447], [1.9, .870, -.23, .410, .447], [2.04, .850, -.19, .405, .440], [2.10, .800, -.13, .385, .420]];
const RAIL = [[-1.75, .20, -.14, -.02, .02], [-1.62, .30, -.19, .06, .11], [-1.3, .36, -.22, .14, .21], [-1.0, .43, -.23, .21, .29], [-.78, .60, -.24, .26, .355], [-.60, .71, -.25, .28, .395], [-.40, .745, -.25, .285, .405], [0, .755, -.25, .24, .32], [.5, .755, -.25, .24, .32], [.66, .72, -.24, .24, .32], [.82, .50, -.20, .20, .28], [1.2, .40, -.12, .16, .24], [1.48, .32, -.08, .12, .18]];
const screen = [[-.70, .405], [-.45, .565], [-.20, .725], [.02, .840], [.16, .885]];
const near = (q, cx, cy, hx, hy, r) => { const x = Math.abs(q[0] - cx) - hx + r, y = Math.abs(q[1] - cy) - hy + r; return Math.hypot(Math.max(x, 0), Math.max(y, 0)) + Math.min(Math.max(x, y), 0) - r; };

// Openings: middle, half size, corner radius, slope of the lamps towards the outside.
const wide = { head: [.615, .097, .135, .054, .035, 0], grille: [0, .097, .33, .045, .03], intake: [[0, -.115, .46, .055, .035]], tail: [.575, .265, .150, .062, .030, 0], pipe: [[.46, -.165, .060]] };
export const TYPES = [
  { type: 'Coupe', styles: [
    { name: 'Notchback', body: COUPE, roof: [...screen, [.38, .908], [.70, .910], [1.0, .888], [1.18, .835], [1.45, .660], [1.70, .505], [1.86, .425]], end: 1.86, rear: [1.80, 1.08], pillars: [.545], back: [.475, .825], open: wide, lamp: 'dual', tails: 'round', wing: 'high', scoop: true, vent: true, pods: 4, wheel: 0, gaps: [-.56, .53, -1.86, 9] },
    { name: 'Fastback', body: COUPE, roof: [...screen, [.38, .900], [.70, .888], [1.0, .842], [1.3, .748], [1.6, .632], [1.85, .525], [2.02, .445]], end: 2.02, rear: [2.02, .98], pillars: [.60], back: [.53, .80], open: { ...wide, head: [.600, .092, .150, .038, .030, .10], tail: [.50, .285, .240, .036, .034, 0], grille: [0, .085, .24, .032, .028] }, lamp: 'led', tails: 'bars', wing: 'duck', wheel: 2, gaps: [-.56, .60, -1.86, 9], flare: .066 },
    { name: 'Classic', body: RETRO, roof: [...screen, [.38, .900], [.70, .900], [.92, .884], [1.08, .832], [1.28, .640], [1.47, .445]], end: 1.47, rear: [1.48, 1.03], pillars: [], back: [.475, .82], open: { ...wide, head: [.600, .115, .145, .066, .063, 0], grille: [0, .115, .42, .050, .015], tail: [.58, .265, .17, .050, .012, 0], pipe: [[.50, -.165, .055]] }, lamp: 'twin', tails: 'bars', wing: 'lip', pods: 4, box: .078, blunt: .045, wheel: 1, gaps: [-.56, .66, -1.95, 9] } ] },
  { type: 'Compact SUV', styles: [
    { name: 'Sport', body: SUV, roof: [...screen, [.38, .910], [.70, .918], [1.0, .914], [1.30, .900], [1.52, .868], [1.72, .770], [1.90, .620], [2.05, .465]], end: 2.05, rear: [2.06, 1.62], pillars: [.545, 1.24], back: [.50, .80], open: { head: [.625, .125, .145, .062, .050, .16], grille: [0, .108, .37, .058, .04], intake: [[0, -.105, .33, .045, .03], [.60, -.095, .115, .040, .03]], tail: [.60, .285, .195, .046, .040, .06], pipe: [[.40, -.165, .055], [-.40, -.165, .055]] }, lamp: 'led', tails: 'bars', wing: 'roof', wingAt: [.885, 1.66], bars: true, rails: true, clad: true, wheel: 1, gaps: [-.56, .53, -1.86, 1.24] },
    { name: 'Off-roader', body: BOXSUV, roof: [...screen, [.38, .914], [.70, .922], [1.0, .922], [1.5, .918], [1.78, .905], [1.90, .850], [1.98, .660], [2.04, .445]], end: 2.04, rear: [2.06, 1.96], pillars: [.545, 1.24], back: [.50, .80], open: { head: [.62, .165, .078, .078, .077, 0], grille: [0, .165, .46, .058, .02], intake: [[0, -.10, .30, .040, .02]], tail: [.735, .235, .042, .100, .015, 0], pipe: [[.52, -.165, .055]] }, lamp: 'round', tails: 'upright', slots: true, rack: true, spare: [0, .235, 2.235, .80], clad: true, box: .070, blunt: .045, pods: 0, guard: true, wheel: 0, gaps: [-.56, .53, -1.84, 1.24], plate: -.52 },
    { name: 'Crossover coupe', body: SUV, roof: [...screen, [.38, .902], [.70, .898], [1.0, .868], [1.3, .800], [1.6, .700], [1.85, .585], [2.06, .460]], end: 2.06, rear: [2.12, 1.14], pillars: [.545], back: [.53, .81], open: { head: [.610, .130, .165, .036, .030, .18], grille: [0, .100, .40, .060, .05], intake: [[0, -.105, .33, .045, .03], [.62, -.085, .085, .060, .03]], tail: [.46, .300, .330, .028, .026, .03], pipe: [[.44, -.165, .060], [-.44, -.165, .060]] }, lamp: 'led', tails: 'bars', wing: 'duck', clad: true, wheel: 2, gaps: [-.56, .53, -1.86, 1.22] } ] },
  { type: 'Hatchback', styles: [
    { name: 'Three-door', body: HATCH, roof: [...screen, [.38, .910], [.70, .914], [1.0, .905], [1.26, .884], [1.44, .838], [1.60, .720], [1.74, .580], [1.86, .455]], end: 1.86, rear: [1.86, 1.44], pillars: [.74], back: [.475, .80], open: { ...wide, head: [.620, .100, .135, .056, .045, .10], tail: [.690, .255, .070, .105, .035, 0] }, lamp: 'dual', tails: 'upright', wing: 'roof', wingAt: [.880, 1.50], pods: 4, wheel: 2, gaps: [-.56, .72, -1.74, 9] },
    { name: 'Wide-body', body: HATCH, roof: [...screen, [.38, .905], [.70, .905], [1.0, .890], [1.26, .860], [1.44, .808], [1.62, .690], [1.76, .560], [1.88, .455]], end: 1.88, rear: [1.90, 1.36], pillars: [.74], back: [.475, .78], open: { head: [.615, .115, .150, .040, .030, .16], grille: [0, .100, .40, .034, .03], intake: [[0, -.115, .40, .065, .03], [.62, -.095, .10, .060, .025]], tail: [.62, .285, .145, .042, .030, .08], pipe: [[0, -.165, .065]] }, lamp: 'led', tails: 'bars', wing: 'double', wingAt: [.875, 1.56], scoop: true, vent: true, box: .100, wheel: 0, gaps: [-.56, .72, -1.74, 9] },
    { name: 'Classic', body: BOXHATCH, roof: [...screen, [.38, .910], [.70, .916], [1.0, .912], [1.36, .896], [1.56, .860], [1.68, .760], [1.80, .580], [1.89, .450]], end: 1.89, rear: [1.90, 1.60], pillars: [.74], back: [.475, .81], open: { head: [.610, .120, .072, .072, .071, 0], grille: [0, .120, .50, .058, .012], intake: [[0, -.110, .40, .042, .015]], tail: [.690, .275, .085, .075, .012, 0], pipe: [[.50, -.165, .050]] }, lamp: 'round', tails: 'round1', wing: 'lipRoof', wingAt: [.885, 1.62], pods: 4, box: .072, blunt: .045, bars: true, wheel: 1, gaps: [-.56, .72, -1.80, 9] } ] },
  { type: 'Truck', styles: [
    { name: 'Single cab', body: TRUCK, roof: [...screen, [.38, .905], [.70, .905], [.90, .888], [1.0, .835], [1.07, .660], [1.12, .420]], end: 1.12, rear: [1.15, 1.03], pillars: [], back: [.50, .79], bed: [1.18, 1.99], open: { head: [.605, .112, .135, .064, .030, 0], grille: [0, .112, .42, .072, .030], intake: [[0, -.105, .38, .045, .03]], tail: [.735, .235, .045, .110, .015, 0], pipe: [[.52, -.165, .055]] }, lamp: 'dual', tails: 'upright', bars: true, hoop: 1, clad: true, blunt: .05, wheel: 1, gaps: [-.56, .86, -1.84, 9] },
    { name: 'Crew cab', body: TRUCK, roof: [...screen, [.38, .908], [.70, .912], [1.0, .908], [1.20, .890], [1.30, .838], [1.37, .660], [1.42, .420]], end: 1.42, rear: [1.45, 1.33], pillars: [.46], back: [.50, .79], bed: [1.48, 1.99], open: { head: [.600, .120, .150, .042, .030, .10], grille: [0, .112, .40, .072, .045], intake: [[0, -.105, .38, .045, .03], [.62, -.095, .07, .045, .03]], tail: [.735, .235, .045, .110, .030, 0], pipe: [[.52, -.165, .055]] }, lamp: 'led', tails: 'upright', roofLights: true, hoop: 1, clad: true, blunt: .06, wheel: 0, gaps: [-.56, .46, -1.84, 1.24] },
    { name: 'Desert racer', body: TRUCK, roof: [...screen, [.38, .905], [.70, .902], [.90, .880], [1.0, .825], [1.07, .650], [1.12, .420]], end: 1.12, rear: [1.15, 1.03], pillars: [], back: [.50, .79], bed: [1.18, 1.99], open: { head: [.62, .118, .068, .068, .067, 0], grille: [0, .110, .44, .062, .02], intake: [[0, -.110, .46, .055, .03]], tail: [.735, .235, .045, .110, .015, 0], pipe: [[.52, -.165, .055]] }, lamp: 'round', tails: 'upright', roofLights: true, hoop: 2, spares: true, scoop: true, vent: true, box: .115, blunt: .05, guard: true, wheel: 0, gaps: [-.56, .86, -1.84, 9] } ] },
  { type: 'Buggy', styles: [
    { name: 'Sand rail', buggy: 0, body: RAIL, wheel: 0 },
    { name: 'Side-by-side', buggy: 1, body: RAIL.map(([z, w, b, s, t]) => [z, z < -.7 ? w * 1.18 : w, b, s + (z < -.7 ? .05 : .03), t + (z < -.7 ? .05 : 0)]), wheel: 1 },
    { name: 'Dune racer', buggy: 2, body: RAIL.map(([z, w, b, s, t]) => [z < -1 ? z * 1.05 : z, w, b, s, t]), wheel: 2 } ] } ];

// ---- shell with everything cut into it. The cut distance of each point travels along to the material: below zero is a hole.
function shellOf(S, ext) {
  const body = hermite(S.body), z0 = S.body[0][0], z1 = S.body.at(-1)[0], deep = S.blunt ?? .085, NR = 34, NZ = 200, NU = 220;
  const flare = (x, y, z) => { if (S.buggy !== undefined || y < -.45) return 0; let f = 0; for (const wz of [-1.15, 1.40]) { const r = Math.hypot(z - wz, y + .155); f = Math.max(f, S.box ? 1 - sm(.430, .530, r) : 1 - sm(.40, .55, r)); } return f * (S.box ?? S.flare ?? .056) * sm(.36, S.box ? .29 : .22, y) * sm(.5, .78, Math.abs(x)); };
  const at = (z, u, k, dz) => { const [, W, yb, ys, yt] = body(z), h = ys - yb, right = u < .5, q = right ? u * 2 : 2 - u * 2, p = spline2([[0, yb], [W * .55, yb], [W * .88, yb + .004], [W * .965, yb + .05], [W * .995, yb + h * .32], [W, yb + h * .62], [W * .985, ys - .05], [W * .945, ys - .006], [W * .85, ys + (yt - ys) * .42], [W * .5, ys + (yt - ys) * .86], [0, yt]], q), yc = (yb + yt) / 2; let x = p[0] * k; const y = yc + (p[1] - yc) * (k * .75 + .25 * k * k); x += flare(x, y, z); return [right ? x : -x, y, z + dz]; };
  const cap = t => [1 - (1 - t) ** 1.6, 0], TOT = NZ + 2 * NR; // rows bunch up towards the rim, where the lamps are
  ext.grid((u, v) => { const j = Math.round(v * TOT); if (j < NR) { const k = cap(j / NR)[0]; return at(z0, u, k, -deep * (1 - k ** 4)); } if (j > NR + NZ) { const k = cap((TOT - j) / NR)[0]; return at(z1, u, k, deep * .7 * (1 - k ** 4)); } return at(z0 + (j - NR) / NZ * (z1 - z0), u, 1, 0); }, NU, TOT, ANY, [.4, .3, 1], p => [0, .08, clamp(p[2], -1.5, 1.4)], true);
  return body;
}
function cabOf(S, ext) {
  const roof = hermite(S.roof), z0 = -.70, len = S.end - z0;
  ext.grid((u, v) => { const z = z0 + v * len, yT = roof(z)[1], w = y => lerp(.755, .575, clamp((y - .40) / .49, 0, 1.1)), right = u < .5, q = right ? u * 2 : 2 - u * 2, yb = .375, ye = Math.max(yb + .01, yT - .045); let x, y; if (q < .5) { y = lerp(yb, ye, q * 2); x = w(y); } else { const t = (q - .5) * 2, wt = w(ye); x = wt * (t < .3 ? lerp(1, .93, sm(0, 1, t / .3)) : lerp(.93, 0, (t - .3) / .7)); y = ye + (yT + .008 - ye) * (t < .3 ? Math.sin(t / .3 * Math.PI / 2) * .84 : .84 + .16 * Math.sin((t - .3) / .7 * Math.PI / 2)); } const b = x * x / .49; return [right ? x : -x, y, z + (v < .4 ? .10 * b * sm(.4, .05, v) : -.08 * b * sm(.6, .95, v))]; }, 170, 180, ANY, [.4, .3, 2], p => [0, .3, clamp(p[2], 0, S.end - .7)], true);
  return roof;
}
/** Distance to the nearest opening at a point of the shell. */
function cut(S, id, p, n) {
  const [x, y, z] = p, ax = Math.abs(x); let c = 1; if (S.buggy !== undefined) return id === 1 ? Math.max(.19 - y, ax - .70, -.40 - z, z - .72) : 1;
  const O = S.open, lampY = (q, v) => v - (q[5] || 0) * (ax - .6);
  if (id === 1) {
    for (const wz of [-1.15, 1.40]) c = Math.min(c, Math.max(.42 - ax, Math.hypot(z - wz, y + .155) - .372));
    c = Math.min(c, Math.max(.30 - y, ax - .66, -.54 - z, z - (S.end - .20))); if (S.bed) c = Math.min(c, Math.max(.30 - y, ax - .70, S.bed[0] - z, z - S.bed[1]));
    if (z < -1.6) { c = Math.min(c, near([ax, lampY(O.head, y)], ...O.head), near([ax, y], ...O.grille)); for (const q of O.intake) c = Math.min(c, near([ax, y], ...q) - .012); }
    if (z > 1.6) { c = Math.min(c, near([ax, lampY(O.tail, y)], ...O.tail)); for (const [px, py, r] of O.pipe) c = Math.min(c, Math.hypot(x - px, y - py) - r - .012); }
  } else if (id === 8) { if (z < 0) for (const q of O.intake) c = Math.min(c, near([ax, y], ...q)); else for (const [px, py, r] of O.pipe) c = Math.min(c, Math.hypot(x - px, y - py) - r); } else if (id === 2) {
    const t = clamp((y - .40) / .49, 0, 1), bow = .10 * ax * ax / .49, zf = lerp(-.68, .03, (y - .40) / .47) + bow, zr = lerp(S.rear[0], S.rear[1], (y - .44) / .42) - .8 * bow, wd = lerp(.755, .575, t);
    if (n[2] < -.25) c = Math.max(ax - (wd - .060), .445 - y, y - .845); else if (n[2] > .22) c = Math.max(ax - (wd - .075), S.back[0] - y, y - S.back[1]); else if (Math.abs(n[0]) > .5) { c = Math.max(.455 - y, y - (.805 - .03 * sm(.8, 1.4, z)), zf + .085 - z, z - zr + .17); for (const q of S.pillars) c = Math.max(c, .040 - Math.abs(z - q)); }
  }
  return c;
}

// ---- bits and pieces
const foil = (s, cy, cz, ch, th, hw, mat, col = ANY, bend = .035) => s.grid((u, v) => { const a = u * Math.PI * 2, x = (Math.cos(a) + 1) / 2, y = Math.sin(a) * th * (1.1 * Math.sqrt(x + .001) * (1 - x) * 1.8 + .06) - bend * Math.sin(x * Math.PI), px = lerp(-hw, hw, v); return [px, cy + y + x * .055, cz + (x - .5) * ch]; }, 36, 24, col, mat, p => [p[0], cy + .02, cz], true);
function putWheel(s, wheel, [cx, cy, cz], k, lay) { // a spare: lay 0 standing with its face to the rear, 1 lying flat
  const o = s.n; for (let q = 0; q < wheel.v.length; q += 12) { const T = (x, y, z) => lay ? [z, x, y] : [y, z, x], v = wheel.v; const p = T(v[q], v[q + 1], v[q + 2]), n = T(v[q + 3], v[q + 4], v[q + 5]); s.v.push(cx + p[0] * k, cy + p[1] * k, cz + p[2] * k, ...n, v[q + 6], v[q + 7], v[q + 8], v[q + 9], v[q + 10], v[q + 11] === 5 ? 0 : v[q + 11]); } for (const i of wheel.i) s.i.push(o + i);
}
function trimOf(S, body, roof, wheel) {
  const s = new Solid(), hood = z => body(z)[4], tail = S.body.at(-1)[0], nose = S.body[0][0];
  if (S.scoop) { s.grid((u, v) => { const x = (u - .5) * .58, z = lerp(-.74, -1.22, v), k = Math.sin(Math.min(1, v * 1.25) * Math.PI * .5), e = 1 - Math.pow(Math.abs(u - .5) * 2, 6); return [x * (1 - .10 * (1 - v)), hood(z) - .03 + e * lerp(.045, .088, k) * (v > .96 ? .9 : 1), z]; }, 24, 20, ANY, MAIN, [0, 0, -1]); s.grid((u, v) => { const x = (u - .5) * .50; return [x, hood(-1.22) - .02 + .068 * v * (1 - Math.pow(Math.abs(u - .5) * 2, 6)), -1.221]; }, 16, 3, BLK, [.9, 0, 0], [0, 0, 0]); }
  if (S.vent) { s.grid((u, v) => { const x = (u - .5) * .34, z = lerp(.62, .20, v), e = 1 - Math.pow(Math.abs(u - .5) * 2, 6); return [x, roof(z)[1] - .02 + e * lerp(.012, .10, sm(0, .8, v)), z]; }, 16, 14, ANY, MAIN, [0, .5, .5]); s.grid((u, v) => [(u - .5) * .28, roof(.2)[1] + .005 + .068 * v * (1 - Math.pow(Math.abs(u - .5) * 2, 6)), .199], 10, 2, BLK, [.9, 0, 0], [0, .9, 1]); }
  // Wings
  const [wy, wz] = S.wingAt || [0, 0]; if (S.wing === 'high') { foil(s, .83, 2.03, .27, .034, .80, SECOND); for (const m of [-1, 1]) { s.rbox([m * .81, .81, 2.02], [.009, .115, .175], .008, BLK, [.4, 0, 0]); s.rbox([m * .52, .63, 1.95], [.010, .20, .055], .008, BLK, [.4, 0, 0], p => [p[0], p[1], p[2] + (p[1] - .45) * .30]); } }
  if (S.wing === 'roof') foil(s, wy, wz, .30, .028, .55, S.clad ? [.3, .2, 0] : MAIN, BLK); if (S.wing === 'lipRoof') foil(s, wy, wz, .18, .024, .54, [.45, 0, 0], BLK);
  if (S.wing === 'double') { foil(s, wy, wz, .30, .030, .60, MAIN); foil(s, wy + .125, wz + .10, .20, .026, .62, SECOND); for (const m of [-1, 1]) s.rbox([m * .615, wy + .075, wz + .06], [.008, .100, .160], .007, BLK, [.4, 0, 0]); }
  if (S.wing === 'duck' || S.wing === 'lip') { const h = S.wing === 'duck' ? .060 : .040, z = tail - .10; s.grid((u, v) => { const x = lerp(-.66, .66, u), e = 1 - Math.pow(Math.abs(u - .5) * 2, 8), a = v * Math.PI, y0 = hood(z) - .012; return [x, y0 + e * h * Math.sin(a) ** .8, z + .02 - .10 * Math.cos(a) + .05 * Math.sin(a) - .10 * x * x]; }, 40, 14, ANY, S.wing === 'duck' ? MAIN : [.5, 0, 0], [0, 0, z - .1]); }
  for (const m of [-1, 1]) {
    if (S.rails || S.rack) s.tube([[m * .535, .840, .16], [m * .525, .912, .34], [m * .515, .938, .80], [m * .51, .932, 1.15], [m * .50, .890, 1.45]], .012, BLK, [.35, .3, 0], 10);
    if (S.clad) s.rbox([m * .885, -.100, .02], [.016, .042, .56], .014, BLK, [.35, .3, 0]);
    s.ellipsoid([m * .905, .475, -.50], [.105, .062, .050], ANY, S.clad || S.box ? [.4, 0, 14] : MAIN, 22); s.tube([[m * .74, .40, -.52], [m * .84, .445, -.50]], .016, BLK, PLA); s.ellipsoid([m * .905, .477, -.4500], [.084, .047, .004], [.7, .72, .75], [.05, 1, 0], 28);
    for (const [z, h] of [[-.74, .15], [1.83, .17]]) if (z < tail - .1) s.grid((u, v) => [m * lerp(.62, .90, u), -.20 - v * h, z + .03 * v + .012 * Math.sin(u * 9)], 10, 6, ANY, [.75, 0, 14], [0, -.3, z - 1]);
    s.rbox([m * .872, -.262, .12], [.024, .030, .80], .02, BLK, PLA);
    for (const wz2 of [-1.15, 1.40]) s.grid((u, v) => { const a = lerp(-.35, Math.PI + .35, u), r = .376; return [m * lerp(.46, .895, v), -.155 + r * Math.sin(a), wz2 + r * Math.cos(a)]; }, 26, 4, BLK, [.95, 0, 0], p => [p[0], 3 * (p[1] + .155) - .155, wz2 + 3 * (p[2] - wz2)]);
    if (S.box) for (const wz2 of [-1.15, 1.40]) { const p = []; for (let k = 0; k <= 30; k++) { const a = lerp(.02, Math.PI - .02, k / 30); p.push([m * (.868 + S.box * .97), -.155 + .378 * Math.sin(a), wz2 + .378 * Math.cos(a)]); } s.tube(p, .009, BLK, PLA, 8); }
    s.tube([[m * .20, .435, -.60], [m * .16, .52, -.44], [m * .30, .56, -.38]].map(p => [p[0] - .06, p[1] + .014, p[2] - .012]), .006, BLK, PLA, 6);
    s.tube([[m * .44, -.215, nose - .13], [m * .40, -.19, nose]], .018, [.62, .05, .02], [.4, .3, 0], 12);
  }
  if (S.rack) { for (let k = 0; k < 6; k++) s.tube([[-.52, .940, .30 + k * .24], [.52, .940, .30 + k * .24]], .010, BLK, STEEL, 8); s.rbox([-.18, 1.00, .72], [.26, .060, .30], .03, [.10, .11, .07], [.8, 0, 0]); s.tube([[-.50, .985, .22], [.50, .985, .22]], .012, BLK, STEEL, 8); }
  if (S.spare) putWheel(s, wheel, S.spare.slice(0, 3), S.spare[3], 0);
  if (S.guard) { const z = nose - .16, P = [[-.42, -.16, z], [-.40, .20, z - .01], [-.30, .30, z + .03], [.30, .30, z + .03], [.40, .20, z - .01], [.42, -.16, z]]; s.tube(P, .021, BLK, STEEL, 12); s.tube([[-.41, .06, z - .01], [.41, .06, z - .01]], .017, BLK, STEEL, 12); for (const m of [-1, 1]) s.tube([[m * .42, -.14, z], [m * .40, -.15, nose + .1]], .018, BLK, STEEL, 10); }
  if (S.bed) {
    const [a, b] = S.bed, zc = (a + b) / 2, hz = (b - a) / 2 + .02, TUB = [.75, 0, 0], tub = [.022, .022, .023];
    s.grid((u, v) => [lerp(-.70, .70, u), .205, lerp(a - .02, b + .02, v)], 40, 4, tub, TUB, [0, 0, zc]); for (const m of [-1, 1]) { s.grid((u, v) => [m * .705, lerp(.20, .44, v), lerp(a - .02, b + .02, u)], 6, 3, tub, TUB, [m * 3, .3, zc]); s.tube([[m * .735, .455, a], [m * .735, .455, b]], .020, BLK, PLA, 12); } for (const z of [a - .015, b + .015]) s.grid((u, v) => [lerp(-.70, .70, u), lerp(.20, .45, v), z], 6, 3, tub, TUB, [0, .3, z + (z - zc) * 5]);
    for (let k = -6; k <= 6; k++) s.rbox([k * .10, .208, zc], [.020, .006, hz - .02], .005, tub, TUB);
    if (S.hoop) { const h = a + .10; s.tube([[-.66, .22, h], [-.62, .80, h - .02], [-.54, .90, h - .03], [.54, .90, h - .03], [.62, .80, h - .02], [.66, .22, h]], .026, BLK, STEEL, 14); for (const m of [-1, 1]) s.tube([[m * .60, .82, h], [m * .67, .43, S.hoop === 2 ? b - .05 : h + .42]], .022, BLK, STEEL, 12); if (S.hoop === 2) { s.tube([[-.63, .60, h + .32], [.63, .60, h + .32]], .020, BLK, STEEL, 12); s.tube([[-.60, .80, h], [.66, .40, b - .08]], .018, BLK, STEEL, 10); s.tube([[.60, .80, h], [-.66, .40, b - .08]], .018, BLK, STEEL, 10); } }
    if (S.spares) for (const m of [-1, 1]) putWheel(s, wheel, [m * .34, .34, zc + .02], .92, 1);
  }
  s.grid((u, v) => [(u - .5) * 1.56, -.285, lerp(nose + .10, tail - .12, v)], 4, 8, BLK, [.9, 0, 0], [0, 0, 0]); if (roof) s.tube([[.12, roof(S.end - .75)[1] - .01, S.end - .75], [.12, 1.20, S.end - .57]], .004, BLK, PLA, 6);
  if (S.open) for (const [x, y, r] of S.open.pipe) { s.tube([[x, y, tail - .30], [x, y, tail + .145]], r * .78, [.45, .43, .40], [.28, 1, 0], 20); s.tube([[x, y, tail - .1], [x, y, tail + .143]], r * .68, [.01, .01, .01], [.95, 0, 0], 16); }
  return s;
}
function buggyOf(S, body, wheel, lens) {
  const s = new Solid(), lamps = new Solid(), CAGE = SECOND, k = S.buggy, T = (p, r = .024, mat = CAGE, col = ANY) => s.tube(p, r, col, mat, 12);
  for (const m of [-1, 1]) {
    T([[m * .70, .30, -.58], [m * .66, .52, -.36], [m * .585, .86, .04], [m * .57, .925, .20], [m * .57, .925, .62], [m * .60, .74, .92], [m * .50, .34, 1.24], [m * .36, .16, 1.46]]); T([[m * .735, .28, .60], [m * .57, .925, .60]]); T([[m * .735, .10, .62], [m * .50, .34, 1.24]], .018); T([[m * .72, .50, -.38], [m * .735, .52, .60]], .018);
    T([[m * .74, .30, -.42], [m * .75, -.16, -.40], [m * .75, -.18, .58], [m * .74, .30, .62]], .020);
    s.ellipsoid([m * .80, .56, -.36], [.085, .055, .040], ANY, MAIN, 18); s.tube([[m * .66, .53, -.36], [m * .74, .555, -.36]], .010, BLK, PLA); s.ellipsoid([m * .80, .56, -.325], [.068, .042, .004], [.7, .72, .75], [.05, 1, 0], 20);
    // suspension mounts, and mudguard stubs behind the front wheels
    s.rbox([m * .33, -.10, -1.35], [.07, .09, .16], .03, BLK, STEEL); s.rbox([m * .36, -.08, 1.15], [.08, .10, .18], .03, BLK, STEEL);
    // tail lights on the end of the cage
    s.rbox([m * .50, .40, 1.30], [.062, .038, .030], .015, BLK, PLA); s.rbox([m * .50, .40, 1.328], [.050, .026, .006], .005, [.75, .012, .008], [.25, 0, 12]);
  }
  for (const [y, z, w] of [[.86, .04, .585], [.925, .60, .57], [.74, .92, .60], [.34, 1.24, .50], [.16, 1.46, .36]]) T([[-w, y, z], [w, y, z]], .022);
  T([[-.57, .925, .20], [.57, .925, .60]], .016); T([[-.60, .74, .92], [.50, .34, 1.24]], .016);
  // the engine, in the open behind the seats
  s.rbox([0, .06, 1.10], [.20, .14, .20], .04, [.30, .30, .31], [.42, .8, 0]); for (const m of [-1, 1]) { s.rbox([m * .28, .06, 1.10], [.10, .070, .17], .02, [.22, .22, .23], [.5, .7, 0]); for (let q = 0; q < 6; q++) s.rbox([m * (.20 + q * .030), .06, 1.10], [.004, .092, .185], .003, [.32, .32, .33], [.45, .8, 0]); s.tube([[m * .30, -.02, 1.22], [m * .26, -.08, 1.40], [m * .13, .02, 1.56], [m * .13, .10, 1.72]], .032, [.45, .43, .40], [.28, 1, 0], 14); s.tube([[m * .13, .06, 1.64], [m * .13, .10, 1.718]], .027, [.01, .01, .01], [.95, 0, 0], 12); }
  s.lathe([[0, .001], [0, .11], [.05, .12], [.05, .02]], 28, [.05, .05, .055], [.4, .6, 0], [-.025, .26, 1.10]); s.rbox([0, .30, 1.00], [.16, .05, .10], .04, ANY, [.4, 0, 14]);
  s.grid((u, v) => [(u - .5) * 1.40, -.262, lerp(-.75, .75, v)], 4, 4, BLK, [.9, 0, 0], [0, 0, 0]); s.tube([[.20, .92, .62], [.20, 1.25, .80]], .004, BLK, PLA, 6);
  if (k === 0) { buildPods(lamps, lens, [[-.24, .285, -1.36], [.24, .285, -1.36]], .095); T([[-.24, .20, -1.36], [.24, .20, -1.36]], .016, STEEL, BLK); T([[-.20, -.02, -1.70], [-.24, .14, -1.82], [.24, .14, -1.82], [.20, -.02, -1.70]], .022); foil(s, 1.02, .72, .30, .026, .52, MAIN); for (const m of [-1, 1]) T([[m * .40, .92, .62], [m * .40, 1.02, .70]], .012, STEEL, BLK); }
  if (k === 1) {
    s.grid((u, v) => { const x = lerp(-.62, .62, u), z = lerp(-.02, .68, v), y = .955 + .022 * (1 - (x / .62) ** 4) - .02 * sm(.12, 0, v); return [x, y, z]; }, 24, 12, ANY, MAIN, [0, 0, .3]); s.grid((u, v) => [lerp(-.62, .62, u), .945, lerp(-.02, .68, v)], 4, 4, BLK, [.7, 0, 0], [0, 3, .3]);
    for (const m of [-1, 1]) s.rbox([m * .772, .08, .08], [.018, .25, .47], .016, ANY, MAIN, p => [p[0], p[1] + (p[1] > 0 ? .10 * Math.sin(clamp((p[2] + .4) / .96, 0, 1) * Math.PI) : 0), p[2]]);
    s.rbox([0, .44, .98], [.44, .10, .17], .03, BLK, [.7, 0, 0]); buildPods(lamps, lens, [[-.36, .20, -1.43], [.36, .20, -1.43]], .075); buildPods(lamps, lens, [[-.34, 1.02, .00], [-.115, 1.02, .00], [.115, 1.02, .00], [.34, 1.02, .00]], .070);
    s.rbox([0, .06, -1.66], [.30, .10, .10], .05, BLK, PLA); T([[-.32, -.10, -1.72], [-.34, .16, -1.80], [.34, .16, -1.80], [.32, -.10, -1.72]], .024, STEEL, BLK);
  }
  if (k === 2) {
    buildPods(lamps, lens, [[-.45, .99, -.02], [-.225, 1.00, -.02], [0, 1.005, -.02], [.225, 1.00, -.02], [.45, .99, -.02]], .098); T([[-.56, .90, .02], [.56, .90, .02]], .014, STEEL, BLK); buildPods(lamps, lens, [[-.22, .27, -1.46], [.22, .27, -1.46]], .080);
    for (const m of [-1, 1]) { T([[m * .22, -.10, -1.76], [m * .30, .08, -1.98], [m * .24, .24, -1.90], [m * .22, .20, -1.50]], .021); s.rbox([m * .80, -.06, .10], [.055, .12, .36], .05, ANY, SECOND); } T([[-.30, .08, -1.98], [.30, .08, -1.98]], .021); s.rbox([0, -.10, -1.72], [.24, .012, .20], .010, [.5, .5, .51], [.38, 1, 0], p => [p[0], p[1] - (p[2] + 1.72) * .45, p[2]]);
    putWheel(s, wheel, [0, .66, 1.02], .90, 1); s.rbox([0, .92, .40], [.20, .055, .16], .04, ANY, [.4, 0, 14]);
  }
  return { trim: s, lamps };
}
/** Inside of the car: the original cabin, without the parts that would stick out of a pickup or an open buggy. */
function cabinOf(S, cabin) {
  if (!S.bed && S.buggy === undefined) return cabin; const out = new Solid(), drop = i => { const o = i * 12, x = Math.abs(cabin.v[o]), z = cabin.v[o + 2]; return z > .80 || (S.buggy !== undefined && x > .712); }, map = new Map();
  for (let k = 0; k < cabin.i.length; k += 3) { const t = [cabin.i[k], cabin.i[k + 1], cabin.i[k + 2]]; if (t.some(drop)) continue; for (const i of t) { if (!map.has(i)) { map.set(i, out.n); out.v.push(...cabin.v.slice(i * 12, i * 12 + 12)); } out.i.push(map.get(i)); } } return out;
}

export function buildVehicle(t, k) {
  const S = TYPES[t].styles[k], base = buildCar(S.wheel), ext = new Solid(), body = shellOf(S, ext), roof = S.roof ? cabOf(S, ext) : null, parts = { Steer: base.steer, Wheel: base.wheel, Caliper: base.caliper, Crew: base.crew, Cabin: cabinOf(S, base.cabin), Paint: ext };
  if (S.buggy !== undefined) { const lens = new Solid(), B = buggyOf(S, body, base.wheel, lens); Object.assign(parts, { Trim: B.trim, Lamps: B.lamps, Lens: lens }); const arm = new Solid(); for (const z of [-.13, .13]) for (const y of [-.05, .05]) arm.tube([[0, y, z], [1, y * .8, z * .15]], .016, BLK, STEEL, 10); arm.tube([[.30, .30, .02], [.80, .0, .02]], .030, [.75, .45, .02], [.35, .2, 0], 14); arm.tube([[.22, .35, .02], [.86, -.03, .02]], .014, [.6, .6, .62], [.2, 1, 0], 10); parts.Arm = arm; }
  else {
    const D = buildParts(ext, S), lamps = new Solid(), Z = S.body[0][0]; parts.Trim = trimOf(S, body, roof, base.wheel);
    if (S.pods) { const y = body(-1.90)[4] + .125; buildPods(lamps, D.lens, [-.45, -.16, .16, .45].map(x => [x, y, Z - .02 + Math.abs(x) * .10]), .098); lamps.tube([[-.52, y - .09, Z + .04], [-.50, y, Z + .09], [.50, y, Z + .09], [.52, y - .09, Z + .04]], .013, BLK, PLA); for (const m of [-1, 1]) lamps.tube([[m * .30, body(-1.86)[4] - .01, -1.86], [m * .30, y, Z + .08]], .012, BLK, PLA); }
    if (S.roofLights) { const y = roof(.10)[1] + .085; buildPods(lamps, D.lens, [-.42, -.21, 0, .21, .42].map(x => [x, y, .06 + x * x * .2]), .078); lamps.tube([[-.52, y - .07, .16], [0, y - .05, .12], [.52, y - .07, .16]], .014, BLK, STEEL); }
    if (!lamps.n) lamps.rbox([0, .1, -1.5], [.01, .01, .01], .004, BLK, PLA); Object.assign(parts, { Lamps: lamps, FrontBumper: D.front, RearBumper: D.rear, Lens: D.lens });
  }
  const far = (id, p, n) => cut(S, id, p, n);
  return { parts, cut: far, gaps: S.gaps || [9, 9, 9, 9], trims: [S.clad ? -.045 : -.190, S.clad ? -.045 : -.125, S.clad ? 1 : 0, S.buggy === undefined ? 0 : 1], name: S.name, type: TYPES[t].type };
}

/** Number plate and lettering for the doors, one for each livery. Top half: left side, bottom half: right side. Clear where the paint shows. */
export const LIVERIES = [ { num: '07', panel: '#f4f4f2', ink: '#101214', text: '#f4f4f2' }, { num: '15', panel: '#f4f2f8', ink: '#3a1273', text: '#f6f3ff' }, { num: '24', panel: '#15181c', ink: '#ffffff', text: '#15181c', y: .085 }, { num: '03', panel: '#ffffff', ink: '#a50d12', text: '#a50d12' }, { num: '88', panel: '#c79a3c', ink: '#0c0c0d', text: '#d8ae52' }, { num: '41', panel: '#f3e13a', ink: '#0d2b18', text: '#f3e13a' } ];
export function decal(i) {
  const L = LIVERIES[i], c = document.createElement('canvas'); c.width = 2048; c.height = 754; const g = c.getContext('2d'), h = 377, X = z => (z + 2.1) / 4.35 * 2048, Y = y => (1 - (y + .3) / .8) * h;
  for (const right of [0, 1]) { g.save(); g.translate(0, right * h); const x = z => right ? 2048 - X(z) : X(z), dx = x(-.275); g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillStyle = L.panel; g.beginPath(); g.roundRect(dx - 116, Y(.29), 232, Y(-.13) - Y(.29), 16); g.fill(); g.fillStyle = L.ink; g.fillRect(dx - 116, Y(.29) + 14, 232, 32); g.font = '800 164px Bahnschrift, Arial Narrow, sans-serif'; g.fillText(L.num, dx, (Y(.29) + Y(-.13)) / 2 + 24); g.fillStyle = L.panel; g.font = '700 26px Bahnschrift, sans-serif'; g.fillText('TSD RALLY', dx, Y(.29) + 31); g.fillStyle = L.text; g.font = 'italic 800 34px Bahnschrift, sans-serif'; g.fillText('TIME SPEED DISTANCE', x(.365), Y(L.y ?? -.005), 325); g.restore(); } return c;
}
