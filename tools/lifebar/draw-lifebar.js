// Draws the life and mana bars of the hero and the life bar of an enemy, and writes them to src/game/hud/lifebarart.c.
//
//   node tools/lifebar/draw-lifebar.js <codixel>/core/pixel.js [preview.png]
//
// Codixel (MIT): https://github.com/mankidev/codixel. The game itself does not need it.
const fs = require("fs"), path = require("path");
const P = require(path.resolve(process.argv[2]));

const W = 82, H = 24;
const HP = { x: 3, y: 3, w: 64, h: 6 };  // the hollow of the life bar
const MP = { x: 27, y: 15, w: 40, h: 4 }; // and of the mana bar
const FOE = { x: 13, y: 4, w: 72, h: 4 }; // the enemy's, in a picture of its own
const FOE_W = 88, FOE_H = 12;
const SEG = 8;                           // a notch after so many

const metal = ["#17100a", "#4a3a24", "#7d6a46", "#ad9468", "#e2cb9e"].map((s) => [1, 3, 5].map((i) => parseInt(s.substr(i, 2), 16)));
const hollow = [[26, 16, 16], [44, 28, 26]];
const hollowMp = [[14, 18, 30], [26, 34, 52]];
const red = P.hueRamp(6, { hue: 358, shift: 34, sat: 0.86, light: [0.2, 0.8] });
const bone = P.hueRamp(6, { hue: 38, shift: 24, sat: 0.34, light: [0.3, 0.92] });
const blue = P.hueRamp(6, { hue: 212, shift: 26, sat: 0.88, light: [0.22, 0.84] });

// a frame around a hollow: dark edge, light above, shade below, cut corners
function frame(b, r, floor, bEnd) {   // bEnd: the right end is seen, too
  const x0 = r.x - 3, y0 = r.y - 3, x1 = r.x + r.w + 2, y1 = r.y + r.h + 2;
  for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) {
    const dx = bEnd ? Math.min(x - x0, x1 - x) : x - x0, dy = Math.min(y - y0, y1 - y);
    if (dx + dy < 2) continue;                       // the corner
    let c = metal[2];
    if (dx === 0 || dy === 0 || dx + dy === 2) c = metal[0];
    else if (y === y0 + 1) c = metal[4];
    else if (y === y1 - 1) c = metal[1];
    else if (dx === 1) c = metal[x < x0 + 2 ? 3 : 2];
    if (x >= r.x - 1 && (!bEnd || x <= r.x + r.w) && y >= r.y - 1 && y <= r.y + r.h) c = metal[0];
    b.pset(x, y, c);
  }
  for (let y = 0; y < r.h; y++) for (let x = 0; x < r.w; x++)
    b.pset(r.x + x, r.y + y, y === 0 || x % SEG === SEG - 1 ? floor[0] : floor[1]);
}

// what fills the hollow: a row of beads with a gleam on each
function fill(r, ramp) {
  const b = new P.Buf(r.w, r.h), rows = r.h === 6 ? [4, 5, 3, 3, 2, 1] : [4, 3, 3, 2];
  for (let y = 0; y < r.h; y++) for (let x = 0; x < r.w; x++) {
    const i = x % SEG;
    let k = rows[y];
    if (i === SEG - 1) k = Math.max(0, k - 2);
    else if (y === (r.h === 6 ? 1 : 0)) k = i === 0 ? 3 : i < 4 ? 5 : 4;
    b.pset(x, y, ramp[k]);
  }
  return b;
}

// a shape of 0..5 = ramp, # = dark edge, w = white
function shape(b, x0, y0, rows, ramp, up) {
  rows.forEach((row, y) => [...row].forEach((ch, x) => {
    if (ch === ".") return;
    b.pset(x0 + x, y0 + y, ch === "#" ? metal[0] : ch === "w" ? [255, 246, 236] : ramp[Math.min(5, +ch + up)]);
  }));
}
const heart = [
  "..####...####..",
  ".#4443#.#3332#.",
  "#44ww33#33333#.",
  "#4ww333333332##",
  "#4w3333333332##",
  "#433333333322##",
  "#333333333221##",
  ".#3333333221##.",
  "..#33333221##..",
  "...#333221##...",
  "....#3221##....",
  ".....#21##.....",
  "......###......",
];
const star = [
  "......#......",
  ".....#4#.....",
  "....#443#....",
  "#####433#####",
  "#44ww3333332#",
  ".#4w3333332#.",
  "..#4333332#..",
  "..#3333322#..",
  ".#333323221#.",
  ".#33#####21#.",
  ".###.....###.",
];

const skull = [
  "...#######...",
  "..#4444433#..",
  ".#4w4444433#.",
  "#4ww44444332#",
  "#44##444##32#",
  "#44##444##32#",
  "#44444#44332#",
  ".#3344444 2#.".replace(" ", "3"),
  "..##44433##..",
  "...#4#4#3#...",
  "...#3#3#2#...",
  "....#####....",
];

const foe = new P.Buf(FOE_W, FOE_H);
frame(foe, FOE, hollow, true);
shape(foe, 0, 0, skull, bone, 0);
const bars = new P.Buf(W, H);
frame(bars, HP, hollow);
frame(bars, MP, hollowMp);
const lit = new P.Buf(15, 13);
shape(bars, 67, 0, heart, red, 0);
shape(lit, 0, 0, heart, red, 1);
shape(bars, 68, 13, star, blue, 0);
const pics = { BARS: bars, LIFE: fill(HP, red), MANA: fill(MP, blue), HEART: lit, FOE: foe, WOUND: fill({ ...FOE, w: 64 }, red) };

// ---- the C file
const pal = [], key = "0123456789abcdefghijklmnopqrstuvwxyz";
const code = (c) => { if (!(c >>> 24)) return "."; let i = pal.indexOf(c); if (i < 0) i = pal.push(c) - 1; return key[i]; };
const text = Object.entries(pics).map(([n, b]) => {
  let s = `const char *const LIFEBARART_ap${n[0] + n.slice(1).toLowerCase()}[LIFEBARART_${n}_H] = {\n`;
  for (let y = 0; y < b.h; y++) { let r = ""; for (let x = 0; x < b.w; x++) r += code(b.get(x, y)); s += `    "${r}",\n`; }
  return s + "};\n";
}).join("\n");
const known = +/LIFEBARART_COLORS (\d+)/.exec(fs.readFileSync(path.join(__dirname, "../../src/game/hud/lifebarart.h"), "utf8"))[1];
if (pal.length !== known) throw new Error(`${pal.length} colors: set LIFEBARART_COLORS in lifebarart.h`);
const hex = pal.map((c) => "0x" + P.unpack(c).slice(0, 3).map((v) => v.toString(16).padStart(2, "0")).join(""));
let colors = ""; for (let i = 0; i < hex.length; i += 8) colors += "    " + hex.slice(i, i + 8).join(", ") + ",\n";
fs.writeFileSync(path.join(__dirname, "../../src/game/hud/lifebarart.c"),
  `/* lifebarart.c - PORT: made by tools/lifebar/draw-lifebar.js; change that and run it again.\n` +
  ` * A character is a color of LIFEBARART_aColor (0-9, a-z) or clear ('.'). */\n#include "game/hud/lifebarart.h"\n\n` +
  `const unsigned LIFEBARART_aColor[LIFEBARART_COLORS] = {\n${colors}};\n\n${text}`);
console.log("colors", pal.length, Object.entries(pics).map(([n, b]) => `${n} ${b.w}x${b.h}`).join(", "));

// ---- a look at it, without the game
if (process.argv[3]) {
  const shot = (hp, mp, up) => {
    const b = new P.Buf(W + 6, H + 6); b.clear([52, 60, 50]);
    const put = (s, x0, y0, w) => { for (let y = 0; y < s.h; y++) for (let x = 0; x < w; x++) if (s.get(x, y) >>> 24) b.pset(x0 + x, y0 + y, s.get(x, y)); };
    put(bars, 3, 3, W); put(pics.LIFE, 3 + HP.x, 3 + HP.y, Math.round(HP.w * hp)); put(pics.MANA, 3 + MP.x, 3 + MP.y, Math.round(MP.w * mp));
    if (up) put(lit, 3 + 67, 3, 15);
    return b;
  };
  const enemy = (hp) => {
    const b = new P.Buf(FOE_W + 6, FOE_H + 6); b.clear([52, 60, 50]);
    for (let y = 0; y < FOE_H; y++) for (let x = 0; x < FOE_W; x++) if (foe.get(x, y) >>> 24) b.pset(3 + x, 3 + y, foe.get(x, y));
    for (let y = 0; y < FOE.h; y++) for (let x = 0; x < Math.round(FOE.w * hp); x++) b.pset(3 + FOE.x + x, 3 + FOE.y + y, pics.WOUND.get(x % 64, y));
    return b;
  };
  P.save(P.sheet([{ buf: enemy(1), label: "ENEMY" }, { buf: enemy(0.4), label: "ENEMY 40" }, { buf: shot(1, 1), label: "FULL" }, { buf: shot(0.6, 0.35), label: "60 / 35" }, { buf: shot(0.15, 0.8, 1), label: "LOW" }, { buf: shot(0, 0), label: "EMPTY" }], { cols: 2, scale: 8 }), process.argv[3]);
}
