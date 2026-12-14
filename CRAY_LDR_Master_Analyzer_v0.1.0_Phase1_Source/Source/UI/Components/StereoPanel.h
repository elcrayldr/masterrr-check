#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"

namespace CrayLdr
{
    class StereoPanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        StereoPanel();
        void setData(const StereoMetrics& m, bool monoCheckActive, ViewMode mode);
        void paint(juce::Graphics& g) override;

    private:
        void drawVectorscope(juce::Graphics& g, juce::Rectangle<float> area);
        void drawCorrelationBar(juce::Graphics& g, juce::Rectangle<float> area, bool compact);

        StereoMetrics metrics;
        bool monoCheck = false;
        ViewMode viewMode = ViewMode::Standard;
    };
} // namespace CrayLdr
