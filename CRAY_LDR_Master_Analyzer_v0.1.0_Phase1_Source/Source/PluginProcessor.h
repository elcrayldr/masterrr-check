#pragma once

#include <JuceHeader.h>
#include "Core/DemoDataGenerator.h"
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

        DemoDataGenerator& getDemoGenerator() noexcept { return demoGenerator; }
        const AnalysisSnapshot& getLatestSnapshot() const noexcept { return demoGenerator.getSnapshot(); }

        void resetAnalysis();
        RealtimeMeterSnapshot getRealtimeMeterSnapshot() const noexcept { return meterEngine.readSnapshot(); }

    private:
        SessionState sessionState;
        DemoDataGenerator demoGenerator;
        RealtimeMeterEngine meterEngine;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrayLdrMasterAnalyzerProcessor)
    };
} // namespace CrayLdr
