// The game's own letters (app/art/canvas.h) as a web font: node app/web/font.mjs docs/site/gulp.woff2
import { readFileSync, writeFileSync } from 'node:fs';
import { brotliCompressSync, constants as Z } from 'node:zlib';
const src = readFileSync(new URL('../art/canvas.h', import.meta.url), 'utf8'), H = 560, T = 148, SIDE = 30, UPM = 1000;
const shapes = new Map();
for (const m of src.matchAll(/case '(\\?.)': (.*?) break;/g)) {
  const c = m[1].slice(-1); let w = .66; const s = [];
  for (const q of m[2].matchAll(/gw = ([\d.]+)f?;|([LA])\(([^)]*)\)/g)) q[1] ? w = +q[1] : s.push([q[2], ...q[3].split(',').map(v => parseFloat(v))]);
  if (!shapes.has(c)) shapes.set(c, { w, s });
}
const R = T / 2, X = x => SIDE + R + x * H, Y = y => R + (1 - y) * H;
/* Points are [x, y, onCurve]. A cap is half a circle in four gentle curves. */
const cap = (x, y, a) => { const o = [], n = 4, k = 1 / Math.cos(Math.PI / n / 2); for (let i = 0; i <= n; i++) { const g = a - i * Math.PI / n; o.push([x + Math.cos(g) * R, y + Math.sin(g) * R, 1]); if (i < n) { const h = g - Math.PI / n / 2; o.push([x + Math.cos(h) * R * k, y + Math.sin(h) * R * k, 0]); } } return o; };
const cross = (p, d, q, e) => { const k = d[0] * e[1] - d[1] * e[0]; if (Math.abs(k) < 1e-6) return [(p[0] + q[0]) / 2, (p[1] + q[1]) / 2]; const t = ((q[0] - p[0]) * e[1] - (q[1] - p[1]) * e[0]) / k; return [p[0] + d[0] * t, p[1] + d[1] * t]; };
const area = p => p.reduce((s, q, i) => { const n = p[(i + 1) % p.length]; return s + q[0] * n[1] - n[0] * q[1]; }, 0), wound = (p, way) => Math.sign(area(p)) === way ? p : p.slice().reverse();
function outline([kind, a, b, c, d, e, f]) {
  if (kind === 'L') { const x0 = X(a), y0 = Y(b), x1 = X(c), y1 = Y(d), g = Math.atan2(y1 - y0, x1 - x0) || 0; return [wound([...cap(x1, y1, g + Math.PI / 2), ...cap(x0, y0, g - Math.PI / 2)], -1)]; }
  const full = Math.abs(f - e) >= 360, n = Math.max(3, Math.ceil(Math.abs(f - e) / 30)), side = s => { const p = []; for (let i = 0; i <= n; i++) { const g = (e + (f - e) * i / n) * Math.PI / 180, dir = Math.sign(f - e), t = [-Math.sin(g) * c * dir, -Math.cos(g) * d * dir], l = Math.hypot(...t), u = [t[0] / l, t[1] / l]; p.push({ p: [X(a + Math.cos(g) * c) - u[1] * R * s, Y(b + Math.sin(g) * d) + u[0] * R * s], u }); } return p; };
  const path = p => p.flatMap((q, i) => i ? [[...cross(p[i - 1].p, p[i - 1].u, q.p, q.u), 0], [...q.p, 1]] : [[...q.p, 1]]);
  const l = side(1), r = side(-1);
  if (full) { const two = [path(l).slice(0, -1), path(r).slice(0, -1)].sort((p, q) => Math.abs(area(q)) - Math.abs(area(p))); return [wound(two[0], -1), wound(two[1], 1)]; }
  const end = n => { const g = (n ? f : e) * Math.PI / 180, q = (n ? l[l.length - 1] : l[0]).u; return cap(X(a + Math.cos(g) * c), Y(b + Math.sin(g) * d), Math.atan2(q[1], q[0]) + (n ? Math.PI / 2 : -Math.PI / 2)); };
  return [wound([...path(l).slice(0, -1), ...end(1), ...path(r).reverse().slice(1, -1), ...end(0).slice(0, -1)], -1)];
}
const glyphs = [{ adv: 260, c: [] }, { adv: 250, c: [] }], cmap = new Map([[32, 1], [160, 1]]);
for (const [c, { w, s }] of shapes) { const g = { adv: Math.round(w * H + T + SIDE * 2), c: s.flatMap(outline) }; const id = glyphs.push(g) - 1; cmap.set(c.charCodeAt(0), id); if (/[A-Z]/.test(c)) cmap.set(c.charCodeAt(0) + 32, id); }
for (const [a, b] of [[0x2019, "'"], [0x2018, "'"], [0xd7, '*'], [0x2013, '-']]) if (cmap.has(b.charCodeAt(0))) cmap.set(a, cmap.get(b.charCodeAt(0)));

/* ---- a TrueType file ---- */
const B = () => { const a = []; const o = { a, u8: v => (a.push(v & 255), o), u16: v => (a.push(v >> 8 & 255, v & 255), o), u32: v => (a.push(v >>> 24, v >> 16 & 255, v >> 8 & 255, v & 255), o), str: s => (a.push(...[...s].map(c => c.charCodeAt(0))), o), pad: n => { while (a.length % n) a.push(0); return o; } }; return o; };
const glyf = B(), loca = B(); let maxP = 0, maxC = 0; const box = [1e9, 1e9, -1e9, -1e9], lsb = [];
for (const g of glyphs) {
  loca.u32(glyf.a.length); if (!g.c.length) { lsb.push(0); continue; }
  const cs = g.c.map(p => p.map(q => [Math.round(q[0]), Math.round(q[1]), q[2]]).filter((q, i, l) => { const n = l[(i + l.length - 1) % l.length]; return !(q[0] === n[0] && q[1] === n[1]); })), all = cs.flat(), xs = all.map(p => p[0]), ys = all.map(p => p[1]), b = [Math.min(...xs), Math.min(...ys), Math.max(...xs), Math.max(...ys)];
  for (let k = 0; k < 2; k++) { box[k] = Math.min(box[k], b[k]); box[k + 2] = Math.max(box[k + 2], b[k + 2]); } maxP = Math.max(maxP, all.length); maxC = Math.max(maxC, cs.length); lsb.push(b[0]);
  glyf.u16(cs.length); b.forEach(v => glyf.u16(v)); let n = -1; for (const p of cs) glyf.u16(n += p.length); glyf.u16(0);
  const F = [], xb = B(), yb = B(); let px = 0, py = 0; all.forEach((p, i) => { let f = p[2] | (i ? 0 : 64); const dx = p[0] - px, dy = p[1] - py; px = p[0]; py = p[1]; if (!dx) f |= 16; else if (Math.abs(dx) < 256) { f |= 2 | (dx > 0 ? 16 : 0); xb.u8(Math.abs(dx)); } else xb.u16(dx); if (!dy) f |= 32; else if (Math.abs(dy) < 256) { f |= 4 | (dy > 0 ? 32 : 0); yb.u8(Math.abs(dy)); } else yb.u16(dy); F.push(f); });
  glyf.a.push(...F, ...xb.a, ...yb.a); glyf.pad(4);
}
loca.u32(glyf.a.length);
const asc = 760, desc = 160, n = glyphs.length, codes = [...cmap.keys()].sort((a, b) => a - b), advs = glyphs.map(g => g.adv);
const groups = []; for (const c of codes) { const l = groups[groups.length - 1]; if (l && c === l[1] + 1 && cmap.get(c) === l[2] + c - l[0]) l[1] = c; else groups.push([c, c, cmap.get(c)]); }
const seg = [...groups, [65535, 65535, 0]], s2 = seg.length * 2, p2 = 2 ** Math.floor(Math.log2(seg.length)) * 2, f4 = B(); f4.u16(4).u16(16 + s2 * 4).u16(0).u16(s2).u16(p2).u16(Math.log2(p2 / 2)).u16(s2 - p2); seg.forEach(g => f4.u16(g[1])); f4.u16(0); seg.forEach(g => f4.u16(g[0])); seg.forEach(g => f4.u16(g[0] === 65535 ? 1 : g[2] - g[0])); seg.forEach(() => f4.u16(0));
const names = [[1, 'Gulp City'], [2, 'Regular'], [3, 'GulpCity-1'], [4, 'Gulp City'], [5, 'Version 1.000'], [6, 'GulpCity']], nt = B().u16(0).u16(names.length).u16(6 + names.length * 12); let at = 0; for (const [id, s] of names) { nt.u16(3).u16(1).u16(0x409).u16(id).u16(s.length * 2).u16(at); at += s.length * 2; } for (const [, s] of names) for (const c of s) nt.u16(c.charCodeAt(0));
const tables = {
  'OS/2': B().u16(4).u16(Math.round(advs.reduce((a, b) => a + b) / n)).u16(800).u16(5).u16(0).u16(650).u16(600).u16(0).u16(75).u16(650).u16(600).u16(0).u16(350).u16(50).u16(300).u16(0).u32(0).u32(0).u32(0).u32(1).u32(0).u32(0).str('GULP').u16(64).u16(codes[0]).u16(codes[codes.length - 1]).u16(asc).u16(-desc).u16(0).u16(asc).u16(desc).u32(1).u32(0).u16(H + T).u16(H + T).u16(0).u16(32).u16(1).a,
  cmap: [...B().u16(0).u16(1).u16(3).u16(1).u32(12).a, ...f4.a], glyf: glyf.a,
  head: B().u32(0x10000).u32(0x10000).u32(0).u32(0x5F0F3CF5).u16(0xB).u16(UPM).u32(0).u32(0xE0000000).u32(0).u32(0xE0000000).u16(box[0]).u16(box[1]).u16(box[2]).u16(box[3]).u16(0).u16(8).u16(2).u16(1).u16(0).a,
  hhea: B().u32(0x10000).u16(asc).u16(-desc).u16(0).u16(Math.max(...advs)).u16(0).u16(0).u16(box[2]).u16(1).u16(0).u16(0).u32(0).u32(0).u16(0).u16(n).a,
  hmtx: advs.reduce((b, a, i) => b.u16(a).u16(lsb[i]), B()).a, loca: loca.a, maxp: B().u32(0x10000).u16(n).u16(maxP).u16(maxC).u16(0).u16(0).u16(1).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).a, name: nt.a, post: B().u32(0x30000).u32(0).u16(-100).u16(50).u32(0).u32(0).u32(0).u32(0).u32(0).a };
const tags = Object.keys(tables).sort((a, b) => a < b ? -1 : 1), sum = a => { let s = 0; for (let i = 0; i < a.length; i += 4) s = (s + ((a[i] || 0) * 16777216 + ((a[i + 1] || 0) << 16) + ((a[i + 2] || 0) << 8) + (a[i + 3] || 0))) >>> 0; return s; };
/* the whole-file checksum that the head table carries */
{ const k = 2 ** Math.floor(Math.log2(tags.length)), d = B().u32(0x10000).u16(tags.length).u16(k * 16).u16(Math.log2(k)).u16(tags.length * 16 - k * 16); let off = 12 + tags.length * 16, all = 0; for (const t of tags) { const a = tables[t], c = sum(a); d.str(t).u32(c).u32(off).u32(a.length); off += a.length + 3 & ~3; all = (all + c) >>> 0; } const adj = (0xB1B0AFBA - ((all + sum(d.a)) >>> 0)) >>> 0; const h = tables.head; h[8] = adj >>> 24; h[9] = adj >> 16 & 255; h[10] = adj >> 8 & 255; h[11] = adj & 255; }
/* ---- wrapped as WOFF 2, tables stored as they are ---- */
const KNOWN = ['cmap', 'head', 'hhea', 'hmtx', 'maxp', 'name', 'OS/2', 'post', 'cvt ', 'fpgm', 'glyf', 'loca'], b128 = v => { const o = [v & 127]; while (v >>>= 7) o.unshift(v & 127 | 128); return o; }, order = tags, dir = order.flatMap(t => [KNOWN.indexOf(t) | (t === 'glyf' || t === 'loca' ? 192 : 0), ...b128(tables[t].length)]);
const raw = Buffer.from(order.flatMap(t => tables[t])), packed = brotliCompressSync(raw, { params: { [Z.BROTLI_PARAM_MODE]: Z.BROTLI_MODE_FONT, [Z.BROTLI_PARAM_QUALITY]: 11, [Z.BROTLI_PARAM_LGWIN]: 22 } });
const sfnt = 12 + tags.length * 16 + tags.reduce((s, t) => s + (tables[t].length + 3 & ~3), 0), len = 48 + dir.length + packed.length + 3 & ~3;
const out = Buffer.concat([Buffer.from(B().str('wOF2').u32(0x10000).u32(len).u16(tags.length).u16(0).u32(sfnt).u32(packed.length).u16(1).u16(0).u32(0).u32(0).u32(0).u32(0).u32(0).a), Buffer.from(dir), packed]);
writeFileSync(process.argv[2], Buffer.concat([out, Buffer.alloc(len - out.length)])); console.log(n + ' letters, ' + len + ' bytes');
