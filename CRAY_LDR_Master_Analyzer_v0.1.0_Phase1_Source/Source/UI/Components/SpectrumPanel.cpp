#include "SpectrumPanel.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    SpectrumPanel::SpectrumPanel(Callbacks cb) : callbacks(std::move(cb))
    {
        setTooltip("Analizador FFT: muestra la distribución espectral en frecuencia. L/R compara canales; M/S separa Mid y Side. Congelar detiene la traza visual. La curva no sustituye una referencia tonal ni una escucha crítica.");
        lrBtn.setTooltip("Modo de espectro Estereo (L/R)");
        lrBtn.onClick = [this] { if (callbacks.onModeChanged) callbacks.onModeChanged(SpectrumMode::LR); };
        addAndMakeVisible(lrBtn);

        msBtn.setTooltip("Modo de espectro Mid/Side (M/S)");
        msBtn.onClick = [this] { if (callbacks.onModeChanged) callbacks.onModeChanged(SpectrumMode::MS); };
        addAndMakeVisible(msBtn);

        freezeBtn.setClickingTogglesState(true);
        freezeBtn.setTooltip("Congela la traza actual del analizador FFT");
        freezeBtn.onClick = [this] { if (callbacks.onFreezeToggled) callbacks.onFreezeToggled(); };
        addAndMakeVisible(freezeBtn);
    }

    void SpectrumPanel::setData(const SpectrumMetrics& m, SpectrumMode mode, bool showReference, bool frozen)
    {
        if (frozen)
        {
            // Capture the first valid frame on entering Freeze; hold until released.
            if (!hasFrozenMetrics && m.hasValidData)
            {
                frozenMetrics = m;
                hasFrozenMetrics = true;
            }
            metrics = hasFrozenMetrics ? frozenMetrics : m;
        }
        else
        {
            metrics = m;
            frozenMetrics = m;
            hasFrozenMetrics = m.hasValidData;
        }

        spectrumMode = mode;
        showRef = showReference;
        isFrozen = frozen;

        lrBtn.setToggleState(mode == SpectrumMode::LR, juce::dontSendNotification);
        msBtn.setToggleState(mode == SpectrumMode::MS, juce::dontSendNotification);
        freezeBtn.setToggleState(frozen, juce::dontSendNotification);
        repaint();
    }

    void SpectrumPanel::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        CrayLookAndFeel::drawPanelCard(g, b, false, 6.0f);

        auto area = getLocalBounds().reduced(16, 10);
        auto header = area.removeFromTop(20);
        CrayLookAndFeel::drawPanelTitle(g, header.removeFromLeft(260), "ESPECTRO FFT");

        // Legend top-right
        auto legend = header.removeFromRight(280);
        g.setFont(CrayLookAndFeel::makeFont(9.5f, false));
        g.setColour(Palette::brandRed);
        g.fillRect(legend.getX(), legend.getCentreY() - 1, 14, 2);
        g.setColour(Palette::textSecondary);
        g.drawText(spectrumMode == SpectrumMode::LR ? "Espectro L/R" : "Espectro Mid/Side",
                   legend.getX() + 18, legend.getY(), 86, legend.getHeight(), juce::Justification::centredLeft);

        if (showRef)
        {
            g.setColour(Palette::textPrimary.withAlpha(0.8f));
            g.fillRect(legend.getX() + 112, legend.getCentreY() - 1, 14, 2);
            g.setColour(Palette::textSecondary);
            g.drawText("Referencia", legend.getX() + 130, legend.getY(), 78, legend.getHeight(), juce::Justification::centredLeft);
        }

        if (isFrozen)
        {
            g.setColour(Palette::cyan);
            g.setFont(CrayLookAndFeel::makeFont(9.0f, true));
            g.drawText("CONGELADO", legend.getRight() - 72, legend.getY(), 72, legend.getHeight(), juce::Justification::centredRight);
        }

        area.removeFromTop(8);
        auto footerSpace = area.removeFromBottom(32);
        auto yAxisArea   = area.removeFromLeft(34);
        auto plot        = area.toFloat();

        // Background surface
        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(plot, 3.0f);
        g.setColour(Palette::separator);
        g.drawRoundedRectangle(plot, 3.0f, 1.0f);

        auto freqToX = [&](float hz) -> float
        {
            const float norm = (std::log10(hz) - std::log10(20.0f)) / (std::log10(20000.0f) - std::log10(20.0f));
            return plot.getX() + juce::jlimit(0.0f, 1.0f, norm) * plot.getWidth();
        };
        auto dbToY = [&](float db) -> float
        {
            const float norm = juce::jlimit(0.0f, 1.0f, (db + 80.0f) / 80.0f);
            return plot.getBottom() - norm * plot.getHeight();
        };

        // Horizontal dB grid
        g.setFont(CrayLookAndFeel::makeFont(8.5f, false, true));
        for (int db : { 0, -20, -40, -60, -80 })
        {
            const float gy = dbToY(static_cast<float>(db));
            g.setColour(Palette::separator.withAlpha(0.55f));
            g.drawHorizontalLine(static_cast<int>(gy), plot.getX(), plot.getRight());
            g.setColour(Palette::textMuted);
            g.drawText(juce::String(db), yAxisArea.getX(), static_cast<int>(gy - 6), yAxisArea.getWidth() - 6, 12,
                       juce::Justification::centredRight);
        }
        g.drawText("dB", yAxisArea.getX(), static_cast<int>(plot.getBottom() + 4), yAxisArea.getWidth() - 6, 12,
                   juce::Justification::centredRight);

        // Vertical log frequency grid
        static const float kFreqTicks[] = { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f };
        static const char* kFreqLabels[] = { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k Hz" };
        for (int i = 0; i < 10; ++i)
        {
            const float fx = freqToX(kFreqTicks[i]);
            g.setColour(Palette::separator.withAlpha(0.45f));
            g.drawVerticalLine(static_cast<int>(fx), plot.getY(), plot.getBottom());
            g.setColour(Palette::textMuted);
            g.drawText(kFreqLabels[i], static_cast<int>(fx - 20), static_cast<int>(plot.getBottom() + 4), 40, 12,
                       juce::Justification::centred);
        }

        // 4 Tonal band region dividers & headers
        struct BandSpan { const char* name; float f0; float f1; };
        static const BandSpan kSpans[4] = {
            { "GRAVES",   20.0f,   120.0f },
            { "MEDIOS",   120.0f,  2000.0f },
            { "M. ALTOS", 2000.0f, 7500.0f },
            { "BRILLO",   7500.0f, 20000.0f }
        };
        g.setFont(CrayLookAndFeel::makeFont(8.5f, true));
        for (int i = 0; i < 4; ++i)
        {
            const float x0 = freqToX(kSpans[i].f0);
            const float x1 = freqToX(kSpans[i].f1);
            if (i > 0)
            {
                g.setColour(Palette::border.withAlpha(0.75f));
                g.drawVerticalLine(static_cast<int>(x0), plot.getY(), plot.getBottom());
            }
            g.setColour(Palette::brandRed.withAlpha(0.85f));
            g.drawText(kSpans[i].name, static_cast<int>(x0), static_cast<int>(plot.getY() + 6),
                       static_cast<int>(x1 - x0), 14, juce::Justification::centred);
        }

        if (!metrics.hasValidData)
            return;

        // Build curves
        juce::Path livePath, fillPath, refPath, sidePath;
        const int n = SpectrumMetrics::kNumBins;
        const auto& mainBins = (spectrumMode == SpectrumMode::LR) ? metrics.liveDbLR : metrics.liveDbMid;

        for (int i = 0; i < n; ++i)
        {
            const float frac = static_cast<float>(i) / static_cast<float>(n - 1);
            const float x = plot.getX() + frac * plot.getWidth();
            const float yMain = dbToY(mainBins[static_cast<size_t>(i)]);
            const float yRef  = dbToY(metrics.referenceDb[static_cast<size_t>(i)]);
            const float ySide = dbToY(metrics.liveDbSide[static_cast<size_t>(i)]);

            if (i == 0)
            {
                livePath.startNewSubPath(x, yMain);
                fillPath.startNewSubPath(x, plot.getBottom());
                fillPath.lineTo(x, yMain);
                refPath.startNewSubPath(x, yRef);
                sidePath.startNewSubPath(x, ySide);
            }
            else
            {
                livePath.lineTo(x, yMain);
                fillPath.lineTo(x, yMain);
                refPath.lineTo(x, yRef);
                sidePath.lineTo(x, ySide);
            }
        }
        fillPath.lineTo(plot.getRight(), plot.getBottom());
        fillPath.closeSubPath();

        // Gradient fill under live spectrum
        juce::ColourGradient grad(Palette::brandRed.withAlpha(0.28f), plot.getX(), plot.getY(),
                                  Palette::brandRed.withAlpha(0.02f), plot.getX(), plot.getBottom(), false);
        g.setGradientFill(grad);
        g.fillPath(fillPath);

        if (spectrumMode == SpectrumMode::MS)
        {
            g.setColour(Palette::cyan.withAlpha(0.75f));
            g.strokePath(sidePath, juce::PathStrokeType(1.3f));
        }

        if (showRef)
        {
            g.setColour(Palette::textPrimary.withAlpha(0.75f));
            g.strokePath(refPath, juce::PathStrokeType(1.4f));
        }

        g.setColour(Palette::brandRed);
        g.strokePath(livePath, juce::PathStrokeType(1.8f));

        juce::ignoreUnused(footerSpace);
    }

    void SpectrumPanel::resized()
    {
        const int y = getHeight() - 32;
        lrBtn.setBounds(50, y, 42, 22);
        msBtn.setBounds(96, y, 42, 22);
        freezeBtn.setBounds(146, y, 64, 22);
    }
} // namespace CrayLdr
