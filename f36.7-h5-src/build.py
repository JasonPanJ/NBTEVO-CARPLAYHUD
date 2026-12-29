"""Build the F36.7-H5 HUD Plus addon and run the 6WB host tests."""
import hashlib, subprocess, sys
from pathlib import Path
import os
if not __debug__: raise RuntimeError("Run without -O")
src=Path(__file__).resolve().parent
root=src.parent
inc=root/'f36.7-src'
chs=root/'f36.7-h5-clusterhud'
bin=Path(os.environ.get('LLVM_MINGW_BIN', root/'.build-tools/llvm-mingw-20261215-ucrt-x86_64/bin')).resolve()
out=src/'out'
out.mkdir(exist_ok=True)
include=['-I'+str(p) for p in (src/'src',inc/'addons/f36-rev',chs/'include',chs/'src/proto',chs/'src/backend',chs/'src/render',chs/'src/profile')]
util=inc/'addons/f36-rev/render/util.c'
def call(*cmd):
    return subprocess.check_output(cmd,cwd=src,text=True)
arm=('-target armv7-none-eabi -march=armv7-a -mfloat-abi=soft -ffreestanding -fPIC -Os '
     '-mno-unaligned-access -nostdlib -fvisibility=hidden -ffunction-sections -fdata-sections').split()
flags=['-Wall','-Wextra','-Werror','-std=gnu99',*include]
for f in (src/'rev.c',util):
    call(bin/'clang-23.exe','--no-default-config',*arm,*flags,'-c',f,'-o',out/(f.stem+'.o'))
so=out/'addon.so'
ld=('-shared -z max-page-size=4096 -z common-page-size=4096 -z norelro -z noseparate-code '
    '--no-rosegment --hash-style=sysv --no-eh-frame-hdr -z nognustack --allow-shlib-undefined --gc-sections').split()
call(bin/'ld.lld.exe',*ld,'-soname','addon.so','-o',so,out/'rev.o',out/'util.o','-L'+str(chs/'out/f36'),'-l:libc.so.3')
info=call(bin/'llvm-readelf.exe','-hd',so)
symbols={tuple(line.split()[-2:]) for line in call(bin/'llvm-nm.exe','-D',so).splitlines() if line.strip()}
assert symbols == {('T','cpa_addon_entry')} | {
    ('U',name) for name in ('open','close','read','write')},symbols
assert all(s in info for s in ['ELF32','ARM','DYN','libc.so.3','[addon.so]']) and info.count('NEEDED')==1
print('ARM OK',len(so.read_bytes()),hashlib.sha256(so.read_bytes()).hexdigest(),symbols)
def host(name,*sources):
    exe=out/(name+'.exe')
    call(bin/'x86_64-w64-mingw32-gcc.exe','-DCHS_HOST','-O2',*flags,'-Wno-unused-parameter',
         name+'.c',util,*sources,'-o',exe)
    log=call(exe)
    (out/(name+'.txt')).write_text(log,encoding='utf-8')
    print('\n'.join(line for line in log.splitlines() if line.startswith('PASS')))
host('rev_host')
host('test_live')
host('test_resume')
host('test_sampling')
if '--host-only' not in sys.argv:
    host('test_m1',chs/'src/render/c05.c',chs/'src/profile/bmw_6wb.c')
    if '--no-preview' not in sys.argv:
        print(call('node','preview.cjs'))
