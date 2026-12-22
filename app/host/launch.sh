#!/bin/bash
# launch.sh <app.hbapp> [work dir]: runs the finished app file in an ARM emulator, entered as
# the iPod's launcher does. Needs arm-none-eabi-gcc, and qemu-arm (Linux) or Docker running (nothing
# is downloaded).
set -e
APP="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; HERE="$(cd "$(dirname "$0")" && pwd)"; T="${2:-$(mktemp -d)}"; mkdir -p "$T"; cp "$APP" "$T/gulpcity.hbapp"
M=$(sed -n 's/^#define HB_TOUCH_MB_MAGIC[ ]*\(0x[0-9a-fA-F]*\).*/\1/p' "$HERE/../../../sdk/hb_touch_mb.h");
cd "$T"; arm-none-eabi-gcc -marm -mcpu=cortex-a5 -mfloat-abi=softfp -mfpu=vfpv3-d16 -nostdlib -static -O1 -ffreestanding -fno-tree-loop-distribute-patterns -w -DTOUCH_MAGIC="${M:-0}" -DPLAY="${PLAY:-7400}" -I. -I"$HERE/../core" -I"$HERE/../../../sdk" -Wl,-Ttext,0x10000 "$HERE/launch.c" -o launch -lgcc
python3 -c "
d=bytearray(open('launch','rb').read()); d[7]=0; open('launch','wb').write(d)"
printf 'FROM scratch\nCOPY launch /launch\nCMD ["/launch"]\n' > Dockerfile; printf '*\n!launch\n' > .dockerignore
N=gulp-launch-$$; trap 'docker rmi -f $N >/dev/null 2>&1' EXIT
if command -v qemu-arm >/dev/null; then qemu-arm ./launch; exit; fi
docker build --platform linux/arm/v7 -q -t $N . >/dev/null; docker run --rm --platform linux/arm/v7 --network none $N
