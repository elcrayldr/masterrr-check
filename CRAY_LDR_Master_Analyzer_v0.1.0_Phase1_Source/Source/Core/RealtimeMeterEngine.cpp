#include "RealtimeMeterEngine.h"

#include <algorithm>
#include <cmath>

namespace CrayLdr
{
    namespace
    {
        constexpr double kEpsilon = 1.0e-20;
        constexpr float kClipThreshold = 0.999f;
    }

    void RealtimeMeterEngine::prepare(double newSampleRate)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
        loudnessMeter.prepare(sampleRate);
        resetState();
    }

    void RealtimeMeterEngine::reset() noexcept
    {
        resetRequested.store(true, std::memory_order_release);
        loudnessMeter.reset();
    }

    void RealtimeMeterEngine::resetState() noexcept
    {
        peakL.store(0.0f, std::memory_order_relaxed);
        peakR.store(0.0f, std::memory_order_relaxed);
        peakHoldL.store(0.0f, std::memory_order_relaxed);
        peakHoldR.store(0.0f, std::memory_order_relaxed);
        rmsL.store(0.0f, std::memory_order_relaxed);
        rmsR.store(0.0f, std::memory_order_relaxed);
        rmsStereo.store(0.0f, std::memory_order_relaxed);
        correlation.store(0.0f, std::memory_order_relaxed);
        balanceDb.store(0.0f, std::memory_order_relaxed);
        widthPercent.store(0.0f, std::memory_order_relaxed);
        monoLossDb.store(0.0f, std::memory_order_relaxed);
        clipEvents.store(0, std::memory_order_relaxed);
        samplesProcessed.store(0, std::memory_order_relaxed);
        hasData.store(false, std::memory_order_release);
        wasClippingL = wasClippingR = false;
    }

    float RealtimeMeterEngine::toDb(float linear) noexcept
    {
        return linear > 0.0f ? 20.0f * std::log10(linear) : -100.0f;
    }

    void RealtimeMeterEngine::storePeak(std::atomic<float>& destination, float value) noexcept
    {
        auto previous = destination.load(std::memory_order_relaxed);
        while (value > previous &&
               !destination.compare_exchange_weak(previous, value,
                   std::memory_order_relaxed, std::memory_order_relaxed)) {}
    }

    void RealtimeMeterEngine::processBlock(const juce::AudioBuffer<float>& buffer) noexcept
    {
        if (resetRequested.exchange(false, std::memory_order_acq_rel))
            resetState();
        loudnessMeter.processBlock(buffer);

        const int channels = buffer.getNumChannels();
        const int count = buffer.getNumSamples();
        if (channels < 2 || count <= 0)
            return;

        const auto* left = buffer.getReadPointer(0);
        const auto* right = buffer.getReadPointer(1);

        double sumL = 0.0, sumR = 0.0, sumMono = 0.0;
        double cross = 0.0;
        double sumSide = 0.0, sumMid = 0.0;
        float blockPeakL = 0.0f, blockPeakR = 0.0f;
        std::uint64_t newClipEvents = 0;

        for (int i = 0; i < count; ++i)
        {
            const float l = left[i];
            const float r = right[i];
            const float al = std::abs(l);
            const float ar = std::abs(r);
            blockPeakL = std::max(blockPeakL, al);
            blockPeakR = std::max(blockPeakR, ar);

            const double ld = static_cast<double>(l);
            const double rd = static_cast<double>(r);
            const double mid = 0.5 * (ld + rd);
            const double side = 0.5 * (ld - rd);
            sumL += ld * ld;
            sumR += rd * rd;
            sumMono += mid * mid;
            cross += ld * rd;
            sumMid += mid * mid;
            sumSide += side * side;

            const bool nowClippingL = al >= kClipThreshold;
            const bool nowClippingR = ar >= kClipThreshold;
            if (nowClippingL && !wasClippingL) ++newClipEvents;
            if (nowClippingR && !wasClippingR) ++newClipEvents;
            wasClippingL = nowClippingL;
            wasClippingR = nowClippingR;
        }

        const double invN = 1.0 / static_cast<double>(count);
        const float meanL = static_cast<float>(sumL * invN);
        const float meanR = static_cast<float>(sumR * invN);
        const float meanStereo = static_cast<float>((sumL + sumR) * (0.5 * invN));
        const float meanMono = static_cast<float>(sumMono * invN);
        const double denom = std::sqrt(std::max(kEpsilon, sumL * sumR));

        peakL.store(blockPeakL, std::memory_order_relaxed);
        peakR.store(blockPeakR, std::memory_order_relaxed);
        storePeak(peakHoldL, blockPeakL);
        storePeak(peakHoldR, blockPeakR);
        rmsL.store(std::sqrt(meanL), std::memory_order_relaxed);
        rmsR.store(std::sqrt(meanR), std::memory_order_relaxed);
        rmsStereo.store(std::sqrt(meanStereo), std::memory_order_relaxed);
        correlation.store(static_cast<float>(juce::jlimit(-1.0, 1.0, cross / denom)), std::memory_order_relaxed);

        const float lDb = toDb(std::sqrt(meanL));
        const float rDb = toDb(std::sqrt(meanR));
        balanceDb.store(juce::jlimit(-24.0f, 24.0f, rDb - lDb), std::memory_order_relaxed);

        const double midRms = std::sqrt(sumMid * invN);
        const double sideRms = std::sqrt(sumSide * invN);
        const double width = (midRms + sideRms) > 1.0e-10
            ? 200.0 * sideRms / (midRms + sideRms) : 0.0;
        widthPercent.store(static_cast<float>(juce::jlimit(0.0, 200.0, width)), std::memory_order_relaxed);

        const double monoDb = toDb(std::sqrt(std::max(0.0f, meanMono)));
        const double stereoDb = toDb(std::sqrt(std::max(0.0f, meanStereo)));
        monoLossDb.store(static_cast<float>(juce::jlimit(-100.0, 24.0, stereoDb - monoDb)), std::memory_order_relaxed);

        if (newClipEvents > 0) clipEvents.fetch_add(newClipEvents, std::memory_order_relaxed);
        samplesProcessed.fetch_add(static_cast<std::uint64_t>(count), std::memory_order_relaxed);
        hasData.store(true, std::memory_order_release);
    }

    RealtimeMeterSnapshot RealtimeMeterEngine::readSnapshot() const noexcept
    {
        RealtimeMeterSnapshot s;
        s.samplePeakLDb = toDb(peakL.load(std::memory_order_relaxed));
        s.samplePeakRDb = toDb(peakR.load(std::memory_order_relaxed));
        s.peakHoldLDb = toDb(peakHoldL.load(std::memory_order_relaxed));
        s.peakHoldRDb = toDb(peakHoldR.load(std::memory_order_relaxed));
        s.rmsLDb = toDb(rmsL.load(std::memory_order_relaxed));
        s.rmsRDb = toDb(rmsR.load(std::memory_order_relaxed));
        s.rmsStereoDb = toDb(rmsStereo.load(std::memory_order_relaxed));
        s.correlation = correlation.load(std::memory_order_relaxed);
        s.balanceDb = balanceDb.load(std::memory_order_relaxed);
        s.widthPercent = widthPercent.load(std::memory_order_relaxed);
        s.monoLossDb = monoLossDb.load(std::memory_order_relaxed);
        s.clipEvents = clipEvents.load(std::memory_order_relaxed);
        s.samplesProcessed = samplesProcessed.load(std::memory_order_relaxed);
        s.hasData = hasData.load(std::memory_order_acquire);\n        s.loudness = loudnessMeter.readSnapshot();
        return s;
    }
}
