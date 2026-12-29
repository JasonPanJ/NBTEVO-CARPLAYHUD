"""Offline integrity checks for the F36.7-H5-native release and local ARM builds."""
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile
import argparse


ROOT = Path(__file__).resolve().parent
SERVICE = 'plugin/libclusterhud-svc.so'
PEER = 'plugin/f36-peer.bin'
ADDON = 'plugin/addons/f36-rev/addon.so'
INI = 'plugin/addons/f36-rev/addon.ini'


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read_package(path, digest):
    require(sha256(path.read_bytes()).hexdigest() == digest, path.name)
    with ZipFile(path) as z:
        require(z.testzip() is None, 'CRC mismatch')
        files = {}
        for name in z.namelist():
            prefix, _, key = name.partition('/')
            require(prefix == path.stem and key and key not in files, 'Unexpected entry')
            files[key] = z.read(name)
    require(len(files) == 43, 'Unexpected file count')
    manifest = files.pop('SHA256SUMS.txt')
    expected = ''.join(sha256(val).hexdigest()+'  '+name+'\n' for name,val in sorted(files.items()))
    require(manifest == expected.encode(), 'Manifest mismatch')
    # The installation guide in this release predates the repository rename.
    # Pin its exact bytes independently of subsequent edits to the online guide.
    require(sha256(files['F36.7-H5.md']).hexdigest() ==
            'fed174afdd31ad0c439cd47aaa3332263db4b6064c6b93c69189fc5abb8936d5',
            'Different instructions')
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='folder containing both release ZIPs')
    parser.add_argument('--built', action='store_true', help='compare rebuilt ARM binaries too')
    args = parser.parse_args()
    archives = {}
    for row in (ROOT/'SHA256SUMS.txt').read_text().splitlines():
        digest, filename = row.split('  ')
        direction = 'rollback' if '-to-' in filename else 'upgrade'
        files = read_package(args.directory/filename, digest)
        for p in (ROOT/'installer'/direction).iterdir():
            if p.is_file() and p.suffix in ('.cmd','.sh'):
                require(files[p.name].replace(b'\r\n', b'\n') == p.read_bytes().replace(b'\r\n', b'\n'), p.name)
        archives[direction] = files
    up, down = archives['upgrade'], archives['rollback']
    require(up[PEER] == down[SERVICE] and down[PEER] == up[SERVICE], 'Unexpected service pair')
    installed = {k for k in up if k.startswith('plugin/') and k != PEER}
    require(len(installed) == 22, 'Installed file count')
    require({k for k in installed if up[k] != down[k]} == {SERVICE, ADDON, INI}, 'Unexpected plugin change')
    require(b'native H4 arrows' in up[SERVICE] and b'hud_f36_h5_native' not in up[SERVICE], 'Wrong H5 service')
    require(b'F36.7-H4 6WB display arbitration' in down[SERVICE], 'Wrong H4 service')
    if args.built:
        require(up[SERVICE] == (ROOT/'f36.7-h5-clusterhud/out/f36/libclusterhud-svc.so').read_bytes(), SERVICE)
        require(up[ADDON] == (ROOT/'f36.7-h5-src/out/addon.so').read_bytes(), ADDON)
    print('PASS H5 Native ZIPs, per-file digests, paired services, installed file delta and scripts')
    if args.built:
        print('PASS locally built H5 service and addon are byte-identical to the release')


if __name__ == '__main__':
    main()
