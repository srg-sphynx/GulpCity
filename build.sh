#!/bin/bash
# build.sh [--test]: builds Gulp City for the iPod nano and puts the release files in dist/.
#   --test    also opens the finished file in an ARM emulator (qemu-arm, or Docker running)
#   NANOAPPS=/path/to/NanoApps   use that checkout instead of downloading the pinned one
# Needs git, make, python3 with pyelftools, and arm-none-eabi-gcc.
set -euo pipefail
cd "$(dirname "$0")"; ROOT="$PWD"
COMMIT=da072f0159c5c1af324c8a679cc618624fa9007a      # the NanoApps version this was tested with
VERSION="$(cat VERSION)"

for t in git make python3 arm-none-eabi-gcc; do command -v $t >/dev/null || { echo "missing: $t"; exit 1; }; done
python3 -c 'import elftools' 2>/dev/null || { echo "missing: pyelftools (python3 -m pip install pyelftools)"; exit 1; }

SDK="${NANOAPPS:-$ROOT/.nanoapps}"
if [ -z "${NANOAPPS:-}" ] && [ "$(git -C "$SDK" rev-parse HEAD 2>/dev/null || true)" != "$COMMIT" ]; then
  echo "Getting NanoApps ${COMMIT:0:7}"
  git init -q "$SDK"
  git -C "$SDK" sparse-checkout set sdk tools
  git -C "$SDK" fetch -q --depth 1 --filter=blob:none https://github.com/nfzerox/NanoApps.git "$COMMIT"
  git -C "$SDK" -c advice.detachedHead=false checkout -q FETCH_HEAD
fi

WORK="$(mktemp -d /tmp/gulpcity.XXXXXX)"                # NanoApps' makefiles can't handle spaces in a path
mkdir -p "$WORK/apps" dist
cp -R "$SDK/sdk" "$SDK/tools" "$WORK/"
cp -R app "$WORK/apps/gulpcity"
A="$WORK/apps/gulpcity"
make -C "$A"
if [ "${1:-}" = --test ]; then bash "$A/host/launch.sh" "$A/build/gulpcity.hbapp"; fi
python3 "$A/package.py" "$WORK/out"
python3 media/bundle.py "$WORK/out/Gulp City.nanoapp" dist "$VERSION"
