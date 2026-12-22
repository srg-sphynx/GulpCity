# Gulp City: the source

You are a hole in a busy city. Swallow small things to grow, then cars, houses, towers and
the other holes. No sound. An original game for the iPod nano (7th generation, 2012),
written so that it can move to iPhone.

- **Modes:** Classic (biggest after 2 minutes), Battle (last hole standing), Solo (eat as much as you can, for stars), Rush (every bite wins time), Wish List (find what it asks for), Relax (no clock)
- **Cities:** Downtown, Sunny Bay, Snowville, Neon Night, Dusty Gulch, Sugar Hills, Moon Base (levels 2 to 7)
- 24 hole designs to buy with coins, 3 changing goals, player levels, records; drag or tilt to move

## Layout
| Folder | What |
|---|---|
| `art/` | Paints every texture, letter and icon and builds the 83 models. `make art` writes `core/assets.h` |
| `core/` | The game: plain C, no OS or graphics calls. `core/gulp.h` is all a platform needs to know |
| `nano/` | The iPod layer: OpenGL ES 1.1, touch, tilt, saves (`/Data/GulpCity`) |
| `web/` | The browser version: `web/build.sh` compiles the same core to `docs/game/gulp.wasm` with clang alone |
| `host/` | Runs it on a Mac: `host/run.sh` tests, `web_test.mjs` tests the browser version, `shots.c` screenshots, `balance.c` whole rounds, `icon.c` the icon |

## Moving to iPhone
Write one file like `nano/gulpcity.c` that draws the returned lists with Metal; compile the core
with `-DGC_BIG` and pass `max_tris = 20000`. `shots 1179 2556 20000` already renders it that way.
Export the atlases larger from `art/` (they are drawn as shapes) for sharper letters.

## Building for the iPod
Run `./build.sh --test` in the top folder. It puts this folder inside a NanoApps tree, runs `make`,
`host/launch.sh` and `package.py`, and leaves the result in `dist/`.
`launch.sh` opens the finished file in an ARM emulator (Docker) the way the iPod's launcher does and
plays a round; run it before every install. The launcher enters apps in Thumb state, so the SDK and
entry point are Thumb and only the game is ARM code; the first version was all ARM and restarted the
iPod when opened. The graphics driver restarts the iPod if it is
given too many or too thin triangles; `core/r.h` explains the limits and enforces them.
