#!/bin/bash
# Builds and runs every test, in parallel. Usage: host/run.sh [work dir]
cd "$(dirname "$0")/.." || exit 1
T="${1:-$(mktemp -d)}"; mkdir -p "$T"
F="-O1 -g -Wall -Wextra -Wno-unused-function -Wno-missing-braces -Wno-unused-parameter -Wno-misleading-indentation -fno-sanitize-recover=undefined -fsanitize=address,undefined"
# the iPod layer with its SDK includes taken out and a way to forget everything, as a relaunch does
sed -e '/#include "hb_/d; /#include "gl.h"/d; s/#include "..\/core\/gulp.h"//' -e 's/((instance_fn)(0x0842ae80u | 1u))()/0/' nano/gulpcity.c > "$T/hidden.h"
{ echo 'typedef struct { int16_t x, y; int down; } hb_spoint_t; static void hb_surface_touch_read(hb_spoint_t *o) { o->x = (int16_t)T[0]; o->y = (int16_t)T[1]; o->down = T[2]; }'; cat "$T/hidden.h"; echo 'static void nano_reset(void) { stage = started = slot = awake_set = 0; ln = 0; frames = slow = worst = errors = most = work_max = refused = 0; work_sum = 0; }'; } > "$T/h2" && mv "$T/h2" "$T/hidden.h"
sed 's/#include "..\/nano\/hidden.h"/#include "hidden.h"/' host/nano_test.c > "$T/nano_test.c"
clang $F host/test.c -o "$T/test" -lm & clang $F -Wno-unused-variable -I"$T" -Ihost -x c "$T/nano_test.c" -include /dev/null -iquote . -o "$T/nano" -lm & wait
[ -x "$T/test" ] && [ -x "$T/nano" ] || exit 1
bad=0; pids=()
for a in "1 1" "1 2" "1 3" "2 1" "2 2" "3 1" "4 1" "5 1" "6 1" "7 1" "8 1"; do "$T/test" $a & pids+=($!); done
"$T/nano" & pids+=($!)
for p in "${pids[@]}"; do wait $p || bad=1; done
[ $bad = 0 ] && echo "ALL PASSED" || echo "SOME FAILED"; exit $bad
