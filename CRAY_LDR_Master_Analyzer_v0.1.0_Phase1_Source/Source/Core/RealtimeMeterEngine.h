#pragma once

#include <JuceHeader.h>
#include <atomic>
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
        float correlation = 0.0f;
        float balanceDb = 0.0f;
        float widthPercent = 0.0f;
        float monoLossDb = 0.0f;
        std::uint64_t clipEvents = 0;
        std::uint64_t samplesProcessed = 0;
        bool hasData = false;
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

        std::atomic<float> peakL { 0.0f }, peakR { 0.0f }; // current block peaks
        std::atomic<float> peakHoldL { 0.0f }, peakHoldR { 0.0f };
        std::atomic<float> truePeakL { 0.0f }, truePeakR { 0.0f };
        std::atomic<float> truePeakHoldL { 0.0f }, truePeakHoldR { 0.0f };
        juce::dsp::Oversampling<float> truePeakOversampler { 2, 2,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false };
        juce::AudioBuffer<float> truePeakInputBuffer;
        int maximumBlockSize = 512;
        std::atomic<float> rmsL { 0.0f }, rmsR { 0.0f }, rmsStereo { 0.0f };
        std::atomic<float> correlation { 0.0f }, balanceDb { 0.0f };
        std::atomic<float> widthPercent { 0.0f }, monoLossDb { 0.0f };
        std::atomic<std::uint64_t> clipEvents { 0 }, samplesProcessed { 0 };
        std::atomic<bool> hasData { false };
        std::atomic<bool> resetRequested { false };
        LoudnessMeter loudnessMeter;
        double sampleRate = 48000.0;
        bool wasClippingL = false;
        bool wasClippingR = false;
    };
}
