#include "JuceHeader.h"
#include "Core/RealtimeMeterEngine.h"
#include "Core/LoudnessMeter.h"

#include <cmath>
#include <iostream>

namespace
{
    bool near(float actual, float expected, float tolerance) noexcept
    {
        return std::abs(actual - expected) <= tolerance;
    }

    bool check(bool condition, const char* message)
    {
        if (!condition)
            std::cerr << "FAIL: " << message << std::endl;
        else
            std::cout << "PASS: " << message << std::endl;
        return condition;
    }

    void fillSine(juce::AudioBuffer<float>& buffer, double sampleRate,
                  float amplitude, double frequency, bool invertRight = false)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float value = amplitude * static_cast<float>(std::sin(
                juce::MathConstants<double>::twoPi * frequency
                * static_cast<double>(i) / sampleRate));
            buffer.setSample(0, i, value);
            buffer.setSample(1, i, invertRight ? -value : value);
        }
    }

    CrayLdr::LoudnessSnapshot measureEbuTone(double sampleRate, float peakDbfs)
    {
        CrayLdr::LoudnessMeter meter;
        meter.prepare(sampleRate);
        const int blockSamples = static_cast<int>(std::llround(sampleRate * 0.1));
        const int blockCount = 200; // 20 seconds, 10 Hz updates
        juce::AudioBuffer<float> block(2, blockSamples);
        const double amplitude = std::pow(10.0, static_cast<double>(peakDbfs) / 20.0);
        std::uint64_t sampleOffset = 0;

        for (int b = 0; b < blockCount; ++b)
        {
            for (int i = 0; i < blockSamples; ++i)
            {
                const double phase = juce::MathConstants<double>::twoPi * 1000.0
                    * static_cast<double>(sampleOffset + static_cast<std::uint64_t>(i)) / sampleRate;
                const float value = static_cast<float>(amplitude * std::sin(phase));
                block.setSample(0, i, value);
                block.setSample(1, i, value);
            }
            meter.processBlock(block);
            sampleOffset += static_cast<std::uint64_t>(blockSamples);
        }
        return meter.readSnapshot();
    }

    CrayLdr::LoudnessSnapshot measureEbuLra(const std::vector<float>& levelsDbfs)
    {
        CrayLdr::LoudnessMeter meter;
        constexpr double sampleRate = 48000.0;
        meter.prepare(sampleRate);
        constexpr int blockSamples = 4800; // 100 ms
        constexpr int blocksPerLevel = 200; // 20 seconds per level
        juce::AudioBuffer<float> block(2, blockSamples);
        std::uint64_t sampleOffset = 0;

        for (const float level : levelsDbfs)
        {
            const double amplitude = std::pow(10.0, static_cast<double>(level) / 20.0);
            for (int b = 0; b < blocksPerLevel; ++b)
            {
                for (int i = 0; i < blockSamples; ++i)
                {
                    const double phase = juce::MathConstants<double>::twoPi * 1000.0
                        * static_cast<double>(sampleOffset + static_cast<std::uint64_t>(i)) / sampleRate;
                    const float value = static_cast<float>(amplitude * std::sin(phase));
                    block.setSample(0, i, value);
                    block.setSample(1, i, value);
                }
                meter.processBlock(block);
                sampleOffset += static_cast<std::uint64_t>(blockSamples);
            }
        }
        return meter.readSnapshot();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    bool passed = true;
    CrayLdr::RealtimeMeterEngine engine;
    engine.prepare(48000.0, 512);

    // Digital silence must produce valid processing state but no false loudness or spectrum.
    juce::AudioBuffer<float> silence(2, 48000);
    silence.clear();
    engine.processBlock(silence);
    auto snapshot = engine.readSnapshot();
    passed &= check(snapshot.hasData, "silence block is processed");
    passed &= check(!snapshot.loudness.hasIntegrated, "silence does not create Integrated LUFS");
    passed &= check(snapshot.samplePeakLDb <= -99.0f, "silence sample peak remains at the floor");

    // A coherent 1 kHz, -20 dBFS peak sine has -23.01 dBFS RMS.
    engine.reset();
    juce::AudioBuffer<float> tone(2, 48000);
    fillSine(tone, 48000.0, 0.1f, 1000.0);
    engine.processBlock(tone);
    snapshot = engine.readSnapshot();
    passed &= check(near(snapshot.samplePeakLDb, -20.0f, 0.15f), "1 kHz -20 dBFS sample peak");
    passed &= check(near(snapshot.rmsStereoDb, -23.0103f, 0.20f), "1 kHz sine RMS calibration");
    passed &= check(snapshot.hasCrestFactorData, "400 ms Crest Factor window becomes available");
    passed &= check(near(snapshot.crestFactorDb, 3.0103f, 0.20f), "1 kHz sine Crest Factor is approximately 3.01 dB");
    passed &= check(near(snapshot.correlation, 1.0f, 0.001f), "dual-mono correlation is +1");
    passed &= check(snapshot.loudness.hasIntegrated, "Integrated LUFS becomes available after active programme");
    passed &= check(snapshot.hasSpectrumData, "FFT spectrum becomes available after 4096 samples");
    passed &= check(snapshot.hasBandData, "four-band RMS and stereo analysis become available");
    passed &= check(snapshot.vectorPointsCount > 1, "rolling vectorscope points are captured");
    passed &= check(snapshot.tonalBandDbfs[1] > -24.0f, "1 kHz energy is measured in the 120 Hz to 2 kHz band");
    passed &= check(snapshot.bandStereo[1] < 0.01f, "dual-mono band width is approximately zero");
    float maxSpectrumDb = -100.0f;
    for (const float binDb : snapshot.spectrumLrDb)
        maxSpectrumDb = juce::jmax(maxSpectrumDb, binDb);
    passed &= check(maxSpectrumDb > -24.0f, "FFT produces calibrated non-floor spectral energy");

    // Anti-phase material must report negative correlation and severe mono loss.
    engine.reset();
    juce::AudioBuffer<float> antiPhase(2, 48000);
    fillSine(antiPhase, 48000.0, 0.1f, 1000.0, true);
    engine.processBlock(antiPhase);
    snapshot = engine.readSnapshot();
    passed &= check(near(snapshot.correlation, -1.0f, 0.001f), "polarity-inverted stereo correlation is -1");
    passed &= check(snapshot.monoLossDb > 20.0f, "polarity-inverted stereo reports severe mono loss");
    passed &= check(snapshot.bandStereo[1] > 0.99f, "anti-phase band is reported as fully Side energy");

    // Unequal channel levels must be reflected in the stereo balance readout.
    engine.reset();
    juce::AudioBuffer<float> imbalanced(2, 48000);
    constexpr double rightGainMinus3dB = 0.7079458;
    for (int i = 0; i < imbalanced.getNumSamples(); ++i)
    {
        const double phase = juce::MathConstants<double>::twoPi * 1000.0
            * static_cast<double>(i) / 48000.0;
        imbalanced.setSample(0, i, 0.1f * static_cast<float>(std::sin(phase)));
        imbalanced.setSample(1, i, static_cast<float>(0.1 * rightGainMinus3dB * std::sin(phase)));
    }
    engine.processBlock(imbalanced);
    snapshot = engine.readSnapshot();
    passed &= check(near(snapshot.balanceDb, -3.0f, 0.10f),
                    "stereo balance reports right channel 3 dB below left");
    passed &= check(near(snapshot.correlation, 1.0f, 0.001f),
                    "level-imbalanced but phase-coherent stereo remains fully correlated");

    // Orthogonal integer-cycle tones approximate an uncorrelated stereo programme.
    engine.reset();
    juce::AudioBuffer<float> uncorrelated(2, 48000);
    for (int i = 0; i < uncorrelated.getNumSamples(); ++i)
    {
        const double t = static_cast<double>(i) / 48000.0;
        uncorrelated.setSample(0, i, 0.1f * static_cast<float>(
            std::sin(juce::MathConstants<double>::twoPi * 997.0 * t)));
        uncorrelated.setSample(1, i, 0.1f * static_cast<float>(
            std::sin(juce::MathConstants<double>::twoPi * 1301.0 * t)));
    }
    engine.processBlock(uncorrelated);
    snapshot = engine.readSnapshot();
    passed &= check(std::abs(snapshot.correlation) < 0.01f,
                    "orthogonal stereo tones produce near-zero correlation");
    passed &= check(near(snapshot.widthPercent, 100.0f, 1.0f),
                    "equal-energy uncorrelated stereo produces approximately 100 percent width");

    // A programme with two stable loudness regions must produce non-zero LRA.
    engine.reset();
    juce::AudioBuffer<float> dynamic(2, 48000 * 8);
    for (int i = 0; i < dynamic.getNumSamples(); ++i)
    {
        const double seconds = static_cast<double>(i) / 48000.0;
        const float amplitude = seconds < 4.0 ? 0.1f : 0.0316228f;
        const float value = amplitude * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 1000.0 * seconds));
        dynamic.setSample(0, i, value);
        dynamic.setSample(1, i, value);
    }
    engine.processBlock(dynamic);
    snapshot = engine.readSnapshot();
    passed &= check(snapshot.loudness.hasLra, "LRA becomes available after sufficient programme duration");
    passed &= check(snapshot.loudness.loudnessRangeLu > 1.0f, "LRA responds to programme dynamics");
    passed &= check(snapshot.hasTruePeakShortTermData, "three-second True Peak history becomes available");
    passed &= check(snapshot.truePeakShortTermMaxDb > -31.0f && snapshot.truePeakShortTermMaxDb < -29.0f,
                    "three-second True Peak window excludes the earlier loud programme section");
    passed &= check(snapshot.loudness.shortTermLufs > -31.0f && snapshot.loudness.shortTermLufs < -29.5f,
                    "three-second Short-Term loudness reflects the lower programme section");
    const float psr = snapshot.truePeakShortTermMaxDb - snapshot.loudness.shortTermLufs;
    // BS.1770 sums both channels. The PSR is not the 3.01 dB single-channel crest factor.
    passed &= check(psr > -0.5f && psr < 1.5f,
                    "dual-mono PSR matches summed-channel loudness in the aligned three-second window");

    // Inter-sample peak test: a 20 kHz tone sampled 15 degrees off its positive peak.
    engine.reset();
    juce::AudioBuffer<float> interSample(2, 48000);
    constexpr float amplitude = 0.8912509f; // -1.0 dBFS peak
    for (int i = 0; i < interSample.getNumSamples(); ++i)
    {
        const float value = amplitude * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 20000.0 * static_cast<double>(i) / 48000.0
            + juce::MathConstants<double>::pi / 12.0));
        interSample.setSample(0, i, value);
        interSample.setSample(1, i, value);
    }
    engine.processBlock(interSample);
    snapshot = engine.readSnapshot();
    passed &= check(snapshot.truePeakLDb > snapshot.samplePeakLDb + 0.15f,
                    "4x True Peak detects an inter-sample peak above Sample Peak");

    // Reset must clear the UI-facing snapshot even when no further audio callback arrives.
    engine.reset();
    snapshot = engine.readSnapshot();
    passed &= check(!snapshot.hasData && !snapshot.hasSpectrumData
                    && !snapshot.loudness.hasIntegrated && snapshot.samplePeakLDb <= -99.0f,
                    "reset hides stale readings immediately while transport is stopped");

    // EBU Tech 3341 test case 1: dual-mono 1 kHz, -23 dBFS peak, 20 seconds.
    // The expected Momentary, Short-Term and Integrated reading is -23.0 ±0.1 LUFS.
    const auto ebuTone48 = measureEbuTone(48000.0, -23.0f);
    passed &= check(ebuTone48.hasMomentary && near(ebuTone48.momentaryLufs, -23.0f, 0.10f),
                    "EBU Tech 3341: 48 kHz Momentary calibration within 0.1 LU");
    passed &= check(ebuTone48.hasShortTerm && near(ebuTone48.shortTermLufs, -23.0f, 0.10f),
                    "EBU Tech 3341: 48 kHz Short-Term calibration within 0.1 LU");
    passed &= check(ebuTone48.hasIntegrated && near(ebuTone48.integratedLufs, -23.0f, 0.10f),
                    "EBU Tech 3341: 48 kHz Integrated calibration within 0.1 LU");

    const auto ebuTone441 = measureEbuTone(44100.0, -23.0f);
    passed &= check(ebuTone441.hasIntegrated && near(ebuTone441.integratedLufs, -23.0f, 0.10f),
                    "BS.1770 K-weighting recalibration at 44.1 kHz");
    const auto ebuTone96 = measureEbuTone(96000.0, -23.0f);
    passed &= check(ebuTone96.hasIntegrated && near(ebuTone96.integratedLufs, -23.0f, 0.10f),
                    "BS.1770 K-weighting recalibration at 96 kHz");

    // EBU Tech 3342 minimum-requirements LRA test signals 1-4.
    const auto lra10 = measureEbuLra({ -20.0f, -30.0f });
    passed &= check(lra10.hasLra && near(lra10.loudnessRangeLu, 10.0f, 1.0f),
                    "EBU Tech 3342 test 1: LRA 10 ±1 LU");
    const auto lra5 = measureEbuLra({ -20.0f, -15.0f });
    passed &= check(lra5.hasLra && near(lra5.loudnessRangeLu, 5.0f, 1.0f),
                    "EBU Tech 3342 test 2: LRA 5 ±1 LU");
    const auto lra20 = measureEbuLra({ -40.0f, -20.0f });
    passed &= check(lra20.hasLra && near(lra20.loudnessRangeLu, 20.0f, 1.0f),
                    "EBU Tech 3342 test 3: LRA 20 ±1 LU");
    const auto lra15 = measureEbuLra({ -50.0f, -35.0f, -20.0f, -35.0f, -50.0f });
    passed &= check(lra15.hasLra && near(lra15.loudnessRangeLu, 15.0f, 1.0f),
                    "EBU Tech 3342 test 4: LRA 15 ±1 LU");
    const auto lraRelativeGate = measureEbuLra({ -20.0f, -50.0f });
    passed &= check(lraRelativeGate.hasLra && lraRelativeGate.loudnessRangeLu < 2.0f,
                    "LRA relative gate excludes a sustained section 30 LU below programme mean");

    if (!passed)
    {
        std::cerr << "DSP smoke tests FAILED" << std::endl;
        return 1;
    }

    std::cout << "All DSP smoke tests passed." << std::endl;
    return 0;
}
