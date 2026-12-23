<p align="center"><img src="docs/logo.png" width="440" alt="Gulp City"></p>

<p align="center"><b>You are a hole. Eat the city.</b><br>
An original 3D game for the 7th generation iPod nano, running on <a href="https://github.com/nfzerox/NanoApps">NanoApps</a>. An iPhone version is <a href="https://srg-sphynx.github.io/GulpCity/#next">on its way</a>.</p>

<p align="center">
<a href="https://github.com/srg-sphynx/GulpCity/actions/workflows/ci.yml"><img src="https://github.com/srg-sphynx/GulpCity/actions/workflows/ci.yml/badge.svg" alt="Test status"></a>
<a href="https://github.com/srg-sphynx/GulpCity/releases"><img src="https://img.shields.io/github/v/release/srg-sphynx/GulpCity?label=release&color=ff4fa3" alt="Latest release"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/licence-MIT-4b3cb0" alt="MIT licence"></a>
</p>

<p align="center"><b><a href="https://srg-sphynx.github.io/GulpCity/play/">Play in your browser</a> · <a href="https://srg-sphynx.github.io/GulpCity/">Website</a> · <a href="https://github.com/srg-sphynx/GulpCity/releases">Download</a> · <a href="#install">Install</a> · <a href="#build-it-yourself">Build</a></b></p>

![Dino Valley, Bonewood, a Gold Rush in Sugar Hills and the Kraken going down](docs/lineup.png)

> [!NOTE]
> **Versions up to 1.0.0 have been played on a real iPod nano 7 (2012 model).** 1.3.0 passes every automatic test and still needs its first try on one. The 2015 model hasn't been tried yet. If you have one, please [tell us how it goes](https://github.com/srg-sphynx/GulpCity/issues/new/choose).

## The game

<img src="docs/gameplay.gif" width="240" align="right" alt="Gameplay in all nine places">

Start with traffic cones, grow, and finish with the Kraken.

- **Four modes:** Journey (three goals open the next place), Battle (be the biggest of eight), Ultimate (grow until you can swallow the landmark) and Black Hole (start huge and eat it all)
- **Six twists** for a quick round: Monster Night, Gold Rush, Bomb Squad, Floaty, Rush and Wish List. One of them pays extra each day
- **Nine places:** Downtown, Bonewood, Sunny Bay, Dino Valley, Snowville, Whirligig Park, Neon Night, Dusty Gulch and Sugar Hills, each with a landmark of its own
- **Giants** that walk the streets: skeletons, dinosaurs, robots, a crab, an elephant and more
- **113 kinds of 3D objects** that rock, topple, roll, get knocked about and fall in
- **Four power-ups:** Magnet, Turbo, Giant and Freeze
- **Seven rivals** that hunt smaller holes and run from bigger ones
- **24 hole designs**, changing goals, player levels and records
- **Drag or tilt** to move, with a sensitivity setting for each
- **Settings** for camera distance, rival strength, power-ups, screen shake and more
- **[Playable in a browser](https://srg-sphynx.github.io/GulpCity/play/)**, on a computer or a phone
- **No sound**, on purpose

<br clear="right">

![The title, the goals of a place, the hole designs and the settings](docs/menus.png)

<sub>The game's own code drew these pictures on a Mac at the nano's 240 × 432 resolution. The iPods around them are a mockup.</sub>

## Will it run on yours?

| iPod | Works? | Notes |
|---|---|---|
| nano 7, 2012 model | Yes | 1.0 was played on a real one. Came with software 1.0.x |
| nano 7, 2015 model | Untested | NanoApps uses the same system and app files on it, so it should work. Came with software 1.1.x |
| nano 1 to 6, classic, shuffle, touch | No | NanoApps doesn't support them |

You also need:

- **[NanoApps](https://github.com/nfzerox/NanoApps)** on the iPod. It is based on Apple's 1.1.2 software. Gulp City was built against release `da072f0` (19 December 2026).
- A computer that shows the iPod as a disk (Mac or Windows), a Lightning cable that carries data, and about 600 KB free.

To see an iPod's software version, open Settings > General > About.

## Install

**You already have NanoApps**

1. Download the zip from [Releases](https://github.com/srg-sphynx/GulpCity/releases) and unzip it.
2. Connect the iPod. It appears as a disk.
3. Copy the whole `Gulp City.nanoapp` folder into the iPod's `Apps` folder.
4. Eject the iPod and unplug it.
5. Open Gulp City from the Home Screen. If the icon isn't there, open Settings and go back Home, or restart the iPod.

**Your iPod is still stock**

Installing NanoApps replaces the iPod's system software, which carries some risk. Copy your things off first, make sure you know whether you have the 2012 or the 2015 model, and follow the [official NanoApps instructions](https://github.com/nfzerox/NanoApps#download-and-install-nanoapps). Then use the steps above.

**Updating and removing:** replace or delete the `Gulp City.nanoapp` folder. Progress lives in `Data/GulpCity` and survives both.

**Trouble?** See [the help section](https://srg-sphynx.github.io/GulpCity/#help).

## Build it yourself

You need git, make, Python 3 and the ARM compiler.

```bash
# macOS
brew install arm-none-eabi-gcc
# Debian or Ubuntu
sudo apt install gcc-arm-none-eabi qemu-user make python3-pyelftools
```

On a Mac, also install `pyelftools` with pip, in a virtual environment if Homebrew's Python asks for one. Then:

```bash
./build.sh --test
```

This downloads the tested version of the NanoApps SDK, builds the app, opens it in an ARM emulator, and puts the zip in `dist/`. Leave out `--test` if you have neither `qemu-arm` nor Docker.

The game's own tests need only clang:

```bash
app/host/run.sh
```

The browser version needs only clang and Python. It writes `docs/game/gulp.wasm`; Node tests it:

```bash
app/web/build.sh && node app/host/web_test.mjs
```

Apple's clang and most Linux ones can do this. To try the page, run `python3 -m http.server` in `docs` and open the address it prints.

### The website

`python3 app/web/site.py` writes the front page from its lists of places, modes, questions and next steps, so all of it is plain text that search engines can read. `node app/web/font.mjs docs/site/gulp.woff2` turns the game's own letters into the web font. The live city on that page is the iPhone game's engine ([`docs/city`](docs/city)); its source isn't in this repository yet.

### How it's put together

| Folder | What's in it |
|---|---|
| [`app/core`](app/core) | The game in plain C: no operating system calls, no memory allocation, no graphics API |
| [`app/nano`](app/nano) | The iPod layer: OpenGL ES 1.1, touch, tilt and saves |
| [`app/web`](app/web) | The browser layer: the same core as WebAssembly, drawn with WebGL by [`docs/game/game.js`](docs/game/game.js) |
| [`app/art`](app/art) | Code that paints every texture and letter and builds the models |
| [`app/host`](app/host) | Tests, a software renderer and the emulated launch |
| [`docs`](docs) | The website: the front page, the [iPod guide](docs/ipod) and the [player](docs/play) |
| [`media`](media) | Scripts for the screenshots, video and release zip |

Two things about the nano shaped the code:

- **Its graphics chip restarts the iPod if a frame asks too much of it.** [`core/r.h`](app/core/r.h) keeps every frame to 1,250 triangles and drops slivers, and the tests check every frame.
- **Its launcher starts apps in Thumb mode.** The game is ARM code for floating-point speed, so the entry point is built separately, and the build stops if it ever isn't Thumb.

The core is kept separate so the game can move elsewhere: the browser version was the first example, and an iPhone game with a new engine is being tested now. See [`app/README.md`](app/README.md).

## Contributing

Reports from the 2015 model are the most useful thing right now. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence and credits

[MIT](LICENSE). It runs on [NanoApps](https://github.com/nfzerox/NanoApps) by nfzerox and contributors, also MIT; see [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).

Gulp City is an independent project, not affiliated with or endorsed by Apple. iPod, iPod nano, iPhone and Lightning are trademarks of Apple Inc.
