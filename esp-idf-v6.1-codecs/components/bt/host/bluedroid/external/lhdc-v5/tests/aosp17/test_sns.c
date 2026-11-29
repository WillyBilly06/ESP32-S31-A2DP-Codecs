/* Golden gains come from the actual public AOSP lhdc_freq_shift_apply_encode,
 * using a 2^26 impulse to recover its effective signed-Q26 multiplier. */
#include "lhdc_sns_synth.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
    FILE*f=fopen(FIXTURE_DIR "/sns-inverse.f32","rb");assert(f);
    lhdc_dec_sns_params_t p={0};uint16_t off=0;
    for(int sf=-1024;sf<=2560;sf++){
        float output=1.0f,expected=0;p.scale_factors[0]=sf;
        assert(fread(&expected,4,1,f)==1);
        lhdc_sns_synth_apply(&output,&p,1,&off,NULL,1);
        if(memcmp(&output,&expected,4)){fprintf(stderr,"SNS gain mismatch sf=%d actual=%g expected=%g\n",sf,output,expected);return 1;}
    }
    uint8_t bytes[8]={0}; lhdc_dec_bit_reader_t br;
    for(int n=-1;n<4;n++) {lhdc_bit_reader_init(&br,bytes,sizeof bytes);assert(lhdc_sns_decode_params(&br,&p,n)==LHDC_DEC_BITSTREAM_ERROR);}
    lhdc_bit_reader_init(&br,bytes,sizeof bytes);assert(lhdc_sns_decode_params(&br,&p,LHDC_DEC_MAX_SFB+1)==LHDC_DEC_BITSTREAM_ERROR);
    assert(fgetc(f)==EOF);fclose(f);puts("PASS actual AOSP effective Q26 inverse SNS gains: all3585 scalefactors bit-exact");return 0;
}
