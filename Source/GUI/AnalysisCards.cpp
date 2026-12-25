#include "AnalysisCards.h"
#include "../Utilities/ColorPalette.h"
#include <algorithm>

namespace DoctorMix
{
    DiagnosticCard::DiagnosticCard (VectorIcon icon, const juce::String& defaultTitle)
        : cardIcon (icon)
    {
        diagnosis.title = defaultTitle.toStdString();
        diagnosis.statusText = "Sin Datos";
        diagnosis.detailText = "Esperando audio";
        diagnosis.status = StatusLevel::Unknown;
        diagnosis.meter01 = 0.0f;
    }

    void DiagnosticCard::setDiagnosis (const CardDiagnosis& d)
    {
        diagnosis = d;
        repaint();
    }

    void DiagnosticCard::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        const float w = bounds.getWidth();
        const float h = bounds.getHeight();
        DoctorMixLookAndFeel::drawMetallicCard (g, bounds, 9.0f, false, false);

        const float padX = std::clamp (w * 0.06f, 8.0f, 14.0f);
        const float padTop = std::clamp (h * 0.07f, 6.0f, 11.0f);
        const float iconSz = std::clamp (h * 0.22f, 16.0f, 28.0f);

        // Top-left icon
        DoctorMixLookAndFeel::drawIcon (g, cardIcon,
                                        juce::Rectangle<float> (padX, padTop, iconSz, iconSz),
                                        cardIcon == VectorIcon::PulseLine || cardIcon == VectorIcon::CompressionDiscs
                                            ? Colors::kGoldBright.withAlpha (0.85f)
                                            : Colors::kSilverBright);

        // Card title centered-left beside icon
        const float titleSize = std::clamp (h * 0.135f, 10.5f, 15.5f);
        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (titleSize, juce::Font::plain));
        g.drawText (juce::String::fromUTF8 (diagnosis.title.c_str()),
                    juce::Rectangle<float> (padX + iconSz + 6.0f, padTop, w - 2.0f * padX - iconSz - 6.0f, iconSz),
                    juce::Justification::centred, true);

        // Colored status headline
        const juce::Colour statusCol = Colors::getStatusColour (diagnosis.status);
        const float statusSize = std::clamp (h * 0.18f, 13.0f, 21.0f);
        g.setColour (statusCol);
        g.setFont (DoctorMixLookAndFeel::makeFont (statusSize, juce::Font::bold));
        const float statusY = padTop + iconSz + h * 0.03f;
        g.drawText (juce::String::fromUTF8 (diagnosis.statusText.c_str()),
                    juce::Rectangle<float> (padX, statusY, w - 2.0f * padX, h * 0.23f),
                    juce::Justification::centred, true);

        // Detail subtitle
        const float barH = std::clamp (h * 0.085f, 6.5f, 10.0f);
        const float barY = h - barH - std::clamp (h * 0.09f, 7.0f, 13.0f);
        const float detailTop = statusY + h * 0.21f;
        const float detailH = std::max (14.0f, barY - detailTop - 4.0f);
        const float detailSize = std::clamp (h * 0.105f, 9.5f, 12.5f);

        g.setColour (Colors::kSilverText.withAlpha (0.90f));
        g.setFont (DoctorMixLookAndFeel::makeFont (detailSize, juce::Font::plain));
        g.drawFittedText (juce::String::fromUTF8 (diagnosis.detailText.c_str()),
                          juce::Rectangle<float> (padX, detailTop, w - 2.0f * padX, detailH).toNearestInt(),
                          juce::Justification::centred, 2, 0.85f);

        // Bottom horizontal status bar
        const auto track = juce::Rectangle<float> (padX, barY, w - 2.0f * padX, barH);
        g.setColour (Colors::kBgDeepest);
        g.fillRoundedRectangle (track, barH * 0.5f);
        g.setColour (Colors::kBorderSubtle);
        g.drawRoundedRectangle (track, barH * 0.5f, 0.8f);

        const float fillFrac = std::clamp (diagnosis.meter01, 0.0f, 1.0f);
        if (fillFrac > 0.01f)
        {
            const auto fillRect = juce::Rectangle<float> (track.getX() + 1.0f, track.getY() + 1.0f,
                                                          std::max (barH, (track.getWidth() - 2.0f) * fillFrac),
                                                          track.getHeight() - 2.0f);
            juce::ColourGradient barGrad (statusCol.brighter (0.18f), fillRect.getTopLeft(),
                                          Colors::getStatusDarkColour (diagnosis.status), fillRect.getBottomRight(),
                                          false);
            g.setGradientFill (barGrad);
            g.fillRoundedRectangle (fillRect, (barH - 2.0f) * 0.5f);
        }
    }

    // -------------------------------------------------------------------------
    void AdviceCard::setAdvice (const std::string& summary, const std::string& action)
    {
        summaryText = juce::String::fromUTF8 (summary.c_str());
        actionText  = juce::String::fromUTF8 (action.c_str());
        repaint();
    }

    void AdviceCard::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        const float w = bounds.getWidth();
        const float h = bounds.getHeight();
        DoctorMixLookAndFeel::drawMetallicCard (g, bounds, 9.0f, true, false);

        const float padX = std::clamp (w * 0.075f, 12.0f, 18.0f);
        const float topY = std::clamp (h * 0.06f, 10.0f, 16.0f);
        const float iconSz = std::clamp (h * 0.13f, 22.0f, 34.0f);

        // Soft gold glow behind lightbulb
        g.setColour (Colors::kGoldGlow.withAlpha (0.35f));
        g.fillEllipse (padX - 3.0f, topY - 3.0f, iconSz + 6.0f, iconSz + 6.0f);
        DoctorMixLookAndFeel::drawIcon (g, VectorIcon::LightBulb,
                                        juce::Rectangle<float> (padX, topY, iconSz, iconSz),
                                        Colors::kGoldBright);

        const float titleSize = std::clamp (w * 0.088f, 13.5f, 19.0f);
        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (titleSize, juce::Font::bold));
        g.drawText ("Nuestro Consejo",
                    juce::Rectangle<float> (padX + iconSz + 8.0f, topY, w - 2.0f * padX - iconSz - 8.0f, iconSz),
                    juce::Justification::centredLeft, true);

        const float dividerY = topY + iconSz + 6.0f;
        DoctorMixLookAndFeel::drawGoldDivider (g, padX, w - padX, dividerY, false);

        // Main advice narrative
        const float bodySize = std::clamp (h * 0.056f, 11.0f, 14.5f);
        const float bottomReserve = std::clamp (h * 0.34f, 66.0f, 106.0f);
        const auto bodyRect = juce::Rectangle<float> (padX, dividerY + 8.0f, w - 2.0f * padX,
                                                      std::max (36.0f, h - dividerY - bottomReserve - 16.0f));
        g.setColour (Colors::kSilverBright.withAlpha (0.94f));
        g.setFont (DoctorMixLookAndFeel::makeFont (bodySize, juce::Font::plain));
        g.drawFittedText (summaryText, bodyRect.toNearestInt(), juce::Justification::topLeft, 8, 0.90f);

        // Bottom recommendation block
        const float recY = h - bottomReserve;
        DoctorMixLookAndFeel::drawGoldDivider (g, padX, w - padX, recY - 6.0f, false);

        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (bodySize * 1.05f, 11.5f, 15.0f), juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("Recomendaci\xC3\xB3n:"),
                    juce::Rectangle<float> (padX, recY, w - 2.0f * padX, 20.0f),
                    juce::Justification::centredLeft, false);

        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (bodySize, juce::Font::plain));
        g.drawFittedText (actionText,
                          juce::Rectangle<float> (padX, recY + 20.0f, w - 2.0f * padX, bottomReserve - 28.0f).toNearestInt(),
                          juce::Justification::topLeft, 4, 0.90f);
    }
}
