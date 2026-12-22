#!/bin/bash
# Photographs media/mockups.html into docs/ with Chrome. Usage: media/mockups.sh
cd "$(dirname "$0")/.." || exit 1
CHROME="${CHROME:-/Applications/Google Chrome.app/Contents/MacOS/Google Chrome}"
HERE="file://$(python3 -c 'import pathlib,urllib.parse; print(urllib.parse.quote(str(pathlib.Path.cwd())))')"
P="$(mktemp -d)"
shot() { "$CHROME" --headless=new --user-data-dir="$P/$1" --no-first-run --hide-scrollbars --allow-file-access-from-files --default-background-color=00000000 --force-device-scale-factor="$4" --virtual-time-budget=2000 --window-size="$2,$3" --screenshot="$PWD/docs/$1.png" "$HERE/media/mockups.html#$1" 2>/dev/null; }
shot lineup 1120 580 1.5 & shot menus 1120 540 1.5 & shot social 1280 640 1 & wait
