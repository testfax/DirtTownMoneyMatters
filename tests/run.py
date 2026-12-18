"""Linux portable tests. Optionally supply any number of game EXE paths for static and simulated checks."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
args=argparse.ArgumentParser()
args.add_argument('--game',action='append',type=Path,default=[])
args.add_argument('--sanitize',action='store_true')
args.add_argument('--check',action='store_true',help="Only check build compatibility on --game files, no fixture-specific checks")
options=args.parse_args()
if options.check and not options.game:args.error('--check requires --game')
games=[f.resolve() for f in options.game]
os.chdir(Path(__file__).resolve().parents[1])
def image(src):
    b=src.read_bytes()
    def word(i):return struct.unpack_from('<H',b,i)[0]
    def dword(i):return struct.unpack_from('<I',b,i)[0]
    pe=dword(60)
    assert b[:2]==b'MZ' and b[pe:pe+4]==b'PE\0\0' and word(pe+4)==0x8664
    size,header=struct.unpack_from('<II',b,pe+80)
    assert header<=len(b) and header<size<=0x10000000
    buf=bytearray(size);buf[:header]=b[:header]
    for i in range(word(pe+6)):
        pos=pe+24+word(pe+20)+40*i
        start,n,offset=struct.unpack_from('<III',b,pos+12)
        assert start+n<=size and offset+n<=len(b)
        buf[start:start+n]=b[offset:offset+n]
    return buf
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d)
    flags=[os.environ.get('CXX','g++'),'-std=c++20','-O1','-Isrc','-Isrc/imgui']
    def compile_img(p):
        obj=tmp/(p.stem+'.o')
        subprocess.run([*flags,'-c',p,'-o',obj],check=True)
        return obj
    def run(name,objects=(),params=(),san=False):
        exe=tmp/name
        extra=['-fsanitize=address,undefined','-fno-omit-frame-pointer','-no-pie'] if san else []
        subprocess.run([*flags,*extra,'tests/'+name+'.cpp',*objects,'-o',exe],check=True)
        subprocess.run([exe,*params],check=True)
    if not options.check:run('sim',san=options.sanitize)
    with ThreadPoolExecutor(max_workers=4) as pool:
        objs=list(pool.map(compile_img,sorted(Path('src/imgui').glob('*.cpp'))))
    if not options.check:
        run('ui',objs)
        run('rentals',objs,san=options.sanitize)
        run('contracts',objs,san=options.sanitize)
    if games:
        mapped=[]
        for i,exe in enumerate(games):
            p=tmp/(str(i)+'.mapped')
            p.write_bytes(image(exe))
            mapped.append(p)
        if options.check:
            for i,game in enumerate(games):print(f'{i}.mapped = {game.name}',flush=True)
        run('bridge',objs,(['--check'] if options.check else [])+mapped)
