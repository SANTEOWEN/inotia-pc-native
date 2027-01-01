// The traps of the trials, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node traps.js <codixel folder> <out folder>
// An index for each pixel as in glyphs.js: 1..7 the ramp of the element, 8 the line around, 9..12 steel; 13, 14 dark holes
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const W = 256, H = 280, sheet = new Uint8Array(W * H), parts = [];
const clamp = (v, a = 0, b = .999) => Math.max(a, Math.min(b, v));
const ramp = (v, x, y, lo = 1, hi = 7) => lo + P.band(clamp(v), hi - lo + 1, x, y, .55);
const noise = (x, y) => { const s = Math.sin(x * 127.1 + y * 311.7) * 43758.5453; return s - Math.floor(s); };
const poly = (p, x, y) => { let c = false; for (let i = 0, j = p.length - 1; i < p.length; j = i++) { const [a, b] = p[i], [d, e] = p[j]; if ((b > y) !== (e > y) && x < (d - a) * (y - b) / (e - b) + a) c = !c; } return c; };
const seg = (a, b, x, y) => { const ux = b[0] - a[0], uy = b[1] - a[1], t = Math.max(0, Math.min(1, ((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy || 1))); return Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t); };
// f gets the middle of a pixel. line: a dark line around what it gives
const part = (x0, y0, w, h, f, line = false) => {
  const own = Array.from({ length: h }, (_, y) => Array.from({ length: w }, (_, x) => f(x + .5, y + .5, x, y) || 0));
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const near = [[1, 0], [-1, 0], [0, 1], [0, -1]].some(([a, b]) => (own[y + b] || [])[x + a]);
    sheet[(y0 + y) * W + x0 + x] = own[y][x] || (line && near ? 8 : 0);
  }
};
const named = (name, x, y, w, h, ox, oy, frames) => parts.push({ name, x, y, w, h, ox, oy, frames });

// ---- what comes out of the ground: four frames, 48 by 56, the place at 24, 48
const GROW = [.5, .9, 1, .72];
const flame = k => (x, y, i, j) => {
  let best = 0;
  for (const [cx, r, tall, ph] of [[24, 12.5, 45, 0], [14, 7, 27, 2], [34, 7, 30, 4], [24, 7.5, 31, 1]]) {
    const top = tall * GROW[k], h = (50 - y) / top;
    if (h < -.08 || h > 1) continue;
    const mid = cx + Math.sin(h * 5 + k * 1.9 + ph) * 3.4 * h, wide = r * Math.pow(1 - Math.max(h, 0), .62) * (1 + .2 * Math.sin(h * 13 - k * 2 + ph)) * (h < 0 ? 1 + h * 7 : 1);
    const d = Math.abs(x - mid) / wide;
    if (d > 1) continue;
    if (k === 3 && noise(i >> 1, (j >> 1) + 9) < .38 * h + .1) continue;
    best = Math.max(best, ramp(1.08 - d * .6 - h * .55, i, j, 2));
  }
  return best;
};
const SHARDS = [[24, 48, 42, 5.5, 0], [15, 49, 27, 4.6, -6], [33, 49, 30, 4.8, 6], [8, 50, 14, 3.4, -6], [40, 50, 16, 3.4, 6], [20, 52, 18, 4, -2], [29, 52.5, 16, 4, 3]];
const crystal = k => (x, y, i, j) => {
  let v = 0;
  for (const [cx, by, tall, r, lean] of SHARDS) {
    const t = tall * [.45, 1, 1, .9][k], tip = [cx + lean, by - t], a = [cx - r, by - t * .3], b = [cx + r, by - t * .3], c = [cx - r * .6, by + 1], d = [cx + r * .6, by + 1];
    if (!poly([tip, b, d, c, a], x, y)) continue;
    if (k === 3 && noise(i >> 1, j >> 1) < .3) { v = 0; continue; }
    const split = tip[0] + (cx - tip[0]) * (y - tip[1]) / (by - tip[1]), left = x < split - .2;
    const edge = Math.min(seg(tip, b, x, y), seg(b, d, x, y), seg(tip, a, x, y), seg(a, c, x, y));
    v = edge < .9 ? (left ? 6 : 1) : Math.abs(x - split) < .7 ? 7 : ramp(left ? .95 - (by - y < 6 ? .25 : 0) : .5 - (y - tip[1]) / t * .25, i, j, 2);
  }
  return v;
};
const BOLTS = [[[30, 0], [20, 13], [29, 19], [18, 33], [27, 36], [24, 49]], [[17, 0], [27, 11], [18, 20], [30, 30], [21, 36], [24, 49]], [[25, 0], [33, 12], [21, 17], [28, 31], [18, 34], [24, 49]], [[24, 0], [18, 15], [27, 21], [21, 34], [26, 38], [24, 49]]];
const bolt = k => (x, y, i, j) => {
  const p = BOLTS[k], way = (q, w) => { let d = 99; for (let n = 1; n < q.length; n++) d = Math.min(d, seg(q[n - 1], q[n], x, y) / w); return d; };
  const side = [[p[3], [p[3][0] + (k % 2 ? 9 : -9), p[3][1] + 6], [p[3][0] + (k % 2 ? 12 : -13), p[3][1] + 13]], [p[1], [p[1][0] + (k % 2 ? 8 : -8), p[1][1] + 8]]];
  const d = Math.min(way(p, k === 3 ? 1.9 : 3.4), way(side[0], 1.7), way(side[1], 1.5));
  if (d < .5) return 7;
  if (d < 1) return k === 3 && noise(i, j) < .35 ? 0 : ramp(1.2 - d, i, j, 4);
  const u = (x - 24) / 17, v = (y - 49) / 6, r = Math.hypot(u, v), ray = Math.abs(Math.cos(Math.atan2(v, u) * 4 + k));
  return r < .35 + .65 * ray * [.7, 1, .9, .5][k] ? ramp(1.05 - r * .9, i, j, 3) : 0;
};
const DROPS = Array.from({ length: 17 }, (_, n) => ({ a: -1.35 + 2.7 * n / 16, v: .6 + .4 * noise(n, 3), r: 1.5 + 2.2 * noise(n, 8) }));
const splash = k => (x, y, i, j) => {
  let v = 0;
  const u = (x - 24) / 19, w = (y - 49) / 6.5, r = Math.hypot(u, w), t = [.4, .75, 1, 1.25][k];
  if (r < [.6, .9, 1, .85][k]) v = Math.abs(r - t * .6) < .1 ? 6 : ramp(.55 - r * .3 + (noise(i >> 2, j >> 1) < .2 ? .25 : 0), i, j, 2, 6);
  const top = [24, 36, 26, 9][k], h = (50 - y) / top, dome = h > .72 ? Math.sqrt(Math.max(0, 1 - Math.pow((h - .72) / .28, 2))) : 1, wide = (k > 1 ? 4.5 : 7) * (1.2 - Math.min(h, .72) * .8) * dome + (h < .15 ? (.15 - h) * 30 : 0);
  if (h > 0 && h < 1 && Math.abs(x - 24) < wide) v = ramp(.95 - Math.abs(x - 22) / wide * .55 - h * .15, i, j, 2);
  for (const q of DROPS) {
    const px = 24 + Math.sin(q.a) * 23 * t * q.v, py = 48 - Math.cos(q.a) * 62 * t * q.v + 32 * t * t * (k === 3 ? 1 : .8), d = Math.hypot(x - px, y - py) / (q.r * (k === 3 ? .8 : 1.15));
    if (d < 1 && py < 52) v = x - px + y - py < -q.r * .5 ? 7 : d > .75 ? 2 : 5;
  }
  return v;
};
const twist = k => (x, y, i, j) => {
  const top = 48 * [.55, .95, 1, .8][k], h = (51 - y) / top;
  if (h < -.06 || h > 1) return 0;
  const mid = 24 + Math.sin(h * 4.2 + k * 1.6) * 3, wide = 5 + 14 * Math.pow(Math.max(h, 0), .85), d = (x - mid) / wide;
  if (Math.abs(d) > 1) return 0;
  const turn = h * 4.4 - Math.sqrt(1 - d * d) * .34 + d * .16 - k * .27, band = Math.abs(((turn % 1) + 1) % 1 - .5) * 2; // rings of wind, seen a little from above
  if (k === 3 && noise(i >> 1, j) < .35) return 0;
  if (band < .42) return Math.abs(d) < .86 && k < 3 ? ((i + j) % 2 === 0 ? 2 : 3) : 0;
  return ramp(.28 + (band - .42) * 1.1 - Math.abs(d + .25) * .25, i, j, 3);
};
[["FLAME", flame], ["CRYSTAL", crystal], ["BOLT", bolt], ["SPLASH", splash], ["TWIST", twist]].forEach(([name, f], n) => {
  for (let k = 0; k < 4; k++) part(k * 48, n * 56, 48, 56, f(k), name === "CRYSTAL" || name === "SPLASH");
  named(name, 0, n * 56, 48, 56, 24, 48, 4);
});

// ---- the warning on the ground: it fills from the middle, 48 by 30
for (let k = 0; k < 4; k++) part(192, k * 30, 48, 30, (x, y, i, j) => {
  const u = (x - 24) / 23.5, v = (y - 15) / 14.6, r = Math.hypot(u, v), a = Math.atan2(v, u);
  if (r > 1) return 0;
  if (r > .9) return k > 1 ? 7 : 6;
  if (r > .84) return 1;
  if (r > .7 && r < .8 && Math.abs(((a / Math.PI * 6 + k * .25) % 1 + 1) % 1 - .5) < .2) return 6; // signs around it
  const full = [.2, .38, .56, .74][k];
  if (r < full) return r > full - .08 ? 7 : (i + j) % 2 === 0 ? ramp(.35 + r * .6, i, j, 3, 6) : 0;
  return (i + j * 3) % 4 === 0 ? 3 : 0;
});
named("MARK", 192, 0, 48, 30, 24, 15, 4);

// ---- steel spikes: the plate with its holes, half out, out; 16 by 24, the place at 8, 16
const HOLES = [[4, 12], [12, 12], [8, 16], [4, 20], [12, 20]];
for (let k = 0; k < 3; k++) part(192 + k * 16, 120, 16, 24, (x, y, i, j) => {
  let v = 0;
  if (j > 7) {
    const e = Math.min(i, 15 - i, j - 8, 23 - j);
    v = e === 0 ? 8 : e === 1 ? (i === 1 || j === 9 ? 11 : 9) : noise(i >> 1, j >> 1) < .12 ? 9 : 10;
    for (const [a, b] of HOLES) { const d = Math.hypot(x - a, (y - b) * 1.3); if (d < 2.1) v = d < 1.4 ? 13 : 14; }
  }
  for (const [a, b] of HOLES) {
    const tall = [0, 5, 11][k], h = (b + .5 - y) / tall;
    if (tall === 0 || h < 0 || h > 1) continue;
    const d = (x - a) / (2.2 * (1 - h) + .35);
    if (Math.abs(d) < 1) v = d < -.25 ? 12 : d < .35 ? 11 : 9;
    else if (Math.abs(x - a) < 2.2 * (1 - h) + 1.2) v = 8;
  }
  return v;
});
named("SPIKES", 192, 120, 16, 24, 8, 16, 3);

// ---- the ball that rolls, 28 by 28, the place at 14, 23
for (let k = 0; k < 4; k++) part(192 + k % 2 * 28, 144 + (k >> 1) * 28, 28, 28, (x, y, i, j) => {
  const u = (x - 14) / 12.2, v = (y - 14) / 12.2, r = Math.hypot(u, v);
  if (r > 1) { // small flames around it
    const a = Math.atan2(v, u) + k * .8;
    return r < 1.13 && Math.cos(a * 7) > .45 ? 5 : 0;
  }
  const z = Math.sqrt(1 - r * r), a = k * Math.PI / 8, x3 = u * Math.cos(a) + z * Math.sin(a), lit = .5 - u * .32 - v * .5 + z * .12; // it turns
  const vein = Math.abs(Math.sin(x3 * 6.5 + Math.sin(v * 5) * 1.6));
  if (r > .9) return 8;
  return vein < .28 ? 7 : vein < .42 ? 6 : ramp(lit * .72, i, j, 1, 5);
});
named("BALL", 192, 144, 28, 28, 14, 23, 4);

const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)));
const REST = [[12, 8, 12], [52, 50, 62], [100, 100, 116], [156, 160, 174], [224, 228, 236], [14, 10, 16], [34, 30, 38]];
const show = r => { const b = new P.Buf(W, H); sheet.forEach((v, i) => b.pset(i % W, Math.floor(i / W), v === 0 ? [92, 110, 70] : v < 8 ? r[v - 1] : REST[v - 8])); return b; };
fs.mkdirSync(OUT, { recursive: true });
P.save(P.sheet([0, 1, 5].map(i => ({ buf: show(ramps[i]), label: "traps", scale: 2 })), { cols: 3 }), OUT + "/traps.png");
const line = y => '    "' + [...sheet.slice(y * W, y * W + W)].map(v => String.fromCharCode(97 + v)).join("") + '",';
fs.writeFileSync(OUT + "/trialtrapart.c", `/* trialtrapart.c - see trialtrapart.h. Written by tools/elements/traps.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/trialtrapart.h"

const TRIALTRAPART_PART TRIALTRAPART_aPart[TRIALTRAPART_COUNT] = {
${parts.map(p => `    [TRIALTRAPART_${p.name}] = {${p.x}, ${p.y}, ${p.w}, ${p.h}, ${p.ox}, ${p.oy}, ${p.frames}},`).join("\n")}
};

const char TRIALTRAPART_aPixel[TRIALTRAPART_H][TRIALTRAPART_W + 1] = {
${Array.from({ length: H }, (_, y) => line(y)).join("\n")}
};
`);
