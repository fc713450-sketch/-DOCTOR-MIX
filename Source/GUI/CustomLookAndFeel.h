#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Utilities/ColorPalette.h"

namespace DoctorMix
{
    enum class VectorIcon
    {
        BarChart,
        Microphone,
        MusicNote,
        Waveform,
        StereoCircles,
        ReportUser,
        BassClef,
        SunHighs,
        PulseLine,
        CompressionDiscs,
        LightBulb,
        Crown
    };

    class DoctorMixLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        DoctorMixLookAndFeel();

        static juce::Font makeFont (float height, int styleFlags = juce::Font::plain);

        // Shared surface helpers
        static void drawMetallicCard (juce::Graphics& g,
                                      juce::Rectangle<float> bounds,
                                      float cornerRadius,
                                      bool goldBorder = false,
                                      bool recessed = false);

        static void drawGoldDivider (juce::Graphics& g,
                                     float x1, float x2, float y,
                                     bool centerGlow = true);

        static void drawIcon (juce::Graphics& g,
                              VectorIcon icon,
                              juce::Rectangle<float> bounds,
                              juce::Colour colour);

        // LookAndFeel overrides
        void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                           int buttonX, int buttonY, int buttonW, int buttonH,
                           juce::ComboBox& box) override;

        void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;

        void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override;

        void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                bool isSeparator, bool isActive, bool isHighlighted,
                                bool isTicked, bool hasSubMenu,
                                const juce::String& text, const juce::String& shortcutKeyText,
                                const juce::Drawable* icon, const juce::Colour* textColour) override;

        void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                   const juce::Colour& backgroundColour,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown) override;

        void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                             bool shouldDrawButtonAsHighlighted,
                             bool shouldDrawButtonAsDown) override;

        void drawScrollbar (juce::Graphics& g, juce::ScrollBar& scrollbar,
                            int x, int y, int width, int height,
                            bool isScrollbarVertical, int thumbStartPosition,
                            int thumbSize, bool isMouseOver, bool isMouseDown) override;
    };
}
