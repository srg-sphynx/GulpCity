// The hero map: steer the hole with the pointer and it eats whatever fits, as in the game.
import { start as play } from '../game/game.js';
(() => {
  const $ = id => document.getElementById(id), cv = $('map'), c = cv.getContext('2d'), hero = cv.parentElement, video = document.querySelector('.hero video'); let game = null;
  const still = matchMedia('(prefers-reduced-motion: reduce)');
  let W, H, things = [], hole, aim = null, eaten = 0, scrolled = 0, paused = still.matches, seen = true, last = 0, seed;
  const rnd = () => (seed = (seed * 16807) % 2147483647) / 2147483647, pick = a => a[Math.floor(rnd() * a.length)];
  const BLOCK = 300, ROAD = 74;
  const KINDS = {                                   // size needed, points, drawing
    cone: [4, 1, 5], person: [5, 1, 6], bush: [10, 2, 11], tree: [19, 3, 21], car: [23, 5, 25], house: [44, 12, 46]
  };
  const box = (x, y, w, h, r, f) => { c.fillStyle = f; c.beginPath(); c.roundRect(x, y, w, h, r); c.fill(); };
  const dot = (x, y, r, f) => { c.fillStyle = f; c.beginPath(); c.arc(x, y, r, 0, 7); c.fill(); };
  const DRAW = {
    cone: () => { box(-5, -5, 10, 10, 2, '#d9541e'); dot(0, 0, 3.4, '#fff'); dot(0, 0, 1.8, '#ff7a2a'); },
    person: t => { box(-6, -3.5, 12, 7, 3.5, t.col); dot(0, 0, 3.6, '#5b3a2a'); },
    bush: () => { dot(0, 0, 11, '#3f9c3f'); dot(-2, -2, 7, '#5cbc4f'); },
    tree: t => { dot(3, 5, 21, 'rgb(20 60 20 / .25)'); dot(0, 0, 21, t.dark); dot(-3, -4, 15, t.col); dot(-6, -7, 7, 'rgb(255 255 255 / .22)'); },
    car: t => { box(-23, -9, 50, 26, 8, 'rgb(0 0 0 / .2)'); box(-25, -13, 50, 26, 8, t.col); box(-13, -10, 9, 20, 3, '#26345c'); box(7, -10, 10, 20, 3, '#26345c'); },
    house: t => { box(-38, -30, 88, 72, 4, 'rgb(20 40 20 / .25)'); box(-44, -36, 88, 72, 4, t.col); box(-44, 0, 88, 36, 4, 'rgb(0 0 0 / .16)'); box(-44, -2, 88, 4, 0, 'rgb(255 255 255 / .35)'); box(16, -26, 13, 13, 2, '#7a4a3c'); }
  };
  const add = (k, x, y, a = 0) => things.push({ k, x, y, a, s: 1, col: k === 'tree' ? pick(['#5cbc4f', '#74cc55', '#f0a043']) : k === 'house' ? pick(['#d95f4a', '#5f7fc9', '#e09a4a']) : pick(['#ff4f58', '#3bb4ff', '#ffc41e', '#ffffff', '#9a5cff']), dark: '#3f9440' });
  function build() {
    const r = hero.getBoundingClientRect(), d = Math.min(2, devicePixelRatio || 1); W = r.width; H = r.height; cv.width = W * d; cv.height = H * d; c.setTransform(d, 0, 0, d, 0, 0);
    seed = 4242; things = []; eaten = 0; hole = { x: W * .5, y: Math.min(H * .9, H - 60), r: 17 };
    for (let by = -1; by * BLOCK < H; by++) for (let bx = -1; bx * BLOCK < W; bx++) {
      const X = bx * BLOCK + 40, Y = by * BLOCK + 60, S = BLOCK - ROAD;
      if (rnd() < .55) { add('house', X + 66, Y + 60); add('tree', X + S - 40, Y + 46); add('bush', X + 40, Y + S - 40); }
      else for (let i = 0; i < 4; i++) add('tree', X + 40 + (i % 2) * 110 + rnd() * 24, Y + 44 + (i >> 1) * 110 + rnd() * 20);
      for (let i = 0; i < 4; i++) add(pick(['bush', 'person', 'person', 'cone']), X + 20 + rnd() * (S - 40), Y + S - 16 - rnd() * 50);
      add('car', X + 40 + rnd() * 120, Y - ROAD / 2 - 15, 0); if (rnd() < .7) add('car', X - ROAD / 2 + 16, Y + 60 + rnd() * 90, Math.PI / 2);
      for (let i = 0; i < 3; i++) add('cone', X + 80 + i * 18, Y + S + 12);
    }
    draw();
  }
  function ground() {
    c.fillStyle = '#8fce62'; c.fillRect(0, 0, W, H); c.fillStyle = '#e7dfcb';
    for (let x = -BLOCK + 40 - ROAD; x < W; x += BLOCK) c.fillRect(x - 9, 0, ROAD + 18, H);
    for (let y = -BLOCK + 60 - ROAD; y < H; y += BLOCK) c.fillRect(0, y - 9, W, ROAD + 18);
    c.fillStyle = '#5d6276';
    for (let x = -BLOCK + 40 - ROAD; x < W; x += BLOCK) c.fillRect(x, 0, ROAD, H);
    for (let y = -BLOCK + 60 - ROAD; y < H; y += BLOCK) c.fillRect(0, y, W, ROAD);
    c.strokeStyle = '#fff'; c.lineWidth = 3; c.setLineDash([18, 16]); c.beginPath();
    for (let x = -BLOCK + 40 - ROAD / 2; x < W; x += BLOCK) for (let y = -BLOCK + 60; y < H; y += BLOCK) { c.moveTo(x, y + 22); c.lineTo(x, y + BLOCK - ROAD - 22); }
    for (let y = -BLOCK + 60 - ROAD / 2; y < H; y += BLOCK) for (let x = -BLOCK + 40; x < W; x += BLOCK) { c.moveTo(x + 22, y); c.lineTo(x + BLOCK - ROAD - 22, y); }
    c.stroke(); c.setLineDash([]);
  }
  const put = t => { c.save(); c.translate(t.x, t.y); c.rotate(t.a); c.scale(t.s, t.s); DRAW[t.k](t); c.restore(); };
  function draw() {
    ground(); for (const t of things) if (!t.fall) put(t);
    dot(hole.x, hole.y, hole.r + 6, '#ff4fa3'); const g = c.createRadialGradient(hole.x, hole.y - hole.r * .3, hole.r * .2, hole.x, hole.y, hole.r); g.addColorStop(0, '#0b0624'); g.addColorStop(.75, '#1b0f45'); g.addColorStop(1, '#6b2467'); dot(hole.x, hole.y, hole.r, g);
    c.save(); c.beginPath(); c.arc(hole.x, hole.y, hole.r, 0, 7); c.clip(); for (const t of things) if (t.fall) put(t); c.restore();
  }
  function tick(now) {
    if (paused || !seen || game) return; const dt = Math.min(.05, (now - last) / 1000 || 0); last = now;
    const t = now / 1000, to = aim || { x: W * (.5 + .44 * Math.sin(t * .23)), y: H * (.5 + .42 * Math.sin(t * .31 + 1)) };
    const dx = to.x - hole.x, dy = to.y - hole.y, d = Math.hypot(dx, dy) || 1, v = Math.min(d * 4, aim ? 340 : 120) * dt; hole.x += dx / d * v; hole.y += dy / d * v;
    for (const o of things) {
      const q = Math.hypot(o.x - hole.x, o.y - hole.y);
      if (o.fall) { o.s -= dt * 2.6; o.a += dt * 5; o.x += (hole.x - o.x) * Math.min(1, dt * 9); o.y += (hole.y - o.y) * Math.min(1, dt * 9); }
      else if (KINDS[o.k][0] < hole.r && q < hole.r) { o.fall = 1; eaten += KINDS[o.k][1]; hole.r = Math.min(62, 17 + Math.sqrt(eaten) * 2.6); hud(); }
    }
    things = things.filter(o => o.s > .04); if (things.length < 12) build(); draw(); requestAnimationFrame(tick);
  }
  const start = () => { last = performance.now(); requestAnimationFrame(tick); };
  function hud() { const f = Math.min(1, scrolled); $('fill').style.width = (f * 100) + '%'; $('size').textContent = 'SIZE ' + (1 + Math.floor(f * 12)); $('score').textContent = eaten + Math.round(f * 1000); }
  const motion = () => { $('pause').textContent = paused ? 'Play motion' : 'Pause motion'; $('pause').setAttribute('aria-pressed', paused); if (paused || game) video.pause(); else video.play().catch(() => {}); if (!paused) start(); };
  hero.addEventListener('pointermove', e => { const r = hero.getBoundingClientRect(); aim = { x: e.clientX - r.left, y: e.clientY - r.top }; }); hero.addEventListener('pointerleave', () => { aim = null; });
  $('pause').addEventListener('click', () => { paused = !paused; motion(); });
  addEventListener('scroll', () => { scrolled = scrollY / Math.max(1, document.documentElement.scrollHeight - innerHeight); hud(); }, { passive: true });
  let size; addEventListener('resize', () => { clearTimeout(size); size = setTimeout(() => { if (Math.abs(hero.clientWidth - W) > 1 || Math.abs(hero.clientHeight - H) > 1) build(); }, 150); });
  new IntersectionObserver(([e]) => { const was = seen; seen = e.isIntersecting; if (seen && !was && !paused) start(); }).observe(hero);
  build(); motion(); addEventListener('load', build);

  // Play: on a big enough screen the iPod in the hero becomes the game; phones get the full page.
  const roomy = matchMedia('(min-width: 821px) and (pointer: fine)');
  async function begin(e) {
    if (!roomy.matches) { if (e.currentTarget.id === 'tap') location.href = 'play/'; return; }
    e.preventDefault(); if (game) { document.querySelector('#ipod canvas').focus(); return; } game = true; $('tap').remove(); $('how').textContent = 'Loading the city…';
    const c = document.createElement('canvas'); c.tabIndex = 0; c.setAttribute('role', 'application'); c.setAttribute('aria-label', 'Gulp City. Press Play with the mouse, then steer with the arrow keys or by dragging. P pauses.'); $('ipod').append(c);
    try { game = await play(c); video.pause(); video.hidden = true; document.body.classList.add('playing'); $('pause').hidden = true; $('how').innerHTML = 'Drag, or use the arrow keys. P pauses. <a href="../play/">Bigger screen</a>'; new IntersectionObserver(([x]) => { if (!x.isIntersecting) game.pause(); }).observe(c); }
    catch (x) { c.remove(); game = null; $('how').textContent = x.message || 'The game could not start.'; if (!paused) start(); }
  }
  $('tap').addEventListener('click', begin); $('play-link').addEventListener('click', begin);

  // the number is the game's own for the place: its pictures are named after it
  const CITY = [['Downtown', 'Parks, car parks and office blocks, and the Great Clock in the middle of them. A robot and a skeleton are out for a walk.', 'green', 'pink', 0], ['Bonewood', 'It is always night here. Ghosts, gravestones and pumpkins, and skeletons taller than the lamp posts. Landmark: the Bone King.', 'purple', 'slate', 6], ['Sunny Bay', 'Beach umbrellas and palms, with a giant crab on the promenade. Landmark: the Kraken.', 'blue', 'yellow', 1], ['Dino Valley', 'Huts, tents, temples and nests full of eggs. Mind the big ones. Landmark: the Volcano.', 'green', 'yellow', 7], ['Snowville', 'Penguins, snowy pines and snowmen the size of a house. Landmark: the Yeti.', 'slate', 'blue', 2], ['Whirligig Park', 'Carousels, helter-skelters and popcorn, and an elephant in the road. Landmark: the Big Top.', 'pink', 'blue', 8], ['Neon Night', 'The lights are on, everything glows, and the robots are up late. Landmark: the Mecha.', 'slate', 'purple', 3], ['Dusty Gulch', 'A saloon, rolling tumbleweed and a cactus that walks. Landmark: the Mesa.', 'yellow', 'green', 4], ['Sugar Hills', 'Cookie houses, donut shops, towering cakes and a gingerbread giant. Landmark: the Candy Castle.', 'pink', 'yellow', 5]];
  const tabs = CITY.map((_, i) => i).map(i => $('t' + i));
  function city(i, focus) {
    tabs.forEach((t, k) => { t.setAttribute('aria-selected', k === i); t.tabIndex = k === i ? 0 : -1; }); if (focus) tabs[i].focus();
    document.querySelector('.cities').dataset.city = CITY[i][4]; $('city').setAttribute('aria-labelledby', 't' + i); $('city-text').textContent = CITY[i][1];
    $('s1').src = `../shots/g${CITY[i][4]}_giant.png`; $('s2').src = `../shots/e${CITY[i][4]}_mark.png`; $('s1').alt = 'A giant walking through ' + CITY[i][0]; $('s2').alt = 'The landmark of ' + CITY[i][0]; $('n1').className = 'nano ' + CITY[i][2]; $('n2').className = 'nano ' + CITY[i][3];
  }
  tabs.forEach((t, i) => { t.addEventListener('click', () => city(i)); t.addEventListener('keydown', e => { const d = { ArrowDown: 1, ArrowRight: 1, ArrowUp: CITY.length - 1, ArrowLeft: CITY.length - 1 }[e.key]; if (d) { e.preventDefault(); city((i + d) % CITY.length, true); } }); }); city(0);
})();
