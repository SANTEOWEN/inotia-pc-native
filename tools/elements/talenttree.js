// The pieces of the talent trees, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node talenttree.js <codixel folder> <out folder>
// An index for each pixel as in glyphs.js: 1..7 the ramp of the element, 8 the line around, 9..12 steel, 13..15 gold; 16, 17 a dark ground
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const SIZE = 128, sheet = new Uint8Array(SIZE * SIZE), parts = [];
const octagon = (x, y) => Math.max(Math.abs(x), Math.abs(y), (Math.abs(x) + Math.abs(y)) * Math.SQRT1_2);
const diamond = (x, y) => Math.abs(x) + Math.abs(y);
const pick = (ramp, v, x, y) => ramp[P.band(Math.max(0, Math.min(.999, v)), ramp.length, x, y, .5)];
// f gets the middle of a pixel, from the middle of the piece
const part = (name, x0, y0, w, h, f) => {
  parts.push({ name, x: x0, y: y0, w, h });
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) sheet[(y0 + y) * SIZE + x0 + x] = f(x + .5 - w / 2, y + .5 - h / 2, x, y) || 0;
};

// ---- the places of the talents: learned, open, closed
const STATES = [
  { name: "LEARNED", rim: [5, 6, 7, 7], ground: [1, 1, 2, 3], stud: 7 },
  { name: "OPEN", rim: [13, 14, 15, 15], ground: [1, 1, 2], stud: 15 },
  { name: "CLOSED", rim: [9, 9, 10, 10], ground: [16, 16, 17], stud: 10 },
];
const place = (s, r, large) => (x, y, i, j) => {
  const d = octagon(x, y), lit = .5 - (x * .45 + y * .9) / r * .5;
  if (d > r) return 0;
  if (large) { // a stud on each side
    const s1 = Math.min(diamond(x, Math.abs(y) - r + 2.5), diamond(Math.abs(x) - r + 2.5, y));
    if (s1 < 2.4) return s.stud;
    if (s1 < 3.6) return 8;
  }
  if (d > r - 1.1) return 8;
  if (d > r - 3.1) return pick(s.rim, lit, i, j);
  if (d > r - 4.1) return 8;
  if (large && d > r - 5.1) return s.rim[0];
  const ray = .5 + .5 * Math.cos(Math.atan2(y, x) * 8);
  return pick(s.ground, 1.02 - Math.hypot(x, y) / r * .95 - ray * .12, i, j);
};
STATES.forEach((s, i) => part("PLACE_" + s.name, i * 33, 0, 32, 32, place(s, 16, false)));
STATES.forEach((s, i) => part("LARGE_" + s.name, i * 43, 33, 42, 42, place(s, 21, true)));

// ---- small ones
const gem = ramp => (x, y) => { const d = diamond(x, y); return d > 4.6 ? 0 : d > 3.2 ? 8 : x + y < 0 ? ramp[1] : ramp[0]; };
part("GEM_LIT", 99, 0, 9, 9, gem([6, 7]));
part("GEM_FULL", 99, 10, 9, 9, gem([14, 15]));
part("GEM_EMPTY", 99, 20, 9, 9, gem([16, 9]));
part("BRACKET", 109, 0, 12, 12, (x, y, i, j) => { // of the chosen one; the others are turned
  const d = Math.min(i, j), far = Math.max(i, j);
  return far > 10 && d < 4 ? (d < 4 ? 8 : 0) : d === 0 || d === 3 ? 8 : d < 3 ? (far > 8 ? 15 : 7) : i < 6 && j < 6 && diamond(i - 5, j - 5) < 1.5 ? 15 : 0;
});
// the sign in front of the title
part("TITLE", 52, 76, 25, 25, (x, y) => {
  const d = diamond(x, y), lit = x + y < 0;
  return d > 12.4 ? 0 : d > 11.2 ? 8 : d > 9.4 ? (lit ? 15 : 14) : d > 7.6 ? 8 : d > 4.2 ? (lit ? 7 : 6) : d > 3 ? 8 : d > 1.4 ? (lit ? 15 : 14) : 8;
});
// a quarter of the circle behind a tree, its middle at the lower right
part("CIRCLE", 0, 76, 51, 51, (_x, _y, i, j) => {
  const x = 50.5 - i, y = 50.5 - j, r = Math.hypot(x, y), a = Math.atan2(y, x), q = diamond(x, y), b = Math.max(x, y);
  const on = (v, at, w = .62) => Math.abs(v - at) < w;
  if (on(r, 49.5) || on(r, 41.5)) return 3;
  if (r < 49.5 && r > 41.5) { const k = ((a / (Math.PI / 2) * 6) % 1 + 1) % 1; return Math.abs(k - .5) * r * .26 < .7 && r < 47.5 && r > 43.5 ? 4 : 0; } // runes, as strokes
  if (r < 41.5 && (on(q, 41, .75) || on(b, 29.5, .45))) return 2;
  if (on(r, 19)) return 3;
  return r < 19 && on(q, 18.6, .75) ? 2 : 0;
});

const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)));
const REST = [[12, 8, 12], [52, 50, 62], [100, 100, 116], [156, 160, 174], [210, 216, 224], [108, 66, 30], [184, 126, 50], [240, 198, 104], [22, 19, 26], [34, 31, 40]];
const show = ramp => { const b = new P.Buf(SIZE, SIZE); sheet.forEach((v, i) => v && b.pset(i % SIZE, Math.floor(i / SIZE), v < 8 ? ramp[v - 1] : REST[v - 8])); return b; };
fs.mkdirSync(OUT, { recursive: true });
P.save(P.sheet([0, 1, 8].map(i => ({ buf: show(ramps[i]), label: "sheet", scale: 4 })), { cols: 3 }), OUT + "/talenttree.png");
fs.writeFileSync(OUT + "/talentart.c", `/* talentart.c - see elementart.h. Written by tools/elements/talenttree.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/elementart.h"

const TALENTART_PART TALENTART_aPart[TALENTART_COUNT] = {
${parts.map(p => `    [TALENTART_${p.name}] = {${p.x}, ${p.y}, ${p.w}, ${p.h}},`).join("\n")}
};

const uint8_t TALENTART_aPixel[TALENTART_SIZE][TALENTART_SIZE] = {
${Array.from({ length: SIZE }, (_, y) => "    {" + [...sheet.slice(y * SIZE, y * SIZE + SIZE)].join(", ") + "},").join("\n")}
};
`);
console.log(parts.map(p => "TALENTART_" + p.name).join(", "));
