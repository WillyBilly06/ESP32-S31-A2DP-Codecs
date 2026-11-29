// Original host harness: generate synthetic PCM and call the external encoder.
// No encoder source is embedded; only the public encode API is used.
use std::{env,fs::File,io::{Write,BufWriter}};
use lhdcv5::enc::{context::Context,process::*};
fn main() {
 let a:Vec<String>=env::args().collect(); assert!(a.len()==9);
 let rate:i32=a[1].parse().unwrap(); let bits:i32=a[2].parse().unwrap();
 let bitrate:i32=a[3].parse().unwrap(); let db:f64=a[4].parse().unwrap();
 let frames:usize=a[5].parse().unwrap(); let kind=&a[6]; let base=&a[7];
 let mut ctx=Context::new(2,192000,50,0).unwrap();ctx.set_version(1).unwrap();
 lhdc_enc_init(2,bits,rate,50,bitrate,&mut ctx).unwrap();
 let mut hop=0;lhdc_enc_get_samples_per_frame(&mut hop,&mut ctx);let h=hop as usize;
 let mut pcm=vec![0i32;h*2];let mut out=vec![0u8;4096];let mut seed=0x12345678u32;
 let mut orig=BufWriter::new(File::create(format!("{}.i32",base)).unwrap());
 let mut encoded=BufWriter::new(File::create(format!("{}.lhdc",base)).unwrap());
 let amp=10f64.powf(db/20.0)*(2f64.powi(bits-1)-1.0);
 let hz:f64=a[8].parse().unwrap();
 for fr in 0..frames {
  for n in 0..h {for ch in 0..2 {
    let t=(fr*h+n) as f64/rate as f64;let p=ch as f64*0.31;
    let sample=match kind.as_str() {
      "sine" => (std::f64::consts::TAU*hz*t+p).sin(),
      "multi" => [100.,500.,1000.,3000.,8000.].iter().map(|f|(std::f64::consts::TAU*f*t+p).sin()).sum::<f64>()/5.,
      "noise" => {seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;(seed as i32 as f64)/2147483648.},
      // Original deterministic musical test passage: arpeggio, bass, decaying
      // harmonics and percussive noise. Not a recording or a commercial song.
      "music" => {
        let notes=[261.625565,329.627557,391.995436,523.251131];
        let note=notes[((t*8.) as usize+ch)%4];let beat=(t*8.).fract();
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        0.42*(-4.*beat).exp()*((std::f64::consts::TAU*note*t+p).sin()+
           0.25*(std::f64::consts::TAU*2.*note*t).sin())+
        0.24*(std::f64::consts::TAU*65.406391*t).sin()+
        0.12*(-35.*beat).exp()*(seed as i32 as f64)/2147483648.
      },
      "silence" => 0.,
      _ => panic!("unknown signal; supply real music separately"),
    };
    pcm[ch*h+n]=(amp*sample).round() as i32;
  }}
  for n in 0..h {for ch in 0..2 {orig.write_all(&pcm[ch*h+n].to_le_bytes()).unwrap();}}
  let mut count=0;lhdc_enc_encode(&mut pcm,&mut out,&mut count,&mut ctx);
  encoded.write_all(&out[..count as usize]).unwrap();
 }
}
