// Signs of the elements and of their talents, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node glyphs.js <codixel folder> <out folder>
// An index for each pixel: 1..7 a ramp that takes the colours of the element, 8 the line around, 9..12 steel, 13..15 gold.
// The shapes lie in a square of 24 by 24 and are drawn again for each size, not made smaller. As the skills of the original have
// it, the sign of a talent is large, lit from the top left, with a glow and rays or flames behind it up to the frame.
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const SS = 5;
const RAMP = { E: [1, 2, 3, 4, 5, 6, 7], S: [9, 10, 11, 12, 7], G: [13, 14, 15, 7], K: [8] };
const clamp = (v, a = 0, b = .999) => Math.max(a, Math.min(b, v));
const inPoly = (p, x, y) => { let c = false; for (let i = 0, j = p.length - 1; i < p.length; j = i++) { const [a, b] = p[i], [d, e] = p[j]; if ((b > y) !== (e > y) && x < (d - a) * (y - b) / (e - b) + a) c = !c; } return c; };
const seg = (a, c, x, y) => { const ux = c[0] - a[0], uy = c[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy || 1))); return [Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t), t]; };
// a round line through the points, closed or open
const spline = (p, closed = true, k = 6) => { const n = p.length, at = i => closed ? p[(i % n + n) % n] : p[Math.max(0, Math.min(n - 1, i))], o = []; for (let i = 0; i < (closed ? n : n - 1); i++) for (let s = 0; s < k; s++) { const t = s / k, [a, b, c, d] = [at(i - 1), at(i), at(i + 1), at(i + 2)]; o.push([0, 1].map(q => .5 * (2 * b[q] + (c[q] - a[q]) * t + (2 * a[q] - 5 * b[q] + 4 * c[q] - d[q]) * t * t + (3 * b[q] - a[q] - 3 * c[q] + d[q]) * t * t * t))); } if (!closed) o.push(p[n - 1]); return o; };
// ---- shapes: each gives a brightness 0..1, or null outside
const poly = (p, a, z = a, r = "E") => { const ys = p.map(q => q[1]), y0 = Math.min(...ys), y1 = Math.max(...ys); return { r, f: (x, y) => inPoly(p, x, y) ? a + (z - a) * (y - y0) / (y1 - y0) : null }; };
const blob = (p, a, z = a, r = "E") => poly(spline(p), a, z, r);
const ball = (cx, cy, R, hi = .98, lo = .12, r = "E", ry = R) => ({ r, f: (x, y) => { const u = (x - cx) / R, v = (y - cy) / ry, d = Math.hypot(u, v); if (d > 1) return null; const l = .5 - .5 * (u * .6 + v * .8) * 1.1 - d * d * .2; return lo + (hi - lo) * clamp(l + .12); } });
const ring = (cx, cy, R, w, a = .85, z = .35, r = "E", a0 = -9, a1 = 9) => ({ r, f: (x, y) => { const d = Math.hypot(x - cx, y - cy), t = Math.atan2(y - cy, x - cx); return Math.abs(d - R) < w && t >= a0 && t <= a1 ? a + (z - a) * clamp(((x - cx) * .6 + (y - cy) * .8) / R * .5 + .5) : null; } });
const line = (pts, w0, w1 = w0, a = .9, z = a, r = "E") => ({ r, f: (x, y) => { let best = null, n = pts.length - 1; for (let i = 0; i < n; i++) { const [d, t] = seg(pts[i], pts[i + 1], x, y), k = (i + t) / n, w = w0 + (w1 - w0) * k; if (d < w) { const v = a + (z - a) * k - .25 * d / w; if (best === null || v > best) best = v; } } return best; } });
const curve = (pts, ...o) => line(spline(pts, false), ...o);
const star = (cx, cy, r0, r1, n, turn = 0, a = 1, z = .35, r = "E", pw = 1.5) => ({ r, f: (x, y) => { const d = Math.hypot(x - cx, y - cy), t = Math.atan2(y - cy, x - cx) + turn, k = Math.abs(((t / (2 * Math.PI) * n) % 1 + 1) % 1 - .5) * 2, R = r0 + (r1 - r0) * Math.pow(k, pw); return d < R ? a + (z - a) * d / r1 : null; } });
// a star with cut faces, one side of each point in the light
const cutStar = (cx, cy, R, r, n = 4, turn = 0, ramp = "E", hi = 1, lo = .42) => ({ r: ramp, f: (x, y) => { const d = Math.hypot(x - cx, y - cy), t = ((Math.atan2(y - cy, x - cx) + Math.PI / 2 - turn) / (2 * Math.PI) * n % 1 + 1) % 1, k = t > .5 ? 1 - t : t, a = k * 2 * Math.PI / n, h = Math.PI / n; if (d * (Math.sin(h - a) * 0 + 1) > R * r * Math.sin(h) / (R * Math.sin(a) + r * Math.sin(h - a))) return null; const face = Math.floor(((Math.atan2(y - cy, x - cx) + Math.PI / 2 - turn) / (2 * Math.PI) * n % n + n) % n), mid = turn - Math.PI / 2 + (face + t) * 2 * Math.PI / n; const lit = t > .5 ? 1 : 0; return clamp((lit ? hi : lo) - .12 * Math.cos(mid - Math.PI / 4) - .1 * d / R); } });
const fn = (f, r = "E") => ({ r, f });
const dot = (x, y, R, v = .95, r = "E") => ({ r, f: (u, w) => Math.hypot(u - x, w - y) < R ? v : null });
const flat = l => ({ ...l, flat: 1 }); // no edge light: an eye, a hole, a glint
const drop = (cx, cy, R, hi = .98, lo = .15) => fn((x, y) => { const t = (y - (cy - R * 2.1)) / (R * 2.1); let d; if (y > cy) d = Math.hypot(x - cx, y - cy) / R; else if (t > 0) d = Math.abs(x - cx) / (R * Math.pow(t, 1.25) + .01); else return null; if (d > 1) return null; return clamp(lo + (hi - lo) * (.55 - .38 * (x - cx) / R - .22 * (y - cy) / R + .1)); });
const mirror = l => ({ ...l, f: (x, y) => l.f(24 - x, y) });
const both = l => [l, mirror(l)];
const turn = (l, a, cx = 12, cy = 12) => ({ ...l, f: (x, y) => { const u = x - cx, v = y - cy, c = Math.cos(a), s = Math.sin(a); return l.f(cx + u * c + v * s, cy - u * s + v * c); } });
const move = (l, k, dx = 0, dy = 0, cx = 12, cy = 12) => ({ ...l, f: (x, y) => l.f(cx + (x - dx - cx) / k, cy + (y - dy - cy) / k) });

// ---- things that come more than once
const FIRE = [[12.8, .6], [13.4, 4.4], [17, 8.6], [18.8, 5.4], [20.8, 11], [21, 16.6], [17.6, 21.6], [12, 23.2], [6.4, 21.6], [3, 16.6], [3.6, 10.8], [5.8, 7], [7.2, 10.4], [9.8, 7.4], [10.6, 3.6]];
const FIRE2 = [[12.6, 7], [13.4, 10.6], [16.4, 13.2], [17.6, 11.4], [18.4, 16.4], [16, 20.8], [12, 22.3], [7.8, 20.8], [5.6, 16.8], [6.8, 12.6], [8.4, 14.2], [10.8, 11.2]];
const FIRE3 = [[12.4, 12.4], [14, 15.4], [15.2, 18], [14.2, 20.8], [12, 21.8], [9.6, 20.8], [8.8, 18.2], [10, 15.8], [11.4, 15.2]];
const flame = (a = .28, z = .5) => [blob(FIRE, a, z), blob(FIRE2, .58, .78), blob(FIRE3, .86, .99)];
const sword = (w = 2.2) => [ // up, then turned
  poly([[12 - w, 4.4], [12, .4], [12, 16], [12 - w, 16]], .99, .72, "S"), poly([[12, .4], [12 + w, 4.4], [12 + w, 16], [12, 16]], .52, .28, "S"), flat(poly([[11.6, 4], [12.4, 4], [12.4, 15], [11.6, 15]], .82, .5, "S")),
  poly([[10.9, 17.6], [13.1, 17.6], [13.1, 21], [10.9, 21]], .5, .2), poly([[6.6, 15.2], [17.4, 15.2], [18, 17.8], [13.4, 17.4], [10.6, 17.4], [6, 17.8]], .85, .35, "G"), ball(12, 21.9, 1.9, .95, .2, "G")];
const shield = k => [[12 - 8.6 * k, 12 - 8.2 * k], [12 - 4 * k, 12 - 8.4 * k], [12, 12 - 10.4 * k], [12 + 4 * k, 12 - 8.4 * k], [12 + 8.6 * k, 12 - 8.2 * k], [12 + 8 * k, 12 + 1.6 * k], [12 + 4.8 * k, 12 + 7 * k], [12, 12 + 10.6 * k], [12 - 4.8 * k, 12 + 7 * k], [12 - 8 * k, 12 + 1.6 * k]];
const side = (p, s) => p.filter(q => s < 0 ? q[0] <= 12 : q[0] >= 12);
const eyes = (x, y, R, v = 0) => both(flat(dot(x, y, R, v, "K")));
const claw = blob([[12.6, -.4], [14, 7], [13.6, 14], [11.6, 24.4], [10.6, 15], [10.8, 7]], 1, .6);
const skull = (r = "E") => [blob([[12, 1.8], [17.4, 3.4], [20, 8], [19, 12.6], [16.6, 15], [16.2, 20.4], [12, 21.6], [7.8, 20.4], [7.4, 15], [5, 12.6], [4, 8], [6.6, 3.4]], 1, .46, r), ...both(flat(blob([[6.6, 9.4], [9.4, 8.4], [11, 10.6], [9.8, 13], [7.2, 12.6]], 0, 0, "K"))), flat(poly([[12, 12.6], [13.5, 15.6], [10.5, 15.6]], 0, 0, "K")), ...[9.9, 12, 14.1].map(x => flat(poly([[x - .4, 17.6], [x + .4, 17.6], [x + .4, 21], [x - .4, 21]], 0, 0, "K")))];
const heart = (cx, cy, k) => fn((x, y) => { const u = (x - cx) / (8.4 * k), v = -(y - cy) / (8.2 * k), h = Math.pow(u * u + v * v - .72, 3) - u * u * v * v * v * 1.1; return h < 0 ? clamp(.6 - u * .4 + v * .34) : null; });
const leaf = (cx, cy, L, W, a) => turn(fn((x, y) => { const t = (y - (cy - L)) / (2 * L); if (t < 0 || t > 1) return null; const w = W * Math.pow(Math.sin(Math.PI * Math.pow(t, .8)), .85), d = (x - cx) / (w || .01); if (Math.abs(d) > 1) return null; if (Math.abs(x - cx) < .42) return .16; return (d < 0 ? .9 : .52) - .2 * t + (Math.abs(((y + Math.abs(x - cx) * .9) % 2.8) - 1.4) < .3 ? -.17 : 0); }), a, cx, cy);
const plus = (k, r = "E", hi = 1, lo = .6) => [poly([[12 - 3 * k, 12 - 9 * k], [12 + 3 * k, 12 - 9 * k], [12 + 3 * k, 12 + 9 * k], [12 - 3 * k, 12 + 9 * k]], hi, lo, r), flat(poly([[12 - 9 * k, 12 - 3 * k], [12 + 9 * k, 12 - 3 * k], [12 + 9 * k, 12 + 3 * k], [12 - 9 * k, 12 + 3 * k]], (hi * 2 + lo) / 3, (hi + lo * 2) / 3, r))];
const wing = [ // the left one: feathers from the lowest to the highest, the arm over them
  blob([[10.6, 14], [7.4, 18.6], [5.4, 18.4], [6.2, 14.4], [9, 11]], .62, .3, "S"), blob([[10, 12], [5.4, 16], [2.8, 15.2], [4, 11.6], [8.6, 9]], .76, .42, "S"), blob([[9.6, 10], [3.8, 12.4], [1, 10.6], [3, 7.6], [8, 6.6]], .86, .52, "S"),
  blob([[9.6, 9], [3.4, 7.8], [.8, 3.4], [4, 3], [8.6, 5]], .96, .62, "S"), blob([[10.6, 13], [8, 9.6], [5, 6.4], [1, 2.6], [6.4, 3.6], [9.6, 6], [11, 9.6]], 1, .74, "S")];

const G = {
  // ---- the elements
  "E-FIRE": [...flame(), flat(dot(4.4, 4.6, .9, .7)), flat(dot(21.6, 3.2, .8, .7)), flat(dot(8, 2.2, .6, .6))],
  "E-FROST": [...[0, 1, 2].flatMap(i => { const a = i * Math.PI / 3; return [turn(line([[12, .8], [12, 23.2]], 1.05, 1.05, .95), a), ...[0, Math.PI].flatMap(b => [-1, 1].flatMap(s => [turn(line([[12, 6.4], [12 + 3.6 * s, 3.2]], .85, .6, .86), a + b), turn(line([[12, 9.6], [12 + 2.4 * s, 7.4]], .75, .5, .74), a + b)]))]; }), cutStar(12, 12, 4.2, 3.6, 6, 0, "E", 1, .6)],
  "E-WIND": [curve([[1.4, 8.6], [7, 9.4], [13, 9.2], [17.4, 7.4], [17.6, 3.6], [14.6, 2.4], [12.6, 4.6], [14, 6.2]], 1.9, .8, .98, .78), curve([[3.4, 18.4], [8, 17.6], [12, 18.2], [13.6, 20.6], [11.8, 22.6], [9.4, 21.6]], 1.5, .7, .72, .42), curve([[.8, 13.6], [8, 13.2], [16, 13], [21.4, 13.8], [22.8, 17.2], [20, 19.8], [17.4, 18.4], [18, 16.4]], 1.9, .8, .9, .62)],
  "E-DIVINE": [cutStar(12, 12, 10, 3.6, 8, Math.PI / 8, "G", .7, .3), ring(12, 12, 7.3, .9, .95, .45, "G"), cutStar(12, 12, 11.9, 3.9, 4, 0, "E", 1, .62), flat(dot(12, 12, 1.5, .99))],
  "E-DARK": [star(12, 12, 8, 11.9, 9, .4, .3, .5, "E", 1.2), ring(12, 12, 8.6, 1.3, .86, .36), ball(12, 12, 7.5, .22, 0), blob([[3.6, 12], [8, 8.4], [12, 7.4], [16, 8.4], [20.4, 12], [16, 15.6], [12, 16.6], [8, 15.6]], .95, .7), ball(12, 12, 4, .62, .28), flat(blob([[12, 7.8], [13.3, 12], [12, 16.2], [10.7, 12]], 0, 0, "K")), flat(dot(10.2, 10.2, .8, .99))],
  "E-POISON": [drop(12, 14.8, 7.6, .9, .16), ...both(flat(blob([[6.8, 12.8], [9.6, 12.2], [10.8, 14.6], [9, 16.6], [6.8, 15.6]], 0, 0, "K"))), flat(poly([[9.2, 18.4], [14.8, 18.4], [13.6, 20], [10.4, 20]], 0, 0, "K")), ball(20.2, 6.2, 2.3, 1, .35), ball(4, 7.6, 1.9, 1, .35), ball(17.4, 2.2, 1.2, .95, .6)],
  "E-CALM": [...[1.32, .7].flatMap((a, i) => [-a, a].map(b => turn(blob([[12, .6 + i], [15, 7], [15, 12.6], [12, 18], [9, 12.6], [9, 7]], [.62, .82][i], [.24, .36][i]), b, 12, 18))), blob([[12, 1], [15.4, 7.4], [15.6, 13], [12, 18.6], [8.4, 13], [8.6, 7.4]], 1, .6), ...both(turn(blob([[12, 6], [14.6, 11], [14.4, 15], [12, 18.6], [9.8, 15], [9.8, 11]], .92, .46), -.42, 12, 18.6)), flat(line([[3, 21.4], [21, 21.4]], .7, .7, .66)), flat(line([[7, 23.3], [17, 23.3]], .55, .55, .45))],
  "E-BLOOD": [drop(12, 15, 7.9, .86, .1), flat(curve([[7.2, 14.4], [7.4, 17.4], [9.6, 20]], .8, .5, .98, .8)), flat(dot(10, 9.6, .9, .98)), drop(20.8, 8, 2.3, .9, .25), drop(3.6, 9.4, 1.9, .85, .25), drop(19.4, 21.4, 1.3, .7, .3)],
  "E-STORM": [poly([[14.8, .4], [3.6, 13.4], [10.2, 13.4], [6.8, 23.8], [20.6, 9.4], [13.6, 9.4], [18.8, .4]], .82, .36), poly([[14.8, .4], [3.6, 13.4], [7, 13.4], [17, .4]], 1, .92), poly([[10.2, 13.4], [12.4, 13.4], [8.6, 20.6], [6.8, 23.8]], 1, .8), line([[1.4, 4.4], [4.8, 5.8], [3.6, 8.6]], .7, .5, .8), line([[22.8, 14.6], [20, 16.8], [21.6, 20]], .7, .5, .7)],
  "E-MOON": [fn((x, y) => { if (Math.hypot(x - 11, y - 12) > 10.8 || Math.hypot(x - 15.8, y - 9.2) < 8.5) return null; const pit = [[4.6, 15, 1.5], [8.4, 19.4, 1.2], [3.6, 9.6, 1]].some(([a, b, q]) => Math.hypot(x - a, y - b) < q); return clamp(.98 - Math.hypot(x - 4, y - 7) * .05 - (pit ? .2 : 0)); }), cutStar(17, 8.6, 5, 1.6, 4, 0, "E", 1, .7), cutStar(21, 16.6, 2.8, 1, 4, 0, "E", 1, .7)],
  "E-SOUL": [blob([[12, .8], [17, 2.6], [19.4, 7.6], [19.4, 13], [21.6, 16.4], [19.4, 17.6], [19.6, 22.6], [16.4, 20.4], [14, 23.4], [11.6, 20.6], [8.4, 23], [7, 19.6], [4, 20.4], [4.8, 16.6], [2.4, 14.6], [4.6, 12], [4.8, 7], [7.4, 2.4]], .98, .36), ...both(flat(blob([[7.2, 7.4], [9.4, 6.6], [10.6, 9], [9.6, 11.4], [7.6, 10.6]], 0, 0, "K"))), flat(blob([[12, 12.4], [13.6, 14.4], [12, 17], [10.4, 14.4]], 0, 0, "K"))],
  "E-NATURE": [curve([[12.6, 23.6], [11.6, 19], [12, 12]], 1.2, .8, .55, .4, "G"), leaf(5.6, 14.6, 6.4, 3.9, -.95), leaf(18.4, 14.6, 6.4, 3.9, .95), leaf(12, 8.2, 8, 5.2, 0)],
  "E-HELL": [...flame(.2, .36).slice(0, 1), ...skull().slice(0, 4).map(l => move(l, .84, 0, 2.4)), ...both(flat(dot(9.6, 11.6, .9, .7))), flat(poly([[9.4, 18.2], [14.6, 18.2], [14.6, 19.2], [9.4, 19.2]], 0, 0, "K")), ...both(curve([[7.6, 10.6], [3.6, 10.6], [1.2, 7], [2.6, 2]], 2.1, .4, .95, .6, "G"))],
  // ---- the talents
  "CHANCE": [cutStar(12, 12, 6.4, 3, 4, Math.PI / 4, "G", .9, .4), cutStar(12, 12, 12, 3.6), flat(dot(12, 12, 1.2, .99))],
  "POWER": [...sword().map(l => turn(move(l, 1.06), .72))],
  "REACH": [ring(12, 12, 5.4, 1.1, .95, .55), ball(12, 12, 2.7, 1, .5), ...[0, 1, 2, 3].map(i => turn(poly([[12, -.6], [16.2, 4.2], [12, 3], [7.8, 4.2]], 1, .7, "S"), i * Math.PI / 2))],
  "SPLASH": [star(12, 12, 4, 10.4, 9, .3, .9, .42, "E", 1.1), star(12, 12, 3, 6.6, 9, .05, 1, .82, "E", 1.1), ...[[3, 3.4, 1.8], [21, 4, 2], [20.6, 20.6, 1.7], [3.6, 20, 1.9]].map(([x, y, q]) => cutStar(x, y, q * 1.5, q, 4, .5, "S", 1, .5))],
  "JUMP": [curve([[3.4, 18.4], [5, 9.4], [8.6, 7.6], [11.6, 17]], 1.3, 1.3, .9, .9), curve([[11.6, 17], [13.2, 6], [17.4, 4], [19.6, 11]], 1.3, 1.5, .98, .98), poly([[15.4, 11], [23.6, 10.2], [20.4, 18.4]], 1, .7), ball(3.4, 19, 2.8, 1, .35), ball(11.6, 18.4, 2.8, 1, .35)],
  "DOT": flame(.36, .5),
  "TIME": [blob([[6.6, 4], [17.4, 4], [16.8, 8], [13, 12], [16.8, 16], [17.4, 20], [6.6, 20], [7.2, 16], [11, 12], [7.2, 8]], .98, .7, "S"), flat(poly([[8.4, 7.4], [15.6, 7.4], [12.5, 11.4], [12.5, 15.4], [16, 19.4], [8, 19.4], [11.5, 15.4], [11.5, 11.4]], .95, .55)), poly([[4.4, 1], [19.6, 1], [19.6, 4.4], [4.4, 4.4]], .9, .4, "G"), poly([[4.4, 19.6], [19.6, 19.6], [19.6, 23], [4.4, 23]], .8, .25, "G")],
  "EXPOSE": [blob([[.6, 12], [6, 6.8], [12, 5], [18, 6.8], [23.4, 12], [18, 17.2], [12, 19], [6, 17.2]], 1, .7, "S"), ball(12, 12, 5.4, .95, .2), flat(dot(12, 12, 2.5, 0, "K")), flat(dot(10, 9.8, 1.3, .99)), ...[[3.6, 6, 1.8, 3.2], [20.4, 6, 22.2, 3.2], [12, 3.6, 12, .4], [8, 4.4, 7, 1.4], [16, 4.4, 17, 1.4]].map(([a, b, c, d]) => line([[a, b], [c, d]], .8, .5, .9))],
  "WEAKEN": [...[poly([[9.4, 10.6], [10.8, 8.8], [12, 11.4], [12, 16], [9.4, 16]], .99, .72, "S"), poly([[12, 11.4], [13.2, 9.6], [14.6, 12], [14.6, 16], [12, 16]], .52, .3, "S"), ...sword().slice(3)].map(l => turn(move(l, 1.22, 0, .4), .72)), ...[poly([[9.4, 4.6], [12, -.4], [12, 7.4], [10.8, 5.4], [9.4, 7.4]], 1, .8, "S"), poly([[12, -.4], [14.6, 4.6], [14.6, 8.4], [13.2, 6], [12, 7.4]], .55, .36, "S")].map(l => turn(move(l, 1.22, 2.6, 1.4), .95))],
  "STUN": [...[poly([[10.4, 9], [13.6, 9], [13.2, 24], [10.8, 24]], .8, .25, "G"), poly([[3, 1.4], [21, 1.4], [22.4, 3.8], [22.4, 9.2], [21, 11.6], [3, 11.6], [1.6, 9.2], [1.6, 3.8]], .98, .24, "S"), flat(poly([[9, 1.4], [15, 1.4], [15, 11.6], [9, 11.6]], .95, .45))].map(l => turn(move(l, .96), .6)), ...[[4.4, 17.4, 4], [20, 21, 3]].map(([x, y, q]) => cutStar(x, y, q, q * .45, 5))],
  "LEECH": [blob([[1, 3], [7, 1.2], [12, 3], [17, 1.2], [23, 3], [22, 8], [17, 7.2], [12, 8.6], [7, 7.2], [2, 8]], .72, .3), ...both(blob([[3.4, 6], [6.4, 5.4], [9.4, 6.2], [9, 12], [7, 18.6], [5.2, 13]], 1, .66, "S")), drop(12, 19, 3.9, 1, .35)],
  "LIFEKILL": [heart(12, 12.8, 1.34), ...plus(.58, "S", 1, .8).map(l => move(l, 1, 0, -.6))],
  "MANA": [poly([[12, .6], [4, 7.6], [12, 9]], 1, .8), poly([[12, .6], [20, 7.6], [12, 9]], .66, .5), poly([[4, 7.6], [12, 9], [12, 23.4]], .74, .5), poly([[20, 7.6], [12, 9], [12, 23.4]], .36, .16), flat(poly([[12, 3.4], [7.4, 7.4], [12, 8.2]], 1, 1))],
  "MANAKILL": [ball(12, 15, 8.4, .96, .4, "S"), fn((x, y) => Math.hypot(x - 12, y - 15) < 6.9 && y > 12 + Math.sin(x * .9) * .7 ? clamp(.98 - (y - 11.6) * .07) : null), poly([[9.4, 3.4], [14.6, 3.4], [14.6, 8], [9.4, 8]], .95, .6, "S"), poly([[8, .6], [16, .6], [16, 3.8], [8, 3.8]], .8, .3, "G"), flat(dot(9.4, 17, 1.1, .99)), flat(dot(14, 18.8, .9, .99)), flat(curve([[6.4, 15.4], [7, 11.6], [9.4, 9.4]], .6, .6, .99, .99, "S"))],
  "CHAIN": [...[[7.4, 7.4], [16.6, 16.6]].map(([a, b]) => turn(fn((x, y) => { const d = Math.hypot(x - a, Math.max(0, Math.abs(y - b) - 3)); return d < 5 && d > 2.2 ? clamp(.92 - (x - a + 3) * .07) : null; }, "S"), -Math.PI / 4, a, b)), cutStar(12, 12, 5.4, 2)],
  "CRIT": [-1, 0, 1].map(i => turn(move(claw, i ? .84 : 1, i * 6), .5)),
  "TWICE": [-.785, .785].flatMap(a => sword(1.7).map(l => move(turn(l, a, 12, 9.4), 1, 0, 1))),
  "NOVA": [star(12, 12, 6.6, 12, 12, 0, .74, .4, "E", 1.1), star(12, 12, 4.6, 8.6, 12, .26, 1, .74, "E", 1.1), ball(12, 12, 4, 1.1, .86)],
  "GUARD": [poly(shield(1.12), .98, .42, "S"), flat(poly(side(shield(.84), -1), .78, .5)), flat(poly(side(shield(.84), 1), .46, .16)), ...[[[10.7, 4], [13.3, 4], [13.3, 20], [10.7, 20]], [[5.2, 8.8], [18.8, 8.8], [18.6, 11.6], [5.4, 11.6]]].map(p => flat(poly(p, .95, .5, "G")))],
  "SHIELD": [ring(12, 12, 11, 1, 1, .5), poly(shield(.8), 1, .5, "S"), flat(poly(side(shield(.58), -1), .92, .64)), flat(poly(side(shield(.58), 1), .5, .28)), flat(curve([[3.4, 9.4], [5.6, 5.4], [9.4, 3.2]], .7, .5, .99))],
  "THORNS": [cutStar(12, 12, 12.2, 5, 8, 0, "S", 1, .4), ball(12, 12, 6.2, .95, .12), ...[[12, 12], [8.6, 10], [15.4, 10], [10.2, 15.4], [14.4, 15]].map(([x, y]) => flat(dot(x, y, .9, .99)))],
  "SURVIVE": [...wing.flatMap(both), ring(12, 3, 2.9, .8, 1, .6, "G"), heart(12, 13.4, .82), flat(dot(9.4, 11, 1.1, .99))],
  "PARTY": [poly([[10.6, 12], [13.4, 12], [13, 19], [11, 19]], .8, .4, "G"), blob([[6, 20.4], [12, 18.4], [18, 20.4], [18.6, 23], [5.4, 23]], .9, .3, "G"), blob([[2.6, 3], [12, 2], [21.4, 3], [20, 9.4], [15.6, 13.6], [8.4, 13.6], [4, 9.4]], .98, .25, "G"), flat(fn((x, y) => Math.pow((x - 12) / 8, 2) + Math.pow((y - 3.6) / 2, 2) < 1 ? .96 - (x - 5) * .03 : null)), cutStar(12, 9, 3.2, 1.4)],
  "REGEN": [...plus(1.12, "E", 1, .5), flat(poly([[9.8, 3.4], [11.8, 3.4], [11.8, 11.8], [3.4, 11.8], [3.4, 9.8], [9.8, 9.8]], 1))],
  "RAGE": [blob([[12, 3], [18.4, 4.6], [21, 9.6], [19.6, 16], [16, 22.4], [12, 23.4], [8, 22.4], [4.4, 16], [3, 9.6], [5.6, 4.6]], .82, .2), ...both(curve([[6, 6.6], [2.6, 6], [1, 2.8], [3, .2]], 1.9, .4, .98, .6, "G")), ...both(flat(poly([[4.8, 9.6], [11, 12.8], [7.4, 14.2], [5, 12.4]], 1, .9, "G"))), ...both(flat(line([[4, 7.8], [11.4, 11.6]], .8, .8, .02))), ball(12, 14, 1.9, .7, .3), flat(blob([[6.6, 17.2], [12, 16.4], [17.4, 17.2], [15.4, 21.2], [8.6, 21.2]], 0, 0, "K")), ...both(flat(poly([[7.4, 17], [10, 16.8], [8.8, 20.4]], 1, .9, "S"))), ...both(flat(poly([[10.4, 21], [12, 21], [11.2, 18.8]], 1, .9, "S")))],
  "EXECUTE": [line([[12, .6], [12, 24]], 1.3, 1.3, .8, .35, "G"), ...both(blob([[12.6, 4.6], [16.6, 4.4], [20.4, 1], [23, 5.6], [23, 10.4], [20.4, 15], [16.6, 11.6], [12.6, 11.4]], .95, .36, "S")), ...both(flat(curve([[20.8, 2.2], [22.4, 6], [22.4, 10], [20.8, 13.8]], .7, .7, .75, .75, "S")))].map(l => turn(move(l, .96), .5)),
  "OPENER": [line([[12, 5], [12, 22]], 1.2, 1.2, .9, .45, "G"), ...[0, 2.8, 5.6].map(k => line([[8.4, 23.6 - k], [12, 20 - k], [15.6, 23.6 - k]], 1, 1, .95, .7, "S")), poly([[12, -1.4], [12, 8], [6.6, 9.6]], 1, .8), poly([[12, -1.4], [17.4, 9.6], [12, 8]], .6, .34)].map(l => turn(l, .785)),
  "BOSS": [poly([[1.4, 5.4], [7.2, 10.6], [12, 1.8], [16.8, 10.6], [22.6, 5.4], [20.4, 18.4], [3.6, 18.4]], 1, .34, "G"), poly([[3.4, 18.2], [20.6, 18.2], [20.6, 22.4], [3.4, 22.4]], .8, .2, "G"), cutStar(12, 14, 3.8, 2.9, 4), ...both(ball(6.8, 15, 1.5, 1, .4)), ball(12, 2.4, 1.9, 1, .4), ...both(ball(1.9, 5.4, 1.7, 1, .4))],
  "MIGHT": [[7.6, .6, .3, "E"], [3.8, .86, .5, "E"], [0, 1, .66, "S"]].map(([d, a, z, r]) => poly([[12, 1 + d], [21.8, 9.6 + d], [21.8, 14.4 + d], [12, 6.4 + d], [2.2, 14.4 + d], [2.2, 9.6 + d]], a, z, r)),
  "SPREAD": [...[[3, 4.4], [21, 4.4], [3.4, 20.6], [20.6, 20.6]].flatMap(([x, y]) => [line([[12, 12], [x, y]], .9, .9, .5), ball(x, y, 2.8, 1, .3)]), ...skull("E").map(l => move(l, .84, 0, .2))],
};
// what is behind a talent: rays, flames, streaks from the lower left, or rings; 0 the middle, 1 the frame
const ray = (n, t0 = 0) => (x, y, d) => { const t = Math.atan2(y, x) + t0, k = Math.abs(((t / (2 * Math.PI) * n) % 1 + 1) % 1 - .5) * 2; return .62 - d * .36 + (k > .5 ? .13 : -.1) * (.3 + d); };
const fires = (x, y, d) => { const h = .5 + .28 * Math.sin(x * 6.4 + 1) + .2 * Math.sin(x * 13 + 2), v = (1 - y) / 2; return v < h * .9 ? .66 - v * .36 : v < h * .9 + .2 ? .4 - v * .1 : .2 - d * .08; };
const streaks = (x, y, d) => { const u = (x - y) * .7071, v = (x + y) * .7071; return .52 - d * .3 + .16 * Math.sin(v * 15 + Math.sin(u * 2) * .6) * (.4 + d); };
const waves = (x, y, d) => .56 - d * .34 + (Math.sin(d * 15) > .1 ? .13 : -.1);
const BACK = { CHANCE: ray(12), POWER: fires, REACH: waves, SPLASH: ray(14, .2), JUMP: streaks, DOT: waves, TIME: waves, EXPOSE: ray(12, .1), WEAKEN: streaks, STUN: ray(10), LEECH: waves, LIFEKILL: ray(12), MANA: ray(10, .3), MANAKILL: ray(12), CHAIN: streaks, CRIT: streaks, TWICE: fires, NOVA: ray(16), GUARD: ray(10), SHIELD: waves, THORNS: ray(8), SURVIVE: ray(14), PARTY: ray(12), REGEN: waves, RAGE: fires, EXECUTE: streaks, OPENER: streaks, BOSS: ray(12), MIGHT: ray(12, .3), SPREAD: waves };

// M pixels wide, k of them for one of a shape; back: fills all of it
function draw(L, M, k, back) {
  const px = new Uint8Array(M * M), id = new Int16Array(M * M).fill(-1), val = new Float32Array(M * M), at = (i, j) => i < 0 || j < 0 || i >= M || j >= M ? -1 : id[j * M + i];
  for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) {
    const votes = new Map(); let n = 0;
    for (let q = 0; q < SS; q++) for (let p = 0; p < SS; p++) {
      const x = 12 + (i + (p + .5) / SS - M / 2) / k, y = 12 + (j + (q + .5) / SS - M / 2) / k;
      for (let l = L.length - 1; l >= 0; l--) { const v = L[l].f(x, y); if (v !== null) { n++; const o = votes.get(l) || [0, 0]; votes.set(l, [o[0] + 1, o[1] + v]); break; } }
    }
    if (n < SS * SS * .46) continue;
    const [l, [c, s]] = [...votes].sort((a, b) => b[1][0] - a[1][0])[0];
    id[j * M + i] = l; val[j * M + i] = s / c;
  }
  for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) {
    const l = id[j * M + i]; if (l < 0) continue;
    let v = val[j * M + i]; const ramp = RAMP[L[l].r], up = Math.min(at(i - 1, j), at(i, j - 1)), down = Math.min(at(i + 1, j), at(i, j + 1)), one = 1 / ramp.length;
    if (!L[l].flat && ramp.length > 1) { // light on the edges to the top left, dark on those to the lower right, a shadow below what is in front
      if (up < 0) v += one * .8; else if (down < 0) v -= one * .9;
      if ([at(i - 1, j), at(i, j - 1), at(i - 1, j - 1)].some(o => o > l && !L[o].flat)) v -= one * 1.5;
    }
    px[j * M + i] = ramp[P.band(clamp(v), ramp.length, i, j, back || M < 30 ? 0 : .16)];
  }
  const o = px.slice(), near = (i, j, D) => D.some(([u, w]) => at(i + u, j + w) >= 0), N4 = [[1, 0], [-1, 0], [0, 1], [0, -1]], N8 = [...N4, [1, 1], [-1, 1], [1, -1], [-1, -1]];
  for (let j = 0; j < M; j++) for (let i = 0; i < M; i++) {
    if (px[j * M + i]) continue;
    if (near(i, j, N4) || (back && near(i, j, [[-1, -1]]))) { o[j * M + i] = 8; continue; }
    if (!back) continue;
    const x = (i + .5) / M * 2 - 1, y = (j + .5) / M * 2 - 1, d = Math.hypot(x, y); let v = back(x, y, d);
    if (near(i, j, N8) || [[2, 0], [-2, 0], [0, 2], [0, -2]].some(([u, w]) => at(i + u, j + w) >= 0)) v += .1; // the glow around it
    o[j * M + i] = [1, 1, 2, 2, 3, 3, 4, 4, 5, 5][Math.floor(clamp(v - .05) * 10)];
  }
  if (back) for (let q = 0; q < M * M; q++) if (Math.hypot(q % M + .5 - M / 2, Math.floor(q / M) + .5 - M / 2) > M / 2 + .1) o[q] = 0; // round, as the skills of the original are
  return o;
}
// the bubble of "Talk", behind all others
G.TALK = [blob([[3, 2.4], [12, 1.6], [21, 2.4], [22.6, 9], [21, 15.6], [12, 16.4], [9.4, 16.6], [4.6, 22.4], [5, 16.2], [3, 15.6], [1.4, 9]], 1, .5, "S"), ...[7.64, 12.4, 17.16].map(x => flat(poly([[x - 1.19, 8.03], [x + 1.19, 8.03], [x + 1.19, 10.41], [x - 1.19, 10.41]], .2, .2, "G")))];
const names = Object.keys(G), ELEMENTS = 13;
// the elements bare in the list and above an enemy, and over rays in a large place; a talent in a small and in a large one
const SIZES = { LIST: [32, 1.26], BATTLE: [24, .96], SMALL: [26, .95], LARGE: [32, 1.17] };
const isTalent = n => n in BACK, make = (n, s) => draw(G[n], SIZES[s][0], SIZES[s][1] * (s === "LARGE" && !isTalent(n) ? .88 : 1), s === "LIST" || s === "BATTLE" ? null : BACK[n] || ray(12));
const LIST = names.filter(n => !isTalent(n)).map(n => [n, make(n, "LIST")]), SMALL = names.filter(isTalent).map(n => [n, make(n, "SMALL")]);
const BATTLE = names.slice(0, ELEMENTS).map(n => [n, make(n, "BATTLE")]);
const LARGE = names.filter(n => n !== "TALK").map(n => [n, make(n, "LARGE")]);
const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)));
const REST = [[12, 8, 12], [52, 50, 62], [100, 100, 116], [156, 160, 174], [210, 216, 224], [108, 66, 30], [184, 126, 50], [240, 198, 104]];
const show = ([n, px], i) => { const M = Math.sqrt(px.length), b = new P.Buf(M, M); px.forEach((v, q) => { if (v) b.pset(q % M, Math.floor(q / M), v < 8 ? ramps[i % 13][v - 1] : REST[v - 8]); }); return { buf: b, label: n.slice(0, 9), scale: 4 }; };
fs.mkdirSync(OUT, { recursive: true });
P.save(P.sheet(LIST.map(show), { cols: 7 }), OUT + "/signs-list.png");
P.save(P.sheet([...SMALL, ...BATTLE].map((l, i) => show(l, i < 30 ? i : i - 30)), { cols: 10 }), OUT + "/signs-small.png");
P.save(P.sheet(LARGE.map((l, i) => show(l, i < 13 ? i : i - 13)), { cols: 9 }), OUT + "/signs-large.png");
// ---- for the game, a letter for each pixel
const table = (name, count, L) => { const M = Math.sqrt(L[0][1].length); return `const char ${name}[${count}][${M}][${M} + 1] = {\n` + L.map(([n, px]) => `    { /* ${n} */\n` + Array.from({ length: M }, (_, y) => `        "${[...px.slice(y * M, y * M + M)].map(v => String.fromCharCode(97 + v)).join("")}",`).join("\n") + "\n    },").join("\n") + "\n};\n"; };
fs.writeFileSync(OUT + "/elementart.c", `/* elementart.c - see elementart.h. Written by tools/elements/glyphs.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/elementart.h"

const uint8_t ELEMENTART_aMetal[7][3] = {
    {52, 50, 62}, {100, 100, 116}, {156, 160, 174}, {210, 216, 224}, /* steel */
    {108, 66, 30}, {184, 126, 50}, {240, 198, 104},                  /* gold */
};

const uint8_t ELEMENTART_aLetter[26][7] = {
    {0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11},
    {0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e},
    {0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e},
    {0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e},
    {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f},
    {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10},
    {0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0e},
    {0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11},
    {0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e},
    {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0c},
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11},
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f},
    {0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11},
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},
    {0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e},
    {0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10},
    {0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d},
    {0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11},
    {0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e},
    {0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e},
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04},
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11},
    {0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11},
    {0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04},
    {0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f},
};

${table("ELEMENTART_aList", "ELEMENTSIGN_TALENTS + 1", LIST)}
${table("ELEMENTART_aBattle", "ELEMENTSIGN_TALENTS", BATTLE)}
${table("ELEMENTART_aSmall", "ELEMENTSIGN_TALK - ELEMENTSIGN_TALENTS", SMALL)}
${table("ELEMENTART_aLarge", "ELEMENTSIGN_TALK", LARGE)}`);
