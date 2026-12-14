#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"

namespace CrayLdr
{
    class TonalBalancePanel final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        TonalBalancePanel();
        void setData(const TonalBalanceMetrics& m, ViewMode mode);
        void paint(juce::Graphics& g) override;

    private:
        TonalBalanceMetrics metrics;
        ViewMode viewMode = ViewMode::Standard;
    };
} // namespace CrayLdr
