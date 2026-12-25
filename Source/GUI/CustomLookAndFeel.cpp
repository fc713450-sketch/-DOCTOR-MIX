#include "CustomLookAndFeel.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    DoctorMixLookAndFeel::DoctorMixLookAndFeel()
    {
        setColour (juce::PopupMenu::backgroundColourId, Colors::kBgCardBottom);
        setColour (juce::PopupMenu::textColourId, Colors::kSilverBright);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Colors::kBgTabActiveTop);
        setColour (juce::PopupMenu::highlightedTextColourId, Colors::kGoldBright);
        setColour (juce::ComboBox::textColourId, Colors::kSilverBright);
        setColour (juce::ComboBox::backgroundColourId, Colors::kBgRecessed);
        setColour (juce::ComboBox::outlineColourId, Colors::kBorderOuter);
        setColour (juce::TextEditor::backgroundColourId, Colors::kBgRecessed);
        setColour (juce::TextEditor::textColourId, Colors::kSilverText);
        setColour (juce::TextEditor::outlineColourId, Colors::kBorderMetalDark);
    }

    juce::Font DoctorMixLookAndFeel::makeFont (float height, int styleFlags)
    {
        return juce::Font (juce::FontOptions (height, styleFlags));
    }

    void DoctorMixLookAndFeel::drawMetallicCard (juce::Graphics& g,
                                                 juce::Rectangle<float> bounds,
                                                 float cornerRadius,
                                                 bool goldBorder,
                                                 bool recessed)
    {
        const auto inner = bounds.reduced (0.75f);

        // Optional soft gold outer halo
        if (goldBorder)
        {
            g.setColour (Colors::kGoldGlow.withAlpha (0.28f));
            g.drawRoundedRectangle (inner.expanded (1.2f), cornerRadius + 1.0f, 2.2f);
        }

        // Fill gradient
        juce::ColourGradient bg (recessed ? Colors::kBgDeepest : Colors::kBgCardTop,
                                 inner.getTopLeft(),
                                 recessed ? Colors::kBgDark : Colors::kBgCardBottom,
                                 inner.getBottomLeft(),
                                 false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (inner, cornerRadius);

        // Subtle top inner sheen
        if (! recessed)
        {
            juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.06f),
                                        inner.getTopLeft(),
                                        juce::Colours::transparentWhite,
                                        juce::Point<float> (inner.getCentreX(), inner.getY() + inner.getHeight() * 0.35f),
                                        false);
            g.setGradientFill (sheen);
            g.fillRoundedRectangle (inner.reduced (1.0f), std::max (1.0f, cornerRadius - 1.0f));
        }

        // Metallic border gradient
        juce::ColourGradient borderGrad (
            goldBorder ? Colors::kGoldBright : Colors::kBorderMetalLight.withAlpha (0.85f),
            inner.getTopLeft(),
            goldBorder ? Colors::kGoldDeep : Colors::kBorderMetalDark,
            inner.getBottomRight(),
            false);
        if (goldBorder)
        {
            borderGrad.addColour (0.45, Colors::kGoldPrimary);
            borderGrad.addColour (0.80, Colors::kGoldMid);
        }
        else
        {
            borderGrad.addColour (0.50, Colors::kBorderOuter.withAlpha (0.75f));
        }

        g.setGradientFill (borderGrad);
        g.drawRoundedRectangle (inner, cornerRadius, goldBorder ? 1.45f : 1.05f);
    }

    void DoctorMixLookAndFeel::drawGoldDivider (juce::Graphics& g,
                                                float x1, float x2, float y,
                                                bool centerGlow)
    {
        const float mid = 0.5f * (x1 + x2);
        juce::ColourGradient lineGrad (Colors::kGoldDeep.withAlpha (0.12f), x1, y,
                                       Colors::kGoldDeep.withAlpha (0.12f), x2, y, false);
        lineGrad.addColour (0.5, centerGlow ? Colors::kGoldBright.withAlpha (0.85f) : Colors::kGoldPrimary.withAlpha (0.55f));
        g.setGradientFill (lineGrad);
        g.fillRect (x1, y, x2 - x1, 1.0f);

        if (centerGlow)
        {
            juce::ColourGradient glow (Colors::kGoldPrimary.withAlpha (0.35f), mid, y,
                                       juce::Colours::transparentBlack, mid + (x2 - x1) * 0.35f, y, true);
            g.setGradientFill (glow);
            g.fillEllipse (mid - (x2 - x1) * 0.25f, y - 3.0f, (x2 - x1) * 0.5f, 6.0f);
        }
    }

    void DoctorMixLookAndFeel::drawIcon (juce::Graphics& g,
                                         VectorIcon icon,
                                         juce::Rectangle<float> r,
                                         juce::Colour colour)
    {
        g.setColour (colour);
        const float cx = r.getCentreX();
        const float cy = r.getCentreY();
        const float w = r.getWidth();
        const float h = r.getHeight();
        const float stroke = std::max (1.2f, std::min (w, h) * 0.085f);

        switch (icon)
        {
            case VectorIcon::BarChart:
            {
                const float bw = w * 0.20f;
                const float gap = w * 0.09f;
                const float baseY = r.getBottom() - h * 0.14f;
                g.fillRoundedRectangle (cx - bw * 1.5f - gap, baseY - h * 0.42f, bw, h * 0.42f, 1.0f);
                g.fillRoundedRectangle (cx - bw * 0.5f,       baseY - h * 0.72f, bw, h * 0.72f, 1.0f);
                g.fillRoundedRectangle (cx + bw * 0.5f + gap, baseY - h * 0.55f, bw, h * 0.55f, 1.0f);
                break;
            }
            case VectorIcon::Microphone:
            {
                const float mw = w * 0.34f;
                const float mh = h * 0.48f;
                g.fillRoundedRectangle (cx - mw * 0.5f, r.getY() + h * 0.10f, mw, mh, mw * 0.5f);
                juce::Path cup;
                cup.addArc (cx - w * 0.30f, r.getY() + h * 0.26f, w * 0.60f, h * 0.44f,
                            juce::MathConstants<float>::halfPi, juce::MathConstants<float>::pi * 1.5f, true);
                g.strokePath (cup, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.drawLine (cx, r.getY() + h * 0.70f, cx, r.getBottom() - h * 0.12f, stroke);
                g.drawLine (cx - w * 0.20f, r.getBottom() - h * 0.12f, cx + w * 0.20f, r.getBottom() - h * 0.12f, stroke);
                break;
            }
            case VectorIcon::MusicNote:
            {
                juce::Path note;
                const float xStem = cx + w * 0.08f;
                note.startNewSubPath (xStem, r.getBottom() - h * 0.24f);
                note.lineTo (xStem, r.getY() + h * 0.15f);
                note.quadraticTo (xStem + w * 0.30f, r.getY() + h * 0.22f,
                                  xStem + w * 0.24f, r.getY() + h * 0.44f);
                g.strokePath (note, juce::PathStrokeType (stroke * 1.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.fillEllipse (cx - w * 0.28f, r.getBottom() - h * 0.38f, w * 0.39f, h * 0.26f);
                break;
            }
            case VectorIcon::Waveform:
            {
                const float heights[7] = { 0.18f, 0.36f, 0.62f, 0.88f, 0.56f, 0.34f, 0.18f };
                const float step = w * 0.135f;
                const float startX = cx - step * 3.0f;
                for (int i = 0; i < 7; ++i)
                {
                    const float barH = h * heights[i] * 0.85f;
                    g.fillRoundedRectangle (startX + i * step - stroke * 0.45f, cy - barH * 0.5f,
                                            std::max (1.2f, stroke * 0.9f), barH, 1.0f);
                }
                break;
            }
            case VectorIcon::StereoCircles:
            {
                const float diam = std::min (w * 0.56f, h * 0.66f);
                const float off = diam * 0.28f;
                g.drawEllipse (cx - diam * 0.5f - off, cy - diam * 0.5f, diam, diam, stroke);
                g.drawEllipse (cx - diam * 0.5f + off, cy - diam * 0.5f, diam, diam, stroke);
                break;
            }
            case VectorIcon::ReportUser:
            {
                const float headD = std::min (w, h) * 0.34f;
                g.fillEllipse (cx - headD * 0.5f, r.getY() + h * 0.14f, headD, headD);
                juce::Path body;
                body.addRoundedRectangle (cx - w * 0.28f, r.getY() + h * 0.52f, w * 0.56f, h * 0.36f,
                                          w * 0.14f, w * 0.14f, true, true, false, false);
                g.fillPath (body);
                break;
            }
            case VectorIcon::BassClef:
            {
                juce::Path clef;
                clef.startNewSubPath (cx - w * 0.18f, cy - h * 0.20f);
                clef.cubicTo (cx + w * 0.26f, cy - h * 0.44f,
                              cx + w * 0.30f, cy + h * 0.16f,
                              cx - w * 0.22f, cy + h * 0.36f);
                g.strokePath (clef, juce::PathStrokeType (stroke * 1.15f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                const float dotD = stroke * 2.1f;
                g.fillEllipse (cx - w * 0.24f, cy - h * 0.26f, dotD, dotD);
                g.fillEllipse (cx + w * 0.22f, cy - h * 0.24f, dotD * 0.72f, dotD * 0.72f);
                g.fillEllipse (cx + w * 0.22f, cy + h * 0.01f, dotD * 0.72f, dotD * 0.72f);
                break;
            }
            case VectorIcon::SunHighs:
            {
                const float rad = std::min (w, h) * 0.22f;
                g.drawEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, stroke);
                for (int i = 0; i < 8; ++i)
                {
                    const float a = static_cast<float> (i) * juce::MathConstants<float>::pi * 0.25f;
                    const float r1 = rad * 1.35f;
                    const float r2 = std::min (w, h) * 0.44f;
                    g.drawLine (cx + std::cos (a) * r1, cy + std::sin (a) * r1,
                                cx + std::cos (a) * r2, cy + std::sin (a) * r2, stroke);
                }
                break;
            }
            case VectorIcon::PulseLine:
            {
                juce::Path p;
                p.startNewSubPath (r.getX() + w * 0.06f, cy);
                p.lineTo (r.getX() + w * 0.26f, cy);
                p.lineTo (r.getX() + w * 0.38f, r.getY() + h * 0.20f);
                p.lineTo (r.getX() + w * 0.52f, r.getBottom() - h * 0.18f);
                p.lineTo (r.getX() + w * 0.64f, r.getY() + h * 0.36f);
                p.lineTo (r.getX() + w * 0.74f, cy);
                p.lineTo (r.getRight() - w * 0.06f, cy);
                g.strokePath (p, juce::PathStrokeType (stroke * 1.05f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                break;
            }
            case VectorIcon::CompressionDiscs:
            {
                const float dw = w * 0.62f;
                const float dh = h * 0.22f;
                g.drawEllipse (cx - dw * 0.5f, r.getY() + h * 0.16f, dw, dh, stroke);
                juce::Path arc1;
                arc1.addArc (cx - dw * 0.5f, r.getY() + h * 0.36f, dw, dh, 0.0f, juce::MathConstants<float>::pi, true);
                g.strokePath (arc1, juce::PathStrokeType (stroke));
                juce::Path arc2;
                arc2.addArc (cx - dw * 0.5f, r.getY() + h * 0.56f, dw, dh, 0.0f, juce::MathConstants<float>::pi, true);
                g.strokePath (arc2, juce::PathStrokeType (stroke));
                g.drawLine (cx - dw * 0.5f, r.getY() + h * 0.27f, cx - dw * 0.5f, r.getY() + h * 0.67f, stroke);
                g.drawLine (cx + dw * 0.5f, r.getY() + h * 0.27f, cx + dw * 0.5f, r.getY() + h * 0.67f, stroke);
                break;
            }
            case VectorIcon::LightBulb:
            {
                const float bw = w * 0.52f;
                const float bh = h * 0.52f;
                g.drawEllipse (cx - bw * 0.5f, r.getY() + h * 0.10f, bw, bh, stroke * 1.15f);
                g.fillRoundedRectangle (cx - w * 0.16f, r.getY() + h * 0.62f, w * 0.32f, h * 0.16f, 2.0f);
                g.drawLine (cx - w * 0.11f, r.getY() + h * 0.84f, cx + w * 0.11f, r.getY() + h * 0.84f, stroke * 1.15f);
                // Filament
                g.drawLine (cx - w * 0.09f, r.getY() + h * 0.38f, cx, r.getY() + h * 0.26f, stroke * 0.9f);
                g.drawLine (cx, r.getY() + h * 0.26f, cx + w * 0.09f, r.getY() + h * 0.38f, stroke * 0.9f);
                break;
            }
            case VectorIcon::Crown:
            {
                juce::Path crown;
                crown.startNewSubPath (r.getX() + w * 0.12f, r.getBottom() - h * 0.20f);
                crown.lineTo (r.getX() + w * 0.06f, r.getY() + h * 0.32f);
                crown.lineTo (r.getX() + w * 0.30f, r.getY() + h * 0.54f);
                crown.lineTo (cx,                     r.getY() + h * 0.14f);
                crown.lineTo (r.getRight() - w * 0.30f, r.getY() + h * 0.54f);
                crown.lineTo (r.getRight() - w * 0.06f, r.getY() + h * 0.32f);
                crown.lineTo (r.getRight() - w * 0.12f, r.getBottom() - h * 0.20f);
                crown.closeSubPath();
                g.fillPath (crown);
                g.fillRoundedRectangle (r.getX() + w * 0.12f, r.getBottom() - h * 0.16f, w * 0.76f, h * 0.10f, 1.5f);
                break;
            }
        }
    }

    void DoctorMixLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                             int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                             juce::ComboBox& box)
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.75f);
        const float corner = 6.0f;

        juce::ColourGradient fill (juce::Colour (0xFF202228), bounds.getTopLeft(),
                                   juce::Colour (0xFF0A0B0E), bounds.getBottomLeft(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (bounds, corner);

        const bool focused = box.hasKeyboardFocus (true) || box.isPopupActive() || isButtonDown;
        juce::ColourGradient border (focused ? Colors::kGoldBright : Colors::kBorderMetalLight.withAlpha (0.85f),
                                     bounds.getTopLeft(),
                                     focused ? Colors::kGoldDeep : Colors::kBorderMetalDark,
                                     bounds.getBottomRight(), false);
        g.setGradientFill (border);
        g.drawRoundedRectangle (bounds, corner, focused ? 1.4f : 1.05f);

        // Down arrow chevron on right
        const float ax = static_cast<float> (width) - 16.0f;
        const float ay = static_cast<float> (height) * 0.5f;
        juce::Path tri;
        tri.addTriangle (ax - 4.5f, ay - 2.5f, ax + 4.5f, ay - 2.5f, ax, ay + 3.5f);
        g.setColour (focused ? Colors::kGoldBright : Colors::kSilverBright);
        g.fillPath (tri);
    }

    void DoctorMixLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
    {
        label.setBounds (10, 1, box.getWidth() - 32, box.getHeight() - 2);
        label.setFont (makeFont (std::clamp (box.getHeight() * 0.44f, 11.5f, 15.0f), juce::Font::plain));
        label.setJustificationType (juce::Justification::centredLeft);
    }

    void DoctorMixLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
    {
        g.fillAll (Colors::kBgCardBottom);
        g.setColour (Colors::kGoldMid.withAlpha (0.75f));
        g.drawRect (0, 0, width, height, 1);
    }

    void DoctorMixLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area,
                                                  bool isSeparator, bool isActive, bool isHighlighted,
                                                  bool isTicked, bool /*hasSubMenu*/,
                                                  const juce::String& text, const juce::String& /*shortcutKeyText*/,
                                                  const juce::Drawable* /*icon*/, const juce::Colour* /*textColour*/)
    {
        if (isSeparator)
        {
            g.setColour (Colors::kBorderSubtle);
            g.fillRect (area.reduced (8, area.getHeight() / 2));
            return;
        }

        auto r = area.reduced (2, 1);
        if (isHighlighted && isActive)
        {
            juce::ColourGradient hi (Colors::kBgTabActiveTop, r.toFloat().getTopLeft(),
                                     Colors::kBgTabActiveBot, r.toFloat().getBottomLeft(), false);
            g.setGradientFill (hi);
            g.fillRoundedRectangle (r.toFloat(), 4.0f);
            g.setColour (Colors::kGoldPrimary.withAlpha (0.65f));
            g.drawRoundedRectangle (r.toFloat(), 4.0f, 1.0f);
        }

        g.setColour (isHighlighted ? Colors::kGoldBright : (isTicked ? Colors::kGoldPrimary : Colors::kSilverText));
        g.setFont (makeFont (13.0f, isTicked ? juce::Font::bold : juce::Font::plain));
        g.drawText (text, r.reduced (10, 0), juce::Justification::centredLeft, true);
    }

    void DoctorMixLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                     const juce::Colour& /*backgroundColour*/,
                                                     bool shouldDrawButtonAsHighlighted,
                                                     bool shouldDrawButtonAsDown)
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (0.75f);
        const bool isGold = button.getProperties().contains ("goldStyle");
        const float corner = 6.0f;

        if (isGold)
        {
            juce::ColourGradient bg (shouldDrawButtonAsDown ? Colors::kGoldDeep : (shouldDrawButtonAsHighlighted ? Colors::kGoldBright : Colors::kGoldPrimary),
                                     bounds.getTopLeft(),
                                     shouldDrawButtonAsDown ? juce::Colour (0xFF5A3D0C) : Colors::kGoldMid,
                                     bounds.getBottomLeft(), false);
            g.setGradientFill (bg);
            g.fillRoundedRectangle (bounds, corner);
            g.setColour (Colors::kGoldBright.withAlpha (0.75f));
            g.drawRoundedRectangle (bounds, corner, 1.0f);
        }
        else
        {
            juce::ColourGradient bg (shouldDrawButtonAsHighlighted ? juce::Colour (0xFF2B2E36) : Colors::kBgTabInactiveTop,
                                     bounds.getTopLeft(),
                                     shouldDrawButtonAsDown ? Colors::kBgDeepest : Colors::kBgTabInactiveBot,
                                     bounds.getBottomLeft(), false);
            g.setGradientFill (bg);
            g.fillRoundedRectangle (bounds, corner);
            g.setColour (shouldDrawButtonAsHighlighted ? Colors::kGoldPrimary : Colors::kBorderOuter);
            g.drawRoundedRectangle (bounds, corner, 1.0f);
        }
    }

    void DoctorMixLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                               bool /*shouldDrawButtonAsHighlighted*/,
                                               bool /*shouldDrawButtonAsDown*/)
    {
        const bool isGold = button.getProperties().contains ("goldStyle");
        g.setColour (isGold ? juce::Colour (0xFF141008) : Colors::kSilverBright);
        g.setFont (makeFont (std::clamp (button.getHeight() * 0.42f, 11.5f, 14.5f), juce::Font::bold));
        g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, true);
    }

    void DoctorMixLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar& /*scrollbar*/,
                                                int x, int y, int width, int height,
                                                bool isScrollbarVertical, int thumbStartPosition,
                                                int thumbSize, bool isMouseOver, bool /*isMouseDown*/)
    {
        g.setColour (Colors::kBgDeepest.withAlpha (0.5f));
        g.fillRoundedRectangle (static_cast<float> (x), static_cast<float> (y),
                                static_cast<float> (width), static_cast<float> (height), 3.0f);
        g.setColour (isMouseOver ? Colors::kGoldPrimary : Colors::kBorderOuter.withAlpha (0.65f));
        if (isScrollbarVertical)
            g.fillRoundedRectangle (static_cast<float> (x + 2), static_cast<float> (thumbStartPosition),
                                    static_cast<float> (std::max (2, width - 4)), static_cast<float> (thumbSize), 3.0f);
        else
            g.fillRoundedRectangle (static_cast<float> (thumbStartPosition), static_cast<float> (y + 2),
                                    static_cast<float> (thumbSize), static_cast<float> (std::max (2, height - 4)), 3.0f);
    }
}
