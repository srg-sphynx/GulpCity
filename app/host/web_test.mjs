// web_test.mjs [gulp.wasm]: runs docs/game/gulp.wasm without a browser: a round with tilt and touch, the save, and every list it returns.
import { readFileSync } from 'node:fs';
const wasm = readFileSync(process.argv[2] || new URL('../../docs/game/gulp.wasm', import.meta.url)); let fails = 0, frames = 0, most = 0; const ok = (c, m) => { if (!c && fails++ < 8) console.log('  FAIL', m); };
async function boot(save) {
  const memory = new WebAssembly.Memory({ initial: 128, maximum: 128 }), sp = new WebAssembly.Global({ value: 'i32', mutable: true }, 131072), { instance: { exports: g } } = await WebAssembly.instantiate(wasm, { env: { __linear_memory: memory, __stack_pointer: sp } });
  const u8 = new Uint8Array(memory.buffer), i32 = new Int32Array(memory.buffer), f32 = new Float32Array(memory.buffer), info = g.web_info() >> 2; if (save) u8.set(save, g.web_box()); g.web_init(save ? save.length : 0, 77, 20000);
  let ms = 1000, last = null; const W = 480, H = 864;
  const run = (n, down = 0, x = 0, y = 0, t = [0, .5, .86]) => { while (n--) {
    const l = g.web_frame(W, H, ms += 16, down, x, y, 1, ...t) >> 2, [v, i, q, nv, ni, nd] = i32.subarray(l, l + 6); let sum = 0; frames++; most = Math.max(most, ni / 3); ok(nv > 0 && nd > 0 && ni / 3 <= 9000, 'list sizes'); ok(sp.value === 131072, 'stack');
    for (let k = 0; k < nd; k++) { const h = new Uint16Array(memory.buffer, q + k * 12 + 4, 4); sum += h[3]; ok(u8[q + k * 12] < g.web_textures() && h[0] + h[1] <= nv && h[2] + h[3] <= ni, 'draw'); } ok(sum === ni, 'draws add up');
    if (frames % 50 === 0) for (let k = 0; k < nv; k++) { const p = f32.subarray((v >> 2) + k * 7, (v >> 2) + k * 7 + 4); ok(p[3] > 0 && Math.abs(p[0]) <= p[3] * 1.0001 && Math.abs(p[1]) <= p[3] * 1.0001, 'corner in view'); }
    const s = g.web_save(); if (s) last = u8.slice(s, s + i32[info]); } };
  return { g, run, info, i32, save: () => last, tap: (x, y) => { run(1); run(1, 1, x * 2, y * 2); run(1); } };
}
let a = await boot(); for (let t = 0; t < a.g.web_textures(); t++) { ok(a.g.web_texture(t) > 0 && a.i32[a.info] > 0, 'texture ' + t); }
a.run(90); a.tap(204, 386); a.tap(180, 108); ok(a.g.web_tilting() === 1, 'tilting chosen'); a.tap(24, 23); a.tap(120, 327); a.run(200); ok(a.g.web_playing() === 1, 'playing');

// Held at 30 degrees, then the top edge raised (towards the player), lowered, and each side dipped. z grows down the screen.
const held = (up, side) => { const u = up * Math.PI / 180, s = side * Math.PI / 180; return [Math.cos(u) * Math.sin(s), Math.sin(u), Math.cos(u) * Math.cos(s)]; };
for (const [up, side, axis, sign, name] of [[46, 0, 1, 1, 'towards the player is down'], [14, 0, 1, -1, 'away is up'], [30, 16, 0, 1, 'right is right'], [30, -16, 0, -1, 'left is left']]) { const was = a.g.web_at(axis); a.run(90, 0, 0, 0, held(up, side)); ok((a.g.web_at(axis) - was) * sign > 1, name); a.run(30, 0, 0, 0, held(30, 0)); }
a.run(2500, 0, 0, 0, [.2, .6, .77]); for (let i = 0; i < 4400; i++) a.run(1, 1, 240 + Math.round(50 * Math.sin(i / 60)), 640 + Math.round(50 * Math.cos(i / 80)));
a.run(300); ok(a.g.web_playing() === 0, 'round ended'); ok(a.save()?.length > 100, 'saved');
const b = await boot(a.save()); b.run(5); ok(b.g.web_tilting() === 1, 'save read back');
console.log(`browser version: ${fails} failed; ${frames} frames, most ${most} triangles`); process.exit(fails ? 1 : 0);
