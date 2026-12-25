#include "SpectrumComponent.h"
#include "CustomLookAndFeel.h"
#include "../Utilities/ColorPalette.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    SpectrumComponent::SpectrumComponent (bool expandedFrequencyView)
        : expandedView (expandedFrequencyView)
    {
        displayDb.fill (DSPConstants::kMinDb);
        peakHoldDb.fill (DSPConstants::kMinDb);
        midDb.fill (DSPConstants::kMinDb);
        sideDb.fill (DSPConstants::kMinDb);
    }

    void SpectrumComponent::updateFromSnapshot (const AnalysisSnapshot& snapshot)
    {
        // When completed and valid, display the session-averaged spectrum so the analysis snapshot stays rock-solid;
        // while Idle or Analyzing, display the smooth real-time FFT spectrum!
        if (snapshot.state == AnalysisState::Completed && snapshot.hasValidData)
        {
            displayDb = snapshot.avgSpectrumDb;
            hasAvgCurve = true;
        }
        else
        {
            displayDb = snapshot.liveSpectrumDb;
            hasAvgCurve = false;
        }

        peakHoldDb = snapshot.peakHoldSpectrumDb;
        midDb      = snapshot.midSpectrumDb;
        sideDb     = snapshot.sideSpectrumDb;

        float maxVal = DSPConstants::kMinDb;
        for (float v : displayDb)
            maxVal = std::max (maxVal, v);
        hasSignal = (maxVal > DSPConstants::kMinDb + 1.0f);

        repaint();
    }

    float SpectrumComponent::freqToX (float freqHz, const juce::Rectangle<float>& plot) const
    {
        const float clamped = std::clamp (freqHz, DSPConstants::kMinFrequencyHz, DSPConstants::kMaxFrequencyHz);
        const float norm = std::log (clamped / DSPConstants::kMinFrequencyHz)
                         / std::log (DSPConstants::kMaxFrequencyHz / DSPConstants::kMinFrequencyHz);
        return plot.getX() + norm * plot.getWidth();
    }

    float SpectrumComponent::dbToY (float db, const juce::Rectangle<float>& plot) const
    {
        const float clamped = std::clamp (db, DSPConstants::kMinDb, DSPConstants::kMaxDb);
        const float norm = (clamped - DSPConstants::kMinDb) / (DSPConstants::kMaxDb - DSPConstants::kMinDb);
        return plot.getBottom() - norm * plot.getHeight();
    }

    juce::Path SpectrumComponent::buildCurvePath (const std::array<float, DSPConstants::kSpectrumPoints>& data,
                                                  const juce::Rectangle<float>& plot) const
    {
        juce::Path path;
        constexpr int N = DSPConstants::kSpectrumPoints;

        auto xAt = [&] (int i) {
            const float norm = static_cast<float> (i) / static_cast<float> (N - 1);
            return plot.getX() + norm * plot.getWidth();
        };
        auto yAt = [&] (int i) {
            return dbToY (data[static_cast<size_t> (i)], plot);
        };

        path.startNewSubPath (xAt (0), yAt (0));
        for (int i = 1; i < N - 1; ++i)
        {
            const float xc = 0.5f * (xAt (i) + xAt (i + 1));
            const float yc = 0.5f * (yAt (i) + yAt (i + 1));
            path.quadraticTo (xAt (i), yAt (i), xc, yc);
        }
        path.lineTo (xAt (N - 1), yAt (N - 1));
        return path;
    }

    void SpectrumComponent::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();
        DoctorMixLookAndFeel::drawMetallicCard (g, bounds, 9.0f, false, false);

        const float padX = std::clamp (bounds.getWidth() * 0.022f, 12.0f, 20.0f);
        const float headerH = std::clamp (bounds.getHeight() * 0.14f, 26.0f, 38.0f);

        // Header icon + title
        const float iconSz = std::clamp (headerH * 0.62f, 14.0f, 20.0f);
        DoctorMixLookAndFeel::drawIcon (g, VectorIcon::Waveform,
                                        juce::Rectangle<float> (padX, (headerH - iconSz) * 0.5f + 3.0f, iconSz, iconSz),
                                        Colors::kSilverBright);

        g.setColour (Colors::kSilverBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (headerH * 0.48f, 12.0f, 17.0f), juce::Font::plain));
        g.drawText (titleText + (hasAvgCurve ? " (Promedio)" : ""),
                    juce::Rectangle<float> (padX + iconSz + 8.0f, 3.0f, bounds.getWidth() * 0.55f, headerH),
                    juce::Justification::centredLeft, true);

        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (headerH * 0.40f, 10.5f, 13.5f), juce::Font::plain));
        g.drawText (juce::String::fromUTF8 ("Rango: 20 Hz \xE2\x80\x93 20 kHz"),
                    juce::Rectangle<float> (bounds.getWidth() * 0.58f, 3.0f, bounds.getWidth() * 0.42f - padX, headerH),
                    juce::Justification::centredRight, true);

        // Plot rectangle
        const float leftAxisW = 38.0f;
        const float bottomAxisH = expandedView ? 30.0f : 24.0f;
        const auto plot = juce::Rectangle<float> (padX + leftAxisW,
                                                  headerH + 6.0f,
                                                  bounds.getWidth() - 2.0f * padX - leftAxisW - 6.0f,
                                                  bounds.getHeight() - headerH - bottomAxisH - 12.0f);
        if (plot.getWidth() < 40.0f || plot.getHeight() < 30.0f)
            return;

        // Subtle recessed inner plot backing
        g.setColour (Colors::kBgDeepest.withAlpha (0.55f));
        g.fillRoundedRectangle (plot, 3.0f);

        // Band shading for expanded Frequencies tab
        if (expandedView)
        {
            struct BandShade { float f1, f2; const char* name; uint32_t col; };
            const BandShade shades[] = {
                { 20.0f,    60.0f,    "Sub",       0x12D98A1E },
                { 60.0f,   120.0f,    "Graves",    0x12F5A623 },
                { 120.0f,  250.0f,    "Med-Gr",    0x10FFD43B },
                { 250.0f, 2000.0f,    "Medios",    0x1024D95D },
                { 2000.0f, 6000.0f,   "Presencia", 0x1055B8FF },
                { 6000.0f, 20000.0f,  "Agudos",    0x10D9A0FF }
            };
            g.setFont (DoctorMixLookAndFeel::makeFont (10.0f, juce::Font::bold));
            for (const auto& s : shades)
            {
                const float x1 = freqToX (s.f1, plot);
                const float x2 = freqToX (s.f2, plot);
                g.setColour (juce::Colour (s.col));
                g.fillRect (x1, plot.getY(), x2 - x1, plot.getHeight());
                g.setColour (Colors::kSilverMuted.withAlpha (0.75f));
                g.drawText (s.name, juce::Rectangle<float> (x1, plot.getY() + 3.0f, x2 - x1, 14.0f),
                            juce::Justification::centred, true);
            }
        }

        // Horizontal dB gridlines & labels
        const int dbTicks[] = { 0, -12, -24, -36, -48, -60 };
        const float labelFontSize = std::clamp (bounds.getHeight() * 0.048f, 9.5f, 12.5f);
        g.setFont (DoctorMixLookAndFeel::makeFont (labelFontSize, juce::Font::plain));

        for (int db : dbTicks)
        {
            const float y = dbToY (static_cast<float> (db), plot);
            g.setColour (Colors::kGridLine);
            g.drawHorizontalLine (static_cast<int> (y), plot.getX(), plot.getRight());

            g.setColour (Colors::kSilverMuted);
            const juce::String txt = (db == 0) ? "0 dB" : juce::String (db);
            g.drawText (txt, juce::Rectangle<float> (padX - 4.0f, y - 8.0f, leftAxisW, 16.0f),
                        juce::Justification::centredRight, false);
        }

        // Vertical frequency gridlines & labels
        const std::pair<float, const char*> freqTicks[] = {
            { 20.0f, "20" }, { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" },
            { 500.0f, "500" }, { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" },
            { 10000.0f, "10k" }, { 20000.0f, "20k" }
        };

        for (const auto& [freq, label] : freqTicks)
        {
            const float x = freqToX (freq, plot);
            g.setColour (Colors::kGridLine.withAlpha (0.20f));
            g.drawVerticalLine (static_cast<int> (x), plot.getY(), plot.getBottom());

            g.setColour (Colors::kSilverMuted);
            g.drawText (label, juce::Rectangle<float> (x - 18.0f, plot.getBottom() + 4.0f, 36.0f, 16.0f),
                        juce::Justification::centred, false);
        }

        // Clip rendering to plot rectangle
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (plot.toNearestInt());

            if (showMidSide)
            {
                const auto midPath = buildCurvePath (midDb, plot);
                g.setColour (Colors::kGoldBright.withAlpha (0.85f));
                g.strokePath (midPath, juce::PathStrokeType (1.7f));

                const auto sidePath = buildCurvePath (sideDb, plot);
                g.setColour (juce::Colour (0xFF4CC9F0).withAlpha (0.80f));
                g.strokePath (sidePath, juce::PathStrokeType (1.5f));
            }

            if (hasSignal)
            {
                const auto curve = buildCurvePath (displayDb, plot);

                // Vertical amber-gold gradient fill under spectrum curve
                juce::Path fillPath = curve;
                fillPath.lineTo (plot.getRight(), plot.getBottom());
                fillPath.lineTo (plot.getX(), plot.getBottom());
                fillPath.closeSubPath();

                juce::ColourGradient fillGrad (Colors::kSpectrumFillTop, plot.getCentreX(), plot.getY() + plot.getHeight() * 0.15f,
                                               Colors::kSpectrumFillBot, plot.getCentreX(), plot.getBottom(), false);
                g.setGradientFill (fillGrad);
                g.fillPath (fillPath);

                // Subtle peak-hold ghost trace
                if (! hasAvgCurve)
                {
                    const auto peakPath = buildCurvePath (peakHoldDb, plot);
                    g.setColour (Colors::kGoldBright.withAlpha (0.28f));
                    g.strokePath (peakPath, juce::PathStrokeType (1.0f));
                }

                // Multi-layer luminous golden glow stroke (reproducing reference image bloom!)
                g.setColour (Colors::kSpectrumGlow.withAlpha (0.24f));
                g.strokePath (curve, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                g.setColour (Colors::kSpectrumGlow.withAlpha (0.50f));
                g.strokePath (curve, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                g.setColour (Colors::kSpectrumLine);
                g.strokePath (curve, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

                g.setColour (Colors::kSpectrumCore);
                g.strokePath (curve, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else
            {
                // Baseline idle hairline + clear hint
                g.setColour (Colors::kGoldMid.withAlpha (0.35f));
                g.drawHorizontalLine (static_cast<int> (plot.getBottom() - 2.0f), plot.getX(), plot.getRight());
                g.setColour (Colors::kSilverMuted.withAlpha (0.78f));
                g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (bounds.getHeight() * 0.056f, 11.5f, 14.5f), juce::Font::plain));
                g.drawText (juce::String::fromUTF8 ("Esperando se\xC3\xB1" "al est\xC3\xA9reo del DAW..."),
                            plot, juce::Justification::centred, true);
            }
        }

        // Crisp inner plot border
        g.setColour (Colors::kBorderSubtle);
        g.drawRect (plot, 1.0f);
    }
}
