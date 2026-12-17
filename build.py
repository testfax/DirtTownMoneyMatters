"""Reproducible Windows x64 build using LLVM-MinGW. Run from the source folder."""
from pathlib import Path
import os, subprocess, shutil, zipfile, argparse, hashlib, re
from concurrent.futures import ThreadPoolExecutor
root=Path(__file__).resolve().parent
os.chdir(root)
version=re.search(r'^version = "([0-9.]+)"',Path('mod.toml').read_text(),re.M)[1]
parts=version.replace('.',',')
rc=Path('src/mod.rc').read_text()
if (f'buildVersion{{{parts}}}' not in Path('src/session.hpp').read_text() or
        rc.count(parts+',0')!=2 or rc.count('"'+version+'"')!=2):
    raise RuntimeError('Network, Windows resource and manifest versions must match')
args=argparse.ArgumentParser()
args.add_argument('--bin',help='LLVM-MinGW bin folder. Defaults to PATH.')
cfg=args.parse_args()
def tool(s):
    name='x86_64-w64-mingw32-'+s
    if cfg.bin: name=str(Path(cfg.bin).absolute()/name)
    path=shutil.which(name)
    if not path: raise RuntimeError('Missing '+name)
    return path
cxx=tool('clang++')
res=tool('windres')
out=Path('build')
out.mkdir(exist_ok=True)
flags=['-std=c++20','-fms-extensions','-O2','-Isrc/imgui','-Isrc','-DIMGUI_USER_CONFIG="imconfig_game.h"','-DNDEBUG']
def compileunit(p):
    o=out/(p.stem+'.obj')
    extra=['-Wall','-Wextra'] if p.stem=='mod' else []
    subprocess.run([cxx,*flags,*extra,'-c',str(p),'-o',str(o)],check=True)
    return str(o)
subprocess.run([res,'-i','src/mod.rc','-O','coff','-o','build/meta.res'],check=True)
with ThreadPoolExecutor(max_workers=4) as pool:
    objs=list(pool.map(compileunit,[Path('src/mod.cpp'),*sorted(Path('src/imgui').glob('*.cpp'))]))
dll='DirtTownMoneyMatters.dll'
subprocess.run([cxx,'-shared','-static','-s','-Wl,--no-insert-timestamp',*objs,'build/meta.res','-o',str(out/dll),'-luser32'],check=True)
with zipfile.ZipFile(out/f'DirtTownMoneyMatters-{version}-ExtractToMods.zip','w') as z:
    for path in (out/dll,Path('mod.toml')):
        info=zipfile.ZipInfo('DirtTownMoneyMatters/'+path.name)
        info.external_attr=0o100644<<16
        z.writestr(info,path.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
print('DLL SHA-256',hashlib.sha256((out/dll).read_bytes()).hexdigest())
