// Shared helpers for the TSD Space Cat dashboard. The game packs each pace note into one whole number (see game-patch/DashNotes.h):
// mark 2^22, place in metres * 256, 128 if said in one breath with the note before it, and what it is (0 to 127).
Math.__tsc = (function () {
  var C = { d: 9999, cache: {} }, ROAD = ['GRAVEL', 'TARMAC', 'SNOW'], NUM = ['one', 'two', 'three', 'four', 'five', 'six', 'hairpin'];
  var BEND = [140, 118, 88, 64, 42, 24, 178];
  C.ok = function (c) { c = Number(c) || 0; return c >= 4194304 && c < 8388608; };
  C.kind = function (c) { return C.ok(c) ? c & 127 : -1; };
  C.place = function (c) { return (c >> 8) & 16383; };
  // Side -1 or 1, size 0 to 5 for the numbers 1 to 6, or 6 for a hairpin
  C.bend = function (c) { var k = C.kind(c) - 1; return k < 0 || k > 27 ? null : { side: k >= 14 ? 1 : -1, size: k % 7, long: k % 14 >= 7 }; };
  C.tint = function (c) {
    var k = C.kind(c), b = C.bend(c);
    return k < 1 ? '#33407F' : !b ? '#4DA3FF' : b.size < 2 || b.size === 6 ? '#FF4438' : b.size < 4 ? '#FFB020' : '#35C46A';
  };
  C.look = function (c) { var b = C.bend(c); return b ? b.side : 0; };
  // Middles and angles of the bars, and the places of the joints, around 0,0
  C.arrow = function (c, big) {
    var b = C.bend(c), k = C.kind(c), id = k + '|' + big, A = C.cache[id], i;
    if (A) return A;
    A = { x: [], y: [], r: [], jx: [], jy: [] };
    if (!b && k !== 29) { for (i = 0; i < 9; i++) { A.x[i] = A.jx[i] = -2000; A.y[i] = A.jy[i] = A.r[i] = 0; } return (C.cache[id] = A); }
    var L = big ? [90, 42, 42, 42, 42, 54, 70, 70] : [24, 12, 12, 12, 12, 15, 20, 20], turn = b ? BEND[b.size] * b.side : 0, p = [[0, 0]], x = 0, y = 0, a = 0;
    function deg(v) { return Math.round(((v % 360) + 360) % 360); }
    function bar(i, x0, y0, dir) { var q = dir * Math.PI / 180, x1 = x0 + Math.sin(q) * L[i], y1 = y0 - Math.cos(q) * L[i]; A.x[i] = (x0 + x1) / 2; A.y[i] = (y0 + y1) / 2; A.r[i] = deg(dir - 90); return [x1, y1]; }
    for (i = 0; i < 5; i++) { if (i) a += turn / 4; var e = bar(i, x, y, a - (i ? turn / 8 : 0)); x = e[0]; y = e[1]; p.push(e); }
    if (Math.abs(turn) < 60) { bar(5, x, y, turn + 180); } else { e = bar(5, x, y, turn); x = e[0]; y = e[1]; } p.push([x, y]); p.push(bar(6, x, y, turn + 140)); p.push(bar(7, x, y, turn - 140));
    var lo = [1e9, 1e9], hi = [-1e9, -1e9];
    for (i = 0; i < p.length; i++) for (var j = 0; j < 2; j++) { lo[j] = Math.min(lo[j], p[i][j]); hi[j] = Math.max(hi[j], p[i][j]); }
    var mx = (lo[0] + hi[0]) / 2, my = (lo[1] + hi[1]) / 2;
    for (i = 0; i < p.length; i++) { A.jx[i] = Math.round(p[i][0] - mx); A.jy[i] = Math.round(p[i][1] - my); }
    for (i = 0; i < 8; i++) { A.x[i] = Math.round(A.x[i] - mx); A.y[i] = Math.round(A.y[i] - my); }
    return (C.cache[id] = A);
  };
  // What stands in the coloured tile when there is no arrow
  C.sign = function (c) { var k = C.kind(c); return k < 1 || k < 30 || k === 48 ? '' : k > 48 && k < 76 ? '' + ((k - 49) * 5 + 30) : k > 75 ? '!' : ''; };
  // 1 snowflake, 2 sand, 3 the road surface changes
  C.picture = function (c) { var k = C.kind(c); return k > 47 || k < 30 ? 0 : k < 33 ? 2 : k < 36 ? 1 : 3; };
  C.words = function (c) {
    var k = C.kind(c), b = C.bend(c), side = ['', 'ON THE LEFT', 'ON THE RIGHT'];
    function w(top, num, mid, sub) { return { top: top, num: num, mid: mid, sub: sub || '' }; }
    if (k < 0) return w('', '', 'READY', 'NO NOTES YET');
    if (k === 0) return w('', '', 'CLEAR', 'NO MORE NOTES');
    if (b) return w(b.side < 0 ? 'LEFT' : 'RIGHT', b.size < 6 ? '' + (b.size + 1) : '', b.size < 6 ? '' : 'HAIRPIN', b.long ? 'LONG' : '');
    if (k === 29) return w('', '', 'JUMP');
    if (k < 33) return w('', '', 'SAND', side[k - 30]);
    if (k < 36) return w('', '', 'ICE', side[k - 33]);
    if (k < 45) return w('', '', 'MIXED', ROAD[Math.floor((k - 36) / 3)] + ' + ' + ROAD[(k - 36) % 3]);
    if (k < 48) return w('ONTO', '', ROAD[k - 45]);
    if (k === 48) return w('', '', 'FINISH');
    if (k < 76) return w('AVERAGE', '' + Math.round(((k - 49) * 5 + 30) * (C.mi ? 0.621371 : 1)), '', 'NEW TARGET');
    return w('', '', 'NOTE');
  };
  C.line = function (c) {
    var k = C.kind(c), w; if (k < 1) return '';
    if (k >= 30 && k < 36) return (k < 33 ? 'SAND' : 'ICE') + ['', ' LEFT', ' RIGHT'][(k - 30) % 3];
    w = C.words(c); return k > 35 && k < 45 ? 'MIXED ROAD' : k > 48 && k < 76 ? 'AVERAGE ' + w.num : [w.top, w.num, w.mid, w.sub].filter(function (q) { return q; }).join(' ');
  };
  // The same words the co-driver speaks
  C.spoken = function (c, into) {
    var k = C.kind(c), b = C.bend(c), side = ['', ' on the left', ' on the right'];
    if (b) return (into ? 'into ' : '') + (b.side < 0 ? 'left ' : 'right ') + NUM[b.size] + (b.long ? ' long' : '');
    if (k >= 30 && k < 33) return 'sand' + side[k - 30];
    if (k >= 33 && k < 36) return 'ice' + side[k - 33];
    if (k >= 36 && k < 45) return 'mixed ' + (ROAD[Math.floor((k - 36) / 3)] + ' and ' + ROAD[(k - 36) % 3]).toLowerCase();
    return C.line(c).toLowerCase();
  };
  // Miles instead of kilometres: the game puts 3 litres more in the tank. Remembered from the last look at the speed, so the other texts need not listen to the tank
  C.miles = function (tank) { return C.mi = Number(tank) >= 32.9 && Number(tank) < 36; };
  C.speed = function (kmh, tank) { return '' + Math.round((Number(kmh) || 0) * (C.miles(tank) ? 0.621371 : 1)); };
  C.short = function (d) { if (C.mi) d *= 1.093613; return (d < 100 ? Math.round(d / 5) * 5 : Math.round(d / 10) * 10) + (C.mi ? ' yd' : ' m'); };
  C.long = function (d) { return C.mi ? (d / 1609.344).toFixed(1) + ' mi' : (d / 1000).toFixed(1) + ' km'; };
  // Metres to the note. The place wraps every 16384 m
  C.dist = function (c, pos) { return ((C.place(c) - (Number(pos) || 0) + 8192 + 16384) % 16384) - 8192; };
  C.far = function (c, pos) {
    if (C.kind(c) < 1) { C.d = 9999; return ''; }
    var d = C.d = C.dist(c, pos);
    return d < 5 ? 'NOW' : d < 1000 ? C.short(d) : C.long(d);
  };
  C.near = function (c, pos, limit) { return C.kind(c) > 0 && C.dist(c, pos) <= limit ? C.tint(c) : '#33407F'; };
  C.gap = function (a, b) { if (C.kind(a) < 1 || C.kind(b) < 1) return ''; var d = (C.place(b) - C.place(a) + 16384) % 16384; return d < 1000 ? '+' + (d < 100 && !C.mi ? d + ' m' : C.short(d)) : '+' + C.long(d); };
  // Far away the cat relaxes. Uses the distance last worked out for the screen, so it need not listen to every metre
  C.mood = function (c) {
    var k = C.kind(c), b = C.bend(c);
    return k < 0 ? 'sleep' : k === 0 || C.d > 250 ? 'cool' : !b ? (k >= 33 && k < 36 ? 'panic' : k < 33 ? 'grin' : 'smile') : b.size < 2 || b.size === 6 ? 'panic' : b.size < 4 ? 'grin' : 'smile';
  };
  C.quips = ['Warp speed!', 'Full power, captain!', 'Zoomies in space!', 'Hit the thrusters!', 'Purrfect orbit!'];
  C.small = { jump: ['Zoomies in space!', 'We have lift-off!'], ice: ['Paws off the brakes!', 'Cold paws, captain!'], sand: ['Is this a litter box?', 'Moon dust!'], road: ['New planet, captain!', 'Mind your paws!'], time: ['New orbit speed!', 'Mind the clock!'], finish: ['Ready for landing!', 'Treats, please!'],
    easy: ['Floating through!', 'Just a wobble!', 'One small turn!'], medium: ['Cosmic drift!', 'Slingshot time!', 'Bank, captain!'], sharp: ['Houston, big turn!', 'Retro rockets, now!', 'Hold my space snacks!'], hairpin: ['Abort! Abort!', 'Black hole ahead!'] };
  C.quip = function (c) {
    var k = C.kind(c), b = C.bend(c), s = C.picture(c), l = C.small[b ? (b.size === 6 ? 'hairpin' : b.size < 2 ? 'sharp' : b.size < 4 ? 'medium' : 'easy') : k === 29 ? 'jump' : s ? ['', 'ice', 'sand', 'road'][s] : k === 48 ? 'finish' : 'time'];
    return l[C.place(c) % l.length];
  };
  C.say = function (a, b, pct) {
    var k = C.kind(a), t;
    if (k < 0) return ['Waiting for pace notes', 'Zzz...'];
    if (k === 0) return ['We have landed!', 'Purrfect orbit!'];
    if (C.d > 400 && C.d < 9999) return [C.quips[C.place(a) % 4], 'Clear road ahead'];
    t = C.spoken(a, false); t = t.charAt(0).toUpperCase() + t.slice(1);
    return [t, C.ok(b) && (b & 128) ? C.spoken(b, true) : C.quip(a)];
  };
  // Early or late, and the average to keep, hidden in the fuel level: 30 litres and a bit, 33 for miles
  C.time = function (tank, c) { var u = C.ok(c) ? Math.round((Number(tank) - (C.miles(tank) ? 33 : 30)) * 1e5) : 0; return u >= 1000 && u < 251000 ? { kmh: Math.floor(u / 1000), late: (u % 1000 - 500) / 10 } : null; };
  C.drift = function (tank, c) { var t = C.time(tank, c); return t ? Math.max(-5, Math.min(5, t.late)) : 0; };
  C.timing = function (tank, c) { var t = C.time(tank, c); return !t ? '' : Math.abs(t.late) < 0.25 ? 'ON TIME' : (Math.abs(t.late) > 49.8 ? 'OVER 50' : Math.abs(t.late).toFixed(1)) + (t.late > 0 ? ' s LATE' : ' s EARLY'); };
  C.timeTint = function (tank, c) { var t = C.time(tank, c), o = t ? Math.abs(t.late) : 0; return o < 1 ? '#35C46A' : o < 3 ? '#FFB020' : '#FF4438'; };
  C.target = function (tank, c) { var t = C.time(tank, c); return t ? 'KEEP ' + Math.round(t.kmh * (C.mi ? 0.621371 : 1)) : ''; };
  return C;
})();
