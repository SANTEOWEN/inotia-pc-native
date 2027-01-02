// Draws the life and mana bars of the hero and the life bar of an enemy, and writes them to src/game/hud/lifebarart.c and .h.
//
//   node tools/lifebar/draw-lifebar.js <codixel>/core/pixel.js [preview.png]
//
// Codixel (MIT): https://github.com/mankidev/codixel. The game itself does not need it.
//
// All three are made alike: two thin silver lines with filigree around a dark hollow, a round setting
// with a jewel at one end and a spear head at the other, a small crown in the middle.
const fs = require("fs"), path = require("path");
const P = require(path.resolve(process.argv[2]));

const H = 21, MID = 10;                   // of every frame; the row in its middle
const rgb = (s) => [1, 3, 5].map((i) => parseInt(s.substr(i, 2), 16));
const ink = rgb("#0c0a14");
const silver = ["#2c2f4a", "#565b7e", "#8c92b4", "#c3c8de", "#f4f4fb"].map(rgb);
const hollow = { red: ["#12080f", "#241019", "#2e141d"].map(rgb), blue: ["#080c16", "#101a2c", "#152238"].map(rgb) };
const ramps = { // dark to light; the last one is the gleam
  red: ["#3c0a1c", "#5e0c22", "#86122c", "#a81c32", "#cf3a3c", "#ee7a5e"].map(rgb),
  blue: ["#101c52", "#152f7e", "#1b49a8", "#2468cc", "#3f93e6", "#8ccdf4"].map(rgb),
};
const gems = { heart: P.hueRamp(6, { hue: 356, shift: 30, sat: 0.84, light: [0.2, 0.82] }),
               star: P.hueRamp(6, { hue: 210, shift: 26, sat: 0.86, light: [0.24, 0.86] }) };

// bJewelLeft: the end with the jewel. w, h: the hollow
const BARS = {
  FOE:  { w: 90, h: 9, color: "red",  ticks: 10, bJewelLeft: true,  jewel: "eye" },
  LIFE: { w: 80, h: 9, color: "red",  ticks: 8,  bJewelLeft: false, jewel: "heart" },
  MANA: { w: 54, h: 7, color: "blue", ticks: 6,  bJewelLeft: false, jewel: "star" },
};
const SPEAR = 12, JEWEL = 17, UNDER = 2;  // widths of the ends; the jewel covers a little of the bar

// 0..4: silver, #: ink, .: nothing
const spear = [ // points to the right; its left column joins the hollow
  "............",
  "..#.........",
  ".#3#.##.....",
  ".#3##33#....",
  "#2443#23#...",
  "322432#3#...",
  "##22343#....",
  "#4#22#32#...",
  "#4##432232#.",
  "#4#44333344#",
  "#4##432232#.",
  "#4#22#32#...",
  "##22343#....",
  "322432#3#...",
  "#2443#23#...",
  ".#3##33#....",
  ".#3#.##.....",
  "..#.........",
  "............",
];
const crown = [
  "......#......",
  ".....#4#.....",
  "..#.#343#.#..",
  ".#3#24#42#3#.",
  "#3223#4#3223#",
];
const foot = [
  "#22#3#4#3#22#",
  ".##.#343#.##.",
  ".....#3#.....",
  "......#......",
];
const heart = [
  ".43..43.",
  "4w333332",
  "4w333332",
  "43333322",
  ".333322.",
  "..3321..",
  "...21...",
];
const star = [
  "....4....",
  "...44....".replace("44.", "443"),
  "44ww33332",
  ".4w33322.",
  "..33332..",
  ".3332322.",
  ".32...21.",
];
const curl = [ // from the setting to the line, above; upside down below
  "..##...",
  ".#33#..",
  "#3##3#.",
  "#3#.#3#",
  ".#.#322",
];

function shape(b, x0, y0, rows, ramp, flip) {
  const w = rows[0].length, n = rows.length;
  rows.forEach((row, y) => [...row].forEach((ch, x) => {
    if (ch === ".") return;
    b.pset(x0 + (flip && flip.x ? w - 1 - x : x), y0 + (flip && flip.y ? n - 1 - y : y),
           ch === "#" ? ink : ch === "w" ? [255, 246, 240] : ramp[+ch]);
  }));
}

function disc(b, cx, cy, r, c) {
  for (let y = -Math.ceil(r); y <= r; y++) for (let x = -Math.ceil(r); x <= r; x++) if (x * x + y * y <= r * r) b.pset(cx + x, cy + y, c);
}

// a silver ring, lit from above, with a dark ground for the jewel
function setting(b, cx, cy) {
  disc(b, cx, cy, 8.3, ink);
  for (let y = -8; y <= 8; y++) for (let x = -8; x <= 8; x++) {
    const d = x * x + y * y;
    if (d > 7.4 * 7.4 || d <= 5.6 * 5.6) continue;
    const l = (-x * 0.6 - y) / 8.6;       // 1 on the lit side
    b.pset(cx + x, cy + y, silver[l > 0.55 ? 4 : l > 0 ? 3 : l > -0.6 ? 2 : 1]);
  }
  disc(b, cx, cy, 5.6, rgb("#1c1426"));
}

function eye(b, cx, cy) { // the white with its veins, a cold iris, a slit
  for (let y = -5; y <= 5; y++) for (let x = -5; x <= 5; x++) {
    const d = Math.sqrt(x * x + y * y);
    if (d > 5.4) continue;
    let c = d > 4.5 ? "#b4243a" : d > 3.3 ? (y > 1 ? "#d9b9bc" : "#f1e6e4") : d > 2.3 ? "#2c3f86" : "#5f86d2";
    if (d <= 2.3 && y > 0) c = "#8fc0ec";
    if (x === 0 && Math.abs(y) <= 2) c = "#0c0a14";
    b.pset(cx + x, cy + y, rgb(c));
  }
  b.pset(cx - 1, cy - 2, rgb("#ffffff"));
}

// the numbers stand in the middle: marks only beside them
const tickAt = (bar, x) => x > 0 && x % (bar.w / bar.ticks) === 0 && Math.abs(x * 2 / bar.w - 1) > 0.45;

function frame(bar) {
  const b = new P.Buf(JEWEL - UNDER + bar.w + SPEAR - 1, H);
  const x0 = bar.bJewelLeft ? JEWEL - UNDER : SPEAR - 1, y0 = MID - (bar.h >> 1), y1 = y0 + bar.h, mid = (bar.w - 1) / 2;
  for (let x = -UNDER; x < bar.w + UNDER; x++) {
    const far = Math.abs(x - mid) / mid;  // bright in the middle, fading to the ends
    const line = silver[P.band(Math.max(0, 1 - far * 0.72), 5, x, 0, 0.3)];
    [[y0 - 2, ink], [y0 - 1, line], [y1, line], [y1 + 1, ink]].forEach(([y, c]) => b.pset(x0 + x, y, c));
  }
  for (let y = 0; y < bar.h; y++) for (let x = -UNDER; x < bar.w + UNDER; x++) {
    const t = tickAt(bar, x), deep = hollow[bar.color];
    b.pset(x0 + x, y0 + y, y === 0 ? deep[0] : t && y >= bar.h - 3 ? silver[0] : y > bar.h - 3 ? deep[2] : deep[1]);
  }
  if (bar.w > 60) {
    shape(b, x0 + (bar.w >> 1) - 6, y0 - 5, crown, silver);
    shape(b, x0 + (bar.w >> 1) - 6, y1, foot, silver);
  }
  const rows = [...spear];                // a high bar has a longer joint
  if (bar.h === 9) { rows.splice(11, 0, spear[11]); rows.splice(7, 0, spear[7]); }
  const top = MID - (rows.length >> 1);
  shape(b, bar.bJewelLeft ? x0 + bar.w : x0 - SPEAR, top, rows, silver, { x: !bar.bJewelLeft });
  const cx = bar.bJewelLeft ? 8 : b.w - 9, cX = bar.bJewelLeft ? cx + 6 : cx - 12;
  shape(b, cX, y0 - 5, curl, silver, { x: bar.bJewelLeft });
  shape(b, cX, y1, curl, silver, { x: bar.bJewelLeft, y: true });
  setting(b, cx, MID);
  jewel(b, bar, cx, 0);
  return { b, x: x0, y: y0, cx };
}

function jewel(b, bar, cx, up) {
  const lit = (r) => r.map((_, i) => r[Math.min(5, i + up)]);
  if (bar.jewel === "eye") eye(b, cx, MID);
  if (bar.jewel === "heart") shape(b, cx - 4, MID - 3, heart, lit(gems.heart));
  if (bar.jewel === "star") shape(b, cx - 4, MID - 3, star, lit(gems.star));
}

// what fills the hollow: deep above, a bright band below, darker toward both ends
function fill(bar) {
  const b = new P.Buf(bar.w, bar.h), rows = bar.h === 9 ? [2, 3, 2, 2, 2, 3, 3, 4, 3] : [2, 3, 2, 2, 3, 4, 3], r = ramps[bar.color];
  for (let y = 0; y < bar.h; y++) for (let x = 0; x < bar.w; x++) {
    const far = Math.abs(x - (bar.w - 1) / 2) / (bar.w / 2), t = tickAt(bar, x);
    let k = rows[y];
    if (far > 0.9 || (far > 0.82 && (x + y) % 2)) k -= 1; // a thin strip of dither
    if (far < 0.3 && y === bar.h - 2 && (far < 0.24 || (x + y) % 2)) k += 1;
    let c = r[Math.max(0, k)];
    if (t && y >= bar.h - 3) c = silver[3];
    b.pset(x, y, c);
  }
  return b;
}

const pics = {}, place = {};
for (const [name, bar] of Object.entries(BARS)) {
  const f = frame(bar);
  pics[name + "_FRAME"] = f.b;
  pics[name + "_FILL"] = fill(bar);
  place[name] = f;
}
const lit = new P.Buf(H, H);
setting(lit, MID, MID);
jewel(lit, BARS.LIFE, MID, 1);
pics.HEART = P.crop(lit, MID - 5, MID - 5, 11, 11);

// ---- the C files
const pal = [], key = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
const code = (c) => { if (!(c >>> 24)) return "."; let i = pal.indexOf(c); if (i < 0) i = pal.push(c) - 1; return key[i]; };
const camel = (n) => n.split("_").map((s) => s[0] + s.slice(1).toLowerCase()).join("");
const text = Object.entries(pics).map(([n, b]) => {
  let s = `const char *const LIFEBARART_ap${camel(n)}[LIFEBARART_${n}_H] = {\n`;
  for (let y = 0; y < b.h; y++) { let r = ""; for (let x = 0; x < b.w; x++) r += code(b.get(x, y)); s += `    "${r}",\n`; }
  return s + "};\n";
}).join("\n");
if (pal.length > key.length) throw new Error(`${pal.length} colors: at most ${key.length}`);
const hex = pal.map((c) => "0x" + P.unpack(c).slice(0, 3).map((v) => v.toString(16).padStart(2, "0")).join(""));
let colors = ""; for (let i = 0; i < hex.length; i += 8) colors += "    " + hex.slice(i, i + 8).join(", ") + ",\n";
const out = path.join(__dirname, "../../src/game/hud/lifebarart");
fs.writeFileSync(out + ".c",
  `/* lifebarart.c - PORT: made by tools/lifebar/draw-lifebar.js; change that and run it again.\n` +
  ` * A character is a color of LIFEBARART_aColor (0-9, a-z, A-Z) or clear ('.'). */\n#include "game/hud/lifebarart.h"\n\n` +
  `const unsigned LIFEBARART_aColor[LIFEBARART_COLORS] = {\n${colors}};\n\n${text}`);
let defs = "", decl = "";
for (const [n, b] of Object.entries(pics)) {
  defs += `#define LIFEBARART_${n}_W ${b.w}\n#define LIFEBARART_${n}_H ${b.h}\n`;
  decl += `extern const char *const LIFEBARART_ap${camel(n)}[LIFEBARART_${n}_H];\n`;
}
for (const [n, f] of Object.entries(place)) defs += `#define LIFEBARART_${n}_X ${f.x}\n#define LIFEBARART_${n}_Y ${f.y}\n`;
defs += `#define LIFEBARART_HEART_X ${place.LIFE.cx - 5}\n#define LIFEBARART_HEART_Y ${MID - 5}\n`;
fs.writeFileSync(out + ".h",
  `/* lifebarart.h - PORT: the pictures of the life and mana bars, drawn with Codixel; made by\n` +
  ` * tools/lifebar/draw-lifebar.js. _FRAME: the empty bar with its ends; _FILL: what fills it, at _X and _Y of\n` +
  ` * the frame; HEART: the jewel of the life bar, lit, at its place in that frame. */\n` +
  `#ifndef INOTIA_GAME_HUD_LIFEBARART_H\n#define INOTIA_GAME_HUD_LIFEBARART_H\n\n#ifdef __cplusplus\nextern "C" {\n#endif\n\n` +
  `#define LIFEBARART_COLORS ${pal.length}\n\n${defs}\nextern const unsigned    LIFEBARART_aColor[LIFEBARART_COLORS]; /* 0xRRGGBB */\n${decl}\n` +
  `#ifdef __cplusplus\n}\n#endif\n#endif\n`);
console.log("colors", pal.length, Object.entries(pics).map(([n, b]) => `${n} ${b.w}x${b.h}`).join(", "));

// ---- a look at it, without the game
if (process.argv[3]) {
  const shot = (name, part, up, ground) => {
    const f = pics[name + "_FRAME"], b = new P.Buf(f.w + 6, H + 4); b.clear(ground || [16, 24, 24]);
    const put = (s, x0, y0, w) => { for (let y = 0; y < s.h; y++) for (let x = 0; x < w; x++) if (s.get(x, y) >>> 24) b.pset(x0 + x, y0 + y, s.get(x, y)); };
    const n = Math.round(BARS[name].w * part), s = place[name];
    put(f, 3, 2, f.w); put(pics[name + "_FILL"], 3 + s.x, 2 + s.y, n);
    if (up) put(pics.HEART, 3 + s.cx - 5, 2 + MID - 5, 11);
    return b;
  };
  P.save(P.sheet([{ buf: shot("FOE", 1), label: "ENEMY" }, { buf: shot("FOE", 0.43, 0, [132, 128, 130]), label: "ENEMY 43" },
    { buf: shot("LIFE", 1), label: "LIFE" }, { buf: shot("LIFE", 0.2, 1, [132, 128, 130]), label: "LIFE LOW" },
    { buf: shot("MANA", 1), label: "MANA" }, { buf: shot("MANA", 0.35, 0, [132, 128, 130]), label: "MANA 35" }], { cols: 2, scale: 8 }), process.argv[3]);
}
