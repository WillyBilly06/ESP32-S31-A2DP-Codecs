/* Boundary and flat-envelope behavior, not an encoder-internals oracle. */
#include "lhdc_sns_synth.h"
#include "lhdc_bit_reader.h"
#include "test_check.h"
#include <stdint.h>
#include <stdio.h>
int main(void)
{
    uint8_t bytes[8]={0xf0}; /* mode 23: flat-envelope escape */
    lhdc_dec_sns_params_t params={0};
    lhdc_dec_bit_reader_t reader;
    for(int n=-1;n<4;n++) {
        lhdc_bit_reader_init(&reader,bytes,sizeof bytes);
        CHECK(lhdc_sns_decode_params(&reader,&params,n)==LHDC_DEC_BITSTREAM_ERROR);
    }
    lhdc_bit_reader_init(&reader,bytes,sizeof bytes);
    CHECK(lhdc_sns_decode_params(&reader,&params,LHDC_DEC_MAX_SFB+1)==LHDC_DEC_BITSTREAM_ERROR);
    for(int n=24;n<=32;n+=8) {
        lhdc_bit_reader_init(&reader,bytes,sizeof bytes);
        CHECK(lhdc_sns_decode_params(&reader,&params,n)==LHDC_DEC_OK);
        for(int i=0;i<n;i++) CHECK(params.scale_factors[i]==0);
        float output[32];uint16_t offsets[32];
        for(int i=0;i<n;i++){output[i]=1.0f;offsets[i]=(uint16_t)i;}
        lhdc_sns_synth_apply(output,&params,n,offsets,NULL,n);
        for(int i=0;i<n;i++) CHECK(output[i]==1.0f);
    }
    puts("PASS SNS width guards and unity flat envelope");
    return 0;
}
