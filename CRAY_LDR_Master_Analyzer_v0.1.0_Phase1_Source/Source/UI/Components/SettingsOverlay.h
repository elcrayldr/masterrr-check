#pragma once

#include <JuceHeader.h>
#include "../../Core/SessionState.h"
#include <functional>

namespace CrayLdr
{
    class SettingsOverlay final : public juce::Component
    {
    public:
        struct Callbacks
        {
            std::function<void()> onTargetEdited;
            std::function<void()> onCloseRequested;
        };

        explicit SettingsOverlay(Callbacks cb);

        void syncFromState(const SessionState& state, SessionState* editableState);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        Callbacks callbacks;
        SessionState* boundState = nullptr;

        juce::Label titleLabel;
        juce::TextButton closeBtn { "CERRAR" };

        juce::Label targetLufsLabel;
        juce::Slider targetLufsSlider;

        juce::Label tolLabel;
        juce::Slider tolSlider;

        juce::Label tpLimitLabel;
        juce::Slider tpLimitSlider;

        juce::ToggleButton warnLufsBtn  { "Aviso loudness fuera de objetivo" };
        juce::ToggleButton warnTpBtn    { "Aviso True Peak excedido" };
        juce::ToggleButton warnClipBtn  { "Aviso de clipping" };
        juce::ToggleButton warnToneBtn  { "Aviso balance tonal fuera de rango" };
        juce::ToggleButton warnCorrBtn  { "Aviso correlacion baja" };
        juce::ToggleButton warnMonoBtn  { "Aviso riesgo compatibilidad mono" };
    };
} // namespace CrayLdr
