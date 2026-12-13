#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace CrayLdr
{
    CrayLdrMasterAnalyzerProcessor::CrayLdrMasterAnalyzerProcessor()
        : AudioProcessor(BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    {
    }

    void CrayLdrMasterAnalyzerProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
    {
        meterEngine.prepare(sampleRate, samplesPerBlock);
    }

    void CrayLdrMasterAnalyzerProcessor::releaseResources()
    {
    }

    bool CrayLdrMasterAnalyzerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
    }

    void CrayLdrMasterAnalyzerProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                      juce::MidiBuffer& midiMessages)
    {
        juce::ScopedNoDenormals noDenormals;
        juce::ignoreUnused(midiMessages);

        // Analysis reads input samples only; the audio signal remains untouched.
        meterEngine.processBlock(buffer);

        // STRICT PASS-THROUGH: Do not alter audio in any way.
        const auto totalNumInputChannels  = getTotalNumInputChannels();
        const auto totalNumOutputChannels = getTotalNumOutputChannels();
        for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
            buffer.clear(i, 0, buffer.getNumSamples());
    }

    void CrayLdrMasterAnalyzerProcessor::getStateInformation(juce::MemoryBlock& destData)
    {
        juce::ValueTree tree("CrayLdrMasterAnalyzerState");
        tree.setProperty("viewMode", static_cast<int>(sessionState.getViewMode()), nullptr);
        tree.setProperty("presetIndex", sessionState.getPresetIndex(), nullptr);
        tree.setProperty("spectrumMode", static_cast<int>(sessionState.getSpectrumMode()), nullptr);
        tree.setProperty("referenceVisible", sessionState.isReferenceVisible(), nullptr);

        const auto& t = sessionState.getActiveTarget();
        tree.setProperty("targetLufs", t.targetLufs, nullptr);
        tree.setProperty("lufsToleranceLu", t.lufsToleranceLu, nullptr);
        tree.setProperty("truePeakLimitDb", t.truePeakLimitDb, nullptr);

        if (auto xml = tree.createXml())
            copyXmlToBinary(*xml, destData);
    }

    void CrayLdrMasterAnalyzerProcessor::setStateInformation(const void* data, int sizeInBytes)
    {
        if (auto xml = getXmlFromBinary(data, sizeInBytes))
        {
            auto tree = juce::ValueTree::fromXml(*xml);
            if (tree.hasType("CrayLdrMasterAnalyzerState"))
            {
                sessionState.applyPreset(tree.getProperty("presetIndex", 0));
                sessionState.setViewMode(static_cast<ViewMode>(static_cast<int>(tree.getProperty("viewMode", 1))));
                sessionState.setSpectrumMode(static_cast<SpectrumMode>(static_cast<int>(tree.getProperty("spectrumMode", 0))));
                sessionState.setReferenceVisible(static_cast<bool>(tree.getProperty("referenceVisible", true)));

                auto& t = sessionState.getMutableTarget();
                t.targetLufs      = static_cast<float>(tree.getProperty("targetLufs", t.targetLufs));
                t.lufsToleranceLu = static_cast<float>(tree.getProperty("lufsToleranceLu", t.lufsToleranceLu));
                t.truePeakLimitDb = static_cast<float>(tree.getProperty("truePeakLimitDb", t.truePeakLimitDb));
            }
        }
    }

    void CrayLdrMasterAnalyzerProcessor::resetAnalysis()
    {
        sessionState.resetSession();
        demoGenerator.reset();
        meterEngine.reset();
    }

    juce::AudioProcessorEditor* CrayLdrMasterAnalyzerProcessor::createEditor()
    {
        return new CrayLdrMasterAnalyzerEditor(*this);
    }
} // namespace CrayLdr

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CrayLdr::CrayLdrMasterAnalyzerProcessor();
}
