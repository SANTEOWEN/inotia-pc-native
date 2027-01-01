// The forge behind the smith in the window for armour, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev,
// github.com/mankidev/codixel). node forge.js <codixel folder> <out folder>
// A model as in traps.js, for the smith in front of it is one of the original's: x to the right, y away from us, z up. The
// light of the fire is a second one, orange and close.
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const W = 280, SCENE_H = 124, H = SCENE_H + 36, KY = .62, KZ = .7846, len = Math.hypot;
const sheet = Array.from({ length: W * H }, () => null);
const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v)), mix = (a, b, t) => a + (b - a) * t;
const smooth = (a, b, v) => { const t = clamp((v - a) / (b - a)); return t * t * (3 - 2 * t); };
const hash = (x, y, z = 0) => { const s = Math.sin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453; return s - Math.floor(s); };
const noise = (x, y, z = 0) => {
  const a = Math.floor(x), b = Math.floor(y), c = Math.floor(z), f = t => t * t * (3 - 2 * t), u = f(x - a), v = f(y - b), w = f(z - c), q = (i, j, k) => hash(a + i, b + j, c + k);
  return mix(mix(mix(q(0, 0, 0), q(1, 0, 0), u), mix(q(0, 1, 0), q(1, 1, 0), u), v), mix(mix(q(0, 0, 1), q(1, 0, 1), u), mix(q(0, 1, 1), q(1, 1, 1), u), v), w);
};
const fbm = (x, y, z = 0) => noise(x, y, z) * .55 + noise(x * 2.1 + 9, y * 2.1, z * 2.1) * .3 + noise(x * 4.3, y * 4.3 + 5, z * 4.3) * .15;

// ---- shapes
const box = (x, y, z, a, b, c, r = 0) => { const p = Math.abs(x) - a + r, q = Math.abs(y) - b + r, s = Math.abs(z) - c + r; return len(Math.max(p, 0), Math.max(q, 0), Math.max(s, 0)) + Math.min(Math.max(p, q, s), 0) - r; };
const tube = (a, r, l, half, round = 0) => { const u = len(a, r) - l + round, v = Math.abs(half[0]) - half[1] + round; return Math.min(Math.max(u, v), 0) + len(Math.max(u, 0), Math.max(v, 0)) - round; };
const stick = (x, y, z, a, b, ra, rb = ra) => { const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], q = [x - a[0], y - a[1], z - a[2]], t = clamp((q[0] * d[0] + q[1] * d[1] + q[2] * d[2]) / (d[0] ** 2 + d[1] ** 2 + d[2] ** 2)); return len(q[0] - d[0] * t, q[1] - d[1] * t, q[2] - d[2] * t) - mix(ra, rb, t); };
const egg = (x, y, z, a, b, c) => { const k = len(x / a, y / b, z / c); return (k - 1) * Math.min(a, b, c); };
// how deep the joints between blocks are, 0..1
const joints = (u, z, w, h, seed) => { const r = Math.floor(z / h), s = u + (r & 1) * w / 2 + hash(r, seed) * w * .3, f = ((s % w) + w) % w, g = z - r * h; return smooth(.3, 1.5, Math.min(f, w - f, g, h - g)); };
const blockOf = (u, z, w, h, seed) => { const r = Math.floor(z / h); return hash(Math.floor((u + (r & 1) * w / 2 + hash(r, seed) * w * .3) / w), r, seed); };

// ---- materials: ramps from dark to light, after the things of the original
const RAMP = {
  iron: [[13, 11, 17], [26, 25, 33], [42, 42, 51], [63, 64, 73], [90, 91, 98], [126, 126, 128], [172, 170, 163], [226, 222, 206]],
  stone: [[18, 15, 17], [32, 27, 27], [50, 42, 39], [70, 60, 53], [92, 80, 69], [116, 102, 87], [144, 129, 108], [176, 160, 134]],
  brick: [[20, 13, 13], [38, 23, 20], [60, 36, 28], [84, 51, 38], [108, 68, 49], [132, 88, 64], [156, 110, 82], [182, 138, 106]],
  floor: [[17, 13, 13], [30, 23, 21], [45, 35, 30], [62, 49, 41], [80, 64, 52], [99, 81, 65], [120, 100, 80], [144, 122, 98]],
  wood: [[20, 12, 11], [36, 22, 17], [56, 35, 24], [78, 50, 32], [101, 68, 42], [126, 88, 56], [152, 111, 74], [178, 138, 96]],
  brass: [[28, 17, 11], [56, 34, 17], [90, 58, 26], [126, 86, 38], [162, 118, 56], [196, 152, 80], [226, 190, 118], [246, 224, 168]],
  cloth: [[24, 9, 12], [44, 14, 17], [70, 21, 23], [98, 30, 29], [126, 42, 36], [152, 58, 46], [176, 78, 60], [200, 104, 80]],
  coal: [[8, 6, 8], [14, 11, 13], [22, 18, 20], [32, 27, 28], [44, 38, 38], [60, 52, 50], [80, 70, 66], [104, 92, 86]],
};
const shadeOf = (ramp, v) => { const q = clamp(v, 0, .999) * 7, i = Math.floor(q); return ramp[i].map((c, k) => mix(c, ramp[i + 1][k], q - i)); };
const grain = (q, a, b, c) => (noise(q[0] * a, q[1] * b, q[2] * c) - .5);
const MATERIAL = { // how light it is there, besides the light
  wall: p => ["stone", (blockOf(p[0], p[2], 22, 11, 3) - .5) * .2 + (fbm(p[0] * .3, p[2] * .3) - .5) * .3],
  floor: p => ["floor", (blockOf(p[0], p[1], 26, 17, 8) - .5) * .16 + (fbm(p[0] * .22, p[1] * .26) - .5) * .42],
  brick: p => ["brick", (blockOf(p[0] + p[1], p[2], 11, 6, 5) - .5) * .3 + (fbm(p[0] * .4, p[2] * .4) - .5) * .25 - .42 * smooth(15, 0, len(p[0] + 100, (p[2] - 36) * .6)) * smooth(28, 36, p[2])], // soot over the mouth
  arch: p => ["stone", .06 + (fbm(p[0] * .4, p[2] * .4) - .5) * .3],
  beam: p => ["wood", grain(p, .12, 1.2, 1.3) * .4 - .06], post: p => ["wood", grain(p, 1.3, 1.2, .12) * .4 - .06],
  wood: p => ["wood", grain(p, 1.1, 1.1, .2) * .3], iron: p => ["iron", (fbm(p[0] * .5, p[2] * .5, p[1]) - .5) * .16], bright: p => ["iron", .04 + (fbm(p[0] * .6, p[2] * .6, p[1]) - .5) * .2],
  brass: () => ["brass", .06], cloth: p => ["cloth", grain(p, .8, .8, .1) * .2], coal: p => ["coal", grain(p, .9, .9, .9) * .5],
};

// ---- the room
const BACK = 13;
function scene(x, y, z) {
  let d = 1e9, m = "";
  const add = (v, n) => { if (v < d) { d = v; m = n; } };
  add(z - .9 * joints(x, y + 200, 26, 17, 8) - .5 * noise(x * .3, y * .3), "floor");
  if (y > 2) add(BACK - y - 1.5 * joints(x, z, 22, 11, 3) - .8 * noise(x * .25, z * .25), "wall"); else add(BACK - y - 2.3, "wall");
  add(box(0, y - 9, z - 63, 200, 5, 4.5, 1), "beam");
  for (const u of [-52, 74]) if (Math.abs(x - u) < 14) { add(box(x - u, y - 10, z - 30, 4.4, 4, 34, 1), "post"); add(box(x - u, y - 9, z - 2, 6, 5.5, 3, 1), "arch"); }
  if (x < -52) { // the furnace: a body, a hood that gets narrower, and the mouth
    const u = x + 100, k = smooth(46, 74, z) * 17, arch = z < 19 ? Math.max(Math.abs(u) - 14, 7 - z) : len(u, z - 19) - 14, skin = .7 * joints(x + y, z, 11, 6, 5);
    let body = box(u, y + 5, z - 36, 33 - k, 20 - k * .55, 40, 1) - skin * .8;
    body = Math.min(body, box(u, y + 5, z - 46.5, 36, 23, 2.2, .8)); // a ledge
    add(Math.max(body, -Math.max(arch, -y - 40, y - 4)), "brick");
    const ring = z < 19 ? Math.max(Math.abs(Math.abs(u) - 17) - 3, -z) : Math.abs(len(u, z - 19) - 17) - 3, seam = .6 * smooth(.02, .1, Math.abs(((Math.atan2(z - 19, u) * 4) % 1 + 1) % 1 - .5));
    add(Math.max(ring, Math.abs(y + 25) - 2.4 - seam), "arch");
    add(box(u, y + 29, z - 4, 21, 6, 3.4, 1), "arch"); // the sill
    if (Math.abs(u) < 15) add(Math.max(z - 8 - 3.4 * noise(u * .42, y * .42) - 2 * (1 - (u / 15) ** 2), -y - 24, y - 6), "fire");
  }
  if (x > -48 && x < -14 && y > 0) { const u = x + 31, v = z - 46, r = len(u, v); // a round shield on the wall
    add(Math.max(len(u, v, (y - 17) * 1.0) - 13.4, r - 10.5, y - 12), r < 2.6 || r > 8.7 ? "brass" : "cloth"); add(egg(u, y - 3.6, v, 2.6, 2.4, 2.6), "brass"); }
  if (x > 20 && x < 70 && y > 0) { // tools on a rail
    add(box(x - 45, y - 9, z - 52, 21, 1.4, 1.8, .5), "wood");
    add(stick(x, y, z, [30, 7, 53], [30, 7, 33], 1.1), "wood"); add(box(x - 30, y - 7, z - 33, 4.8, 2.3, 2.6, .6), "iron");
    for (const s of [-1, 1]) { add(stick(x, y, z, [44 + s * 2.6, 7, 52], [44 - s * .4, 7, 38], .8), "iron"); add(stick(x, y, z, [44 - s * .4, 7, 38], [44 + s * 2.4, 7, 31], 1), "iron"); } // tongs
    add(box(x - 59, (y - 7) * 1.6, z - 39 + Math.abs(x - 59) * .0, 1.9 * smooth(24, 31, z) + .2, 1, 15, .3), "bright"); add(box(x - 59, y - 7, z - 50, 4.6, 1.6, 1, .5), "brass"); add(stick(x, y, z, [59, 7, 51], [59, 7, 56], 1), "cloth"); // a sword, its point down
  }
  if (x > 80 && x < 122) { // the stand with armour
    const u = x - 101, v = y + 8; add(tube(u, v, 9, [z - 1.4, 1.8], .6), "wood"); add(stick(x, y, z, [101, -8, 2], [101, -8, 20], 1.5), "wood");
    const t = clamp((z - 14) / 24), waist = mix(7.6, 10.8, smooth(.1, .8, t)), chest = egg(u, v, z - 27, waist, 7.4, 14.5), cut = z - 38.5;
    add(Math.max(chest, cut, 15.5 - z), Math.abs(z - 18) < 1.3 || (Math.abs(u) < .9 && v < 0) ? "brass" : "iron");
    for (const s of [-1, 1]) for (let i = 0; i < 3; i++) add(Math.max(egg(u - s * (10.6 + i * 1.1), v, z - 35.4 + i * 3, 5.4 - i * .5, 5.8, 3.9), -(z - 32 + i * 3)), i === 0 ? "brass" : "iron"); // plates of the shoulders
    for (let i = -2; i <= 2; i++) add(box(u - i * 3.7, v + 4.6 - Math.abs(i) * .9, z - 12.4, 2, 1, 3.8, .6), i & 1 ? "cloth" : "iron");
    const hz = z - 47; add(Math.max(egg(u, v, hz, 6.2, 6.6, 7.6), -hz - 5.6, -Math.max(Math.abs(hz + .6) - .9, v + 2, Math.abs(u) - 4.6)), Math.abs(u) < 1 && v < 0 || Math.abs(hz - 2.2) < .8 ? "brass" : "iron"); // the helmet with its slit
    add(stick(x, y, z, [101, -6, 54], [103, -2, 60], 1.2, 2.2), "cloth");
  }
  if (x > 114 && y < 8) { // a barrel with spare blades
    const u = x - 131, v = y + 14, r = 9.4 + 1.6 * (1 - ((z - 11) / 11) ** 2); add(Math.max(tube(u, v, r, [z - 11, 11.4], .4), -Math.max(len(u, v) - 7.6, 8 - z)), Math.abs(z - 4) < 1.1 || Math.abs(z - 18) < 1.1 ? "iron" : "wood");
    add(stick(x, y, z, [131, -14, 12], [124, -12, 37], .9), "wood"); add(stick(x, y, z, [131, -14, 12], [136, -12, 40], .8), "iron"); add(stick(x, y, z, [133, -12, 33], [138, -11, 31.6], .8), "brass"); add(stick(x, y, z, [136, -12, 40], [136.6, -12, 43], 1.5), "brass");
  }
  if (x > 46 && x < 88 && y < -24) { // ingots
    for (const [a, b, c] of [[60, -44, 0], [71, -44, 0], [65.5, -44, 5]]) add(box(x - a, y - b, z - c - 2.6, 4.8 - (z - c) * .28, 9, 2.4, .6), "bright");
  }
  if (x > -76 && x < -34 && y < -30) { // a bucket of coal
    const u = x + 54, v = y + 46, r = 6.6 + z * .16; add(Math.max(tube(u, v, r, [z - 6, 6.2], .3), -Math.max(len(u, v) - r + 1, 3 - z)), Math.abs(z - 10.8) < 1 ? "bright" : "iron"); add(egg(u, v, z - 9 - 1.4 * noise(x * .9, y * .9), 7.6, 7.6, 4.4), "coal");
  }
  return [d, m];
}

const L = (() => { const v = [-.5, -.5, .8], l = len(...v); return v.map(c => c / l); })(), FIRE = [-97, -33, 20], GLOW = [255, 138, 46];
const hitOf = (o, d, far) => { let t = 0; for (let i = 0; i < 110 && t < far; i++) { const s = scene(o[0] + d[0] * t, o[1] + d[1] * t, o[2] + d[2] * t); if (s[0] < .04) return [[o[0] + d[0] * t, o[1] + d[1] * t, o[2] + d[2] * t], s[1]]; t += s[0] * .78; } return null; };
const shadow = (p, d, far, k) => { let lit = 1, t = .8; for (let i = 0; i < 18 && t < far; i++) { const s = scene(p[0] + d[0] * t, p[1] + d[1] * t, p[2] + d[2] * t)[0]; lit = Math.min(lit, clamp(k * s / t + .1)); if (lit < .12) return 0; t += clamp(s, .9, 7); } return lit; };
function colour(sx, sy) {
  const h = hitOf([sx, sy * KY - KZ * 110, sy * KZ + KY * 110], [0, KZ, -KY], 260);
  if (!h) return [10, 8, 10];
  const [p, m] = h;
  if (m === "fire") { const v = clamp(.25 + .9 * (fbm(p[0] * .5, p[1] * .5) - .2) - Math.abs(p[0] + 100) * .012); return shadeOf([[40, 10, 8], [90, 20, 10], [150, 40, 12], [206, 74, 18], [240, 118, 28], [254, 166, 52], [255, 210, 104], [255, 240, 184]], v); }
  const e = .08, f = (a, b, c) => scene(p[0] + a, p[1] + b, p[2] + c)[0], n = [f(e, 0, 0) - f(-e, 0, 0), f(0, e, 0) - f(0, -e, 0), f(0, 0, e) - f(0, 0, -e)], l = len(...n) || 1;
  n.forEach((c, i) => n[i] = c / l);
  const s = p.map((c, i) => c + n[i] * .25), dir = Math.max(0, n[0] * L[0] + n[1] * L[1] + n[2] * L[2]), lit = dir > 0 ? dir * shadow(s, L, 50, 5) : 0;
  let open = 0; for (const t of [1.2, 3, 6]) open += clamp(f(n[0] * t, n[1] * t, n[2] * t) / t) / 3;
  const to = FIRE.map((c, i) => c - p[i]), far = len(...to), q = to.map(c => c / far), face = Math.max(0, n[0] * q[0] + n[1] * q[1] + n[2] * q[2] + .12);
  const inside = p[0] < -84 && p[0] > -116 && p[1] > -24 && p[2] < 34, warm = (inside ? 1.5 : face * 1.9 / (1 + (far / 46) ** 2) * (far < 9 ? 1 : .25 + .75 * shadow(s, q, far - 8, 4)));
  const [ramp, own] = MATERIAL[m](p), hv = [L[0], L[1] - KZ, L[2] + KY], hl = len(...hv), shine = (ramp === "iron" || ramp === "brass") ? Math.pow(Math.max(0, (n[0] * hv[0] + n[1] * hv[1] + n[2] * hv[2]) / hl), 22) * (.15 + lit) : 0;
  const v = (.12 + .2 * (.5 + .5 * n[2])) * (.25 + .75 * open) + .5 * lit + shine * .6, edge = 1 - .34 * smooth(70, 150, Math.abs(sx + 6)) * (sx > 0 ? 1 : .4);
  const base = shadeOf(RAMP[ramp], (v + own * (.35 + v)) * edge * 1.12), body = RAMP[ramp][5];
  return base.map((c, i) => c * (i === 2 ? .92 : 1) + body[i] * GLOW[i] / 255 * warm * (.75 + own * .6) * .62);
}

const N = 3;
for (let y = 0; y < SCENE_H; y++) for (let x = 0; x < W; x++) {
  const c = [0, 0, 0];
  for (let k = 0; k < N * N; k++) colour(x - W / 2 + (k % N + .5) / N, SCENE_H / 2 - y - (Math.floor(k / N) + .5) / N).forEach((v, i) => c[i] += Math.min(255, v) / (N * N));
  sheet[y * W + x] = { c };
}

// ---- four pictures of the flames in the mouth, 30 by 30
const HOT = [[120, 26, 12], [176, 48, 14], [222, 84, 18], [246, 130, 30], [255, 178, 58], [255, 220, 118], [255, 246, 204]];
for (let k = 0; k < 4; k++) for (let y = 0; y < 30; y++) for (let x = 0; x < 30; x++) {
  const u = (x + .5 - 15) / 13, v = (29.5 - y) / 27, a = k / 4 * Math.PI * 2, sway = Math.sin(v * 5 + a) * .12 * v;
  const tongue = [[-.55, .55, .3], [0, .98, .42], [.52, .66, .3]].reduce((s, [c, h, w], i) => { const top = h * (.86 + .14 * Math.sin(a + i * 2.1)), t = v / top; return t > 1 ? s : Math.max(s, (1 - Math.abs(u - c * (1 - v * .4) - sway) / (w * Math.pow(1 - t, .7) * (1 + t * .3))) * (1.15 - t * .7)); }, 0);
  const q = tongue - .12 + (noise(x * .35, y * .3 + k * 5) - .5) * .16;
  if (q > 0) sheet[(SCENE_H + 2 + y) * W + k * 32 + x] = { c: HOT[Math.min(6, Math.floor(q * 8.4))] };
}
// ---- five of the blow on the anvil: a flash with long thin points, then a ring of sparks, 48 by 34, from where it hits
for (let k = 0; k < 3; k++) for (let y = 0; y < 34; y++) for (let x = 0; x < 48; x++) {
  const u = (x + .5 - 24) / 22, v = (y + .5 - 20) / 15, r = len(u, v), a = Math.atan2(v, u), size = [.72, 1, .8][k];
  const long = .28 + .72 * Math.pow(Math.abs(Math.cos(a * 4 + k * .5)), 14) * (.6 + .4 * hash(Math.round(a * 4 / Math.PI), k)), q = k < 2 ? 1 - r / (long * size) : len(...[u * 22, v * 15].map((c, i) => c - [Math.cos, Math.sin][i](Math.round(a * 2.2) / 2.2) * (11 + 8 * hash(Math.round(a * 2.2), 5)) * [1, .7][i])) < 1.1 ? .5 : 0;
  if (q > 0) sheet[(SCENE_H + 1 + y) * W + 130 + k * 50 + x] = { c: HOT[clamp(Math.floor(2.4 + q * 6), 2, 6)] };
}

// ---- one set of colours; 0 is clear
const COLORS = 88, real = []; sheet.forEach((q, i) => q && real.push(i));
const buf = new P.Buf(real.length, 1); real.forEach((i, n) => buf.pset(n, 0, sheet[i].c.map(c => Math.round(clamp(c, 0, 255)))));
const cut = P.quantize(buf, COLORS), table = cut.palette.map(c => c.slice(0, 3)), where = new Map(table.map((c, i) => [P.col(c) >>> 0, i])), index = new Uint8Array(W * H);
real.forEach((i, n) => index[i] = 1 + where.get(cut.buf.px[n] >>> 0));
const show = new P.Buf(W, H); index.forEach((v, i) => v && show.pset(i % W, Math.floor(i / W), table[v - 1]));
fs.mkdirSync(OUT, { recursive: true }); P.save(P.sheet([{ buf: show, label: "forge", scale: 4 }], { cols: 1 }), OUT + "/forge.png");
const KEY = [...Array(92).keys()].map(i => String.fromCharCode(35 + i)).filter(c => c !== "\\" && c !== "?").join("");
fs.writeFileSync(OUT + "/forgeart.c", `/* forgeart.c - see forgeart.h. Written by tools/elements/forge.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/forgeart.h"

const uint8_t FORGEART_aColor[FORGEART_COLORS][3] = {
${table.map((c, i) => (i % 6 ? " " : "    ") + `{${c.join(", ")}},` + (i % 6 === 5 || i === table.length - 1 ? "\n" : "")).join("")}};

const char FORGEART_szKey[] = "${KEY.replace(/"/g, '\\"')}";

const char FORGEART_aPixel[FORGEART_H][FORGEART_W + 1] = {
${Array.from({ length: H }, (_, y) => '    "' + [...index.slice(y * W, y * W + W)].map(v => KEY[v]).join("") + '",').join("\n")}
};
`);
console.log(table.length, "colours");
