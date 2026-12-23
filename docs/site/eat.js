// "Eat this page": the pointer turns into a hole, and the page is the city.
const reduce = matchMedia('(prefers-reduced-motion: reduce)');
export function feast(begin, end) {
  if (document.querySelector('#plate')) return; begin(); const root = document.documentElement, hud = document.querySelector('#feast'), back = document.querySelector('#spit'), size = document.querySelector('#size'), bar = hud.querySelector('s'), count = document.querySelector('#bitten');
  const plate = document.createElement('div'), mouth = document.createElement('div'); plate.id = 'plate'; mouth.id = 'mouth'; document.body.append(plate, mouth); hud.hidden = false; root.classList.add('feasting');
  const food = new Map(), words = []; let R = 24, area = Math.PI * R * R, x = innerWidth / 2, y = innerHeight / 2, tx = x, ty = y, raf = 0, on = true, level = 1, serve = 0, n = 0;
  const WHOLE = 'main img, main .btn, main .chip, main .tools button, main input, main select, main .tag, main .device, main .iphone, main .nano, main #reel, main .slot, main .pitch, main .maker, main .tools > div, main .paint button, main #trav, main summary, main .where p', near = b => b.bottom > -80 && b.top < innerHeight + 80 && b.width > 1 && b.height > 1;
  /* cut the words that are on the screen loose, and note where everything is */
  function lay() {
    const walk = document.createTreeWalker(document.querySelector('main'), NodeFilter.SHOW_TEXT, { acceptNode: t => t.data.trim() && !t.parentElement.closest('.w, .sr, option, svg, canvas, #reel, .btn, .chip, button, .word, .huge') ? NodeFilter.FILTER_ACCEPT : NodeFilter.FILTER_REJECT }), cut = []; while (walk.nextNode()) { const b = walk.currentNode.parentElement.getBoundingClientRect(); if (near(b)) cut.push(walk.currentNode); }
    for (const t of cut) { const frag = document.createDocumentFragment(), made = []; for (const part of t.data.split(/(\s+)/)) { if (!part) continue; if (/^\s/.test(part)) frag.append(part); else { const s = document.createElement('span'); s.className = 'w'; s.textContent = part; frag.append(s); made.push(s); } } words.push({ parent: t.parentNode, made, text: t.data }); t.replaceWith(frag); }
    for (const el of document.querySelectorAll('main .w, main .word i, main .huge i, ' + WHOLE)) { if (food.has(el)) continue; const b = el.getBoundingClientRect(); if (near(b)) food.set(el, { x: b.left + b.width / 2, y: b.top + scrollY + b.height / 2, w: b.width, h: b.height, gone: null }); }
  }
  function pop(at, text) { const p = document.createElement('div'); p.className = 'pop'; p.textContent = text; document.body.append(p); p.animate([{ transform: `translate(${at[0]}px, ${at[1]}px) scale(.6)` }, { transform: `translate(${at[0]}px, ${at[1] - 70}px) scale(1.15)`, opacity: 1, offset: .6 }, { transform: `translate(${at[0]}px, ${at[1] - 90}px)`, opacity: 0 }], 900).onfinish = () => p.remove(); }
  function tick() {
    if (!on) return; raf = requestAnimationFrame(tick); x += (tx - x) * .3; y += (ty - y) * .3; if (!(serve++ % 20)) lay(); const top = scrollY;
    for (const [el, o] of food) { if (o.gone) continue; const dx = x - o.x, dy = y + top - o.y; if (Math.abs(dx) > R || Math.abs(dy) > R || dx * dx + dy * dy > R * R || Math.hypot(o.w, o.h) * .36 > R) continue;
      o.gone = el.animate([{ transform: 'none' }, { transform: `translate(${dx * .7}px, ${dy * .7}px) rotate(${dx > 0 ? 40 : -40}deg) scale(.6)`, offset: .55 }, { transform: `translate(${dx}px, ${dy}px) rotate(${dx > 0 ? 160 : -160}deg) scale(0)` }], { duration: reduce.matches ? 1 : 420, easing: 'cubic-bezier(.4, 0, .9, .6)', fill: 'forwards' }); n++; area += Math.min(o.w * o.h * .16, area * .22); }
    R += (Math.min(Math.sqrt(area / Math.PI), Math.min(innerWidth, innerHeight) * .4) - R) * .12; mouth.style.width = mouth.style.height = 2 * R + 'px'; mouth.style.transform = `translate(${x - R}px, ${y - R}px)`; count.textContent = n + (n === 1 ? ' bite' : ' bites');
    const g = Math.log2(R / 24) * 3 + 1, l = Math.floor(g); bar.style.width = (g - l) * 100 + '%'; if (l > level) { level = l; pop([x - 40, y - R], 'Size ' + l + '!'); } size.textContent = 'Size ' + level;
  }
  const move = e => { tx = e.clientX; ty = e.clientY; }, key = e => { if (e.key === 'Escape') stop(); }, sized = () => { for (const [el, o] of food) if (!o.gone) food.delete(el); };
  addEventListener('pointermove', move, { passive: true }); plate.addEventListener('pointerdown', move); addEventListener('keydown', key); addEventListener('resize', sized); back.addEventListener('click', stop); back.focus({ preventScroll: true });
  function stop() {
    if (!on) return; on = false; cancelAnimationFrame(raf); removeEventListener('pointermove', move); removeEventListener('keydown', key); removeEventListener('resize', sized); back.removeEventListener('click', stop); hud.hidden = true; plate.remove(); mouth.remove(); root.classList.remove('feasting');
    for (const o of food.values()) if (o.gone) { o.gone.updatePlaybackRate(-1.6); o.gone.play(); }
    setTimeout(() => { for (const o of food.values()) o.gone?.cancel(); for (const w of words) { const first = w.made[0]; if (!first?.isConnected) continue; const r = document.createRange(); r.setStartBefore(first); r.setEndAfter(w.made[w.made.length - 1]); const t = r.toString(); r.deleteContents(); r.insertNode(document.createTextNode(t)); } document.querySelector('main').normalize(); document.querySelector('#eat').focus({ preventScroll: true }); end(); }, 700);
  }
  tick();
}
