#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class SpectrumComponent : public juce::Component
    {
    public:
        SpectrumComponent (bool expandedFrequencyView = false);

        void updateFromSnapshot (const AnalysisSnapshot& snapshot);
        void setShowMidSide (bool show) { showMidSide = show; repaint(); }
        void setTitleText (const juce::String& title) { titleText = title; repaint(); }

        void paint (juce::Graphics& g) override;

    private:
        float freqToX (float freqHz, const juce::Rectangle<float>& plot) const;
        float dbToY (float db, const juce::Rectangle<float>& plot) const;
        juce::Path buildCurvePath (const std::array<float, DSPConstants::kSpectrumPoints>& data,
                                   const juce::Rectangle<float>& plot) const;

        bool expandedView = false;
        bool showMidSide  = false;
        bool hasAvgCurve  = false;
        bool hasSignal    = false;
        juce::String titleText = "Espectro de Frecuencias";

        std::array<float, DSPConstants::kSpectrumPoints> displayDb {};
        std::array<float, DSPConstants::kSpectrumPoints> peakHoldDb {};
        std::array<float, DSPConstants::kSpectrumPoints> midDb {};
        std::array<float, DSPConstants::kSpectrumPoints> sideDb {};
    };
}
