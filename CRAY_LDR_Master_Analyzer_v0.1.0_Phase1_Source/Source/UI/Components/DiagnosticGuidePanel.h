#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"
#include "../../Core/Presets.h"

namespace CrayLdr
{
    class DiagnosticGuidePanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        DiagnosticGuidePanel();
        void setData(const AnalysisSnapshot& snapshot, const TargetProfile& target, bool frozen);
        void paint(juce::Graphics& g) override;

    private:
        AnalysisSnapshot data;
        TargetProfile activeTarget;
        bool isFrozen = false;
    };
} // namespace CrayLdr
