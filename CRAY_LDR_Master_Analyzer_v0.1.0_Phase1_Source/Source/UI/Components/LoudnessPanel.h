#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"
#include "../../Core/Presets.h"

namespace CrayLdr
{
    class LoudnessPanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        LoudnessPanel();
        void setData(const LoudnessMetrics& m, const TargetProfile& target, ViewMode mode);
        void paint(juce::Graphics& g) override;

    private:
        LoudnessMetrics metrics;
        TargetProfile activeTarget;
        ViewMode viewMode = ViewMode::Standard;
    };
} // namespace CrayLdr
