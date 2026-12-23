// Everything that moves on the front page. The words are all in the HTML; this only makes them fun.
const $ = (s, r = document) => r.querySelector(s), $$ = (s, r = document) => [...r.querySelectorAll(s)], root = document.documentElement;
const clamp = (v, a = 0, b = 1) => Math.max(a, Math.min(b, v)), mix = (a, b, t) => a + (b - a) * t, soft = t => t * t * (3 - 2 * t), span = (v, a, b) => clamp((v - a) / (b - a));
const coarse = matchMedia('(pointer: coarse)').matches, calm = matchMedia('(prefers-reduced-motion: reduce)');
const store = { get: k => { try { return localStorage.getItem(k); } catch { return null; } }, set: (k, v) => { try { localStorage.setItem(k, v); } catch { /* private window */ } } };

/* ---- where things are ---- */
const at = {}; let vh = innerHeight, vw = innerWidth, y = scrollY;
function measure() {
  vh = innerHeight; vw = innerWidth; y = scrollY;
  for (const id of ['top', 'grow', 'places', 'maker', 'phone', 'play', 'ipod', 'next', 'faq']) { const b = $('#' + id).getBoundingClientRect(); at[id] = { y: b.top + y, h: b.height }; }
  for (const l of letters) l.style.transform = ''; const pin = $('.hero').getBoundingClientRect(); base = letters.map(l => { const b = l.getBoundingClientRect(); return [b.left + b.width / 2, b.top - pin.top + b.height / 2]; });
  lay(); full = document.body.scrollHeight - vh; ask();
}
const letters = $$('.word i'); let base = [], full = 1, asked = 0;
const ask = () => { if (!asked && !(city && city.running)) asked = requestAnimationFrame(() => { asked = 0; tick(1 / 60); }); };

/* ---- the live city: loaded after the page is ready, and only where it can run ---- */
let city = null, coming = null, moving = store.get('gulp.motion') ? store.get('gulp.motion') === 'on' : !calm.matches && !navigator.connection?.saveData, scene = '', intro = 0, beat = null, place = 0, auto = 0, touchGo = null;
const canvas = $('#city'), stage = $('#stage'), rim = $('#rim'), able = (() => { try { return !!document.createElement('canvas').getContext('webgl2'); } catch { return false; } })();
const MASS = [[1.15, 0], [1.66, 6], [2.96, 42], [4.81, 150], [7.1, 390], [9.73, 830], [12.77, 1560], [16.62, 2800], [25.69, 6400], [34.76, 10400], [45.95, 16000]];
const massOf = r => { for (let i = 1; i < MASS.length; i++) if (r <= MASS[i][0]) { const [a, m] = MASS[i - 1], [b, n] = MASS[i]; return mix(m, n, clamp((r - a) / (b - a))); } return 16000; };
async function wake() {
  if (city || !able || !moving) return; if (coming) return coming;
  return coming = (async () => {
    try {
      const { createCity } = await import('../city/city.js'), c = await createCity(canvas, { theme: 0, small: coarse || Math.min(vw, vh) < 620 });
      c.onFrame = tick; c.onSlow = () => { c.speed = 1; }; city = c; scene = ''; tick(0); c.start(); canvas.addEventListener('webglcontextlost', () => { c.stop(); city = null; root.classList.remove('live'); stage.classList.remove('own'); coming = null; });
      let n = 0; const ready = () => { if (++n < 14) return requestAnimationFrame(ready); intro = 0; root.classList.add('live'); }; ready();
      $('#live').textContent = coarse ? 'This city is the real engine, live. Tap the street to steer. Not on the App Store yet.' : 'The city behind this is the real engine, running live. Move the mouse to steer the hole. The app is not on the App Store yet.';
    } catch (e) { console.warn('No live city:', e.message); root.classList.remove('live-ok', 'live'); coming = null; measure(); }
  })();
}
const frame = t => { const v = city.view; v.shiftX = vw > 820 ? mix(.16, .1, t) : 0; v.shiftY = mix(vw > 820 ? .3 : .6, vw > 820 ? 0 : .12, t); };
function enter(name) {
  if (scene === name) return; scene = name; touchGo = null; mouse = null; city.aim(null); city.push(0, 0); const v = city.view; v.yaw = 0; v.shiftX = v.shiftY = 0; v.zoom = 1; v.pitch = .96;
  if (name === 'city') { city.build(0, { landmark: 183 }); city.sky(1.5, 'clear'); city.setAuto(true); city.mass(300); frame(0); }

  if (name === 'place') settle(); if (name === 'maker') make();
}

/* ---- the iris: everything outside the hole goes dark ---- */
let shown = -1;
function iris(open) {
  if (open === shown && open === 1) return; shown = open; const s = city.state, p = city.project(s.x, 0, s.z) || [vw / 2, vh / 2], far = Math.hypot(Math.max(p[0], vw - p[0]), Math.max(p[1], vh - p[1])) + 30, r = far * open * open;
  canvas.style.clipPath = open >= 1 ? '' : `circle(${r.toFixed(1)}px at ${p[0].toFixed(1)}px ${p[1].toFixed(1)}px)`; rim.style.visibility = open > .02 && open < 1 ? 'visible' : 'hidden';
  if (open < 1) { rim.style.width = rim.style.height = 2 * r + 'px'; rim.style.transform = `translate(${p[0] - r}px, ${p[1] - r}px)`; }
}
const blink = change => { if (!city || !city.running) { change(); return; } beat = { t: 0, change }; };

/* ---- one tick: with the city's own frames, or once for each scroll without it ---- */
let mouse = null, seen = 0, best = 0, stirred = 0;
function tick(dt) {
  y = scrollY; const inHero = y < at.grow.y, gp = (y - at.grow.y) / Math.max(1, at.grow.h - vh), pp = (y - at.places.y) / Math.max(1, at.places.h - vh), mp = (y - at.maker.y) / Math.max(1, at.maker.h - vh), under = y > at.phone.y + 4 && y < at.maker.y - vh, past = y > at.maker.y + at.maker.h;
  stage.classList.toggle('off', under || past);
  const falling = moving && root.classList.contains('live-ok') ? clamp(y / (vh * .55)) : 0;
  if (city) {
    if (under || past || !moving) { if (city.running) city.stop(); } else if (!city.running) city.start();
    if (!under && !past) {
      enter(y > at.places.y + at.places.h ? 'maker' : y > at.places.y - vh * .5 ? 'place' : 'city'); const s = city.state; let open = 1; stirred += dt;
      if (scene === 'city') {
        const q = span(gp, .03, .84); best = Math.max(best, q);
        if ((s.markEaten && q < .82) || (best > .5 && q < .04)) { best = q; city.build(0, { landmark: 183 }); }
        if (!inHero) { const r = 1.15 * Math.pow(29 / 1.15, q); city.mass(massOf(r)); wide(r); if (q > .9 && !s.markEaten) { city.setAuto(false); const d = Math.hypot(s.markX - s.x, s.markZ - s.z) || 1; city.push((s.markX - s.x) / d, (s.markZ - s.z) / d); } else { city.push(0, 0); city.setAuto(true); } frame(span(q, .35, .9)); }
        else { if (s.level > 11) city.mass(300); frame(0); steer(); }
        open = 1 - span(gp, .9, 1);
      } else if (scene === 'place') { steer(); open = Math.min(span(y, at.places.y - vh * .4, at.places.y + vh * .12), 1 - span(pp, .8, 1)); }
      else { orbit(); open = span(y, at.maker.y - vh * .25, at.maker.y + vh * .3); }
      if (root.classList.contains('live') && intro < 1) { intro = Math.min(1, intro + dt / 1.3); if (intro === 1) stage.classList.add('own'); }
      let b = 1; if (beat) { beat.t += dt; if (beat.t > .34 && beat.change) { beat.change(); beat.change = null; } b = beat.t < .34 ? 1 - beat.t / .34 : beat.t < .42 ? 0 : (beat.t - .42) / .6; if (b >= 1) { beat = null; b = 1; } }
      iris(Math.min(open, soft(intro), Math.max(0, b)));
    }
  }
  /* the title falls into the hole */
  if (inHero && y < vh * 1.5) { const p = falling && city ? city.project(city.state.x, 0, city.state.z) : null, hx = p ? p[0] : vw * .55, hy = p ? p[1] : vh * .5; letters.forEach((l, i) => { const t = clamp(falling * 1.75 - .75 * ((i * 5 % 8) / 8)), k = t * t; l.style.transform = t ? `translate(${(hx - base[i][0]) * k}px, ${(hy - base[i][1]) * k}px) rotate(${(i % 2 ? 1 : -1) * 220 * k}deg) scale(${1 - k})` : ''; }); const f = $('.pitch'); f.style.opacity = 1 - span(falling, .45, .9); f.style.visibility = falling > .92 ? 'hidden' : ''; }
  const done = clamp(y / full); $('#rail i').style.transform = `translateY(${done * (vh * .56)}px) scale(${1 + done * 1.6})`;
  if (y + vh > at.phone.y && y < at.play.y && !held) { const b = at.phone.y; grown(span(y, b - vh * .7, b - vh * .02)); }
  if (y + vh > at.next.y && y < at.next.y + at.next.h) travel();
}
/* the pointer leads the hole; left alone for a while, it finds its own way */
function steer() { if (mouse && stirred - seen < 6) { city.setAuto(false); city.aim(mouse[0], mouse[1]); } else if (touchGo) { const s = city.state, d = Math.hypot(touchGo[0] - s.x, touchGo[1] - s.z); if (d < s.r * .4 || stirred - seen > 7) { touchGo = null; city.push(0, 0); } else { city.setAuto(false); city.push((touchGo[0] - s.x) / d, (touchGo[1] - s.z) / d); } } else if (keys.size) { city.setAuto(false); city.push((keys.has('d') ? 1 : 0) - (keys.has('a') ? 1 : 0), (keys.has('s') ? 1 : 0) - (keys.has('w') ? 1 : 0)); } else { city.aim(null); city.push(0, 0); city.setAuto(true); } }
const keys = new Set(), typing = e => e.target.closest?.('input, select, textarea, canvas');
addEventListener('keydown', e => { const k = e.key.toLowerCase(); if ('wasd'.includes(k) && k.length === 1 && !typing(e) && !e.metaKey && !e.ctrlKey && !e.altKey) { keys.add(k); mouse = null; } }); addEventListener('keyup', e => { keys.delete(e.key.toLowerCase()); if (city) city.push(0, 0); }); addEventListener('blur', () => keys.clear());
addEventListener('pointermove', e => { if (e.pointerType === 'mouse' && city?.running) { mouse = e.target.closest?.('.tools, .chips, #bar, .pitch, .maker') ? null : [e.clientX, e.clientY]; seen = stirred; } const p = $('.iphone'); if (e.pointerType === 'mouse' && y > at.play.y - vh && y < at.ipod.y) { p.style.setProperty('--ry', (e.clientX / vw - .5) * 24 + 'deg'); p.style.setProperty('--rx', (.5 - e.clientY / vh) * 16 + 'deg'); } }, { passive: true });
document.addEventListener('pointerleave', () => { mouse = null; });
addEventListener('click', e => { if (coarse && city?.running && e.target.closest('.act') && !e.target.closest('a, button, input, label, form')) { touchGo = city.groundAt(e.clientX, e.clientY); seen = stirred; } });
addEventListener('scroll', () => { y = scrollY; ask(); }, { passive: true });

/* ---- growing ---- */
const bites = $$('#bites li'), LINES = ['Start small', 'Have a seat', 'Then the car', 'Catch the bus', 'Move house', 'Skip the office', 'Then the lot']; let fits = -1;
function wide(r) { $('#wide').textContent = (2 * r).toFixed(r < 5 ? 1 : 0); let n = -1; bites.forEach((b, i) => { if (r >= +b.dataset.r) n = i; }); if (n !== fits) { fits = n; bites.forEach((b, i) => b.classList.toggle('fits', i <= n)); $('#grow-h').textContent = LINES[Math.max(0, n)]; } }

/* ---- places ---- */
const chips = $$('.chip'), sun = $('#sun'), sky = $$('.sky button'), HOURS = ['Dawn', 'Day', 'Dusk', 'Night']; let hour = null, weather = 'own';
const numberOr = (v, o) => v === '' || v == null ? o : +v;
function settle() { const d = chips[place].dataset; city.build(+d.t, { landmark: +d.m, seed: 4242 + place * 31 }); city.sky(hour, weather); city.mass(+d.t === 2 ? 420 : 640); const v = city.view; v.zoom = 1.15; v.shiftX = vw > 820 ? .34 : 0; v.shiftY = vw > 820 ? .14 : .34; city.setAuto(true); }
function label() { const v = +sun.value; $('#clock').textContent = HOURS[Math.round(v)]; }
function pick(i, quiet) {
  place = i; const c = chips[i], d = c.dataset; chips.forEach((b, k) => b.setAttribute('aria-pressed', k === i)); $('#places-h').textContent = c.textContent; $('#hint').textContent = d.hint; $('#mark').textContent = d.mark; hour = numberOr(d.h, null); weather = d.w; sun.value = hour ?? (d.t === '3' ? 3 : d.t === '6' ? 2.4 : 1); label(); sky.forEach(b => b.setAttribute('aria-pressed', b.dataset.w === weather));
  if (!quiet) { c.scrollIntoView({ block: 'nearest', inline: 'center', behavior: calm.matches ? 'auto' : 'smooth' }); if (city && scene === 'place') blink(settle); else if (!city) paint(d.id); }
}
function paint(id) { const p = $('#poster'); for (const s of $$('source', p)) s.srcset = `site/img/p-${id}.avif`; $('img', p).src = `site/img/p-${id}.jpg`; }
chips.forEach((c, i) => c.addEventListener('click', () => pick(i))); pick(0, true);
sun.addEventListener('input', () => { hour = +sun.value; label(); city?.sky(hour, weather); });
sky.forEach(b => b.addEventListener('click', () => { weather = weather === b.dataset.w ? 'own' : b.dataset.w; sky.forEach(k => k.setAttribute('aria-pressed', k.dataset.w === weather)); city?.sky(hour, weather); }));
$$('.toys button').forEach(b => b.addEventListener('click', () => { if (!city) return; const s = city.state, a = Math.random() * 6.28, d = s.r + 5 + Math.random() * 6; city.drop(city.model(b.dataset.d), s.x + Math.cos(a) * d, s.z + Math.sin(a) * d, 30, parseInt(b.dataset.c, 16)); }));
$('#how').textContent = !able || !moving ? '' : (coarse ? 'Tap the street to steer.' : 'Move the mouse to steer, or use W A S D.') + ' A miniature of the real place, on the real engine.';

/* ---- your own place ---- */
const form = $('#make'), f = form.elements, wish = () => ({ n: f.name.value.trim() || 'Nameless Heights', t: f.t.value, m: f.m.value, h: f.h.value, w: f.w.value });
function make() { const o = wish(); city.build(+o.t, { landmark: +o.m, seed: 77 + +o.t * 13 + +o.m }); city.sky(numberOr(o.h, null), o.w); city.mass(520); city.setAuto(false); const v = city.view; v.zoom = vw > 820 ? 1.75 : 2.1; v.pitch = .74; if (vw > 820) v.shiftX = .26; else v.shiftY = .52; }
function orbit() { const s = city.state, g = stirred * .16, x = s.markX + Math.sin(g) * 27, z = s.markZ + 24 + Math.cos(g) * 9, d = Math.hypot(x - s.x, z - s.z) || 1, k = Math.min(1, d / 12); city.setAuto(false); city.push((x - s.x) / d * k, (z - s.z) / d * k); if (s.r > 12) city.mass(520); }
form.addEventListener('change', e => { if (e.target !== f.name && city && scene === 'maker') blink(make); });
$('#dice').addEventListener('click', () => { const any = a => a[Math.random() * a.length | 0]; for (const k of ['t', 'm', 'h', 'w']) f[k].selectedIndex = Math.random() * f[k].length | 0; f.name.value = any(['Hungry', 'Wobbly', 'Upside', 'Pickle', 'Thunder', 'Biscuit', 'Lantern', 'Soggy', 'Marble', 'Crumbly']) + ' ' + any(['Heights', 'Harbour', 'Hollow', 'Junction', 'Falls', 'Quarter', 'Island', 'Gardens', 'Bend', 'Market']); if (city && scene === 'maker') blink(make); });
const link = () => location.origin + location.pathname + '#place=' + new URLSearchParams(wish());
$('#share').addEventListener('click', async () => { try { await navigator.clipboard.writeText(link()); $('#made').textContent = 'Copied. Whoever opens it sees this place.'; } catch { $('#made').textContent = link(); } });
form.addEventListener('submit', e => { e.preventDefault(); const o = wish(), say = k => f[k].selectedOptions[0].textContent, q = new URLSearchParams({ title: 'Place idea: ' + o.n, body: `**${o.n}**\n\nLooks like: ${say('t')}\nLandmark: ${say('m')}\nTime: ${say('h')}\nWeather: ${say('w')}\n\nSee it: ${link()}\n\nWhat should be there to eat?\n` }); open('https://github.com/srg-sphynx/GulpCity/issues/new?' + q, '_blank', 'noopener'); });
function shared() { if (!location.hash.startsWith('#place=')) return false; const q = new URLSearchParams(location.hash.slice(7)); f.name.value = (q.get('n') || '').slice(0, 28); for (const k of ['t', 'm', 'h', 'w']) if ([...f[k].options].some(o => o.value === q.get(k))) f[k].value = q.get(k); $('#made').textContent = 'Someone made this place for you. Change anything you like.'; $('#maker').scrollIntoView({ behavior: 'instant' }); if (city && scene === 'maker') blink(make); return true; }
addEventListener('hashchange', shared);

/* ---- iPod to iPhone ---- */
const mixer = $('#mix'), device = $('#device'), facts = $$('#facts dd'); let held = false, last = -1;
function grown(m) { if (Math.abs(m - last) < .002) return; last = m; device.style.setProperty('--m', m.toFixed(3)); if (!held) mixer.value = m * 100; for (const d of facts) { const a = +d.dataset.a, b = +d.dataset.b, v = a ? a * Math.pow(b / a, m) : b * m, n = m > .995 ? b : m < .005 ? a : v > 2000 ? Math.round(v / 1000) * 1000 : Math.round(v); d.textContent = (d.dataset.pre ? (m > .5 ? d.dataset.preB : d.dataset.pre) : '') + n.toLocaleString('en'); } }
mixer.addEventListener('input', () => { held = true; grown(mixer.value / 100); });

/* ---- the landmarks: tap to swallow ---- */
const eaten = new Set(), rack = $('#cards'); let drag = null;
rack.addEventListener('pointerdown', e => { if (e.pointerType === 'mouse' && !e.button) drag = { x: e.clientX, s: rack.scrollLeft, far: false }; }); addEventListener('pointermove', e => { if (!drag) return; const d = e.clientX - drag.x; if (Math.abs(d) > 6) { drag.far = true; rack.style.scrollSnapType = 'none'; } if (drag.far) rack.scrollLeft = drag.s - d; }); addEventListener('pointerup', () => { const d = drag; drag = null; rack.style.scrollSnapType = ''; if (d?.far) { rack.dataset.drag = 1; setTimeout(() => { delete rack.dataset.drag; }, 0); } }); rack.addEventListener('dragstart', e => e.preventDefault());
$$('.card').forEach((c, i) => { $('button', c).addEventListener('click', () => { if (rack.dataset.drag || c.classList.contains('gone')) return; eaten.add(i); $('#ate').textContent = eaten.size === 16 ? 'All 16 swallowed. There is nothing left.' : `${eaten.size} of 16 swallowed.`; if (!calm.matches) c.classList.add('gone'); }); c.addEventListener('animationend', e => { if (e.animationName === 'maw') c.classList.remove('gone'); }); });

/* ---- ways to play ---- */
const modes = $$('.mode'), screens = $$('.scr');
const showMode = k => { modes.forEach((m, i) => m.classList.toggle('on', i === k)); const now = screens.findIndex(s => s.classList.contains('on')); if (now === k) return; screens.forEach((s, i) => { s.classList.toggle('was', i === now); s.classList.toggle('on', i === k); }); }; showMode(0);
const watch = new IntersectionObserver(l => { for (const e of l) if (e.isIntersecting) showMode(+e.target.dataset.k); }, { rootMargin: '-55% 0px -40% 0px' }); modes.forEach(m => watch.observe(m));
const reel = $('#reel'), six = [...reel.children], today = Math.floor((Date.now() / 60000 - new Date().getTimezoneOffset()) / 1440) % 6; let where = today, spinning = false;
for (let k = 0; k < 5; k++) for (const l of six) { const c = l.cloneNode(true); c.setAttribute('aria-hidden', 'true'); reel.append(c); }
$('#today').hidden = false; $('#today').innerHTML = `Today's twist is <b>${$('b', six[today]).textContent}</b>.`; const rest = () => { reel.scrollTop = where * 160; }; rest();
$('#spin').addEventListener('click', () => { if (spinning) return; const to = Math.random() * 6 | 0; if (calm.matches) { where = to; rest(); return; } spinning = true; const from = where * 160, end = (24 + to) * 160, t0 = performance.now(); const go = t => { const k = clamp((t - t0) / 2400), q = 1 - Math.pow(1 - k, 3.2); reel.scrollTop = mix(from, end, q) + (k > .86 ? Math.sin((k - .86) / .14 * Math.PI) * 12 : 0); if (k < 1) requestAnimationFrame(go); else { where = to; rest(); spinning = false; } }; requestAnimationFrame(go); });

/* ---- the iPod ---- */
const nano = $('#nano'), paints = $$('.paint button'); paints.forEach(b => b.addEventListener('click', () => { nano.dataset.n = b.dataset.n; paints.forEach(k => k.setAttribute('aria-pressed', k === b)); }));
$('#boot').addEventListener('click', async () => {
  const b = $('#boot'), say = $('#nano-how'); $('span', b).textContent = 'Loading'; const c = document.createElement('canvas'); c.tabIndex = 0; c.setAttribute('role', 'application'); c.setAttribute('aria-label', 'Gulp City. Steer by dragging or with the arrow keys. P pauses.');
  try { const { start } = await import('../game/game.js'); $('img', nano).after(c); await start(c); $('img', nano).remove(); b.remove(); c.focus({ preventScroll: true }); say.textContent = coarse ? 'Drag on the iPod to move.' : 'Drag to move, or use the arrow keys. P pauses.'; } catch (e) { c.remove(); $('span', b).textContent = 'Play'; say.textContent = e.message || 'The game could not start.'; }
});

/* ---- the road ahead ---- */
const road = $('#road'), stops = $$('.stop'), paths = $$('#lane path'), trav = $('#trav'); let track = [];
function lay() {
  const b = road.getBoundingClientRect(), slim = vw <= 820, mid = s => { const q = s.getBoundingClientRect(); return q.top - b.top + q.height / 2; }, pts = [[slim ? .13 : .9, -90], ...stops.map((s, i) => [slim ? (i % 2 ? .15 : .1) : i % 2 ? .3 : .7, mid(s)]), [slim ? .13 : .5, b.height + 60]].map(p => [p[0] * b.width, p[1]]);
  let d = `M${pts[0]}`; for (let i = 1; i < pts.length; i++) { const [a, c] = pts[i - 1], [e, g] = pts[i], m = (c + g) / 2; d += `C${a} ${m} ${e} ${m} ${e} ${g}`; } paths.forEach(p => p.setAttribute('d', d)); const L = paths[0].getTotalLength(), n = 160; track = Array.from({ length: n + 1 }, (_, i) => { const p = paths[0].getPointAtLength(L * i / n); return [p.x, p.y]; }); travel();
}
function travel() { if (!track.length) return; const want = scrollY + vh * .52 - (at.next.y + road.offsetTop - $('#next').offsetTop), h = track[track.length - 1][1]; let i = track.findIndex(p => p[1] >= clamp(want, 0, h)); if (i < 1) i = 1; const a = track[i - 1], b = track[i], k = clamp((want - a[1]) / (b[1] - a[1] || 1)); trav.style.transform = `translate(${mix(a[0], b[0], k)}px, ${mix(a[1], b[1], k)}px) scale(${.7 + .7 * clamp(want / h)})`; }

/* ---- the bar ---- */
const menu = $('#menu'), shut = () => { root.classList.remove('menu-on'); menu.setAttribute('aria-expanded', 'false'); }; menu.addEventListener('click', () => { const on = root.classList.toggle('menu-on'); menu.setAttribute('aria-expanded', on); }); $('#links').addEventListener('click', shut); addEventListener('keydown', e => { if (e.key === 'Escape' && root.classList.contains('menu-on')) { shut(); menu.focus(); } }); document.addEventListener('click', e => { if (!e.target.closest('#bar')) shut(); });
const motion = $('#motion'); function dress() { motion.setAttribute('aria-pressed', !moving); motion.setAttribute('aria-label', moving ? 'Pause motion' : 'Play motion'); motion.title = moving ? 'Pause motion' : 'Play motion'; } motion.hidden = !able;
motion.addEventListener('click', () => { moving = !moving; store.set('gulp.motion', moving ? 'on' : 'off'); dress(); if (moving) { const was = root.classList.contains('live-ok'), here = $$('main .act, main section').filter(s => s.getBoundingClientRect().top < vh * .4).pop(); root.classList.add('live-ok'); if (!was) { measure(); here?.scrollIntoView({ behavior: 'instant' }); } wake(); } ask(); });
const links = $$('#links a'), marks = new IntersectionObserver(l => { for (const e of l) if (e.isIntersecting) links.forEach(a => a.classList.toggle('on', a.hash === '#' + e.target.id)); }, { rootMargin: '-45% 0px -50% 0px' }); for (const a of links) marks.observe($(a.hash));
$$('#huge i').forEach(l => l.addEventListener('pointerenter', () => { if (!calm.matches && !l.getAnimations().length) l.animate([{ transform: 'none' }, { transform: 'translateY(-8%) rotate(-3deg)', offset: .15 }, { transform: 'translateY(115%) rotate(24deg)', offset: .5 }, { transform: 'translateY(115%)', offset: .7 }, { transform: 'none' }], { duration: 1500, easing: 'cubic-bezier(.4, 0, .3, 1)' }); }));
$('#eat').addEventListener('click', async () => { (await import('./eat.js')).feast(() => city?.stop(), () => ask()); });

/* ---- off we go ---- */
dress(); if (able && moving) root.classList.add('live-ok'); measure(); new ResizeObserver(() => { if (Math.abs(innerWidth - vw) > 1 || Math.abs(innerHeight - vh) > 140 || !coarse) measure(); }).observe(document.body); document.fonts?.ready.then(measure);
const later = () => (window.requestIdleCallback || (g => setTimeout(g, 200)))(() => wake(), { timeout: 1500 }); if (document.readyState === 'complete') later(); else addEventListener('load', later, { once: true });
if (location.hash && !shared()) { const t = $(CSS.escape ? '#' + CSS.escape(location.hash.slice(1)) : 'x'); t?.scrollIntoView({ behavior: 'instant' }); }
window.gulp = { get city() { return city; } };
