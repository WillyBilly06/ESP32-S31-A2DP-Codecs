"""Optional broad PCM regression against external encoder outputs (NumPy required).
Consumes only cases.json, encoded frames and original PCM; never encoder state.
--baseline-codec can compare PCM with another decoder revision, not an encoder oracle.
The test-only decoder copy counts concealment/clipping; production math is unchanged.
"""
from pathlib import Path
import argparse,hashlib,json,os,shutil,subprocess
import numpy as np
HERE=Path(__file__).resolve().parent

def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def db(value):return float(20*np.log10(max(float(value),1e-30)))
def metrics(path,bits,rate,source_bits,source,kind):
    dtype='<i2' if bits==16 else '<i4';hop=240*(1 if rate<=48000 else rate//48000)
    x=np.fromfile(path,dtype).reshape(-1,2).astype(float)/(2**(bits-1))
    orig=np.fromfile(source,'<i4').reshape(-1,2).astype(float)/(2**(source_bits-1))
    assert x.shape==orig.shape
    x=x[10*hop:-10*hop];orig=orig[10*hop:-10*hop]
    time=np.arange(len(x))/rate;rows=[]
    for ch in range(2):
        y=x[:,ch];s=orig[:,ch];rms=np.linalg.norm(y)/np.sqrt(len(y));ref=np.linalg.norm(s)/np.sqrt(len(s))
        row={'channel':ch,'peak_dbfs':db(np.max(np.abs(y))),'rms_dbfs':db(rms),'rms_gain_db':db(rms/ref) if ref else None,'digital_zero_samples':int(np.count_nonzero(y==0))}
        if kind=='sine':
            basis=np.column_stack([np.sin(2*np.pi*1000*time),np.cos(2*np.pi*1000*time),np.ones(len(y))])
            fit=np.linalg.lstsq(basis,y,rcond=None)[0];src=np.linalg.lstsq(basis,s,rcond=None)[0]
            fundamental=basis[:,:2]@fit[:2];error=y-basis@fit
            row['fundamental_gain_db']=db(np.hypot(*fit[:2])/np.hypot(*src[:2]))
            row['thdn_db']=db(np.linalg.norm(error)/np.linalg.norm(fundamental))
            hann=np.hanning(len(y));side=[]
            for k in (1,2,3):
                for sign in (-1,1):
                    frequency=1000+sign*k*rate/hop
                    if frequency>0:side.append(2*abs(np.sum(error*hann*np.exp(-2j*np.pi*frequency*time)))/sum(hann))
            row['frame_sideband_max_dbc']=db(max(side)/np.hypot(*fit[:2]))
        if kind=='multi':
            frequencies=(100,500,1000,3000,8000)
            basis=np.column_stack([v for f in frequencies for v in (np.sin(2*np.pi*f*time),np.cos(2*np.pi*f*time))])
            actual=np.linalg.lstsq(basis,y,rcond=None)[0];expected=np.linalg.lstsq(basis,s,rcond=None)[0]
            row['frequency_response_db']={str(f):db(np.hypot(*actual[2*i:2*i+2])/np.hypot(*expected[2*i:2*i+2])) for i,f in enumerate(frequencies)}
        rows.append(row)
    return rows

def build(codec,out,cc,env):
    out.mkdir(parents=True,exist_ok=False)
    code=(codec/'lhdc_dec.c').read_text(encoding='utf-8')
    code='unsigned long long diag_concealed,diag_zero_filled[2],diag_preclip[2],diag_nonfinite[2],diag_channel_errors;\n'+code
    anchor='    int conceal = (frame_peak > 2.0f * clip_lim);';assert code.count(anchor)==1
    code=code.replace(anchor,anchor+'''
    for(int n=0;n<samples_per_ch;n++) {
        float samples[2]={dec->pcm_mid[n]*sc,ch_pcm[n]*sc};
        for(int ch=0;ch<2;ch++) {
            if(!isfinite(samples[ch]))diag_nonfinite[ch]++;
            if(fabsf(samples[ch])>clip_lim)diag_preclip[ch]++;
        }
    }
    if(conceal){diag_concealed++;diag_zero_filled[0]+=samples_per_ch;diag_zero_filled[1]+=samples_per_ch;}
''')
    anchor='for (int n = 0; n < samples_per_ch; n++) ch_pcm[n] = 0.0f;';assert code.count(anchor)==1
    code=code.replace(anchor,'diag_channel_errors++;diag_zero_filled[1]+=samples_per_ch;'+anchor)
    (out/'decoder.c').write_text(code,encoding='utf-8')
    exe=out/('decode.exe' if os.name=='nt' else 'decode')
    cmd=[cc,'-O2','-g','-std=gnu11','-fwrapv','-ffp-contract=off','-DLHDC_HOST_BUILD','-I'+str(codec),str(HERE/'decode_file.c'),str(out/'decoder.c'),*map(str,sorted(p for p in codec.glob('*.c') if p.name!='lhdc_dec.c')),'-o',str(exe),'-lm']
    subprocess.run(cmd,check=True,env=env)
    return exe

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--streams',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--codec',type=Path,default=HERE.parents[1]);p.add_argument('--baseline-codec',type=Path)
    p.add_argument('--cc',default=os.environ.get('CC','gcc'));a=p.parse_args()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=False);streams=a.streams.resolve()
    env={k:v for k,v in os.environ.items() if not k.startswith('LHDC_')};cc=shutil.which(a.cc) or a.cc
    env['PATH']=str(Path(cc).resolve().parent)+os.pathsep+env.get('PATH','')
    exe=build(a.codec.resolve(),out/'build',cc,env)
    baseline=build(a.baseline_codec.resolve(),out/'baseline-build',cc,env) if a.baseline_codec else None
    rows=[];failures=[]
    for case in json.loads((streams/'cases.json').read_text(encoding='utf-8')):
        name=case['case'];dest=out/name;dest.mkdir();encoded=streams/(name+'.lhdc');source=streams/(name+'.i32')
        assert digest(encoded)==case['encoded_sha256'] and digest(source)==case['source_sha256'],name
        rate=case['rate'];bits=case['bits'];output_bits=16 if bits==16 else 32
        def decode(program,prefix):
            pcm=dest/(prefix+'.pcm');stats=dest/(prefix+'.json')
            with (dest/(prefix+'.log')).open('w',encoding='utf-8') as log:
                subprocess.run([str(program),str(rate),str(bits),str(encoded),str(pcm),str(stats)],check=True,env=env,stdout=log,stderr=log)
            return pcm,json.loads(stats.read_text(encoding='utf-8'))
        pcm,stats=decode(exe,'output');channels=metrics(pcm,output_bits,rate,bits,source,case['kind'])
        row={**case,'stats':stats,'channels':channels,'pcm_sha256':digest(pcm)}
        failure=stats['frames']!=case['frames'] or any(stats[k] for k in ('rejected_frames','concealed_frames','channel_errors')) or any(stats[k][ch] for k in ('zero_filled_samples','preclip_samples','nonfinite_samples') for ch in range(2))
        if case['kind']=='sine':failure|=any(abs(ch['fundamental_gain_db'])>=.03 for ch in channels)
        if baseline:
            base,base_stats=decode(baseline,'baseline');base_channels=metrics(base,output_bits,rate,bits,source,case['kind'])
            delta=[None if c['rms_gain_db'] is None else c['rms_gain_db']-b['rms_gain_db'] for c,b in zip(channels,base_channels)]
            row['baseline']={'stats':base_stats,'channels':base_channels,'rms_gain_delta_db':delta,'pcm_sha256':digest(base)}
            failure|=any(d is not None and abs(d)>=.01 for d in delta)
            dtype='<i2' if output_bits==16 else '<i4'
            x=np.fromfile(pcm,dtype).astype(float);y=np.fromfile(base,dtype).astype(float)
            assert x.shape==y.shape
            row['baseline']['max_pcm_delta_fs']=float(np.max(abs(x-y))/(2**(output_bits-1)))
        if failure:failures.append(name)
        rows.append(row)
        (out/'results.json').write_text(json.dumps(rows,indent=2)+'\n',encoding='utf-8')
        print('FAIL' if failure else 'PASS',name,flush=True)
    receipt={'cases':len(rows),'frames':sum(r['frames'] for r in rows),'failed_cases':failures,'reference_interface':'encoded frames and original PCM only; no encoder-internal traces/oracles','hardware_measured':False,'baseline_pcm_comparison':baseline is not None}
    (out/'receipt.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
    print(receipt);raise SystemExit(bool(failures))
if __name__=='__main__':main()
