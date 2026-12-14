#include "HeaderBar.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    HeaderBar::HeaderBar(Callbacks cb) : callbacks(std::move(cb))
    {
        prevPresetBtn.setTooltip("Preset anterior");
        prevPresetBtn.onClick = [this] { if (callbacks.onPresetStep) callbacks.onPresetStep(-1); };
        addAndMakeVisible(prevPresetBtn);

        presetBox.setTooltip("Selecciona el objetivo de loudness y True Peak. LUFS integrado se compara con la meta; no es una norma universal.");
        const auto& profiles = Presets::getFactoryProfiles();
        for (size_t i = 0; i < profiles.size(); ++i)
            presetBox.addItem("PRESET: " + juce::String(profiles[i].name), static_cast<int>(i) + 1);
        presetBox.onChange = [this]
        {
            if (callbacks.onPresetSelected)
                callbacks.onPresetSelected(presetBox.getSelectedId() - 1);
        };
        addAndMakeVisible(presetBox);

        nextPresetBtn.setTooltip("Siguiente preset");
        nextPresetBtn.onClick = [this] { if (callbacks.onPresetStep) callbacks.onPresetStep(1); };
        addAndMakeVisible(nextPresetBtn);

        configureViewTab(minimalBtn,   "MINIMAL",   "Vista compacta para supervisión rápida de niveles.", ViewMode::Minimal);
        configureViewTab(standardBtn,  "ESTÁNDAR",  "Vista principal: loudness, picos, estéreo y bandas.", ViewMode::Standard);
        configureViewTab(precisionBtn, "PRECISIÓN", "Vista completa con espectro FFT, modos L/R y M/S y congelación.", ViewMode::Precision);

        captureBtn.setTooltip("Captura una nueva estimación y congela todos los valores. Para LUFS I y pico máximo, reproduce el tema completo desde el inicio y pulsa al terminar; cada pulsación sustituye la captura anterior.");
        captureBtn.onClick = [this] { if (callbacks.onCaptureClicked) callbacks.onCaptureClicked(); };
        addAndMakeVisible(captureBtn);

        liveBtn.setTooltip("Vuelve a mostrar las mediciones en directo, sin congelar.");
        liveBtn.onClick = [this] { if (callbacks.onLiveClicked) callbacks.onLiveClicked(); };
        addAndMakeVisible(liveBtn);

        monoBtn.setClickingTogglesState(true);
        monoBtn.setTooltip("Activa la comprobación de compatibilidad mono y ayuda a detectar cancelaciones.");
        monoBtn.onClick = [this] { if (callbacks.onMonoToggled) callbacks.onMonoToggled(); };
        addAndMakeVisible(monoBtn);

        refBtn.setClickingTogglesState(true);
        refBtn.setEnabled(false);
        refBtn.setTooltip("No disponible: todavía no hay una curva de referencia cargada.");
        addAndMakeVisible(refBtn);

        settingsBtn.setTooltip("Configura objetivo LUFS integrado, límite True Peak, tolerancias y avisos.");
        settingsBtn.onClick = [this] { if (callbacks.onSettingsClicked) callbacks.onSettingsClicked(); };
        addAndMakeVisible(settingsBtn);

        resetBtn.setTooltip("Antes de analizar otro tema, reinicia loudness integrado, picos retenidos y el historial de la sesión.");
        resetBtn.onClick = [this] { if (callbacks.onResetClicked) callbacks.onResetClicked(); };
        addAndMakeVisible(resetBtn);
    }

    void HeaderBar::configureViewTab(juce::TextButton& btn, const juce::String& text,
                                     const juce::String& tip, ViewMode mode)
    {
        btn.setButtonText(text);
        btn.setTooltip(tip);
        btn.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        btn.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
        btn.onClick = [this, mode]
        {
            if (callbacks.onViewChanged)
                callbacks.onViewChanged(mode);
        };
        addAndMakeVisible(btn);
    }

    void HeaderBar::syncFromState(const SessionState& state)
    {
        activeView = state.getViewMode();

        presetBox.setSelectedId(state.getPresetIndex() + 1, juce::dontSendNotification);
        minimalBtn.setToggleState(activeView == ViewMode::Minimal, juce::dontSendNotification);
        standardBtn.setToggleState(activeView == ViewMode::Standard, juce::dontSendNotification);
        precisionBtn.setToggleState(activeView == ViewMode::Precision, juce::dontSendNotification);

        captureBtn.setToggleState(state.isHoldEnabled(), juce::dontSendNotification);
        liveBtn.setToggleState(!state.isHoldEnabled(), juce::dontSendNotification);
        monoBtn.setToggleState(state.isMonoCheckEnabled(), juce::dontSendNotification);
        refBtn.setToggleState(false, juce::dontSendNotification);
        settingsBtn.setToggleState(state.isSettingsOpen(), juce::dontSendNotification);
        repaint();
    }

    void HeaderBar::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        g.setColour(Palette::panelPrimary);
        g.fillRoundedRectangle(b, 6.0f);
        g.setColour(Palette::border.withAlpha(0.75f));
        g.drawRoundedRectangle(b.reduced(0.5f), 6.0f, 1.0f);

        // Brand wordmark: CRAY (red) LDR (white) | MASTER ANALYZER
        const int y = 0;
        const int h = getHeight();
        g.setFont(CrayLookAndFeel::makeFont(16.0f, true, false));
        g.setColour(Palette::brandRed);
        g.drawText("CRAY", 16, y, 48, h, juce::Justification::centredLeft, false);
        g.setColour(Palette::textPrimary);
        g.drawText("LDR", 64, y, 36, h, juce::Justification::centredLeft, false);

        g.setColour(Palette::brandRed.withAlpha(0.85f));
        g.fillRect(108, 12, 2, h - 24);

        g.setFont(CrayLookAndFeel::makeFont(12.5f, true, false));
        g.setColour(Palette::textPrimary);
        g.drawText("MASTER ANALYZER", 120, y, 160, h, juce::Justification::centredLeft, false);

        // Active red underline indicator below selected view tab
        juce::Rectangle<int> activeRect;
        if (activeView == ViewMode::Minimal)        activeRect = minimalBtn.getBounds();
        else if (activeView == ViewMode::Standard)  activeRect = standardBtn.getBounds();
        else                                        activeRect = precisionBtn.getBounds();

        g.setColour(Palette::brandRed);
        g.fillRect(activeRect.getX() + 10, activeRect.getBottom() - 2, activeRect.getWidth() - 20, 2);
    }

    void HeaderBar::resized()
    {
        const int h = getHeight();
        const int cy = (h - 26) / 2;

        // Right controls group
        int rx = getWidth() - 12;
        resetBtn.setBounds(rx - 78, cy, 78, 26); rx -= 84;
        settingsBtn.setBounds(rx - 40, cy, 40, 26); rx -= 46;
        refBtn.setBounds(rx - 42, cy, 42, 26); rx -= 48;
        monoBtn.setBounds(rx - 52, cy, 52, 26); rx -= 58;
        liveBtn.setBounds(rx - 64, cy, 64, 26); rx -= 70;
        captureBtn.setBounds(rx - 82, cy, 82, 26); rx -= 88;

        // View tabs
        const int tabW = 78;
        precisionBtn.setBounds(rx - tabW, cy, tabW, 26); rx -= tabW + 4;
        standardBtn.setBounds(rx - tabW, cy, tabW, 26);  rx -= tabW + 4;
        minimalBtn.setBounds(rx - tabW, cy, tabW, 26);   rx -= tabW + 18;

        // Preset selector centered between brand and tabs
        const int leftEdge = 336;
        const int avail = std::max(140, rx - leftEdge);
        const int presetTotal = std::min(280, avail);
        const int px = leftEdge + (avail - presetTotal) / 2;

        prevPresetBtn.setBounds(px, cy, 24, 26);
        presetBox.setBounds(px + 28, cy, presetTotal - 56, 26);
        nextPresetBtn.setBounds(px + presetTotal - 24, cy, 24, 26);
    }
} // namespace CrayLdr
