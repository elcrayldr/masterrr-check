#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <cstdint>
#include "LoudnessMeter.h"

namespace CrayLdr
{
    // Real-time safe first-stage meter core. Single audio-thread writer;
    // UI reads independent atomics and never blocks the audio callback.
    struct RealtimeMeterSnapshot
    {
        float samplePeakLDb = -100.0f;
        float samplePeakRDb = -100.0f;
        float peakHoldLDb = -100.0f;
        float peakHoldRDb = -100.0f;
        float truePeakLDb = -100.0f;
        float truePeakRDb = -100.0f;
        float truePeakHoldLDb = -100.0f;
        float truePeakHoldRDb = -100.0f;
        float rmsLDb = -100.0f;
        LoudnessSnapshot loudness;
        float rmsRDb = -100.0f;
        float rmsStereoDb = -100.0f;
        float crestFactorDb = -100.0f;
        bool hasCrestFactorData = false;
        float truePeakShortTermMaxDb = -100.0f;
        bool hasTruePeakShortTermData = false;
        float correlation = 0.0f;
        float balanceDb = 0.0f;
        float widthPercent = 0.0f;
        float monoLossDb = 0.0f;
        std::uint64_t clipEvents = 0;
        std::uint64_t samplesProcessed = 0;
        bool hasData = false;
        std::array<float, 128> spectrumLrDb {};
        std::array<float, 128> spectrumMidDb {};
        std::array<float, 128> spectrumSideDb {};
        bool hasSpectrumData = false;
        std::array<float, 4> tonalBandDbfs {};
        std::array<float, 4> bandStereo {};
        bool hasBandData = false;
        std::array<float, 256> vectorscopeX {};
        std::array<float, 256> vectorscopeY {};
        int vectorPointsCount = 0;
    };

    class RealtimeMeterEngine final
    {
    public:
        void prepare(double newSampleRate, int maximumExpectedSamplesPerBlock);
        void reset() noexcept;
        void processBlock(const juce::AudioBuffer<float>& buffer) noexcept;
        RealtimeMeterSnapshot readSnapshot() const noexcept;

    private:
        static float toDb(float linear) noexcept;
        static void storePeak(std::atomic<float>& destination, float value) noexcept;
        void resetState() noexcept;
        void prepareSpectrum() noexcept;
        void processSpectrum(const float* left, const float* right, int numSamples) noexcept;

        std::atomic<float> peakL { 0.0f }, peakR { 0.0f }; // current block peaks
        std::atomic<float> peakHoldL { 0.0f }, peakHoldR { 0.0f };
        std::atomic<float> truePeakL { 0.0f }, truePeakR { 0.0f };
        std::atomic<float> truePeakHoldL { 0.0f }, truePeakHoldR { 0.0f };
        juce::dsp::Oversampling<float> truePeakOversampler { 2, 2,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false };
        juce::AudioBuffer<float> truePeakInputBuffer;
        int maximumBlockSize = 512;
        std::atomic<float> rmsL { 0.0f }, rmsR { 0.0f }, rmsStereo { 0.0f };
        // Smoothed power prevents the RMS readout from flickering with host block boundaries.
        double rmsSmoothLPower = 0.0, rmsSmoothRPower = 0.0, rmsSmoothStereoPower = 0.0;
        bool hasRmsSmoothData = false;
        std::atomic<float> correlation { 0.0f }, balanceDb { 0.0f };
        std::atomic<float> widthPercent { 0.0f }, monoLossDb { 0.0f };
        // 400 ms stereo-image integration avoids callback-size-dependent readings.
        std::uint64_t stereoWindowSamples = 19200, stereoSamplesAccum = 0;
        double stereoSumL = 0.0, stereoSumR = 0.0, stereoCross = 0.0;
        double stereoSumMid = 0.0, stereoSumSide = 0.0, stereoSumMono = 0.0;
        static constexpr int truePeakHistorySize = 30;
        std::atomic<float> crestFactorDb { -100.0f };
        std::atomic<bool> hasCrestFactorData { false };
        std::uint64_t crestWindowSamples = 1, crestSamplesAccum = 0;
        double crestEnergyAccum = 0.0;
        float crestPeakAccum = 0.0f;
        std::array<std::atomic<float>, truePeakHistorySize> truePeakHistory {};
        std::atomic<std::size_t> truePeakHistoryWrite { 0 };
        std::atomic<int> truePeakHistoryCount { 0 };
        std::uint64_t truePeakWindowSamples = 1, truePeakSamplesAccum = 0;
        float truePeakWindowPeak = 0.0f;
        std::atomic<std::uint64_t> clipEvents { 0 }, samplesProcessed { 0 };
        std::atomic<bool> hasData { false };
        std::atomic<bool> resetRequested { false };
        LoudnessMeter loudnessMeter;
        double sampleRate = 48000.0;

        static constexpr int spectrumFftOrder = 12;
        static constexpr int spectrumFftSize = 1 << spectrumFftOrder;
        static constexpr int spectrumHopSize = 1024;
        static constexpr int spectrumBinCount = 128;
        static constexpr int vectorPointCount = 256;
        static constexpr int vectorDecimation = 64;
        juce::dsp::FFT spectrumFft { spectrumFftOrder };
        std::array<float, spectrumFftSize> spectrumLeftRing {};
        std::array<float, spectrumFftSize> spectrumRightRing {};
        std::array<float, spectrumFftSize> spectrumMidRing {};
        std::array<float, spectrumFftSize> spectrumSideRing {};
        std::array<float, spectrumFftSize> spectrumWindow {};
        std::array<float, spectrumFftSize * 2> spectrumLeftFftData {};
        std::array<float, spectrumFftSize * 2> spectrumRightFftData {};
        std::array<float, spectrumFftSize * 2> spectrumMidFftData {};
        std::array<float, spectrumFftSize * 2> spectrumSideFftData {};
        std::array<float, spectrumBinCount + 1> spectrumEdgesHz {};
        std::array<std::atomic<float>, spectrumBinCount> spectrumLrDb {};
        std::array<std::atomic<float>, spectrumBinCount> spectrumMidDb {};
        std::array<std::atomic<float>, spectrumBinCount> spectrumSideDb {};
        std::size_t spectrumWriteIndex = 0;
        int spectrumSamplesSinceUpdate = 0;
        int spectrumSamplesAccumulated = 0;
        float spectrumWindowSum = 1.0f;
        std::atomic<bool> hasSpectrumData { false };
        std::array<std::atomic<float>, 4> tonalBandDbfs {};
        std::array<std::atomic<float>, 4> bandStereo {};
        std::atomic<bool> hasBandData { false };
        std::array<std::atomic<float>, vectorPointCount> vectorX {};
        std::array<std::atomic<float>, vectorPointCount> vectorY {};
        std::atomic<std::size_t> vectorWriteIndex { 0 };
        std::atomic<int> vectorPointsWritten { 0 };
        int vectorDecimationCounter = 0;
        bool wasClippingL = false;
        bool wasClippingR = false;
    };
}
