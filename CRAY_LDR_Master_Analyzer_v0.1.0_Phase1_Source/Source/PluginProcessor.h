#pragma once

#include <JuceHeader.h>
#include "Core/RealtimeMeterEngine.h"
#include "Core/SessionState.h"

namespace CrayLdr
{
    class CrayLdrMasterAnalyzerProcessor final : public juce::AudioProcessor
    {
    public:
        CrayLdrMasterAnalyzerProcessor();
        ~CrayLdrMasterAnalyzerProcessor() override = default;

        void prepareToPlay(double sampleRate, int samplesPerBlock) override;
        void releaseResources() override;

        bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
        void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override { return true; }

        const juce::String getName() const override { return "CRAY LDR - MASTER ANALYZER"; }
        bool acceptsMidi() const override { return false; }
        bool producesMidi() const override { return false; }
        bool isMidiEffect() const override { return false; }
        double getTailLengthSeconds() const override { return 0.0; }

        int getNumPrograms() override { return 1; }
        int getCurrentProgram() override { return 0; }
        void setCurrentProgram(int) override {}
        const juce::String getProgramName(int) override { return {}; }
        void changeProgramName(int, const juce::String&) override {}

        void getStateInformation(juce::MemoryBlock& destData) override;
        void setStateInformation(const void* data, int sizeInBytes) override;

        SessionState& getSessionState() noexcept { return sessionState; }
        const SessionState& getSessionState() const noexcept { return sessionState; }

        void resetAnalysis();
        RealtimeMeterSnapshot getRealtimeMeterSnapshot() const noexcept { return meterEngine.readSnapshot(); }

    private:
        SessionState sessionState;
        RealtimeMeterEngine meterEngine;
        // Some hosts expose a valid playhead Position but fail to set isPlaying.
        // Track advancing sample position as a second transport-state signal.
        std::int64_t lastPlayheadSamplePosition = 0;
        bool hasLastPlayheadSamplePosition = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrayLdrMasterAnalyzerProcessor)
    };
} // namespace CrayLdr
