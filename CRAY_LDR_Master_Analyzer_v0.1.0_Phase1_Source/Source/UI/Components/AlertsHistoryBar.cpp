#include "AlertsHistoryBar.h"
#include "../Theme/CrayTheme.h"

namespace CrayLdr
{
    AlertsHistoryBar::AlertsHistoryBar(Callbacks cb) : callbacks(std::move(cb))
    {
        historyBtn.setClickingTogglesState(true);
        historyBtn.setTooltip("Abre o cierra el historial compacto de lecturas, picos y eventos");
        historyBtn.onClick = [this] { if (callbacks.onHistoryToggled) callbacks.onHistoryToggled(); };
        addAndMakeVisible(historyBtn);
    }

    void AlertsHistoryBar::setData(const std::vector<AlertItem>& alerts, bool historyOpen)
    {
        currentAlerts = alerts;
        historyBtn.setToggleState(historyOpen, juce::dontSendNotification);
        repaint();
    }

    void AlertsHistoryBar::paint(juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat();
        g.setColour(Palette::panelPrimary);
        g.fillRoundedRectangle(b, 5.0f);
        g.setColour(Palette::border.withAlpha(0.75f));
        g.drawRoundedRectangle(b.reduced(0.5f), 5.0f, 1.0f);

        int issueCount = 0;
        int x = 16;
        const int cy = getHeight() / 2;

        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        for (const auto& a : currentAlerts)
        {
            if (a.severity == AlertSeverity::Warning || a.severity == AlertSeverity::Error)
                ++issueCount;

            if (x > getWidth() - 250)
                break;

            const juce::Colour col = CrayLookAndFeel::severityColour(static_cast<int>(a.severity));
            g.setColour(col);
            g.fillEllipse(static_cast<float>(x), static_cast<float>(cy - 4), 8.0f, 8.0f);

            g.setColour(Palette::textSecondary);
            g.drawText(a.label, x + 12, 0, 96, getHeight(), juce::Justification::centredLeft, true);
            x += 116;
        }

        const int rightInfoX = getWidth() - 200;
        g.setFont(CrayLookAndFeel::makeFont(9.5f, true));
        g.setColour(Palette::textSecondary);
        g.drawText("AVISOS", rightInfoX, 0, 56, getHeight(), juce::Justification::centredRight);

        g.setFont(CrayLookAndFeel::makeFont(12.0f, true, true));
        g.setColour(issueCount > 0 ? Palette::amber : Palette::okGreen);
        g.drawText(juce::String(issueCount), rightInfoX + 62, 0, 26, getHeight(), juce::Justification::centredLeft);
    }

    void AlertsHistoryBar::resized()
    {
        historyBtn.setBounds(getWidth() - 102, (getHeight() - 24) / 2, 90, 24);
    }
} // namespace CrayLdr
