#!/usr/bin/env python3
"""Package build/gulpcity.hbapp as "Gulp City.nanoapp" without Pillow, Rust or LVGL.

Usage: package.py <output dir> [app.hbapp]
Run from inside a NanoApps tree (build.sh arranges that). template/ holds the small
surface-screen resource every NanoApps app embeds, taken from the NanoApps release (MIT);
it is normally compiled by silverutil (Rust). Everything is checked by NanoApps' own
validators."""
import hashlib, plistlib, struct, subprocess, sys, tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
root = here.parents[1]
sys.path.insert(0, str(root / 'tools'))
sys.path.insert(0, str(here / 'host'))
from entry import entry_problem
from app_install import HEADER, folder_apps
from package_app import MANIFEST, manifest_for, validate_folder

SBID = 'hb.gulpcity'


def make_icon(header):
    """112x112 BGRA drawn by host/icon.c with the app's own artwork."""
    art = (here / 'icon.bgra').read_bytes()
    assert len(art) == 112 * 112 * 4
    for y in range(112):        # the Home screen shades a disc when pressed: anything solid outside it would stick out
        for x in range(112):
            if ((x - 55.5) / 46) ** 2 + ((y - 50.5) / 46.5) ** 2 > 1 and art[(y * 112 + x) * 4 + 3] > 140:
                sys.exit(f'icon.bgra is solid at {x},{y}, outside the round icon')
    return bytes(header) + art


def main():
    stock, outdir = here / 'template', Path(sys.argv[1])
    exe = Path(sys.argv[2]) if len(sys.argv) > 2 else here / 'build/gulpcity.hbapp'
    exe = exe.read_bytes()
    problem = entry_problem(exe)
    if problem:
        sys.exit(problem)
    meta = plistlib.loads((here / 'Info.plist').read_bytes())
    bundle = (stock / 'manifest.napp').read_bytes()[MANIFEST.size:]
    h = HEADER.unpack_from(bundle)
    sections = [struct.unpack_from('<III', bundle, HEADER.size + 12 * i) for i in range(h[13])]
    screen = next(bundle[off:off + size] for kind, off, size in sections if kind == 3)
    app_id = 0x10000000 | (int.from_bytes(
        hashlib.sha256(meta['CFBundleIdentifier'].encode()).digest()[:4], 'little') & 0x0fffffff)
    icon = make_icon((stock / 'icon.bin').read_bytes()[:32])
    with tempfile.TemporaryDirectory() as td:
        (Path(td) / 'screen').write_bytes(screen)
        # h[5..9]: screen id, layout id, OS handler, label tag, screen tag
        subprocess.run([sys.executable, str(root / 'tools/mkapp.py'), 'bundle', f'{td}/app',
            '--id', hex(app_id), '--kind', str(meta['HBAppKind']), '--sbid', SBID, '--name', SBID,
            '--label-id', hex(app_id), '--label-tag', hex(h[8]), '--label-text', meta['CFBundleName'],
            '--screen-id', str(h[5]), '--layout-id', str(h[6]), '--screen-tag', hex(h[9]),
            '--screen', f'{td}/screen'], check=True, stdout=subprocess.DEVNULL)
        new = (Path(td) / 'app').read_bytes()
    folder = outdir / validate_folder(meta['CFBundleName'] + '.nanoapp')
    folder.mkdir(parents=True, exist_ok=True)
    (folder / 'app.hbapp').write_bytes(exe)
    (folder / 'icon.bin').write_bytes(icon)
    (folder / 'manifest.napp').write_bytes(manifest_for(new, exe, icon))
    assert folder.name in [f[0] for f in folder_apps(outdir, strict=True)]
    print(f'packaged and validated: {folder} (code {len(exe)} bytes, id {app_id:#x})')


main()
