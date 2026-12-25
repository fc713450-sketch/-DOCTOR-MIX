#include "NavigationTabs.h"
#include "../Utilities/ColorPalette.h"
#include <algorithm>

namespace DoctorMix
{
    NavigationTabs::NavigationTabs()
        : tabs ({{
            { NavigationTab::Overview,    "An\xC3\xA1lisis General", VectorIcon::BarChart },
            { NavigationTab::Vocal,       "Voz",                     VectorIcon::Microphone },
            { NavigationTab::Frequencies, "Frecuencias",             VectorIcon::MusicNote },
            { NavigationTab::Dynamics,    "Din\xC3\xA1mica",         VectorIcon::Waveform },
            { NavigationTab::Stereo,      "Est\xC3\xA9reo",          VectorIcon::StereoCircles },
            { NavigationTab::Report,      "Informe",                 VectorIcon::ReportUser }
        }})
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void NavigationTabs::setActiveTab (NavigationTab tab)
    {
        if (activeTab != tab)
        {
            activeTab = tab;
            repaint();
        }
    }

    void NavigationTabs::resized()
    {
        const float w = static_cast<float> (getWidth());
        const float h = static_cast<float> (getHeight());
        const float gap = std::clamp (w * 0.012f, 6.0f, 12.0f);

        // Give slightly extra width to "Análisis General" like reference image
        const float weights[kNumTabs] = { 1.24f, 0.88f, 1.04f, 0.96f, 0.94f, 0.94f };
        float totalWeight = 0.0f;
        for (float wt : weights) totalWeight += wt;

        const float availW = w - gap * (kNumTabs - 1);
        float x = 0.0f;
        for (int i = 0; i < kNumTabs; ++i)
        {
            const float tw = availW * (weights[i] / totalWeight);
            tabRects[static_cast<size_t> (i)] = juce::Rectangle<float> (x, 2.0f, tw, h - 4.0f);
            x += tw + gap;
        }
    }

    int NavigationTabs::getTabIndexAt (juce::Point<int> pos) const
    {
        const auto pf = pos.toFloat();
        for (int i = 0; i < kNumTabs; ++i)
            if (tabRects[static_cast<size_t> (i)].contains (pf))
                return i;
        return -1;
    }

    void NavigationTabs::mouseMove (const juce::MouseEvent& e)
    {
        const int idx = getTabIndexAt (e.getPosition());
        if (idx != hoverIndex)
        {
            hoverIndex = idx;
            repaint();
        }
    }

    void NavigationTabs::mouseExit (const juce::MouseEvent&)
    {
        if (hoverIndex != -1)
        {
            hoverIndex = -1;
            repaint();
        }
    }

    void NavigationTabs::mouseDown (const juce::MouseEvent& e)
    {
        const int idx = getTabIndexAt (e.getPosition());
        if (idx >= 0)
        {
            const NavigationTab clicked = tabs[static_cast<size_t> (idx)].tab;
            if (clicked != activeTab)
            {
                activeTab = clicked;
                repaint();
                if (onTabChanged)
                    onTabChanged (activeTab);
            }
        }
    }

    void NavigationTabs::paint (juce::Graphics& g)
    {
        for (int i = 0; i < kNumTabs; ++i)
        {
            const auto& meta = tabs[static_cast<size_t> (i)];
            const auto r = tabRects[static_cast<size_t> (i)].reduced (0.5f);
            const bool isActive = (meta.tab == activeTab);
            const bool isHover  = (i == hoverIndex);
            const float corner  = std::clamp (r.getHeight() * 0.24f, 6.0f, 10.0f);

            if (isActive)
            {
                // Soft golden outer glow
                g.setColour (Colors::kGoldGlow.withAlpha (0.45f));
                g.drawRoundedRectangle (r.expanded (1.2f), corner + 1.0f, 2.5f);

                juce::ColourGradient bg (Colors::kBgTabActiveTop, r.getTopLeft(),
                                         Colors::kBgTabActiveBot, r.getBottomLeft(), false);
                g.setGradientFill (bg);
                g.fillRoundedRectangle (r, corner);

                juce::ColourGradient border (Colors::kGoldBright, r.getTopLeft(),
                                             Colors::kGoldMid, r.getBottomRight(), false);
                g.setGradientFill (border);
                g.drawRoundedRectangle (r, corner, 1.7f);
            }
            else
            {
                juce::ColourGradient bg (isHover ? juce::Colour (0xFF32353D) : Colors::kBgTabInactiveTop,
                                         r.getTopLeft(),
                                         Colors::kBgTabInactiveBot,
                                         r.getBottomLeft(), false);
                g.setGradientFill (bg);
                g.fillRoundedRectangle (r, corner);

                juce::ColourGradient border (isHover ? Colors::kGoldPrimary.withAlpha (0.75f) : Colors::kBorderMetalLight.withAlpha (0.65f),
                                             r.getTopLeft(),
                                             Colors::kBorderMetalDark,
                                             r.getBottomRight(), false);
                g.setGradientFill (border);
                g.drawRoundedRectangle (r, corner, 1.1f);
            }

            // Icon + label centered together
            const float fontSize = std::clamp (r.getHeight() * 0.34f, 10.5f, 15.0f);
            auto font = DoctorMixLookAndFeel::makeFont (fontSize, isActive ? juce::Font::bold : juce::Font::plain);
            g.setFont (font);

            const juce::String label = juce::String::fromUTF8 (meta.label);
            const float iconSize = std::clamp (r.getHeight() * 0.54f, 16.0f, 26.0f);
            const float textW = juce::GlyphArrangement::getStringWidth (font, label);
            const float gap = 7.0f;
            const float contentW = iconSize + gap + textW;
            const float startX = r.getCentreX() - contentW * 0.5f;

            const auto iconRect = juce::Rectangle<float> (startX, r.getCentreY() - iconSize * 0.5f, iconSize, iconSize);
            DoctorMixLookAndFeel::drawIcon (g, meta.icon, iconRect, isActive ? Colors::kGoldBright : Colors::kSilverBright);

            g.setColour (isActive ? Colors::kGoldBright : (isHover ? juce::Colours::white : Colors::kSilverBright));
            g.drawText (label,
                        juce::Rectangle<float> (startX + iconSize + gap, r.getY(), textW + 6.0f, r.getHeight()),
                        juce::Justification::centredLeft, true);
        }
    }
}
