#!/usr/bin/env python3
"""Writes docs/index.html from the facts below, so that every place, mode and answer is plain text in the page. Run: python3 app/web/site.py"""
import json, re, pathlib
ROOT = pathlib.Path(__file__).resolve().parents[2] / 'docs'
URL, GIT = 'https://srg-sphynx.github.io/GulpCity/', 'https://github.com/srg-sphynx/GulpCity'
ZIP = GIT + '/releases/download/v1.3.0/Gulp-City-v1.3.0.zip'
TITLE = 'Gulp City: the hole game for iPhone and iPod nano'
ABOUT = 'You are a hole. Eat the city. Play the iPod nano original free in your browser, steer the iPhone game live on this page, and see what comes next.'
# id, name, hint, landmark, its model, theme, colour, hour (0 dawn, 1 day, 2 dusk, 3 night), weather
PLACES = [
 ('downtown', 'Downtown', 'Towers, a river, and giants in the streets', 'The Spire', 183, 0, '2fa8ff', '', 'own'),
 ('maple-bend', 'Maple Bend', 'A quiet suburb where no street is straight', 'The Town Clock', 184, 0, '3fa85a', 1, 'clear'),
 ('bonewood', 'Bonewood', 'Skeletons taller than the houses', 'The Bone King', 196, 6, '8a5cd6', '', 'own'),
 ('sunny-bay', 'Sunny Bay', 'A long beach, three islands and what rises from the sea', 'The Kraken', 186, 1, '18b9d4', '', 'own'),
 ('roundel-cross', 'Roundel Cross', 'Avenues round one great circle, and roads round those', 'The Grand Arch', 185, 0, '2fa8ff', 1, 'own'),
 ('dino-valley', 'Dino Valley', 'They were here first', 'Mount Rumble', 197, 7, '4aa84f', '', 'own'),
 ('snowville', 'Snowville', 'A village, a frozen lake and penguins', 'The Frost Giant', 188, 2, '6f9fe6', '', 'own'),
 ('harbour-curve', 'Harbour Curve', 'Follow the coast from the beach to the docks, and out to the island', 'Harbour Hall', 187, 1, '18adb8', 1, 'own'),
 ('whirligig-park', 'Whirligig Park', 'Every ride there is, all at once', 'The Great Wheel', 198, 8, 'ff5d9e', '', 'own'),
 ('neon-night', 'Neon Night', 'Signs, rain and a sleeping giant', 'The Mecha', 190, 3, '9145e0', '', 'own'),
 ('whistle-junction', 'Whistle Junction', 'Mind the trains, then eat them', 'The Iron Tower', 189, 2, '6f9fe6', '', 'own'),
 ('dusty-gulch', 'Dusty Gulch', 'Gold rush by the pyramid', 'The Great Pyramid', 192, 4, 'e0812f', '', 'own'),
 ('neon-interchange', 'Neon Interchange', 'Fast roads, wet lights and hungry rivals', 'The Halo', 191, 3, '9145e0', '', 'own'),
 ('sugar-hills', 'Sugar Hills', 'Four sweet towns and a castle', 'The Sugar Castle', 193, 5, 'ff6fae', '', 'own'),
 ('cloudport', 'Cloudport', 'Clear the runway before the last plane lands', 'The Sky Needle', 194, 1, 'ff8a2b', 0, 'clear'),
 ('gulp-metropolis', 'Gulp Metropolis', 'The whole city: river, rails, runway and all', 'The Globe', 195, 0, 'ff5d7a', 2, 'clear')]
MODES = [('Journey', 'Reach the goals to open the next place.', 'Sixteen places in a row, each with its own shopping list. Cloudport wants ten luggage carts, six small planes and two airliners.', 'a-journey', 'The goals of Cloudport', 'ff8a2b'),
 ('Battle', 'Be the biggest when the clock stops.', 'You against hungry rivals. Anything smaller than you is lunch, and so are they. So are you.', 'a-neon', 'A battle in Neon Night', 'ff5d7a'),
 ('Ultimate', 'Grow until you can swallow the landmark.', 'One landmark in every place, and all of it goes down: spire, volcano, Kraken.', 'a-ultimate', 'Going after the Kraken in Sunny Bay', 'e0453f'),
 ('Black Hole', 'Start huge and eat the whole place.', 'No waiting. You begin as a disaster and work up from there.', 'a-blackhole', 'Black Hole in Sugar Hills', '5b35c4')]
TWISTS = [('Monster Night', 'Giants march in. Swallow them all!', '6a4fd8'), ('Gold Rush', 'Follow the coins. Only gold counts!', 'e0a012'), ('Bomb Squad', 'Eat everything but the bombs', 'd9475c'), ('Floaty', 'Things weigh nothing and drift your way', '2fa8ff'), ('Rush', 'Every good bite wins you time', '4fae3a'), ('Wish List', 'Find what the city asks for', 'd659d0')]
BITES = [(.5, 'Traffic cone'), (1.1, 'Park bench'), (2.15, 'Car'), (3.8, 'Bus'), (5.5, 'House'), (9, 'Office tower'), (25, 'The Spire')]
ROAD = [
 ('done', 'Out now', 'The iPod nano original', 'Nine places, four modes and six twists on a 2.5-inch screen. Version 1.3 is free and open source.', 'ipod/', 'See the iPod version'),
 ('done', 'Built', 'The iPhone game', 'Rebuilt on a new engine: sixteen places, giants that walk the streets, weather, and buildings that lean, tip and fall in.', '', ''),
 ('now', 'Happening now', 'Playing it on real iPhones', 'Tuning how it feels under a thumb, and keeping it smooth and cool. Everything after this waits for it.', '', ''),
 ('next', 'Next', 'The App Store', 'The first release you can download. No date yet: it ships when it is good.', '', ''),
 ('next', 'After that', 'A new season', 'New places with their own things to eat and their own giants. Perhaps a new twist too.', '#maker', 'Design one yourself'),
 ('later', 'Later', 'Places that just arrive', 'New places without waiting for an app update, and events that last a few days.', '', '')]
FAQ = [
 ('What is Gulp City?', 'Gulp City is a game where you are a hole in the ground. Small things fall in, you grow, and then bigger things fall in. It starts with traffic cones and ends with a landmark. It began on the iPod nano, and the iPhone version is being tested now.'),
 ('Is Gulp City on the App Store?', 'Not yet. The iPhone game is built and being tested on real phones. This page will say so when it is out. Until then you can play the iPod original in your browser.'),
 ('Is the city on this page the real game?', 'It is the iPhone game\'s own engine, running in your browser on a smaller map. The crowds, the traffic and the falling buildings are worked out the same way. The picture is drawn by a lighter version made for the web, so the app looks better still. The places here are miniatures.'),
 ('Which iPod runs Gulp City?', 'The 7th generation iPod nano with NanoApps installed. It has been played on a real 2012 model. The 2015 model should work but nobody has tried it yet. Other iPods can\'t run it.'),
 ('What does it cost?', 'The iPod version and the browser version are free and open source. The price of the iPhone app has not been decided.'),
 ('Does it collect anything about me?', 'This site has no analytics, no cookies and no sign-in. The browser game saves your progress in your own browser and sends it nowhere.')]

e = lambda s: s.replace('&', '&amp;').replace('"', '&quot;')
pic = lambda name, w, h, alt, lazy=True, cls='': f'<picture><source type="image/avif" srcset="site/img/{name}.avif"><img{f" class={cls}" if cls else ""} src="site/img/{name}.jpg" width="{w}" height="{h}" alt="{e(alt)}"{" loading=lazy decoding=async" if lazy else ""}></picture>'
words = 'GULP CITY'
letters = ''.join(f'<i data-c="{c}">{c}</i>' if c != ' ' else '<br>' for i, c in enumerate(words))
places = '\n'.join(f'      <button type="button" class="chip" style="--c:#{c}" data-t="{t}" data-m="{m}" data-h="{h}" data-w="{w}" data-hint="{e(hint)}" data-mark="{mark}" data-id="{i}"{" aria-pressed=true" if k == 0 else " aria-pressed=false"}>{n}</button>' for k, (i, n, hint, mark, m, t, c, h, w) in enumerate(PLACES))
cards = '\n'.join(f'    <li class="card" style="--c:#{c}"><button type="button" aria-label="Swallow {e(mark)}">{pic("p-" + i, 800, 500, f"{mark} in {n}")}<b class="maw" aria-hidden="true"></b></button><h3>{mark}</h3><p><b>{n}.</b> {hint}.</p></li>' for i, n, hint, mark, m, t, c, h, w in PLACES)
modes = '\n'.join(f'      <article class="mode" style="--c:#{c}" data-k="{k}"><h3>{n}</h3><p class="big">{a}</p><p>{b}</p></article>' for k, (n, a, b, i, alt, c) in enumerate(MODES))
screens = '\n'.join(f'          <div class="scr{" on" if k == 0 else ""}">{pic(i, 600, 1304, alt)}</div>' for k, (n, a, b, i, alt, c) in enumerate(MODES))
twists = '\n'.join(f'        <li style="--c:#{c}"><b>{n}</b><span>{h}</span></li>' for n, h, c in TWISTS)
bites = '\n'.join(f'      <li data-r="{r}"><b>{n}</b></li>' for r, n in BITES)
road = '\n'.join(f'    <li class="stop {s}"><span class="tag">{w}</span><h3>{t}</h3><p>{p}</p>' + (f'<a class="go-on" href="{l}">{a}</a>' if l else '') + '</li>' for s, w, t, p, l, a in ROAD)
faq = '\n'.join(f'    <details><summary>{q}</summary><p>{a}</p></details>' for q, a in FAQ)
opts = lambda l: ''.join(f'<option value="{v}">{n}</option>' for v, n in l)
marks = [(m, mark) for _, _, _, mark, m, *_ in PLACES]
themes = [(0, 'Town'), (1, 'Beach'), (2, 'Snow'), (3, 'Neon'), (4, 'Desert'), (5, 'Candy'), (6, 'Spooky'), (7, 'Jungle'), (8, 'Fairground')]
ld = [{'@context': 'https://schema.org', '@type': 'WebSite', 'name': 'Gulp City', 'url': URL, 'description': ABOUT},
 {'@context': 'https://schema.org', '@type': ['VideoGame', 'WebApplication'], 'name': 'Gulp City', 'url': URL + 'play/', 'image': URL + 'social.jpg', 'description': 'A casual 3D game where you are a hole that swallows a city. Playable in the browser and on the 7th generation iPod nano.', 'genre': ['Casual', 'Arcade'], 'gamePlatform': ['iPod nano (7th generation)', 'Web browser'], 'applicationCategory': 'GameApplication', 'operatingSystem': 'Any', 'browserRequirements': 'Needs JavaScript and WebGL', 'softwareVersion': '1.3.0', 'downloadUrl': ZIP, 'license': 'https://opensource.org/licenses/MIT', 'playMode': 'SinglePlayer', 'inLanguage': 'en', 'isAccessibleForFree': True, 'offers': {'@type': 'Offer', 'price': '0', 'priceCurrency': 'USD'}},
 {'@context': 'https://schema.org', '@type': 'FAQPage', 'mainEntity': [{'@type': 'Question', 'name': q, 'acceptedAnswer': {'@type': 'Answer', 'text': a}} for q, a in FAQ]}]

html = f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>{TITLE}</title>
<meta name="description" content="{ABOUT}">
<link rel="canonical" href="{URL}">
<meta property="og:type" content="website">
<meta property="og:site_name" content="Gulp City">
<meta property="og:title" content="You are a hole. Eat the city.">
<meta property="og:description" content="{ABOUT}">
<meta property="og:url" content="{URL}">
<meta property="og:image" content="{URL}social.jpg">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta property="og:image:alt" content="A pink-rimmed hole at a city crossing under the words Gulp City">
<meta name="twitter:card" content="summary_large_image">
<meta name="theme-color" content="#1a1440">
<link rel="icon" href="icon.png">
<link rel="apple-touch-icon" href="icon.png">
<script>document.documentElement.classList.add('js');if(/^#(install|check|help|cities|modes)$/.test(location.hash))location.replace('ipod/'+location.hash)</script>
<link rel="preload" href="site/gulp.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="site/site.css">
{chr(10).join('<script type="application/ld+json">' + json.dumps(x, separators=(",", ":")) + '</script>' for x in ld)}
</head>
<body>
<a class="skip" href="#phone">Skip the live city</a>
<div id="stage" aria-hidden="true">
  <picture id="poster"><source media="(max-aspect-ratio: 4/5)" type="image/avif" srcset="site/img/hero-m.avif"><source type="image/avif" srcset="site/img/hero.avif"><img src="site/img/hero.jpg" width="1600" height="1000" alt="" fetchpriority="high"></picture>
  <canvas id="city"></canvas>
  <div id="rim"></div>
</div>

<nav id="bar" aria-label="Main">
  <a class="home" href="#top"><img src="icon.png" width="44" height="44" alt="Gulp City, to the top"></a>
  <button id="menu" class="pill" type="button" aria-expanded="false" aria-controls="links">Menu</button>
  <div id="links"><a href="#places">Places</a><a href="#phone">iPhone</a><a href="#play">Ways to play</a><a href="#ipod">iPod</a><a href="#next">What's next</a><a href="#faq">Questions</a></div>
  <span class="gap"></span>
  <button id="motion" class="pill round" type="button" aria-pressed="false" aria-label="Pause motion" title="Pause motion"><svg viewBox="0 0 24 24" aria-hidden="true"><path class="p1" d="M7 5h4v14H7zM13 5h4v14h-4z"/><path class="p2" d="M8 5l11 7-11 7z"/></svg></button>
  <button id="eat" class="pill" type="button">Eat this page</button>
  <a class="pill go" href="play/">Play now</a>
</nav>
<div id="rail" aria-hidden="true"><i></i></div>

<main>
<header id="top" class="act">
  <div class="pin hero">
    <div class="title">
      <h1><span class="sr">Gulp City: the hole game for iPhone and iPod nano</span><span class="word" aria-hidden="true">{letters}</span></h1>
      <div class="pitch">
        <p class="say">You are a hole. Eat the city.</p>
        <p>It started on an iPod nano. Now it is growing up on iPhone.</p>
        <p class="acts"><a class="btn go" href="play/">Play the original free</a><a class="btn" href="#next">See what's next</a></p>
        <p class="note" id="live">The iPhone game is in testing and not on the App Store yet.</p>
      </div>
    </div>
  </div>
</header>

<section id="grow" class="act" aria-labelledby="grow-h">
  <div class="pin">
    <div class="grow">
      <h2 id="grow-h" class="out">Start small</h2>
      <p class="meter" aria-hidden="true"><b id="wide">2.3</b><span>metres wide</span></p>
      <p class="sr">You grow as you eat. This is the order things start to fit.</p>
      <ol id="bites">
{bites}
      </ol>
    </div>
  </div>
</section>

<section id="places" class="act" aria-labelledby="places-h">
  <div class="pin">
    <div class="where">
      <p class="kick">Sixteen places to eat</p>
      <h2 id="places-h" class="out">Downtown</h2>
      <p id="hint">Towers, a river, and giants in the streets</p>
      <p class="mark">Swallow <b id="mark">The Spire</b> to win</p>
      <p class="note" id="how"></p>
    </div>
    <div class="tools" aria-label="Play with this place">
      <div class="dial"><input id="sun" type="range" min="0" max="3" step="0.01" value="1" aria-label="Time of day"><output id="clock" for="sun">Day</output></div>
      <div class="sky" role="group" aria-label="Weather"><button type="button" data-w="clear" aria-pressed="false">Clear</button><button type="button" data-w="rain" aria-pressed="false">Rain</button><button type="button" data-w="snow" aria-pressed="false">Snow</button><button type="button" data-w="wind" aria-pressed="false">Wind</button></div>
      <div class="toys" role="group" aria-label="Drop something from the sky"><span>Drop a</span><button type="button" data-d="DUCK" data-c="ffffff">Duck</button><button type="button" data-d="BUS" data-c="ff4b4b">Bus</button><button type="button" data-d="REX" data-c="ffffff">T. rex</button><button type="button" data-d="UFO" data-c="ffffff">UFO</button></div>
    </div>
    <div class="chips" role="group" aria-label="Places">
{places}
    </div>
  </div>
</section>

<div class="under">
<section id="phone" aria-labelledby="phone-h">
  <div class="wrap morph">
    <div class="say-side">
      <h2 id="phone-h">Same hunger, bigger plate</h2>
      <p class="lead">The original fits a whole city into 470 KB and a screen the size of a matchbox. The iPhone game keeps the idea and rebuilds everything else. Drag to grow one into the other.</p>
      <label class="slide"><span>iPod nano</span><input id="mix" type="range" min="0" max="100" value="100" aria-label="From iPod nano to iPhone"><span>iPhone</span></label>
      <dl id="facts">
        <div><dt>Places</dt><dd data-a="9" data-b="16">16</dd></div>
        <div><dt>Kinds of things to eat</dt><dd data-a="113" data-b="200">200</dd></div>
        <div><dt>Triangles in a picture</dt><dd data-a="1250" data-b="400000" data-pre="up to " data-pre-b="about ">about 400,000</dd></div>
        <div><dt>Weathers</dt><dd data-a="0" data-b="7">7</dd></div>
        <div><dt>Physics steps a second</dt><dd data-b="120" data-a="0">120</dd></div>
      </dl>
    </div>
    <div class="device" id="device" style="--m:1">
      <div class="glass"><div class="pics"><img class="small" src="shots/g7_giant.png" width="480" height="864" alt="Gulp City on an iPod nano" loading="lazy" decoding="async">{pic("a-dino", 600, 1304, "Gulp City on an iPhone: a hole swallowing Dino Valley")}</div></div>
    </div>
  </div>

  <div class="wrap"><h2>Everything here is food</h2><p class="lead">Every place has one landmark, and it goes down last. Tap one to swallow it. <b id="ate" aria-live="polite"></b></p></div>
  <ul class="cards" id="cards" tabindex="0" aria-label="The landmarks">
{cards}
  </ul>

  <div class="wrap craft">
    <h2>Made by hand, all the way down</h2>
    <ul class="facts2">
      <li><b>Buildings fall like buildings.</b> Undermine a corner and a tower leans, tips and goes in sideways, knocking the street about as it does.</li>
      <li><b>People live there.</b> They walk dogs, wait for the lights, and run when you arrive.</li>
      <li><b>The sky changes.</b> Dawn to night, with rain, snow, mist, wind and storms.</li>
      <li><b>No sound files.</b> Every gulp, crash and tune is made by the app while you play.</li>
      <li><b>24 holes to wear.</b> Earn coins and pick a new rim.</li>
      <li><b>Even the letters are home-made.</b> This typeface was drawn stroke by stroke for the iPod game.</li>
    </ul>
  </div>
</section>

<section id="play" aria-labelledby="play-h">
  <div class="wrap modes">
    <div class="mode-list">
      <h2 id="play-h">Four ways to be hungry</h2>
{modes}
    </div>
    <div class="mode-phone" aria-hidden="true"><div class="iphone"><div class="glass">
{screens}
    </div></div></div>
  </div>
  <div class="wrap slot-wrap">
    <div>
      <h2>And six twists</h2>
      <p class="lead">Short, silly rounds with one rule changed. The game picks a new one every day.</p>
      <p id="today" class="today" hidden></p>
    </div>
    <div class="slot">
      <ul id="reel">
{twists}
      </ul>
      <button id="spin" type="button" class="btn go">Spin</button>
    </div>
  </div>
</section>

<section id="ipod" aria-labelledby="ipod-h">
  <div class="wrap nano-row">
    <div class="nano-side">
      <div class="nano" id="nano"><img src="shots/title.png" width="480" height="864" alt="The title screen of Gulp City on an iPod nano" loading="lazy" decoding="async"><button id="boot" type="button"><span>Play</span></button></div>
      <div class="paint" role="group" aria-label="iPod colour"><button type="button" data-n="" style="--c:#7ac36a" aria-pressed="true" aria-label="Green"></button><button type="button" data-n="blue" style="--c:#4aa3df" aria-pressed="false" aria-label="Blue"></button><button type="button" data-n="pink" style="--c:#ef6a9e" aria-pressed="false" aria-label="Pink"></button><button type="button" data-n="yellow" style="--c:#f2c230" aria-pressed="false" aria-label="Yellow"></button><button type="button" data-n="purple" style="--c:#9b74d6" aria-pressed="false" aria-label="Purple"></button><button type="button" data-n="slate" style="--c:#555a66" aria-pressed="false" aria-label="Slate"></button></div>
    </div>
    <div>
      <h2 id="ipod-h">It began on an iPod nano</h2>
      <p class="lead">A 2.5-inch screen from 2012, no app store, and a graphics chip that restarts the iPod if you ask for too much. So naturally it got a 3D city.</p>
      <p>The iPod beside this is running the real thing, the same C code an iPod runs. Press Play and drag to move. Nine places, four modes and six twists, free and open source.</p>
      <p class="acts"><a class="btn go" href="play/">Play it full size</a><a class="btn" href="ipod/">Put it on your iPod</a></p>
      <p class="more"><a href="ipod/#check">Will it run on mine?</a> <a href="{ZIP}">Download 1.3</a> <a href="{GIT}">Source on GitHub</a></p>
      <p id="nano-how" role="status"></p>
    </div>
  </div>
</section>

<section id="next" aria-labelledby="next-h">
  <div class="wrap"><h2 id="next-h">What's next</h2><p class="lead">One developer, one hungry hole, and a road ahead. This is where things stand.</p></div>
  <ol class="road" id="road">
    <svg id="lane" aria-hidden="true"><path class="kerb"/><path class="tar"/><path class="dash"/></svg><div id="trav" aria-hidden="true"></div>
{road}
  </ol>
</section>
</div>

<section id="maker" class="act" aria-labelledby="maker-h">
  <div class="pin">
    <form class="maker" id="make">
      <h2 id="maker-h" class="out">Design the next place</h2>
      <p>Pick the parts and the engine builds it behind this panel. If you like it, send it over.</p>
      <label>Called <input name="name" maxlength="28" value="Hungry Heights" autocomplete="off"></label>
      <div class="two"><label>Looks like <select name="t">{opts(themes)}</select></label><label>Landmark <select name="m">{opts(marks)}</select></label>
      <label>Time <select name="h">{opts([('', 'As it comes'), (0, 'Dawn'), (1, 'Day'), (2, 'Dusk'), (3, 'Night')])}</select></label><label>Weather <select name="w">{opts([('own', 'As it comes'), ('clear', 'Clear'), ('rain', 'Rain'), ('snow', 'Snow'), ('wind', 'Wind')])}</select></label></div>
      <p class="acts"><button class="btn" type="button" id="dice">Surprise me</button><button class="btn go" type="submit">Send the idea</button><button class="btn" type="button" id="share">Copy a link</button></p>
      <p class="note" id="made" role="status">Sending opens GitHub with your idea filled in. You need an account there.</p>
    </form>
  </div>
</section>

<section id="faq" class="last" aria-labelledby="faq-h">
  <div class="wrap">
    <h2 id="faq-h">Questions</h2>
{faq}
  </div>
  <footer>
    <div class="wrap foot">
      <p>Gulp City is an independent, original game made by <a href="https://github.com/srg-sphynx">srg-sphynx</a>. The iPod version is open source under the MIT licence and runs on <a href="https://github.com/nfzerox/NanoApps">NanoApps</a>.</p>
      <p><a href="play/">Play in the browser</a> <a href="ipod/">iPod version</a> <a href="{GIT}">GitHub</a> <a href="{GIT}/issues/new/choose">Report a problem</a></p>
      <p>Not affiliated with or endorsed by Apple. iPod, iPod nano, iPhone and App Store are trademarks of Apple Inc.</p>
    </div>
    <p class="huge" id="huge" aria-hidden="true">{''.join(f'<i>{c}</i>' if c != ' ' else ' ' for c in words)}</p>
  </footer>
</section>
</main>

<div id="feast" hidden><p><b id="size">Size 1</b><i><s></s></i><span id="bitten">0</span></p><button type="button" id="spit" class="btn go">Put it all back</button></div>
<script type="module" src="site/site.js"></script>
</body>
</html>
'''
(ROOT / 'index.html').write_text(html)
print('index.html', len(html), 'bytes')
