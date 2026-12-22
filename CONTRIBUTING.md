# Contributing

## Tell us how it runs

Open an [issue](https://github.com/srg-sphynx/GulpCity/issues/new/choose) with your model (2012 or 2015), your NanoApps release, and what happened. "It works" is useful too. If the iPod has a `Data/GulpCity/log.txt`, attach it: it holds frame times and graphics errors, nothing personal.

## Change the game

1. Run `app/host/run.sh`. It plays several rounds with bots, taps at random and damages saves, in about 10 seconds.
2. Run `./build.sh --test`. It opens the finished app the way the iPod's launcher does.
3. If you changed `core/`, run `app/web/build.sh` and `node app/host/web_test.mjs`, and commit the new `docs/game/gulp.wasm`.
4. Open a pull request. The same checks run there.

Please keep to these rules, because breaking them restarts people's iPods:

- Draw only through `core/r.h`, and don't raise its limits.
- Keep operating system calls, memory allocation and graphics calls out of `core/`.
- Keep floating-point code out of Thumb code. The build checks this.

`app/core/assets.h` is generated. Change `app/art/` and run `make art` in a build folder instead.

Art, names and ideas must be your own or free to use.
