#include "HeaderComponent.h"
#include "../Utilities/Constants.h"
#include <algorithm>

namespace DoctorMix
{
    void HeaderComponent::drawJLLogo (juce::Graphics& g, juce::Rectangle<float> area)
    {
        const float h = area.getHeight();
        const float cx = area.getCentreX();
        const float topY = area.getY() + h * 0.06f;

        // Gold vertical gradient
        juce::ColourGradient goldGrad (Colors::kGoldBright, cx, topY,
                                       Colors::kGoldDeep, cx, area.getBottom(), false);
        goldGrad.addColour (0.45, Colors::kGoldPrimary);
        g.setGradientFill (goldGrad);

        // Stylized "JL" monogram on left of logo area
        const float monoSize = std::clamp (h * 0.62f, 24.0f, 54.0f);
        g.setFont (DoctorMixLookAndFeel::makeFont (monoSize, juce::Font::bold));
        auto jlBounds = juce::Rectangle<float> (area.getX() + 4.0f, topY - h * 0.02f, area.getWidth() * 0.56f, h * 0.66f);
        g.drawText ("JL", jlBounds, juce::Justification::centredRight, false);

        // Gold audio waveform burst next to JL (signature mark from reference)
        const float wfStartX = jlBounds.getRight() + 3.0f;
        const float wfMidY = jlBounds.getCentreY() + h * 0.03f;
        const float wfHeights[9] = { 0.14f, 0.28f, 0.44f, 0.26f, 0.60f, 0.36f, 0.22f, 0.32f, 0.12f };
        const float barW = std::max (1.6f, h * 0.032f);
        const float barGap = std::max (1.6f, h * 0.026f);
        for (int i = 0; i < 9; ++i)
        {
            const float bh = h * wfHeights[i];
            g.fillRoundedRectangle (wfStartX + i * (barW + barGap), wfMidY - bh * 0.5f, barW, bh, 1.0f);
        }

        // Gold underline bar below JL + waveform
        const float lineY = area.getY() + h * 0.68f;
        g.fillRect (area.getX() + area.getWidth() * 0.08f, lineY, area.getWidth() * 0.84f, 1.1f);

        // "PRODUCIENDO" tracked underneath
        g.setColour (Colors::kGoldBright);
        const float subSize = std::clamp (h * 0.17f, 8.5f, 14.5f);
        g.setFont (DoctorMixLookAndFeel::makeFont (subSize, juce::Font::bold).withExtraKerningFactor (0.18f));
        g.drawText ("PRODUCIENDO",
                    juce::Rectangle<float> (area.getX(), lineY + 2.0f, area.getWidth(), h * 0.26f),
                    juce::Justification::centred, false);
    }

    void HeaderComponent::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        const float w = bounds.getWidth();
        const float h = bounds.getHeight();

        // Dark brushed obsidian header backdrop
        juce::ColourGradient bg (juce::Colour (0xFF131418), 0.0f, 0.0f,
                                 juce::Colour (0xFF070709), 0.0f, h, false);
        g.setGradientFill (bg);
        g.fillRect (bounds);

        // Left: JL PRODUCIENDO brand emblem (~17% width)
        const float logoW = std::clamp (w * 0.165f, 130.0f, 220.0f);
        drawJLLogo (g, juce::Rectangle<float> (10.0f, h * 0.06f, logoW, h * 0.86f));

        // Vertical silver divider after logo
        const float divX = logoW + 18.0f;
        juce::ColourGradient vDiv (Colors::kBorderOuter.withAlpha (0.1f), divX, h * 0.12f,
                                   Colors::kBorderOuter.withAlpha (0.1f), divX, h * 0.88f, false);
        vDiv.addColour (0.5, Colors::kSilverMuted.withAlpha (0.85f));
        g.setGradientFill (vDiv);
        g.fillRect (divX, h * 0.14f, 1.2f, h * 0.72f);

        // Center: DOCTOR (silver metallic) + MIX (gold metallic)
        const float centerLeft = divX + 12.0f;
        const float rightSectionW = std::clamp (w * 0.24f, 180.0f, 340.0f);
        const float centerW = std::max (200.0f, w - centerLeft - rightSectionW - 12.0f);
        const auto centerArea = juce::Rectangle<float> (centerLeft, h * 0.04f, centerW, h * 0.90f);

        const float titleSize = std::clamp (h * 0.56f, 26.0f, 58.0f);
        auto titleFont = DoctorMixLookAndFeel::makeFont (titleSize, juce::Font::bold).withExtraKerningFactor (0.04f);
        g.setFont (titleFont);

        const juce::String doctorStr (Brand::kDoctorWord);
        const juce::String mixStr    (Brand::kMixWord);
        const float doctorW = juce::GlyphArrangement::getStringWidth (titleFont, doctorStr);
        const float spaceW  = juce::GlyphArrangement::getStringWidth (titleFont, "  ");
        const float mixW    = juce::GlyphArrangement::getStringWidth (titleFont, mixStr);
        const float totalTitleW = doctorW + spaceW + mixW;
        const float titleStartX = centerArea.getCentreX() - totalTitleW * 0.5f;
        const float titleY = centerArea.getY() + h * 0.02f;
        const float titleH = h * 0.62f;

        // Subtle dark drop shadow behind title
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawText (doctorStr, juce::Rectangle<float> (titleStartX + 2.0f, titleY + 2.0f, doctorW + 8.0f, titleH), juce::Justification::centredLeft, false);
        g.drawText (mixStr,    juce::Rectangle<float> (titleStartX + doctorW + spaceW + 2.0f, titleY + 2.0f, mixW + 8.0f, titleH), juce::Justification::centredLeft, false);

        // Brushed silver gradient for "DOCTOR"
        juce::ColourGradient silverGrad (juce::Colour (0xFFFFFFFF), titleStartX, titleY,
                                         juce::Colour (0xFF8C929E), titleStartX, titleY + titleH, false);
        silverGrad.addColour (0.48, juce::Colour (0xFFDDE1E8));
        silverGrad.addColour (0.55, juce::Colour (0xFFB6BCC7));
        g.setGradientFill (silverGrad);
        g.drawText (doctorStr, juce::Rectangle<float> (titleStartX, titleY, doctorW + 8.0f, titleH), juce::Justification::centredLeft, false);

        // Brushed metallic gold gradient for "MIX"
        const float mixX = titleStartX + doctorW + spaceW;
        juce::ColourGradient goldGrad (juce::Colour (0xFFFFEBA1), mixX, titleY,
                                       juce::Colour (0xFF9C6B14), mixX, titleY + titleH, false);
        goldGrad.addColour (0.45, Colors::kGoldPrimary);
        goldGrad.addColour (0.60, Colors::kGoldBright);
        g.setGradientFill (goldGrad);
        g.drawText (mixStr, juce::Rectangle<float> (mixX, titleY, mixW + 8.0f, titleH), juce::Justification::centredLeft, false);

        // Subtitle: ANALIZADOR DE MEZCLA INTELIGENTE
        g.setColour (Colors::kSilverText);
        const float subFontSize = std::clamp (h * 0.16f, 8.5f, 14.5f);
        g.setFont (DoctorMixLookAndFeel::makeFont (subFontSize, juce::Font::plain).withExtraKerningFactor (0.20f));
        g.drawText (juce::String::fromUTF8 (Brand::kSubtitle),
                    juce::Rectangle<float> (centerArea.getX(), titleY + titleH - h * 0.04f, centerArea.getWidth(), h * 0.28f),
                    juce::Justification::centred, false);

        // Right: Italic/script gold tagline "Tu Mezcla, Nuestro Análisis" + swoop
        const auto rightArea = juce::Rectangle<float> (w - rightSectionW - 14.0f, h * 0.20f, rightSectionW, h * 0.62f);
        const float tagSize = std::clamp (h * 0.26f, 13.0f, 24.0f);
        juce::ColourGradient tagGrad (Colors::kGoldBright, rightArea.getX(), rightArea.getY(),
                                      Colors::kGoldMid, rightArea.getRight(), rightArea.getBottom(), false);
        g.setGradientFill (tagGrad);
        g.setFont (DoctorMixLookAndFeel::makeFont (tagSize, juce::Font::italic | juce::Font::bold));
        g.drawText (juce::String::fromUTF8 (Brand::kHeaderTagline), rightArea, juce::Justification::centred, true);

        // Curved golden swoop beneath tagline
        juce::Path swoop;
        const float sy = rightArea.getBottom() - h * 0.05f;
        swoop.startNewSubPath (rightArea.getX() + rightArea.getWidth() * 0.16f, sy + 2.0f);
        swoop.quadraticTo (rightArea.getCentreX() + rightArea.getWidth() * 0.08f, sy - 6.0f,
                           rightArea.getRight() - rightArea.getWidth() * 0.06f, sy - 1.0f);
        g.strokePath (swoop, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Bottom metallic border line with center golden glow
        DoctorMixLookAndFeel::drawGoldDivider (g, 0.0f, w, h - 1.5f, true);
    }
}
