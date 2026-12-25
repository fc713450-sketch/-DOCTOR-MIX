#include "MeterComponent.h"
#include "CustomLookAndFeel.h"
#include "../Utilities/ColorPalette.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    void MeterComponent::updateFromSnapshot (const AnalysisSnapshot& snapshot)
    {
        if (snapshot.state == AnalysisState::Completed && snapshot.hasValidData)
        {
            leftDb       = snapshot.levels.peakLeftDb;
            rightDb      = snapshot.levels.peakRightDb;
            holdLeftDb   = snapshot.levels.peakLeftDb;
            holdRightDb  = snapshot.levels.peakRightDb;
            readoutDb    = snapshot.levels.peakMaxDb;
            clippingFlag = snapshot.levels.clippingDetected;
        }
        else
        {
            leftDb  = snapshot.livePeakLeftDb;
            rightDb = snapshot.livePeakRightDb;

            holdLeftDb  = (leftDb > holdLeftDb)   ? leftDb  : std::max (leftDb,  holdLeftDb - 0.35f);
            holdRightDb = (rightDb > holdRightDb) ? rightDb : std::max (rightDb, holdRightDb - 0.35f);

            readoutDb    = std::max (holdLeftDb, holdRightDb);
            clippingFlag = (readoutDb >= -0.05f) || snapshot.levels.clippingDetected;
        }

        repaint();
    }

    void MeterComponent::drawBar (juce::Graphics& g, juce::Rectangle<float> col, float levelDb, float holdDb) const
    {
        constexpr int numSegments = 30;
        constexpr float minDb = -36.0f;
        constexpr float maxDb = 0.0f;

        const float gap = std::max (1.2f, col.getHeight() * 0.008f);
        const float segH = (col.getHeight() - gap * (numSegments - 1)) / static_cast<float> (numSegments);

        const float normLevel = std::clamp ((levelDb - minDb) / (maxDb - minDb), 0.0f, 1.0f);
        const float normHold  = std::clamp ((holdDb - minDb) / (maxDb - minDb), 0.0f, 1.0f);
        const int litCount = static_cast<int> (std::round (normLevel * numSegments));
        const int holdIdx  = (holdDb > minDb + 0.5f) ? std::clamp (static_cast<int> (std::floor (normHold * numSegments)), 0, numSegments - 1) : -1;

        for (int i = 0; i < numSegments; ++i)
        {
            const float segY = col.getBottom() - (i + 1) * segH - i * gap;
            const auto segRect = juce::Rectangle<float> (col.getX(), segY, col.getWidth(), segH);

            const float frac = static_cast<float> (i) / static_cast<float> (numSegments - 1);
            juce::Colour onCol = Colors::kMeterGreen;
            if (frac >= 0.88f)      onCol = Colors::kMeterRed;
            else if (frac >= 0.72f) onCol = Colors::kMeterOrange;
            else if (frac >= 0.52f) onCol = Colors::kMeterYellow;

            const bool isLit  = (i < litCount);
            const bool isHold = (i == holdIdx);

            if (isLit || isHold)
            {
                g.setColour (onCol);
                g.fillRoundedRectangle (segRect, 1.0f);
                g.setColour (juce::Colours::white.withAlpha (isHold ? 0.45f : 0.14f));
                g.fillRoundedRectangle (segRect.reduced (1.0f, 0.5f), 0.5f);
            }
            else
            {
                g.setColour (Colors::kMeterOff);
                g.fillRoundedRectangle (segRect, 1.0f);
            }
        }
    }

    void MeterComponent::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        DoctorMixLookAndFeel::drawMetallicCard (g, bounds, 9.0f, false, false);

        const float padX = std::clamp (bounds.getWidth() * 0.09f, 8.0f, 16.0f);
        const float titleH = std::clamp (bounds.getHeight() * 0.12f, 22.0f, 34.0f);

        g.setColour (Colors::kSilverBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (bounds.getWidth() * 0.10f, 11.5f, 16.0f), juce::Font::plain));
        g.drawText ("Nivel General",
                    juce::Rectangle<float> (4.0f, 4.0f, bounds.getWidth() - 8.0f, titleH),
                    juce::Justification::centred, true);

        const float readoutH = std::clamp (bounds.getHeight() * 0.145f, 26.0f, 38.0f);
        const float readoutBottomPad = 10.0f;
        const float lrLabelH = 18.0f;

        const float meterTop = titleH + 6.0f;
        const float meterBottom = bounds.getBottom() - readoutH - readoutBottomPad - lrLabelH - 6.0f;
        const float meterH = std::max (40.0f, meterBottom - meterTop);

        const float scaleW = 28.0f;
        const float barAreaW = bounds.getWidth() - 2.0f * padX - scaleW - 6.0f;
        const float barGap = std::clamp (barAreaW * 0.16f, 6.0f, 14.0f);
        const float barW = std::max (12.0f, (barAreaW - barGap) * 0.5f);

        const auto leftBar  = juce::Rectangle<float> (padX, meterTop, barW, meterH);
        const auto rightBar = juce::Rectangle<float> (padX + barW + barGap, meterTop, barW, meterH);

        drawBar (g, leftBar, leftDb, holdLeftDb);
        drawBar (g, rightBar, rightDb, holdRightDb);

        // Scale numbers on right
        const int ticks[] = { 0, -6, -12, -18, -24, -30, -36 };
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (bounds.getWidth() * 0.068f, 9.0f, 11.5f), juce::Font::plain));
        const float scaleX = rightBar.getRight() + 5.0f;
        for (int db : ticks)
        {
            const float norm = (static_cast<float> (db) + 36.0f) / 36.0f;
            const float y = meterBottom - norm * meterH;
            g.setColour (Colors::kSilverText);
            g.drawText (juce::String (db),
                        juce::Rectangle<float> (scaleX, y - 7.0f, scaleW, 14.0f),
                        juce::Justification::centredLeft, false);
        }

        // L / R labels
        g.setColour (Colors::kSilverBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (bounds.getWidth() * 0.08f, 10.5f, 13.0f), juce::Font::bold));
        g.drawText ("L", juce::Rectangle<float> (leftBar.getX(), meterBottom + 2.0f, leftBar.getWidth(), lrLabelH), juce::Justification::centred, false);
        g.drawText ("R", juce::Rectangle<float> (rightBar.getX(), meterBottom + 2.0f, rightBar.getWidth(), lrLabelH), juce::Justification::centred, false);

        // Bottom recessed readout box
        const auto readoutRect = juce::Rectangle<float> (padX, bounds.getBottom() - readoutH - readoutBottomPad,
                                                         bounds.getWidth() - 2.0f * padX, readoutH);
        DoctorMixLookAndFeel::drawMetallicCard (g, readoutRect, 5.0f, clippingFlag, true);

        const juce::String dbText = (readoutDb <= -90.0f)
            ? juce::String::fromUTF8 ("-\xE2\x88\x9E dB")
            : juce::String (readoutDb, 1) + " dB";

        g.setColour (clippingFlag ? Colors::kMeterRed : Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (readoutH * 0.56f, 13.0f, 19.0f), juce::Font::bold));
        g.drawText (dbText, readoutRect, juce::Justification::centred, true);
    }
}
