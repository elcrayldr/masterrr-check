#include "CrayTheme.h"

namespace CrayLdr
{
    CrayLookAndFeel::CrayLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Palette::bgGeneral);
        setColour(juce::Label::textColourId, Palette::textPrimary);
        setColour(juce::TextButton::buttonColourId, Palette::panelSecondary);
        setColour(juce::TextButton::buttonOnColourId, Palette::panelPrimary);
        setColour(juce::TextButton::textColourOffId, Palette::textSecondary);
        setColour(juce::TextButton::textColourOnId, Palette::textPrimary);
        setColour(juce::ComboBox::backgroundColourId, Palette::surfaceInner);
        setColour(juce::ComboBox::outlineColourId, Palette::border);
        setColour(juce::ComboBox::textColourId, Palette::textPrimary);
        setColour(juce::ComboBox::arrowColourId, Palette::textSecondary);
        setColour(juce::PopupMenu::backgroundColourId, Palette::panelPrimary);
        setColour(juce::PopupMenu::textColourId, Palette::textPrimary);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::panelSecondary);
        setColour(juce::PopupMenu::highlightedTextColourId, Palette::textPrimary);
        setColour(juce::TooltipWindow::backgroundColourId, Palette::panelSecondary);
        setColour(juce::TooltipWindow::textColourId, Palette::textPrimary);
        setColour(juce::TooltipWindow::outlineColourId, Palette::border);
    }

    juce::Font CrayLookAndFeel::makeFont(float height, bool bold, bool mono)
    {
        const juce::String family = mono ? "Consolas" : "Segoe UI";
        return juce::Font(juce::FontOptions(family, height, bold ? juce::Font::bold : juce::Font::plain));
    }

    void CrayLookAndFeel::drawPanelCard(juce::Graphics& g, juce::Rectangle<float> bounds,
                                        bool accentBorder, float radius)
    {
        g.setColour(Palette::panelPrimary);
        g.fillRoundedRectangle(bounds, radius);

        g.setColour(accentBorder ? Palette::borderAccent : Palette::border.withAlpha(0.7f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), radius, 1.0f);
    }

    void CrayLookAndFeel::drawPanelTitle(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title)
    {
        g.setColour(Palette::textSecondary);
        g.setFont(makeFont(10.5f, true, false));
        g.drawText(title, area, juce::Justification::centredLeft, false);
    }

    juce::Colour CrayLookAndFeel::severityColour(int severityIndex)
    {
        switch (severityIndex)
        {
            case 1:  return Palette::okGreen;
            case 2:  return Palette::amber;
            case 3:  return Palette::warnRed;
            default: return Palette::textMuted;
        }
    }

    void CrayLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&,
                                               bool highlighted, bool down)
    {
        auto r = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool active = button.getToggleState();

        juce::Colour bg = active ? Palette::panelSecondary.brighter(0.08f) : Palette::surfaceInner;
        if (highlighted && button.isEnabled())
            bg = bg.brighter(0.10f);
        if (down && button.isEnabled())
            bg = bg.darker(0.12f);

        g.setColour(bg);
        g.fillRoundedRectangle(r, 4.0f);

        juce::Colour stroke = active ? Palette::brandRed : Palette::border;
        if (!button.isEnabled())
            stroke = Palette::separator;
        else if (highlighted && !active)
            stroke = Palette::border.brighter(0.25f);

        g.setColour(stroke);
        g.drawRoundedRectangle(r, 4.0f, 1.0f);
    }

    void CrayLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button, bool, bool)
    {
        g.setFont(makeFont(10.5f, true, false));
        const bool active = button.getToggleState();
        if (!button.isEnabled())
            g.setColour(Palette::textMuted);
        else if (active)
            g.setColour(Palette::textPrimary);
        else
            g.setColour(Palette::textSecondary);

        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 1),
                         juce::Justification::centred, 1);
    }

    void CrayLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox& box)
    {
        auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
        g.setColour(Palette::surfaceInner);
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(box.hasKeyboardFocus(false) ? Palette::brandRed : Palette::border);
        g.drawRoundedRectangle(r, 4.0f, 1.0f);

        juce::Path arrow;
        const float cx = static_cast<float>(width) - 12.0f;
        const float cy = static_cast<float>(height) * 0.5f;
        arrow.startNewSubPath(cx - 3.5f, cy - 1.8f);
        arrow.lineTo(cx, cy + 2.0f);
        arrow.lineTo(cx + 3.5f, cy - 1.8f);
        g.setColour(Palette::textSecondary);
        g.strokePath(arrow, juce::PathStrokeType(1.3f));
    }

    void CrayLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
    {
        g.fillAll(Palette::panelPrimary);
        g.setColour(Palette::border);
        g.drawRect(0, 0, width, height, 1);
    }

    void CrayLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                            bool isSeparator, bool isActive, bool isHighlighted,
                                            bool isTicked, bool,
                                            const juce::String& text, const juce::String&,
                                            const juce::Drawable*, const juce::Colour*)
    {
        if (isSeparator)
        {
            g.setColour(Palette::separator);
            g.fillRect(area.reduced(8, area.getHeight() / 2));
            return;
        }

        if (isHighlighted && isActive)
        {
            g.setColour(Palette::panelSecondary);
            g.fillRect(area.reduced(2, 1));
        }

        g.setFont(makeFont(11.0f, isTicked, false));
        g.setColour(!isActive ? Palette::textMuted : (isTicked ? Palette::brandRed : Palette::textPrimary));
        g.drawText(text, area.reduced(12, 0), juce::Justification::centredLeft, true);
    }
} // namespace CrayLdr
