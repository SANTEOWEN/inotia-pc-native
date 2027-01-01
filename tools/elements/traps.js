// The traps of the trials, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node traps.js <codixel folder> <out folder>
// The things of the original look like small models of worn stone and dark iron, seen from above and lit from the left,
// with many shades and soft shadows. So these are models too: a ray for each of 16 points in a pixel, then one set of
// colours for all of them. Coordinates: x to the right, y away from us, z up; a pixel is one unit of x.
const [, , SKILL, OUT, ONLY] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const W = 520, H = 300, KY = .62, KZ = .7846; // how much of a length to the back and of a height one sees
const sheet = Array.from({ length: W * H }, () => null), parts = [];
const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v)), mix = (a, b, t) => a + (b - a) * t;
const smooth = (a, b, v) => { const t = clamp((v - a) / (b - a)); return t * t * (3 - 2 * t); };
const hash = (x, y, z) => { const s = Math.sin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453; return s - Math.floor(s); };
const noise = (x, y, z = 0) => {
  const a = Math.floor(x), b = Math.floor(y), c = Math.floor(z), f = t => t * t * (3 - 2 * t), u = f(x - a), v = f(y - b), w = f(z - c);
  const q = (i, j, k) => hash(a + i, b + j, c + k);
  return mix(mix(mix(q(0, 0, 0), q(1, 0, 0), u), mix(q(0, 1, 0), q(1, 1, 0), u), v), mix(mix(q(0, 0, 1), q(1, 0, 1), u), mix(q(0, 1, 1), q(1, 1, 1), u), v), w);
};
const fbm = (x, y, z = 0) => noise(x, y, z) * .55 + noise(x * 2.1 + 9, y * 2.1, z * 2.1) * .3 + noise(x * 4.3, y * 4.3 + 5, z * 4.3) * .15;

// ---- shapes: how far a point is from each
const len = Math.hypot;
const ball = (x, y, z, r) => len(x, y, z) - r;
const box = (x, y, z, a, b, c, r = 0) => { const q = [Math.abs(x) - a + r, Math.abs(y) - b + r, Math.abs(z) - c + r]; return len(Math.max(q[0], 0), Math.max(q[1], 0), Math.max(q[2], 0)) + Math.min(Math.max(...q), 0) - r; };
const tube = (a, r, l, half, round = 0) => { const u = len(a, r) - l + round, v = half + round; return Math.min(Math.max(u, v), 0) + len(Math.max(u, 0), Math.max(v, 0)) - round; }; // a, r: across; l: radius; half: |along| - half length
const cone = (x, y, z, r, h) => { // stands on z = 0
  const q = len(x, y), s = len(r, h); return Math.max((q * h + (z - h) * r) / s, -z); };
const stick = (p, a, b, ra, rb) => { const d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], q = [p[0] - a[0], p[1] - a[1], p[2] - a[2]], t = clamp((q[0] * d[0] + q[1] * d[1] + q[2] * d[2]) / (d[0] ** 2 + d[1] ** 2 + d[2] ** 2)); return len(q[0] - d[0] * t, q[1] - d[1] * t, q[2] - d[2] * t) - mix(ra, rb, t); };
const turn = (a, b, t) => [a * Math.cos(t) - b * Math.sin(t), a * Math.sin(t) + b * Math.cos(t)];

// ---- materials: a ramp from dark to light, after the things of the original
const RAMP = {
  iron: [[13, 11, 17], [26, 25, 33], [42, 42, 51], [63, 64, 73], [90, 91, 98], [126, 126, 128], [172, 170, 163], [226, 222, 206]],
  stone: [[28, 23, 23], [50, 42, 37], [76, 65, 54], [104, 91, 74], [134, 119, 97], [163, 148, 121], [192, 178, 148], [219, 208, 180]],
  earth: [[10, 8, 10], [20, 15, 15], [34, 25, 22], [50, 38, 31], [68, 52, 41], [84, 66, 52], [100, 80, 62], [116, 94, 74]],
  wood: [[24, 15, 13], [42, 26, 19], [64, 40, 26], [88, 57, 35], [113, 76, 46], [138, 98, 62], [164, 123, 82], [188, 150, 106]],
  rust: [[24, 13, 12], [44, 23, 17], [70, 37, 24], [98, 54, 32], [124, 74, 44], [146, 95, 60], [168, 120, 82], [190, 148, 110]],
};
const shadeOf = (ramp, v) => { const q = clamp(v, 0, .999) * 7, i = Math.floor(q); return ramp[i].map((c, k) => mix(c, ramp[i + 1][k], q - i)); };
const L = (() => { const v = [-.55, -.22, .8], l = len(...v); return v.map(c => c / l); })();
const EYE = [0, -KZ, KY]; // from the thing to us

// scene(p) gives [distance, material]. "ground" is not drawn, it only takes shadows;
// a third value is the distance without it
function trace(scene, wall) {
  const hit = (o, d, far) => { let t = 0; for (let i = 0; i < 90 && t < far; i++) { const q = [o[0] + d[0] * t, o[1] + d[1] * t, o[2] + d[2] * t], s = scene(q); if (s[0] < .02) return [q, s[1]]; t += s[0] * .8; } return null; };
  return (sx, sy) => { // sx, sy on the picture, sy up, the place at 0, 0
    const o = [sx, sy * KY + EYE[1] * 90, sy * KZ + EYE[2] * 90], h = hit(o, [0, KZ, -KY], 190);
    if (!h) return null;
    const [p, m] = h, e = .06, f = (a, b, c) => scene([p[0] + a, p[1] + b, p[2] + c])[0], n = [f(e, 0, 0) - f(-e, 0, 0), f(0, e, 0) - f(0, -e, 0), f(0, 0, e) - f(0, 0, -e)], l = len(...n) || 1;
    n.forEach((c, i) => n[i] = c / l);
    let lit = 1, t = .5; // how much light gets there
    for (let i = 0; i < 26 && t < 46; i++) { const s = scene([p[0] + n[0] * .1 + L[0] * t, p[1] + n[1] * .1 + L[1] * t, p[2] + n[2] * .1 + L[2] * t])[0]; lit = Math.min(lit, clamp(.5 + 5 * s / t)); if (lit < .02) break; t += Math.max(.35, s * .8); }
    let open = 0; for (const s of [1, 2.4, 4.6]) { const q = scene([p[0] + n[0] * s, p[1] + n[1] * s, p[2] + n[2] * s]); open += clamp((m === "ground" && q[2] !== undefined ? q[2] : q[0]) / s) / 3; }
    if (m === "ground") return { a: clamp(.58 * (1 - lit) + .5 * (1 - open)) };
    const diff = Math.max(0, n[0] * L[0] + n[1] * L[1] + n[2] * L[2]) * lit, sky = .5 + .5 * n[2], face = Math.max(0, n[1] * EYE[1] + n[2] * EYE[2]);
    const hv = [L[0] + EYE[0], L[1] + EYE[1], L[2] + EYE[2]], hl = len(...hv), sp = Math.max(0, (n[0] * hv[0] + n[1] * hv[1] + n[2] * hv[2]) / hl);
    return { p, n, m, v: (.1 + .22 * sky + .14 * face) * (.3 + .7 * open) + .56 * diff, s: Math.pow(sp, 24) * lit, open };
  };
}
const MATERIAL = {
  iron: q => { const r = fbm(q.p[0] * .5 + 3, q.p[1] * .5, q.p[2] * .45), c = shadeOf(RAMP.iron, q.v * .86 + q.s * .5 + (r - .5) * .14); const k = smooth(.56, .7, r) * .55; return shadeOf(RAMP.rust, q.v * .85).map((a, i) => mix(c[i], a, k)); },
  edge: q => shadeOf(RAMP.iron, q.v * .95 + q.s * .6 + .24),
  stone: q => shadeOf(RAMP.stone, q.v * .92 + (fbm(q.p[0] * .42, q.p[1] * .42 + 7, q.p[2] * .42) - .5) * .42 - .03),
  earth: q => shadeOf(RAMP.earth, q.v * .8 * smooth(-9, 1, q.p[2])),
  deep: q => shadeOf(RAMP.earth, q.v * .2),
  wood: q => shadeOf(RAMP.wood, q.v * .9 + (noise(q.p[0] * 1.3, q.p[1] * .13, q.p[2] * 1.3) - .5) * .34),
};

// ---- a picture. f(sx, sy) gives null, { a } a shadow, { p, m.. } or { glow: 0..1 } in the colour of the element
const N = 4;
function draw(x0, y0, w, h, ox, oy, f, over) {
  const own = [];
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    let n = 0, a = 0, g = 0, gv = 0; const c = [0, 0, 0];
    for (let k = 0; k < N * N; k++) {
      const q = f(x - ox + (k % N + .5) / N - .5, oy - y - (Math.floor(k / N) + .5) / N + .5);
      if (!q) continue;
      if (q.glow !== undefined) { g++; gv += q.glow; } else if (q.m) { const m = MATERIAL[q.m](q); n++; c[0] += m[0]; c[1] += m[1]; c[2] += m[2]; } else a += q.a;
    }
    const all = N * N;
    own.push(g > all * .45 ? { e: clamp(gv / g), k: 2 } : n + g > all * .46 && n ? { c: c.map(v => v / n) } : a + n * .6 > all * .09 ? { s: clamp((a + n * .6) / all) } : null);
  }
  const at = (x, y) => x < 0 || y < 0 || x >= w || y >= h ? null : own[y * w + x], solid = q => q && (q.c || q.e !== undefined);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    let q = at(x, y);
    if (q && q.c) { // the edge is a darker shade of the thing itself, more so where the light does not come from
      const low = !solid(at(x + 1, y)) || !solid(at(x, y + 1)), high = !solid(at(x - 1, y)) || !solid(at(x, y - 1)), k = low ? .5 : high ? .28 : 0;
      q = { c: q.c.map((v, i) => mix(v, [20, 15, 19][i], k)) };
    }
    sheet[(y0 + y) * W + x0 + x] = over && over(x - ox, oy - y, q) || q;
  }
}
const named = (name, x, y, w, h, ox, oy, frames) => parts.push({ name, x, y, w, h, ox, oy, frames });
const want = name => !ONLY || ONLY.split(",").includes(name);

// ---- a hole with a rim of worn stones, and the spike in it; 22 by 38, the hole at 11, 30. Two of them, each with six frames
const RIM = (p, seed, r, thick) => {
  const a = Math.atan2(p[1], p[0]) + seed, s = Math.abs(Math.sin(a * 3.5 + .5 * Math.sin(a * 2 + seed))), t = thick * (.45 + .62 * Math.sqrt(s)) * (.55 + .9 * noise(a * 1.9 + 20, seed));
  return (len(len(p[0], p[1]) - r, p[2] * 1.15 + .1) - t) * .8;
};
const spikeScene = (tall, seed, lean) => p => {
  const r = len(p[0], p[1]), pit = r - 4.5; let d = Math.max(p[2], -pit), m = r > 4.9 || p[2] > -.05 && r > 4.5 ? "ground" : "earth";
  if (p[2] < -7) { const e = p[2] + 9; if (e < d) { d = e; m = "deep"; } }
  const rim = RIM(p, seed, 5.3, 1.85); if (rim < d) { d = rim; m = "stone"; }
  if (tall > -6) {
    const z = p[2] + 8, h = tall + 8, x = p[0] - lean * z * .05, y = p[1], [u, v] = turn(x, y, .62 + seed), wide = 4.1 * Math.pow(clamp(1 - z / h), .78) + .15;
    const s = Math.max((Math.max(Math.abs(u) + Math.abs(v) * .55, Math.abs(v) + Math.abs(u) * .55) - wide) * .78, z - h, -z); // four edges, hollow between them
    if (s < d) { d = s; m = z > h - 9 || Math.min(Math.abs(u), Math.abs(v)) < .55 ? "edge" : "iron"; }
  }
  return [d, m];
};
if (want("SPIKE")) [[1.3, .5], [4.1, -.7]].forEach(([seed, lean], n) => [-9, .5, 5, 14, 25, 23.5].forEach((t, k) => draw((n * 6 + k) * 22, 0, 22, 38, 11, 30, trace(spikeScene(t, seed, lean)))));
named("SPIKE", 0, 0, 22, 38, 11, 30, 12);

// ---- the jaws, 46 by 40, the place at 21, 24: open, half, shut, half again
const jawScene = open => p => {
  let d = p[2], m = "ground";
  const put = (s, what) => { if (s < d) { d = s; m = what; } };
  for (const side of [-1, 1]) { // a bow on each side, it turns around the line between the springs
    const up = (1 - open) * 1.5 + .1, y = p[1] * side, z = p[2] - 1.5, c = Math.cos(up), s = Math.sin(up), v = y * c + z * s, w = -y * s + z * c, a = Math.atan2(v, p[0]);
    const bow = len(len(p[0], v * 1.1) - 12, w * .8) - 1.5;
    if (v > -1.2) put(Math.max(bow, -v - .5) * .85, "iron");
    const step = Math.PI / 9, k = clamp(Math.round(a / step - .5), 0, 8), b = (k + .5) * step; // teeth
    const tx = p[0] - 12 * Math.cos(b), tv = v - 10.9 * Math.sin(b);
    if (v > -2) put(cone(tx, tv, w - .3, 1.9, 6.4) * .85, w > 2.2 ? "edge" : "iron");
  }
  put(tube(p[0], p[1], 3.6, Math.abs(p[2] - 1.6) - .25, .2), "iron"); // the plate
  put(box(p[0], p[1], p[2] - .8, 12, .8, .5, .3), "iron");
  const sx = Math.abs(p[0]) - 14.2; put(box(sx, p[1], p[2] - 1.4 - .6 * Math.cos(sx), 3.2, 2.1, .7, .5), "iron"); put(tube(sx + 2, p[2] - 2, 1.5, Math.abs(p[1]) - 2.8, .4), "edge"); // springs
  for (let i = 0; i < 4; i++) { const cx = p[0] - 18.6 - i * 2, cy = p[1] + 2 + i * 1.9 - (i & 1) * .8; put(len(len(cx, cy * 1.1) - 1.15, p[2] - .6) - .5, "iron"); } // and a chain
  return [d, m];
};
if (want("JAWS")) [1, .5, .02, .5].forEach((o, k) => draw(k * 50, 38, 50, 40, 20, 24, trace(jawScene(o))));
named("JAWS", 0, 38, 50, 40, 20, 24, 4);

// ---- the pit: three rollers with teeth in a frame of stones; 42 by 42, the place at 21, 21. Six frames until a tooth is where the one before it was
const pitScene = k => p => {
  const x = p[0], y = p[1], z = p[2], hole = box(x, y, 0, 13.6, 20.5, 99, 2.5);
  let d = Math.max(z, -hole), m = hole > .3 ? "ground" : "earth";
  const put = (s, what) => { if (s < d) { d = s; m = what; } };
  put(z + 11, "deep");
  const flat = box(x, y, 0, 17.8, 25.4, 99, 6), ring = Math.max(flat, Math.abs(z + .2) - 1.9, len(Math.max(flat + 1.2, 0), Math.max(z - .6, 0)) - 1.2, -box(x, y, 0, 13.3, 20.2, 99, 2)); // the frame, and the joints between its stones
  if (ring < 2) {
    const long = Math.abs(x) / 17.6 > Math.abs(y) / 25, run = long ? y / 8.4 + (x > 0 ? .4 : 0) : x / 9 + (y > 0 ? .5 : 0), cut = Math.abs(run - Math.round(run)) * 8.4, id = Math.round(run + .5) * 3 + (long ? x > 0 ? 11 : 23 : y > 0 ? 37 : 51);
    put((ring + .9 * smooth(.9, 0, cut) + 2 * (fbm(x * .3, y * .3, 3) - .45) + .8 * hash(id, 1, 2) - .3) * .7, "stone");
  } else put(ring * .8, "stone");
  for (const c of [-10.2, 10.2]) {
    const v = y - c, w = z + 3.5, r = len(v, w);
    put(tube(v, w, 4.6, Math.abs(x) - 13, .4) * .9, "wood");
    put(tube(v, w, 5.1, Math.abs(Math.abs(x) - 12) - .9, .3) * .9, "iron");
    if (r < 12.5) {
      const col = clamp(Math.round(x / 6.2 - .5), -2, 1) + .5, step = Math.PI * 2 / 5, a = Math.atan2(w, v) + (k / 6) * step + (col + .5) * step * .5 + c, b = a - Math.round(a / step) * step, t = r * Math.sin(b), q = r * Math.cos(b) - 4.2;
      put(Math.max(box((x - col * 6.2), t - Math.max(0, q) * .25, q, 2.7 * clamp(1.05 - q / 7.5, .05, 1), .9 * clamp(1.2 - q / 8, .2, 1), 7), -q) * .55, q > 3.2 || Math.abs(x - col * 6.2) > 1.7 ? "edge" : "iron"); // a blade, bent a little
    } else put(r - 12, "iron");
  }
  return [d, m];
};
if (want("BLADES")) for (let k = 0; k < 6; k++) draw(200 + k * 42, 38, 42, 42, 21, 21, trace(pitScene(k)));
named("BLADES", 200, 38, 42, 42, 21, 21, 6);

// ---- the iron ball, 40 by 42, the place at 18, 31: five frames across, five to us. Points as on an icosahedron, one of them on its axle
const POINTS = [[1, 0, 0], [-1, 0, 0]]; for (let i = 0; i < 5; i++) for (const s of [1, -1]) { const a = i * Math.PI * 2 / 5 + (s < 0 ? Math.PI / 5 : 0), c = s / Math.sqrt(5), r = Math.sqrt(1 - c * c); POINTS.push([c, r * Math.cos(a), r * Math.sin(a)]); }
const ballScene = (k, down) => p => {
  const R = 9.6, z = p[2] - 11.5; let d = p[2], m = "ground";
  const a = down ? p[0] : p[1], b = down ? p[1] : -p[0], near = len(p[0], p[1], z);
  if (near > 18) return near - 16 < d ? [near - 16, "iron"] : [d, m];
  const [u, v] = turn(b, z, k * Math.PI * 2 / 25); // around its axle a
  const seam = Math.min(Math.abs(Math.sin(Math.atan2(v, u) * 2.5 + .6 * Math.sin(a * .5))) * near * .32, Math.abs(Math.abs(a) - 4.2 + .7 * Math.sin(Math.atan2(v, u) * 5)) * 1); // cracks between the plates
  const body = (near - R + .9 * smooth(.8, .1, seam)) * .8;
  if (body < d) { d = body; m = seam < .62 ? "glow" : "iron"; }
  for (const q of POINTS) {
    const t = a * q[0] + u * q[1] + v * q[2]; if (t < 4) continue;
    const s = Math.sqrt(Math.max(0, near * near - t * t)), base = Math.max(s - 2.9, Math.abs(t - R - .1) - .7), c = Math.max((s * 7 + (t - R - 6.6) * 2.1) / len(7, 2.1), R - 2 - t);
    if (base < d) { d = base; m = "iron"; } if (c < d) { d = c; m = t > R + 3.4 ? "edge" : "iron"; }
  }
  return [d, m];
};
const glowing = f => (x, y) => { const q = f(x, y); return q && q.m === "glow" ? { glow: .35 + q.v * .9 } : q; };
if (want("BALL")) for (let k = 0; k < 10; k++) draw(k * 42, 80, 42, 42, 18, 31, glowing(trace(ballScene(k % 5, k > 4))));
named("BALL", 0, 80, 42, 42, 18, 31, 10);

// ---- the ram: an iron head on a beam that comes out of a hole in the wall; 56 by 82, the foot of the wall at 24, 32
const ramScene = out => p => {
  const x = p[0], y = p[1], z = p[2] - 17, r = len(x, z), a = Math.atan2(z, x);
  let d = Math.min(p[2], Math.max(-y, 10.4 - r) * .9), m = "ground", own = 99; // the ground, and the wall with its hole
  const put = (s, what) => { own = Math.min(own, s); if (s < d) { d = s; m = what; } };
  if (y > .3 && r < 10.6) m = "earth";
  put(18 - y, "deep");
  const s = Math.abs(Math.sin(a * 5 + .4 * Math.sin(a * 3))), ring = len(r - 12.2, y * .9 - .4) - 2.2 * (.68 + .42 * Math.sqrt(s)) * (.9 + .25 * noise(a * 2 + 9, 1)); // stones around it
  put(ring * .75, "stone");
  const f = y + out; // from its front
  put(tube(x, z, 6.2 + .25 * Math.cos(a * 9), Math.abs(f - 50) - 46, .3) * .85, "wood");
  for (let i = 0; i < 6; i++) put(tube(x, z, 7.3, Math.abs(f - 17 - i * 12) - 1.1, .4), "iron");
  put(tube(x, z, 9.9, Math.abs(f - 5.5) - 5.5, 1.8), "iron"); put(tube(x, z, 10.5, Math.abs(f - 8.6) - 1.3, .5), "edge");
  put(len(x, z, (f + .2) * 1.5) - 4.4, "iron"); // a boss with a point, and six more around it
  const sp = (u, w, rr, h) => { const q = len(u, w); return Math.max((q * h + (-f - h) * rr) / len(rr, h), f - 1.5); };
  put(sp(x, z, 2.5, 8.5) * .9, -f > 4 ? "edge" : "iron");
  const b = Math.round((a - .52) / (Math.PI / 3)) * Math.PI / 3 + .52; put(sp(x - 7 * Math.cos(b), z - 7 * Math.sin(b), 1.9, 4.6) * .9, -f > 1.9 ? "edge" : "iron");
  return [d, m, own];
};
if (want("RAM")) [2, 20, 46, 62].forEach((o, k) => draw(k * 56, 122, 56, 84, 24, 34, trace(ramScene(o))));
named("RAM", 0, 122, 56, 84, 24, 34, 4);

// ---- what comes out of a hole: 28 by 56, the hole at 14, 50. Two of embers, six that go round, two that go out
const fire = (x, y, k) => {
  const big = [.16, .24, 1, 1, 1, 1, 1, 1, .8, .5][k], tall = 38 * big, h = y / tall, t = k < 2 ? k * 2 : k - 2;
  if (h < -.1 || h > 1.25) return 0;
  const sway = Math.sin(h * 3.6 - t * Math.PI / 3) * 2.6 * h, wide = (3.1 + 3.4 * Math.sqrt(big)) * (h < .2 ? .62 + 1.9 * h : 1.1 - .78 * (h - .05)), d = (x - sway) / wide;
  const n = P.loopNoise(x * .2 + 3, y * .1 - 0, t, 6, 1), up = fbm(x * .26, y * .11 - t * .9 + 40, k < 2 ? 1 : 4);
  let v = 1.22 - Math.abs(d) ** 1.7 - h * .62 + (up - .5) * 1.5 * (.3 + h) + (n ? (n - .5) * .35 : 0) + (h < 0 ? h * 9 : 0);
  if (k > 7) v -= (k - 7) * .24 + (fbm(x * .5, y * .4, k) > .5 ? .3 : 0) * h * 2;
  return v;
};
if (want("JET")) for (let k = 0; k < 10; k++) for (let y = 0; y < 56; y++) for (let x = 0; x < 28; x++) {
  let v = 0; for (let i = 0; i < 9; i++) v += fire(x - 14 + (i % 3 - 1) / 3, 50 - y + (Math.floor(i / 3) - 1) / 3, k) / 9;
  const halo = clamp(1 - len((x - 14) / 13, (y - 46 + [1, 2, 8, 8, 8, 8, 8, 8, 6, 3][k]) / [6, 8, 21, 21, 21, 21, 21, 21, 16, 11][k]));
  sheet[(206 + y) * W + k * 28 + x] = v > .34 ? { e: clamp((v - .1) / .95), k: 2 } : v > .1 ? { e: clamp(.3 + v * .6), k: 1 } : halo > .08 ? { e: halo * halo * 1.1, k: 0 } : null;
}
named("JET", 0, 206, 28, 56, 14, 50, 10);

// ---- the warning: a thin ring with signs in it that fills with light; 60 by 38, the place at 30, 19
if (want("MARK")) for (let k = 0; k < 8; k++) for (let y = 0; y < 38; y++) for (let x = 0; x < 60; x++) {
  const sum = [0, 0];
  for (let i = 0; i < 16; i++) {
    const u = (x - 30 + (i % 4 + .5) / 4) / 28, v = (y - 19 + ((i >> 2) + .5) / 4) / 17.4, r = len(u, v), a = Math.atan2(v, u) + k * .07;
    const sign = ((a / Math.PI * 6) % 1 + 1) % 1, full = .12 + .64 * k / 7;
    const line = Math.abs(r - .96) < .032 || Math.abs(r - .76) < .02 || r > .79 && r < .92 && (Math.abs(sign - .5) < .05 || Math.abs(sign - .5) < .16 && Math.abs(r - .855) < .022) || Math.abs(r - full) < .026;
    if (line) sum[0]++;
    if (r < full) sum[1] += .35 + .65 * (r / full) ** 2; else if (r < .97) sum[1] += .22 + (r > .76 ? .12 : 0);
  }
  const l = sum[0] / 16, g = sum[1] / 16;
  const q = l > .55 ? { e: k > 5 ? 1 : .82, k: 2 } : l > .2 ? { e: .72, k: 1 } : g > .1 ? { e: clamp(g * 1.1), k: 0 } : null;
  sheet[((k < 4 ? 262 : 206) + y) * W + (k < 4 ? k * 60 : 280 + (k - 4) * 60) + x] = q;
}
named("MARK", 0, 262, 60, 38, 30, 19, 4); named("MARK2", 280, 206, 60, 38, 30, 19, 4);

// ---- one set of colours. 1..7 the element, 8..14 half of it, 15..21 more and more light of it over the ground, 22..25 shadow, then the rest
const COLORS = 64, FIRST = 26, real = []; sheet.forEach((q, i) => q && q.c && real.push(i));
const buf = new P.Buf(real.length, 1); real.forEach((i, n) => buf.pset(n, 0, sheet[i].c.map(Math.round)));
const cut = P.quantize(buf, COLORS), table = cut.palette.map(c => c.slice(0, 3)), where = new Map(table.map((c, i) => [P.col(c) >>> 0, i]));
const index = new Uint8Array(W * H);
real.forEach((i, n) => index[i] = FIRST + where.get(cut.buf.px[n] >>> 0));
sheet.forEach((q, i) => { if (q && q.e !== undefined) index[i] = [15, 8, 1][q.k] + Math.round(clamp(q.e) * 6); else if (q && q.s !== undefined) index[i] = q.s < .1 ? 0 : 22 + Math.min(3, Math.floor((q.s - .1) / .14)); });

// ---- to look at: on three grounds
const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)));
const SHADE = [.16, .3, .44, .58];
const over = (v, r, c) => v === 0 ? c : v < 8 ? r[v - 1] : v < 15 ? c.map((a, i) => mix(a, r[v - 8][i], .55)) : v < 22 ? c.map((a, i) => Math.min(255, a + r[3][i] * (v - 14) * .07)) : v < 26 ? c.map(a => a * (1 - SHADE[v - 22])) : table[v - 26];
const show = (r, c) => { const b = new P.Buf(W, H); index.forEach((v, i) => { const x = i % W, y = Math.floor(i / W), n = .88 + .24 * fbm(x * .2, y * .3); b.pset(x, y, over(v, r, c.map(a => a * n)).map(Math.round)); }); return b; };
fs.mkdirSync(OUT, { recursive: true });
P.save(P.sheet([[0, [150, 132, 78]]].map(([i, c]) => ({ buf: show(ramps[i], c), label: "traps", scale: 3 })), { cols: 1 }), OUT + "/traps.png");
console.log(table.length, "colours", real.length);
const KEY = [...Array(92).keys()].map(i => String.fromCharCode(35 + i)).filter(c => c !== "\\" && c !== "?").join("");
const line = y => '    "' + [...index.slice(y * W, y * W + W)].map(v => KEY[v]).join("") + '",';
fs.writeFileSync(OUT + "/trialtrapart.c", `/* trialtrapart.c - see trialtrapart.h. Written by tools/elements/traps.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/trialtrapart.h"

const TRIALTRAPART_PART TRIALTRAPART_aPart[TRIALTRAPART_COUNT] = {
${parts.map(p => `    [TRIALTRAPART_${p.name}] = {${p.x}, ${p.y}, ${p.w}, ${p.h}, ${p.ox}, ${p.oy}, ${p.frames}},`).join("\n")}
};

const uint8_t TRIALTRAPART_aColor[TRIALTRAPART_COLORS][3] = {
${table.map((c, i) => (i % 6 ? " " : "    ") + `{${c.join(", ")}},` + (i % 6 === 5 || i === table.length - 1 ? "\n" : "")).join("")}};

const char TRIALTRAPART_szKey[] = "${KEY.replace(/"/g, '\\"')}";

const char TRIALTRAPART_aPixel[TRIALTRAPART_H][TRIALTRAPART_W + 1] = {
${Array.from({ length: H }, (_, y) => line(y)).join("\n")}
};
`);
