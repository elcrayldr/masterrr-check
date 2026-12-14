#include "DiagnosticGuidePanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    DiagnosticGuidePanel::DiagnosticGuidePanel()
    {
        setTooltip("Guía de diagnóstico: compara el loudness integrado y el True Peak con el objetivo seleccionado. Los niveles RMS por banda son mediciones; para declarar exceso tonal hace falta una curva de referencia.");
    }

    void DiagnosticGuidePanel::setData(const AnalysisSnapshot& snapshot, const TargetProfile& target, bool frozen)
    {
        data = snapshot;
        activeTarget = target;
        isFrozen = frozen;
        repaint();
    }

    void DiagnosticGuidePanel::paint(juce::Graphics& g)
    {
        auto bounds = getLocalBounds().toFloat();
        CrayLookAndFeel::drawPanelCard(g, bounds, false, 6.0f);
        auto area = getLocalBounds().reduced(12, 7);

        auto title = area.removeFromTop(16);
        CrayLookAndFeel::drawPanelTitle(g, title, "GUIA DE MASTERING");
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(isFrozen ? Palette::cyan : Palette::textMuted);
        g.drawText(isFrozen ? "ESTIMACION CAPTURADA" : "LECTURA EN DIRECTO", title, juce::Justification::centredRight);

        area.removeFromTop(4);
        const int colGap = 12;
        const int colW = (area.getWidth() - colGap * 2) / 3;
        auto loudCol = area.removeFromLeft(colW);
        area.removeFromLeft(colGap);
        auto peakCol = area.removeFromLeft(colW);
        area.removeFromLeft(colGap);
        auto bandCol = area;

        const auto drawHeading = [&](juce::Rectangle<int> r, const juce::String& heading, juce::Colour colour)
        {
            g.setFont(CrayLookAndFeel::makeFont(9.0f, true));
            g.setColour(colour);
            g.drawText(heading, r.removeFromTop(13), juce::Justification::centredLeft);
            return r;
        };

        loudCol = drawHeading(loudCol, "LOUDNESS FINAL", Palette::textSecondary);
        peakCol = drawHeading(peakCol, "TRUE PEAK EST. 4x", Palette::textSecondary);
        bandCol = drawHeading(bandCol, "BALANCE TONAL", Palette::textSecondary);

        g.setFont(CrayLookAndFeel::makeFont(11.0f, true, true));
        if (data.loudness.hasIntegratedLufsData)
        {
            const float delta = data.loudness.integratedLufs - activeTarget.targetLufs;
            const bool inRange = std::abs(delta) <= activeTarget.lufsToleranceLu;
            g.setColour(inRange ? Palette::okGreen : (delta > 0.0f ? Palette::warnRed : Palette::amber));
            g.drawText("LUFS I " + juce::String(data.loudness.integratedLufs, 1)
                       + " / META " + juce::String(activeTarget.targetLufs, 1),
                       loudCol.removeFromTop(16), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
            g.setColour(inRange ? Palette::okGreen : Palette::textPrimary);
            const juce::String recommendation = inRange ? "CORRECTO · dentro de tolerancia"
                : (delta > 0.0f ? "BAJAR aprox. " : "SUBIR aprox. ")
                    + juce::String(std::abs(delta), 1) + " dB de ganancia";
            g.drawText(recommendation, loudCol, juce::Justification::centredLeft, true);
        }
        else
        {
            g.setColour(Palette::textMuted);
            g.drawText("LUFS I: --.-", loudCol.removeFromTop(16), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
            g.drawText("Reproduce el tema completo para medir el integrado.", loudCol, juce::Justification::centredLeft, true);
        }

        g.setFont(CrayLookAndFeel::makeFont(11.0f, true, true));
        if (data.peaks.hasTruePeakData)
        {
            const float measuredTruePeak = data.peaks.truePeakHoldMax;
            const float over = measuredTruePeak - activeTarget.truePeakLimitDb;
            const bool inRange = over <= 0.0f;
            g.setColour(inRange ? Palette::okGreen : Palette::warnRed);
            g.drawText(juce::String(measuredTruePeak, 1) + " dBTP / LIMITE "
                       + juce::String(activeTarget.truePeakLimitDb, 1),
                       peakCol.removeFromTop(16), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
            g.setColour(inRange ? Palette::okGreen : Palette::warnRed);
            g.drawText(inRange ? "CORRECTO · margen " + juce::String(-over, 1) + " dB"
                               : "REDUCIR techo al menos " + juce::String(over, 1) + " dB",
                       peakCol, juce::Justification::centredLeft, true);
        }
        else
        {
            g.setColour(Palette::textMuted);
            g.drawText("TRUE PEAK: --.- dBTP", peakCol.removeFromTop(16), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
            g.drawText("Esperando señal.", peakCol, juce::Justification::centredLeft);
        }

        g.setFont(CrayLookAndFeel::makeFont(10.0f, true, true));
        g.setColour(data.tonal.hasLevelData ? Palette::textPrimary : Palette::textMuted);
        const juce::String bandValues = data.tonal.hasLevelData
            ? "G " + juce::String(data.tonal.bands[0].levelDbfs, 1)
                + "  M " + juce::String(data.tonal.bands[1].levelDbfs, 1)
                + "  MA " + juce::String(data.tonal.bands[2].levelDbfs, 1)
                + "  B " + juce::String(data.tonal.bands[3].levelDbfs, 1) + " dBFS"
            : "Sin medición por bandas";
        g.drawText(bandValues, bandCol.removeFromTop(16), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
        g.setColour(Palette::amber);
        g.drawText(data.tonal.hasLevelData
            ? "MEDIDO · falta curva de referencia para cuantificar cortes."
            : "Esperando análisis espectral.", bandCol, juce::Justification::centredLeft, true);
    }
} // namespace CrayLdr
