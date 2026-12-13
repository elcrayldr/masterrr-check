#include "JuceHeader.h"
#include "Core/RealtimeMeterEngine.h"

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

    if (!passed)
    {
        std::cerr << "DSP smoke tests FAILED" << std::endl;
        return 1;
    }

    std::cout << "All DSP smoke tests passed." << std::endl;
    return 0;
}
