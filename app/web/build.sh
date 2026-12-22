#!/bin/bash
# Builds docs/game/gulp.wasm, the browser version. Needs only clang and python3.
set -e
cd "$(dirname "$0")"; T="$(mktemp -d)"
${CC:-clang} --target=wasm32 -O2 -ffreestanding -fno-common -fno-jump-tables -mbulk-memory -mnontrapping-fptoint -ffp-contract=off -fno-math-errno -DGC_BIG -w -c web.c -o "$T/web.o"
python3 link.py "$T/web.o" "${1:-../../docs/game/gulp.wasm}"
