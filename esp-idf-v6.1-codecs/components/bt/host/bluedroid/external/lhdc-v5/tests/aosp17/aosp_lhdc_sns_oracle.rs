use std::{fs::File,io::Write};
use lhdcv5::{enc::{context::Context,process::*},lhdc_enc::lhdc_enc_header::SegmentSettings};
fn main(){let mut ctx=Context::new(2,192000,50,0).unwrap();lhdc_enc_init(2,24,48000,50,400000,&mut ctx).unwrap();
let mut settings=SegmentSettings::default();assert!(settings.init(240));
let mut power=ctx.ebuffer.power_of_2_tbl.to_vec();let mut f=File::create(std::env::args().nth(1).unwrap()).unwrap();
for sf in -1024..=2560 {let mut data=vec![1i32<<26;512];let mut shifts=vec![sf;32];
lhdc_freq_shift_apply_encode(&mut settings,&mut power,&mut shifts,&mut data,240);
let effective=data[0]as f32*0.00000001490116119384765625f32;let inverse=1.0f32/effective;f.write_all(&inverse.to_le_bytes()).unwrap();}}
