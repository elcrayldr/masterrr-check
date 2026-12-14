#include "StereoPanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    StereoPanel::StereoPanel()
    {
        setTooltip("Vectorscope: distribución Mid/Side. Correlación: +1 mono, 0 decorrelación, valores negativos indican riesgo de cancelación. Anchura estima la proporción Side/Mid; Balance indica diferencia L/R; Pérdida mono compara el nivel estéreo con la suma mono.");
    }

    void StereoPanel::setData(const StereoMetrics& m, bool monoCheckActive, ViewMode mode)
    {
        metrics = m;
        monoCheck = monoCheckActive;
        viewMode = mode;
        repaint();
    }

    void StereoPanel::drawVectorscope(juce::Graphics& g, juce::Rectangle<float> area)
    {
        const float cx = area.getCentreX();
        const float baseY = area.getBottom() - 6.0f;
        const float radius = juce::jmin(area.getWidth() * 0.46f, area.getHeight() - 14.0f);

        // Semicircle background
        juce::Path arcBg;
        arcBg.addCentredArc(cx, baseY, radius, radius, 0.0f, -juce::MathConstants<float>::halfPi,
                            juce::MathConstants<float>::halfPi, true);
        arcBg.lineTo(cx, baseY);
        arcBg.closeSubPath();
        g.setColour(Palette::surfaceInner);
        g.fillPath(arcBg);

        g.setColour(Palette::separator);
        g.strokePath(arcBg, juce::PathStrokeType(1.0f));

        // Inner radial rings and angle rays
        for (float f : { 0.35f, 0.7f })
        {
            juce::Path ring;
            ring.addCentredArc(cx, baseY, radius * f, radius * f, 0.0f,
                               -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.setColour(Palette::separator.withAlpha(0.6f));
            g.strokePath(ring, juce::PathStrokeType(0.8f));
        }

        for (float angDeg : { -45.0f, 0.0f, 45.0f })
        {
            const float rad = juce::degreesToRadians(angDeg);
            g.setColour(angDeg == 0.0f ? Palette::border : Palette::separator.withAlpha(0.6f));
            g.drawLine(cx, baseY, cx + std::sin(rad) * radius, baseY - std::cos(rad) * radius, 0.8f);
        }

        // Vector cloud trace
        if (metrics.hasValidData && metrics.vectorPoints.size() > 1)
        {
            juce::Path trace;
            for (size_t i = 0; i < metrics.vectorPoints.size(); ++i)
            {
                const auto& pt = metrics.vectorPoints[i];
                const float px = cx + pt.x * radius * 0.92f;
                const float py = baseY - pt.y * radius * 0.92f;
                if (i == 0) trace.startNewSubPath(px, py);
                else        trace.lineTo(px, py);
            }
            g.setColour(monoCheck ? Palette::amber : Palette::brandRed.withAlpha(0.9f));
            g.strokePath(trace, juce::PathStrokeType(1.3f));
        }

        // L / R labels
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("L", static_cast<int>(cx - radius - 10), static_cast<int>(baseY - 12), 12, 12,
                   juce::Justification::centred);
        g.drawText("R", static_cast<int>(cx + radius - 2), static_cast<int>(baseY - 12), 12, 12,
                   juce::Justification::centred);
    }

    void StereoPanel::drawCorrelationBar(juce::Graphics& g, juce::Rectangle<float> area, bool compact)
    {
        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(area, 3.0f);
        g.setColour(Palette::separator);
        g.drawRoundedRectangle(area, 3.0f, 1.0f);

        const float midX = area.getCentreX();
        g.setColour(Palette::border);
        g.fillRect(midX - 0.5f, area.getY() + 1.0f, 1.0f, area.getHeight() - 2.0f);

        if (metrics.hasValidData)
        {
            const float c = juce::jlimit(-1.0f, 1.0f, metrics.correlation);
            const float w = std::abs(c) * (area.getWidth() * 0.5f - 2.0f);
            const float fx = c >= 0.0f ? midX : (midX - w);
            const juce::Colour col = c < 0.0f ? Palette::warnRed : (c < 0.25f ? Palette::amber : Palette::teal);
            g.setColour(col);
            g.fillRoundedRectangle(fx, area.getY() + 2.0f, w, area.getHeight() - 4.0f, 2.0f);
        }

        if (!compact)
        {
            g.setFont(CrayLookAndFeel::makeFont(8.5f, false, true));
            g.setColour(Palette::textMuted);
            g.drawText("-1", static_cast<int>(area.getX()), static_cast<int>(area.getBottom() + 2), 16, 11, juce::Justification::left);
            g.drawText("0",  static_cast<int>(midX - 8),    static_cast<int>(area.getBottom() + 2), 16, 11, juce::Justification::centred);
            g.drawText("+1", static_cast<int>(area.getRight() - 18), static_cast<int>(area.getBottom() + 2), 18, 11, juce::Justification::right);
        }
    }

    void StereoPanel::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        if (viewMode != ViewMode::Minimal)
            CrayLookAndFeel::drawPanelCard(g, b, false, 6.0f);

        auto area = getLocalBounds().reduced(14, 10);

        if (viewMode == ViewMode::Minimal)
        {
            g.setFont(CrayLookAndFeel::makeFont(10.0f, true));
            g.setColour(Palette::textSecondary);
            g.drawText("CAMPO ESTEREO", area.removeFromTop(14), juce::Justification::centredLeft);

            auto barArea = area.removeFromBottom(16).toFloat();
            g.setFont(CrayLookAndFeel::makeFont(9.0f, true, true));
            g.setColour(Palette::textSecondary);
            drawCorrelationBar(g, barArea.removeFromBottom(7.0f), true);
            g.drawText(metrics.hasValidData ? "CORR " + juce::String(metrics.correlation, 2) : "CORR --", area.removeFromBottom(14), juce::Justification::centred);
            drawVectorscope(g, area.toFloat());
            return;
        }

        CrayLookAndFeel::drawPanelTitle(g, area.removeFromTop(18), "CAMPO ESTEREO");
        area.removeFromTop(6);

        // Bottom 4-band stereo activity mini-meters
        auto bandRow = area.removeFromBottom(48);
        area.removeFromBottom(8);

        // Upper split: vectorscope left, metrics right
        auto scopeArea = area.removeFromLeft(static_cast<int>(area.getWidth() * 0.50f)).toFloat();
        drawVectorscope(g, scopeArea);

        auto rightCol = area.reduced(8, 2);

        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("ANCHURA (S/M)", rightCol.removeFromTop(12), juce::Justification::centredLeft);
        g.setFont(CrayLookAndFeel::makeFont(16.0f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText(metrics.hasValidData ? juce::String(juce::roundToInt(metrics.widthPercent)) + " %" : "-- %", rightCol.removeFromTop(20), juce::Justification::centredLeft);

        rightCol.removeFromTop(4);
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("BALANCE L/R", rightCol.removeFromTop(12), juce::Justification::centredLeft);
        const juce::String balDir = !metrics.hasValidData ? "--" : (std::abs(metrics.balanceDb) < 0.05f ? "C" : (metrics.balanceDb < 0.0f ? "L" : "R"));
        g.setFont(CrayLookAndFeel::makeFont(13.0f, true, true));
        g.setColour(Palette::textPrimary);
        g.drawText(metrics.hasValidData ? juce::String(std::abs(metrics.balanceDb), 1) + " dB " + balDir : "-- dB", rightCol.removeFromTop(18), juce::Justification::centredLeft);

        rightCol.removeFromTop(4);
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText(metrics.hasValidData ? "CORRELACION  " + juce::String(metrics.correlation, 2) : "CORRELACION  --", rightCol.removeFromTop(13), juce::Justification::centredLeft);
        drawCorrelationBar(g, rightCol.removeFromTop(9).toFloat(), false);
        rightCol.removeFromTop(14);

        const juce::String monoTxt = !metrics.hasValidData ? "SIN DATOS" : (monoCheck ? "SUMA MONO ACTIVA" : (metrics.monoCompatible ? "MONO COMPATIBLE" : "RIESGO MONO"));
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        g.setColour(monoCheck ? Palette::amber : (metrics.monoCompatible ? Palette::okGreen : Palette::warnRed));
        g.drawText(monoTxt, rightCol, juce::Justification::centredLeft);

        // 4 band stereo mini-meters
        static const char* kBands[4] = { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" };
        const int colW = bandRow.getWidth() / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto cell = bandRow.removeFromLeft(colW).reduced(4, 0);
            g.setFont(CrayLookAndFeel::makeFont(8.0f, true));
            g.setColour(Palette::textMuted);
            g.drawText(kBands[i], cell.removeFromTop(12), juce::Justification::centred);

            auto track = cell.reduced(14, 2).toFloat();
            g.setColour(Palette::surfaceInner);
            g.fillRoundedRectangle(track, 2.0f);
            g.setColour(Palette::separator);
            g.drawRoundedRectangle(track, 2.0f, 1.0f);

            if (metrics.hasBandData)
            {
                const float val = juce::jlimit(0.0f, 1.0f, metrics.bandStereo[static_cast<size_t>(i)]);
                const float fh = (track.getHeight() - 4.0f) * val;
                g.setColour(Palette::teal);
                g.fillRoundedRectangle(track.getX() + 2.0f, track.getBottom() - 2.0f - fh, track.getWidth() - 4.0f, fh, 1.5f);
            }
            else
            {
                g.setFont(CrayLookAndFeel::makeFont(8.0f, false, true));
                g.setColour(Palette::textMuted);
                g.drawText("--", track.toNearestInt(), juce::Justification::centred);
            }
        }
    }
} // namespace CrayLdr
