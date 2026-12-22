// Runs the real game (app/core, compiled to WebAssembly) on a canvas: WebGL, touch, keys and tilt.
const KEYS = { ArrowLeft: [-1, 0], a: [-1, 0], ArrowRight: [1, 0], d: [1, 0], ArrowUp: [0, -1], w: [0, -1], ArrowDown: [0, 1], s: [0, 1] };
const STORE = 'gulpcity.save';

export async function start(canvas) {
  const gl = canvas.getContext('webgl', { alpha: false, antialias: true, powerPreference: 'low-power' });
  if (!gl) throw new Error("This browser can't show 3D graphics (WebGL is off).");
  const file = await fetch(new URL('gulp.wasm', import.meta.url)); if (!file.ok) throw new Error('The game file could not be downloaded.');
  const memory = new WebAssembly.Memory({ initial: 128 }), sp = new WebAssembly.Global({ value: 'i32', mutable: true }, 131072);
  const { instance: { exports: g } } = await WebAssembly.instantiate(await file.arrayBuffer(), { env: { __linear_memory: memory, __stack_pointer: sp } });
  const u8 = new Uint8Array(memory.buffer), i32 = new Int32Array(memory.buffer), f32 = new Float32Array(memory.buffer), info = g.web_info() >> 2;

  let saved = 0;
  try { const s = atob(localStorage.getItem(STORE) || ''); if (s.length && s.length <= 1024) { const at = g.web_box(); for (let i = 0; i < s.length; i++) u8[at + i] = s.charCodeAt(i); saved = s.length; } } catch { /* start afresh */ }
  g.web_init(saved, (Math.random() * 4294967295) >>> 0, Math.floor((Date.now() - new Date().getTimezoneOffset() * 60000) / 86400000));

  const shader = (type, text) => { const s = gl.createShader(type); gl.shaderSource(s, text); gl.compileShader(s); return s; };
  let vb, ib, textures;
  function setup() {
    const p = gl.createProgram();
    gl.attachShader(p, shader(gl.VERTEX_SHADER, 'attribute vec4 p, c; attribute vec2 t; varying vec4 k; varying vec2 u; void main() { gl_Position = p; k = c; u = t; }'));
    gl.attachShader(p, shader(gl.FRAGMENT_SHADER, 'precision mediump float; varying vec4 k; varying vec2 u; uniform sampler2D s; void main() { gl_FragColor = texture2D(s, u) * k; }'));
    ['p', 't', 'c'].forEach((n, i) => gl.bindAttribLocation(p, i, n)); gl.linkProgram(p); gl.useProgram(p);
    vb = gl.createBuffer(); ib = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vb); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ib);
    [[4, gl.FLOAT, false, 0], [2, gl.FLOAT, false, 16], [4, gl.UNSIGNED_BYTE, true, 24]].forEach(([n, type, norm, off], i) => { gl.enableVertexAttribArray(i); gl.vertexAttribPointer(i, n, type, norm, 28, off); });
    gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA); gl.depthFunc(gl.LEQUAL); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
    textures = Array.from({ length: g.web_textures() }, (_, t) => {
      const at = g.web_texture(t), w = i32[info], h = i32[info + 1], a = i32[info + 2], x = gl.createTexture(), f = a ? gl.RGBA : gl.RGB; gl.bindTexture(gl.TEXTURE_2D, x);
      for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v);
      gl.texImage2D(gl.TEXTURE_2D, 0, f, w, h, 0, f, a ? gl.UNSIGNED_SHORT_4_4_4_4 : gl.UNSIGNED_SHORT_5_6_5, new Uint16Array(memory.buffer, at, w * h)); return x;
    });
  }
  setup();

  // Touch and mouse. A quick tap can start and end between two frames, so a press always lasts one.
  const pen = { id: null, down: false, seen: true, x: 0, y: 0 }, keys = new Set(); let lean = null, stick = 0, stopped = false, handle = 0;
  const place = e => { const r = canvas.getBoundingClientRect(); pen.x = Math.round((e.clientX - r.left) / r.width * canvas.width); pen.y = Math.round((e.clientY - r.top) / r.height * canvas.height); };
  const on = (el, type, fn) => { el.addEventListener(type, fn); undo.push(() => el.removeEventListener(type, fn)); }, undo = [];
  on(canvas, 'pointerdown', e => { if (pen.id !== null || e.button) return; e.preventDefault(); canvas.focus({ preventScroll: true }); pen.id = e.pointerId; try { canvas.setPointerCapture(e.pointerId); } catch { /* a synthetic pointer */ } place(e); pen.down = true; pen.seen = false; });
  on(canvas, 'pointermove', e => { if (e.pointerId === pen.id) place(e); });
  for (const t of ['pointerup', 'pointercancel', 'lostpointercapture']) on(canvas, t, e => { if (e.pointerId === pen.id) { pen.id = null; pen.down = false; } });
  const key = e => e.key.length === 1 ? e.key.toLowerCase() : e.key;
  on(canvas, 'keydown', e => { if (e.metaKey || e.ctrlKey || e.altKey) return; const k = key(e); if (KEYS[k]) { keys.add(k); e.preventDefault(); } else if (k === 'p') g.web_pause(); });
  on(window, 'keyup', e => keys.delete(key(e)));
  const away = () => { keys.clear(); g.web_pause(); };
  on(canvas, 'blur', () => keys.clear()); on(window, 'blur', away); on(document, 'visibilitychange', () => { if (document.hidden) away(); });
  on(canvas, 'webglcontextlost', e => e.preventDefault()); on(canvas, 'webglcontextrestored', setup);
  // The first angle is the top edge raised, the second the right edge lowered. Turned into the direction gravity pulls.
  const turned = e => { if (e.beta === null) return; const b = e.beta * Math.PI / 180, c = e.gamma * Math.PI / 180, v = [Math.cos(b) * Math.sin(c), Math.sin(b), Math.cos(b) * Math.cos(c)], a = (screen.orientation?.angle ?? window.orientation ?? 0 + 360) % 360; lean = a === 90 ? [-v[1], v[0], v[2]] : a === 270 || a === -90 ? [v[1], -v[0], v[2]] : a === 180 ? [-v[0], -v[1], v[2]] : v; };

  function frame(now) {
    if (stopped) return; handle = requestAnimationFrame(frame);
    const box = canvas.getBoundingClientRect(), d = Math.min(devicePixelRatio || 1, 2.5), W = Math.max(120, Math.min(1080, Math.round(box.width * d))), H = Math.max(216, Math.min(2200, Math.round(box.height * d)));
    if (canvas.width !== W || canvas.height !== H) { canvas.width = W; canvas.height = H; }
    let down = pen.down || !pen.seen, x = pen.x, y = pen.y; pen.seen = true;
    if (!down && keys.size && g.web_playing()) {                      // keys push the same on-screen stick a finger does
      let kx = 0, ky = 0; for (const k of keys) { kx += KEYS[k][0]; ky += KEYS[k][1]; }
      const s = Math.min(W / 240, H / 432) * 26 / (Math.hypot(kx, ky) || 1); down = true; x = W / 2; y = H * .75; if (stick++) { x += kx * s; y += ky * s; }
    } else stick = 0;
    const l = g.web_frame(W, H, now >>> 0, down ? 1 : 0, x | 0, y | 0, lean ? 1 : 0, ...(lean || [0, 0, 0])) >> 2;
    const v = i32[l], i = i32[l + 1], q = i32[l + 2], nv = i32[l + 3], ni = i32[l + 4], nd = i32[l + 5];
    gl.viewport(0, 0, W, H); gl.depthMask(true); gl.clearColor(f32[l + 6], f32[l + 7], f32[l + 8], 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    gl.bufferData(gl.ARRAY_BUFFER, u8.subarray(v, v + nv * 28), gl.STREAM_DRAW); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, u8.subarray(i, i + ni * 2), gl.STREAM_DRAW);
    for (let k = 0; k < nd; k++) {
      const o = q + k * 12, at = o + 8 >> 1, u16 = new Uint16Array(memory.buffer, 0); gl.bindTexture(gl.TEXTURE_2D, textures[u8[o]]);
      if (u8[o + 1]) gl.enable(gl.BLEND); else gl.disable(gl.BLEND); gl.depthMask(!u8[o + 1]); if (u8[o + 2]) gl.enable(gl.DEPTH_TEST); else gl.disable(gl.DEPTH_TEST);
      gl.drawElements(gl.TRIANGLES, u16[at + 1], gl.UNSIGNED_SHORT, u16[at] * 2);
    }
    const s = g.web_save(); if (s) try { localStorage.setItem(STORE, btoa(String.fromCharCode(...u8.subarray(s, s + i32[info])))); } catch { /* private browsing: play on without saving */ }
  }
  handle = requestAnimationFrame(frame); canvas.focus({ preventScroll: true });
  return {
    exports: g, pause: () => g.web_pause(),
    canTilt: 'DeviceOrientationEvent' in window && matchMedia('(pointer: coarse)').matches,
    async tilt() {                                                    // iPhones ask the player first
      const D = window.DeviceOrientationEvent; if (D.requestPermission && await D.requestPermission() !== 'granted') return false;
      on(window, 'deviceorientation', turned); return true;
    },
    stop() { stopped = true; cancelAnimationFrame(handle); undo.forEach(f => f()); }
  };
}
