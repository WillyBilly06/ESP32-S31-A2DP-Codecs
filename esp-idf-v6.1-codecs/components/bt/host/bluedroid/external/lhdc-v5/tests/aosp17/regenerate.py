"""Regenerate golden fixtures using the pinned, UNMODIFIED public AOSP encoder.
No network unless --fetch is explicitly supplied. Never overwrites --output.
Requires Rust/Cargo and already downloaded pinned AOSP source directory.
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess,struct
HERE=Path(__file__).resolve().parent

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--source',type=Path,required=True);ap.add_argument('--output',type=Path,required=True)
    ap.add_argument('--full-level',action='store_true',help='Also regenerate the 330MB exhaustive LevelTable oracle')
    ap.add_argument('--fetch',action='store_true',help='Explicitly allow Cargo to fetch locked dependencies')
    ap.add_argument('--rustc',default='rustc');ap.add_argument('--cargo',default='cargo');a=ap.parse_args()
    source=a.source.resolve();out=a.output.resolve();pin=json.loads((HERE/'fixtures/AOSP_SOURCE.json').read_text())
    for name,digest in pin['files'].items():
        if hashlib.sha256((source/name).read_bytes()).hexdigest()!=digest:raise RuntimeError('Unpinned AOSP source: '+name)
    out.mkdir(exist_ok=False,parents=True);enc=out/'encoder'
    for name in pin['files']:
        p=enc/name;p.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(source/name,p)
    shutil.copyfile(HERE/'fixtures/Cargo.lock.audit',enc/'Cargo.lock')
    bins=enc/'src/bin';bins.mkdir(exist_ok=True)
    shutil.copyfile(HERE/'aosp_lhdc_audit.rs',bins/'audit.rs');shutil.copyfile(HERE/'aosp_lhdc_sns_oracle.rs',bins/'sns_oracle.rs')
    configs=json.loads((HERE/'level-configs.json').read_text())
    code='#[path='+json.dumps((enc/'src/math.rs').as_posix())+'] mod math;\n#[path='+json.dumps((enc/'src/common/lhdc_level.rs').as_posix())+'] mod lhdc_level;\n'
    code+='use std::io::Write;fn main(){let mut f=std::fs::File::create(std::env::args().nth(1).unwrap()).unwrap();'
    code+=f'f.write_all(&{len(configs)}u32.to_le_bytes()).unwrap();'
    code+='for cfg in '+str(configs).replace(' ', '')+' { for v in cfg {f.write_all(&(v as i32).to_le_bytes()).unwrap();}let mut t=lhdc_level::LevelTable::new();t.init(cfg[3],cfg[1],cfg[0],cfg[2]);for i in 0..512 {let v=t.level(i);f.write_all(&v.to_le_bytes()).unwrap();f.write_all(&(1.0f32/v).to_le_bytes()).unwrap();}}}'
    oracle=out/'level.rs';oracle.write_text(code)
    env={k:v for k,v in os.environ.items() if not k.startswith('LHDC_')};env['RUSTFLAGS']='-C target-feature=-fma'
    def run(*args):subprocess.run(list(map(str,args)),env=env,check=True)
    suffix='.exe' if os.name=='nt' else ''
    run(a.rustc,'-O','-C','target-feature=-fma',oracle,'-o',out/('level'+suffix));run(out/('level'+suffix),out/'levels.bin')
    if a.full_level:
        full=out/'full-level.rs'
        imports='#[path='+json.dumps((enc/'src/math.rs').as_posix())+'] mod math;\n#[path='+json.dumps((enc/'src/common/lhdc_level.rs').as_posix())+'] mod lhdc_level;\n'
        full.write_text(imports+'''use std::io::Write;
fn main(){let mut f=std::io::BufWriter::new(std::fs::File::create(std::env::args().nth(1).unwrap()).unwrap());
for hz in [8000,16000,24000,32000,44100,48000,96000,192000]{for bits in [16,24]{for ms in [25,50,75,100,30]{for size in 15..=1023{
let mut t=lhdc_level::LevelTable::new();t.init(size,bits,hz,ms);
for i in 0..512{let v=t.level(i);f.write_all(&v.to_le_bytes()).unwrap();f.write_all(&(1.0f32/v).to_le_bytes()).unwrap();}
}}}}}''',encoding='utf-8')
        run(a.rustc,'-O','-C','target-feature=-fma',full,'-o',out/('full-level'+suffix));run(out/('full-level'+suffix),out/'full-level.bin')
        digest=hashlib.sha256((out/'full-level.bin').read_bytes()).hexdigest()
        assert digest=='3002c608828e5f4f376fc7d04a38dcf68ad20808f68967e2e9b91b7ca9903aab',digest
        print('PASS exhaustive actual-Rust oracle SHA256',digest)
    if a.fetch:run(a.cargo,'fetch','--manifest-path',enc/'Cargo.toml','--locked')
    run(a.cargo,'build','--manifest-path',enc/'Cargo.toml','--release','--locked','--offline','--bin','audit','--bin','sns_oracle')
    target=Path(env.get('CARGO_TARGET_DIR',enc/'target')).resolve()/'release'
    run(target/('sns_oracle'+suffix),out/'sns-inverse.f32')
    for rate in [44100,48000,96000,192000]:
        for bits in [16,24]:run(target/('audit'+suffix),rate,bits,400000,-20,40,'sine',out/f'{rate}-{bits}',1000)
    run(target/('audit'+suffix),48000,24,1000000,-6,40,'sine',out/'48000-24-1000000',1000)
    rice_manifest=HERE/'fixtures/rice-PROVENANCE.json'
    if rice_manifest.exists():
        run(target/('audit'+suffix),96000,16,128000,-40,40,'music',out/'rice-music',1000)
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
        expected=json.loads(rice_manifest.read_text())['files']['rice-over-2n.bin']
        assert hashlib.sha256((out/'rice-over-2n.bin').read_bytes()).hexdigest()==expected
    manifest=json.loads((HERE/'fixtures/PROVENANCE.json').read_text());checked={}
    for name,expected in manifest['files'].items():
        p=out/name
        if not p.exists():continue # metadata/lock files are copied/verified separately
        actual=hashlib.sha256(p.read_bytes()).hexdigest();assert actual==expected,('Regenerated fixture differs',name,actual,expected);checked[name]=actual
    assert len(checked)==11,checked
    (out/'REGENERATED.json').write_text(json.dumps({'aosp_commit':pin['commit'],'files':checked},indent=2)+'\n')
    print('PASS regenerated actual AOSP LevelTable, all SNS gains and nine encoded streams')
if __name__=='__main__':main()
