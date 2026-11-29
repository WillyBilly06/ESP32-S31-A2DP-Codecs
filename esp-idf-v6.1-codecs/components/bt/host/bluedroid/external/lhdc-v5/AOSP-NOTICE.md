# AOSP-derived LHDC V5 mathematical adaptations

Copyright (C) 2025 The Android Open Source Project.
Licensed under Apache-2.0; see AOSP-LICENSE-2.0.txt.
Adapted 2026-11-29; modified portions are identified below.

Reference: https://android.googlesource.com/platform/packages/modules/Bluetooth/+/c77db469de80f86660bc053bec4dee0c5d4b947c/system/audio/codecs/lhdcv5/

- src/common/lhdc_level.rs and src/math.rs: binary32 LevelTable/power approximation
  translated into lhdc_aosp_math.h.
- src/enc/process.rs: Q31 mean, smoothing, clamp order and effective Q26 SNS
  multiplier inversion in lhdc_sns_synth.c; channel length/selector semantics.
- src/lhdc_enc/lhdc_enc_freq_process.rs: analytic low-overlap window represented
  as flash constants in lhdc_aosp_windows.h (generator in tests/aosp17).
- Test vectors come from the actual public Rust encoder on original synthetic
  audio. The Rust test drivers call public APIs; no proprietary binary is used.

No KISS FFT source was copied. This notice covers the identified adaptations,
not a relicensing of unrelated decoder code or any codec patents. No vendor
endorsement, conformance certification, or universal interoperability is claimed.
