"""bundle.py <Gulp City.nanoapp> <dist> <version>: the release zip and its checksum."""
import hashlib, sys, zipfile
from pathlib import Path

app, dist, version = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
root = Path(__file__).resolve().parents[1]
name = f'Gulp-City-v{version}.zip'
files = [(f'Gulp City.nanoapp/{n}', (app / n).read_bytes()) for n in ('app.hbapp', 'icon.bin', 'manifest.napp')]
files += [('INSTALL.txt', (root / 'media/INSTALL.txt').read_bytes()),
          ('LICENSES.txt', (root / 'LICENSE').read_bytes() + b'\n\n' + (root / 'THIRD_PARTY_NOTICES.txt').read_bytes())]
with zipfile.ZipFile(dist / name, 'w', zipfile.ZIP_DEFLATED) as z:
    for path, data in files:                            # fixed dates, so the same app makes the same zip
        info = zipfile.ZipInfo(path, (2026, 1, 1, 0, 0, 0))
        info.compress_type, info.external_attr = zipfile.ZIP_DEFLATED, 0o644 << 16
        z.writestr(info, data)
digest = hashlib.sha256((dist / name).read_bytes()).hexdigest()
(dist / 'SHA256SUMS').write_text(f'{digest}  {name}\n')
print(f'dist/{name}  {digest}')
