#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"
#include "../../Core/Presets.h"

namespace CrayLdr
{
    class PeaksPanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        PeaksPanel();
        void setData(const PeakMetrics& m, const TargetProfile& target, ViewMode mode);
        void paint(juce::Graphics& g) override;

    private:
        void drawVerticalMeter(juce::Graphics& g, juce::Rectangle<int> bounds,
                               const juce::String& chLabel, float levelDb, float holdDb, float limitDb);

        PeakMetrics metrics;
        TargetProfile activeTarget;
        ViewMode viewMode = ViewMode::Standard;
    };
} // namespace CrayLdr
