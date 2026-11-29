"""Host decoder regressions. Encoder is external and used only through its output.
Normal tests require Python + GCC/Clang, not Rust, AOSP source or network.
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess,tempfile
HERE=Path(__file__).resolve().parent

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cc',default=os.environ.get('CC','gcc'))
    p.add_argument('--codec',type=Path,default=HERE.parents[1])
    p.add_argument('--only',choices=['frames','rice','sns'])
    a=p.parse_args();codec=a.codec.resolve();fixtures=HERE/'fixtures'
    for manifest in fixtures.glob('*PROVENANCE.json'):
        for name,expected in json.loads(manifest.read_text(encoding='utf-8'))['files'].items():
            assert hashlib.sha256((fixtures/name).read_bytes()).hexdigest()==expected,name
    env={k:v for k,v in os.environ.items() if not k.startswith('LHDC_')}
    cc=shutil.which(a.cc) or a.cc;env['PATH']=str(Path(cc).resolve().parent)+os.pathsep+env.get('PATH','')
    with tempfile.TemporaryDirectory(prefix='lhdc-blackbox-') as tmp:
        for test in sorted(HERE.glob('test_*.c')):
            if a.only and test.stem!='test_'+a.only:continue
            exe=Path(tmp)/(test.stem+('.exe' if os.name=='nt' else ''))
            cmd=[cc,'-O2','-g','-std=gnu11','-fwrapv','-ffp-contract=off','-DLHDC_HOST_BUILD',
                 '-I'+str(codec),'-DFIXTURE_DIR="'+fixtures.as_posix()+'"',str(test),
                 *map(str,sorted(codec.glob('*.c'))),str(HERE/'host_support.c'),'-o',str(exe),'-lm']
            subprocess.run(cmd,check=True,env=env);subprocess.run([str(exe)],check=True,env=env)
    print('PASS original-decoder regressions and external-encoder black-box PCM checks')
if __name__=='__main__':main()
