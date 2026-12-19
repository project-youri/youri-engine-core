#!/usr/bin/env python3
"""
Compiles every engine source file on its own (syntax only) with the Android NDK clang and reports,
per folder, how many already compile and which header / symbol is missing most often.
Usage: native_probe.py <engine checkout> <deps dir> [out.md]      (needs ANDROID_NDK_HOME, else uses host g++)
"""
import os, re, subprocess, sys, glob, collections
from concurrent.futures import ThreadPoolExecutor

engine, deps = sys.argv[1], sys.argv[2]
out = sys.argv[3] if len(sys.argv) > 3 else 'native_probe.md'
ndk = os.environ.get('ANDROID_NDK_HOME')
here = os.path.dirname(os.path.abspath(__file__))
if ndk:
    clang = glob.glob(f'{ndk}/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android26-clang++')[0]
    cc = [clang]
else:
    cc = ['g++']
src = os.path.join(engine, 'src')
inc = [os.path.join(here, '..', 'app/src/main/cpp/compat'), src, os.path.join(src, 'External'),
       *glob.glob(os.path.join(src, 'External', '*')), *glob.glob(os.path.join(src, 'External', '*', 'include')), os.path.join(deps, 'glm'), os.path.join(deps, 'lz4/lib')]
extra = os.environ.get('PROBE_EXTRA_INCLUDES', '').split(':')
flags = ['-std=c++20', '-fsyntax-only', '-w', '-DANDROID'] + [f'-I{p}' for p in inc + extra if p and os.path.isdir(p)]

SKIP = ('Testing', 'Editor', 'Desktop', 'WebBrowser', 'Scripting')   # not part of the Android build (yet)
files = [f for f in glob.glob(os.path.join(src, 'WallpaperEngine', '**', '*.cpp'), recursive=True)
         if not any(f'/{s}/' in f for s in SKIP)]

def check(f):
    r = subprocess.run(cc + flags + [f], capture_output=True, text=True)
    return f, r.returncode == 0, r.stderr

with ThreadPoolExecutor(os.cpu_count() or 4) as ex:
    results = list(ex.map(check, files))

by = collections.defaultdict(lambda: [0, 0])
miss = collections.Counter(); sym = collections.Counter(); failing = []
for f, ok, err in results:
    d = os.path.relpath(f, os.path.join(src, 'WallpaperEngine')).split(os.sep)[0]
    by[d][0] += ok; by[d][1] += 1
    if not ok:
        failing.append((os.path.relpath(f, src), (err.strip().splitlines() or [''])[0][:160]))
        for m in re.findall(r"fatal error: ([^:\n]+): No such file", err): miss[m] += 1
        for m in re.findall(r"error: use of undeclared identifier '(\w+)'|error: '(\w+)' was not declared", err):
            sym[m[0] or m[1]] += 1

with open(out, 'w') as o:
    o.write(f'# Native probe ({"NDK clang" if ndk else "host g++, NOT Android"})\n\n| Folder | compiles | files |\n|---|---|---|\n')
    for d, (a, b) in sorted(by.items()): o.write(f'| {d} | {a} | {b} |\n')
    o.write('\n## Missing headers\n' + ''.join(f'- `{h}` × {n}\n' for h, n in miss.most_common(25)))
    o.write('\n## Undeclared symbols\n' + ''.join(f'- `{h}` × {n}\n' for h, n in sym.most_common(40)))
    o.write('\n## First error per failing file\n' + ''.join(f'- `{f}`: {e}\n' for f, e in failing[:200]))
print(open(out).read()[:2500])
