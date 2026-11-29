"""Check existing decoder tables against its analytic low-overlap equation."""
from pathlib import Path
import math, re, struct

def check(codec):
    text=(codec/'lhdc_tables.c').read_text(encoding='utf-8')
    for length in (480,960,1920):
        match=re.search(r'LHDC_WIN_%d\[%d\]\s*=\s*\{(.*?)\};'%(length,length),text,re.S)
        assert match, ('Missing window',length)
        values=[float.fromhex(v.strip().removesuffix('f')) for v in match[1].split(',') if v.strip()]
        width=length//5; padding=length//4-width//2
        assert len(values)==length and values==values[::-1]
        for i,actual in enumerate(values):
            j=min(i,length-1-i)-padding
            expected=0.0 if j<0 else 1.0 if j>=width else math.sin(math.pi/2*math.sin(math.pi/2*(j+.5)/width)**2)
            assert struct.pack('<f',actual)==struct.pack('<f',expected),(length,i)
        error=max(abs(values[i]**2+values[i+length//2]**2-1) for i in range(length//2))
        assert error<1.3e-7,(length,error)
        print('PASS window',length,'equation/symmetry, PB error',error)
if __name__=='__main__':check(Path(__file__).resolve().parents[2])
