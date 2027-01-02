// What each piece of armour takes besides the material of its level (src/game/item/armortrait.h), drawn in code with
// Codixel's core (MIT, Copyright (c) 2026 mankidev, github.com/mankidev/codixel). Used by materials.js.
// Every part is a small model: a mask and a height over it, lit from the top left. The ramps go from a cool dark to a
// warm light, bands meet in a thin strip of dither, and the edge is the dark colour of the part itself.
const H = h => [parseInt(h.slice(0, 2), 16), parseInt(h.slice(2, 4), 16), parseInt(h.slice(4), 16)];
const R = {
  GOLD: ["3c2410", "6c441c", "a8742c", "dca844", "f8dc84", "fff6cc"], STEEL: ["17191f", "30343e", "525867", "7c8494", "aab2be", "dfe5ea", "ffffff"], // both are there already
  LEATHER: ["24140c", "472a16", "70451f", "9c6a30", "c8964c", "ecc67e"],
  CRYSTAL: ["0a2a44", "0e5468", "16888c", "34bcac", "84e6c8", "dcfcec"],
  BRONZE: ["2e1418", "5c2a20", "8e4a26", "c07634", "e6ae58", "fce6a4"],
  SILK: ["1e1040", "3c1e70", "6434a0", "9058c8", "c08ee8", "ecd0fc"],
  CRIMSON: ["280818", "54101e", "8a1c28", "be3a34", "e87456", "fcc0a0"],
  ENAMEL: ["082824", "104a38", "1e7448", "44a458", "8ed078", "dcf4b0"],
};
for (const k in R) R[k] = R[k].map(H);

module.exports = P => {
  const SS = 6, LIGHT = [-.5, -.66, .56];
  const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v));
  const inPoly = (p, x, y) => { let c = false; for (let i = 0, j = p.length - 1; i < p.length; j = i++) { const [a, b] = p[i], [d, e] = p[j]; if ((b > y) !== (e > y) && x < (d - a) * (y - b) / (e - b) + a) c = !c; } return c; };
  const seg = (a, c, x, y) => { const ux = c[0] - a[0], uy = c[1] - a[1], t = clamp(((x - a[0]) * ux + (y - a[1]) * uy) / (ux * ux + uy * uy || 1)); return Math.hypot(x - a[0] - ux * t, y - a[1] - uy * t); };
  const border = (p, x, y) => Math.min(...p.map((a, i) => seg(a, p[(i + 1) % p.length], x, y)));
  // closed curve through the points
  const smooth = (p, n = 6) => p.flatMap((b, i) => { const a = p[(i + p.length - 1) % p.length], c = p[(i + 1) % p.length], d = p[(i + 2) % p.length]; return Array.from({ length: n }, (_, k) => { const t = k / n; return [0, 1].map(q => .5 * (2 * b[q] + (c[q] - a[q]) * t + (2 * a[q] - 5 * b[q] + 4 * c[q] - d[q]) * t * t + (3 * b[q] - a[q] - 3 * c[q] + d[q]) * t * t * t)); }); });
  const mirror = (p, cx) => [...p, ...p.slice().reverse().map(([x, y]) => [2 * cx - x, y])];
  // a part: where it is, how high, and what is added to its light
  const lit = (ramp, mask, height, { base = .44, gain = .62, add = null } = {}) => (x, y) => {
    if (!mask(x, y)) return null;
    const e = .35, nx = (height(x - e, y) - height(x + e, y)) / (2 * e), ny = (height(x, y - e) - height(x, y + e)) / (2 * e), l = Math.hypot(nx, ny, 1);
    const d = (nx * LIGHT[0] + ny * LIGHT[1] + LIGHT[2]) / l;
    return [ramp, clamp(base + gain * (d - .56) + (add ? add(x, y) : 0), .01, .99)];
  };
  const flat = (ramp, p, a, z = a) => { const ys = p.map(q => q[1]), lo = Math.min(...ys), hi = Math.max(...ys); return (x, y) => inPoly(p, x, y) ? [ramp, clamp(a + (z - a) * (y - lo) / (hi - lo), .01, .99)] : null; };
  const plate = (ramp, p, bevel, h, o) => lit(ramp, (x, y) => inPoly(p, x, y), (x, y) => inPoly(p, x, y) ? h * Math.sqrt(clamp(border(p, x, y) / bevel)) : 0, o);
  const dome = (ramp, cx, cy, rx, ry, h, o) => lit(ramp, (x, y) => Math.hypot((x - cx) / rx, (y - cy) / ry) < 1, (x, y) => h * Math.sqrt(Math.max(0, 1 - ((x - cx) / rx) ** 2 - ((y - cy) / ry) ** 2)), o);
  const ring = (ramp, cx, cy, r, w, h, o) => lit(ramp, (x, y) => Math.abs(Math.hypot(x - cx, y - cy) - r) < w, (x, y) => h * Math.sqrt(Math.max(0, 1 - ((Math.hypot(x - cx, y - cy) - r) / w) ** 2)), o);
  const line = (ramp, pts, w, v) => (x, y) => { for (let i = 0; i + 1 < pts.length; i++) if (seg(pts[i], pts[i + 1], x, y) < w) return [ramp, v]; return null; };
  const over = (...F) => (x, y) => { for (let k = F.length - 1; k >= 0; k--) { const c = F[k](x, y); if (c) return c; } return null; };
  const shade = (f, by, where) => (x, y) => { const c = f(x, y); return c && where(x, y) ? [c[0], clamp(c[1] - by, .01, .99)] : c; };

  // n pixels wide, s of the 32 of the model for each of them
  function render(f, n, s, x0, y0) {
    const got = [], b = new P.Buf(n, n), at = (x, y) => x < 0 || y < 0 || x >= n || y >= n ? null : got[y * n + x];
    for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) {
      const votes = new Map(); let k = 0;
      for (let q = 0; q < SS; q++) for (let p = 0; p < SS; p++) {
        const c = f((i + (p + .5) / SS) * s + x0, (j + (q + .5) / SS) * s + y0);
        if (c) { const v = votes.get(c[0]) || [0, 0]; votes.set(c[0], [v[0] + 1, v[1] + c[1]]); k++; }
      }
      if (k < SS * SS / 2) { got.push(null); continue; }
      const [r, [m, sum]] = [...votes].sort((a, c) => c[1][0] - a[1][0])[0];
      got.push([r, sum / m]);
    }
    for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) {
      const c = at(i, j);
      if (!c) continue;
      let k = P.band(c[1], c[0].length, i, j, n > 16 ? .16 : .02);
      if (!at(i + 1, j) || !at(i, j + 1)) k = Math.min(k, n > 16 ? 0 : 1); // away from the light
      else if (!at(i - 1, j) || !at(i, j - 1)) k = clamp(k, 1, c[0].length - 2);
      b.pset(i, j, c[0][k]);
    }
    return b;
  }
  const ground = (b, x0, x1, y) => { const n = b.w, o = new P.Buf(n, n), D = H("181c18"); for (let x = x0; x <= x1; x++) { o.pset(x, y, D); o.pset(x, y + 1, D); if (n > 16 && x > x0 + 1 && x < x1 - 1) o.pset(x, y + 2, D); } for (let j = 0; j < n; j++) for (let i = 0; i < n; i++) { const g = b.get(i, j); if (g >>> 24) o.pset(i, j, [g & 255, g >>> 8 & 255, g >>> 16 & 255]); } return o; };

  const M = {};
  { // Crest Crystal: a tall crystal in the golden mount of a helmet, a wing at each side
    const wing = [[14, 24.5], [8.6, 22.6], [4.6, 18], [2.6, 11.4], [6.8, 14.2], [6.2, 9.4], [10.2, 13.6], [12, 18]];
    const crown = mirror([[6.5, 21.6], [10.8, 20.6], [13, 18.6]], 15.5), cap = mirror([[9.4, 24], [10.8, 22]], 15.5);
    const wings = [wing, wing.map(([x, y]) => [31 - x, y])].map((p, i) => over(plate(R.GOLD, p, 2.6, 2.1, { base: i ? .38 : .5 }), ...[[[7, 20], [3.9, 13]], [[9.6, 20], [7.1, 11.6]]].map(l => line(R.GOLD, i ? l.map(([x, y]) => [31 - x, y]) : l, .42, .24))));
    M["crest-crystal"] = [over(...wings,
      flat(R.CRYSTAL, [[15.5, 2], [10.6, 8.4], [10.8, 20], [14, 22]], .7, .36), flat(R.CRYSTAL, [[15.5, 2], [13.6, 9.8], [14, 22], [17.8, 22], [18, 9.4]], .97, .62),
      flat(R.CRYSTAL, [[15.5, 2], [18, 9.4], [17.8, 22], [20.3, 19.6], [20.5, 7.6]], .42, .08), flat(R.CRYSTAL, [[15.5, 2], [10.6, 8.4], [13.6, 9.8]], .86), flat(R.CRYSTAL, [[15.5, 2], [13.6, 9.8], [18, 9.4]], .99),
      plate(R.GOLD, crown, 2.2, 1.7), plate(R.GOLD, cap, 1.6, 1), dome(R.CRIMSON, 15.5, 22.3, 2.1, 2.1, 1.9, { base: .56 })), [8, 23, 25], [[24, 4], [6, 5]], [[14, 11], [14, 12], [15, 21]], R.CRYSTAL];
  }
  { // Bronze Knuckle: the plates over the fingers and the back of a gauntlet
    const F = [[7.4, 7.6, 15, -.2], [12.8, 4.4, 14, -.06], [18.4, 4.4, 14, .06], [23.8, 7.6, 15, .2]]; // top, lower end, how far it leans
    const finger = ([x, y0, y1, a]) => [[-2.3, y0 + 1.5], [-1.1, y0], [1.1, y0], [2.3, y0 + 1.5], [2.4, y1], [-2.4, y1]].map(([u, v]) => [x + u - a * (v - y0), v]);
    const back = [[5.2, 15.4], [9, 13], [15.5, 12], [22, 13], [25.8, 15.4], [24, 20.6], [21.6, 22], [9.4, 22], [7, 20.6]], cuff = [[9, 21.4], [22, 21.4], [24.4, 25.8], [15.5, 27.2], [6.6, 25.8]];
    M["bronze-knuckle"] = [over(
      ...F.map(q => over(plate(R.BRONZE, finger(q), 1.9, 1.7, { base: .48 }), line(R.BRONZE, [[q[0] - 2.2 - q[3] * 4, q[1] + 4.2], [q[0] + 2.2 - q[3] * 4, q[1] + 4.2]], .45, .1))),
      plate(R.LEATHER, cuff, 1.8, 1.4, { base: .5 }), line(R.LEATHER, [[8.4, 24.6], [15.5, 25.8], [22.6, 24.6]], .4, .9), plate(R.BRONZE, back, 2.4, 1.9, { base: .42 }),
      flat(R.GOLD, [[15.5, 15.4], [19, 18.2], [15.5, 21], [12, 18.2]], .8, .4), dome(R.CRIMSON, 15.5, 18.2, 1.7, 1.5, 1.5, { base: .58 }),
      ...[[7.8, 15.2], [12.9, 13], [18.1, 13], [23.2, 15.2]].map(([x, y]) => over((u, v) => Math.hypot(u - x - .5, v - y - .6) < 2.6 ? [R.BRONZE, .12] : null, dome(R.BRONZE, x, y, 2.3, 2.3, 2.5, { base: .58, gain: .74 })))),
      [8, 23, 26], [[28, 5]], [[12, 12], [17, 12], [7, 14]], R.BRONZE];
  }
  { // Spirit Silk: a roll of thin cloth on a golden rod, its end falling away over a golden hem
    const A = -.42, T = f => (x, y) => { const u = x - 15.5, v = y - 9.6; return f(15.5 + u * Math.cos(A) + v * Math.sin(A), 9.6 - u * Math.sin(A) + v * Math.cos(A)); };
    const fall = smooth([[6.4, 13], [14, 9], [24.6, 6], [26.4, 12], [25, 17.4], [27.4, 23], [22.4, 22.6], [18, 26.2], [13.4, 24], [7.4, 26.4], [5.6, 20]]);
    const fold = (x, y) => 1.7 * Math.sin((x - (y - 9) * .32) * .98 + 2.6 + Math.sin(y * .26) * .7) * clamp((y - 8) / 8), hem = (x, y) => inPoly(fall, x, y) && !inPoly(fall, x - .5, y + 2.4) && y > 18;
    M["spirit-silk"] = [over(
      lit(R.SILK, (x, y) => inPoly(fall, x, y), fold, { base: .52, gain: .8, add: (x, y) => { const d = y - (17 - x * .42); return d < 4 ? -.24 : 0; } }), lit(R.GOLD, hem, fold, { base: .62, gain: .6 }),
      T(dome(R.GOLD, 2.8, 9.6, 1.9, 1.9, 2, { base: .6 })), T(lit(R.GOLD, (x, y) => x > 2.6 && x < 28.4 && Math.abs(y - 9.6) < 1.1, (x, y) => Math.sqrt(Math.max(0, 1.3 - (y - 9.6) ** 2)))),
      (x, y) => { const c = T((u, v) => { if (u < 4.8 || u > 26.2 || Math.abs(v - 9.6) > 4.5) return null; const t = (v - 9.6) / 4.5; return [R.SILK, clamp(.66 - t * .5 - t * t * .2 - (Math.abs(v - 7.6 - (u - 5) * .05) < .36 || Math.abs(v - 11 - (u - 5) * .04) < .36 ? .17 : 0), .02, .97)]; })(x, y); return c; },
      T((x, y) => { const d = Math.hypot((x - 26) / .62, y - 9.6); return d > 4.5 ? null : d < 1.5 ? [R.GOLD, .9] : [R.SILK, d > 3.6 ? .8 : d > 2.6 ? .2 : .66]; }), T(dome(R.GOLD, 27.6, 9.6, 1.7, 1.7, 2, { base: .62 }))),
      [8, 25, 26], [[27, 27], [4, 6]], [[13, 7], [14, 6]], R.SILK];
  }
  { // Heartplate: the front of a breastplate, dark red steel with a keel, golden edges and the jewel of its wearer
    const half = [[15.5, 9.4], [12.4, 8.6], [10.8, 5.4], [10.2, 3], [5.4, 3.8], [4.2, 6.6], [6.2, 9.6], [6, 13], [3.8, 15.6], [5, 19.4], [7.6, 22], [7.2, 25], [15.5, 27.4]];
    const p = mirror(half, 15.5), put = (k, dx, dy) => p.map(([x, y]) => [15.5 + (x - 15.5) * k, dx + y * dy]);
    const keel = (x, y) => 4.2 * Math.sqrt(Math.max(0, 1 - (Math.abs(x - 15.5) / 13) ** 1.5)) + (y > 15 ? -.12 * (y - 15) : 0) - (y > 20.8 ? .7 : 0);
    const edge = (x, y) => border(p, x, y) < 1.15;
    M["heartplate"] = [over(lit(R.CRIMSON, (x, y) => inPoly(p, x, y), keel, { base: .4, gain: .86, add: (x, y) => x < 15.5 ? .1 : -.06 }),
      (x, y) => inPoly(p, x, y) && Math.abs(y - 20.6 + Math.abs(x - 15.5) * .16) < .5 ? [R.CRIMSON, .08] : null, (x, y) => inPoly(p, x, y) && Math.abs(y - 21.6 + Math.abs(x - 15.5) * .16) < .45 ? [R.CRIMSON, .72] : null,
      (x, y) => inPoly(p, x, y) && Math.abs(y - 24 + Math.abs(x - 15.5) * .12) < .5 ? [R.CRIMSON, .08] : null,
      (x, y) => inPoly(p, x, y) && edge(x, y) ? [R.GOLD, clamp(.74 - (x - 15.5) * .018 - (y - 14) * .012)] : null,
      ...[-1, 1].map(s => line(R.GOLD, [[15.5 + s * 6.6, 11.6], [15.5 + s * 2, 16.4]], .62, s < 0 ? .8 : .5)), line(R.GOLD, [[15.5, 17], [15.5, 19.8]], .62, .6),
      dome(R.GOLD, 15.5, 15, 3.1, 3.3, 2.4, { base: .56 }), dome(R.CRYSTAL, 15.5, 15, 2.1, 2.3, 2.2, { base: .62 }), ...[[8, 5.8], [23, 5.8]].map(([x, y]) => dome(R.GOLD, x, y, 1.3, 1.3, 1.4, { base: .62 }))),
      [8, 23, 26], [[28, 11]], [[9, 11], [9, 12], [15, 14]], R.GOLD];
  }
  { // Winged Heel: the foot of a boot with a cap of steel, and at its heel the wing that makes it light
    const boot = smooth([[10.4, 8.4], [14.6, 7.6], [19.2, 8.4], [19.4, 13], [21.6, 16], [26.4, 18], [28.4, 21.6], [27.6, 23.6], [18, 23.6], [10.2, 23.6], [9.6, 19], [10.4, 14]]);
    const sole = [[9.4, 22.6], [28.8, 22.6], [28.4, 25], [19, 25], [17, 24.6], [16.4, 27], [9.6, 27]], cuff = smooth([[9.4, 6.4], [14.8, 5.2], [20.4, 6.4], [20.4, 10], [14.8, 9.6], [9.6, 10]]);
    const high = (x, y) => inPoly(boot, x, y) ? 3.6 * Math.sqrt(clamp(border(boot, x, y) / 5)) : 0, cap = (x, y) => inPoly(boot, x, y) && x - (y - 20) * .5 > 23.4;
    const feather = (a, l, w, ox, oy) => (x, y) => { const u = (x - ox) * Math.cos(a) + (y - oy) * Math.sin(a), v = -(x - ox) * Math.sin(a) + (y - oy) * Math.cos(a), t = u / l; if (t < 0 || t > 1) return null; const q = w * Math.pow(Math.sin(Math.PI * clamp(.2 + t * .8)), .55); return Math.abs(v) > q ? null : [R.STEEL, v < -q + .9 ? .44 : clamp(.97 - (1 - t) * .3 - (v > .4 ? 0 : .12))]; };
    M["winged-heel"] = [over(lit(R.LEATHER, (x, y) => inPoly(boot, x, y), high, { base: .5, gain: .74 }), (x, y) => inPoly(boot, x, y) && Math.abs(x - (y - 20) * .5 - 22.9) < .55 ? [R.LEATHER, .1] : null,
      lit(R.STEEL, cap, high, { base: .62, gain: .7 }), ...[[12.6, 13.4], [14.2, 15.4]].map(([, y], k) => line(R.LEATHER, [[16.4 + k, y - 1], [20.4 + k * 1.4, y - .4]], .45, .95)),
      plate(R.LEATHER, sole, 1, .8, { base: .2, gain: .3 }), line(R.LEATHER, [[10, 22.8], [28, 22.8]], .45, .74), plate(R.LEATHER, cuff, 1.6, 1.3, { base: .68 }),
      (x, y) => inPoly(boot, x, y) && Math.abs(y - 17.6 + (x - 14) * .16) < 1.05 ? [R.GOLD, clamp(.8 - (x - 10) * .045)] : null,
      feather(Math.PI * 1.36, 13.4, 2.1, 13.6, 16), feather(Math.PI * 1.23, 12.8, 2.1, 13, 16.8), feather(Math.PI * 1.1, 11, 2, 12.6, 17.6), dome(R.GOLD, 13, 17.2, 2.3, 2.3, 2.2, { base: .6 }), dome(R.CRIMSON, 13, 17.2, 1.1, 1.1, 1.1, { base: .66 })),
      [9, 27, 27], [[26, 7]], [[25, 19]], R.GOLD];
  }
  { // Bulwark Core: the boss from the middle of a shield
    const c = 15.5, q = 14.4, turn = i => [Math.cos(i * Math.PI / 4 + Math.PI / 8), Math.sin(i * Math.PI / 4 + Math.PI / 8)];
    const disc = Array.from({ length: 8 }, (_, i) => turn(i).map((v, k) => (k ? q : c) + v * 12.4));
    M["bulwark-core"] = [over(plate(R.STEEL, disc, 2.2, 2, { base: .46 }), (x, y) => Math.hypot(x - c, y - q) < 8.9 ? [R.STEEL, .1] : null,
      ...Array.from({ length: 8 }, (_, i) => dome(R.STEEL, c + turn(i)[0] * 10.7, q + turn(i)[1] * 10.7, 1.1, 1.1, 1.4, { base: .8 })),
      ring(R.GOLD, c, q, 7.4, 1.25, 1.3, { base: .52 }), dome(R.ENAMEL, c, q, 6.3, 6.3, 6.2, { base: .5, gain: .68 }),
      shade(plate(R.GOLD, [[c - 1.1, q - 5.6], [c + 1.1, q - 5.6], [c + 1.2, q - 1.2], [c + 5, q - 1.1], [c + 5, q + 1.1], [c + 1.2, q + 1.2], [c + 1.1, q + 5.6], [c - 1.1, q + 5.6], [c - 1.2, q + 1.2], [c - 5, q + 1.1], [c - 5, q - 1.1], [c - 1.2, q - 1.2]], 1, .8, { base: .66 }), .24, (x, y) => x + y > c + q + 2.6)),
      [9, 22, 26], [[28, 4]], [[12, 11], [13, 10]], R.ENAMEL];
  }
  return Object.entries(M).map(([name, [f, [x0, x1, y], sparks, white, ramp]]) => {
    const b = ground(render(f, 32, 1, 0, 0), x0, x1, y), s = 1.72, o = 1.9;
    for (const [x, yy] of white) b.pset(x, yy, [255, 255, 255]);
    for (const [x, yy] of sparks) { b.pset(x, yy, ramp[5]); for (const [u, v] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) b.pset(x + u, yy + v, ramp[3]); }
    return [name, b, ground(render(f, 16, s, o, o - 1), Math.round((x0 - o) / s), Math.round((x1 - o) / s), 14)];
  });
};
