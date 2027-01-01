// Signs of the elements and of their talents, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node glyphs.js <codixel folder> <out folder>
// 24 x 24 pixels, an index for each: 1..7 a ramp that takes the colours of the element, 8 the line around, 9..12 steel, 13..15 gold
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const N = 24, SS = 5;
const RAMP = { E: [1, 2, 3, 4, 5, 6, 7], S: [9, 10, 11, 12, 7], G: [13, 14, 15, 7], K: [8] };
const clamp = (v, a = 0, b = .999) => Math.max(a, Math.min(b, v));
const inPoly = (p, x, y) => { let c = false; for (let i = 0, j = p.length - 1; i < p.length; j = i++) { const [a, b] = p[i], [d, e] = p[j]; if ((b > y) !== (e > y) && x < (d - a) * (y - b) / (e - b) + a) c = !c; } return c; };
const seg = (a, c, x, y) => { const ux = c[0] - a[0], uy = c[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy || 1))); return [Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t), t]; };
// ---- shapes: each gives a brightness 0..1, or null outside
const poly = (p, a, z = a, r = "E") => { const ys = p.map(q => q[1]), y0 = Math.min(...ys), y1 = Math.max(...ys); return { r, f: (x, y) => inPoly(p, x, y) ? a + (z - a) * (y - y0) / (y1 - y0) : null }; };
const ball = (cx, cy, R, hi = .98, lo = .12, r = "E", ry = R) => ({ r, f: (x, y) => { const u = (x - cx) / R, v = (y - cy) / ry, d = Math.hypot(u, v); if (d > 1) return null; const l = .5 - .5 * (u * .6 + v * .8) * 1.1 - d * d * .2; return lo + (hi - lo) * clamp(l + .12); } });
const ring = (cx, cy, R, w, a = .85, z = .35, r = "E", a0 = -9, a1 = 9) => ({ r, f: (x, y) => { const d = Math.hypot(x - cx, y - cy), t = Math.atan2(y - cy, x - cx); return Math.abs(d - R) < w && t >= a0 && t <= a1 ? a + (z - a) * clamp(((x - cx) * .6 + (y - cy) * .8) / R * .5 + .5) : null; } });
const line = (pts, w0, w1 = w0, a = .9, z = a, r = "E") => ({ r, f: (x, y) => { let best = null, n = pts.length - 1; for (let i = 0; i < n; i++) { const [d, t] = seg(pts[i], pts[i + 1], x, y), k = (i + t) / n, w = w0 + (w1 - w0) * k; if (d < w) { const v = a + (z - a) * k - .25 * d / w; if (best === null || v > best) best = v; } } return best; } });
const star = (cx, cy, r0, r1, n, turn = 0, a = 1, z = .35, r = "E", pw = 1.5) => ({ r, f: (x, y) => { const d = Math.hypot(x - cx, y - cy), t = Math.atan2(y - cy, x - cx) + turn, k = Math.abs(((t / (2 * Math.PI) * n) % 1 + 1) % 1 - .5) * 2, R = r0 + (r1 - r0) * Math.pow(k, pw); return d < R ? a + (z - a) * d / r1 : null; } });
const fn = (f, r = "E") => ({ r, f });
const dot = (x, y, R, v = .95, r = "E") => ({ r, f: (u, w) => Math.hypot(u - x, w - y) < R ? v : null });
const cut = (...L) => ({ r: "0", f: (x, y) => L.some(l => l.f(x, y) !== null) ? 0 : null });
const flame = (cx, base, h, w, a = .98, z = .3, bend = 1) => fn((x, y) => { const t = (base - y) / h; if (t < 0 || t > 1) return null; const m = cx + Math.sin(t * 4.6) * w * .3 * t * bend, R = w * Math.pow(1 - t, .7) * Math.min(1, .5 + t * 3.2), d = Math.abs(x - m) / Math.max(R, .01); return d < 1 ? a - (a - z) * (d * .62 + t * .38) : null; });
const drop = (cx, cy, R, hi = .98, lo = .15) => fn((x, y) => { const t = (y - (cy - R * 2.1)) / (R * 2.1); let d; if (y > cy) d = Math.hypot(x - cx, y - cy) / R; else if (t > 0) d = Math.abs(x - cx) / (R * Math.pow(t, 1.25) + .01); else return null; if (d > 1) return null; return clamp(lo + (hi - lo) * (.55 - .38 * (x - cx) / R - .22 * (y - cy) / R + .1)); });
const mirror = l => ({ r: l.r, f: (x, y) => l.f(24 - x, y) });
const turn = (l, a, cx = 12, cy = 12) => ({ r: l.r, f: (x, y) => { const u = x - cx, v = y - cy, c = Math.cos(a), s = Math.sin(a); return l.f(cx + u * c + v * s, cy - u * s + v * c); } });
const scale = (l, k, cx = 12, cy = 12, dx = 0, dy = 0) => ({ r: l.r, f: (x, y) => l.f(cx + (x - dx - cx) / k, cy + (y - dy - cy) / k) });
const all = (L, g) => L.map(g);

const sword = (len = 1) => [ // up, then turned
  poly([[10.6, 4], [12, 1.2], [12, 16], [10.6, 16]], .95, .7, "S"), poly([[12, 1.2], [13.4, 4], [13.4, 16], [12, 16]], .55, .3, "S"),
  poly([[7.6, 15.4], [16.4, 15.4], [16.4, 17.6], [7.6, 17.6]], .75, .3, "G"), poly([[11, 17.6], [13, 17.6], [13, 21], [11, 21]], .5, .2), ball(12, 21.8, 1.6, .9, .2, "G")];
const shieldShape = k => [[12 - 8 * k, 12 - 8.4 * k], [12, 12 - 10 * k], [12 + 8 * k, 12 - 8.4 * k], [12 + 7.4 * k, 12 + 1.4 * k], [12 + 4.4 * k, 12 + 6.6 * k], [12, 12 + 10 * k], [12 - 4.4 * k, 12 + 6.6 * k], [12 - 7.4 * k, 12 + 1.4 * k]];
const half = (p, s) => p.filter(q => s < 0 ? q[0] <= 12 : q[0] >= 12);
const skull = (v = 1) => [ball(12, 9.6, 7.4, 1, .42, "E", 7), poly([[7.6, 13], [16.4, 13], [15.6, 20], [8.4, 20]], .85, .4), fn((x, y) => (Math.hypot(x - 9, y - 10.4) < 2.1 || Math.hypot(x - 15, y - 10.4) < 2.1) ? .02 : null, "K"), fn((x, y) => inPoly([[12, 12.8], [13.2, 15.2], [10.8, 15.2]], x, y) || (y > 17 && y < 20.2 && [10, 12, 14].some(k => Math.abs(x - k) < .36)) ? 0 : null, "K")];
const heart = (cx, cy, k) => fn((x, y) => { const u = (x - cx) / (8.4 * k), v = -(y - cy) / (8.2 * k), h = Math.pow(u * u + v * v - .72, 3) - u * u * v * v * v * 1.1; return h < 0 ? clamp(.62 - u * .42 + v * .36) : null; });
const leafS = (cx, cy, L, W, a) => [turn(fn((x, y) => { const t = (y - (cy - L)) / (2 * L); if (t < 0 || t > 1) return null; const w = W * Math.pow(Math.sin(Math.PI * Math.pow(t, .8)), .85), d = (x - cx) / (w || .01); if (Math.abs(d) > 1) return null; if (Math.abs(x - cx) < .45) return .18; return (d < 0 ? .86 : .52) - .22 * t + (Math.abs(((y + Math.abs(x - cx) * .9) % 3) - 1.5) < .32 ? -.16 : 0); }), a, cx, cy)];

const G = {
  // ---- the elements
  "E-FIRE": [flame(12, 22.4, 21, 8.4, .8, .22), flame(6.4, 20, 11, 3.2, .7, .3, -1), flame(18, 20.4, 12, 3.2, .62, .2), flame(12.3, 22.4, 12.6, 5, 1, .72)],
  "E-FROST": [0, 1, 2].flatMap(i => { const a = i * Math.PI / 3; return [turn(line([[12, 1.4], [12, 22.6]], .95, .95, .96), a), ...[-1, 1].flatMap(s => [turn(line([[12, 5.6], [12 + 2.9 * s, 2.9]], .7, .6, .8), a), turn(line([[12, 18.4], [12 + 2.9 * s, 21.1]], .7, .6, .62), a)])]; }).concat([ball(12, 12, 2.9, 1, .5)]),
  "E-WIND": [line([[2, 9], [12, 9.2], [16.4, 8.4], [18, 5.8], [16.6, 3.4], [14, 3.4], [13, 5.2]], 1.5, .8, .96, .7), line([[1.6, 13], [17, 13], [21, 14], [22.2, 16.6], [20.6, 19], [18, 18.8], [17.4, 17]], 1.5, .8, .9, .55), line([[4, 17], [10, 17], [12.6, 18.2], [13, 20.4], [11.2, 21.8], [9.4, 21]], 1.3, .7, .8, .4)],
  "E-DIVINE": [star(12, 12, 5, 11.6, 8, 0, .75, .5, "G", 2.4), poly([[10.4, 3.4], [13.6, 3.4], [13.6, 20.6], [10.4, 20.6]], 1, .7), poly([[5.4, 7.4], [18.6, 7.4], [18.6, 10.6], [5.4, 10.6]], .98, .78), ball(12, 9, 1.5, .5, .2, "G")],
  "E-DARK": [ring(12, 12, 9.4, 1.7, .62, .2), star(12, 12, 6, 11, 12, .1, .3, .05, "E", 2), ball(12, 12, 6.6, .28, .02), fn((x, y) => { const u = (x - 12) / 5.6, v = (y - 12) / 3.3; return Math.abs(v) < 1 - u * u ? .98 - Math.abs(u) * .4 : null; }), fn((x, y) => Math.abs(x - 12) / 1.2 + Math.abs(y - 12) / 3.3 < 1 ? 0 : null, "K")],
  "E-POISON": [drop(12, 14.6, 6.9, .9, .2), fn((x, y) => (Math.hypot(x - 9.6, y - 14.2) < 1.6 || Math.hypot(x - 14.4, y - 14.2) < 1.6) ? 0 : null, "K"), fn((x, y) => y > 17.4 && y < 19 && Math.abs(x - 12) < 2.7 && Math.floor(x * 1.1) % 2 ? 0 : null, "K"), ball(19.6, 5.2, 2.1, .95, .4), ball(4.6, 7.2, 1.7, .9, .35), ball(17.2, 1.9, 1.1, .9, .6)],
  "E-CALM": [...[-1.25, 1.25].flatMap(a => [turn(fn((x, y) => { const u = (x - 12) / 2.9, v = (y - 9.4) / 7; return u * u + v * v < 1 ? .56 - u * .2 - v * .2 : null; }), a, 12, 18)]), ...[-.66, .66].map(a => turn(fn((x, y) => { const u = (x - 12) / 3.2, v = (y - 9) / 7.8; return u * u + v * v < 1 ? .74 - u * .2 - v * .22 : null; }), a, 12, 18)), fn((x, y) => { const u = (x - 12) / 3.3, v = (y - 10) / 8.4; return u * u + v * v < 1 ? .94 - Math.abs(u) * .22 - v * .1 : null; }), line([[4, 21.6], [20, 21.6]], .9, .9, .6)],
  "E-BLOOD": [drop(12, 15, 7.2, .92, .1), ball(9.4, 14, 1.9, 1, .9), drop(20.4, 7, 2.1, .8, .2), drop(4, 8.4, 1.7, .7, .2)],
  "E-STORM": [poly([[14.6, .8], [4.8, 13.2], [10.6, 13.2], [7.6, 23.2], [19.4, 9.6], [13.2, 9.6], [17.6, .8]], 1, .5), poly([[14.6, .8], [4.8, 13.2], [7.6, 13.2], [16.2, .8]], .98, .9), line([[2, 5], [5, 6.4], [4, 8.6]], .6, .5, .7), line([[22, 15], [19.6, 17], [21, 19.6]], .6, .5, .6)],
  "E-MOON": [fn((x, y) => { if (Math.hypot(x - 11, y - 12) > 10 || Math.hypot(x - 15.2, y - 9.6) < 7.9) return null; return clamp(.98 - Math.hypot(x - 5, y - 9) * .055); }), star(17.4, 9, .8, 3.9, 4, 0, 1, .6, "E", 2.6), star(20.6, 16.4, .5, 2, 4, 0, .9, .6, "E", 2)],
  "E-SOUL": [fn((x, y) => { const cx = 12 + Math.sin(y * .5) * .9 * clamp((y - 12) / 8, 0, 1); const w = y < 9 ? Math.sqrt(Math.max(0, 1 - Math.pow((9 - y) / 7.6, 2))) * 7 : 7 - (y - 9) * .24; if (y < 1.4 || y > 22.4 || Math.abs(x - cx) > w || (y > 18.4 && Math.sin((x - 12) * 1.35) * 2.2 + 20 < y)) return null; return clamp(.92 - (x - cx + 4) * .035 - Math.max(0, y - 9) * .035); }), fn((x, y) => (Math.hypot((x - 9.3), (y - 8.8) * .8) < 1.6 || Math.hypot((x - 14.7), (y - 8.8) * .8) < 1.6) || Math.hypot(x - 12, (y - 13.4) * .7) < 1.3 ? 0 : null, "K")],
  "E-NATURE": [line([[12, 23], [12, 13]], 1, .8, .45, .3, "G"), ...leafS(12, 8.4, 7.8, 4.6, 0), ...leafS(5.8, 14, 5.6, 3.2, -.95), ...leafS(18.2, 14, 5.6, 3.2, .95)],
  "E-HELL": [flame(12, 15, 14.6, 8, .7, .2), ...skull().map(l => scale(l, .8, 12, 12, 0, 2.6)), ...[l => l, mirror].map(m => m(line([[7.4, 9.6], [3.6, 8.2], [2.2, 4.4], [3.4, 1.4]], 1.9, .4, .9, .6, "G")))],
  // ---- the talents
  "CHANCE": [star(12, 12, 2.6, 11.4, 4, 0, 1, .5, "E", 2.4), star(12, 12, 2.2, 7.2, 4, Math.PI / 4, .9, .35, "E", 2)],
  "POWER": [star(13, 9, 5, 11, 9, .2, .5, .15, "E", 1.6), ...sword().map(l => turn(l, .7))],
  "REACH": [ring(12, 12, 10, 1, .6, .35), ring(12, 12, 6.4, 1, .8, .5), ball(12, 12, 3.1, 1, .6), ...[0, 1, 2, 3].map(i => turn(poly([[12, .2], [14.6, 4], [9.4, 4]], 1, .8), i * Math.PI / 2))],
  "SPLASH": [star(12, 14, 3.6, 9.6, 7, .4, .8, .3, "E", 1.1), ball(12, 14, 3.6, 1, .6), dot(4, 5, 1.7, .9), dot(19.6, 4.6, 2.1, .8), dot(12, 2.6, 1.3, .95), dot(21.6, 11, 1.1, .8), dot(2, 12, 1.1, .8)],
  "JUMP": [line([[2.6, 20], [8, 9], [11.4, 15.4], [16.6, 5]], 1.5, 1.3, .8, .98), poly([[20.6, 1.4], [20, 9], [13.6, 5.4]], 1, .8), ball(3.4, 19.4, 2.6, .9, .4)],
  "DOT": [flame(12, 22.6, 21, 7.4, .82, .2), flame(12.2, 22.6, 12, 4.4, 1, .78)],
  "TIME": [poly([[5, 1.6], [19, 1.6], [19, 4.2], [5, 4.2]], .85, .4, "G"), poly([[5, 19.8], [19, 19.8], [19, 22.4], [5, 22.4]], .7, .25, "G"), fn((x, y) => { const d = Math.abs(y - 12), w = y > 4.2 && y < 19.8 ? .9 + Math.pow(d / 7.8, 1.1) * 5 : 0; if (Math.abs(x - 12) > w) return null; const sand = y < 12 ? y > 8 : y > 15 + Math.abs(x - 12) * .6; return sand ? .98 - (x - 9) * .03 : (Math.abs(x - 12) > w - 1 ? .55 : .2); })],
  "EXPOSE": [fn((x, y) => { const u = (x - 12) / 11, v = (y - 12) / 7; return Math.abs(v) < 1 - u * u ? .96 - Math.abs(v) * .25 : null; }, "S"), ball(12, 12, 4.6, .95, .25), dot(12, 12, 2.1, 0, "K"), dot(10.6, 10.4, 1, .99), line([[3, 5.6], [5.4, 7.6]], .8, .6, .8), line([[12, 2], [12, 4.4]], .8, .6, .8), line([[21, 5.6], [18.6, 7.6]], .8, .6, .8)],
  "WEAKEN": [...sword().slice(2).map(l => turn(l, .7, 12, 12)), turn(poly([[10.6, 9], [12, 10.2], [12, 16], [10.6, 16]], .95, .7, "S"), .7), turn(poly([[12, 10.2], [13.4, 8.4], [13.4, 16], [12, 16]], .55, .3, "S"), .7), turn(poly([[10.8, 2.6], [12, 0], [13.6, 2.6], [13.6, 6.2], [12, 7.8], [10.8, 6.4]], .9, .5, "S"), 1.15, 12, 12), star(14.6, 8.4, .8, 3.2, 5, .3, 1, .6)],
  "STUN": [turn(line([[12, 10], [12, 23]], 1.3, 1.3, .6, .3, "G"), .55), turn(poly([[4.6, 3], [19.4, 3], [20.4, 5], [20.4, 9.4], [19.4, 11], [4.6, 11], [3.6, 9.4], [3.6, 5]], .95, .25, "S"), .55), turn(poly([[9.8, 3], [14.2, 3], [14.2, 11], [9.8, 11]], .9, .5), .55), star(4.6, 18.6, 1, 3.8, 5, .3, 1, .6)],
  "LEECH": [...[l => l, mirror].map(m => m(poly([[3, 3.4], [9.4, 3.4], [8.4, 9], [6.6, 14.8], [4.4, 9]], .99, .6, "S"))), poly([[1.4, 1.4], [22.6, 1.4], [21, 5], [12, 6.4], [3, 5]], .5, .25), drop(12, 18.2, 4.1, .98, .25), dot(6.6, 17.4, 1, .8), dot(17.4, 17.4, 1, .8)],
  "LIFEKILL": [heart(12, 12.6, 1.2), poly([[10.6, 7.4], [13.4, 7.4], [13.4, 17], [10.6, 17]], .9, .7, "G"), poly([[7.2, 10.8], [16.8, 10.8], [16.8, 13.6], [7.2, 13.6]], .9, .7, "G")],
  "MANA": [drop(12, 14.6, 7.2, .98, .22), fn((x, y) => { const d = Math.hypot(x - 12, y - 14.6); return d > 4 && d < 5.3 && x < 11 && y > 13 ? .98 : null; })],
  "MANAKILL": [poly([[9.4, 1.6], [14.6, 1.6], [14.6, 4.2], [9.4, 4.2]], .7, .3, "G"), poly([[10, 4.2], [14, 4.2], [14, 9], [10, 9]], .85, .55, "S"), ball(12, 15, 7.6, .9, .45, "S"), fn((x, y) => Math.hypot(x - 12, y - 15) < 6.1 && y > 12.6 + Math.sin(x * .9) * .6 ? clamp(.95 - (y - 12) * .07) : null), dot(9.6, 16.6, 1, .99), dot(14, 18.4, .8, .99)],
  "CHAIN": [turn(fn((x, y) => { const u = Math.abs(x - 12), v = Math.abs(y - 7); const d = Math.hypot(u, Math.max(0, v - 2.6)); return d < 4 && d > 1.9 ? .85 - (x - 9) * .05 : null; }, "S"), .8), turn(fn((x, y) => { const u = Math.abs(x - 12), v = Math.abs(y - 17); const d = Math.hypot(u, Math.max(0, v - 2.6)); return d < 4 && d > 1.9 ? .8 - (x - 9) * .05 : null; }, "S"), .8), star(12, 12, 2, 6.4, 8, 0, 1, .5)],
  "CRIT": [0, 1, 2].map(i => fn((x, y) => { const t = (y - 2 - i * .8) / 19, cx = 18.6 - i * 5.6 - t * 9 + Math.sin(t * Math.PI) * 2 + 2.6, w = 1.9 * Math.pow(Math.sin(Math.PI * clamp(t)), .7); return t > 0 && t < 1 && Math.abs(x - cx) < w ? 1 - .5 * t - Math.max(0, x - cx) * .2 : null; })),
  "TWICE": [...[-.72, .72].flatMap(a => sword().map(l => turn(l, a))), star(12, 10.4, .8, 3, 4, 0, 1, .7)],
  "NOVA": [star(12, 12, 6.4, 11.8, 12, 0, .8, .2, "E", 1.2), star(12, 12, 4, 7.6, 12, .26, 1, .7, "E", 1.2), ball(12, 12, 3.2, 1, .9)],
  "GUARD": [poly(shieldShape(1.06), .95, .5, "S"), poly(half(shieldShape(.82), -1), .8, .5), poly(half(shieldShape(.82), 1), .5, .18), poly([[10.9, 5], [13.1, 5], [13.1, 19], [10.9, 19]], .9, .5, "G"), poly([[6, 9.4], [18, 9.4], [18, 11.6], [6, 11.6]], .9, .5, "G")],
  "SHIELD": [ring(12, 12, 10.2, 1.3, 1, .45), fn((x, y) => Math.hypot(x - 12, y - 12) < 9 ? .2 : null), ...[poly(shieldShape(.62), .95, .6, "S"), poly(half(shieldShape(.44), -1), .95, .7), poly(half(shieldShape(.44), 1), .6, .35)], ring(12, 12, 10.2, 1.3, 1, .45)],
  "THORNS": [star(12, 12, 5.6, 11.8, 8, 0, .95, .5, "S", 2), ball(12, 12, 6.4, .9, .12), ...[[12, 12], [8.6, 9.4], [15.4, 9.4], [12, 16]].map(([x, y]) => dot(x, y, 1, .99))],
  "SURVIVE": [...[l => l, mirror].flatMap(m => [m(poly([[11, 9], [7, 3.4], [1, 2], [2, 6], [1.2, 8], [3, 10.4], [3, 12.6], [5.6, 14], [6.4, 16], [11, 16]], .98, .45, "S")), m(line([[2.4, 7], [8, 10]], .4, .4, .3, .3, "S")), m(line([[3.6, 11.4], [9, 12.6]], .4, .4, .3, .3, "S"))]), ring(12, 5.4, 2.8, 1, 1, .6), poly([[10.8, 8], [13.2, 8], [13.2, 22.4], [10.8, 22.4]], 1, .6), poly([[7.4, 11], [16.6, 11], [16.6, 13.4], [7.4, 13.4]], .95, .7)],
  "PARTY": [poly([[3.4, 2.6], [20.6, 2.6], [19, 9.6], [14.6, 13], [9.4, 13], [5, 9.6]], .95, .35, "G"), fn((x, y) => Math.pow((x - 12) / 7.4, 2) + Math.pow((y - 3.8) / 2, 2) < 1 ? .95 - (x - 6) * .03 : null), poly([[10.8, 13], [13.2, 13], [13.2, 19], [10.8, 19]], .7, .4, "G"), poly([[7, 19], [17, 19], [18.4, 22], [5.6, 22]], .8, .3, "G"), dot(12, 7.9, 1.7, .9)],
  "REGEN": [star(12, 12, 8, 11.6, 16, 0, .32, .12), poly([[8.8, 3], [15.2, 3], [15.2, 21], [8.8, 21]], .95, .5), poly([[3, 8.8], [21, 8.8], [21, 15.2], [3, 15.2]], .88, .6), poly([[10.2, 4.6], [12, 4.6], [12, 12], [4.8, 12], [4.8, 10.4], [10.2, 10.4]], 1)],
  "RAGE": [poly([[4, 6.4], [12, 3.4], [20, 6.4], [19.4, 15], [16, 21.4], [8, 21.4], [4.6, 15]], .8, .25), ...[l => l, mirror].flatMap(m => [m(line([[5.6, 7], [2.4, 4], [3, .6]], 1.9, .4, .9, .6, "G")), m(poly([[5.8, 9.4], [11, 12.2], [7, 13]], 1, .95)), m(line([[5.2, 8], [11.4, 11]], .7, .7, .05, .05))]), poly([[7.4, 15.6], [16.6, 15.6], [15, 19.4], [9, 19.4]], 0, 0, "K"), ...[8.6, 11, 13.2, 15.4].map(x => poly([[x - 1, 15.6], [x + 1, 15.6], [x, 17.8]], 1, .9, "S"))],
  "EXECUTE": [turn(line([[12, 2], [12, 23]], 1.1, 1.1, .7, .3, "G"), .5), turn(poly([[12.6, 3], [17, 1], [21, 4], [22, 8.6], [20.4, 13], [16.6, 14.4], [12.6, 11.4]], .95, .3, "S"), .5), turn(poly([[20, 3], [21, 4], [22, 8.6], [20.4, 13], [18.6, 13.8], [20, 8.6]], 1, .9), .5), turn(poly([[11.4, 4.6], [6, 7.4], [11.4, 10]], .8, .4, "S"), .5)],
  "OPENER": [turn(line([[12, 5], [12, 22]], .9, .9, .8, .4, "G"), .785), turn(poly([[12, .2], [16, 7.4], [12, 5.8]], .7, .3), .785), turn(poly([[12, .2], [12, 5.8], [8, 7.4]], 1, .8), .785), ...[0, 2.6, 5.2].map(k => turn(line([[9, 21.6 - k + 1], [12, 18.6 - k + 1], [15, 21.6 - k + 1]], .8, .8, .9, .6, "S"), .785)), line([[3, 6], [8, 6]], .6, .4, .5), line([[2, 10], [6, 10]], .6, .4, .5)],
  "BOSS": [poly([[2.4, 6], [7.4, 11], [12, 3], [16.6, 11], [21.6, 6], [19.6, 18], [4.4, 18]], .98, .35, "G"), poly([[4.4, 18.2], [19.6, 18.2], [19.6, 21.4], [4.4, 21.4]], .7, .2, "G"), ball(12, 14.2, 2.4, 1, .3), dot(7.2, 14.8, 1.3, .8), dot(16.8, 14.8, 1.3, .6), dot(12, 2.8, 1.5, .95), dot(2.6, 5.8, 1.4, .9), dot(21.4, 5.8, 1.4, .8)],
  "MIGHT": [star(12, 12, 7, 11.8, 10, 0, .38, .12, "E", 1.4), ...[[0, .98, .7], [6.4, .8, .45]].map(([d, a, z]) => poly([[12, 2.6 + d], [20.6, 11 + d], [20.6, 15.4 + d], [12, 7.6 + d], [3.4, 15.4 + d], [3.4, 11 + d]], a, z, d ? "E" : "S"))],
  "SPREAD": [...skull().map(l => scale(l, .68, 12, 12, 0, 1.4)), ...[[3.6, 4.4], [20.4, 4.4], [3.2, 19.6], [20.8, 19.6]].map(([x, y]) => ball(x, y, 2.4, .95, .3)), ...[[[5.4, 6], [7.4, 8]], [[18.6, 6], [16.6, 8]], [[5, 18.4], [7.2, 16.8]], [[19, 18.4], [16.8, 16.8]]].map(l => line(l, .55, .55, .6))],
};

function draw(L) {
  const px = new Uint8Array(N * N);
  for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) {
    const votes = {}; let n = 0;
    for (let q = 0; q < SS; q++) for (let p = 0; p < SS; p++) {
      const x = i + (p + .5) / SS, y = j + (q + .5) / SS; let hit = null;
      for (let k = L.length - 1; k >= 0; k--) { const v = L[k].f(x, y); if (v !== null) { hit = [L[k].r, v]; break; } }
      if (hit && hit[0] !== "0") { n++; const o = votes[hit[0]] = votes[hit[0]] || [0, 0]; o[0]++; o[1] += hit[1]; }
    }
    if (n < SS * SS * .46) continue;
    const [r, [c, s]] = Object.entries(votes).sort((a, b) => b[1][0] - a[1][0])[0], ramp = RAMP[r];
    px[j * N + i] = ramp[Math.floor(clamp(s / c) * ramp.length)];
  }
  const o = px.slice();
  for (let j = 0; j < N; j++) for (let i = 0; i < N; i++) if (!px[j * N + i] && [[1, 0], [-1, 0], [0, 1], [0, -1]].some(([u, v]) => { const a = i + u, b = j + v; return a >= 0 && b >= 0 && a < N && b < N && px[b * N + a] && px[b * N + a] !== 8; })) o[j * N + i] = 8;
  return o;
}
// the bubble of "Talk", behind all others
const bubble = (x, y) => { const u = Math.max(Math.abs(x - 12) - 6, 0), v = Math.max(Math.abs(y - 10) - 2.5, 0); return Math.hypot(u, v) < 4.5; };
G.TALK = [fn((x, y) => bubble(x, y) || inPoly([[6, 13], [12, 13], [6, 21]], x, y) ? .98 - .5 * clamp((y - 5) / 13) : null, "S"), dot(7.5, 10, 1.3, .2, "G"), dot(12, 10, 1.3, .2, "G"), dot(16.5, 10, 1.3, .2, "G")];
module.exports = { G, draw, N };
const names = Object.keys(G), drawn = names.map(n => draw(G[n]));
if (OUT) {
  const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
  const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [m[1], [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number))]);
  const STEEL = [[52, 50, 62], [100, 100, 116], [156, 160, 174], [210, 216, 224]], GOLD = [[108, 66, 30], [184, 126, 50], [240, 198, 104]];
  const show = (px, ramp, k = 1) => { const b = new P.Buf(28, 28); for (let y = 0; y < 28; y++) for (let x = 0; x < 28; x++) { const e = Math.min(x, y, 27 - x, 27 - y); if (e === 0) { b.pset(x, y, [14, 10, 12]); continue; } if (e === 1) { b.pset(x, y, x + y < 28 ? [196, 158, 96] : [112, 80, 46]); continue; }
    const g = px[(y - 2) * N + x - 2]; if (g) { b.pset(x, y, g === 8 ? [12, 8, 12] : g < 8 ? ramp[g - 1] : g < 13 ? STEEL[g - 9] : GOLD[g - 13]); continue; }
    const d = Math.hypot(x - 14, y - 14) / 17, ray = .5 + .5 * Math.cos(Math.atan2(y - 14, x - 14) * 10), v = .62 * (1 - d) + .16 * ray * (1 - d); b.pset(x, y, ramp[1].map((c, i) => Math.round(8 + c * v * .85))); } return b; };
  const items = names.map((n, i) => ({ buf: show(drawn[i], ramps[i < 13 ? i : (i - 13) % 13][1]), label: n.slice(0, 9), scale: 4 }));
  fs.mkdirSync(OUT, { recursive: true });
  P.save(P.sheet(items, { cols: 9 }), OUT + "/glyphs.png");
  fs.writeFileSync(OUT + "/glyphs.json", JSON.stringify({ names, px: drawn.map(d => [...d]) }));
}

// ---- for the game: the signs, and the letters that run along the rim of a tree
const LETTERS = { A: "01110 10001 10001 11111 10001 10001 10001", B: "11110 10001 10001 11110 10001 10001 11110", C: "01110 10001 10000 10000 10000 10001 01110", D: "11110 10001 10001 10001 10001 10001 11110", E: "11111 10000 10000 11110 10000 10000 11111", F: "11111 10000 10000 11110 10000 10000 10000", G: "01110 10001 10000 10111 10001 10001 01110", H: "10001 10001 10001 11111 10001 10001 10001", I: "01110 00100 00100 00100 00100 00100 01110", J: "00111 00010 00010 00010 00010 10010 01100", K: "10001 10010 10100 11000 10100 10010 10001", L: "10000 10000 10000 10000 10000 10000 11111", M: "10001 11011 10101 10101 10001 10001 10001", N: "10001 11001 10101 10011 10001 10001 10001", O: "01110 10001 10001 10001 10001 10001 01110", P: "11110 10001 10001 11110 10000 10000 10000", Q: "01110 10001 10001 10001 10101 10010 01101", R: "11110 10001 10001 11110 10100 10010 10001", S: "01111 10000 10000 01110 00001 00001 11110", T: "11111 00100 00100 00100 00100 00100 00100", U: "10001 10001 10001 10001 10001 10001 01110", V: "10001 10001 10001 10001 10001 01010 00100", W: "10001 10001 10001 10101 10101 11011 10001", X: "10001 10001 01010 00100 01010 10001 10001", Y: "10001 10001 01010 00100 00100 00100 00100", Z: "11111 00001 00010 00100 01000 10000 11111" };
if (OUT) {
  fs.writeFileSync(OUT + "/elementart.c", `/* elementart.c - see elementart.h. Written by tools/elements/glyphs.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/elementart.h"

const uint8_t ELEMENTART_aMetal[7][3] = {
    {52, 50, 62}, {100, 100, 116}, {156, 160, 174}, {210, 216, 224}, /* steel */
    {108, 66, 30}, {184, 126, 50}, {240, 198, 104},                  /* gold */
};

const uint8_t ELEMENTART_aLetter[26][7] = {
${Object.values(LETTERS).map(l => "    {" + l.split(" ").map(r => "0x" + parseInt(r, 2).toString(16).padStart(2, "0")).join(", ") + "},").join("\n")}
};

const uint8_t ELEMENTART_aSign[ELEMENTSIGN_COUNT][ELEMENTART_SIZE][ELEMENTART_SIZE] = {
${names.map((n, k) => `    { /* ${n} */\n` + Array.from({ length: N }, (_, y) => "        {" + [...drawn[k].slice(y * N, y * N + N)].join(", ") + "},").join("\n") + "\n    },").join("\n")}
};
`);
  console.log(names.slice(13).map(n => "ELEMENTSIGN_" + n).join(", "));
}
