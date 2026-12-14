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
        lastPlayheadSamplePosition = 0;
        hasLastPlayheadSamplePosition = false;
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

        // Use the host transport flag when available. Some plugin wrappers return
        // a valid Position but leave isPlaying false; in that case, advancing DAW
        // sample position proves playback is running. A stationary playhead freezes
        // the meters immediately, including residual audio/reverb tails after Stop.
        bool transportIsPlaying = true; // Fallback for hosts with no playhead information.
        if (auto* playHead = getPlayHead())
        {
            const auto position = playHead->getPosition();
            if (position.hasValue())
            {
                transportIsPlaying = position->getIsPlaying();
                if (const auto samplePosition = position->getTimeInSamples())
                {
                    if (hasLastPlayheadSamplePosition)
                    {
                        const auto delta = *samplePosition - lastPlayheadSamplePosition;
                        const auto maxExpectedAdvance =
                            static_cast<std::int64_t>(juce::jmax(1, buffer.getNumSamples())) * 2;
                        if (delta > 0 && delta <= maxExpectedAdvance)
                            transportIsPlaying = true;
                    }
                    lastPlayheadSamplePosition = *samplePosition;
                    hasLastPlayheadSamplePosition = true;
                }
            }
        }

        if (transportIsPlaying)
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

        const auto& a = sessionState.getAlertSettings();
        tree.setProperty("warnLoudnessOutOfRange", a.warnLoudnessOutOfRange, nullptr);
        tree.setProperty("warnTruePeakExceeded", a.warnTruePeakExceeded, nullptr);
        tree.setProperty("warnTonalOutOfRange", a.warnTonalOutOfRange, nullptr);
        tree.setProperty("warnCorrelationIssues", a.warnCorrelationIssues, nullptr);
        tree.setProperty("warnMonoRisk", a.warnMonoRisk, nullptr);
        tree.setProperty("warnClipping", a.warnClipping, nullptr);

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
                sessionState.setReferenceVisible(static_cast<bool>(tree.getProperty("referenceVisible", false)));

                auto& a = sessionState.getAlertSettings();
                a.warnLoudnessOutOfRange = static_cast<bool>(tree.getProperty("warnLoudnessOutOfRange", a.warnLoudnessOutOfRange));
                a.warnTruePeakExceeded = static_cast<bool>(tree.getProperty("warnTruePeakExceeded", a.warnTruePeakExceeded));
                a.warnTonalOutOfRange = false; // No reference-curve alert is available in this build.
                a.warnCorrelationIssues = static_cast<bool>(tree.getProperty("warnCorrelationIssues", a.warnCorrelationIssues));
                a.warnMonoRisk = static_cast<bool>(tree.getProperty("warnMonoRisk", a.warnMonoRisk));
                a.warnClipping = static_cast<bool>(tree.getProperty("warnClipping", a.warnClipping));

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
