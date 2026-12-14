#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace CrayLdr
{
    struct LoudnessSnapshot
    {
        float momentaryLufs = -100.0f;
        float shortTermLufs = -100.0f;
        float integratedLufs = -100.0f;
        float loudnessRangeLu = 0.0f;
        bool hasLra = false;
        bool hasMomentary = false;
        bool hasShortTerm = false;
        bool hasIntegrated = false;
    };

    // Stereo BS.1770 / EBU R128 loudness core. All buffers are preallocated in prepare().
    class LoudnessMeter final
    {
    public:
        void prepare(double sampleRate);
        void reset() noexcept;
        void processBlock(const juce::AudioBuffer<float>& buffer) noexcept;
        LoudnessSnapshot readSnapshot() const noexcept;

    private:
        struct Biquad
        {
            double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
            double z1 = 0.0, z2 = 0.0;
            double process(double x) noexcept;
            void clear() noexcept { z1 = z2 = 0.0; }
        };

        static Biquad makeHighShelf(double sampleRate, double frequency, double gainDb, double q) noexcept;
        static Biquad makeHighPass(double sampleRate, double frequency, double q) noexcept;
        static float energyToLufs(double energy) noexcept;
        void resetState() noexcept;
        void updateIntegrated() noexcept;
        void updateLra(float shortTermLufsValue) noexcept;

        double sampleRateHz = 48000.0;
        Biquad shelfL, shelfR, highPassL, highPassR;
        std::vector<double> momentaryRing, shortTermRing, integratedBlocks;
        std::vector<float> lraHistory;
        static constexpr std::size_t lraHistogramBinCount = 1001;
        std::array<std::uint32_t, lraHistogramBinCount> lraHistogram {};
        double lraAbsoluteEnergySum = 0.0;
        std::size_t lraAbsoluteCount = 0;
        std::size_t momentaryIndex = 0, shortTermIndex = 0, integratedWrite = 0;
        std::size_t integratedCount = 0;
        std::size_t lraWrite = 0, lraCount = 0;
        std::size_t momentaryWindow = 19200, shortTermWindow = 144000;
        std::size_t hopSamples = 4800, samplesSinceHop = 0;
        std::uint64_t totalSamples = 0;
        double momentaryEnergySum = 0.0, shortTermEnergySum = 0.0;
        std::size_t hopsSinceIntegratedUpdate = 0;

        std::atomic<bool> resetRequested { false };
        std::atomic<float> momentaryLufs { -100.0f }, shortTermLufs { -100.0f }, integratedLufs { -100.0f };
        std::atomic<float> loudnessRangeLu { 0.0f };
        std::atomic<bool> hasLra { false };
        std::atomic<bool> hasMomentary { false }, hasShortTerm { false }, hasIntegrated { false };
    };
}
