#pragma once

#include <JuceHeader.h>
#include "../../Core/SessionState.h"
#include <functional>

namespace CrayLdr
{
    class HeaderBar final : public juce::Component
    {
    public:
        struct Callbacks
        {
            std::function<void(ViewMode)> onViewChanged;
            std::function<void(int)>      onPresetSelected;
            std::function<void(int)>      onPresetStep;
            std::function<void()>         onCaptureClicked;
            std::function<void()>         onLiveClicked;
            std::function<void()>         onMonoToggled;
            std::function<void()>         onReferenceToggled;
            std::function<void()>         onSettingsClicked;
            std::function<void()>         onResetClicked;
        };

        explicit HeaderBar(Callbacks cb);

        void syncFromState(const SessionState& state);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        void configureViewTab(juce::TextButton& btn, const juce::String& text, const juce::String& tip, ViewMode mode);

        Callbacks callbacks;
        ViewMode activeView = ViewMode::Standard;

        juce::TextButton prevPresetBtn { "<" };
        juce::ComboBox   presetBox;
        juce::TextButton nextPresetBtn { ">" };

        juce::TextButton minimalBtn   { "MINIMAL" };
        juce::TextButton standardBtn  { "ESTANDAR" };
        juce::TextButton precisionBtn { "PRECISION" };

        juce::TextButton captureBtn  { "ANALIZAR" };
        juce::TextButton liveBtn     { "EN VIVO" };
        juce::TextButton monoBtn     { "MONO" };
        juce::TextButton refBtn      { "REF" };
        juce::TextButton settingsBtn { "CFG" };
        juce::TextButton resetBtn    { "REINICIAR" };
    };
} // namespace CrayLdr
