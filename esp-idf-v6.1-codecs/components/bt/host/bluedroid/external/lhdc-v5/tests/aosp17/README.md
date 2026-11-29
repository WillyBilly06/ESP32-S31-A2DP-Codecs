# AOSP Android 17 LHDC V5 regression tests

These tests use the native decoder sources directly. They do not depend on a
player, downstream source generator, Android runtime, proprietary codec binary,
Bluetooth stack, or audio device. Python 3.9+ and GCC/Clang are required on a
little-endian host. No network, firmware flashing, or Rust build occurs during
the ordinary regression run.

From this directory:

```sh
python run_tests.py --cc gcc
python check_windows.py
```

Assertions are deliberately enabled; do not compile these tests with NDEBUG.
The runner removes LHDC_* environment overrides from child processes. Host-only
existing diagnostic globals are supplied by host_support.c, with zero defaults.

## Checks

- 112 configurations x all 512 gain indices: compare the exact binary32 encoder
  level and inverse step with values from the actual Rust LevelTable (57,344
  indices). This is an independent Rust oracle, not the translated C formula.
- All 3585 legal SNS scalefactors (-1024..2560): compare the inverse of the
  effective signed Q26 multiplier used by lhdc_freq_shift_apply_encode.
- Nine 40-frame actual-AOSP streams: four rates x 16/24-bit at 400kbps/-20dBFS,
  plus 48kHz/24-bit/1Mbps/-6dBFS with legitimate large quantized coefficients.
  Fit sine and cosine separately for each channel, avoiding sample-phase and
  44.1kHz non-integer-cycle RMS errors. Gain tolerance is 0.03dB and coherence
  must exceed 0.9999. A -20dBFS-peak sine has -23.0103dBFS ideal RMS.
- Reject invalid SNS widths below the four-tap smoother minimum or above the
  buffer capacity; actual decoder band configurations remain 24/32.
- When the companion Rice patch is present: its 40-byte AOSP counterexample
  requires 29 pass2 symbols for 14 coefficients. Original 2*count truncates it.
  run_rice.py can also run this test independently of the gain patch.

Fixture input/configuration provenance, pinned AOSP source hashes, and locked
Cargo dependencies are in fixtures/. Generated signals are original synthetic
audio, not commercial music or private recordings.

## Reproduce expected values with actual AOSP Rust

Fetch the lhdcv5 subtree at commit c77db469de80f86660bc053bec4dee0c5d4b947c:

https://android.googlesource.com/platform/packages/modules/Bluetooth/+/c77db469de80f86660bc053bec4dee0c5d4b947c/system/audio/codecs/lhdcv5/

Provide its extracted contents, not a modified working tree. All 28 source
hashes are checked before use. The script copies those verified files into a
new output directory, adds only external public-API drivers, preserves the
encoder mathematics and copies the supplied Cargo.lock.audit. With Rust/Cargo
and the locked dependencies already cached:

```sh
python regenerate.py --source /path/to/pinned/lhdcv5 --output /new/output/path
```

Only if fetching Cargo dependencies is desired, explicitly add --fetch. The
build itself uses --locked --offline, disables FMA, and compares regenerated
SHA-256 values with the checked-in fixtures. This recreates levels, effective
SNS inverse gains and all nine encoded streams. If the companion Rice fixture
is present, it additionally recreates its musical input and extracts frame37,
channel1 after descrambling only the leading eight channel bytes.

The complete 41,328,640-index Rust oracle used during the investigation is not
checked in (330MB). Add --full-level to regenerate it as full-level.bin and
verify its fixed SHA-256. test_level.c also accepts that raw oracle file as an argument;
the compact all-512-index regression is the normal test. Configurations outside
the normal 5ms codec mode test LevelTable branches, not new A2DP capabilities.

## Mathematical scope

LevelTable size is per-channel bytes, excluding the two-byte outer header.
The split is truncated, not rounded or capped at five. The AOSP piecewise knot
is 504 while the interpolation denominator is 503-start; those are not the same
boundary. Preserve the actual binary32 power approximation and reciprocal order.
At 48k/24-bit/400kbps/stereo/index100, the old step differs by about -5.95dB;
this is a dequantization example, not a universal final-PCM gain constant.

SNS reverses the effective truncated/saturated Q26 multiplier, not its floating
precursor. It uses the AOSP Q31 reciprocal mean, edge smoothing, and clamp-before-
negate order. The residual field threshold and band selection use channel bytes.

For transform hop H=N/2, the existing inverse has normalization 1/H, half the
usual MDCT inverse. Combining that with the AOSP normalized forward FFT and
input shifts gives synthesis scale H*2^(O-31), where O is the PCM container width.
24-bit source to signed32 therefore gets the expected x256 source-integer
promotion. The rate factor is linear, not squared. The AOSP analytic low-overlap
window is generated into flash constants; no fitted output trim is necessary.
The INT32 positive endpoint is saturated explicitly because (float)INT32_MAX
rounds to 2^31 and must not be cast directly to int32_t.

## Evidence and limitations

With the companion Rice fix, the broader native-source replay covers 448 cases / 53,760 frames: four rates,
two bit depths, seven bitrates, sine -6/-20/-40dBFS, multitone, noise, original
synthesized music and silence. Quantized coefficients, effective SNS and
inverse-quantized coefficients match actual encoder traces. This is lossy audio:
PCM is measured against the source, not claimed to be identical to source PCM.

The native sources also compile in an isolated ESP32-S31/IDF6.1/O3 target app.
The earlier 19,200-frame on-board CPU/SRAM measurements were of the downstream
integration, which has separate memory-lifetime adaptations; they are not a
hardware benchmark of this exact native patch. Neither proves simultaneous
radio/audio performance, certification, or compatibility with every phone.
No codec negotiation or system volume behavior is changed. Removing erroneous
attenuation can make playback louder; start listening tests at low volume.

## Authorship and review

This investigation, implementation, and test automation were primarily performed
by OpenAI Codex at the submitter's request. The submitter is not a codec expert
and has not independently verified all mathematical derivations. Reproducible
measurements are supplied for review, not presented as independent expert
validation. Maintainer review of gain, SNS, transform and bitstream assumptions
is specifically requested.
