"""Recreate analytic binary32 flash windows from the AOSP low-overlap formula."""
from pathlib import Path
import math,struct

def generate():
    text=['/* AOSP 2025, Apache-2.0. Analytic 5ms synthesis windows. */']
    f32=lambda x:struct.unpack('<f',struct.pack('<f',x))[0]
    for n in (480,960,1920):
        overlap=n//5;pad=n//4-overlap//2
        edge=[f32(math.sin(math.pi/2*math.sin(math.pi/2*(i+.5)/overlap)**2)) for i in range(overlap)]
        values=[0.0]*pad+edge+[1.0]*(n-2*pad-2*overlap)+edge[::-1]+[0.0]*pad
        text.append('static const float LHDC_WIN_%d[%d] = {'%(n,n))
        for i in range(0,n,8):text.append('    '+', '.join(x.hex()+'f' for x in values[i:i+8])+',')
        text.append('};')
    return '\n'.join(text)+'\n'
if __name__=='__main__':
    expected=(Path(__file__).resolve().parents[2]/'lhdc_aosp_windows.h').read_text()
    assert expected==generate(),'Window constants differ from analytic generator'
    print('PASS analytic windows: 480/960/1920, exact binary32 constants')
