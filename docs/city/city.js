// A live Gulp City for the website: the iPhone game's engine (city.wasm) drawn with WebGL 2.
import * as SH from './shaders.js';
const HERE = new URL('.', import.meta.url), STRIDE = 36, INST = 128, STEP = 1 / 120;
const mix = (a, b, t) => a + (b - a) * t, clamp = (v, a, b) => Math.max(a, Math.min(b, v)), blend = (a, b, t) => a.map((v, i) => mix(v, b[i], t));

/* ---- light, as in the app's Look.swift ---- */
const L = (sun, sunC, top, low, bounce, fog, haze = .0012, o = {}) => ({ sun, sunC, top, low, bounce, fog, haze, night: 0, wet: 0, wind: .6, exposure: 1, sat: 1.06, ...o });
const LOOKS = [
  L([-.62, .62, .34], [3.15, 2.62, 1.98], [.22, .42, .86], [.70, .78, .90], [.30, .27, .23], [.62, .72, .86]), L([-.45, .80, .36], [3.4, 3.05, 2.5], [.12, .42, .92], [.62, .84, .96], [.42, .37, .28], [.62, .82, .93], .0012, { wind: .9 }),
  L([-.74, .42, .36], [2.5, 1.78, 1.25], [.26, .40, .72], [.80, .74, .80], [.42, .46, .56], [.78, .80, .90], .0022, { exposure: .92 }), L([-.50, .74, .36], [.34, .42, .78], [.040, .050, .125], [.11, .065, .18], [.045, .028, .06], [.075, .035, .12], .0040, { night: 1, wet: 1, exposure: 1.45, sat: 1.12 }),
  L([-.76, .44, .32], [3.6, 2.45, 1.40], [.24, .44, .84], [.80, .72, .62], [.44, .27, .16], [.86, .70, .54], .0020, { wind: 1.3 }), L([-.55, .70, .40], [2.7, 2.25, 2.15], [.46, .50, .92], [1, .76, .86], [.46, .32, .38], [.98, .76, .86], .0020, { sat: 1.08 }),
  L([-.66, .44, .30], [1.95, 1.22, 1.18], [.17, .15, .40], [.62, .36, .46], [.20, .16, .22], [.42, .29, .44], .0034, { night: .75, exposure: 1.3, sat: 1.1 }), L([-.58, .60, .40], [3.3, 2.75, 1.75], [.20, .46, .76], [.76, .86, .72], [.26, .32, .17], [.72, .84, .68], .0026, { sat: 1.1 }),
  L([-.50, .70, .36], [3.3, 2.85, 2.2], [.14, .44, .94], [.74, .86, .96], [.36, .32, .27], [.72, .84, .95], .0012, { sat: 1.12 }) ];
const HOURS = {
  dawn: { sun: [-.80, .34, .34], sunC: [2.7, 1.75, 1.25], top: [.30, .38, .72], low: [.96, .70, .62], bounce: [.34, .27, .27], fog: [.90, .72, .70], haze: .0026, night: .25, exposure: 1.08 }, day: { sun: [-.5, .78, .36], sunC: [3.3, 2.85, 2.3], night: 0 },
  dusk: { sun: [-.82, .30, -.22], sunC: [3.7, 2.05, 1.10], top: [.16, .19, .48], low: [.98, .52, .34], bounce: [.30, .19, .17], fog: [.80, .46, .38], haze: .0022, night: .55, exposure: 1.24 }, night: { sun: [-.50, .74, .36], sunC: [.42, .52, .92], top: [.04, .05, .125], low: [.07, .075, .17], bounce: [.045, .028, .06], fog: [.045, .05, .12], haze: .0026, night: 1, exposure: 1.5, sat: 1.1 } };
const lum = c => c[0] * .3 + c[1] * .55 + c[2] * .15, grey = (c, t, k = 1) => c.map(v => mix(v, lum(c), t) * k);
/* hour: 0 dawn, 1 day, 2 dusk, 3 night, or null for the place's own */
function lookOf(theme, hour, weather) {
  let l = { ...LOOKS[theme] };
  if (hour !== null) { const names = ['dawn', 'day', 'dusk', 'night'], i = Math.min(2, Math.floor(hour)), t = hour - i, base = theme === 3 ? { ...LOOKS[0], sat: 1.1 } : l, a = { ...base, ...HOURS[names[i]] }, b = { ...base, ...HOURS[names[i + 1]] }; for (const k in a) l[k] = Array.isArray(a[k]) ? blend(a[k], b[k], t) : mix(a[k], b[k], t); }
  if (weather === 'rain') { l.sunC = grey(l.sunC, .7, .4); l.top = grey(l.top, .7, 1.1); l.low = grey(l.low, .7, .9); l.fog = grey(l.fog, .7); l.wet = 1; l.haze = Math.max(l.haze, .003); }
  if (weather === 'snow') { l.sunC = grey(l.sunC, .5, .6); l.top = grey(l.top, .5, 1.1); l.low = grey(l.low, .4); l.fog = grey(l.fog, .5); l.haze = Math.max(l.haze, .003); }
  if (weather === 'wind') { l.wind = 2.6; l.haze = Math.max(l.haze, .0024); }
  return l;
}

/* ---- matrices, column by column ---- */
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], unit = a => { const l = Math.hypot(...a) || 1; return a.map(v => v / l); };
const mul = (a, b) => { const o = new Float32Array(16); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) o[c * 4 + r] = a[r] * b[c * 4] + a[4 + r] * b[c * 4 + 1] + a[8 + r] * b[c * 4 + 2] + a[12 + r] * b[c * 4 + 3]; return o; };
const look = (e, t) => { const z = unit(sub(e, t)), x = unit(cross([0, 1, 0], z)), y = cross(z, x); return [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, -dot(x, e), -dot(y, e), -dot(z, e), 1]; };

export async function createCity(canvas, opt = {}) {
  const gl = canvas.getContext('webgl2', { antialias: true, alpha: false, powerPreference: 'high-performance', stencil: false });
  if (!gl) throw new Error('no WebGL 2');
  const memory = new WebAssembly.Memory({ initial: 1024, maximum: 1024 }), env = { env: { __linear_memory: memory, __stack_pointer: new WebAssembly.Global({ value: 'i32', mutable: true }, 256 * 1024 - 16) } };
  const res = await fetch(new URL('city.wasm', HERE)), { instance } = await (WebAssembly.instantiateStreaming && res.headers.get('content-type') === 'application/wasm' ? WebAssembly.instantiateStreaming(res, env) : res.arrayBuffer().then(b => WebAssembly.instantiate(b, env)));
  const g = instance.exports, f32 = new Float32Array(memory.buffer), i32 = new Int32Array(memory.buffer), u32 = new Uint32Array(memory.buffer), u8 = new Uint8Array(memory.buffer), u16 = new Uint16Array(memory.buffer);
  g.web_init();

  /* ---- programs ---- */
  const program = ([v, f]) => { const p = gl.createProgram(), s = [[gl.VERTEX_SHADER, v], [gl.FRAGMENT_SHADER, f]].map(([t, src]) => { const x = gl.createShader(t); gl.shaderSource(x, src); gl.compileShader(x); gl.attachShader(p, x); return x; }); gl.linkProgram(p); return { p, s }; };
  const made = Object.fromEntries(['thing', 'shadow', 'ground', 'pool', 'air', 'puff'].map(n => [n, program(SH[n])]));      // all at once, so that the browser can compile them side by side
  const par = gl.getExtension('KHR_parallel_shader_compile'); if (par) while (!Object.values(made).every(m => gl.getProgramParameter(m.p, par.COMPLETION_STATUS_KHR))) await new Promise(r => setTimeout(r, 12));
  for (const n in made) { const m = made[n]; if (!gl.getProgramParameter(m.p, gl.LINK_STATUS)) throw new Error(n + ': ' + (gl.getProgramInfoLog(m.p) || '') + m.s.map(x => gl.getShaderInfoLog(x)).join('\n')); m.u = new Proxy({}, { get: (t, k) => k in t ? t[k] : (t[k] = gl.getUniformLocation(m.p, k)) }); }

  /* ---- textures ---- */
  const tex = (unit, min, mag, wrap) => { const t = gl.createTexture(); gl.activeTexture(gl.TEXTURE0 + unit); gl.bindTexture(gl.TEXTURE_2D, t); for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, min], [gl.TEXTURE_MAG_FILTER, mag], [gl.TEXTURE_WRAP_S, wrap], [gl.TEXTURE_WRAP_T, wrap]]) gl.texParameteri(gl.TEXTURE_2D, k, v); return t; };
  const [T_NOISE, T_GA, T_GB, T_GK, T_INST, T_SHADOW] = [0, 1, 2, 3, 4, 5], fract = v => v - Math.floor(v);
  { tex(T_NOISE, gl.LINEAR, gl.LINEAR, gl.REPEAT); const n = new Uint8Array(65536); for (let y = 0; y < 256; y++) for (let x = 0; x < 256; x++) { let a = fract(x * .1031), b = fract(y * .1031), c = a; const d = a * (b + 33.33) + b * (c + 33.33) + c * (a + 33.33); a += d; b += d; c += d; n[y * 256 + x] = fract((a + b) * c) * 255; } gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, 256, 256, 0, gl.RED, gl.UNSIGNED_BYTE, n); }
  for (const t of [T_GA, T_GB]) { tex(t, gl.LINEAR, gl.LINEAR, gl.CLAMP_TO_EDGE); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA16F, 512, 512); }
  tex(T_GK, gl.NEAREST, gl.NEAREST, gl.CLAMP_TO_EDGE); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RG8UI, 512, 512);
  tex(T_INST, gl.NEAREST, gl.NEAREST, gl.CLAMP_TO_EDGE); gl.texStorage2D(gl.TEXTURE_2D, 1, gl.RGBA32UI, 1024, 52);
  let SR = 0; const shadowTex = tex(T_SHADOW, gl.LINEAR, gl.LINEAR, gl.CLAMP_TO_EDGE), fbo = gl.createFramebuffer(); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_MODE, gl.COMPARE_REF_TO_TEXTURE); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_COMPARE_FUNC, gl.LEQUAL);
  const sizeShadow = n => { SR = n; gl.activeTexture(gl.TEXTURE0 + T_SHADOW); gl.texImage2D(gl.TEXTURE_2D, 0, gl.DEPTH_COMPONENT24, n, n, 0, gl.DEPTH_COMPONENT, gl.UNSIGNED_INT, null); gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, shadowTex, 0); gl.drawBuffers([gl.NONE]); gl.bindFramebuffer(gl.FRAMEBUFFER, null); };
  sizeShadow(opt.small ? 1024 : 2048);
  gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);

  /* ---- models, each built by the engine the first time it is seen ---- */
  const meshes = new Map(); let budget = 0;
  function mesh(lod, m, must) {
    const key = lod * 256 + m; let q = meshes.get(key); if (q || (!must && performance.now() > budget)) return q;
    const o = g.web_mesh(lod, m) >> 2, v = i32[o], nv = i32[o + 1], ix = i32[o + 2], ni = i32[o + 3], vao = gl.createVertexArray(); gl.bindVertexArray(vao);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, u8.subarray(v, v + nv * STRIDE), gl.STATIC_DRAW); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer());
    const small = nv < 65536; gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, small ? Uint16Array.from(u32.subarray(ix >> 2, (ix >> 2) + ni)) : u32.subarray(ix >> 2, (ix >> 2) + ni), gl.STATIC_DRAW);
    [[3, gl.FLOAT, false, 0], [4, gl.SHORT, true, 12], [2, gl.FLOAT, false, 20], [4, gl.UNSIGNED_BYTE, true, 28]].forEach(([n, t, norm, at], k) => { gl.enableVertexAttribArray(k); gl.vertexAttribPointer(k, n, t, norm, STRIDE, at); }); gl.enableVertexAttribArray(4); gl.vertexAttribIPointer(4, 4, gl.UNSIGNED_BYTE, STRIDE, 32);
    q = { vao, ni, type: small ? gl.UNSIGNED_SHORT : gl.UNSIGNED_INT }; meshes.set(key, q); return q;
  }
  const plain = gl.createVertexArray();
  const dynamic = (stride, div) => { const vao = gl.createVertexArray(), b = gl.createBuffer(); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, b); for (let k = 0; k < 2; k++) { gl.enableVertexAttribArray(k); gl.vertexAttribPointer(k, 4, gl.FLOAT, false, stride, k * 16); gl.vertexAttribDivisor(k, div); } gl.bindVertexArray(null); return { vao, b }; }, pools = dynamic(32, 1), dust = dynamic(32, 0);

  /* ---- the round ---- */
  const c = { theme: 0, state: {}, view: { zoom: 1, pitch: .96, yaw: 0, shiftX: 0, shiftY: 0, across: 0 }, auto: false, frozen: false, onEvent: null, stats: {}, speed: 1, running: false };
  let base = 0, now = 0, left = 0, across = 0, at = null, cur = null, goal = null, weather = 'own', hour = null, vp = null, inv = null, eye = [0, 0, 0], W = 0, H = 0, scale = opt.scale || Math.min(devicePixelRatio || 1, opt.small ? 1.75 : 2), quality = 1, slow = 0, samples = [], shake = 0, aim = null, keys = [0, 0];
  const top = scale;
  const read = () => { const s = g.web_state() >> 2, k = ['x', 'z', 'vx', 'vz', 'r', 'score', 'level', 'grow', 'eaten', 'objects', 'awake', 'markX', 'markZ', 'markH', 'markNeed', 'markEaten', 'finale', 't', 'map', 'combo', 'percent']; k.forEach((n, i) => { c.state[n] = f32[s + i]; }); return c.state; };
  c.build = (theme, { seed = 4242, landmark = -1, cars = opt.small ? 28 : 46, walkers = opt.small ? 70 : 130 } = {}) => {
    c.theme = theme; const o = g.web_city(theme, seed, cars, walkers, landmark) >> 2, n = i32[o]; base = 0; at = null; puffs.length = 0; g.web_auto(c.auto ? 1 : 0);
    gl.activeTexture(gl.TEXTURE0 + T_GA); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, n, n, gl.RGBA, gl.HALF_FLOAT, u16.subarray(i32[o + 1] >> 1, (i32[o + 1] >> 1) + n * n * 4)); gl.activeTexture(gl.TEXTURE0 + T_GB); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, n, n, gl.RGBA, gl.HALF_FLOAT, u16.subarray(i32[o + 2] >> 1, (i32[o + 2] >> 1) + n * n * 4)); gl.activeTexture(gl.TEXTURE0 + T_GK); gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, n, n, gl.RG_INTEGER, gl.UNSIGNED_BYTE, u8.subarray(i32[o + 4], i32[o + 4] + n * n * 2));
    cur = null; goal = lookOf(theme, hour, weather); read(); return c.state;
  };
  c.sky = (h, w) => { hour = h; weather = w; goal = lookOf(c.theme, h, w); };
  c.mass = m => g.web_mass(m);
  c.setAuto = on => { if (c.auto !== on) { c.auto = on; g.web_auto(on ? 1 : 0); if (!on) g.web_steer(0, 0); } };
  c.aim = (x, y) => { aim = x === null ? null : [x, y]; };                                            // in the canvas's own CSS pixels
  c.push = (x, z) => { keys = [x, z]; };
  c.model = name => { const a = [...name].map(ch => ch.charCodeAt(0)); return g.web_model(a[0] || 0, a[1] || 0, a[2] || 0, a[3] || 0); };
  c.kind = m => { const o = g.web_kind(m) >> 2; return { hx: f32[o], hz: f32[o + 1], h: f32[o + 2], need: f32[o + 3], pts: f32[o + 4] }; };
  c.drop = (m, x, z, y, color = 0xffffff) => g.web_drop(m, x, z, y, color);
  c.groundAt = (x, y) => { if (!vp) return null; const b = canvas.getBoundingClientRect(), nx = x / b.width * 2 - 1, ny = 1 - y / b.height * 2, un = z => { const v = [0, 0, 0, 0]; for (let r = 0; r < 4; r++) v[r] = inv[r] * nx + inv[4 + r] * ny + inv[8 + r] * z + inv[12 + r]; return v.slice(0, 3).map(q => q / v[3]); }, a = un(-1), d = sub(un(1), a), k = -a[1] / d[1]; return k > 0 ? [a[0] + d[0] * k, a[2] + d[2] * k] : null; };
  c.project = (x, y, z) => { if (!vp) return null; const w = vp[3] * x + vp[7] * y + vp[11] * z + vp[15]; if (w <= 0) return null; const b = canvas.getBoundingClientRect(); return [((vp[0] * x + vp[4] * y + vp[8] * z + vp[12]) / w * .5 + .5) * b.width, (.5 - (vp[1] * x + vp[5] * y + vp[9] * z + vp[13]) / w * .5) * b.height, w]; };

  /* ---- dust and confetti ---- */
  const puffs = [], CANDY = [[1, .31, .64], [1, .88, .3], [.25, .77, .39], [.18, .66, 1], [.6, .36, 1]];
  function burst(x, y, z, n, size, kind) { for (let i = 0; i < n && puffs.length < 420; i++) { const a = Math.random() * 6.28, s = size * (1 + Math.random() * 2.4); puffs.push({ p: [x + Math.cos(a) * size * .6, y, z + Math.sin(a) * size * .6], v: [Math.cos(a) * s, kind ? 5 + Math.random() * 9 : 1 + Math.random() * 2.4, Math.sin(a) * s], life: 0, end: .5 + Math.random() * .7, size: kind ? .2 + size * .07 : size * (.35 + Math.random() * .4), c: kind ? CANDY[i % 5] : [.86, .8, .72], a: kind ? 1 : .32, g: kind ? -16 : .6 }); } }
  c.burst = (x, z, n = 40, size = 3) => burst(x, 1, z, n, size, 1);
  function news() { const o = g.web_events() >> 2, n = i32[o]; let e = i32[o + 1] >> 2; for (let i = 0; i < n; i++, e += 13) { const v = { type: i32[e], model: i32[e + 1], pts: i32[e + 3], x: f32[e + 4], y: f32[e + 5], z: f32[e + 6], size: f32[e + 10] }; if (v.type === 1 && v.size > 0) { burst(v.x, .3, v.z, 6, clamp(v.size, .6, 4), 0); shake = Math.max(shake, Math.min(.5, v.size * .05)); } else if (v.type === 5) { burst(v.x, .5, v.z, 22, 2.4, 1); } else if (v.type === 8 || v.type === 12) { burst(v.x, .6, v.z, 26, 6, 0); shake = 1; } c.onEvent?.(v); } }

  /* ---- a frame ---- */
  const frameU = (p, l) => { const u = p.u; gl.useProgram(p.p); gl.uniformMatrix4fv(u.uVP, false, vp); gl.uniform1f(u.uTime, now); gl.uniform1f(u.uWind, l.wind); if (u.uEye) { gl.uniform3fv(u.uEye, eye); gl.uniform3fv(u.uSun, unit(l.sun)); gl.uniform4f(u.uSunC, ...l.sunC, 0); gl.uniform3fv(u.uSkyTop, l.top); gl.uniform3fv(u.uSkyLow, l.low); gl.uniform3fv(u.uBounce, l.bounce); gl.uniform4f(u.uFog, ...l.fog, l.haze); gl.uniform1f(u.uNight, l.night); gl.uniform1f(u.uExposure, l.exposure); gl.uniform1f(u.uSat, l.sat); gl.uniform3f(u.uRim, 1, .08, .37); gl.uniform4f(u.uHole, c.state.x, c.state.z, c.state.r * (1 + .1 * Math.sin(c.state.grow * Math.PI)), 1); gl.uniform1i(u.uTheme, c.theme); } if (u.uMap) gl.uniform1f(u.uMap, c.state.map); if (u.uWet) gl.uniform1f(u.uWet, l.wet); if (u.uShadow) { gl.uniform1i(u.uShadow, T_SHADOW); gl.uniformMatrix4fv(u.uShadowVP, false, sunVP); gl.uniform1f(u.uShadowOn, quality > .3 ? 1 : 0); } if (u.uNoise) gl.uniform1i(u.uNoise, T_NOISE); if (u.uInst) gl.uniform1i(u.uInst, T_INST); return u; };
  let sunVP = new Float32Array(16);
  const invert = m => { const a = Array.from(m), o = new Float32Array(16), M = [0, 1, 2, 3].map(r => [a[r], a[4 + r], a[8 + r], a[12 + r], ...[0, 1, 2, 3].map(k => +(k === r))]); for (let i = 0; i < 4; i++) { let p = i; for (let r = i + 1; r < 4; r++) if (Math.abs(M[r][i]) > Math.abs(M[p][i])) p = r; [M[i], M[p]] = [M[p], M[i]]; const d = M[i][i]; for (let k = 0; k < 8; k++) M[i][k] /= d; for (let r = 0; r < 4; r++) if (r !== i) { const f = M[r][i]; for (let k = 0; k < 8; k++) M[r][k] -= f * M[i][k]; } } for (let r = 0; r < 4; r++) for (let k = 0; k < 4; k++) o[k * 4 + r] = M[r][4 + k]; return o; };

  c.frame = dt => {
    dt = Math.min(dt, .1); now += dt; const s = c.state, box = canvas.getBoundingClientRect(); if (!box.width) return;
    const w = Math.round(box.width * scale), h = Math.round(box.height * scale); if (w !== W || h !== H) { canvas.width = W = w; canvas.height = H = h; }
    /* steer */
    if (!c.auto) { let x = keys[0], z = keys[1]; if (!x && !z && aim && vp) { const p = c.groundAt(aim[0], aim[1]); if (p) { x = p[0] - s.x; z = p[1] - s.z; const d = Math.hypot(x, z), k = clamp((d - s.r * .15) / (s.r * 1.1 + .5), 0, 1); x *= k / (d || 1); z *= k / (d || 1); } } g.web_steer(x, z); }
    if (!c.frozen) { left += dt * c.speed; let n = Math.min(14, Math.floor(left / STEP)); left = Math.min(left - n * STEP, STEP); if (n > 0) g.web_step(n); news(); }
    read();
    /* the camera follows, further back as the hole grows */
    const v = c.view, want = (15 + Math.min(s.r, 14) * 5.6 + Math.max(0, s.r - 14) * 3.4) * v.zoom, to = [s.x + s.vx * .2, s.z + s.vz * .2]; if (!at) { at = to; across = want; } at = [mix(at[0], to[0], Math.min(1, dt * 5)), mix(at[1], to[1], Math.min(1, dt * 5))]; across = mix(across, want, Math.min(1, dt * 2.4)); shake = Math.max(0, shake - dt * 2.4);
    const aspect = W / H, fov = .62, half = Math.atan(Math.tan(fov / 2) * Math.max(aspect, .46)), open = clamp(Math.sqrt(aspect / .5), 1, 1.7), dist = across * open / 2 / Math.tan(half), sh = shake * shake * across * .007, target = [at[0] + Math.sin(now * 71) * sh, 0, at[1] + Math.cos(now * 63) * sh], yaw = v.yaw + s.vx * .0008;
    eye = [target[0] + Math.sin(yaw) * Math.cos(v.pitch) * dist, Math.sin(v.pitch) * dist, target[2] + Math.cos(yaw) * Math.cos(v.pitch) * dist];
    const f = 1 / Math.tan(fov / 2), near = Math.max(1, dist * .08), farz = dist * 5 + 500, P = [f / aspect, 0, 0, 0, 0, f, 0, 0, -v.shiftX, -v.shiftY, (farz + near) / (near - farz), -1, 0, 0, 2 * farz * near / (near - farz), 0]; vp = mul(P, look(eye, target)); inv = invert(vp);
    /* light eases from one look to the next */
    if (!cur) cur = goal; else { const t = Math.min(1, dt * 3.5), n = {}; for (const k in goal) n[k] = Array.isArray(goal[k]) ? blend(cur[k], goal[k], t) : mix(cur[k], goal[k], t); cur = n; } const l = cur;
    { const d = unit(l.sun), size = Math.min(across * open * 1.25 + 14, s.map * .8), tx = 2 * size / SR, V = look([target[0] + d[0] * 220, d[1] * 220, target[2] + d[2] * 220], target); V[12] = Math.round(V[12] / tx) * tx; V[13] = Math.round(V[13] / tx) * tx; sunVP = mul([1 / size, 0, 0, 0, 0, 1 / size, 0, 0, 0, 0, -1 / 260, 0, 0, 0, -220 / 260, 1], V); }
    /* what is in view */
    const pl = g.web_view() >> 2, ey = g.web_eye() >> 2, m = vp, room = 9; [[1, 0], [-1, 0], [1, 1], [-1, 1], [1, 2], [-1, 2]].forEach(([sg, r], i) => { const q = [0, 1, 2, 3].map(k => m[k * 4 + 3] + sg * m[k * 4 + r]), n = Math.hypot(q[0], q[1], q[2]) || 1; for (let k = 0; k < 4; k++) f32[pl + i * 4 + k] = q[k] / n + (k === 3 ? room : 0); }); f32.set(eye, ey);
    const o = g.web_draw(H / (2 * Math.tan(fov / 2)) * (quality > .6 ? .55 : .3) / Math.max(1, scale * .75), clamp(left / STEP, 0, 1), target[0], target[2], 1e4) >> 2, total = i32[o], from = i32[o + 1], first = i32[o + 2] >> 2, count = i32[o + 3] >> 2, N = i32[o + 4];
    gl.activeTexture(gl.TEXTURE0 + T_INST); if (total) gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, 1024, Math.min(52, Math.ceil(total / 128)), gl.RGBA_INTEGER, gl.UNSIGNED_INT, u32.subarray(from >> 2, (from >> 2) + 1024 * 4 * Math.min(52, Math.ceil(total / 128))));
    budget = performance.now() + (base ? 5 : 60); base = 1; let tris = 0;
    const draw = (u, lowest) => { for (let k = 0; k < 4 * N; k++) { const n = i32[count + k]; if (!n) continue; const id = k % N; let q = mesh(lowest ? 1 : (k / N | 0) & 1, id); if (!q) q = mesh(lowest ? 0 : 1, id) || (k % (2 * N) >= N ? null : meshes.get(256 + id)); if (!q) continue; gl.bindVertexArray(q.vao); gl.uniform1i(u.uBase, i32[first + k]); gl.drawElementsInstanced(gl.TRIANGLES, q.ni, q.type, 0, n); tris += q.ni / 3 * n; } };
    gl.enable(gl.DEPTH_TEST); gl.disable(gl.BLEND); gl.depthMask(true);
    if (quality > .3) { gl.bindFramebuffer(gl.FRAMEBUFFER, fbo); gl.viewport(0, 0, SR, SR); gl.clear(gl.DEPTH_BUFFER_BIT); gl.enable(gl.POLYGON_OFFSET_FILL); gl.polygonOffset(1.5, 3); const p = made.shadow; gl.useProgram(p.p); gl.uniformMatrix4fv(p.u.uVP, false, sunVP); gl.uniform1f(p.u.uTime, now); gl.uniform1f(p.u.uWind, l.wind); gl.uniform1i(p.u.uInst, T_INST); draw(p.u, true); gl.disable(gl.POLYGON_OFFSET_FILL); gl.bindFramebuffer(gl.FRAMEBUFFER, null); }
    gl.viewport(0, 0, W, H); gl.clearColor(...l.fog.map(q => Math.pow(clamp(q * l.exposure * .8, 0, 1), 1 / 2.2)), 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    draw(frameU(made.thing, l), false);
    { const u = frameU(made.ground, l); gl.uniform1i(u.uGA, T_GA); gl.uniform1i(u.uGB, T_GB); gl.uniform1i(u.uGK, T_GK); gl.uniform1i(u.uGround, 0); gl.bindVertexArray(plain); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, 2); }
    gl.enable(gl.BLEND); gl.depthMask(false);
    if (l.night > .12) { const q = g.web_lights(l.night, target[0], target[2], across * 1.3) >> 2, n = i32[q], a = i32[q + 1] >> 2; if (n > 1) { frameU(made.pool, l); gl.blendFunc(gl.ONE, gl.ONE); gl.bindVertexArray(pools.vao); gl.bindBuffer(gl.ARRAY_BUFFER, pools.b); gl.bufferData(gl.ARRAY_BUFFER, f32.subarray(a, a + n * 8), gl.STREAM_DRAW); gl.drawArraysInstanced(gl.TRIANGLE_STRIP, 0, 4, n); } }
    gl.blendFuncSeparate(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA, gl.ZERO, gl.ONE);
    { const own = [null, null, 'snow', 'rain', 'dust', 'petals', 'leaves', null, null][c.theme], kind = weather === 'own' ? own : weather === 'wind' ? 'leaves' : weather; if (kind && kind !== 'clear') { const u = frameU(made.air, l), box = clamp(across * 1.6, 40, 170), n = Math.round((kind === 'rain' ? 1500 : kind === 'snow' ? 1300 : 190) * (opt.small ? .5 : 1) * (quality > .5 ? 1 : .5)); gl.uniform4f(u.uAt, target[0], 0, target[2] + box * .1, box); gl.uniform4f(u.uKind, kind === 'rain' ? 0 : kind === 'snow' ? 1 : 2, H * (kind === 'snow' ? .22 : .34) * Math.max(1, across / 45), kind === 'rain' ? .32 : .85, kind === 'petals' ? 0 : kind === 'dust' ? 1 : 2); gl.bindVertexArray(plain); if (kind === 'rain') gl.drawArraysInstanced(gl.LINES, 0, 2, n); else gl.drawArraysInstanced(gl.POINTS, 0, 1, n); } }
    if (puffs.length) { const d = new Float32Array(puffs.length * 8); let n = 0; for (let i = puffs.length - 1; i >= 0; i--) { const p = puffs[i]; p.life += dt; if (p.life >= p.end) { puffs.splice(i, 1); continue; } p.v[1] += p.g * dt; for (let k = 0; k < 3; k++) p.p[k] += p.v[k] * dt; p.v[0] *= 1 - dt * 2; p.v[2] *= 1 - dt * 2; const t = p.life / p.end; d.set([...p.p, p.size * (p.g > 0 ? 1 + t : 1), ...p.c, p.a * (1 - t)], n++ * 8); } const u = frameU(made.puff, l); gl.uniform1f(u.uPx, H * f); gl.bindVertexArray(dust.vao); gl.bindBuffer(gl.ARRAY_BUFFER, dust.b); gl.bufferData(gl.ARRAY_BUFFER, d, gl.STREAM_DRAW); gl.drawArrays(gl.POINTS, 0, n); }
    gl.bindVertexArray(null); gl.depthMask(true); c.stats = { total, tris: Math.round(tris), scale, quality, across };
  };

  /* ---- keep it smooth: a softer picture first, then fewer corners, then no shadows ---- */
  let raf = 0, last = 0, cap = 0, before = null;
  function tick(t) { raf = requestAnimationFrame(tick); const dt = last ? (t - last) / 1000 : 1 / 60; last = t; c.onFrame?.(dt); c.frame(dt); if (dt < .1) samples.push(dt); else samples = []; if (samples.length >= 40) { const ms = samples.sort((a, b) => a - b)[24] * 1000; samples = []; c.stats.ms = ms; if (ms > 21 && ms > cap * 1.25) {
      /* no faster after two steps down: the browser itself holds the pace, so give the picture back */
      if (before && ms > before.ms * .93) { if (++before.n > 1) { cap = ms; scale = before.scale; quality = before.quality; before = null; return; } } else before = { ms, scale, quality, n: 0 };
      slow++; if (scale > .8) scale = Math.max(.75, scale * .82); else if (quality > .35) quality = Math.max(.3, quality - .35); else c.onSlow?.();
    } else if (ms < 13 && scale < top && slow < 3) scale = Math.min(top, scale * 1.1); } }
  c.start = () => { if (!raf) { last = 0; samples = []; c.running = true; raf = requestAnimationFrame(tick); } };
  c.stop = () => { cancelAnimationFrame(raf); raf = 0; c.running = false; };
  c.build(opt.theme || 0, opt); return c;
}
