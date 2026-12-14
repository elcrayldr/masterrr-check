#include "LoudnessPanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    LoudnessPanel::LoudnessPanel()
    {
        setTooltip("Pulsa directamente el número grande de LUFS I para reiniciar la medición y realizar una nueva estimación. Reproduce el tema completo; al detener la reproducción, la última lectura queda como resultado. LUFS S (3 s) y LUFS M (400 ms) muestran la sección actual.");
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void LoudnessPanel::setData(const LoudnessMetrics& m, const TargetProfile& target, ViewMode mode)
    {
        metrics = m;
        activeTarget = target;
        viewMode = mode;
        repaint();
    }

    void LoudnessPanel::mouseDown(const juce::MouseEvent& event)\n    {\n        const bool primaryReadoutHit = viewMode == ViewMode::Minimal\n            ? (event.x >= 12 && event.x < static_cast<int>(getWidth() * 0.56f) && event.y >= 18 && event.y < 76)\n            : (event.x >= 12 && event.x < 154 && event.y >= 22 && event.y < 94);\n        if (primaryReadoutHit && onResetMeasurement)\n            onResetMeasurement();\n    }\n\n    void LoudnessPanel::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        if (viewMode != ViewMode::Minimal)
            CrayLookAndFeel::drawPanelCard(g, b, false, 6.0f);

        auto area = getLocalBounds().reduced(14, 10);

        const float integratedDiff = metrics.integratedLufs - activeTarget.targetLufs;
        juce::Colour lufsColour = Palette::textMuted;
        juce::String stateText = "SIN DATOS";
        if (metrics.hasValidData || metrics.hasIntegratedLufsData)
        {
            if (std::abs(integratedDiff) <= activeTarget.lufsToleranceLu)
            {
                lufsColour = Palette::okGreen;
                stateText = "EN RANGO";
            }
            else if (integratedDiff < -activeTarget.lufsToleranceLu)
            {
                lufsColour = Palette::amber;
                stateText = "BAJO";
            }
            else
            {
                lufsColour = Palette::warnRed;
                stateText = "ALTO";
            }
        }

        if (viewMode == ViewMode::Minimal)
        {
            g.setFont(CrayLookAndFeel::makeFont(10.0f, true));
            g.setColour(Palette::textSecondary);
            g.drawText("LOUDNESS", area.removeFromTop(16), juce::Justification::centredLeft);

            auto row = area.reduced(0, 2);
            auto left = row.removeFromLeft(static_cast<int>(row.getWidth() * 0.56f));
            g.setFont(CrayLookAndFeel::makeFont(34.0f, true, true));
            g.setColour(lufsColour);
            g.drawText((metrics.hasValidData || metrics.hasIntegratedLufsData) ? juce::String(metrics.integratedLufs, 1) : "--.-",
                       left.removeFromTop(38), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.5f, false));
            g.setColour(Palette::textSecondary);
            g.drawText("LUFS I · OBJETIVO FINAL", left, juce::Justification::topLeft);

            g.setFont(CrayLookAndFeel::makeFont(22.0f, true, true));
            g.setColour(Palette::textPrimary);
            g.drawText((metrics.hasValidData || metrics.hasShortTermLufsData) ? juce::String(metrics.shortTermLufs, 1) : "--.-",
                       row.removeFromTop(28), juce::Justification::centredRight);
            g.setFont(CrayLookAndFeel::makeFont(9.5f, false));
            g.setColour(Palette::textSecondary);
            g.drawText("LUFS S · 3 s", row, juce::Justification::topRight);
            return;
        }

        // Standard / Precision layout
        CrayLookAndFeel::drawPanelTitle(g, area.removeFromTop(18), "LOUDNESS / DINAMICA");
        area.removeFromTop(6);

        // Primary readout: LUFS Integrated (highest prominence per spec)
        auto topRow = area.removeFromTop(52);
        g.setFont(CrayLookAndFeel::makeFont(40.0f, true, true));
        g.setColour(lufsColour);
        const juce::String intStr = (metrics.hasValidData || metrics.hasIntegratedLufsData) ? juce::String(metrics.integratedLufs, 1) : "--.-";
        g.drawText(intStr, topRow.removeFromLeft(138), juce::Justification::centredLeft);

        auto unitCol = topRow.reduced(2, 6);
        g.setFont(CrayLookAndFeel::makeFont(12.0f, true));
        g.setColour(Palette::textPrimary);
        g.drawText("LUFS I", unitCol.removeFromTop(18), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, false));
        g.setColour(Palette::textSecondary);
        g.drawText("INTEGRATED", unitCol, juce::Justification::centredLeft);

        // Secondary readouts: Short Term & Momentary
        auto secRow = area.removeFromTop(24);
        g.setFont(CrayLookAndFeel::makeFont(15.0f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText((metrics.hasValidData || metrics.hasShortTermLufsData) ? juce::String(metrics.shortTermLufs, 1) : "--.-",
                   secRow.removeFromLeft(58), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("LUFS S", secRow.removeFromLeft(58), juce::Justification::centredLeft);

        g.setFont(CrayLookAndFeel::makeFont(15.0f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText((metrics.hasValidData || metrics.hasMomentaryLufsData) ? juce::String(metrics.momentaryLufs, 1) : "--.-",
                   secRow.removeFromLeft(58), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("LUFS M", secRow, juce::Justification::centredLeft);

        area.removeFromTop(8);

        // Target & tolerance bar
        auto metaRow = area.removeFromTop(22);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("META", metaRow.removeFromLeft(40), juce::Justification::centredLeft);

        auto tBox = metaRow.removeFromLeft(54).reduced(0, 2);
        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(tBox.toFloat(), 3.0f);
        g.setColour(Palette::border);
        g.drawRoundedRectangle(tBox.toFloat(), 3.0f, 1.0f);
        g.setFont(CrayLookAndFeel::makeFont(10.0f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText(juce::String(activeTarget.targetLufs, 1), tBox, juce::Justification::centred);

        metaRow.removeFromLeft(6);
        auto tolBox = metaRow.removeFromLeft(48).reduced(0, 2);
        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(tolBox.toFloat(), 3.0f);
        g.setColour(Palette::border);
        g.drawRoundedRectangle(tolBox.toFloat(), 3.0f, 1.0f);
        g.drawText("±" + juce::String(activeTarget.lufsToleranceLu, 1), tolBox, juce::Justification::centred);

        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(lufsColour);
        g.drawText(stateText, metaRow, juce::Justification::centredRight);

        area.removeFromTop(6);

        // Scale gauge (-22 .. -2 LUFS) with target bracket
        auto scaleArea = area.removeFromTop(26);
        const float barY = static_cast<float>(scaleArea.getY() + 14);
        const float barX = static_cast<float>(scaleArea.getX());
        const float barW = static_cast<float>(scaleArea.getWidth());

        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(barX, barY, barW, 6.0f, 3.0f);

        auto mapLufs = [&](float v) -> float
        {
            const float norm = juce::jlimit(0.0f, 1.0f, (v + 22.0f) / 20.0f);
            return barX + norm * barW;
        };

        const float tLeft = mapLufs(activeTarget.targetLufs - activeTarget.lufsToleranceLu);
        const float tRight = mapLufs(activeTarget.targetLufs + activeTarget.lufsToleranceLu);
        g.setColour(Palette::brandRed.withAlpha(0.28f));
        g.fillRect(tLeft, barY - 2.0f, std::max(4.0f, tRight - tLeft), 10.0f);
        g.setColour(Palette::brandRed);
        g.drawRect(tLeft, barY - 2.0f, std::max(4.0f, tRight - tLeft), 10.0f, 1.0f);

        if (metrics.hasValidData || metrics.hasIntegratedLufsData)
        {
            const float markerX = mapLufs(metrics.integratedLufs);
            g.setColour(lufsColour);
            g.fillRect(markerX - 1.5f, barY - 4.0f, 3.0f, 14.0f);
        }

        g.setFont(CrayLookAndFeel::makeFont(8.5f, false, true));
        g.setColour(Palette::textMuted);
        for (int tick : { -18, -14, -10, -6, -2 })
        {
            const float tx = mapLufs(static_cast<float>(tick));
            g.drawText(juce::String(tick), static_cast<int>(tx - 14), scaleArea.getY(), 28, 12,
                       juce::Justification::centred);
        }

        area.removeFromTop(10);
        g.setColour(Palette::separator);
        g.fillRect(area.removeFromTop(1));
        area.removeFromTop(8);

        // Dynamics row: LRA, Crest Factor, RMS, PSR
        auto dynRow1 = area.removeFromTop(20);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("LRA", dynRow1.removeFromLeft(36), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(10.5f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText(metrics.hasLraData ? juce::String(metrics.loudnessRangeLu, 1) + " LU" : "--.- LU", dynRow1.removeFromLeft(70), juce::Justification::centredLeft);

        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("CREST", dynRow1.removeFromLeft(44), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(10.5f, true, true));
        g.setColour(Palette::cyan);
        g.drawText(metrics.hasCrestFactorData ? juce::String(metrics.crestFactorDb, 1) + " dB" : "--.- dB", dynRow1, juce::Justification::centredRight);

        auto dynRow2 = area.removeFromTop(20);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("PSR", dynRow2.removeFromLeft(36), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(10.5f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText(metrics.hasPsrData ? juce::String(metrics.psrDb, 1) + " dB" : "--.- dB", dynRow2.removeFromLeft(70), juce::Justification::centredLeft);

        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("RMS", dynRow2.removeFromLeft(36), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(10.5f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText((metrics.hasValidData || metrics.hasRmsData) ? juce::String(metrics.rmsDb, 1) + " dB" : "--.- dB", dynRow2, juce::Justification::centredRight);

        // PSR horizontal bar
        if (area.getHeight() >= 10)
        {
            auto psrBar = area.removeFromTop(6).toFloat();
            g.setColour(Palette::surfaceInner);
            g.fillRoundedRectangle(psrBar, 3.0f);
            const float norm = metrics.hasPsrData ? juce::jlimit(0.0f, 1.0f, metrics.psrDb / 20.0f) : 0.0f;
            g.setColour(Palette::brandRed.withAlpha(0.85f));
            g.fillRoundedRectangle(psrBar.withWidth(psrBar.getWidth() * norm), 3.0f);
        }
    }
} // namespace CrayLdr
