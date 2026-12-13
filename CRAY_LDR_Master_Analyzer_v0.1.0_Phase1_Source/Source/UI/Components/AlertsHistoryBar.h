#pragma once

#include <JuceHeader.h>
#include "../../Core/AnalysisData.h"
#include <functional>
#include <vector>

namespace CrayLdr
{
    class AlertsHistoryBar final : public juce::Component
    {
    public:
        struct Callbacks
        {
            std::function<void()> onHistoryToggled;
        };

        explicit AlertsHistoryBar(Callbacks cb);

        void setData(const std::vector<AlertItem>& alerts, bool historyOpen);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        Callbacks callbacks;
        std::vector<AlertItem> currentAlerts;
        juce::TextButton historyBtn { "HISTORIAL" };
    };
} // namespace CrayLdr
