#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"
#include "../../Core/Presets.h"
#include <functional>

namespace CrayLdr
{
    class LoudnessPanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        LoudnessPanel();
        void setData(const LoudnessMetrics& m, const TargetProfile& target, ViewMode mode);
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& event) override;
        void setResetMeasurementCallback(std::function<void()> callback) { onResetMeasurement = std::move(callback); }

    private:
        LoudnessMetrics metrics;
        TargetProfile activeTarget;
        ViewMode viewMode = ViewMode::Standard;
        std::function<void()> onResetMeasurement;
    };
} // namespace CrayLdr
