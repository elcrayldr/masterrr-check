#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/Theme/CrayTheme.h"
#include "UI/Components/HeaderBar.h"
#include "UI/Components/LoudnessPanel.h"
#include "UI/Components/PeaksPanel.h"
#include "UI/Components/StereoPanel.h"
#include "UI/Components/TonalBalancePanel.h"
#include "UI/Components/SpectrumPanel.h"
#include "UI/Components/AlertsHistoryBar.h"
#include "UI/Components/SettingsOverlay.h"
#include "UI/Components/DiagnosticGuidePanel.h"

namespace CrayLdr
{
    class CrayLdrMasterAnalyzerEditor final : public juce::AudioProcessorEditor,
                                              private juce::Timer
    {
    public:
        explicit CrayLdrMasterAnalyzerEditor(CrayLdrMasterAnalyzerProcessor& processorRef);
        ~CrayLdrMasterAnalyzerEditor() override;

        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        void timerCallback() override;
        void applyViewMode(ViewMode mode, bool resizeWindow);
        void syncAllComponents();

        CrayLdrMasterAnalyzerProcessor& processor;
        CrayLookAndFeel lookAndFeel;
        juce::TooltipWindow tooltipWindow { this, 500 };

        HeaderBar         headerBar;
        LoudnessPanel     loudnessPanel;
        PeaksPanel        peaksPanel;
        StereoPanel       stereoPanel;
        TonalBalancePanel tonalPanel;
        SpectrumPanel     spectrumPanel;
        AlertsHistoryBar  alertsBar;
        DiagnosticGuidePanel guidePanel;
        SettingsOverlay   settingsOverlay;

        AnalysisSnapshot heldSnapshot;
        bool hasHeldSnapshot = false;

        juce::Rectangle<int> historyDrawerBounds;
        double lastTickTime = 0.0;
        double historyAccumulator = 0.0;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CrayLdrMasterAnalyzerEditor)
    };
} // namespace CrayLdr
