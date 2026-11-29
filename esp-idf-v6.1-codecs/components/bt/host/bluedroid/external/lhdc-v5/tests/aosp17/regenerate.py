"""Generate fixtures by calling an unmodified, separately supplied AOSP encoder.
No encoder implementation is shipped here or used as a decoder math oracle.
Network is disabled unless --fetch is explicitly requested. Requires Rust/Cargo.
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess
HERE=Path(__file__).resolve().parent

def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',type=Path,required=True)
    p.add_argument('--lockfile',type=Path,required=True,help='External Cargo.lock; expected hash is in fixture provenance')
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--cargo',default='cargo')
    p.add_argument('--fetch',action='store_true')
    p.add_argument('--full-matrix',action='store_true',help='Also encode the 448-case, 120-frame-per-case matrix')
    a=p.parse_args();source=a.source.resolve();out=a.output.resolve()
    pin=json.loads((HERE/'fixtures/AOSP_SOURCE.json').read_text(encoding='utf-8'))
    provenance=json.loads((HERE/'fixtures/PROVENANCE.json').read_text(encoding='utf-8'))
    for name,sha in pin['files'].items():
        assert digest(source/name)==sha,('Unexpected external encoder source',name)
    assert digest(a.lockfile)==provenance['cargo_lock_sha256'],'Unexpected external Cargo.lock'
    out.mkdir(parents=True,exist_ok=False);encoder=out/'encoder'
    for name in pin['files']:
        dst=encoder/name;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(source/name,dst)
    shutil.copyfile(a.lockfile,encoder/'Cargo.lock')
    wrapper=encoder/'src/bin/blackbox_fixture.rs';wrapper.parent.mkdir(exist_ok=True)
    shutil.copyfile(HERE/'encode_fixture.rs',wrapper)
    env=os.environ.copy();env['RUSTFLAGS']='-C target-feature=-fma';env['CARGO_TARGET_DIR']=str(out/'target')
    def run(*args):subprocess.run(list(map(str,args)),check=True,env=env)
    if a.fetch:run(a.cargo,'fetch','--manifest-path',encoder/'Cargo.toml','--locked')
    run(a.cargo,'build','--manifest-path',encoder/'Cargo.toml','--release','--locked','--offline','--bin','blackbox_fixture')
    executable=out/'target/release'/('blackbox_fixture.exe' if os.name=='nt' else 'blackbox_fixture')
    for rate in (44100,48000,96000,192000):
        for bits in (16,24):run(executable,rate,bits,400000,-20,40,'sine',out/f'{rate}-{bits}',1000)
    run(executable,48000,24,1000000,-6,40,'sine',out/'48000-24-1000000',1000)
    for name,sha in provenance['files'].items():assert digest(out/name)==sha,name
    run(executable,96000,16,128000,-40,40,'music',out/'rice-music',1000)
    raw=(out/'rice-music.lhdc').read_bytes();offset=0
    for frame in range(38):
        size=int.from_bytes(raw[offset:offset+2],'little')&1023
        if frame==37:
            channel=bytearray(raw[offset+2+size:offset+2+size*2]);assert len(channel)==40
            perm=((4,0,1,5,7,3,2,6),(6,3,7,0,2,1,4,5))[channel[8]&1]
            mask=(255,231,122,179,218,229,205,115);tmp=bytearray(8)
            for i in range(8):tmp[perm[i]]=channel[i]
            for i in range(8):channel[i]=tmp[i]^mask[i]
            (out/'rice-over-2n.bin').write_bytes(channel)
        offset+=2+size*2
    rice=json.loads((HERE/'fixtures/rice-PROVENANCE.json').read_text(encoding='utf-8'))
    assert digest(out/'rice-over-2n.bin')==rice['files']['rice-over-2n.bin']
    cases=[]
    if a.full_matrix:
        matrix=out/'matrix';matrix.mkdir()
        signals=[('sine',-6),('sine',-20),('sine',-40),('multi',-6),('noise',-20),('music',-6),('music',-40),('silence',-40)]
        for rate in (44100,48000,96000,192000):
            for bits in (16,24):
                for bitrate in (128000,192000,256000,400000,500000,900000,1000000):
                    for kind,db in signals:
                        name=f'{rate}-{bits}-{bitrate}-{kind}-{db}';base=matrix/name
                        run(executable,rate,bits,bitrate,db,120,kind,base,1000)
                        cases.append({'case':name,'rate':rate,'bits':bits,'bitrate':bitrate,'kind':kind,'input_peak_dbfs':db,'frames':120,'encoded_sha256':digest(base.with_suffix('.lhdc')),'source_sha256':digest(base.with_suffix('.i32'))})
        (matrix/'cases.json').write_text(json.dumps(cases,indent=2)+'\n',encoding='utf-8')
    receipt={'reference_commit':pin['commit'],'reference_sources_unmodified':True,'interface':'public encode calls / encoded bytes + original PCM only','encoded_fixtures':len(provenance['files']),'matrix_cases':len(cases)}
    (out/'REGENERATED.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
    print('PASS external-encoder regeneration:',receipt)
if __name__=='__main__':main()
