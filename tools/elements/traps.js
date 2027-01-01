// The traps of the trials, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node traps.js <codixel folder> <out folder>
// An index for each pixel as in glyphs.js: 1..7 the ramp of the element, 8 the line around, 9..13 steel, 14 a dark hole, 15 a glint
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const W = 256, H = 240, sheet = new Uint8Array(W * H), parts = [];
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

// ---- the warning on the ground: it fills from the middle, 48 by 30
for (let k = 0; k < 4; k++) part(k * 48, 0, 48, 30, (x, y, i, j) => {
  const u = (x - 24) / 23.5, v = (y - 15) / 14.6, r = Math.hypot(u, v), a = Math.atan2(v, u);
  if (r > 1) return 0;
  if (r > .9) return k > 1 ? 7 : 6;
  if (r > .84) return 1;
  if (r > .7 && r < .8 && Math.abs(((a / Math.PI * 6 + k * .25) % 1 + 1) % 1 - .5) < .2) return 6; // signs around it
  const full = [.2, .38, .56, .74][k];
  if (r < full) return r > full - .08 ? 7 : (i + j) % 2 === 0 ? ramp(.35 + r * .6, i, j, 3, 6) : 0;
  return (i + j * 3) % 4 === 0 ? 3 : 0;
});
named("MARK", 0, 0, 48, 30, 24, 15, 4);


// ---- a hole in the ground, and the spike that comes out of it: 16 by 28, the hole at 8, 22
const hole = (x, y, cx, cy, rx = 5.6, ry = 3) => { const d = Math.hypot((x - cx) / rx, (y - cy) / ry); return d > 1 ? 0 : y < cy - ry * .35 || d > .8 && y < cy ? 8 : d > .78 ? 9 : 14; };
const spike = tall => (x, y, i, j) => {
  let v = hole(x, y, 8, 22);
  const h = (23.5 - y) / tall, wide = 4.9 * (1 - h) + .35;
  if (tall > 0 && h < 1) {
    const d = (x - 8) / wide, low = h < 0 ? Math.hypot((x - 8) / 4.9, (y - 23.5) / 1.6) < 1 : Math.abs(d) < 1;
    if (low) v = h > .8 ? 15 : d < -.62 ? 12 : d < -.12 ? 13 + (h > .25 && d > -.45 && d < -.2 ? 2 : 0) : d < .38 ? 11 : d < .72 ? 10 : 9;
    else if (h > 0 && Math.abs(x - 8) < wide + 1) v = v === 0 || h > .2 ? 8 : v;
  }
  return v;
};
[0, 2.2, 5.5, 11.5, 18, 17].forEach((t, k) => part(k * 16, 30, 16, 28, spike(t)));
// only its point is seen down in the hole
for (const [x, y, v] of [[7, 22, 13], [8, 22, 12], [7, 21, 15]]) sheet[(30 + y) * W + 16 + x] = v;
named("SPIKE", 0, 30, 16, 28, 8, 22, 6);

// ---- the same hole with the element in it: 16 by 44, the hole at 8, 38. An ember, a small flame, tall, then sparks
const JET = [[3, 2.2], [6, 3], [5, 3.6], [15, 4], [27, 4.6], [33, 4.8], [30, 4.4], [25, 3.4]];
JET.forEach(([tall, r], k) => part(k * 16, 58, 16, 44, (x, y, i, j) => {
  let v = hole(x, y, 8, 38);
  const h = (39.8 - y) / tall;
  if (h < -.05 || h > 1) return k > 2 && v === 14 ? 3 : v;
  const mid = 8 + Math.sin(h * 4.4 + k * 2.1) * 2.5 * h, wide = r * Math.pow(1 - Math.max(0, h), .7) * (1 + .18 * Math.sin(h * 12 - k * 2)) + .2, d = Math.abs(x - mid) / wide;
  if (d > 1) return k > 2 && v === 14 ? 3 : v;
  if (k > 5 && noise(i * 3 + k, j >> 1) < (k === 6 ? .55 * h + .1 : .35 + .6 * h)) return v;
  return ramp(1.12 - d * .45 - h * (k < 3 ? .5 : .72), i, j, 2);
}));
named("JET", 0, 58, 16, 44, 8, 38, 8);

// ---- the jaws: open, half, shut with the blow beside them, shut, half again; 36 by 32, the place at 18, 20
const jaws = (open, blow) => (x, y, i, j) => {
  let v = 0;
  const cx = 18, cy = 21, rx = 2.6 + 11.4 * open, ry = 1.8 + 5 * open, lift = (1 - open) * 9; // the two bows rise and meet
  const u = (x - cx) / rx, back = cy - lift - ry * Math.sqrt(Math.max(0, 1 - u * u)), front = cy - lift + ry * Math.sqrt(Math.max(0, 1 - u * u));
  if (open > .3) { // the plate in the middle and its springs
    const p = Math.hypot((x - cx) / 4.2, (y - cy) / 2.2);
    if (p < 1) v = p > .7 ? 9 : y < cy - .4 ? 12 : 11;
    else if (Math.abs(y - cy) < .9 && Math.abs(x - cx) < 16.5) v = 10;
  }
  const end = Math.hypot((Math.abs(x - cx) - 15) / 2.3, (y - cy) / 2); // the springs at both ends
  if (end < 1) v = end > .65 ? 9 : y < cy ? 13 : 11;
  if (open < .35) { // shut: two rows of teeth that bite
    const w = Math.abs(x - cx), h = (cy + 3 - y) / (19 - open * 16);
    if (h > 0 && h < 1 && w < 4.6 + open * 9 + Math.sin(h * 3.1) * 1.8) {
      const zig = Math.abs(((y / 4 + 100) % 1) - .5) * 4 - 1;
      v = h > .9 || h < .07 ? 10 : Math.abs(x - cx - zig) < .75 + open * 2 ? 8 : w > 4.4 + open * 7 ? (x < cx ? 12 : 9) : x < cx + zig ? (h > .5 ? 13 : 12) : h > .5 ? 11 : 10;
    }
  } else if (Math.abs(u) < 1) {
    const tooth = Math.abs(((x - cx) / 3.6 + 100.5) % 1 - .5) * 2, tall = 5.4 * (1 - Math.abs(u) * .25);
    for (const [line, lit] of [[back, 0], [front, 1]]) {
      if (Math.abs(y - line) < 1.35) v = y < line - .3 ? 12 + lit : lit ? 11 : 10;
      else if (y < line && line - y < tall * tooth) v = tooth > .55 && line - y > tall * .5 ? 15 : x % 3.6 < 1.8 ? 13 : 11;
    }
  }
  if (blow) for (const s of [-1, 1]) {
    const d = Math.hypot((x - cx - s * 7.5) / 8, (y - 12) / 9);
    if ((x - cx) * s > 8.6 && y < 15 && y > 3 && Math.abs(d - .84) < .17 - (15 - y) * .004) v = 15;
  }
  return v;
};
[[1, 0], [.55, 0], [.02, 1], [0, 0], [.55, 0]].forEach(([o, b], k) => part(k * 36, 102, 36, 32, jaws(o, b), true));
named("JAWS", 0, 102, 36, 32, 18, 20, 5);

// ---- the pit with rollers full of blades, 32 by 32, the place at 16, 16
for (let k = 0; k < 4; k++) part(k * 32, 134, 32, 32, (x, y, i, j) => {
  const e = Math.min(i, 31 - i, j, 31 - j), corner = Math.min(i, 31 - i) + Math.min(j, 31 - j);
  if (corner < 2) return 0;
  if (e === 0) return 8;
  if (e === 1) return j === 1 ? 12 : i === 1 ? 11 : j === 30 ? 9 : 10;
  if (e === 2 || j < 5) return j > 28 ? 9 : 8;
  const lane = (i - 3) % 7, r = (i - 3) / 7 | 0;
  if (i > 30 - 1 || lane === 6) return 14;
  const turn = ((j + (r % 2 ? 4 : 0) + k * 2 + lane * .9) % 8 + 8) % 8, shade = Math.abs(j - 16) > 10 ? 1 : 0; // the blades come towards us
  if (turn < 1) return lane > 3 ? 13 : 15;
  if (turn < 2.1) return 15 - shade * 2;
  if (turn < 3.6) return lane < 4 ? 13 - shade : 12 - shade;
  if (turn < 5.2) return lane < 3 ? 12 - shade : 11 - shade;
  return lane < 2 ? 10 : lane < 5 ? 9 : 8;
});
named("BLADES", 0, 134, 32, 32, 16, 16, 4);

// ---- the iron ball that rolls: spikes all around it, and the element glows between its plates; 32 by 32, the place at 16, 25
const SPINES = []; // places on the ball
for (const [lat, n, off] of [[-.95, 4, .3], [-.05, 6, 0], [.85, 4, .9]]) for (let q = 0; q < n; q++) SPINES.push([lat, (q / n) * Math.PI * 2 + off]);
for (let k = 0; k < 4; k++) part(128 + k * 32, 134, 32, 32, (x, y, i, j) => {
  const R = 11, u = (x - 16) / R, v = (y - 16) / R, r = Math.hypot(u, v), turn = k * Math.PI * 2 / 24;
  let out = 0, near = -2;
  for (const [lat, lon] of SPINES) {
    const a = lon + turn, nx = Math.cos(lat) * Math.sin(a), ny = Math.sin(lat), nz = Math.cos(lat) * Math.cos(a);
    if (nz < -.25) continue;
    const from = [16 + nx * R * .88, 16 + ny * R * .88], to = [16 + nx * (R + 4.6), 16 + ny * (R + 4.6)], dx = to[0] - from[0], dy = to[1] - from[1], l = Math.hypot(dx, dy);
    const t = l < .01 ? 0 : Math.max(0, Math.min(1, ((x - from[0]) * dx + (y - from[1]) * dy) / (l * l))), d = Math.hypot(x - from[0] - dx * t, y - from[1] - dy * t), wide = 2.15 * (1 - t) + .45;
    if (d < wide && nz > near && (r < 1 || nz > -.2)) { near = nz; const lit = -(x - from[0] - dx * t) - (y - from[1] - dy * t); out = t > .72 ? 15 : lit > .5 ? 13 : lit > -.8 ? 12 : 10; }
    else if (d < wide + .9 && nz > .1 && near < nz - .4 && r < .95) { near = nz - .01; out = 8; }
  }
  if (out) return out;
  if (r > 1) return 0;
  const z = Math.sqrt(1 - r * r), lat = Math.asin(Math.max(-1, Math.min(1, v))), lon = Math.atan2(u, z) - turn;
  const seam = Math.min(Math.abs(Math.sin(lon * 3.5)) * Math.cos(lat) * .8, Math.abs(Math.sin(lat * 2.2)));
  if (r < .93 && seam < .3) return seam < .14 ? 7 : 5;
  const lit = .46 - u * .42 - v * .52 + z * .1;
  return r > .93 ? 9 : 9 + P.band(clamp(lit * .85), 4, i, j, .4);
}, true);
named("BALL", 128, 134, 32, 32, 16, 25, 4);

// ---- the ram in a wall: 40 by 74, the foot of the wall at 20, 30. In the wall, and further and further out
const OUT_ = [0, 10, 26, 40, 40];
OUT_.forEach((far, k) => part(k * 40, 166, 40, 74, (x, y, i, j) => {
  const top = 7 + far, low = top + 25;
  let v = 0;
  if (y > 5 && y < 30 && x > 3 && x < 37) v = y < 7 || x < 5 || x > 35 ? 9 : 14; // where it comes from
  if (y > 8 && y < top + 2 && Math.abs(x - 20) < 5) v = Math.abs(x - 20) > 4 ? 8 : x < 18 ? 12 : x < 21.5 ? 11 : 9; // the beam
  if (y > 8 && y < top && Math.abs(x - 20) < 6 && (j - top + 400) % 9 < 2) v = x < 18 ? 13 : 10;
  if (y >= top && y < low && x > 4 && x < 36) { // the block
    const e = Math.min(i - 4, 35 - i, j - Math.floor(top), Math.floor(low) - 1 - j), a = i - 4, b = j - Math.floor(top);
    if (e === 0) v = 8;
    else if (b < 6) v = b === 1 ? 15 : b === 5 ? 9 : a === 1 ? 13 : 12 - (noise(i >> 1, j) < .14 ? 1 : 0); // its upper side
    else {
      v = b === 6 || a === 1 ? 12 : a === 30 || b > 22 ? 9 : noise((i >> 1) + 3, j) < .13 ? 10 : 11;
      if (Math.abs(b - 14.5) < 5) { // points that look at us
        const c = ((a + 1) % 8) - 3.5, w = (b - 9.5) / 9.5 * 3.4;
        if (a > 2 && a < 29) v = Math.abs(3.4 - Math.abs(c)) < .1 ? v : b < 11 ? (Math.abs(c) < 3 ? 13 : 9) : Math.abs(c) < 3.2 - (b - 11) * .36 ? (c < -.6 ? 15 : c < 1 ? 12 : 10) : 9;
      }
      if ((a === 3 || a === 28) && (b === 8 || b === 21)) v = 15;
    }
  }
  if (k === 3) for (const s of [-1, 1]) { // dust where it strikes
    for (const [px, py, pr] of [[13, 69, 3.6], [17, 66, 2.6], [18.4, 61, 1.4], [8, 71.5, 2.2]]) if (Math.hypot(x - 20 - s * px, (y - py) * 1.2) < pr) v = 15;
  }
  return v;
}));
named("RAM", 0, 166, 40, 74, 20, 30, 5);

const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)));
const REST = [[16, 14, 24], [44, 50, 76], [70, 78, 108], [98, 110, 144], [142, 154, 184], [188, 200, 220], [28, 30, 50], [250, 252, 255]];
const show = r => { const b = new P.Buf(W, H); sheet.forEach((v, i) => b.pset(i % W, Math.floor(i / W), v === 0 ? [92, 110, 70] : v < 8 ? r[v - 1] : REST[v - 8])); return b; };
fs.mkdirSync(OUT, { recursive: true });
P.save(P.sheet([0].map(i => ({ buf: show(ramps[i]), label: "traps", scale: 4 })), { cols: 1 }), OUT + "/traps.png");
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
