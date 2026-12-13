#pragma once

#include <JuceHeader.h>

namespace CrayLdr
{
    namespace Palette
    {
        // Exact CRAY LDR palette specified for Phase 1
        inline const juce::Colour bgGeneral      { 0xff0b0d10 };
        inline const juce::Colour panelPrimary   { 0xff111419 };
        inline const juce::Colour panelSecondary { 0xff171b21 };
        inline const juce::Colour surfaceInner   { 0xff090b0e };
        inline const juce::Colour border         { 0xff303740 };
        inline const juce::Colour borderAccent   { 0xff5a2229 };
        inline const juce::Colour separator      { 0xff242a31 };

        inline const juce::Colour brandRed       { 0xfff02b3d };
        inline const juce::Colour cyan           { 0xff00d5d5 };
        inline const juce::Colour teal           { 0xff00bca8 };
        inline const juce::Colour amber          { 0xfff3bd45 };
        inline const juce::Colour okGreen        { 0xff36d477 };
        inline const juce::Colour warnRed        { 0xffff4655 };

        inline const juce::Colour textPrimary    { 0xffe8eaed };
        inline const juce::Colour textSecondary  { 0xff929aa5 };
        inline const juce::Colour textMuted      { 0xff626b77 };
    } // namespace Palette

    class CrayLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        CrayLookAndFeel();

        static juce::Font makeFont(float height, bool bold = false, bool mono = false);
        static void drawPanelCard(juce::Graphics& g, juce::Rectangle<float> bounds, bool accentBorder = false, float radius = 6.0f);
        static void drawPanelTitle(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title);
        static juce::Colour severityColour(int severityIndex);

        void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown) override;

        void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                            bool shouldDrawButtonAsHighlighted,
                            bool shouldDrawButtonAsDown) override;

        void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                          int buttonX, int buttonY, int buttonW, int buttonH,
                          juce::ComboBox& box) override;

        void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
        void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                               bool isSeparator, bool isActive, bool isHighlighted,
                               bool isTicked, bool hasSubMenu,
                               const juce::String& text, const juce::String& shortcutKeyText,
                               const juce::Drawable* icon, const juce::Colour* textColour) override;
    };
} // namespace CrayLdr
