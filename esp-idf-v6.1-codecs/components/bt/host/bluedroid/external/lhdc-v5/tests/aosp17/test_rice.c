/* Minimal captured actual-AOSP Rice counterexample. */
#include "lhdc_entropy_dec.h"
#include "lhdc_bit_reader.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static void rice_test(void){
    FILE*f=fopen(FIXTURE_DIR "/rice-over-2n.bin","rb");assert(f);
    uint8_t data[40],fac[1024],s1[480],s2[960];assert(fread(data,1,40,f)==40);fclose(f);
    lhdc_dec_bit_reader_t br;lhdc_bit_reader_init(&br,data,40);lhdc_bit_reader_read(&br,32);lhdc_bit_reader_read(&br,22);
    int32_t q[480];int used=0;const int expected[14]={0,2,0,4,0,7,2,3,0,18,0,0,4,26};
    assert(lhdc_entropy_decode_spectrum_ex2(q,480,&br,14,160,96,64,&used,fac,1024,s1,s2,960)==LHDC_DEC_OK);
    for(unsigned i=0;i<14;i++)assert(q[i]==expected[i]);
    puts("PASS AOSP Rice regression: 14 coefficients require 29 pass2 symbols (old 2n cap corrupted coefficient13)");
}
int main(void){rice_test();return 0;}
