/* Compare every f32 bit pattern to the actual Rust LevelTable, not a C oracle. */
#include "lhdc_aosp_math.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv) {
 if(argc==1) {
  FILE*f=fopen(FIXTURE_DIR "/levels.bin","rb");if(!f)return 2;
  uint32_t count=0;if(fread(&count,4,1,f)!=1||count>4096)return 2;
  for(unsigned k=0;k<count;k++) {
   int32_t cfg[4];if(fread(cfg,4,4,f)!=4)return 2;
   lhdc_aosp_level t=lhdc_aosp_level_init(cfg[3],cfg[1],cfg[0],cfg[2]);
   for(int i=0;i<512;i++) {
    uint32_t ref[2],actual[2];float v[2]={lhdc_aosp_level_value(t,i),lhdc_aosp_dequant_step(i,cfg[3],cfg[1],cfg[0],cfg[2])};
    if(fread(ref,4,2,f)!=2)return 2;memcpy(actual,v,8);
    if(memcmp(actual,ref,8)){fprintf(stderr,"Golden LevelTable mismatch config=%u index=%d\n",k,i);return 1;}
   }
  }
  if(fgetc(f)!=EOF)return 2;fclose(f);
  if(lhdc_aosp_pcm_scale(480,24,32)!=480.0f||lhdc_aosp_pcm_scale(960,16,16)!=480.0f/32768.0f)return 1;
  printf("PASS AOSP LevelTable golden vectors: %u configurations, %u gain indices, exact f32 level and reciprocal\n",count,count*512);return 0;
 }
 if(argc!=2)return 2;FILE*f=fopen(argv[1],"rb");if(!f)return 2;
 int rates[]={8000,16000,24000,32000,44100,48000,96000,192000};
 int durations[]={25,50,75,100,30};
 unsigned long long count=0;unsigned mismatch=0;
 for(unsigned h=0;h<8;h++)for(int b=16;b<=24;b+=8)for(int d=0;d<5;d++)for(int size=15;size<=1023;size++) {
  lhdc_aosp_level t=lhdc_aosp_level_init(size,b,rates[h],durations[d]);
  for(int i=0;i<512;i++) {
   float values[2]={lhdc_aosp_level_value(t,i),lhdc_aosp_dequant_step(i,size,b,rates[h],durations[d])};
   uint32_t expected[2],actual[2];if(fread(expected,4,2,f)!=2)return 3;memcpy(actual,values,8);
   if(memcmp(expected,actual,8)){if(mismatch++<8)fprintf(stderr,"Mismatch hz=%d bits=%d duration=%d size=%d index=%d\n",rates[h],b,durations[d],size,i);}
   count++;
  }
 }
 if(fgetc(f)!=EOF)return 4;fclose(f);
 if(lhdc_aosp_level_value(lhdc_aosp_level_init(125,24,48000,50),-1)!=0 || lhdc_aosp_level_value(lhdc_aosp_level_init(125,24,48000,50),512)!=0)return 5;
 printf("{\"indices_checked\":%llu,\"f32_values_checked\":%llu,\"mismatches\":%u}\n",count,2*count,mismatch);
 return mismatch?1:0;
}
