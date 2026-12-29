"""Offline integrity checks for the H5 release and its two locally built ARM binaries."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile
import argparse


ROOT = Path(__file__).resolve().parent
NAME = 'NBTEVO-CARPLAYHUD-H5'
SERVICE = 'plugin/libclusterhud-svc.so'
PEER = 'plugin/f36-peer.bin'
ADDON = 'plugin/addons/f36-rev/addon.so'
STOCK = '27cc1880434aa2e8c1e9e562f29c3f32276c790179b052071329d9262356cf65'


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def verify(path):
    expected = (ROOT / 'SHA256SUMS.txt').read_text(encoding='ascii').strip()
    require(sha256(path.read_bytes()).hexdigest() + '  ' + path.name == expected, 'Archive SHA-256')
    with ZipFile(path) as z:
        require(z.testzip() is None, 'Archive CRC')
        files = {}
        for name in z.namelist():
            folder, _, key = name.partition('/')
            require(folder == NAME and key and key not in files, 'Unexpected entry')
            require(not set(key.split('/')) & {'', '.', '..', 'BACKUP', 'PRIVATE'}, 'Unexpected path')
            files[key] = z.read(name)
    require(len(files) == 43, 'Unexpected file count')
    sums = files.pop('SHA256SUMS.txt')
    expected = ''.join(sha256(value).hexdigest() + '  ' + key + '\n' for key, value in sorted(files.items()))
    require(sums == expected.encode(), 'Per-file digest mismatch')
    require(files['INSTALL.md'] == (ROOT / 'docs/INSTALL.md').read_bytes(), 'Installation guide mismatch')
    require(sha256(files[PEER]).hexdigest() == STOCK, 'Different upstream RC1 service')
    require(STOCK.encode() in files['carplay-advanced.sh'], 'Missing RC1 pin')
    require(b'native H4 arrows' in files[SERVICE] and b'hud_f36_h5_native' not in files[SERVICE],
            'Unexpected guidance renderer')
    require(b'F36.7-H5 live HUD' in files[ADDON], 'Unexpected HUD Plus addon')
    for p in (ROOT / 'installer/upgrade').iterdir():
        if p.is_file() and p.suffix in ('.sh', '.cmd'):
            require(files[p.name].replace(b'\r\n', b'\n') == p.read_bytes().replace(b'\r\n', b'\n'), p.name)
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='folder containing NBTEVO-CARPLAYHUD-H5.zip')
    parser.add_argument('--built', action='store_true', help='compare locally built ARM binaries too')
    args = parser.parse_args()
    files = verify(args.directory / (NAME + '.zip'))
    print('PASS H5 archive, manifest, upstream RC1 service, native arrows and installer files')
    if args.built:
        require(files[SERVICE] == (ROOT / 'f36.7-h5-clusterhud/out/f36/libclusterhud-svc.so').read_bytes(), SERVICE)
        require(files[ADDON] == (ROOT / 'f36.7-h5-src/out/addon.so').read_bytes(), ADDON)
        print('PASS both ARM binaries are byte-identical to the release')


if __name__ == '__main__':
    main()
