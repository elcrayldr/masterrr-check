#include "SettingsOverlay.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    SettingsOverlay::SettingsOverlay(Callbacks cb) : callbacks(std::move(cb))
    {
        titleLabel.setText("CONFIGURACIÓN DE OBJETIVOS Y AVISOS", juce::dontSendNotification);
        titleLabel.setFont(CrayLookAndFeel::makeFont(12.0f, true));
        titleLabel.setColour(juce::Label::textColourId, Palette::textPrimary);
        addAndMakeVisible(titleLabel);

        closeBtn.onClick = [this] { if (callbacks.onCloseRequested) callbacks.onCloseRequested(); };
        addAndMakeVisible(closeBtn);

        auto setupSlider = [this](juce::Label& lbl, const juce::String& text, juce::Slider& s,
                                  double lo, double hi, double step, const juce::String& suffix)
        {
            lbl.setText(text, juce::dontSendNotification);
            lbl.setFont(CrayLookAndFeel::makeFont(10.0f, true));
            lbl.setColour(juce::Label::textColourId, Palette::textSecondary);
            addAndMakeVisible(lbl);

            s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 68, 22);
            s.setRange(lo, hi, step);
            s.setTextValueSuffix(suffix);
            s.onValueChange = [this]
            {
                if (!boundState) return;
                auto& t = boundState->getMutableTarget();
                t.targetLufs      = static_cast<float>(targetLufsSlider.getValue());
                t.lufsToleranceLu = static_cast<float>(tolSlider.getValue());
                t.truePeakLimitDb = static_cast<float>(tpLimitSlider.getValue());
                if (callbacks.onTargetEdited) callbacks.onTargetEdited();
            };
            addAndMakeVisible(s);
        };

        setupSlider(targetLufsLabel, "META LUFS I", targetLufsSlider, -24.0, -4.0, 0.5, " LUFS");
        setupSlider(tolLabel,        "TOLERANCIA",    tolSlider,         0.2,  3.0, 0.1, " LU");
        setupSlider(tpLimitLabel,    "LIMITE TRUE PEAK", tpLimitSlider, -3.0,  0.0, 0.1, " dBTP");
        targetLufsSlider.setTooltip("Meta de loudness integrado del tema completo (LUFS I). Short-Term y Momentary no se comparan con esta meta.");
        tolSlider.setTooltip("Margen permitido alrededor de la meta LUFS I.");
        tpLimitSlider.setTooltip("Techo máximo de True Peak estimado. El valor final debe conservar margen para la codificación.");


        auto setupToggle = [this](juce::ToggleButton& tb)
        {
            tb.onClick = [this]
            {
                if (!boundState) return;
                auto& a = boundState->getAlertSettings();
                a.warnLoudnessOutOfRange = warnLufsBtn.getToggleState();
                a.warnTruePeakExceeded   = warnTpBtn.getToggleState();
                a.warnClipping           = warnClipBtn.getToggleState();
                a.warnTonalOutOfRange    = warnToneBtn.getToggleState();
                a.warnCorrelationIssues  = warnCorrBtn.getToggleState();
                a.warnMonoRisk           = warnMonoBtn.getToggleState();
                if (callbacks.onTargetEdited) callbacks.onTargetEdited();
            };
            addAndMakeVisible(tb);
        };

        setupToggle(warnLufsBtn);
        setupToggle(warnTpBtn);
        setupToggle(warnClipBtn);
        warnToneBtn.setButtonText("Aviso tonal (sin referencia)");
        warnToneBtn.setEnabled(false);
        warnToneBtn.setTooltip("No disponible: falta una curva tonal de referencia.");
        setupToggle(warnToneBtn);
        setupToggle(warnCorrBtn);
        setupToggle(warnMonoBtn);
    }

    void SettingsOverlay::syncFromState(const SessionState& state, SessionState* editableState)
    {
        boundState = editableState;
        const auto& t = state.getActiveTarget();
        targetLufsSlider.setValue(t.targetLufs, juce::dontSendNotification);
        tolSlider.setValue(t.lufsToleranceLu, juce::dontSendNotification);
        tpLimitSlider.setValue(t.truePeakLimitDb, juce::dontSendNotification);

        const auto& a = state.getAlertSettings();
        warnLufsBtn.setToggleState(a.warnLoudnessOutOfRange, juce::dontSendNotification);
        warnTpBtn.setToggleState(a.warnTruePeakExceeded, juce::dontSendNotification);
        warnClipBtn.setToggleState(a.warnClipping, juce::dontSendNotification);
        warnToneBtn.setToggleState(false, juce::dontSendNotification);
        warnCorrBtn.setToggleState(a.warnCorrelationIssues, juce::dontSendNotification);
        warnMonoBtn.setToggleState(a.warnMonoRisk, juce::dontSendNotification);
    }

    void SettingsOverlay::paint(juce::Graphics& g)
    {
        g.fillAll(Palette::bgGeneral.withAlpha(0.72f));
        auto card = getLocalBounds().withSizeKeepingCentre(460, 340).toFloat();
        CrayLookAndFeel::drawPanelCard(g, card, true, 8.0f);
    }

    void SettingsOverlay::resized()
    {
        auto card = getLocalBounds().withSizeKeepingCentre(460, 340).reduced(20);
        auto top = card.removeFromTop(28);
        closeBtn.setBounds(top.removeFromRight(72));
        titleLabel.setBounds(top);

        card.removeFromTop(14);
        auto placeRow = [&](juce::Label& l, juce::Slider& s)
        {
            auto r = card.removeFromTop(28);
            l.setBounds(r.removeFromLeft(130));
            s.setBounds(r);
            card.removeFromTop(8);
        };
        placeRow(targetLufsLabel, targetLufsSlider);
        placeRow(tolLabel, tolSlider);
        placeRow(tpLimitLabel, tpLimitSlider);

        card.removeFromTop(8);
        warnLufsBtn.setBounds(card.removeFromTop(24));
        warnTpBtn.setBounds(card.removeFromTop(24));
        warnClipBtn.setBounds(card.removeFromTop(24));
        warnToneBtn.setBounds(card.removeFromTop(24));
        warnCorrBtn.setBounds(card.removeFromTop(24));
        warnMonoBtn.setBounds(card.removeFromTop(24));
    }
} // namespace CrayLdr
