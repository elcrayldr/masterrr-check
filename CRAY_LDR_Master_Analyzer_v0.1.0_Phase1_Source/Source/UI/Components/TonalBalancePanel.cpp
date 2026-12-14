#include "TonalBalancePanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    TonalBalancePanel::TonalBalancePanel()
    {
        setTooltip("Muestra RMS por bandas: Graves 20–120 Hz, Medios 120 Hz–2 kHz, Medios-altos 2–7.5 kHz y Brillo 7.5–20 kHz. Son niveles medidos en dBFS, no objetivos universales: para afirmar que una banda sobra y calcular cuántos dB recortar hace falta una curva de referencia fiable.");
    }

    void TonalBalancePanel::setData(const TonalBalanceMetrics& m, ViewMode mode)
    {
        metrics = m;
        viewMode = mode;
        repaint();
    }

    void TonalBalancePanel::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        if (viewMode != ViewMode::Minimal)
            CrayLookAndFeel::drawPanelCard(g, b, false, 6.0f);

        auto area = getLocalBounds().reduced(14, 10);
        const bool isMinimal = (viewMode == ViewMode::Minimal);

        if (isMinimal)
        {
            g.setFont(CrayLookAndFeel::makeFont(10.0f, true));
            g.setColour(Palette::textSecondary);
            g.drawText("NIVELES POR BANDAS", area.removeFromTop(14), juce::Justification::centredLeft);
        }
        else
        {
            CrayLookAndFeel::drawPanelTitle(g, area.removeFromTop(18), "NIVELES POR BANDAS");
            area.removeFromTop(6);

            // Bottom diagnostic banner
            auto banner = area.removeFromBottom(24).toFloat();
            area.removeFromBottom(8);

            const bool hasWarn = metrics.diagnosticBanner.rfind("REVISAR", 0) == 0 || metrics.diagnosticBanner.rfind("CHECK", 0) == 0;
            g.setColour(Palette::surfaceInner);
            g.fillRoundedRectangle(banner, 4.0f);
            g.setColour(hasWarn ? Palette::borderAccent : Palette::border);
            g.drawRoundedRectangle(banner, 4.0f, 1.0f);
            g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
            g.setColour(hasWarn ? Palette::warnRed : (metrics.hasLevelData ? Palette::teal : Palette::textMuted));
            g.drawText(metrics.diagnosticBanner.empty() ? "SIN DATOS SUFICIENTES" : metrics.diagnosticBanner,
                       banner, juce::Justification::centred);
        }

        const int colW = area.getWidth() / 4;
        for (size_t i = 0; i < 4; ++i)
        {
            const auto& band = metrics.bands[i];
            auto cell = area.removeFromLeft(colW).reduced(isMinimal ? 4 : 6, 0);

            g.setFont(CrayLookAndFeel::makeFont(isMinimal ? 8.5f : 9.5f, true));
            g.setColour(band.status == AlertSeverity::Error ? Palette::warnRed : Palette::textSecondary);
            g.drawText(band.name, cell.removeFromTop(14), juce::Justification::centred);

            // Bottom labels
            auto bottomLabels = cell.removeFromBottom(isMinimal ? 16 : 38);

            const juce::String valStr = metrics.hasLevelData ? juce::String(band.levelDbfs, 1) + " dBFS" : "--.- dBFS";
            g.setFont(CrayLookAndFeel::makeFont(isMinimal ? 9.5f : 11.5f, true, true));
            g.setColour(Palette::textPrimary);
            g.drawText(valStr, bottomLabels.removeFromTop(16), juce::Justification::centred);

            if (!isMinimal)
            {
                g.setFont(CrayLookAndFeel::makeFont(8.0f, true));
                g.setColour(Palette::textMuted);
                g.drawText(metrics.hasLevelData ? "RMS BAND" : "SIN DATOS", bottomLabels.removeFromTop(11), juce::Justification::centred);
                g.setFont(CrayLookAndFeel::makeFont(8.0f, false, true));
                g.drawText(band.freqRange, bottomLabels, juce::Justification::centred);
            }

            // Vertical gauge showing measured band RMS from -80 to 0 dBFS
            auto gauge = cell.reduced(isMinimal ? 10 : 12, 4).toFloat();
            g.setColour(Palette::surfaceInner);
            g.fillRoundedRectangle(gauge, 3.0f);
            g.setColour(band.status == AlertSeverity::Error ? Palette::warnRed.withAlpha(0.75f) : Palette::border);
            g.drawRoundedRectangle(gauge, 3.0f, 1.0f);

            const float midY = gauge.getCentreY();
            if (metrics.hasLevelData)
            {
                const float norm = juce::jlimit(0.0f, 1.0f, (band.levelDbfs + 80.0f) / 80.0f);
                const float barH = norm * (gauge.getHeight() - 4.0f);
                const float by = gauge.getBottom() - 2.0f - barH;
                g.setColour(Palette::teal.withAlpha(0.88f));
                g.fillRoundedRectangle(gauge.getX() + 4.0f, by, gauge.getWidth() - 8.0f, barH, 1.5f);
            }
            else
            {
                g.setColour(Palette::separator);
                g.fillRect(gauge.getX(), midY - 0.75f, gauge.getWidth(), 1.5f);
            }
        }
    }
} // namespace CrayLdr
