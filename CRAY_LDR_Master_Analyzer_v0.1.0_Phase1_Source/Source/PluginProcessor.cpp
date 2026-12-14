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

        // Prefer the host transport state, but do not trust a stale/incorrect
        // stopped flag when the host is still delivering real audio (some plugin
        // wrappers report this inconsistently). Silence while stopped is ignored,
        // so the last complete measurement remains frozen instead of decaying.
        bool transportIsPlaying = true; // Fallback when the host exposes no playhead.
        if (auto* playHead = getPlayHead())
        {
            const auto position = playHead->getPosition();
            if (position.hasValue())
                transportIsPlaying = position->getIsPlaying();
        }

        bool hasAudibleInput = false;
        if (!transportIsPlaying)
        {
            const int channelsToCheck = juce::jmin(2, buffer.getNumChannels());
            for (int channel = 0; channel < channelsToCheck && !hasAudibleInput; ++channel)
            {
                const auto* samples = buffer.getReadPointer(channel);
                for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                {
                    if (std::abs(samples[sample]) > 1.0e-7f) // approximately -140 dBFS
                    {
                        hasAudibleInput = true;
                        break;
                    }
                }
            }
        }

        if (transportIsPlaying || hasAudibleInput)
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
