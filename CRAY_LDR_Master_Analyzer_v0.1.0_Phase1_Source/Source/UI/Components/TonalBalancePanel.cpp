#include "TonalBalancePanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    TonalBalancePanel::TonalBalancePanel()
    {
        setTooltip("Balance tonal de 4 bandas (Graves, Medios, M. Altos, Brillo) frente al rango de referencia.");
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
            g.drawText("BALANCE TONAL", area.removeFromTop(14), juce::Justification::centredLeft);
        }
        else
        {
            CrayLookAndFeel::drawPanelTitle(g, area.removeFromTop(18), "BALANCE TONAL");
            area.removeFromTop(6);

            // Bottom diagnostic banner
            auto banner = area.removeFromBottom(24).toFloat();
            area.removeFromBottom(8);

            const bool hasWarn = metrics.diagnosticBanner.startsWith("REVISAR") || metrics.diagnosticBanner.startsWith("CHECK");
            g.setColour(Palette::surfaceInner);
            g.fillRoundedRectangle(banner, 4.0f);
            g.setColour(hasWarn ? Palette::borderAccent : Palette::border);
            g.drawRoundedRectangle(banner, 4.0f, 1.0f);
            g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
            g.setColour(hasWarn ? Palette::warnRed : Palette::okGreen);
            g.drawText(metrics.diagnosticBanner.empty() ? "SIN DATOS SUFICIENTES" : metrics.diagnosticBanner,
                       banner, juce::Justification::centred);
        }

        const int colW = area.getWidth() / 4;
        for (size_t i = 0; i < 4; ++i)
        {
            const auto& band = metrics.bands[i];
            auto cell = area.removeFromLeft(colW).reduced(isMinimal ? 4 : 6, 0);

            const juce::Colour statusCol = CrayLookAndFeel::severityColour(static_cast<int>(band.status));

            g.setFont(CrayLookAndFeel::makeFont(isMinimal ? 8.5f : 9.5f, true));
            g.setColour(band.status == AlertSeverity::Error ? Palette::warnRed : Palette::textSecondary);
            g.drawText(band.name, cell.removeFromTop(14), juce::Justification::centred);

            // Bottom labels
            auto bottomLabels = cell.removeFromBottom(isMinimal ? 16 : 38);

            const juce::String valStr = (band.deviationDb >= 0.0f ? "+" : "") + juce::String(band.deviationDb, 1) + " dB";
            g.setFont(CrayLookAndFeel::makeFont(isMinimal ? 9.5f : 11.5f, true, true));
            g.setColour(Palette::textPrimary);
            g.drawText(valStr, bottomLabels.removeFromTop(16), juce::Justification::centred);

            if (!isMinimal)
            {
                g.setFont(CrayLookAndFeel::makeFont(8.0f, true));
                g.setColour(Palette::textMuted);
                g.drawText("VS REF", bottomLabels.removeFromTop(11), juce::Justification::centred);
                g.setFont(CrayLookAndFeel::makeFont(8.0f, false, true));
                g.drawText(band.freqRange, bottomLabels, juce::Justification::centred);
            }

            // Vertical gauge with center ref line and target tolerance box
            auto gauge = cell.reduced(isMinimal ? 10 : 12, 4).toFloat();
            g.setColour(Palette::surfaceInner);
            g.fillRoundedRectangle(gauge, 3.0f);
            g.setColour(band.status == AlertSeverity::Error ? Palette::warnRed.withAlpha(0.75f) : Palette::border);
            g.drawRoundedRectangle(gauge, 3.0f, 1.0f);

            const float midY = gauge.getCentreY();
            const float halfH = gauge.getHeight() * 0.5f;

            // Tolerance zone box
            const float tolNorm = juce::jlimit(0.15f, 0.7f, band.toleranceDb / 10.0f);
            g.setColour(Palette::textSecondary.withAlpha(0.10f));
            g.fillRect(gauge.getX() + 1.0f, midY - halfH * tolNorm, gauge.getWidth() - 2.0f, halfH * tolNorm * 2.0f);

            // Deviation fill bar
            if (metrics.hasValidData)
            {
                const float norm = juce::jlimit(-1.0f, 1.0f, band.deviationDb / 10.0f);
                const float barH = std::abs(norm) * (halfH - 2.0f);
                const float by = norm >= 0.0f ? (midY - barH) : midY;
                g.setColour(statusCol.withAlpha(0.88f));
                g.fillRoundedRectangle(gauge.getX() + 4.0f, by, gauge.getWidth() - 8.0f, barH, 1.5f);
            }

            // Center reference line
            g.setColour(Palette::textPrimary.withAlpha(0.75f));
            g.fillRect(gauge.getX(), midY - 0.75f, gauge.getWidth(), 1.5f);
        }
    }
} // namespace CrayLdr
