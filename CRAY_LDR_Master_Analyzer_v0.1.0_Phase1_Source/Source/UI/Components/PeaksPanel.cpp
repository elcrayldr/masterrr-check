#include "PeaksPanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    PeaksPanel::PeaksPanel()
    {
        setTooltip("Sample Peak mide el máximo de las muestras digitales (dBFS). True Peak estima los picos entre muestras (dBTP), que pueden provocar clipping al convertir o codificar. Compara True Peak con el límite del preset; CLIPS cuenta eventos de clipping detectados.");
    }

    void PeaksPanel::setData(const PeakMetrics& m, const TargetProfile& target, ViewMode mode)
    {
        metrics = m;
        activeTarget = target;
        viewMode = mode;
        repaint();
    }

    void PeaksPanel::drawVerticalMeter(juce::Graphics& g, juce::Rectangle<int> bounds,
                                       const juce::String& chLabel, float levelDb, float holdDb, float limitDb)
    {
        auto labelArea = bounds.removeFromBottom(16);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true, true));
        g.setColour(Palette::textSecondary);
        g.drawText(chLabel, labelArea, juce::Justification::centred);

        auto meter = bounds.toFloat().reduced(2.0f, 0.0f);
        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(meter, 3.0f);
        g.setColour(Palette::separator);
        g.drawRoundedRectangle(meter, 3.0f, 1.0f);

        auto mapDb = [&](float db) -> float
        {
            const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
            return meter.getBottom() - norm * meter.getHeight();
        };

        const int segments = 22;
        const float segGap = 1.5f;
        const float segH = (meter.getHeight() - segGap * (segments + 1)) / static_cast<float>(segments);

        for (int i = 0; i < segments; ++i)
        {
            const float frac = static_cast<float>(i + 1) / static_cast<float>(segments);
            const float segDb = -60.0f + frac * 60.0f;
            const bool lit = metrics.hasValidData && levelDb >= segDb;

            juce::Colour segCol = Palette::teal;
            if (segDb > limitDb)
                segCol = Palette::warnRed;
            else if (segDb > -6.0f)
                segCol = Palette::amber;

            const float sy = meter.getBottom() - (i + 1) * (segH + segGap);
            g.setColour(lit ? segCol : segCol.withAlpha(0.11f));
            g.fillRoundedRectangle(meter.getX() + 2.0f, sy, meter.getWidth() - 4.0f, segH, 1.0f);
        }

        // True peak limit line
        const float limY = mapDb(limitDb);
        g.setColour(Palette::brandRed.withAlpha(0.85f));
        g.fillRect(meter.getX() - 2.0f, limY, meter.getWidth() + 4.0f, 1.5f);

        // Peak hold tick
        if (metrics.hasValidData && holdDb > -59.5f)
        {
            const float holdY = mapDb(holdDb);
            g.setColour(Palette::textPrimary);
            g.fillRect(meter.getX() + 1.0f, holdY, meter.getWidth() - 2.0f, 2.0f);
        }
    }

    void PeaksPanel::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        if (viewMode != ViewMode::Minimal)
            CrayLookAndFeel::drawPanelCard(g, b, metrics.isClipping, 6.0f);

        auto area = getLocalBounds().reduced(14, 10);
        const bool tpOver = metrics.hasTruePeakData && metrics.truePeakMax > activeTarget.truePeakLimitDb;

        if (viewMode == ViewMode::Minimal)
        {
            g.setFont(CrayLookAndFeel::makeFont(10.0f, true));
            g.setColour(Palette::textSecondary);
            g.drawText("PICOS", area.removeFromTop(16), juce::Justification::centredLeft);

            auto row = area.reduced(0, 4);
            auto left = row.removeFromLeft(row.getWidth() / 2);
            g.setFont(CrayLookAndFeel::makeFont(24.0f, true, true));
            g.setColour(Palette::textPrimary);
            g.drawText(metrics.hasValidData ? juce::String(metrics.samplePeakMax, 1) : "--.-",
                       left.removeFromTop(30), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
            g.setColour(Palette::textSecondary);
            g.drawText("SAMPLE PEAK · dBFS", left, juce::Justification::topLeft);

            g.setFont(CrayLookAndFeel::makeFont(24.0f, true, true));
            g.setColour(tpOver ? Palette::warnRed : Palette::textPrimary);
            g.drawText(metrics.hasTruePeakData ? juce::String(metrics.truePeakMax, 1) : "--.-",
                       row.removeFromTop(30), juce::Justification::centredLeft);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, false));
            g.setColour(Palette::textSecondary);
            g.drawText("TRUE PEAK · dBTP", row, juce::Justification::topLeft);
            return;
        }

        CrayLookAndFeel::drawPanelTitle(g, area.removeFromTop(18), "PICOS");
        area.removeFromTop(6);

        // Top numeric readouts
        auto numRow = area.removeFromTop(44);
        auto leftCol = numRow.removeFromLeft(numRow.getWidth() / 2);
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("SAMPLE PEAK", leftCol.removeFromTop(12), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(22.0f, true, true));
        g.setColour(metrics.samplePeakMax >= -0.05f ? Palette::warnRed : Palette::textPrimary);
        g.drawText(metrics.hasValidData ? juce::String(metrics.samplePeakMax, 1) : "--.-",
                   leftCol.removeFromLeft(64), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, false));
        g.setColour(Palette::textMuted);
        g.drawText("dBFS", leftCol, juce::Justification::centredLeft);

        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("TRUE PEAK", numRow.removeFromTop(12), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(22.0f, true, true));
        g.setColour(tpOver ? Palette::warnRed : Palette::cyan);
        g.drawText(metrics.hasTruePeakData ? juce::String(metrics.truePeakMax, 1) : "--.-",
                   numRow.removeFromLeft(64), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, false));
        g.setColour(Palette::textMuted);
        g.drawText("dBTP", numRow, juce::Justification::centredLeft);

        area.removeFromTop(4);

        // Limit TP & Clips row
        auto infoRow = area.removeFromTop(20);
        g.setFont(CrayLookAndFeel::makeFont(9.0f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("LIMITE TP: " + juce::String(activeTarget.truePeakLimitDb, 1) + " dBTP",
                   infoRow.removeFromLeft(130), juce::Justification::centredLeft);

        g.setColour(metrics.clipCount > 0 ? Palette::warnRed : Palette::okGreen);
        g.drawText("CLIPS: " + juce::String(metrics.clipCount), infoRow, juce::Justification::centredRight);

        area.removeFromTop(8);

        // Vertical L / R meters + scale ticks
        auto meterRow = area;
        auto scaleCol = meterRow.removeFromLeft(30);
        scaleCol.removeFromBottom(16);

        g.setFont(CrayLookAndFeel::makeFont(8.5f, false, true));
        g.setColour(Palette::textMuted);
        for (int db : { 0, -6, -12, -24, -48, -60 })
        {
            const float norm = static_cast<float>(db + 60) / 60.0f;
            const int ty = scaleCol.getBottom() - static_cast<int>(norm * scaleCol.getHeight()) - 6;
            g.drawText(juce::String(db), scaleCol.getX(), ty, scaleCol.getWidth() - 4, 12,
                       juce::Justification::centredRight);
        }

        const int meterW = juce::jmin(42, (meterRow.getWidth() - 28) / 2);
        auto leftMeter  = meterRow.removeFromLeft(meterW);
        meterRow.removeFromLeft(12);
        auto rightMeter = meterRow.removeFromLeft(meterW);

        drawVerticalMeter(g, leftMeter,  "L", metrics.samplePeakL, metrics.peakHoldL, activeTarget.truePeakLimitDb);
        drawVerticalMeter(g, rightMeter, "R", metrics.samplePeakR, metrics.peakHoldR, activeTarget.truePeakLimitDb);

        // Right-hand hold readout
        auto holdCol = meterRow.reduced(12, 6);
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textMuted);
        g.drawText("PEAK HOLD", holdCol.removeFromTop(14), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(11.0f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText("L " + juce::String(metrics.peakHoldL, 1) + " dBFS", holdCol.removeFromTop(18), juce::Justification::centredLeft);
        g.drawText("R " + juce::String(metrics.peakHoldR, 1) + " dBFS", holdCol.removeFromTop(18), juce::Justification::centredLeft);
        holdCol.removeFromTop(6);
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textMuted);
        g.drawText("TP HOLD", holdCol.removeFromTop(14), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(11.0f, true, true));
        g.setColour(tpOver ? Palette::warnRed : Palette::cyan);
        g.drawText(metrics.hasTruePeakData ? juce::String(metrics.truePeakHoldMax, 1) + " dBTP" : "--.- dBTP", holdCol.removeFromTop(18), juce::Justification::centredLeft);
    }
} // namespace CrayLdr
