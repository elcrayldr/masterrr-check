#include "LoudnessMeter.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace CrayLdr
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;
        constexpr double kAbsoluteGateLufs = -70.0;
        constexpr double kRelativeGateDb = -10.0;
        constexpr std::size_t kIntegratedHistoryBlocks = 36000; // 60 minutes at 100 ms hops
        constexpr double kShelfHz = 1681.974450955533;
        constexpr double kShelfGainDb = 3.99984385397;
        constexpr double kShelfQ = 0.7071752369554196;
        constexpr double kHighPassHz = 38.13547087602444;
        constexpr double kHighPassQ = 0.5003270373238773;
    }

    double LoudnessMeter::Biquad::process(double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    LoudnessMeter::Biquad LoudnessMeter::makeHighShelf(double fs, double frequency,
                                                        double gainDb, double q) noexcept
    {
        Biquad c;
        const double a = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * frequency / fs;
        const double cs = std::cos(w0), sn = std::sin(w0);
        const double alpha = sn / (2.0 * q);
        const double twoRootAAlpha = 2.0 * std::sqrt(a) * alpha;
        const double a0 = (a + 1.0) - (a - 1.0) * cs + twoRootAAlpha;
        c.b0 = a * ((a + 1.0) + (a - 1.0) * cs + twoRootAAlpha) / a0;
        c.b1 = -2.0 * a * ((a - 1.0) + (a + 1.0) * cs) / a0;
        c.b2 = a * ((a + 1.0) + (a - 1.0) * cs - twoRootAAlpha) / a0;
        c.a1 = 2.0 * ((a - 1.0) - (a + 1.0) * cs) / a0;
        c.a2 = ((a + 1.0) - (a - 1.0) * cs - twoRootAAlpha) / a0;
        return c;
    }

    LoudnessMeter::Biquad LoudnessMeter::makeHighPass(double fs, double frequency, double q) noexcept
    {
        Biquad c;
        const double w0 = 2.0 * kPi * frequency / fs;
        const double cs = std::cos(w0), sn = std::sin(w0);
        const double alpha = sn / (2.0 * q);
        const double a0 = 1.0 + alpha;
        c.b0 = (1.0 + cs) * 0.5 / a0;
        c.b1 = -(1.0 + cs) / a0;
        c.b2 = (1.0 + cs) * 0.5 / a0;
        c.a1 = -2.0 * cs / a0;
        c.a2 = (1.0 - alpha) / a0;
        return c;
    }

    float LoudnessMeter::energyToLufs(double energy) noexcept
    {
        return energy > 0.0 ? static_cast<float>(-0.691 + 10.0 * std::log10(energy)) : -100.0f;
    }

    void LoudnessMeter::prepare(double newSampleRate)
    {
        sampleRateHz = newSampleRate > 1000.0 ? newSampleRate : 48000.0;
        shelfL = makeHighShelf(sampleRateHz, kShelfHz, kShelfGainDb, kShelfQ);
        shelfR = shelfL;
        highPassL = makeHighPass(sampleRateHz, kHighPassHz, kHighPassQ);
        highPassR = highPassL;
        momentaryWindow = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(sampleRateHz * 0.400)));
        shortTermWindow = std::max<std::size_t>(momentaryWindow, static_cast<std::size_t>(std::llround(sampleRateHz * 3.0)));
        hopSamples = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(sampleRateHz * 0.100)));
        momentaryRing.assign(momentaryWindow, 0.0);
        shortTermRing.assign(shortTermWindow, 0.0);
        integratedBlocks.assign(kIntegratedHistoryBlocks, 0.0);
        lraHistory.assign(3600, -100.0f); // 60 minutes of 1-second Short-Term observations
        resetState();
    }

    void LoudnessMeter::reset() noexcept
    {
        resetRequested.store(true, std::memory_order_release);
    }

    void LoudnessMeter::resetState() noexcept
    {
        shelfL.clear(); shelfR.clear(); highPassL.clear(); highPassR.clear();
        // Ring contents are invalidated by resetting the counters; avoid clearing
        // megabytes of history on the audio thread when the user presses RESET.
        momentaryIndex = shortTermIndex = integratedWrite = integratedCount = 0;
        lraWrite = lraCount = lraHopCounter = 0;
        samplesSinceHop = 0;
        totalSamples = 0;
        momentaryEnergySum = shortTermEnergySum = 0.0;
        hopsSinceIntegratedUpdate = 0;
        loudnessRangeLu.store(0.0f, std::memory_order_relaxed);
        hasLra.store(false, std::memory_order_release);
        momentaryLufs.store(-100.0f, std::memory_order_relaxed);
        shortTermLufs.store(-100.0f, std::memory_order_relaxed);
        integratedLufs.store(-100.0f, std::memory_order_relaxed);
        hasMomentary.store(false, std::memory_order_relaxed);
        hasShortTerm.store(false, std::memory_order_relaxed);
        hasIntegrated.store(false, std::memory_order_release);
    }

    void LoudnessMeter::processBlock(const juce::AudioBuffer<float>& buffer) noexcept
    {
        if (resetRequested.exchange(false, std::memory_order_acq_rel))
            resetState();
        if (buffer.getNumChannels() < 2 || buffer.getNumSamples() <= 0 || momentaryRing.empty())
            return;

        const auto* left = buffer.getReadPointer(0);
        const auto* right = buffer.getReadPointer(1);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const double l = highPassL.process(shelfL.process(static_cast<double>(left[i])));
            const double r = highPassR.process(shelfR.process(static_cast<double>(right[i])));
            const double energy = l * l + r * r;

            const double oldMomentary = totalSamples >= momentaryWindow
                ? momentaryRing[momentaryIndex] : 0.0;
            momentaryEnergySum += energy - oldMomentary;
            momentaryRing[momentaryIndex] = energy;
            if (++momentaryIndex == momentaryWindow) momentaryIndex = 0;

            const double oldShortTerm = totalSamples >= shortTermWindow
                ? shortTermRing[shortTermIndex] : 0.0;
            shortTermEnergySum += energy - oldShortTerm;
            shortTermRing[shortTermIndex] = energy;
            if (++shortTermIndex == shortTermWindow) shortTermIndex = 0;

            ++totalSamples;
            if (++samplesSinceHop >= hopSamples)
            {
                samplesSinceHop = 0;
                if (totalSamples >= momentaryWindow)
                {
                    const double e400 = momentaryEnergySum / static_cast<double>(momentaryWindow);
                    momentaryLufs.store(energyToLufs(e400), std::memory_order_relaxed);
                    hasMomentary.store(true, std::memory_order_release);
                    integratedBlocks[integratedWrite] = e400;
                    integratedWrite = (integratedWrite + 1) % integratedBlocks.size();
                    integratedCount = std::min(integratedCount + 1, integratedBlocks.size());
                    if (hasIntegrated.load(std::memory_order_relaxed))
                    {
                        if (++hopsSinceIntegratedUpdate >= 10)
                        {
                            hopsSinceIntegratedUpdate = 0;
                            updateIntegrated();
                        }
                    }
                    else if (energyToLufs(e400) >= kAbsoluteGateLufs)
                    {
                        // Start integrated gating as soon as the first valid block arrives;
                        // avoid repeatedly scanning an all-silent history.
                        hopsSinceIntegratedUpdate = 0;
                        updateIntegrated();
                    }
                }
                if (totalSamples >= shortTermWindow)
                {
                    const double e3s = shortTermEnergySum / static_cast<double>(shortTermWindow);
                    const float shortTermValue = energyToLufs(e3s);
                    shortTermLufs.store(shortTermValue, std::memory_order_relaxed);
                    hasShortTerm.store(true, std::memory_order_release);
                    if (++lraHopCounter >= 10)
                    {
                        lraHopCounter = 0;
                        updateLra(shortTermValue);
                    }
                }
            }
        }
    }

    void LoudnessMeter::updateIntegrated() noexcept
    {
        const double absoluteGate = std::pow(10.0, (kAbsoluteGateLufs + 0.691) / 10.0);
        double absoluteSum = 0.0;
        std::size_t absoluteCount = 0;
        for (std::size_t i = 0; i < integratedCount; ++i)
        {
            const double e = integratedBlocks[i];
            if (e >= absoluteGate) { absoluteSum += e; ++absoluteCount; }
        }
        if (absoluteCount == 0)
        {
            integratedLufs.store(-100.0f, std::memory_order_relaxed);
            hasIntegrated.store(false, std::memory_order_release);
            return;
        }

        const double relativeGate = (absoluteSum / static_cast<double>(absoluteCount))
                                  * std::pow(10.0, kRelativeGateDb / 10.0);
        const double gate = std::max(absoluteGate, relativeGate);
        double gatedSum = 0.0;
        std::size_t gatedCount = 0;
        for (std::size_t i = 0; i < integratedCount; ++i)
        {
            const double e = integratedBlocks[i];
            if (e >= gate) { gatedSum += e; ++gatedCount; }
        }
        if (gatedCount > 0)
        {
            integratedLufs.store(energyToLufs(gatedSum / static_cast<double>(gatedCount)),
                                 std::memory_order_relaxed);
            hasIntegrated.store(true, std::memory_order_release);
        }
    }

    void LoudnessMeter::updateLra(float shortTermLufsValue) noexcept
    {
        if (lraHistory.empty() || !std::isfinite(shortTermLufsValue))
            return;

        lraHistory[lraWrite] = shortTermLufsValue;
        lraWrite = (lraWrite + 1) % lraHistory.size();
        lraCount = std::min(lraCount + 1, lraHistory.size());

        // EBU Tech 3342: 3-second Short-Term observations at 1-second intervals,
        // absolute gate -70 LUFS, relative gate -20 LU, then P95 - P10.
        double absoluteEnergySum = 0.0;
        std::size_t absoluteCount = 0;
        for (std::size_t i = 0; i < lraCount; ++i)
        {
            const double value = static_cast<double>(lraHistory[i]);
            if (value >= -70.0)
            {
                absoluteEnergySum += std::pow(10.0, (value + 0.691) / 10.0);
                ++absoluteCount;
            }
        }

        if (absoluteCount < 2)
        {
            hasLra.store(false, std::memory_order_release);
            return;
        }

        const double meanEnergy = absoluteEnergySum / static_cast<double>(absoluteCount);
        const double relativeGateLufs = energyToLufs(meanEnergy) - 20.0;
        const double gate = std::max(-70.0, relativeGateLufs);

        // 0.1 LU histogram avoids sorting or allocating in the audio callback.
        constexpr int binCount = 1001;
        std::array<unsigned int, binCount> histogram {};
        std::size_t gatedCount = 0;
        for (std::size_t i = 0; i < lraCount; ++i)
        {
            const double value = static_cast<double>(lraHistory[i]);
            if (value < gate || value > 30.0)
                continue;
            const int bin = juce::jlimit(0, binCount - 1,
                static_cast<int>(std::lround((value + 70.0) * 10.0)));
            ++histogram[static_cast<std::size_t>(bin)];
            ++gatedCount;
        }

        if (gatedCount < 2)
        {
            hasLra.store(false, std::memory_order_release);
            return;
        }

        auto percentile = [&histogram, gatedCount](double fraction) noexcept
        {
            const std::size_t target = static_cast<std::size_t>(
                std::ceil(fraction * static_cast<double>(gatedCount)));
            std::size_t cumulative = 0;
            for (std::size_t i = 0; i < histogram.size(); ++i)
            {
                cumulative += histogram[i];
                if (cumulative >= target)
                    return -70.0 + static_cast<double>(i) * 0.1;
            }
            return 30.0;
        };

        const double p10 = percentile(0.10);
        const double p95 = percentile(0.95);
        loudnessRangeLu.store(static_cast<float>(std::max(0.0, p95 - p10)),
                              std::memory_order_relaxed);
        hasLra.store(true, std::memory_order_release);
    }

    LoudnessSnapshot LoudnessMeter::readSnapshot() const noexcept
    {
        LoudnessSnapshot s;
        s.momentaryLufs = momentaryLufs.load(std::memory_order_relaxed);
        s.shortTermLufs = shortTermLufs.load(std::memory_order_relaxed);
        s.integratedLufs = integratedLufs.load(std::memory_order_relaxed);
        s.loudnessRangeLu = loudnessRangeLu.load(std::memory_order_relaxed);
        s.hasLra = hasLra.load(std::memory_order_acquire);
        s.hasMomentary = hasMomentary.load(std::memory_order_acquire);
        s.hasShortTerm = hasShortTerm.load(std::memory_order_acquire);
        s.hasIntegrated = hasIntegrated.load(std::memory_order_acquire);
        return s;
    }
}
