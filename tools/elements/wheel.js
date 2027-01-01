// The ornaments of the talent wheel, drawn in code with Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel).
// node wheel.js <codixel folder> <out folder>
// An index for each pixel as in glyphs.js: 1..7 the ramp of the element, 8 the line around; from 16 on bronze as the frames of the original have it
const [, , SKILL, OUT] = process.argv;
const P = require(SKILL + "/core/pixel.js"), fs = require("fs");
const W = 128, H = 64, sheet = new Uint8Array(W * H), parts = [], BRONZE = [16, 17, 18, 19, 20, 21], GEM = [2, 3, 4, 5, 6, 7];
const clamp = v => Math.max(0, Math.min(.999, v)), pick = (ramp, v, x, y) => ramp[P.band(clamp(v), ramp.length, x, y, .3)];
const part = (name, x0, y0, w, h, f) => {
  parts.push({ name, x: x0, y: y0, w, h });
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) sheet[(y0 + y) * W + x0 + x] = f(x + .5 - w / 2, y + .5 - h / 2, x, y) || 0;
};
// light from the top left on a round bar: u across it, -1..1, n the way its outer side looks
const bar = (u, nx, ny) => .5 - u * (nx * .6 + ny * .8) * .5 - u * u * .18;

// ---- the setting of the element in the middle: a round bar with beads on its inner side
part("HUB", 0, 0, 52, 52, (x, y, i, j) => {
  const r = Math.hypot(x, y), nx = x / (r || 1), ny = y / (r || 1);
  if (r > 25.4) return 0;
  if (r > 24.4) return 8;
  if (r > 21.4) return pick(BRONZE, bar((r - 22.9) / 1.5, nx, ny) + .1, i, j);
  if (r > 20.4) return 8;
  if (r > 18.6) { const k = ((Math.atan2(y, x) / (Math.PI * 2) * 24 % 1) + 1) % 1; return Math.abs(k - .5) < .2 ? pick(BRONZE, .55 - (nx + ny) * .2, i, j) : 16; } // beads
  return r > 17.6 ? 8 : 0;
});
// ---- at both ends of each line between the branches
part("STUD", 54, 0, 17, 17, (x, y, i, j) => {
  const r = Math.hypot(x, y), d = Math.abs(x) + Math.abs(y);
  if (d < 4.4) return d < 1.6 && x + y < 0 ? 7 : pick(GEM, .6 - (x * .5 + y) * .14, i, j);
  if (d < 5.6) return 8;
  if (r > 8.2) return 0;
  return r > 7.2 ? 8 : pick(BRONZE, .55 - (x * .6 + y * .8) / 7.2 * .48, i, j);
});

const src = fs.readFileSync(__dirname + "/../../src/game/char/weaponfxart.c", "utf8");
const ramps = [...src.matchAll(/\[WEAPONFX_(\w+)\] = \{(.*)\},/g)].map(m => [...m[2].matchAll(/\{(\d+), (\d+), (\d+)\}/g)].map(q => q.slice(1).map(Number)));
const METAL = [[29, 22, 16], [57, 44, 31], [88, 67, 44], [115, 88, 62], [174, 155, 124], [222, 206, 172]];
const show = ramp => { const b = new P.Buf(W, H); sheet.forEach((v, i) => v && b.pset(i % W, Math.floor(i / W), v < 8 ? ramp[v - 1] : v === 8 ? [12, 8, 12] : METAL[v - 16])); return b; };
fs.mkdirSync(OUT, { recursive: true });
P.save(P.sheet([0, 1, 8].map(i => ({ buf: show(ramps[i]), label: "sheet", scale: 5 })), { cols: 3 }), OUT + "/wheel.png");
fs.writeFileSync(OUT + "/wheelart.c", `/* wheelart.c - see elementart.h. Written by tools/elements/wheel.js with Codixel (MIT, Copyright (c) 2026
 * mankidev, github.com/mankidev/codixel); change that and run it again. */
#include "game/event/elementart.h"

const uint8_t WHEELART_aBronze[6][3] = {
    ${METAL.map(c => `{${c.join(", ")}}`).join(", ")},
};

const WHEELART_PART WHEELART_aPart[WHEELART_COUNT] = {
${parts.map(p => `    [WHEELART_${p.name}] = {${p.x}, ${p.y}, ${p.w}, ${p.h}},`).join("\n")}
};

const uint8_t WHEELART_aPixel[WHEELART_H][WHEELART_W] = {
${Array.from({ length: H }, (_, y) => "    {" + [...sheet.slice(y * W, y * W + W)].join(", ") + "},").join("\n")}
};
`);
