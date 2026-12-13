# CRAY LDR Master Analyzer — DSP implementation status

This document distinguishes implemented live measurements from analysis modules that are still pending. A successful build only proves compilation and bundle generation; it does not certify measurement accuracy.

## Live measurements currently connected

- Sample peak (L/R) and block peak hold.
- RMS (L/R and stereo).
- Clipping event transitions (threshold currently 0.999 linear).
- Stereo correlation, L/R balance, mid/side width estimate and stereo-to-mono level difference.
- K-weighted loudness core: Momentary (400 ms), Short-Term (3 s), and Integrated loudness using 400 ms blocks with 100 ms hop, absolute gate -70 LUFS and relative gate -10 LU.
- True Peak analysis using JUCE FIR oversampling at 4x, with current-block and hold values.

## Important implementation notes

- The plug-in remains a strict pass-through; the analysis path must not alter program audio.
- True Peak is an oversampled estimate. It must still be compared against trusted EBU/ITU reference files before being described as standards-validated.
- The LUFS implementation is BS.1770-oriented, not yet certified. Validate filter response, gating, block alignment and output against reference vectors at 44.1, 48, 88.2 and 96 kHz.
- Stereo band meters, vectorscope trace, FFT spectrum and tonal balance remain unavailable as live measurements until their dedicated analysis buffers are implemented.
- LRA, crest factor and PSR remain unavailable as live measurements.
- Mono input is not currently supported by the real-time meter engine; the processor currently declares a stereo-only bus layout.

## Required validation before release

1. Feed digital silence, -20 dBFS 1 kHz sine, dual-mono sine, polarity-inverted stereo, hard-panned signals and inter-sample peak test vectors.
2. Compare Integrated, Momentary and Short-Term LUFS against a trusted EBU R128 / ITU-R BS.1770 reference meter.
3. Compare 4x True Peak against known inter-sample peak vectors; verify no false over-read on silence and steady tones.
4. Verify reset, transport stop/start, sample-rate changes, variable block sizes and long sessions.
5. Confirm bit-identical input/output pass-through in a DAW loopback or offline null test.

Do not remove the DEMO status from the overall interface until every remaining panel is driven by real analysis data and has passed validation.
