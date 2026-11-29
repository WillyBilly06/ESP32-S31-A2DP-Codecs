/* Modified AOSP-derived mathematical portions: see AOSP-NOTICE.md. */
#include "lhdc_tables.h"
#include "lhdc_bit_reader.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ================================================================
 * REAL EXTRACTED DATA FROM liblhdcv5.so (LHDC V5 Encoder Binary)
 * ================================================================ */

/* Band offset tables - MDCT coefficient start index per scale factor band */
static const uint16_t _band_off_480[] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18,
    20, 22, 24, 28, 32, 36, 42, 48, 56, 64,
    74, 85, 98, 112, 130, 149, 172, 198, 228, 262,
    302, 348, 400
};

static const uint16_t _band_off_480_hr[] = {
    0, 2, 4, 6, 8, 10, 12, 14, 16, 18,
    20, 22, 24, 28, 32, 37, 43, 50, 58, 68,
    79, 92, 107, 124, 144, 168, 195, 226, 263, 306,
    355, 413, 480
};

static const uint16_t _band_off_480_lb[] = {
    0, 3, 6, 9, 12, 15, 18, 21, 24, 28,
    33, 39, 45, 54, 63, 74, 87, 103, 121, 142,
    167, 196, 231, 272, 320
};

static const uint16_t _band_off_960[] = {
    0, 4, 8, 12, 16, 20, 24, 28, 32, 36,
    40, 44, 48, 56, 64, 74, 86, 100, 116, 136,
    158, 184, 214, 248, 288, 336, 390, 452, 526, 612,
    710, 826, 960
};

static const uint16_t _band_off_1920[] = {
    0, 8, 16, 24, 32, 40, 48, 56, 64, 72,
    80, 88, 96, 112, 128, 148, 172, 200, 232, 272,
    316, 368, 428, 496, 576, 672, 780, 904, 1052, 1224,
    1420, 1652, 1920
};

/* Band scale tables - (mantissa, exponent) pairs for quantization scale */
static const uint16_t _band_scale_480[] = {
    0, 2048, 0, 2048, 0, 2048, 0, 2048, 0, 2048,
    0, 2048, 0, 2048, 0, 2048, 0, 2048, 0, 2048,
    0, 2048, 0, 2048, 34468, 1365, 62791, 1820, 18788, 2428,
    51220, 2158, 51214, 2878, 12294, 2879, 30039, 3839, 0, 4096,
    35972, 4965, 62131, 5602, 63041, 6937, 61505, 7195, 58250, 9090,
    37061, 10014, 47055, 11813, 21845, 13653, 730, 16065, 38087, 18209,
    35147, 21115, 1172, 24909
};

static const uint16_t _band_scale_480_hr[] = {
    0, 1024, 0, 1024, 0, 1024, 0, 1024, 0, 1024,
    0, 1024, 0, 1024, 0, 1024, 0, 1024, 0, 1024,
    0, 1024, 0, 1024, 14367, 723, 37638, 1021, 26847, 1154,
    57179, 1358, 16387, 1645, 31476, 2033, 58576, 2297, 51312, 2950,
    55498, 3526, 36903, 4317, 14648, 5381, 210, 6461, 22370, 7605,
    11953, 9549, 7660, 11748, 41343, 13903, 1252, 16899, 38057, 20947,
    53069, 24997, 10760, 30567
};

static const uint16_t _band_scale_480_lb[] = {
    43691, 2730, 43691, 2730, 43691, 2730, 43691, 2730, 43691, 2730,
    43691, 2730, 43691, 2730, 43691, 2730, 3401, 2731, 34930, 2913,
    46895, 3237, 36903, 4317, 24595, 3838, 36419, 5118, 43692, 5584,
    35289, 6301, 41270, 6827, 9646, 8093, 40364, 9250, 9925, 10362,
    13052, 11912, 25, 13162, 16522, 14983, 43691, 17066
};

static const uint16_t _band_scale_960[] = {
    0, 1024, 0, 1024, 0, 1024, 0, 1024, 0, 1024,
    0, 1024, 0, 1024, 0, 1024, 0, 1024, 0, 1024,
    0, 1024, 0, 1024, 14367, 723, 37638, 1021, 26847, 1154,
    57179, 1358, 16387, 1645, 31476, 2033, 58576, 2297, 51312, 2950,
    55498, 3526, 36903, 4317, 14648, 5381, 210, 6461, 22370, 7605,
    11953, 9549, 7660, 11748, 41343, 13903, 1252, 16899, 38057, 20947,
    53069, 24997, 10760, 30567
};

static const uint16_t _band_scale_1920[] = {
    0, 960, 0, 960, 0, 960, 0, 960, 0, 960,
    0, 960, 0, 960, 0, 960, 0, 960, 0, 960,
    0, 960, 0, 960, 1181, 678, 47573, 957, 16976, 1082,
    61796, 1273, 27650, 1542, 25412, 1906, 18050, 2154, 23529, 2766,
    27453, 3306, 46884, 4047, 58788, 5044, 12485, 6057, 491, 7130,
    23493, 8952, 56332, 11013, 42854, 13034, 54421, 15842, 23390, 19638,
    29272, 23435, 46951, 28656
};

/* Step size table - quantization step sizes (positive + negative halves) */
const uint16_t lhdc_step_size_table[128] = {
    6, 13, 19, 26, 32, 38, 45, 51, 58, 64,
    77, 90, 102, 115, 128, 141, 154, 166, 186, 205,
    224, 243, 262, 282, 301, 326, 352, 378, 403, 429,
    461, 493, 525, 557, 595, 634, 672, 717, 762, 813,
    870, 934, 1005, 1082, 1165, 1254, 1350, 1453, 1562, 1677,
    1798, 1926, 2061, 2202, 2349, 2502, 2662, 2829, 3002, 3187,
    3386, 3603, 3840, 4096,
    65530, 65523, 65517, 65510, 65504, 65498, 65491, 65485, 65478, 65472,
    65459, 65446, 65434, 65421, 65408, 65395, 65382, 65370, 65350, 65331,
    65312, 65293, 65274, 65254, 65235, 65210, 65184, 65158, 65133, 65107,
    65075, 65043, 65011, 64979, 64941, 64902, 64864, 64819, 64774, 64723,
    64666, 64602, 64531, 64454, 64371, 64282, 64186, 64083, 63974, 63859,
    63738, 63610, 63475, 63334, 63187, 63034, 62874, 62707, 62534, 62349,
    62150, 61933, 61696, 61440
};

/* Bitrate tables (kbps) */
const uint32_t lhdc_bitrate_table_44k[10]  = { 64, 128, 192, 240, 320, 400, 480, 900, 1000, 2000 };
const uint32_t lhdc_bitrate_table_48k[10]  = { 64, 128, 192, 256, 320, 400, 500, 900, 1000, 2000 };
const uint32_t lhdc_bitrate_table_96k[10]  = { 64, 128, 192, 256, 320, 400, 500, 900, 1000, 2000 };
const uint32_t lhdc_bitrate_table_192k[10] = { 64, 128, 192, 256, 320, 400, 500, 900, 1000, 2000 };

/* Band stop table - (frequency_hz, sample_offset) pairs */
const uint32_t lhdc_band_stop_table[36] = {
    50, 120, 60, 120, 68, 120, 72, 140, 76, 160,
    80, 400, 84, 400, 88, 400, 92, 480, 96, 480,
    100, 480, 120, 480, 140, 480, 160, 600, 180, 840,
    200, 840, 220, 960, 1000, 1920
};

/* Band configuration descriptors */
const lhdc_band_cfg_desc_t lhdc_band_cfgs[LHDC_BAND_CFG_COUNT] = {
    /* ma_win1/ma_win2 read directly from the liblhdcv5.so band_cfg struct array
     * (stride 0x30; ma_win1@0x28, ma_win2@0x2c; split@0x20). Ground truth, NOT
     * scaled guesses: 48k(split80)=57/63, 96k(split160)=96/64, 192k(split320)=
     * 96/64. The earlier 96k 114/126 / 192k 228/252 were wrong 2x guesses and
     * desynced the FAC range decoder past coeff ~96 -> garbage on dense frames.
     * (tools/dump_band_cfg.py) */
    { LHDC_BAND_CFG_480,    32, 480,  _band_off_480,    _band_scale_480,    57,  63 },
    { LHDC_BAND_CFG_480_HR, 32, 480,  _band_off_480_hr, _band_scale_480_hr, 57,  63 },
    { LHDC_BAND_CFG_480_LB, 24, 480,  _band_off_480_lb, _band_scale_480_lb, 57,  63 },
    { LHDC_BAND_CFG_960,    32, 960,  _band_off_960,    _band_scale_960,    96,  64 },
    { LHDC_BAND_CFG_1920,   32, 1920, _band_off_1920,   _band_scale_1920,   96,  64 },
};

/* ---- Helper functions ---- */

const lhdc_band_cfg_desc_t *lhdc_get_band_cfg(uint32_t sample_rate, uint8_t frame_duration_ms)
{
    /*
     * Validated against the real encoder: for HR-class streams (the default
     * negotiated), spf -> band config / MDCT size:
     *   spf=240 (44.1/48k @5ms) -> band_480_HR, MDCT 480, 240 spectral lines
     *   spf=480 (96k  @5ms)     -> band_960,    MDCT 960, 480 lines
     *   spf=960 (192k @5ms)     -> band_1920,   MDCT 1920, 960 lines
     * All use 32 bands. (band_480 / band_480_LB are non-HR variants.)
     */
    uint16_t spf = lhdc_get_samples_per_frame(sample_rate, frame_duration_ms);
    if (spf <= 240)       return &lhdc_band_cfgs[LHDC_BAND_CFG_480_HR];
    else if (spf <= 480)  return &lhdc_band_cfgs[LHDC_BAND_CFG_960];
    else                  return &lhdc_band_cfgs[LHDC_BAND_CFG_1920];
}

uint16_t lhdc_get_samples_per_frame(uint32_t sample_rate, uint8_t frame_duration_ms)
{
    return (uint16_t)((uint64_t)sample_rate * frame_duration_ms / 1000);
}

uint16_t lhdc_get_mdct_size(uint32_t sample_rate, uint8_t frame_duration_ms)
{
    /* Return the full IMDCT/MDCT length, not the hop size.
     * 96 kHz/5 ms: samples_per_frame=480 but mdct_size=960.
     * Returning the hop here can under-size buffers/tables in callers that use
     * this public helper.
     */
    const lhdc_band_cfg_desc_t *bc = lhdc_get_band_cfg(sample_rate, frame_duration_ms);
    return bc ? bc->mdct_size : lhdc_get_samples_per_frame(sample_rate, frame_duration_ms) * 2;
}

const uint32_t *lhdc_get_bitrate_table(uint32_t sample_rate)
{
    switch (sample_rate) {
        case 44100:  return lhdc_bitrate_table_44k;
        case 48000:  return lhdc_bitrate_table_48k;
        case 96000:  return lhdc_bitrate_table_96k;
        case 192000: return lhdc_bitrate_table_192k;
        default:     return lhdc_bitrate_table_48k;
    }
}

/*
 * MDCT window (PROJECT_CONTEXT §9, from mdct_init): Princen-Bradley
 * power-complementary window  w[i] = sin((pi/2) * sin^2(pi*(i+0.5)/L)) where
 * L = window length = mdct_size. The denominator MUST be the window length, not
 * twice it: with denominator L the window is the symmetric bell satisfying
 * w[i]^2 + w[i+L/2]^2 = 1 (since sin^2(theta)+sin^2(theta+pi/2)=1), which is what
 * makes the IMDCT overlap-add cancel time-domain aliasing (TDAC). Using 2*L
 * yields a non-symmetric, non-power-complementary window that breaks TDAC:
 * a steady tone cancels in steady-state overlap-add.
 * (Named lhdc_gen_kbd_window for ABI compatibility; it is not KBD.)
 */
/*
 * The REAL LHDC V5 MDCT window (mdct_size=480 -> 44.1k/48k @5ms), recovered from
 * the Savitech encoder (liblhdcv5.so) and validated to bit-clean reconstruction.
 * It is NOT a full sine/Vorbis bell — it is a LOW-OVERLAP window: zero at the
 * edges, short (~78-sample) sine transitions, and a flat 1.0 middle. Satisfies
 * Princen-Bradley exactly (w[n]^2+w[n+240]^2=1). Using the wrong (full-bell)
 * window leaves a -17 dB amplitude-modulation comb at the 200 Hz frame rate
 * ("dirty" tones); this table drives every swept tone to <= -65 dB sidebands.
 * Derivation: tools/ joint window-solve over a 0-22 kHz encoder sweep + the
 * encoder's ctx window dump; held-out frequencies validated -64..-77 dB.
 */
#include "lhdc_aosp_windows.h"

const float *lhdc_get_window_const(int mdct_size)
{
    /* Use the verified low-overlap const windows. LHDC_WIN_960 / LHDC_WIN_1920
     * are the exact 2x / 4x scalings of the bit-clean LHDC_WIN_480 (zero pad
     * 76->152->304, matching the encoder's rate-scaled analysis window).
     *
     * NOTE: an earlier "HR fix" returned NULL here so lhdc_gen_kbd_window()
     * would build a num4=144/repeating=192 window for 960. That window does NOT
     * match the encoder: a 96k 50 Hz round-trip through the real liblhdcv5.so
     * encoder showed it breaks TDAC, leaving a -38 dB amplitude-modulation comb
     * at the 200 Hz frame rate (odd-harmonic sidebands 150/250/350 Hz) -- the
     * "dirty/muffle" only-at-96k artifact. The const LHDC_WIN_960 restores TDAC.
     */
    if (mdct_size == 480)  return LHDC_WIN_480;
    if (mdct_size == 960)  return LHDC_WIN_960;
    if (mdct_size == 1920) return LHDC_WIN_1920;
    return NULL;
}

void lhdc_gen_kbd_window(float *window, int mdct_size)
{
    int i, N = mdct_size;
    /* The encoder uses the Vorbis-style power-complementary MDCT window
     * w[n] = sin((pi/2) * sin^2((n+0.5)*pi/N))  (recovered from the reference
     * decoder's lhdc_dec_lossy_time_table_start). The synthesis window MUST match
     * the encoder's analysis window for TDAC / perfect reconstruction — the old
     * hardcoded low-overlap LHDC_WIN_480 only cleaned up tones (sparse spectra)
     * but broke TDAC on dense content, garbling real music. */
    int use_old = 0;
#if defined(LHDC_HOST_BUILD)
    { const char *e = getenv("LHDC_OLDWIN"); if (e) use_old = atoi(e); }
#endif
    if (N == 480 && use_old) {
        for (i = 0; i < 480; i++) window[i] = LHDC_WIN_480[i];
        return;
    }
    /*
     * LHDC uses a LOW-OVERLAP MDCT window (recovered from the reference decoder's
     * lhdc_dec_lossy_time_table_start): num4 zero-pad samples, a `repeating`-long
     * Vorbis sine transition, a flat 1.0 middle, a `repeating` fall, num4 zeros.
     * With 50% overlap-add this satisfies TDAC because
     *   sin^2((pi/2)sin^2(t)) + sin^2((pi/2)cos^2(t)) = 1.
     * The 48k/5ms config: N=480, repeating=96, num4 = N/4 - repeating/2 = 72.
     * (Old code used a full Vorbis/KBD window over all N -> wrong overlap structure
     * -> TDAC failed on dense/non-stationary content -> real-music garble.)
     */
    {
        int repeating, num4;
        switch (N) {
            case 480: repeating = 96;  num4 = 72;  break;   /* 48k/44.1k 5ms */
            case 960: repeating = 192; num4 = 144; break;   /* 96k 5ms (scaled x2) */
            case 1920: repeating = 384; num4 = 288; break;  /* 192k 5ms (scaled x4) */
            default:  repeating = N / 4; num4 = 0; break;   /* fallback: full 50% sine */
        }
        for (i = 0; i < N; i++) {
            if (i < num4 || i >= N - num4) {
                window[i] = 0.0f;
            } else if (i < num4 + repeating) {
                /* rising edge: vorbis sin(sin^2) over `repeating` */
                int j = i - num4;
                float s = sinf(((j + 0.5f) * ((float)M_PI / 2.0f)) / (float)repeating);
                window[i] = sinf(((float)M_PI / 2.0f) * s * s);
            } else if (i >= N - num4 - repeating) {
                /* falling edge = mirror of the rising edge (window symmetric) */
                int j = (N - 1 - i) - num4;
                float s = sinf(((j + 0.5f) * ((float)M_PI / 2.0f)) / (float)repeating);
                window[i] = sinf(((float)M_PI / 2.0f) * s * s);
            } else {
                window[i] = 1.0f;   /* flat middle */
            }
        }
    }
}

/* ================================================================
 * FAC (Fast Arithmetic Coding) Decoder
 * ================================================================ */

void lhdc_fac_dec_init(lhdc_fac_dec_t *fac, uint8_t num_symbols)
{
    fac->range = 0xFFFFFFFF;
    fac->low = 0;
    fac->num_symbols = num_symbols;
    fac->total_count = 0;
    for (int i = 0; i < num_symbols; i++) {
        fac->sym_count[i] = 1;
        fac->total_count++;
    }
}

int lhdc_fac_dec_read(lhdc_fac_dec_t *fac, lhdc_dec_bit_reader_t *br)
{
    uint32_t range = fac->range;
    uint32_t low = fac->low;
    uint32_t total = fac->total_count;
    if (total == 0) return -1;

    if (range < 0x1000000) {
        low = (low << 8) | lhdc_bit_reader_read(br, 8);
        range <<= 8;
    }

    uint32_t target = (low >> 24) & 0xFF;
    uint32_t cum = 0;
    int symbol = 0;
    for (int i = 0; i < fac->num_symbols; i++) {
        cum += fac->sym_count[i];
        if (target < (cum * 256) / total) { symbol = i; break; }
    }

    uint32_t sym_low = 0;
    for (int i = 0; i < symbol; i++) sym_low += fac->sym_count[i];
    low = low + range * sym_low / total;
    range = range * fac->sym_count[symbol] / total;
    fac->range = range;
    fac->low = low;

    fac->sym_count[symbol]++;
    fac->total_count++;

    if (fac->total_count > 16384) {
        fac->total_count = 0;
        for (int i = 0; i < fac->num_symbols; i++) {
            fac->sym_count[i] = (fac->sym_count[i] + 1) / 2;
            fac->total_count += fac->sym_count[i];
        }
    }
    return symbol;
}
