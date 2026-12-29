"""Host-only 6WB regression tests. Requires the local llvm-mingw toolchain."""
from pathlib import Path
import os
if not __debug__: raise RuntimeError("Run without -O")
import subprocess, tempfile, sys
src=Path(__file__).resolve().parents[1]
bin=Path(os.environ.get('LLVM_MINGW_BIN', src.parent/'.build-tools/llvm-mingw-20261215-ucrt-x86_64/bin')).resolve()
cc=bin/'x86_64-w64-mingw32-gcc.exe'
cxx=bin/'x86_64-w64-mingw32-g++.exe'
cpa=src.parent/'f36.7-src/src'
with tempfile.TemporaryDirectory(dir=src/'out') as tmp:
    p=Path(tmp)
    home=p/'prefs-test'
    home.mkdir()
    env=dict(os.environ,PATH=str(bin)+os.pathsep+os.environ['PATH'],CLUSTERHUD_HOME=str(home))
    def run(*args):
        subprocess.run(args,env=env,cwd=src,check=True)
    c=['-std=gnu99','-DCHS_HOST','-Iinclude','-Isrc/proto','-Isrc/backend','-Isrc/svc','-Isrc/render','-Isrc/profile']
    run(cc,*c,'-I',cpa,'-c','out/f36_arrow_recheck.c','-o',p/'arrow.o')
    run(cc,*c,'-c','src/render/fit.c','-o',p/'fit.o')
    run(cxx,'-std=c++11','-fno-exceptions','-fno-rtti','-I',cpa,'-Iinclude','-c',cpa/'rgchsdraw.cpp','-o',p/'draw.o')
    run(cxx,p/'arrow.o',p/'fit.o',p/'draw.o','-o',p/'arrow.exe')
    run(p/'arrow.exe')
    for n in ['arpa/inet.h','dlfcn.h','netinet/in.h','sys/select.h','sys/socket.h','sys/wait.h']:
        (p/n).parent.mkdir(exist_ok=True)
        (p/n).write_text('#include <winsock2.h>\n#undef near\n#undef far\n' if n=='arpa/inet.h' else '')
    h=p/'local.h'
    h.write_text('#include <stdlib.h>\n#include <io.h>\n#include <sys/stat.h>\n#include <direct.h>\n#define mkdir(d,m) _mkdir(d)\n#define setenv(a,b,c) _putenv_s(a,b)\n#define unsetenv(a) _putenv_s(a,"")\n')
    (p/'stub.c').write_text('#include <stdlib.h>\nstruct most_link *most_link_default(void) { abort(); }\n')
    files=[p/'stub.c',*(f for f in src.glob('src/backend/most_hudterm/*.c') if not f.name.startswith('link_')),src/'src/backend/null/null.c',*src.glob('src/profile/*.c'),*src.glob('src/render/*.c'),src/'tests/most/render_stub.c',src/'tests/most/test_f36.c']
    run(cc,*c,'-DMOST_REAL_RENDER','-I',p,'-Itests/most','-I',cpa,'-include',h,'-o',p/'h4.exe',*files[:-1],src/'tests/most/test_h4_output.c',p/'draw.o','-lwinpthread')
    run(p/'h4.exe')
    if '--output-only' in sys.argv:
        raise SystemExit(0)
    run(cc,*c,'-DMOST_REAL_RENDER','-I',p,'-Itests/most','-include',h,'-o',p/'check.exe',*files,'-lwinpthread')
    run(p/'check.exe')
    # Run the complete MOST regression suite in a fresh process.
    env.pop('MOST_ONLY',None)
    run(p/'check.exe','--all-most')
    run(cc,*c,'-DMOST_REAL_RENDER','-I',p,'-Itests/most','-include',h,'-o',p/'handles.exe',*files[:-1],src/'tests/most/test_h1_handles.c','-lwinpthread')
    run(p/'handles.exe')
    # Run the actual notification logic independently of the QNX transport and IPC.
    core=(src/'src/svc/core.c').read_text(encoding='utf8')
    code=core[:core.index('static uint32_t env_now(')]
    code+=core[core.index('static void env_changed('):core.index('/* ---- messages another process')]
    code+=next(x for x in core.splitlines() if x.startswith('static int serves('))+'\n'
    code+=core[core.index('static void merge_display('):core.index('static void caps_refresh(void)\n{')]
    code+=(src/'out/core_caps_test.c').read_text(encoding='utf8')
    (p/'core_test.c').write_text(code,encoding='utf8')
    run(cc,*c,'-I',p,'-include',h,p/'core_test.c','-o',p/'core.exe')
    run(p/'core.exe')
