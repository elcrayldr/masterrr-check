# CRAY LDR Master Analyzer — DSP implementation status

This status separates live-connected measurements from independent standards validation. A successful build proves compilation and bundle generation only; it does not certify measurement accuracy.

## Live DSP connected

- Sample Peak L/R, per-block values and peak hold (dBFS).
- True Peak L/R using JUCE FIR oversampling at 4x, current-block and hold values (dBTP).
- RMS L/R and stereo.
- Clipping event transitions at 0.999 linear (approximately -0.01 dBFS).
- Stereo correlation, L/R balance, Mid/Side width estimate, stereo-to-mono level difference and rolling vectorscope trace.
- K-weighted Momentary (400 ms), Short-Term (3 s) and Integrated loudness. Momentary/Integrated blocks are 400 ms with 100 ms hop; absolute gate -70 LUFS and relative gate -10 LU.
- LRA from 3-second Short-Term observations sampled at 10 Hz (minimum required by EBU Tech 3342), with -70 LUFS absolute gate, -20 LU relative gate and P95-P10 percentiles. A rolling 0.1 LU histogram updates incrementally to avoid full-history scans in the audio callback.
- Crest Factor from maximum Sample Peak minus stereo RMS over the same fixed 400 ms window.
- PSR from maximum True Peak over the trailing 3-second window minus Short-Term LUFS from the corresponding 3-second interval. This is not PLR (True Peak minus Integrated LUFS).
- Real-time 4096-point Hann FFT, 1024-sample hop and 128 logarithmically spaced bands. L/R and Mid/Side data are exposed to the UI.
- Four measured RMS bands: 20–120 Hz, 120 Hz–2 kHz, 2–7.5 kHz and 7.5–20 kHz, plus per-band Side-energy ratio.
- The UI consumes fresh live snapshots. The synthetic data generator and DEMO badge/state have been removed.
- HOLD freezes the displayed snapshot without stopping or altering the audio pass-through. If enabled before signal arrives, it captures the first valid frame.
- FFT Freeze captures the first valid frame after activation and holds it until released.
- RESET hides stale UI readings immediately, including while transport is stopped; mutable DSP state is reset safely on the next audio callback.
- Alert switches are respected and persisted. Mono-loss alert threshold is a conservative 6 dB; correlation has its own configurable threshold.

## Important limits

- Audio path remains strict pass-through. The analyzer reads the input buffer and does not process program samples.
- Stereo-only bus layout; mono and multichannel inputs are not supported.
- The four RMS bands are not a calibrated tonal-balance curve. No genre/reference curve is currently applied; UI labels these as measured band levels. Reference controls and tonal alerts remain disabled until a real reference curve exists.
- Integrated and LRA history buffers are currently limited to 60 minutes.
- True Peak is an oversampled estimate, not yet validated against official EBU/ITU test vectors.
- Automated calibration tests now cover EBU Tech 3341 stereo 1 kHz / -23 dBFS tone at 48 kHz for Momentary, Short-Term and Integrated (±0.1 LU), plus 44.1 and 96 kHz Integrated recalibration. These do not replace the complete EBU Loudness Test Set v5.0.
- LRA, Crest Factor, PSR, FFT amplitude calibration and band levels remain unvalidated against independent reference material.
- Build success is not proof of bit-identical pass-through, host stability or metrological accuracy.

## Automated standards-oriented tests added

- ITU-R BS.1770 K-weighting shelf and RLB high-pass use the pre-warped bilinear formulation; 48 kHz coefficients reproduce the normative tables.
- EBU Tech 3341 test 1: 1 kHz dual-mono sine, -23 dBFS peak, 20 s; Momentary, Short-Term and Integrated must read -23.0 ±0.1 LUFS.
- Sample-rate recalibration checks at 44.1 and 96 kHz.
- EBU Tech 3342 minimum LRA test signals 1–4: expected 10, 5, 20 and 15 LU, each ±1 LU.

## Required validation before release

1. Feed digital silence, -20 dBFS 1 kHz sine, dual-mono sine, polarity-inverted stereo, hard-panned signals and known inter-sample peak test vectors.
2. Compare Integrated, Momentary and Short-Term LUFS against a trusted EBU R128 / ITU-R BS.1770 reference meter.
3. Compare LRA against EBU Tech 3342 reference material, including gated and low-dynamic-range programme cases.
4. Verify Crest Factor with constant-amplitude sine and transient test signals.
5. Verify PSR using a documented 3-second True Peak / Short-Term LUFS calculation; for a dual-mono 1 kHz sine, BS.1770 summed-channel loudness means PSR is not the 3.01 dB single-channel crest factor.
6. Validate FFT amplitude with bin-centred and off-bin sine waves, pink noise and white noise at multiple sample rates.
7. Compare 4x True Peak against known inter-sample peak vectors; verify no false over-read on silence and steady tones.
8. Verify reset, transport stop/start, sample-rate changes, variable block sizes and long sessions.
9. Confirm bit-identical input/output pass-through in a DAW loopback or offline null test.
10. Test loading, scanning, resizing and playback in FL Studio 26 and Cubase 13.

Do not describe this build as standards-validated or use it as the sole mastering compliance meter until the independent validation is complete.
