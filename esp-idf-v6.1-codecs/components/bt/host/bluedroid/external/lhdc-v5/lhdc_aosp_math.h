/* LHDC V5 mathematics ported from AOSP Android 17, Apache-2.0.
 * Copyright (C) 2025 The Android Open Source Project
 * Reference: c77db469de80f86660bc053bec4dee0c5d4b947c
 * src/common/lhdc_level.rs, src/math.rs. Keep f32 operation ordering;
 * build without floating-point contraction. size is BYTES PER CHANNEL.
 */
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

typedef struct { int start; float jump; } lhdc_aosp_level;
static inline lhdc_aosp_level lhdc_aosp_level_init(int size, int resolution, int hz, int ms) {
    lhdc_aosp_level t = {1, 0};
    float maximum = 30.0f;
    if (ms % 25 == 0 && ms <= 100) {
        float a=0, c=0;
        if (resolution == 24) {
            switch(hz) {
            case 8000: case 16000: case 24000: case 32000: case 44100: case 48000:
                a=26.2f; c=16.4f; break;
            case 96000: a=25.7f; c=20.75f; break;
            case 192000: a=25.7f; c=24.42f; break;
            }
        } else if (resolution == 16) {
            switch(hz) {
            case 8000: case 16000: case 24000: case 32000: case 44100:
                a=26.15f; c=16.42f; break;
            case 48000: a=26.18f; c=16.32f; break;
            }
        }
        if (a != 0) maximum = a - (a-c)/575.0f * (float)(size-50);
        if (resolution == 24) t.start=(int)(maximum/4.0f);
        if (resolution == 16) t.start=(int)(maximum/2.5f);
    }
    t.jump=(maximum-(float)t.start)/(float)(504-t.start-1);
    return t;
}
static inline float lhdc_aosp_exponent(lhdc_aosp_level t, int index) {
    float e=(float)((index<504?index:504)-t.start)*t.jump+(float)t.start;
    e+=(float)((index>504?index:504)-504);
    return fminf(e,30.0f);
}
static inline float lhdc_aosp_power2(float x) {
    float offset=x<0.0f?1.0f:0.0f, clip=fmaxf(x,-126.0f);
    int w=(int)clip;
    float z=clip-(float)w+offset;
    uint32_t bits=(uint32_t)(8388608.0f*(clip+121.274055f+
        27.728024f/(4.8425255f-z)-1.4901291f*z));
    float result; memcpy(&result,&bits,sizeof result); return result;
}
static inline float lhdc_aosp_level_value(lhdc_aosp_level t, int index) {
    /* The bitstream index is 9 bits. Never permit an invalid shift. */
    if ((unsigned)index>=512u) return 0.0f;
    if (index>t.start) return 1.0f/lhdc_aosp_power2(lhdc_aosp_exponent(t,index));
    return 1.0f/(float)(1u<<index);
}
static inline float lhdc_aosp_dequant_step(int index,int size,int resolution,int hz,int ms) {
    float level=lhdc_aosp_level_value(lhdc_aosp_level_init(size,resolution,hz,ms),index);
    return level!=0.0f?1.0f/level:0.0f;
}

/* Encoder FFT is normalized by H/2, analysis input by 2^(31-resolution).
 * Our inverse uses 1/H (half the usual MDCT inverse). Hence synthesis unit
 * is 2^(31-resolution)/H source LSB. Container promotion adds
 * 2^(out_bits-resolution), giving H*2^(out_bits-31), not (H/240)^2. */
static inline float lhdc_aosp_pcm_scale(int mdct_size,int resolution,int out_bits) {
    (void)resolution;
    return ldexpf((float)(mdct_size/2),out_bits-31);
}
