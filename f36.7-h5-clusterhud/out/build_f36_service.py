"""Rebuild the ARM service with the flags in clusterhud 0.5.21 build.sh."""
from pathlib import Path
import os
if not __debug__: raise RuntimeError("Run without -O")
from concurrent.futures import ThreadPoolExecutor
import hashlib, subprocess, sys
out=Path(__file__).resolve().parent
root=out.parent.parent
bin=Path(os.environ.get('LLVM_MINGW_BIN', root/'.build-tools/llvm-mingw-20261215-ucrt-x86_64/bin')).resolve()
src=out.parent
build=out/'f36'
build.mkdir(exist_ok=True)
name='libclusterhud-svc.so'
def run(*args):
    return subprocess.check_output(args,cwd=src, text=True)
cc=[bin/'clang-23.exe','--no-default-config',*'-target armv7-none-eabi -march=armv7-a -mfloat-abi=soft -ffreestanding -fPIC -Os -mno-unaligned-access -fno-exceptions -fno-rtti -nostdlib -nostdinc++ -Wall -Wextra -Werror -Iinclude -Isrc/proto -Isrc/backend -Isrc/svc'.split()]
ld=[bin/'ld.lld.exe',*'-shared -z max-page-size=4096 -z common-page-size=4096 -z norelro -z noseparate-code --no-rosegment --hash-style=sysv --no-eh-frame-hdr -z nognustack --allow-shlib-undefined'.split()]
(build/'empty.c').write_bytes(b'\n')
run(*cc,'-Wno-everything','-x','c','-c',build/'empty.c','-o',build/'empty.o')
run(*ld,'-soname','libc.so.3','-o',build/'libc.so.3',build/'empty.o')
def compile_unit(f):
    target=(build/f).with_suffix('.o')
    target.parent.mkdir(parents=True,exist_ok=True)
    run(*cc,*(['-std=gnu99'] if f.suffix=='.c' else []),'-DCHS_WITH_MOST','-DCHS_WITH_RIC','-DCHS_WITH_PIP','-c',f.as_posix(),'-o',target)
    return target
files=[Path('src/backend/backends_target.c')]
for d in 'svc profile maneuver render port backend/most_hudterm backend/someip_ric backend/someip_pip'.split():
    for ext in ['*.c','*.cpp']:
        files.extend(f.relative_to(src) for f in sorted((src/'src'/d).glob(ext),key=lambda f:f.name) if f.name!='main_host.c')
with ThreadPoolExecutor(4) as pool:
    objs=list(pool.map(compile_unit,files))
so=build/name
run(*ld,'-soname',name,'-o',so,*objs,'-L'+str(build),'-l:libc.so.3')
def abi(p):
    syms=sorted(' '.join(line.split()[-2:]) for line in run(bin/'llvm-nm.exe','-D',p).splitlines() if line.strip())
    assert syms and not any('U __aeabi' in x for x in syms)
    header=run(bin/'llvm-readelf.exe','-hdW',p)
    assert 'ELF32' in header and 'ARM' in header and 'DYN' in header
    return syms,[x.strip() for x in header.splitlines() if any(y in x for y in ['NEEDED','SONAME','Flags:'])]
symbols,header=abi(so)
assert symbols+header==(out/'h4-abi.txt').read_text(encoding='ascii').splitlines(), 'ABI differs from H4'
print(len(files),'units,',len(symbols),'dynamic symbols match H4:',header)
print(so.name,so.stat().st_size,hashlib.sha256(so.read_bytes()).hexdigest())
