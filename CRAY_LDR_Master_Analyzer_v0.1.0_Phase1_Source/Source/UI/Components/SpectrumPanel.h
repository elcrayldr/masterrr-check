#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"
#include <functional>

namespace CrayLdr
{
    class SpectrumPanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        struct Callbacks
        {
            std::function<void(SpectrumMode)> onModeChanged;
            std::function<void()>             onFreezeToggled;
        };

        explicit SpectrumPanel(Callbacks cb);

        void setData(const SpectrumMetrics& m, SpectrumMode mode, bool showReference, bool frozen);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        Callbacks callbacks;
        SpectrumMetrics metrics;
        SpectrumMetrics frozenMetrics;
        bool hasFrozenMetrics = false;
        SpectrumMode spectrumMode = SpectrumMode::LR;
        bool showRef = true;
        bool isFrozen = false;

        juce::TextButton lrBtn     { "L/R" };
        juce::TextButton msBtn     { "M/S" };
        juce::TextButton freezeBtn { "FREEZE" };
    };
} // namespace CrayLdr
