"""Standalone Rice counterexample; works without the companion gain-math patch."""
from pathlib import Path
import argparse,hashlib,os,shutil,subprocess,tempfile
HERE=Path(__file__).resolve().parent

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--cc',default=os.environ.get('CC','gcc'));a=ap.parse_args()
    codec=HERE.parents[1];fixture=HERE/'fixtures/rice-over-2n.bin'
    assert hashlib.sha256(fixture.read_bytes()).hexdigest()=='4fb1d100807e913565bb14b84848c43e9420c26fbad508b42c5dd177b2eae577'
    env=os.environ.copy();cc=shutil.which(a.cc)or a.cc;env['PATH']=str(Path(cc).resolve().parent)+os.pathsep+env.get('PATH','')
    with tempfile.TemporaryDirectory(prefix='lhdc-rice-')as tmp:
        exe=Path(tmp)/('rice.exe' if os.name=='nt' else 'rice')
        support=Path(tmp)/'support.c';support.write_text('int g_lhdc_trace;\n')
        command=[cc,'-O2','-std=gnu11','-fwrapv','-DLHDC_HOST_BUILD','-I'+str(codec),'-DFIXTURE_DIR="'+(HERE/'fixtures').as_posix()+'"',str(HERE/'test_rice.c'),str(codec/'lhdc_entropy_dec.c'),str(codec/'lhdc_bit_reader.c'),str(support),'-o',str(exe),'-lm']
        subprocess.run(command,check=True,env=env);subprocess.run([str(exe)],check=True,env=env)
if __name__=='__main__':main()
