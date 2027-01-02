// Crafting materials of the elements, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node materials.js <codixel folder> <out folder>
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const N = 32;
const FIRE = [[42, 10, 22], [96, 20, 30], [160, 34, 30], [216, 74, 30], [246, 136, 44], [254, 202, 92], [255, 244, 196]];
const ROCK = [[22, 16, 24], [46, 36, 46], [74, 60, 66], [108, 90, 90], [150, 130, 120]];
const STONE = [[34, 32, 44], [70, 68, 82], [108, 106, 118], [146, 144, 150], [186, 184, 182], [222, 220, 210]];
const inPoly = (p, x, y) => { let c = false; for (let i = 0, j = p.length - 1; i < p.length; j = i++) { const [a, b] = p[i], [d, e] = p[j]; if ((b > y) !== (e > y) && x < (d - a) * (y - b) / (e - b) + a) c = !c; } return c; };
const paint = (f, n = N) => { const b = new P.Buf(n, n); for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) { const c = f(x + .5, y + .5, x, y); if (c) b.pset(x, y, c); } return b; };
const step = (r, v, x, y) => r[P.band(Math.max(0, Math.min(.999, v)), r.length, x, y, .22)];
const outline = (b, col) => { const o = paint((a, c, x, y) => null); for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) { const g = b.get(x, y); if (g && g[3] !== 0) { o.pset(x, y, g); continue; } for (const [u, v] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const h = b.get(x + u, y + v); if (h && h[3] !== 0) { o.pset(x, y, col); break; } } } return o; };
const sparks = (b, L) => { for (const [x, y, k] of L) b.pset(x, y, FIRE[k]); return b; };

// ---- The four materials follow the icons of the original (Mithril, Jewel of Catharsis, Absolute Rune, Fruit of Cause):
// about 21 pixels, 9 to 15 colours measured there, no black line around, the dark colour of the thing itself at its edge,
// light from the top left, a flat shadow below, and small crosses that sparkle
const H = h => [parseInt(h.slice(0, 2), 16), parseInt(h.slice(2, 4), 16), parseInt(h.slice(4), 16)];
const SHADE = H("181c18"), SHADE2 = H("281e15");
const LAVA = ["5a0a0c", "830014", "b81e10", "e2501a", "ff8616", "ffb41b", "ffe36a", "fff5c3"].map(H);
const STONEY = ["19130d", "281e15", "383838", "56504c", "777069", "949088", "b6b1a8", "d8d4ca"].map(H);
const TABLET = ["272720", "4b4640", "6b5f50", "857560", "a08c72", "b9a58a", "d1bb9c", "e8dac0", "fbf4e4"].map(H);
const RUBY = ["670016", "830014", "a50014", "da202a", "ff643f", "ffba7e", "ffffff"].map(H);
const SS = 6;
// f gives [ramp, brightness] or null for a point; a pixel is there when half of it is covered, and takes the mean brightness
// to: the model on the ground, 16 pixels wide, is the same thing drawn again at its own size, not the icon made smaller
const BIG = { n: N, s: 1, x: 0, y: 0 };
const render = (f, grain = 0, seed = 1, to = BIG) => paint((_, __, i, j) => {
  let n = 0, v = 0; const votes = new Map();
  for (let q = 0; q < SS; q++) for (let p = 0; p < SS; p++) { const c = f((i + (p + .5) / SS) * to.s + to.x, (j + (q + .5) / SS) * to.s + to.y); if (c) { n++; votes.set(c[0], [(votes.get(c[0]) || [0, 0])[0] + 1, (votes.get(c[0]) || [0, 0])[1] + c[1]]); } }
  if (n < SS * SS * .5) return null;
  const [r, [k, sum]] = [...votes].sort((a, c) => c[1][0] - a[1][0])[0];
  v = sum / k + (P.noise(i * .9 + seed * 17, j * .9 + seed * 5) - .5) * grain;
  return r[Math.max(0, Math.min(r.length - 1, Math.floor(v * r.length)))];
}, to.n);
const under = (b, x0, x1, y, col = SHADE) => { const n = b.w, o = new P.Buf(n, n); const put = (x, yy) => o.pset(x, yy, col); for (let x = x0; x <= x1; x++) { put(x, y); put(x, y + 1); if (n === N && x > x0 + 1 && x < x1 - 1) { put(x, y + 2); put(x, y - 1); } } for (let yy = 0; yy < n; yy++) for (let x = 0; x < n; x++) { const g = b.get(x, yy); if (g >>> 24) o.pset(x, yy, [g & 255, g >>> 8 & 255, g >>> 16 & 255]); } return o; };
const cross = (b, x, y, mid, arm) => { b.pset(x, y, mid); for (const [u, v] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) b.pset(x + u, y + v, arm); };
const facets = F => (x, y) => { for (let k = F.length - 1; k >= 0; k--) { const [p, a, z, r] = F[k]; if (inPoly(p, x, y)) { const ys = p.map(q => q[1]), t = (y - Math.min(...ys)) / (Math.max(...ys) - Math.min(...ys)); return [r || LAVA, a + (z - a) * t]; } } return null; };

// ---- Ember Shard: a bundle of burning crystal
const dots = (b, r, L) => { for (const [x, y, k] of L) b.pset(x, y, k < 0 ? [255, 255, 255] : r[k]); return b; };
const shardF = facets([
    // the two small ones behind: left, right
    [[[6.5, 14], [9.5, 13], [13, 24], [10, 24.5]], .68, .3], [[[6.5, 14], [6, 17], [9, 24], [10.5, 24.5], [9, 18]], .42, .12],
    [[[24.5, 12], [26, 15], [20.5, 25], [17.5, 24]], .34, .1], [[[24.5, 12], [22, 13.5], [16.5, 23], [18.5, 24.5]], .74, .34],
    // the large one: left face, front face, right face, cap
    [[[11.5, 9], [14, 11.5], [15.5, 25.5], [13, 24.5]], .6, .3],
    [[[14, 11.5], [18.5, 10], [18.8, 24], [15.5, 25.6]], .84, .42],
    [[[18.5, 10], [20.5, 8.5], [20.4, 22], [18.8, 24]], .36, .08],
    [[[15.8, 4], [11.5, 9], [14, 11.5]], .8, .7], [[[15.8, 4], [14, 11.5], [18.5, 10]], .99, .9], [[[15.8, 4], [18.5, 10], [20.5, 8.5]], .58, .44]]);
function shard() {
  let b = render(shardF, .1);
  for (const [x, y, k] of [[15, 12, 7], [15, 13, 7], [16, 12, 7], [15, 14, 6], [16, 16, 6], [16, 17, 6], [17, 20, 4], [16, 21, 5], [14, 9, 7], [15, 7, 7], [22, 15, 6], [21, 17, 6], [8, 15, 6], [9, 17, 5], [12, 20, 2], [12, 21, 2], [13, 21, 3]]) b.pset(x, y, LAVA[k]);
  b = under(b, 9, 21, 25);
  cross(b, 23, 7, LAVA[6], LAVA[3]); cross(b, 7, 9, LAVA[5], LAVA[2]); b.pset(27, 19, LAVA[4]); b.pset(4, 20, LAVA[3]);
  return b;
}
// ---- Molten Core: a lump of black stone with the melt showing where it broke open
const coreF = (() => {
  const cx = 15.5, cy = 15.5, R = 10.6, rim = (x, y) => { const a = Math.atan2(y - cy, x - cx); return 1 + .05 * Math.sin(a * 5 + 1) + .035 * Math.sin(a * 9 + 2); };
  const mouth = [[9.5, 8.6], [13, 7.2], [16.5, 9.2], [18, 12.5], [16.2, 15.8], [12.6, 17.2], [9.4, 15], [8.2, 11.6]];
  const cracks = [[[16, 15], [18.5, 18], [18, 21], [20, 24]], [[17.5, 12], [21, 11.6], [23.4, 13.6]], [[11, 16], [10, 19.5], [12, 22.4]], [[18.5, 18], [22, 18.6]]];
  const line = (L, x, y) => { let m = 99; for (let i = 0; i + 1 < L.length; i++) { const [a, c] = [L[i], L[i + 1]], ux = c[0] - a[0], uy = c[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy))); m = Math.min(m, Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t)); } return m; };
  return (x, y) => {
    const dx = (x - cx) / R, dy = (y - cy) / R, d = Math.hypot(dx, dy) / rim(x, y);
    if (d > 1) return null;
    if (inPoly(mouth, x, y)) { const e = Math.min(1, line([...mouth, mouth[0]], x, y) / 3.2); return [LAVA, .34 + .62 * e - .012 * (x - 12)]; }
    const k = Math.min(...cracks.map(L => line(L, x, y)));
    if (k < .55) return [LAVA, .66 - .03 * Math.hypot(x - 13, y - 12)];
    const z = Math.sqrt(1 - Math.min(1, d * d)), m = line([...mouth, mouth[0]], x, y);
    const lump = P.noise(x * .42 + 9, y * .42 + 4);
    let l = .16 + .34 * z + .34 * (-dx * .5 - dy * .86) + (lump - .5) * .62;
    if (m < 1.1) l = y > 12 ? .5 : .2;
    return [STONEY, Math.max(.02, Math.min(.96, l))];
  };
})();
function core() {
  let b = render(coreF, .16, 3);
  // the glow on the underside, where Mithril has its blue one
  for (const [x, y, k] of [[9, 23, 1], [10, 24, 1], [11, 24, 2], [12, 25, 2], [13, 25, 2], [14, 25, 3], [15, 25, 3], [16, 25, 2], [17, 25, 2], [20, 24, 1], [22, 23, 1], [23, 21, 1], [24, 20, 1]]) if (b.get(x, y) >>> 24) b.pset(x, y, LAVA[k]);
  for (const [x, y] of [[11, 10], [12, 10], [11, 11]]) b.pset(x, y, [255, 255, 255]);
  b = under(b, 8, 22, 25, SHADE2);
  cross(b, 24, 6, LAVA[6], LAVA[3]); b.pset(7, 5, LAVA[4]); b.pset(20, 3, LAVA[5]);
  return b;
}
// ---- Heart of Inferno: a heart of ruby inside a flame
const heartF = (() => {
  const cx = 15.5, cy = 17.5, h = (x, y, s) => { const u = (x - cx) / (8.6 * s), v = -(y - cy) / (8.2 * s); return Math.pow(u * u + v * v - .72, 3) - u * u * v * v * v * 1.1; };
  const tongues = [[15.9, 1.5, 4.4], [10, 3.6, 3.4], [21.4, 2.8, 3.4], [6, 8, 2.4], [25.4, 7.4, 2.4]];
  return (x, y) => {
    if (h(x, y, 1) < 0) {
      const dx = x - cx, dy = y - (cy - 1), a = Math.floor((Math.atan2(dy, dx) + Math.PI) / (Math.PI / 4)) & 7;
      const L = [.5, .74, .62, .4, .22, .14, .2, .34][a], table = Math.max(Math.abs(dx), Math.abs(dy) * 1.1, (Math.abs(dx) + Math.abs(dy)) * .72) < 3.5;
      return [RUBY, h(x, y, .88) >= 0 ? Math.max(.03, L - .2) : table ? (dx + dy < -1 ? .84 : .64) : L];
    }
    if (h(x, y, 1.13) < 0) return [LAVA, .97];
    if (h(x, y, 1.3) < 0) return [LAVA, .7];
    for (const [tx, ty, w] of tongues) { const t = (y - ty) / (14 - ty); if (t > 0 && t < 1) { const m = tx + Math.sin(t * 4) * .7, d = Math.abs(x - m) / (w * Math.pow(t, .8)); if (d < 1) return [LAVA, d < .5 && t > .3 ? .86 : .68]; } }
    return null;
  };
})();
function heart() {
  const b = render(heartF, .04);
  for (const [x, y] of [[11, 13], [12, 13], [11, 14]]) b.pset(x, y, [255, 255, 255]);
  return b;
}
// ---- Blank Rune: a broken tablet, its sign still missing
const runeF = (() => {
  const S = [[8, 9], [9.5, 6], [13, 4.4], [18, 4.6], [21.6, 6.6], [23, 10], [22.6, 15], [23.2, 20], [21.6, 24.4], [17.5, 25.4], [14.6, 24.4], [11, 25.6], [8, 23.6], [8.6, 18], [7.6, 13.4]];
  const D = [[15.4, 9], [19.4, 14.8], [15.4, 20.8], [11.4, 14.8]];
  const near = (p, x, y) => Math.min(...p.map((a, i) => { const q = p[(i + 1) % p.length], ux = q[0] - a[0], uy = q[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy))); return Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t); }));
  return (x, y) => {
    if (!inPoly(S, x, y)) { const t = inPoly(S, x - 1.7, y - 1.4) || inPoly(S, x - .9, y - .8); return t ? [TABLET, y > 22 ? .05 : .17] : null; } // how thick it is
    const e = near(S, x, y), g = near(D, x, y), lit = (x - 15.4) + (y - 15) * 1.1;
    if (e < 1.25) return [TABLET, lit < -2 ? .97 : lit < 5 ? .7 : .36];
    if (g < .75) return [TABLET, lit < 0 ? .06 : .2];
    if (g < 1.6 && (inPoly(D, x, y) ? lit < 0 : lit > 0)) return [TABLET, inPoly(D, x, y) ? .4 : .88];
    return [TABLET, .62 - lit * .012 + (P.noise(x * .5 + 3, y * .5) - .5) * .42 - (inPoly(D, x, y) ? .1 : 0)];
  };
})();
function rune() {
  const b = render(runeF, .2, 5);
  for (const [x, y, k] of [[20, 9, 1], [19, 10, 2], [20, 10, 2], [19, 21, 1], [20, 20, 1], [20, 21, 2], [10, 20, 1], [10, 21, 2], [11, 21, 2], [11, 8, 2], [12, 7, 3]]) b.pset(x, y, TABLET[k]);
  return under(b, 9, 23, 25);
}
// ---- the same four as they lie on the ground
const M = 16;
const shardDrop = () => under(dots(render(shardF, 0, 1, { n: M, s: 1.5, x: 3.8, y: 3.6 }), LAVA, [[8, 5, 7], [8, 6, 7], [5, 9, 2], [5, 10, 2], [5, 8, 2]]), 4, 11, 14);
const coreDrop = () => under(dots(render(coreF, .1, 3, { n: M, s: 1.5, x: 3.8, y: 4.4 }), LAVA, [[5, 4, -1]]), 3, 11, 14);
const runeDrop = () => under(render(runeF, 0, 5, { n: M, s: 1.52, x: 3.6, y: 3.9 }), 4, 12, 14);
const heartDrop = () => dots(render(heartF, 0, 1, { n: M, s: 1.5, x: 3.7, y: 3 }), LAVA, [[5, 7, -1]]);
// ---- the health gem: as large and as round as the mana gem of the original, drawn in the reds of the potions
const GEM = ["430006", "7d0010", "b4001c", "e0182c", "ff4a4a", "ff9a86", "ffffff"].map(H), GLOW = ["d8501e", "ff9a3c"].map(H);
function lifeGem() {
  const b = paint((x, y) => {
    const dx = x - 8, dy = y - 8, d = Math.hypot(dx, dy); // 8 x 8 pixels
    if (d > 4.15) return null;
    const lit = (-dx * .55 - dy * .8) / 4, low = Math.hypot(x - 10, y - 10.2); // light from the top left, and a glow that comes back from below
    if (d > 3.3 && dx > -.8 && dy > .8) return GLOW[dx * dy > 2.4 ? 1 : 0];
    const v = .62 + lit * .4 - Math.max(0, d - 2.6) * .2 - (low < 1.3 ? .16 : 0);
    return GEM[Math.max(0, Math.min(4, Math.floor(v * 6)))];
  }, M);
  for (const [x, y, k] of [[7, 5, 5], [6, 6, 5], [7, 6, 6], [8, 6, 5], [6, 7, 4], [7, 7, 5]]) b.pset(x, y, GEM[k]);
  const o = new P.Buf(M, M);
  for (const [y, x0, x1] of [[11, 5, 10], [12, 5, 10], [13, 6, 9]]) for (let x = x0; x <= x1; x++) o.pset(x, y, SHADE);
  for (let y = 0; y < M; y++) for (let x = 0; x < M; x++) { const g = b.get(x, y); if (g >>> 24) o.pset(x, y, [g & 255, (g >>> 8) & 255, (g >>> 16) & 255]); }
  return o;
}
// ---- the materials of the other elements, in the colours that their weapons burn in
const FX = [...fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8").matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].reduce((o, m) => (o[m[1]] = [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)), o), {});
const R = {}; for (const k in FX) R[k] = [FX[k][0].map(c => Math.round(c * .55)), ...FX[k]];
const STEEL = ["24242c", "42424e", "686a78", "9498a6", "c0c4ce", "eef0f4"].map(H), GOLD = ["3c2410", "6c441c", "a8742c", "dca844", "f8dc84", "fff6cc"].map(H), WOOD = ["2c1a10", "50301a", "7c4e28", "a8743c", "d0a05c"].map(H), BONE = ["3a2c28", "6e5a4c", "a69078", "d4c2a0", "f2e8cc", "fffdf0"].map(H), ICE = ["d8ecff", "eef8ff", "ffffff"].map(H);
const cl = (v, a = .01, b = .99) => Math.max(a, Math.min(b, v));
const segd = (a, c, x, y) => { const ux = c[0] - a[0], uy = c[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy || 1))); return [Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t), t]; };
const ly = (...F) => (x, y) => { for (let k = F.length - 1; k >= 0; k--) { const c = F[k](x, y); if (c) return c; } return null; };
const pol = (r, p, a, z = a) => { const ys = p.map(q => q[1]), lo = Math.min(...ys), hi = Math.max(...ys); return (x, y) => inPoly(p, x, y) ? [r, cl(a + (z - a) * (y - lo) / (hi - lo))] : null; };
const orb = (r, cx, cy, q, hi = .96, lo = .06, qy = q) => (x, y) => { const u = (x - cx) / q, v = (y - cy) / qy, d = Math.hypot(u, v); return d > 1 ? null : [r, cl(lo + (hi - lo) * (.62 - .34 * u - .46 * v - d * d * .22))]; };
const str = (r, pts, w0, w1 = w0, a = .9, z = a) => (x, y) => { let best = null; const n = pts.length - 1; for (let i = 0; i < n; i++) { const [d, t] = segd(pts[i], pts[i + 1], x, y), k = (i + t) / n; if (d < w0 + (w1 - w0) * k) { const v = a + (z - a) * k - .3 * d / (w0 + .01); if (best === null || v > best) best = v; } } return best === null ? null : [r, cl(best)]; };
const rot = (f, a, cx = 15.5, cy = 15.5) => (x, y) => { const u = x - cx, v = y - cy, c = Math.cos(a), s = Math.sin(a); return f(cx + u * c + v * s, cy - u * s + v * c); };
const rings = (r, cx, cy, q, w, a = .9, z = .3) => (x, y) => { const d = Math.hypot(x - cx, y - cy); return Math.abs(d - q) < w ? [r, cl(a + (z - a) * (((x - cx) * .5 + (y - cy) * .86) / q * .5 + .5))] : null; };
const teardrop = (r, cx, cy, q, hi = .95, lo = .1) => (x, y) => { const t = (y - (cy - q * 2)) / (q * 2); let d; if (y > cy) d = Math.hypot(x - cx, y - cy) / q; else if (t > 0) d = Math.abs(x - cx) / (q * Math.pow(t, 1.2) + .01); else return null; return d > 1 ? null : [r, cl(lo + (hi - lo) * (.6 - .36 * (x - cx) / q - .22 * (y - cy) / q))]; };
const rock = (r, pts, seed, a = .8, z = .2) => { const ys = pts.map(q => q[1]), lo = Math.min(...ys), hi = Math.max(...ys), xs = pts.map(q => q[0]), xl = Math.min(...xs), xh = Math.max(...xs); return (x, y) => inPoly(pts, x, y) ? [r, cl(a + (z - a) * ((y - lo) / (hi - lo) * .6 + (x - xl) / (xh - xl) * .4) + (P.noise(x * .5 + seed, y * .5 + seed * 3) - .5) * .5)] : null; };
const NEW = {
  "frost-splinter": [ly(
    pol(R.FREEZE, [[6, 13], [8.6, 11.4], [13, 23], [10.6, 24.6]], .7, .35), pol(R.FREEZE, [[6, 13], [10.6, 24.6], [8.6, 23.4]], .4, .2),
    pol(R.FREEZE, [[25.6, 14], [23.4, 12.6], [17, 23], [19, 24.8]], .5, .2), pol(R.FREEZE, [[25.6, 14], [19, 24.8], [22, 23.6]], .3, .12),
    pol(R.FREEZE, [[16.6, 2.4], [11.4, 9.6], [12.4, 24.4], [15.4, 25.8]], .97, .5), pol(R.FREEZE, [[16.6, 2.4], [15.4, 25.8], [18.8, 24.2], [20.4, 9]], .62, .22), pol(R.FREEZE, [[16.6, 2.4], [14.6, 10.6], [15.4, 25.8], [16.8, 11.4]], 1, .8)), [9, 21, 25], [[24, 6, 7, 4], [6, 7, 6, 3]], [[14, 9], [14, 10], [13, 12], [22, 15]]],
  "gale-feather": [rot(ly(
    (x, y) => { const t = (y - 2) / 21; if (t < 0 || t > 1) return null; const w = 5.6 * Math.pow(Math.sin(Math.PI * Math.pow(t, .74)), .8), d = x - 15.5; if (Math.abs(d) > w) return null; const barb = ((y + Math.abs(d) * 1.1) % 3.2); if (barb < .5 && Math.abs(d) > w * .45) return null; return [R.WIND, cl((d < 0 ? .88 : .62) - t * .2 + (barb < 1.1 ? -.2 : 0))]; },
    str(R.WIND, [[15.5, 3], [15.3, 14], [15.8, 27]], .62, .7, .99, .8)), .62), [7, 18, 26], [[6, 8, 6, 3], [25, 22, 6, 3]], []],
  "light-fragment": [ly(
    ...[0, 1, 2, 3].flatMap(i => [rot(pol(R.DIVINE, [[15.5, 2.6], [15.5, 15.5], [12, 12]], .98, .7), i * Math.PI / 2, 15.5, 14.6), rot(pol(R.DIVINE, [[15.5, 2.6], [15.5, 15.5], [19, 12]], .55, .35), i * Math.PI / 2, 15.5, 14.6)]),
    pol(R.DIVINE, [[15.5, 10.6], [19.5, 14.6], [15.5, 18.6], [11.5, 14.6]], 1, .8)), [11, 19, 26], [[24, 6, 7, 4], [7, 22, 6, 4]], [[14, 13], [15, 12]]],
  "shadow-shard": [ly(
    pol(R.DARKNESS, [[22.4, 9], [26, 18], [20, 25.4], [18, 20]], .34, .1), pol(R.DARKNESS, [[22.4, 9], [20, 25.4], [17, 24], [17.6, 15]], .6, .25),
    pol(R.DARKNESS, [[13.4, 3], [6.4, 14], [9, 24.6], [13, 25.6]], .5, .18), pol(R.DARKNESS, [[13.4, 3], [13, 25.6], [18.8, 24], [19, 12]], .22, .04), pol(R.DARKNESS, [[13.4, 3], [9.4, 13], [12.4, 21], [14.4, 12]], .84, .5), str(R.DARKNESS, [[13.4, 4], [14.4, 12], [13, 25]], .5, .4, .95, .6)), [8, 21, 25], [[24, 5, 7, 4], [5, 8, 6, 3]], []],
  "venom-fang": [ly(
    (x, y) => { const t = (y - 4) / 20; if (t < 0 || t > 1) return null; const cx = 11 + 11 * Math.pow(t, 1.8) * .9, w = 4.9 * Math.pow(1 - t, .62) + .4, d = (x - cx) / w; return Math.abs(d) > 1 ? null : t > .62 ? [R.POISON, cl(.85 - d * .3)] : [BONE, cl(.72 - d * .36 - t * .2 + (P.noise(x * .7, y * .7) - .5) * .25)]; },
    pol(R.POISON, [[5, 3.4], [17, 3.4], [16.4, 7], [14, 6], [12, 8.4], [9.6, 6.4], [7.4, 8], [5.8, 6.4]], .7, .3), teardrop(R.POISON, 23.2, 25, 2)), [10, 24, 26], [[24, 8, 6, 3]], [[9, 9], [9, 10]]],
  "still-pebble": [ly(orb(R.CALM, 15.5, 20.4, 9.6, .8, .08, 5), orb(R.CALM, 14.9, 13, 7.2, .9, .2, 3.8), orb(R.CALM, 16, 7.2, 4.6, 1, .36, 2.9)), [7, 23, 25], [[25, 9, 7, 5]], [[14, 6]]],
  "clotted-crystal": [ly(
    pol(R.BLOOD, [[15.5, 2.6], [8.4, 14.6], [10, 22], [15.5, 16]], .8, .5), pol(R.BLOOD, [[15.5, 2.6], [22.6, 14.6], [21, 22], [15.5, 16]], .5, .2), pol(R.BLOOD, [[10, 22], [15.5, 16], [21, 22], [15.5, 26]], .36, .1), pol(R.BLOOD, [[15.5, 2.6], [12.6, 13.6], [15.5, 16.4], [18.4, 13.6]], .98, .62), teardrop(R.BLOOD, 24.4, 23.4, 1.9), teardrop(R.BLOOD, 6.4, 22.6, 1.6)), [9, 21, 26], [[23, 7, 7, 4]], [[14, 10], [14, 11]]],
  "bolt-splinter": [ly(
    pol(R.STORM, [[19, 2.6], [8, 15.4], [14, 15.4], [11, 26.4], [23.4, 12], [17, 12], [22, 2.6]], .8, .25), pol(R.STORM, [[19, 2.6], [8, 15.4], [11.4, 15.4], [20.4, 2.6]], 1, .85), pol(R.STORM, [[14, 15.4], [16, 15.4], [12.6, 22.4], [11, 26.4]], .9, .6), str(R.STORM, [[5, 7], [8, 8.4], [6.8, 10.6]], .6, .5, .8), str(R.STORM, [[25.4, 17], [22.8, 19], [24.6, 21.4]], .6, .5, .7)), [9, 18, 26], [[26, 6, 7, 4]], []],
  "moon-sliver": [ly((x, y) => { if (Math.hypot(x - 14.4, y - 14.6) > 10.6 || Math.hypot(x - 18.8, y - 12) < 8.6) return null; return [R.MOON, cl(.98 - Math.hypot(x - 8, y - 10) * .046 + (P.noise(x * .6 + 3, y * .6) - .5) * .2)]; }), [8, 20, 26], [[20, 11, 7, 5], [25, 18, 6, 3]], [[7, 11], [7, 12]]],
  "soul-wisp": [ly((x, y) => { const t = (25 - y) / 22; if (t < 0 || t > 1) return null; const cx = 15.5 + Math.sin(t * 4.4) * 3.2 * t, w = 7.6 * Math.pow(1 - t, .66) * Math.min(1, .56 + t * 3), d = (x - cx) / w; return Math.abs(d) > 1 ? null : [R.SOUL, cl(.96 - Math.abs(d + .2) * .5 - t * .34)]; },
    (x, y) => Math.hypot(x - 13, (y - 18) * .8) < 1.5 || Math.hypot(x - 18.2, (y - 18) * .8) < 1.5 ? [R.SOUL, .02] : null, orb(R.SOUL, 7, 11, 1.7), orb(R.SOUL, 24.6, 14, 1.4)), [10, 21, 26], [], []],
  "evergreen-leaf": [rot(ly((x, y) => { const t = (y - 2.4) / 21; if (t < 0 || t > 1) return null; const w = 7.4 * Math.pow(Math.sin(Math.PI * Math.pow(t, .8)), .85) * (1 + .09 * Math.sin(y * 2.6)), d = x - 15.5; if (Math.abs(d) > w) return null; if (Math.abs(d) < .5) return [R.NATURE, .22]; return [R.NATURE, cl((d < 0 ? .86 : .54) - t * .16 + (Math.abs((y + Math.abs(d) * .8) % 4 - 2) < .4 ? -.2 : 0))]; }, str(WOOD, [[15.5, 22], [16.4, 28]], .9, .7, .7, .4)), .5), [9, 20, 26], [[25, 7, 7, 4]], []],
  "brimstone": [ly(rock(STONEY, [[5, 17], [8, 11], [12, 13], [14, 24], [8, 25]], 3, .6, .15), rock(STONEY, [[19, 14], [24, 10], [27, 17], [25, 24.6], [18, 25]], 5, .55, .1), rock(STONEY, [[11, 9], [15, 3.4], [20, 7], [22, 17], [19.6, 25.6], [12, 25.4], [9.4, 17]], 7, .74, .14),
    str(R.HELL, [[15.4, 6], [14, 11], [17, 15], [14.6, 20], [16.4, 25]], .8, .6, .98, .7), str(R.HELL, [[17, 15], [20.6, 17]], .6, .5, .85), str(R.HELL, [[14, 11], [11.4, 13.4]], .6, .5, .8), str(R.HELL, [[24, 13], [22.4, 17], [24, 21]], .6, .5, .8), str(R.HELL, [[8.6, 14], [9.6, 18], [8.4, 22]], .6, .5, .75)), [7, 24, 25], [[24, 5, 6, 4], [6, 6, 5, 3]], []],
  // ---- of their bosses
  "frozen-core": [ly(orb(R.FREEZE, 15.5, 15, 10.4, .8, .1), rings(STEEL, 15.5, 15, 10.2, 1, .9, .3), ...[0, 1, 2].map(i => rot(str(ICE, [[15.5, 7], [15.5, 23]], .6, .6, .9), i * Math.PI / 3, 15.5, 15)), ...[0, 1, 2, 3, 4, 5].map(i => rot(str(ICE, [[13.6, 8.4], [15.5, 10.4], [17.4, 8.4]], .5, .5, .9), i * Math.PI / 3, 15.5, 15)), ...[[5, 8], [24, 21], [22.4, 5]].map(([x, y]) => pol(R.FREEZE, [[x, y - 2.6], [x + 2.2, y], [x, y + 2.6], [x - 2.2, y]], 1, .6))), [8, 22, 26], [[26, 9, 7, 4]], [[10, 9], [11, 8]]],
  "gale-eye": [ly(orb(R.WIND, 15.5, 15, 10.4, .75, .06), (x, y) => { const d = Math.hypot(x - 15.5, y - 15), a = Math.atan2(y - 15, x - 15.5); if (d > 10 || d < 2.4) return null; const k = ((a / (2 * Math.PI) * 2 + d * .2) % 1 + 1) % 1; return k < .36 ? [R.WIND, cl(.98 - d * .05 - k * .5)] : null; }, orb(R.WIND, 15.5, 15, 2.8, 1.1, .7)), [8, 22, 26], [[26, 7, 7, 4], [5, 6, 6, 3]], [[14, 13]]],
  "sacred-core": [ly(...[0, 1, 2, 3, 4, 5, 6, 7].map(i => rot(pol(GOLD, [[15.5, 2.4], [18.4, 8], [12.6, 8]], .9, .6), i * Math.PI / 4, 15.5, 15)), orb(GOLD, 15.5, 15, 8.8, .85, .15), orb(R.DIVINE, 15.5, 15, 6.4, 1, .45), pol(ICE, [[14.5, 10], [16.5, 10], [16.5, 20], [14.5, 20]], 1, .5), pol(ICE, [[11.5, 12.6], [19.5, 12.6], [19.5, 14.6], [11.5, 14.6]], 1, .6)), [9, 21, 27], [[26, 5, 7, 5]], []],
  "void-core": [ly(rings(R.DARKNESS, 15.5, 15, 10.2, 1.3, 1, .35), orb(R.DARKNESS, 15.5, 15, 9.2, .3, 0), (x, y) => { const d = Math.hypot(x - 15.5, y - 15), a = Math.atan2(y - 15, x - 15.5); return d < 9 && d > 4 && P.noise(Math.cos(a) * 3 + 7, Math.sin(a) * 3 + d * .6) > .62 ? [R.DARKNESS, cl(.66 - d * .03)] : null; }, (x, y) => { const u = (y - 15) / 6.6, v = (x - 15.5) / 2.5; return Math.abs(v) < 1 - u * u ? [R.DARKNESS, cl(1 - Math.abs(v) * .5)] : null; }), [8, 22, 26], [[25, 5, 6, 4], [5, 23, 5, 3]], []],
  "toxic-gland": [ly(str(R.POISON, [[17, 9], [19, 5], [22.6, 3.6]], 2.2, 1.3, .6, .35), orb(R.POISON, 14.6, 16.4, 9.2, .88, .08), ...[[10.4, 14, 2.4], [16, 12.6, 1.9], [13.4, 19.6, 2.6], [19.4, 18, 2.1]].map(([x, y, q]) => orb(R.POISON, x, y, q, 1.1, .45)), teardrop(R.POISON, 24.4, 23.6, 2)), [7, 21, 26], [[6, 5, 6, 4]], [[10, 13], [13, 18]]],
  "silent-pearl": [ly((x, y) => { const d = Math.hypot((x - 15.5) / 11.4, (y - 15) / 8.6), a = Math.atan2(y - 21, x - 15.5); return d < 1 && y < 17 ? [STEEL, cl(.62 + .22 * Math.sin(a * 15) - d * .3)] : null; }, (x, y) => { const d = Math.hypot((x - 15.5) / 11.6, (y - 18.4) / 7.4), a = Math.atan2(y - 15, x - 15.5); return d < 1 && y > 18 ? [STEEL, cl(.8 + .2 * Math.sin(a * 15) - (y - 17) * .08)] : null; }, orb(R.CALM, 15.5, 15.4, 5.6, 1.1, .36)), [7, 23, 25], [[25, 6, 7, 5]], [[13, 13], [14, 13], [13, 14]]],
  "beating-heart": [ly(str(R.BLOOD, [[17, 9], [18, 5], [21.6, 3.4]], 2, 1.5, .8, .5), str(R.BLOOD, [[14, 9], [12.6, 5], [9.6, 4.4]], 1.8, 1.2, .7, .4), (x, y) => { const u = (x - 15.5) / 9.2, v = -(y - 15.4) / 8.8, h = Math.pow(u * u + v * v - .74, 3) - u * u * v * v * v * 1.1; return h < 0 ? [R.BLOOD, cl(.56 - u * .36 + v * .32 + (P.noise(x * .5, y * .5) - .5) * .2)] : null; }, str(R.BLOOD, [[15.5, 11], [13, 15], [15.6, 18], [14.6, 22]], .6, .4, .14), str(R.BLOOD, [[13, 15], [10, 16]], .5, .4, .14)), [10, 21, 25], [[25, 9, 6, 4]], [[10, 12], [11, 11], [10, 13]]],
  "thunder-core": [ly(orb(R.STORM, 15.5, 15, 9.6, .7, .08), rings(STEEL, 15.5, 15, 10, 1.5, 1, .2), ...[0, 1, 2, 3].map(i => rot(pol(STEEL, [[13.4, 2.8], [17.6, 2.8], [17, 7.4], [14, 7.4]], .9, .5), i * Math.PI / 2 + Math.PI / 4, 15.5, 15)), pol(R.STORM, [[17.4, 7.6], [11, 15.6], [14.8, 15.6], [13, 22.4], [20.4, 13.8], [16.4, 13.8], [19, 7.6]], 1, .85)), [8, 22, 26], [[26, 6, 7, 4], [5, 7, 6, 4]], []],
  "moonstone": [ly(orb(R.MOON, 15.5, 15, 10.4, 1, .16), ...[[11.6, 11, 2.3], [18.6, 9.6, 1.5], [18.4, 17.4, 2.8], [11.4, 19, 1.7], [22.4, 13.6, 1.3]].flatMap(([x, y, q]) => [(u, v) => Math.hypot(u - x, v - y) < q ? [R.MOON, cl(.5 + (u - x + v - y) * .07 - (x - 11) * .015)] : null])), [8, 22, 26], [[26, 5, 7, 5], [4, 9, 6, 4]], []],
  "soul-lantern": [ly(rings(STEEL, 15.5, 5.6, 2.6, .8, 1, .5), pol(STEEL, [[9, 11], [22, 11], [18.6, 7.2], [12.4, 7.2]], .9, .35), pol(R.SOUL, [[10, 11], [21, 11], [21.6, 22], [9.4, 22]], .3, .14), (x, y) => { const t = (22 - y) / 10.6; if (t < 0 || t > 1) return null; const d = (x - 15.5 - Math.sin(t * 4) * t) / (4.4 * Math.pow(1 - t, .6) + .01); return Math.abs(d) > 1 ? null : [R.SOUL, cl(1 - Math.abs(d) * .36 - t * .2)]; }, (x, y) => Math.hypot(x - 14, y - 18.4) < .95 || Math.hypot(x - 17.2, y - 18.4) < .95 ? [R.SOUL, .05] : null, ...[9.8, 21.2].map(x => pol(STEEL, [[x - .9, 11], [x + .9, 11], [x + .9, 22], [x - .9, 22]], .85, .35)), pol(STEEL, [[8, 22], [23, 22], [21.4, 25.6], [9.6, 25.6]], .8, .2)), [8, 22, 25], [[26, 10, 6, 4], [5, 14, 6, 3]], []],
  "world-seed": [ly(...[[-1, .9], [1, .6]].map(([s, a]) => (x, y) => { const u = (x - 15.5 - s * 4) * s, v = y - 5.4 + (x - 15.5) * s * .34; return Math.pow(u / 4.6, 2) + Math.pow(v / 2.3, 2) < 1 ? [R.NATURE, cl(a - v * .1)] : null; }), str(R.NATURE, [[15.5, 11], [15.5, 6]], .9, .7, .5), (x, y) => { const d = Math.hypot((x - 15.5) / 7.6, (y - 16.4) / (y > 16.4 ? 9.6 : 7)); return d < 1 ? [WOOD, cl(.78 - (x - 12) * .05 - (y - 14) * .03 + Math.sin((x - 15.5) * 1.6) * .07)] : null; }, (x, y) => { const d = Math.hypot((x - 15.5) / 9, (y - 14) / 5); return d < 1 && y < 14.6 ? [R.NATURE, cl(.56 - (x - 15.5) * .035 + ((Math.floor(x / 2) + Math.floor(y / 2)) % 2 ? .12 : -.12))] : null; }, str(R.NATURE, [[13, 17], [14.6, 20], [13.4, 23]], .6, .4, .95)), [10, 21, 26], [[25, 9, 7, 4]], [[12, 17]]],
  "demon-skull": [ly(...[1, -1].map(s => str(BONE, [[15.5 + 5 * s, 9.6], [15.5 + 10 * s, 8.4], [15.5 + 11 * s, 2.8]], 2.2, .5, .8, .5)), orb(BONE, 15.5, 13.4, 8.4, .95, .25, 7.8), pol(BONE, [[10.8, 17], [20.2, 17], [19, 25.6], [12, 25.6]], .7, .3), (x, y) => { for (const s of [-1, 1]) { const u = (x - 15.5 - 3.4 * s), v = y - 13.6 + u * s * .5; const d = Math.hypot(u / 2.6, v / 2); if (d < 1) return [R.HELL, d < .5 ? .95 : d < .8 ? .6 : .2]; } return null; }, pol(R.HELL, [[15.5, 16], [16.8, 18.8], [14.2, 18.8]], .1), ...[12.9, 15.5, 18.1].map(x => pol(R.HELL, [[x - .35, 20.8], [x + .35, 20.8], [x + .35, 25.6], [x - .35, 25.6]], .15)), str(R.HELL, [[13, 7], [14.4, 9.6], [13.4, 11]], .5, .4, .5)), [9, 22, 26], [[26, 14, 6, 4]], []],
};
const RAMPS = ["FREEZE", "WIND", "DIVINE", "DARKNESS", "POISON", "CALM", "BLOOD", "STORM", "MOON", "SOUL", "NATURE", "HELL"];
function make(name, k) {
  const [f, [x0, x1, y], S, W] = NEW[name], r = R[RAMPS[k % 12]];
  let b = render(f, .06, k + 2); b = under(b, x0, x1, Math.min(y, 27));
  for (const [cx, cy, m, a] of S) cross(b, cx, cy, r[m], r[a]);
  for (const [cx, cy] of W) b.pset(cx, cy, [255, 255, 255]);
  const d = under(render(f, 0, k + 2, { n: M, s: 1.62, x: 2.9, y: 2.6 }), Math.round((x0 - 2.9) / 1.62), Math.round((x1 - 2.9) / 1.62), 14);
  return [b, d];
}
const MADE = Object.keys(NEW).map((n, i) => [n, ...make(n, i)]);
// ---- what armour is strengthened with, by the level of the armour, and the sigil of the bosses
const HIDE = ["24140c", "472a16", "70451f", "9c6a30", "c8964c", "ecc67e"].map(H), IRON = ["17191f", "30343e", "525867", "7c8494", "aab2be", "dfe5ea"].map(H), SILVER = ["2a3040", "56607a", "8c9ab4", "bcc8da", "e4ecf4", "ffffff"].map(H), OBSID = ["0c0a14", "1e1a30", "382f58", "5b4c8c", "9484c8", "dcd2ff"].map(H), STAR = ["0c1a3c", "1a3c7c", "2c6cc0", "52a8ec", "a0e0ff", "f0fcff"].map(H), LIFE = ["3c0410", "780c1c", "b41c2c", "e44444", "ff8c7c", "ffe0d4"].map(H), HERB = ["0e2c14", "1c5422", "349034", "68c44c", "b0ec7c", "f0ffd0"].map(H), FLAME = ["4a1008", "942410", "dc5418", "fc9828", "ffd858", "fff8cc"].map(H), MANA = ["0a1450", "1830a0", "3068e0", "58a4fc", "a8dcff", "ffffff"].map(H);
// a scale: pointed below, a ridge in the middle, lit from the top left
const scale = (r, cx, cy, w, h, a = .84, z = .2) => (x, y) => { const t = (y - cy) / h; if (t < 0 || t > 1) return null; const q = w * (t < .5 ? .84 + .32 * t : Math.sqrt(Math.max(0, 1 - Math.pow((t - .5) / .5, 1.7)))), d = (x - cx) / q; if (Math.abs(d) > 1) return null; if (Math.abs(d) > .8 || t < .07) return [r, d < 0 ? .97 : .36]; return [r, cl((d < 0 ? a : a - .26) + (z - a) * t * .7)]; };
const star = (r, cx, cy, q, n = 4, k = .34, a = 1, z = .4) => (x, y) => { const d = Math.hypot(x - cx, y - cy), g = ((Math.atan2(y - cy, x - cx) + Math.PI / 2) / (Math.PI / n) % 2 + 2) % 2, s = 1 - Math.abs(1 - g); return d < q * (k + (1 - k) * Math.pow(1 - s, 1.7)) ? [r, cl(a + (z - a) * d / q + (g < 1 ? 0 : -.1))] : null; };
const shieldP = (cx, cy, s) => [[-8.4, -9], [0, -11], [8.4, -9], [8.6, 0], [5.4, 7], [0, 11.6], [-5.4, 7], [-8.6, 0]].map(([x, y]) => [cx + x * s, cy + y * s]);
const shield = (rim, r, cx, cy) => ly(pol(rim, shieldP(cx, cy, 1), 1, .3), (x, y) => inPoly(shieldP(cx, cy, .8), x, y) ? [r, cl((x < cx ? .84 : .5) - (y - cy) * .03)] : null);
const heartP = (r, cx, cy, q) => (x, y) => { const u = (x - cx) / q, v = -(y - cy) / (q * .95), h = Math.pow(u * u + v * v - .74, 3) - u * u * v * v * v * 1.1; return h < 0 ? [r, cl(.62 - u * .4 + v * .36)] : null; };
const gem = (r, cx, cy, q) => ly(pol(r, [[cx - q, cy - q * .2], [cx - q * .5, cy - q], [cx + q * .5, cy - q], [cx + q, cy - q * .2], [cx, cy + q * 1.2]], .5, .2), pol(r, [[cx - q, cy - q * .2], [cx - q * .5, cy - q], [cx - q * .2, cy - q * .2], [cx, cy + q * 1.2]], .8, .6), pol(r, [[cx - q * .5, cy - q], [cx + q * .5, cy - q], [cx + q * .36, cy - q * .2], [cx - q * .4, cy - q * .2]], .99, .85));
const ARMOR = {
  "beast-scale": [ly(...[[21.4, 4, 5.8, 15, .7], [9.6, 4, 5.8, 15, .78], [15.5, 9, 6.6, 17, .96]].flatMap(([x, y, w, h, a]) => [scale(HIDE, x, y - .9, w + 1.1, h + 1.9, .1, .01), scale(HIDE, x, y, w, h, a, .3)])), [9, 21, 26], [[26, 21, 5, 3]], [], HIDE],
  "iron-plate": [ly(pol(IRON, [[8, 4], [23, 4], [26, 7], [26, 23], [23, 26], [8, 26], [5, 23], [5, 7]], .3, .05), pol(IRON, [[8, 4], [22, 4], [25, 7], [25, 22], [22, 25], [8, 25], [5, 22], [5, 7]], .98, .5), pol(IRON, [[9, 6], [21, 6], [23, 8], [23, 21], [21, 23], [9, 23], [7, 21], [7, 8]], .66, .36), pol(IRON, [[9, 18], [18, 6], [21, 6], [9, 22]], .84, .7), ...[[9.5, 8.5], [20.5, 8.5], [20.5, 20.5], [9.5, 20.5]].map(([x, y]) => orb(HIDE, x, y, 1.5, 1.1, .4))), [7, 24, 26], [[28, 5, 5, 4]], [], IRON],
  "silver-thread": [ly(pol(WOOD, [[7.4, 5], [23.6, 5], [22.4, 8.4], [8.6, 8.4]], .95, .5), pol(WOOD, [[8.6, 22], [22.4, 22], [24, 25.6], [7, 25.6]], .8, .3), (x, y) => { const k = (y - 15.2) / 7, w = 6.6 - k * k * 1.2, d = (x - 15.5) / w; if (Math.abs(k) > 1 || Math.abs(d) > 1) return null; const s = ((y + d * 1.3) % 1.9 + 1.9) % 1.9; return [SILVER, cl(.78 - d * .4 - (s < .6 ? .34 : 0))]; }, str(SILVER, [[21.6, 19], [25, 20.4], [24.6, 24], [27.6, 26]], .6, .5, .95, .8)), [8, 22, 26], [[25, 8, 5, 4], [6, 12, 5, 3]], [], SILVER],
  "obsidian-scale": [ly(scale(OBSID, 22, 6, 4.6, 14, .66, .1), scale(OBSID, 9, 7, 4.6, 14, .62, .1), scale(OBSID, 15.5, 3, 7.2, 22, .74, .08), pol(OBSID, [[11.4, 8], [14, 6], [14.4, 15], [12, 17]], .98, .7), str(OBSID, [[15.5, 5], [15.5, 23]], .5, .5, .82, .4)), [9, 21, 26], [[25, 5, 5, 4]], [[12, 8]], OBSID],
  "star-metal": [ly(pol(STAR, [[9, 10], [24.6, 10], [28, 21], [5, 21]], .5, .3), pol(STAR, [[10.8, 11.6], [22.8, 11.6], [24.6, 18], [8.6, 18]], .82, .55), pol(STAR, [[5, 21], [28, 21], [26, 25.4], [7, 25.4]], .3, .1), star(STAR, 16.6, 12, 9.4, 4, .2, 1.1, .7)), [7, 25, 25], [[25, 6, 5, 4], [6, 9, 5, 3]], [[16, 11], [16, 12]], STAR],
  "guardian-sigil": [ly(str(LIFE, [[11.6, 18], [9.4, 26.4]], 2.2, 2.2, .7, .4), str(LIFE, [[19.4, 18], [21.6, 26.4]], 2.2, 2.2, .6, .3), orb(GOLD, 15.5, 12.6, 9.6, .96, .2), rings(GOLD, 15.5, 12.6, 8.6, .9, 1, .4), orb(GOLD, 15.5, 12.6, 6.9, .5, .1), pol(GOLD, [[10.6, 15.8], [10, 9.6], [13, 12], [15.5, 7.4], [18, 12], [21, 9.6], [20.4, 15.8]], 1, .7), orb(LIFE, 15.5, 13.8, 1.3, 1.1, .6)), [9, 21, 27], [[26, 6, 5, 4]], [[10, 7]], GOLD],
};
// ---- the attributes
const TRAIT = {
  "stone-skin": [ly(shield(STONE, STONE, 15.5, 15), str(STONE, [[12, 7], [14, 11], [11.4, 15], [13.6, 19]], .6, .5, .12), str(STONE, [[14, 11], [19, 12.6], [21, 16]], .6, .5, .12), str(STONE, [[19, 12.6], [20, 8]], .5, .4, .12))],
  "giants-heart": [ly(heartP(LIFE, 15.5, 15.6, 11.4), pol(ICE, [[14, 10.4], [17, 10.4], [17, 20], [14, 20]], .8, .6), pol(ICE, [[10.8, 13.8], [20.2, 13.8], [20.2, 16.8], [10.8, 16.8]], .8, .6)), [[8, 10], [9, 9]]],
  "mending": [ly(...[0, 1, 2].map(i => rot((x, y) => { const t = (15.5 - y) / 12.4; if (t < 0 || t > 1) return null; const d = (x - 15.5) / (4.9 * Math.pow(Math.sin(Math.PI * Math.pow(t, .8)), .8) + .01); return Math.abs(d) > 1 ? null : Math.abs(d) < .13 ? [HERB, .3] : [HERB, cl((d < 0 ? .86 : .56) - .2 * (1 - t))]; }, (i - 1) * 1.15, 15.5, 17)), str(HERB, [[15.5, 16], [15.5, 21], [13.6, 27.4]], 1.1, .9, .5, .3))],
  "thorns": [ly(...[0, 1, 2, 3, 4, 5, 6, 7].map(i => rot(pol(IRON, [[15.5, 1.6], [18, 8.4], [13, 8.4]], 1, .55), i * Math.PI / 4, 15.5, 15.5)), orb(IRON, 15.5, 15.5, 8.6, .9, .15), orb(R.POISON, 15.5, 15.5, 4.4, 1, .4))],
  "boss-ward": [ly(shield(GOLD, MANA, 15.5, 15), (x, y) => inPoly(shieldP(15.5, 15, .8), x, y) ? [MANA, x < 15.5 ? .46 : .24] : null, pol(GOLD, [[10.6, 18.6], [10, 10.8], [13, 14], [15.5, 9], [18, 14], [21, 10.8], [20.4, 18.6]], .99, .7), orb(LIFE, 15.5, 16.4, 1.3, 1.1, .5))],
  "last-stand": [ly((x, y) => { const t = (27 - y) / 25; if (t < 0 || t > 1) return null; const w = 10.6 * Math.pow(1 - t, .62) * Math.min(1, .6 + t * 2.4), d = (x - 15.5 - Math.sin(t * 5) * 2.4 * t) / w; return Math.abs(d) > 1 ? null : [FLAME, cl(.86 - Math.abs(d) * .55 - t * .26)]; }, pol(SILVER, [[15.5, 6], [17.6, 9], [17.6, 20], [13.4, 20], [13.4, 9]], .99, .7), pol(SILVER, [[15.5, 6], [17.6, 9], [17.6, 20], [15.5, 20]], .7, .4), pol(GOLD, [[10.4, 19.4], [20.6, 19.4], [20.6, 21.6], [10.4, 21.6]], .95, .5), pol(WOOD, [[14.3, 21.6], [16.7, 21.6], [16.7, 26], [14.3, 26]], .8, .4))],
  "gem-blessing": [ly(gem(MANA, 20.4, 18, 7.4), gem(LIFE, 11.4, 12.6, 8)), [[8, 8], [17, 14]]],
  "battle-focus": [ly(pol(GOLD, [[7.6, 3], [23.4, 3], [23.4, 6.4], [7.6, 6.4]], 1, .5), pol(GOLD, [[7.6, 24.6], [23.4, 24.6], [23.4, 28], [7.6, 28]], .9, .3), (x, y) => { const k = Math.abs(y - 15.5) / 9.2; if (k > 1) return null; const w = 1.3 + 6 * Math.pow(k, .7), d = (x - 15.5) / w; if (Math.abs(d) > 1) return null; if (Math.abs(d) > .78 || w < 2.2) return [SILVER, d < 0 ? .9 : .5]; return y > 20.4 + Math.abs(x - 15.5) * .3 || (y < 14 && y > 10.4) ? [GOLD, cl(.9 - d * .3)] : [STAR, cl(.34 - d * .12)]; }, str(GOLD, [[15.5, 14], [15.5, 21]], .5, .5, .95))],
};
function makeArmor(name, k) {
  const [f, [x0, x1, y], S, W, r] = ARMOR[name];
  const b = under(render(f, .05, k + 20), x0, x1, Math.min(y, 27));
  for (const [cx, cy, m, a] of S) cross(b, cx, cy, r[m], r[a]);
  for (const [cx, cy] of W) b.pset(cx, cy, [255, 255, 255]);
  return [b, under(render(f, 0, k + 20, { n: M, s: 1.62, x: 2.9, y: 2.6 }), Math.round((x0 - 2.9) / 1.62), Math.round((x1 - 2.9) / 1.62), 14)];
}
const MADE2 = Object.keys(ARMOR).map((n, i) => [n, ...makeArmor(n, i)]);
const PIECES = require('./armorpieces.js')(P); // what each piece of armour takes
const TRAITS = Object.entries(TRAIT).map(([n, [f, W]], i) => { const b = render(f, .05, i + 40); for (const [x, y] of W || []) b.pset(x, y, [255, 255, 255]); return [n, b]; });
const L = [["ember-shard", shard()], ["molten-core", core()], ["blank-rune", rune()], ["heart-of-inferno", heart()], ...MADE.map(([n, b]) => [n, b]), ...MADE2.map(([n, b]) => [n, b]), ...PIECES.map(([n, b]) => [n, b]), ...TRAITS];
const DROPS = [["ember-shard", shardDrop()], ["molten-core", coreDrop()], ["blank-rune", runeDrop()], ["heart-of-inferno", heartDrop()], ...MADE.map(([n, , d]) => [n, d]), ...MADE2.map(([n, , d]) => [n, d]), ...PIECES.map(([n, , d]) => [n, d]), ["health-gem", lifeGem()]];
fs.mkdirSync(OUT, { recursive: true });
for (const [n, b] of DROPS) P.save(b, `${OUT}/${n}-ground.png`);
for (const [n, b] of L) P.save(b, `${OUT}/${n}.png`);
P.save(P.sheet([...L.slice(4).map(([n, b]) => ({ buf: b, label: n.slice(0, 15), scale: 4 })), ...DROPS.slice(4, -1).map(([n, b]) => ({ buf: b, label: n.slice(0, 9), scale: 4 }))], { cols: 8 }), `${OUT}/materials-sheet.png`);

// The same pictures for the game: one palette, a digit for each pixel
const pal = [], key = c => { let k = pal.findIndex(p => p[0] === c[0] && p[1] === c[1] && p[2] === c[2]); if (k < 0) k = pal.push([c[0], c[1], c[2]]) - 1; return k + 1; };
const table = (W, D) => W.map(([n, b]) => { const r = []; for (let y = 0; y < D; y++) { const q = []; for (let x = 0; x < D; x++) { const g = b.get(x, y); q.push(g >>> 24 ? key([g & 255, (g >>> 8) & 255, (g >>> 16) & 255]) : 0); } r.push("        {" + q.join(", ") + "},"); } return `    { /* ${n} */\n${r.join("\n")}\n    },`; }).join("\n");
P.save(P.sheet([...[...MADE2, ...PIECES].flatMap(([n, b, d]) => [{ buf: b, label: n, scale: 6 }, { buf: d, label: "ground", scale: 6 }]), ...TRAITS.map(([n, b]) => ({ buf: b, label: n, scale: 6 }))], { cols: 6 }), `${OUT}/armor-sheet.png`);
const rows = table(L, N), dropRows = table(DROPS, M);
fs.writeFileSync(`${OUT}/trialart.c`, `/* trialart.c - see trialart.h. Written by materials.js with Codixel (MIT, Copyright (c) 2026 mankidev,
 * github.com/mankidev/codixel); change that and run it again. */
#include "game/event/trialart.h"

const uint8_t TRIALART_aColor[TRIALART_COLORS][3] = {
    {0, 0, 0}, /* clear */
${pal.map(p => `    {${p.join(", ")}},`).join("\n")}
};

const uint8_t TRIALART_aIcon[TRIALICON_COUNT][TRIALART_SIZE][TRIALART_SIZE] = {
${rows}
};

const uint8_t TRIALART_aDrop[TRIALART_DROPS][TRIALART_DROP][TRIALART_DROP] = {
${dropRows}
};
`);
console.log(pal.length + 1);
