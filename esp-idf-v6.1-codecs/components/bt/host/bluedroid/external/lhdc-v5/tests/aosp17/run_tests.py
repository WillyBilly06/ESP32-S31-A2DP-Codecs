"""Portable host regressions for the native decoder; no Rust/network/hardware.
Usage: python run_tests.py --cc gcc [--only level|sns|frames|rice]
Assertions stay enabled. Run on a little-endian host (fixture file format).
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess,sys,tempfile
HERE=Path(__file__).resolve().parent

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--cc',default=os.environ.get('CC','gcc'))
    ap.add_argument('--codec',type=Path,default=HERE.parents[1],help='Override decoder sources for negative controls')
    ap.add_argument('--only',choices=['level','sns','frames','rice'])
    ap.add_argument('--build-dir',type=Path)
    a=ap.parse_args();assert sys.byteorder=='little','Fixtures use little-endian integers/f32'
    codec=a.codec.resolve();fixtures=HERE/'fixtures'
    for manifest in fixtures.glob('*PROVENANCE.json'):
        for name,expected in json.loads(manifest.read_text())['files'].items():
            actual=hashlib.sha256((fixtures/name).read_bytes()).hexdigest()
            if actual!=expected:raise RuntimeError('Fixture SHA-256 mismatch: '+name)
    temporary=tempfile.TemporaryDirectory(prefix='lhdc-aosp-tests-') if a.build_dir is None else None
    build=Path(temporary.name) if temporary else a.build_dir.resolve();build.mkdir(parents=True,exist_ok=True)
    env={k:v for k,v in os.environ.items() if not k.startswith('LHDC_')}
    cc=shutil.which(a.cc) or a.cc;env['PATH']=str(Path(cc).resolve().parent)+os.pathsep+env.get('PATH','')
    flags=['-O2','-g','-std=gnu11','-fwrapv','-ffp-contract=off','-DLHDC_HOST_BUILD',
           '-I'+str(codec),'-DFIXTURE_DIR="'+fixtures.as_posix()+'"']
    try:
        for test in sorted(HERE.glob('test_*.c')):
            name=test.stem.removeprefix('test_')
            if a.only and name!=a.only:continue
            exe=build/(test.stem+('.exe' if os.name=='nt' else ''))
            sources=[] if name=='level' else [*sorted(codec.glob('*.c')),HERE/'host_support.c']
            command=[cc,*flags,str(test),*map(str,sources),'-o',str(exe),'-lm']
            print('+',subprocess.list2cmdline(command),flush=True)
            subprocess.run(command,check=True,env=env)
            subprocess.run([str(exe)],check=True,env=env)
        print('PASS native LHDC AOSP regressions (not RF/hardware certification)')
    finally:
        if temporary:temporary.cleanup()
if __name__=='__main__':main()
