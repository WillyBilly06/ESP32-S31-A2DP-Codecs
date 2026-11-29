# LHDC V5 decoder fixes and external-encoder regression tests

These changes repair the existing decoder in place. Gain functions stay in
`lhdc_dec.c`; SNS uses the original decoder's tables with a direct averaging
filter; window constants stay in `lhdc_tables.c`. No encoder library is linked
into the decoder or its ordinary tests.

AOSP Android 17 was consulted to understand the numerical definitions and is
run separately to generate synthetic encoded input. This is not a claim of
clean-room provenance. The reference is pinned to
[c77db469de80f86660bc053bec4dee0c5d4b947c](https://android.googlesource.com/platform/packages/modules/Bluetooth/+/c77db469de80f86660bc053bec4dee0c5d4b947c/system/audio/codecs/lhdcv5/).
The external reference source keeps its own notices; its implementation and
Cargo.lock are not shipped by this test suite.

## Ordinary tests (no Rust, source download or network)

From this directory, with Python 3.9+ and GCC/Clang on a little-endian host:

```sh
python run_tests.py --cc gcc
python check_windows.py
python run_rice.py --cc gcc
```

- Nine externally encoded, 40-frame sine streams: 44.1/48/96/192 kHz,
  16/24-bit sources at 400 kbps/-20 dBFS, plus 48 kHz/24-bit/1 Mbps/-6 dBFS.
  Fit sine/cosine on each output channel, skipping the first ten frames;
  gain error must be below 0.03 dB and coherence above 0.9999. The limits have
  not been relaxed from the earlier decoder regression.
- SNS tests cover invalid widths and the unity flat-envelope escape.
- The 40-byte Rice regression needs 29 pass2 symbols for 14 coefficients.
  The old 2n cap corrupts a valid coefficient. It also runs independently.
- Window tests check the equation below, symmetry, and the power-complementary
  overlap condition. Constants are generated locally, not copied from an
  encoder window table.

The runner verifies fixture SHA-256, disables LHDC_* environment overrides and
uses always-enabled checks that print failures and exit normally (no C abort/error dialog). The public raw decoder API is exercised directly.
No LevelTable/SNS module imports, internal encoder dumps, or internal binary
math oracles are used by these tests.

## Mathematical definitions used by the fixes

### Global gain

Let L be **one channel's payload bytes**, g the nine-bit gain index, and M the
endpoint exponent. For the 5/10 ms modes, M is a linear function of L:

`M = A - ((A - B) / 575) * (L - 50)`.

| Source resolution | Sample rate | A (L=50) | B (L=625) |
| --- | --- | --- | --- |
| 24 | 8/16/24/32/44.1/48 kHz | 26.2 | 16.4 |
| 24 | 96 kHz | 25.7 | 20.75 |
| 24 | 192 kHz | 25.7 | 24.42 |
| 16 | 8/16/24/32/44.1 kHz | 26.15 | 16.42 |
| 16 | 48 kHz | 26.18 | 16.32 |

For other listed combinations M defaults to 30. The split S is trunc(M/4) for
24-bit or trunc(M/2.5) for 16-bit. Outside these duration modes, S defaults to 1.
The exponent is g through S; otherwise:

`e = min(30, S + (min(g,504)-S)*(M-S)/(503-S) + max(g-504,0))`.

The **knot is 504**, not 503; 503 appears in the denominator. No split cap,
fixed slope or empirical output trim is applied.

The nonlinear region specifies a binary32 lattice, not an ideal real-valued
power of two. With `f = e - floor(e)`, compute the nonnegative integer

`W = trunc(2^23 * ((e + 121.274055) + 27.728024/(4.8425255-f) - 1.4901291*f))`.

Interpret W arithmetically as a binary32 exponent/significand:

`P = 2^(floor(W/2^23)-127) * (1 + (W mod 2^23)/2^23)`.

The inverse step is `f32(1 / f32(1/P))`; the linear region uses exact `2^g`.
The C implementation constructs the significand and exponent with `ldexpf`,
not an imported encoder routine or float/integer type punning. Preserve each
binary32 rounding and disable multiply-add contraction.

A tested alternative using the original decoder's ideal `exp2f(e)` was
**rejected**, despite nearly correct amplitude: one 44.1 kHz/24-bit/900 kbps
sine changed from about -119 dB to -95 dB THD+N. These numerical details are
therefore part of quantizer reconstruction, not an arbitrary gain adjustment.

### SNS

Keep the original step/mantissa tables and adaptive reconstruction. Before
inversion, quantize the band multiplier to signed Q26 (truncate/saturate).
For reconstructed scalefactors x with x[0]=0 and n bands, remove the mean using
`floor(-sum(x) * floor(2^31/n) / 2^31)`. Apply the four-tap average
`floor((sum+2)/4)` to the interior, keeping the left endpoint, using a Q31
three-tap right edge, and copying the penultimate input at the final endpoint.
Clamp to [-2560,1024] **before** negation. The implementation evaluates each
output from a local sum rather than an encoder's rolling-sum procedure.

### Synthesis and PCM

For N=480/960/1920, transition width T=N/5 and zero pad Z=N/4-T/2. The rising
edge is `sin(pi/2 * sin(pi/2 * (i+1/2)/T)^2)`, followed by a unit plateau and
mirrored falling edge. This equation was already present in the original
decoder's dynamic window generator; the incorrect fitted static tables have
been regenerated from it. Constants remain in the existing table file.

The inverse transform's 1/H convention, with H=N/2, and the signed-31-bit
transform domain give PCM scale `H * 2^(output_container_bits-31)`.
24-bit source PCM is promoted to a full-scale signed-32-bit container. Positive
full scale saturates before conversion. Squared rate normalization and
empirical dB corrections are removed.

## Reproduce external-encoder inputs

Supply an independently obtained, unmodified reference checkout and a separate
Cargo.lock with the hash recorded in fixtures/PROVENANCE.json. The source file
hashes are recorded in fixtures/AOSP_SOURCE.json (no source contents).

```sh
python regenerate.py --source /path/to/reference --lockfile /path/to/Cargo.lock --output /new/reference-output
# Optional: also generate 448 cases, 120 frames each.
python regenerate.py --source /path/to/reference --lockfile /path/to/Cargo.lock --output /new/matrix-reference --full-matrix
```

The original `encode_fixture.rs` harness synthesizes PCM and calls only the
public encode API. It does not extract levels, scalefactors or coefficients.
Reference files are hash-verified before copying to an isolated build; Cargo
runs offline unless `--fetch` is explicitly requested. Original sources are
not modified. Nine streams and the extracted Rice counterexample must match
checked-in hashes exactly.

Optional broad PCM matrix (requires NumPy):

```sh
python matrix.py --streams /new/matrix-reference/matrix --output /new/measurements --cc gcc
# Optionally compare with a separately supplied decoder revision as well:
python matrix.py --streams /new/matrix-reference/matrix --output /new/comparison --cc gcc --baseline-codec /path/to/other/decoder
```

This covers sine at -6/-20/-40 dBFS, multitone, noise, original synthesized music
and silence at four rates, two source depths and seven bitrates. Record peak,
RMS, sine gain, THD+N, frame-rate sidebands and multitone response per channel.
Test-only decoder counters record clipping, concealment and artificial zero
fill without modifying its signal mathematics. These are distinct from actual
zero-valued PCM samples, including intentional silence. If a decoder baseline
is supplied, record waveform hashes and gain differences; this is a decoder
revision comparison, not an internal encoder oracle.

This does not test a Bluetooth transport, physical output, or all encoder
versions. It does not expand the upstream application's negotiated formats.
Most investigation, implementation and test work was done by OpenAI Codex;
the submitter is not a codec expert. Maintainer review is requested.
