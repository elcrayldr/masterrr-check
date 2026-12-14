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

    void RealtimeMeterEngine::prepare(double newSampleRate, int maximumExpectedSamplesPerBlock)
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
        maximumBlockSize = juce::jmax(1, maximumExpectedSamplesPerBlock);
        crestWindowSamples = static_cast<std::uint64_t>(std::max(1.0, std::round(sampleRate * 0.4)));
        stereoWindowSamples = static_cast<std::uint64_t>(std::max(1.0, std::round(sampleRate * 0.4)));
        truePeakWindowSamples = static_cast<std::uint64_t>(std::max(1.0, std::round(sampleRate * 0.1)));
        loudnessMeter.prepare(sampleRate);
        truePeakInputBuffer.setSize(2, maximumBlockSize, false, false, true);
        truePeakOversampler.initProcessing(static_cast<std::size_t>(maximumBlockSize));
        truePeakOversampler.reset();
        prepareSpectrum();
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
        truePeakL.store(0.0f, std::memory_order_relaxed);
        truePeakR.store(0.0f, std::memory_order_relaxed);
        truePeakHoldL.store(0.0f, std::memory_order_relaxed);
        truePeakHoldR.store(0.0f, std::memory_order_relaxed);
        truePeakOversampler.reset();
        crestFactorDb.store(-100.0f, std::memory_order_relaxed);
        hasCrestFactorData.store(false, std::memory_order_release);
        crestSamplesAccum = 0;
        crestEnergyAccum = 0.0;
        crestPeakAccum = 0.0f;
        truePeakHistoryWrite.store(0, std::memory_order_relaxed);
        truePeakHistoryCount.store(0, std::memory_order_release);
        truePeakSamplesAccum = 0;
        truePeakWindowPeak = 0.0f;
        for (auto& value : truePeakHistory)
            value.store(0.0f, std::memory_order_relaxed);
        rmsL.store(0.0f, std::memory_order_relaxed);
        rmsR.store(0.0f, std::memory_order_relaxed);
        rmsStereo.store(0.0f, std::memory_order_relaxed);
        rmsSmoothLPower = rmsSmoothRPower = rmsSmoothStereoPower = 0.0;
        hasRmsSmoothData = false;
        correlation.store(0.0f, std::memory_order_relaxed);
        balanceDb.store(0.0f, std::memory_order_relaxed);
        widthPercent.store(0.0f, std::memory_order_relaxed);
        monoLossDb.store(0.0f, std::memory_order_relaxed);
        stereoSamplesAccum = 0;
        stereoSumL = stereoSumR = stereoCross = 0.0;
        stereoSumMid = stereoSumSide = stereoSumMono = 0.0;
        clipEvents.store(0, std::memory_order_relaxed);
        samplesProcessed.store(0, std::memory_order_relaxed);
        hasData.store(false, std::memory_order_release);
        hasSpectrumData.store(false, std::memory_order_release);
        hasBandData.store(false, std::memory_order_release);
        for (std::size_t i = 0; i < 4; ++i)
        {
            tonalBandDbfs[i].store(-100.0f, std::memory_order_relaxed);
            bandStereo[i].store(0.0f, std::memory_order_relaxed);
        }
        vectorWriteIndex.store(0, std::memory_order_relaxed);
        vectorPointsWritten.store(0, std::memory_order_release);
        vectorDecimationCounter = 0;
        spectrumWriteIndex = 0;
        spectrumSamplesSinceUpdate = 0;
        spectrumSamplesAccumulated = 0;
        wasClippingL = wasClippingR = false;
    }

    void RealtimeMeterEngine::prepareSpectrum() noexcept
    {
        spectrumWindowSum = 0.0f;
        for (int i = 0; i < spectrumFftSize; ++i)
        {
            const float phase = juce::MathConstants<float>::twoPi * static_cast<float>(i)
                              / static_cast<float>(spectrumFftSize - 1);
            spectrumWindow[static_cast<std::size_t>(i)] = 0.5f - 0.5f * std::cos(phase);
            spectrumWindowSum += spectrumWindow[static_cast<std::size_t>(i)];
        }

        const float maxHz = static_cast<float>(juce::jmin(20000.0, sampleRate * 0.5));
        const float minHz = juce::jmin(20.0f, maxHz * 0.25f);
        const float ratio = maxHz / minHz;
        for (int i = 0; i <= spectrumBinCount; ++i)
            spectrumEdgesHz[static_cast<std::size_t>(i)] =
                minHz * std::pow(ratio, static_cast<float>(i) / static_cast<float>(spectrumBinCount));

        for (int i = 0; i < spectrumBinCount; ++i)
        {
            spectrumLrDb[static_cast<std::size_t>(i)].store(-100.0f, std::memory_order_relaxed);
            spectrumMidDb[static_cast<std::size_t>(i)].store(-100.0f, std::memory_order_relaxed);
            spectrumSideDb[static_cast<std::size_t>(i)].store(-100.0f, std::memory_order_relaxed);
        }
    }

    void RealtimeMeterEngine::processSpectrum(const float* left, const float* right, int numSamples) noexcept
    {
        constexpr float normaliserFloor = 1.0e-12f;
        const float binHz = static_cast<float>(sampleRate) / static_cast<float>(spectrumFftSize);
        const float amplitudeScale = 2.0f / juce::jmax(1.0f, spectrumWindowSum);

        for (int i = 0; i < numSamples; ++i)
        {
            const float mid = 0.5f * (left[i] + right[i]);
            spectrumLeftRing[spectrumWriteIndex] = left[i];
            spectrumRightRing[spectrumWriteIndex] = right[i];
            const float side = 0.5f * (left[i] - right[i]);
            spectrumMidRing[spectrumWriteIndex] = mid;
            spectrumSideRing[spectrumWriteIndex] = side;
            spectrumWriteIndex = (spectrumWriteIndex + 1) % static_cast<std::size_t>(spectrumFftSize);
            spectrumSamplesAccumulated = juce::jmin(spectrumFftSize, spectrumSamplesAccumulated + 1);

            if (++spectrumSamplesSinceUpdate < spectrumHopSize || spectrumSamplesAccumulated < spectrumFftSize)
                continue;
            spectrumSamplesSinceUpdate = 0;

            for (int n = 0; n < spectrumFftSize; ++n)
            {
                const std::size_t index = (spectrumWriteIndex + static_cast<std::size_t>(n))
                                        % static_cast<std::size_t>(spectrumFftSize);
                const float window = spectrumWindow[static_cast<std::size_t>(n)];
                spectrumLeftFftData[static_cast<std::size_t>(n)] = spectrumLeftRing[index] * window;
                spectrumRightFftData[static_cast<std::size_t>(n)] = spectrumRightRing[index] * window;
                spectrumMidFftData[static_cast<std::size_t>(n)] = spectrumMidRing[index] * window;
                spectrumSideFftData[static_cast<std::size_t>(n)] = spectrumSideRing[index] * window;
            }
            std::fill(spectrumLeftFftData.begin() + spectrumFftSize, spectrumLeftFftData.end(), 0.0f);
            std::fill(spectrumRightFftData.begin() + spectrumFftSize, spectrumRightFftData.end(), 0.0f);
            std::fill(spectrumMidFftData.begin() + spectrumFftSize, spectrumMidFftData.end(), 0.0f);
            std::fill(spectrumSideFftData.begin() + spectrumFftSize, spectrumSideFftData.end(), 0.0f);
            spectrumFft.performFrequencyOnlyForwardTransform(spectrumLeftFftData.data(), true);
            spectrumFft.performFrequencyOnlyForwardTransform(spectrumRightFftData.data(), true);
            spectrumFft.performFrequencyOnlyForwardTransform(spectrumMidFftData.data(), true);
            spectrumFft.performFrequencyOnlyForwardTransform(spectrumSideFftData.data(), true);

            for (int band = 0; band < spectrumBinCount; ++band)
            {
                const float lowHz = spectrumEdgesHz[static_cast<std::size_t>(band)];
                const float highHz = spectrumEdgesHz[static_cast<std::size_t>(band + 1)];
                int firstBin = juce::jlimit(1, spectrumFftSize / 2,
                    static_cast<int>(std::floor(lowHz / binHz)));
                int lastBin = juce::jlimit(firstBin, spectrumFftSize / 2,
                    static_cast<int>(std::ceil(highHz / binHz)));

                float leftMagnitude = 0.0f;
                float rightMagnitude = 0.0f;
                float midMagnitude = 0.0f;
                float sideMagnitude = 0.0f;
                for (int fftBin = firstBin; fftBin <= lastBin; ++fftBin)
                {
                    leftMagnitude = juce::jmax(leftMagnitude, spectrumLeftFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale);
                    rightMagnitude = juce::jmax(rightMagnitude, spectrumRightFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale);
                    midMagnitude = juce::jmax(midMagnitude, spectrumMidFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale);
                    sideMagnitude = juce::jmax(sideMagnitude, spectrumSideFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale);
                }

                const float lrMagnitude = std::sqrt(0.5f * (leftMagnitude * leftMagnitude + rightMagnitude * rightMagnitude));
                const auto index = static_cast<std::size_t>(band);
                spectrumMidDb[index].store(20.0f * std::log10(juce::jmax(normaliserFloor, midMagnitude)), std::memory_order_relaxed);
                spectrumSideDb[index].store(20.0f * std::log10(juce::jmax(normaliserFloor, sideMagnitude)), std::memory_order_relaxed);
                spectrumLrDb[index].store(20.0f * std::log10(juce::jmax(normaliserFloor, lrMagnitude)), std::memory_order_relaxed);
            }
            // Integrated RMS energy by frequency band, plus Mid/Side energy ratio.
            constexpr float bandLowHz[4]  = { 20.0f, 120.0f, 2000.0f, 7500.0f };
            constexpr float bandHighHz[4] = { 120.0f, 2000.0f, 7500.0f, 20000.0f };
            for (int band = 0; band < 4; ++band)
            {
                double leftPower = 0.0, rightPower = 0.0;
                double midPower = 0.0, sidePower = 0.0;
                for (int fftBin = 1; fftBin < spectrumFftSize / 2; ++fftBin)
                {
                    const float frequency = static_cast<float>(fftBin) * binHz;
                    if (frequency < bandLowHz[band] || frequency >= bandHighHz[band])
                        continue;
                    const float l = spectrumLeftFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale;
                    const float r = spectrumRightFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale;
                    const float m = spectrumMidFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale;
                    const float sideBinMagnitude = spectrumSideFftData[static_cast<std::size_t>(fftBin)] * amplitudeScale;
                    leftPower += static_cast<double>(l) * l;
                    rightPower += static_cast<double>(r) * r;
                    midPower += static_cast<double>(m) * m;
                    sidePower += static_cast<double>(sideBinMagnitude) * sideBinMagnitude;
                }

                const double meanSquare = 0.25 * (leftPower + rightPower);
                const float levelDb = meanSquare > 1.0e-20
                    ? static_cast<float>(10.0 * std::log10(meanSquare)) : -100.0f;
                const float stereoRatio = (midPower + sidePower) > 1.0e-20
                    ? static_cast<float>(sidePower / (midPower + sidePower)) : 0.0f;
                tonalBandDbfs[static_cast<std::size_t>(band)].store(levelDb, std::memory_order_relaxed);
                bandStereo[static_cast<std::size_t>(band)].store(juce::jlimit(0.0f, 1.0f, stereoRatio),
                                                                 std::memory_order_relaxed);
            }
            hasBandData.store(true, std::memory_order_release);
            hasSpectrumData.store(true, std::memory_order_release);
        }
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

        float blockTruePeakL = 0.0f;
        float blockTruePeakR = 0.0f;
        int truePeakOffset = 0;
        while (truePeakOffset < count)
        {
            // Align analysis chunks to the 100 ms peak-history windows, while never
            // exceeding the oversampler's preallocated maximum block size.
            const std::uint64_t samplesToWindowEnd = truePeakWindowSamples - truePeakSamplesAccum;
            const int chunkLimit = static_cast<int>(std::min<std::uint64_t>(
                static_cast<std::uint64_t>(maximumBlockSize), samplesToWindowEnd));
            const int chunk = juce::jmin(chunkLimit, count - truePeakOffset);
            for (int channel = 0; channel < 2; ++channel)
                juce::FloatVectorOperations::copy(truePeakInputBuffer.getWritePointer(channel),
                    buffer.getReadPointer(channel, truePeakOffset), chunk);
            juce::dsp::AudioBlock<float> inputBlock(truePeakInputBuffer);
            auto chunkBlock = inputBlock.getSubBlock(0, chunk);
            auto oversampled = truePeakOversampler.processSamplesUp(chunkBlock);
            float chunkTruePeakL = 0.0f, chunkTruePeakR = 0.0f;
            const int oversampledSampleCount = static_cast<int>(oversampled.getNumSamples());
            for (int sample = 0; sample < oversampledSampleCount; ++sample)
            {
                chunkTruePeakL = juce::jmax(chunkTruePeakL, std::abs(oversampled.getSample(0, sample)));
                chunkTruePeakR = juce::jmax(chunkTruePeakR, std::abs(oversampled.getSample(1, sample)));
            }
            blockTruePeakL = juce::jmax(blockTruePeakL, chunkTruePeakL);
            blockTruePeakR = juce::jmax(blockTruePeakR, chunkTruePeakR);
            truePeakWindowPeak = juce::jmax(truePeakWindowPeak,
                                             juce::jmax(chunkTruePeakL, chunkTruePeakR));
            truePeakSamplesAccum += static_cast<std::uint64_t>(chunk);
            if (truePeakSamplesAccum >= truePeakWindowSamples)
            {
                const std::size_t write = truePeakHistoryWrite.load(std::memory_order_relaxed);
                truePeakHistory[write].store(truePeakWindowPeak, std::memory_order_relaxed);
                truePeakHistoryWrite.store((write + 1) % static_cast<std::size_t>(truePeakHistorySize),
                                           std::memory_order_release);
                const int historyCount = truePeakHistoryCount.load(std::memory_order_relaxed);
                if (historyCount < truePeakHistorySize)
                    truePeakHistoryCount.store(historyCount + 1, std::memory_order_release);
                truePeakSamplesAccum = 0;
                truePeakWindowPeak = 0.0f;
            }
            truePeakOffset += chunk;
        }

        double sumL = 0.0, sumR = 0.0;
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
            crestPeakAccum = juce::jmax(crestPeakAccum, juce::jmax(al, ar));

            const double ld = static_cast<double>(l);
            const double rd = static_cast<double>(r);
            const double mid = 0.5 * (ld + rd);
            const double side = 0.5 * (ld - rd);
            sumL += ld * ld;
            sumR += rd * rd;
            crestEnergyAccum += 0.5 * (ld * ld + rd * rd);
            if (++crestSamplesAccum >= crestWindowSamples)
            {
                const double meanSquare = crestEnergyAccum / static_cast<double>(crestSamplesAccum);
                const float windowRms = static_cast<float>(std::sqrt(std::max(0.0, meanSquare)));
                if (crestPeakAccum > 0.0f && windowRms > 0.0f)
                {
                    crestFactorDb.store(toDb(crestPeakAccum) - toDb(windowRms), std::memory_order_relaxed);
                    hasCrestFactorData.store(true, std::memory_order_release);
                }
                else
                {
                    hasCrestFactorData.store(false, std::memory_order_release);
                }
                crestSamplesAccum = 0;
                crestEnergyAccum = 0.0;
                crestPeakAccum = 0.0f;
            }
            // Integrate over 400 ms so stereo metrics do not jump with 5–12 ms DAW blocks.
            stereoSumL += ld * ld;
            stereoSumR += rd * rd;
            stereoCross += ld * rd;
            stereoSumMono += mid * mid;
            stereoSumMid += mid * mid;
            stereoSumSide += side * side;
            if (++stereoSamplesAccum >= stereoWindowSamples)
            {
                const double n = static_cast<double>(stereoSamplesAccum);
                const double denom = std::sqrt(std::max(kEpsilon, stereoSumL * stereoSumR));
                const double lRms = std::sqrt(stereoSumL / n);
                const double rRms = std::sqrt(stereoSumR / n);
                const double midRms = std::sqrt(stereoSumMid / n);
                const double sideRms = std::sqrt(stereoSumSide / n);
                const double width = (midRms + sideRms) > 1.0e-10
                    ? 200.0 * sideRms / (midRms + sideRms) : 0.0;
                const double stereoRms = std::sqrt(0.5 * (stereoSumL + stereoSumR) / n);
                const double monoRms = std::sqrt(stereoSumMono / n);
                const double monoLoss = toDb(static_cast<float>(stereoRms))
                                      - toDb(static_cast<float>(monoRms));
                correlation.store(static_cast<float>(juce::jlimit(-1.0, 1.0, stereoCross / denom)),
                                  std::memory_order_relaxed);
                balanceDb.store(juce::jlimit(-24.0f, 24.0f,
                    toDb(static_cast<float>(rRms)) - toDb(static_cast<float>(lRms))),
                    std::memory_order_relaxed);
                widthPercent.store(static_cast<float>(juce::jlimit(0.0, 200.0, width)),
                                   std::memory_order_relaxed);
                monoLossDb.store(static_cast<float>(juce::jlimit(-100.0, 24.0, monoLoss)),
                                 std::memory_order_relaxed);
                stereoSamplesAccum = 0;
                stereoSumL = stereoSumR = stereoCross = 0.0;
                stereoSumMid = stereoSumSide = stereoSumMono = 0.0;
            }

            if (++vectorDecimationCounter >= vectorDecimation)
            {
                vectorDecimationCounter = 0;
                const std::size_t write = vectorWriteIndex.load(std::memory_order_relaxed);
                vectorX[write].store(juce::jlimit(-1.0f, 1.0f, static_cast<float>(side)), std::memory_order_relaxed);
                vectorY[write].store(juce::jlimit(0.0f, 1.0f, std::abs(static_cast<float>(mid))), std::memory_order_relaxed);
                vectorWriteIndex.store((write + 1) % static_cast<std::size_t>(vectorPointCount), std::memory_order_release);
                const int written = vectorPointsWritten.load(std::memory_order_relaxed);
                if (written < vectorPointCount)
                    vectorPointsWritten.store(written + 1, std::memory_order_release);
            }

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

        peakL.store(blockPeakL, std::memory_order_relaxed);
        peakR.store(blockPeakR, std::memory_order_relaxed);
        storePeak(peakHoldL, blockPeakL);
        storePeak(peakHoldR, blockPeakR);
        truePeakL.store(blockTruePeakL, std::memory_order_relaxed);
        truePeakR.store(blockTruePeakR, std::memory_order_relaxed);
        storePeak(truePeakHoldL, blockTruePeakL);
        storePeak(truePeakHoldR, blockTruePeakR);
        // 750 ms power-domain smoothing makes the displayed RMS a readable estimate,
        // independent of small DAW audio-block sizes. The processor freezes it on transport stop.
        const double blockDuration = static_cast<double>(count) / juce::jmax(1.0, sampleRate);
        const double rmsAlpha = 1.0 - std::exp(-blockDuration / 0.75);
        if (!hasRmsSmoothData)
        {
            rmsSmoothLPower = meanL;
            rmsSmoothRPower = meanR;
            rmsSmoothStereoPower = meanStereo;
            hasRmsSmoothData = true;
        }
        else
        {
            rmsSmoothLPower += rmsAlpha * (meanL - rmsSmoothLPower);
            rmsSmoothRPower += rmsAlpha * (meanR - rmsSmoothRPower);
            rmsSmoothStereoPower += rmsAlpha * (meanStereo - rmsSmoothStereoPower);
        }
        rmsL.store(static_cast<float>(std::sqrt(std::max(0.0, rmsSmoothLPower))), std::memory_order_relaxed);
        rmsR.store(static_cast<float>(std::sqrt(std::max(0.0, rmsSmoothRPower))), std::memory_order_relaxed);
        rmsStereo.store(static_cast<float>(std::sqrt(std::max(0.0, rmsSmoothStereoPower))), std::memory_order_relaxed);
        if (newClipEvents > 0) clipEvents.fetch_add(newClipEvents, std::memory_order_relaxed);
        samplesProcessed.fetch_add(static_cast<std::uint64_t>(count), std::memory_order_relaxed);
        processSpectrum(left, right, count);
        hasData.store(true, std::memory_order_release);
    }

    RealtimeMeterSnapshot RealtimeMeterEngine::readSnapshot() const noexcept
    {
        RealtimeMeterSnapshot s;
        // A reset may be requested while the host transport is stopped. Hide stale
        // readings immediately; mutable DSP state is still reset safely on the next audio block.
        if (resetRequested.load(std::memory_order_acquire))
            return s;
        s.samplePeakLDb = toDb(peakL.load(std::memory_order_relaxed));
        s.samplePeakRDb = toDb(peakR.load(std::memory_order_relaxed));
        s.peakHoldLDb = toDb(peakHoldL.load(std::memory_order_relaxed));
        s.peakHoldRDb = toDb(peakHoldR.load(std::memory_order_relaxed));
        s.truePeakLDb = toDb(truePeakL.load(std::memory_order_relaxed));
        s.truePeakRDb = toDb(truePeakR.load(std::memory_order_relaxed));
        s.truePeakHoldLDb = toDb(truePeakHoldL.load(std::memory_order_relaxed));
        s.truePeakHoldRDb = toDb(truePeakHoldR.load(std::memory_order_relaxed));
        s.rmsLDb = toDb(rmsL.load(std::memory_order_relaxed));
        s.rmsRDb = toDb(rmsR.load(std::memory_order_relaxed));
        s.rmsStereoDb = toDb(rmsStereo.load(std::memory_order_relaxed));
        s.crestFactorDb = crestFactorDb.load(std::memory_order_relaxed);
        s.hasCrestFactorData = hasCrestFactorData.load(std::memory_order_acquire);
        const int tpHistoryCount = truePeakHistoryCount.load(std::memory_order_acquire);
        if (tpHistoryCount >= truePeakHistorySize)
        {
            const std::size_t tpWrite = truePeakHistoryWrite.load(std::memory_order_acquire);
            const std::size_t tpStart = tpWrite;
            float maxTp = 0.0f;
            for (int i = 0; i < truePeakHistorySize; ++i)
            {
                const std::size_t index = (tpStart + static_cast<std::size_t>(i))
                                        % static_cast<std::size_t>(truePeakHistorySize);
                maxTp = juce::jmax(maxTp, truePeakHistory[index].load(std::memory_order_relaxed));
            }
            s.truePeakShortTermMaxDb = toDb(maxTp);
            s.hasTruePeakShortTermData = true;
        }
        s.correlation = correlation.load(std::memory_order_relaxed);
        s.balanceDb = balanceDb.load(std::memory_order_relaxed);
        s.widthPercent = widthPercent.load(std::memory_order_relaxed);
        s.monoLossDb = monoLossDb.load(std::memory_order_relaxed);
        s.clipEvents = clipEvents.load(std::memory_order_relaxed);
        s.samplesProcessed = samplesProcessed.load(std::memory_order_relaxed);
        s.hasData = hasData.load(std::memory_order_acquire);
        for (std::size_t i = 0; i < spectrumBinCount; ++i)
        {
            s.spectrumLrDb[i] = spectrumLrDb[i].load(std::memory_order_relaxed);
            s.spectrumMidDb[i] = spectrumMidDb[i].load(std::memory_order_relaxed);
            s.spectrumSideDb[i] = spectrumSideDb[i].load(std::memory_order_relaxed);
        }
        s.hasSpectrumData = hasSpectrumData.load(std::memory_order_acquire);
        for (std::size_t i = 0; i < 4; ++i)
        {
            s.tonalBandDbfs[i] = tonalBandDbfs[i].load(std::memory_order_relaxed);
            s.bandStereo[i] = bandStereo[i].load(std::memory_order_relaxed);
        }
        s.hasBandData = hasBandData.load(std::memory_order_acquire);
        const std::size_t vectorWrite = vectorWriteIndex.load(std::memory_order_acquire);
        const int vectorCount = vectorPointsWritten.load(std::memory_order_acquire);
        s.vectorPointsCount = vectorCount;
        const std::size_t vectorStart = (vectorWrite + static_cast<std::size_t>(vectorPointCount - vectorCount))
                                      % static_cast<std::size_t>(vectorPointCount);
        for (int i = 0; i < vectorCount; ++i)
        {
            const std::size_t index = (vectorStart + static_cast<std::size_t>(i))
                                    % static_cast<std::size_t>(vectorPointCount);
            s.vectorscopeX[static_cast<std::size_t>(i)] = vectorX[index].load(std::memory_order_relaxed);
            s.vectorscopeY[static_cast<std::size_t>(i)] = vectorY[index].load(std::memory_order_relaxed);
        }
        s.loudness = loudnessMeter.readSnapshot();
        return s;
    }
}
